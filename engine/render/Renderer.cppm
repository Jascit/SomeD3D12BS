/* SPDX-License-Identifier: Apache-2.0 */

/**
 * @file    Renderer.cppm
 * @brief
 *
 * @date    25/11/2026
 *
 * @copyright Copyright (c) 2026 The Project Contributors
 */
module;
#define NOMINMAX
#include <DirectXMath.h>
#include <cstdint>
#include <d3d12.h>
#include <diagnostic/assert.hpp>
#include <dxcapi.h>
#include <dxgi.h>
#include <filesystem>
#include <fstream>
#include <span>
#include <windows.h>
#include <wrl/client.h>
export module render.renderer;
import d3d12.descriptor_heap;
import d3d12.swapchain;
import d3d12.context;
import d3d12.resources;
import d3d12.command_list;
import d3d12.pipeline;
import d3d12.utils;
import core.log;
import core.types;
using Microsoft::WRL::ComPtr;

[[nodiscard]] auto read_file(const std::filesystem::path &source_path) noexcept -> std::vector<std::byte>
{
    std::ifstream file(source_path, std::ios::binary | std::ios::ate);
    if (!file.is_open())
    {
        core::diagnostics::log_error("Failed to open file! File path: {}", source_path.string().c_str());
        return {};
    }
    std::int64_t size = file.tellg();
    file.seekg(0, std::ios::beg);
    std::vector<std::byte> buffer(size);
    if (!file.read(reinterpret_cast<char *>(buffer.data()), size))
    {
        core::diagnostics::log_error("Failed to read from file! File path: {}", source_path.string().c_str());
    }
    return buffer;
}

export namespace render
{
struct alignas(256) ObjectConstants
{
    DirectX::XMFLOAT4X4 world;
};

static_assert(sizeof(ObjectConstants) % 256 == 0, "ObjectConstants must be 256-byte aligned for CBV");

std::uint64_t calc_cb_size(std::uint32_t size) noexcept
{
    return (size + 255) & ~255;
}

struct RenderItem
{
    DirectX::XMFLOAT3 position = {0.0f, 0.0f, 0.0f};
    DirectX::XMFLOAT3 rotation = {0.0f, 0.0f, 0.0f};
    DirectX::XMFLOAT3 scale = {1.0f, 1.0f, 1.0f};
    std::uint32_t id = 0;
    std::uint32_t vb_offset = 0;
    std::uint32_t ib_offset = 0;
    std::uint64_t index_count = 0;
};

class Renderer
{
  public:
    ~Renderer() noexcept
    {
        if (context_.queue())
        {
            context_.queue().flush();
        }
    };
    Renderer() noexcept = default;
    Renderer(Renderer &&other) noexcept = default;
    // TODO: при виході з функції тимчасовий обєкт деструктиться і викликає деструктор пустого класа reporter
    static Renderer create(void *window_handle, std::uint32_t width, std::uint32_t height, std::uint16_t buffer_count,
                           std::span<core::Vertex> vertex_data, std::span<core::vertex_index> index_data) noexcept
    {
        Renderer renderer;
        d3d12::utils::enable_d3d12_debug_layer();
        // TODO: dependencies, need to create a class in D3D12
        ComPtr<IDxcUtils> dxc_utils;
        HRESULT result = DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&dxc_utils));
        if (FAILED(result))
        {
            core::diagnostics::log_error("Failed to create dxc utils! HRESULT: 0x{:08X}",
                                         static_cast<unsigned long>(result));
            return {};
        }

        renderer.shader_compiler_ = d3d12::ShaderCompiler::create();
        renderer.context_ = d3d12::Context::create();
        renderer.resource_factory_ = d3d12::ResourceFactory::create(renderer.context_.device().get());

#pragma region root_signature
        // TODO: flags.
        d3d12::DescriptorRanges descriptor_ranges = {d3d12::DescriptorRangeDesc::srv(0, 0, 1)};
        d3d12::RootParameters root_parameters = {
            d3d12::RootParameterDesc::cbv(0, 0, D3D12_ROOT_DESCRIPTOR_FLAG_NONE, D3D12_SHADER_VISIBILITY_VERTEX),
            d3d12::RootParameterDesc::descriptor_table(descriptor_ranges, D3D12_SHADER_VISIBILITY_PIXEL),
            d3d12::RootParameterDesc::constants(16, 1, 0, D3D12_SHADER_VISIBILITY_VERTEX),
            d3d12::RootParameterDesc::constants(1, 2, 0, D3D12_SHADER_VISIBILITY_PIXEL)};

        d3d12::RootSamplers root_samplers = {d3d12::RootSamplerDesc::linear(0)};

        renderer.root_signature_ = d3d12::RootSignature::create(
            renderer.context_.device().get(), "graphics_root_signature", root_parameters, root_samplers,
            D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT |
                D3D12_ROOT_SIGNATURE_FLAG_DENY_DOMAIN_SHADER_ROOT_ACCESS |
                D3D12_ROOT_SIGNATURE_FLAG_DENY_GEOMETRY_SHADER_ROOT_ACCESS |
                D3D12_ROOT_SIGNATURE_FLAG_DENY_HULL_SHADER_ROOT_ACCESS);

#pragma endregion
#pragma region commands_related
        renderer.command_allocators_.resize(buffer_count);
        char name[] = "graphics_command_allocator  ";
        for (uint32_t i = 0; i < buffer_count; i++)
        {
            name[sizeof(name) - 2] = static_cast<char>('0' + i);
            renderer.command_allocators_[i] = d3d12::CommandAllocator::create(renderer.context_.device().get(), name);
            if (!renderer.command_allocators_[i])
            {
                return {};
            }
        }

        renderer.command_list_ = d3d12::CommandList::create(renderer.context_.device().get(),
                                                            renderer.command_allocators_[0], "graphics_command_list");
        if (!renderer.command_list_)
        {
            return {};
        }
#pragma endregion
#pragma region swapchain // there some dependencies from window, i need to resolve how to give another module handle
        const d3d12::SwapChainDesc swap_chain_config = d3d12::SwapChainDesc::defaults(width, height);
        renderer.swap_chain_ =
            d3d12::SwapChain::create(&renderer.context_, "swap_chain_", swap_chain_config, (HWND)window_handle);
        if (!renderer.swap_chain_)
        {
            return {};
        }
#pragma endregion
#pragma region shaders // 3. also part of initialization, but renderer should make a request to assets for download. and path will get through app_config or some other shit
#pragma region app_config // not sure how to name it, or whose responsibility it is, the main need is to know where the shaders are
        wchar_t exe_path[MAX_PATH];
        GetModuleFileNameW(nullptr, exe_path, MAX_PATH);
        std::filesystem::path shader_directory(exe_path);
        shader_directory = shader_directory.parent_path().parent_path().parent_path() / L"engine\\shaders";
        const std::filesystem::path ps_path = shader_directory / L"ps.hlsl";
        const std::filesystem::path cs_path = shader_directory / L"cs.hlsl";
        const std::filesystem::path vs_path = shader_directory / L"vs.hlsl";
#pragma endregion
#pragma region assets // downloading the raw data onto the disk
        std::vector<std::byte> vs_data = read_file(vs_path);
        std::vector<std::byte> ps_data = read_file(ps_path);
        std::vector<std::byte> cs_data = read_file(cs_path);
#pragma endregion
#pragma region renderer // compiling of shaders and their use is internal of renderer
        renderer.vertex_shader_ = renderer.shader_compiler_.compile_shader(vs_data, d3d12::SHADER_TYPE::Vertex);
        renderer.pixel_shader_ = renderer.shader_compiler_.compile_shader(ps_data, d3d12::SHADER_TYPE::Pixel);
        renderer.compute_shader_ = renderer.shader_compiler_.compile_shader(cs_data, d3d12::SHADER_TYPE::Compute);
#pragma endregion
#pragma endregion
#pragma region pso
        d3d12::InputElementLayout layout = d3d12::InputElementLayout::create(renderer.vertex_shader_, dxc_utils.Get());
        if (!layout)
        {
            return {};
        }

        d3d12::PipelineStateConfig pso_config = d3d12::PipelineStateConfig::defaults(
            layout, renderer.root_signature_, renderer.vertex_shader_, renderer.pixel_shader_);
        renderer.pso_ =
            d3d12::PipelineStateObject::create(renderer.context_.device().get(), "graphics_pso", pso_config);
        if (!renderer.pso_)
        {
            return {};
        }
#pragma endregion
#pragma region dsv // there some dependencies from window, i need to resolve how to give another module data

        renderer.depth_stencil_ = renderer.resource_factory_.create_depth_stencil({.width = width,
                                                                                   .height = height,
                                                                                   .format = DXGI_FORMAT_D32_FLOAT,
                                                                                   .clear_depth = 1.0f,
                                                                                   .name = "depth_stencil_buffer"});
        if (!renderer.depth_stencil_)
        {
            return {};
        }
        renderer.dsv_descriptor_heap_ =
            d3d12::DSVDescriptorHeap::create(renderer.context_.device().get(), "dsv_descriptor_heap", 1);

        D3D12_DEPTH_STENCIL_VIEW_DESC depth_stencil_view_desc{};
        depth_stencil_view_desc.Format = DXGI_FORMAT_D32_FLOAT;
        depth_stencil_view_desc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;

        renderer.context_.device().get()->CreateDepthStencilView(
            renderer.depth_stencil_.get(), &depth_stencil_view_desc, renderer.dsv_descriptor_heap_.cpu_handle(0));
#pragma endregion
        std::uint32_t vertex_buffer_size = static_cast<std::uint32_t>(vertex_data.size() * sizeof(core::Vertex));
        std::uint32_t index_buffer_size = static_cast<std::uint32_t>(index_data.size() * sizeof(core::vertex_index));

        renderer.vertex_buffer_ = renderer.resource_factory_.create_vertex_buffer(
            {.total_bytes = vertex_buffer_size, .name = "fucking_v_buffer"});
        if (!renderer.vertex_buffer_)
        {
            return {};
        }

        renderer.index_buffer_ = renderer.resource_factory_.create_index_buffer(
            {.total_bytes = index_buffer_size, .name = "fucking_i_buffer"});
        if (!renderer.index_buffer_)
        {
            return {};
        }

        std::uint32_t index_offset = (vertex_buffer_size + 255) & ~255u;

        auto upload_buffer = renderer.resource_factory_.create_upload_buffer(
            {.total_bytes = index_offset + index_buffer_size, .name = "upload"});

        if (!upload_buffer)
        {
            return {};
        }

        D3D12_RANGE range{};
        std::byte *mapped = nullptr;
        upload_buffer->Map(0, &range, reinterpret_cast<void **>(&mapped));
        memcpy(mapped, vertex_data.data(), vertex_buffer_size);
        memcpy(mapped + index_offset, index_data.data(), index_buffer_size);
        upload_buffer->Unmap(0, nullptr);

        renderer.command_list_.copy_buffer(upload_buffer, 0, renderer.vertex_buffer_, 0, vertex_buffer_size,
                                           D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
        renderer.command_list_.copy_buffer(upload_buffer, index_offset, renderer.index_buffer_, 0, index_buffer_size,
                                           D3D12_RESOURCE_STATE_INDEX_BUFFER);

#pragma region assets // i use here generative texture, but the idea the same, assets will upload raw and return handle from disk
        std::uint32_t texture_width = 256;
        std::uint32_t texture_height = 256;
        std::vector<std::uint32_t> texture_data = d3d12::utils::generate_rainbow_texture(texture_width, texture_height);
#pragma endregion

        renderer.rainbow_texture_ = renderer.resource_factory_.create_texture_2d({.width = texture_width,
                                                                                  .height = texture_height,
                                                                                  .format = DXGI_FORMAT_R8G8B8A8_UNORM,
                                                                                  .mip_levels = 1,
                                                                                  .array_size = 1,
                                                                                  .name = "rainbow_texture"});

        D3D12_SHADER_RESOURCE_VIEW_DESC srv_desc{};
        srv_desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        srv_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        srv_desc.Texture2D.MipLevels = 1;
        srv_desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;

        auto footprint = d3d12::get_copyable_footprints(renderer.context_.device().get(),
                                                        renderer.rainbow_texture_->GetDesc(), 0, 1, 0);

        d3d12::UploadBuffer texture_upload_buffer = renderer.resource_factory_.create_upload_buffer(
            {.total_bytes = footprint.total_bytes, .name = "rainbow_upload_buffer"});
        void *mapped_resource = nullptr;
        texture_upload_buffer->Map(0, &range, &mapped_resource);
        std::uint8_t *dst = static_cast<std::uint8_t *>(mapped_resource) + footprint.layouts[0].Offset;
        for (std::uint32_t y = 0; y < texture_height; y++)
        {
            memcpy(dst, &texture_data[y * texture_width], texture_width * 4);
            dst += footprint.layouts[0].Footprint.RowPitch;
        }
        texture_upload_buffer->Unmap(0, nullptr);

        renderer.command_list_.copy_texture_2d(texture_upload_buffer, renderer.rainbow_texture_, footprint,
                                               D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

        renderer.resource_descriptor_heap_ = d3d12::ResourceDescriptorHeap::create(
            renderer.context_.device().get(), "resource_descriptor_heap", 2, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE);
        renderer.context_.device().get()->CreateShaderResourceView(renderer.rainbow_texture_.get(), &srv_desc,
                                                                   renderer.resource_descriptor_heap_.cpu_handle(0));

        renderer.command_list_->Close();
        ID3D12CommandList *command_lists[] = {renderer.command_list_.get()};
        renderer.context_.queue()->ExecuteCommandLists(_countof(command_lists), command_lists);
        renderer.context_.queue().flush();

        renderer.command_allocators_[0]->Reset();
        renderer.command_list_->Reset(renderer.command_allocators_[0].get(), nullptr);

        renderer.constant_buffer_ = renderer.resource_factory_.create_constant_buffer(
            {.total_bytes = calc_cb_size(sizeof(ObjectConstants)) * 2, .name = "constant_fucker"});
        renderer.constant_upload_buffer_ = renderer.resource_factory_.create_upload_buffer(
            {.total_bytes = calc_cb_size(sizeof(ObjectConstants)) * 2, .name = "constant_upload_fucker"});
        return renderer;
    }

    void draw(std::span<RenderItem> items_to_draw, const DirectX::XMFLOAT4X4 &view_proj, float time) noexcept
    {
        frame_begin();
        set_pipeline();
        command_list_->SetGraphicsRootDescriptorTable(1, resource_descriptor_heap_.gpu_handle(0));
        command_list_->SetGraphicsRoot32BitConstants(2, 16, &view_proj, 0);
        command_list_->SetGraphicsRoot32BitConstant(3, std::bit_cast<UINT>(time), 0);
        for (auto &item : items_to_draw)
        {
            command_list_->SetGraphicsRootConstantBufferView(0, constant_buffer_->GetGPUVirtualAddress() +
                                                                    (256 * item.id));
            command_list_->DrawIndexedInstanced(item.index_count, 1, item.ib_offset, item.vb_offset, 0);
        }
        frame_end();
    }

    void update_constant_buffer(void *src, std::uint32_t offset, std::uint32_t total_bytes) noexcept
    {
        ENGINE_ASSERT(offset + total_bytes <= calc_cb_size(sizeof(ObjectConstants)) * 2,
                      "total_bytes must be in range of constant_buffer");
        void *dst = nullptr;
        HRESULT res = constant_upload_buffer_->Map(0, nullptr, &dst);
        if (FAILED(res))
        {
            core::diagnostics::log_error("Upload of constant buffer failed! HRESULT: 0x{:08}",
                                         static_cast<std::uint32_t>(res));
        }
        memcpy(dst, src, total_bytes);
        constant_upload_buffer_->Unmap(0, nullptr);
        command_list_.copy_buffer(constant_upload_buffer_, 0, constant_buffer_, offset, total_bytes,
                                  D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
    }

  private:
    void frame_begin() noexcept
    {
        UINT frame_index = swap_chain_->GetCurrentBackBufferIndex();
        auto opt_barrier_to_rtv =
            swap_chain_.current_back_buffer()->transition_subresource(0, D3D12_RESOURCE_STATE_RENDER_TARGET);
        if (opt_barrier_to_rtv.has_value())
        {
            command_list_->ResourceBarrier(1, &opt_barrier_to_rtv.value());
        }
        D3D12_CPU_DESCRIPTOR_HANDLE rtv_handle = swap_chain_.current_rtv();
        D3D12_CPU_DESCRIPTOR_HANDLE dsv_handle = dsv_descriptor_heap_.cpu_handle(0);
        command_list_->OMSetRenderTargets(1, &rtv_handle, FALSE, &dsv_handle);
        float clear_color[4] = {1.0f, 0.5f, 0.5f, 1.0f};
        command_list_->ClearRenderTargetView(rtv_handle, clear_color, 0, nullptr);
        command_list_->ClearDepthStencilView(dsv_handle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
    }

    void frame_end() noexcept
    {
        UINT frame_index = swap_chain_->GetCurrentBackBufferIndex();
        auto opt_barrier_to_present =
            swap_chain_.current_back_buffer()->transition_subresource(0, D3D12_RESOURCE_STATE_PRESENT);
        if (opt_barrier_to_present.has_value())
        {
            command_list_->ResourceBarrier(1, &opt_barrier_to_present.value());
        }

        command_list_->Close();
        ID3D12CommandList *command_lists[] = {command_list_.get()};
        context_.queue()->ExecuteCommandLists(1, command_lists);

        swap_chain_->Present(1, 0);

        frame_fence_values_[frame_index] = context_.queue().signal();
        context_.queue().wait_cpu(frame_fence_values_[frame_index]);
        frame_index = swap_chain_->GetCurrentBackBufferIndex();
        command_allocators_[frame_index]->Reset();
        command_list_->Reset(command_allocators_[frame_index].get(), nullptr);
    }

    void set_pipeline() noexcept
    {
        auto vb_view = vertex_buffer_.view();
        auto ib_view = index_buffer_.view();
        ID3D12DescriptorHeap *pp_descriptors_heap[] = {resource_descriptor_heap_.get()};
        command_list_->SetPipelineState(pso_.get());
        command_list_->SetGraphicsRootSignature(root_signature_.get());
        command_list_->SetDescriptorHeaps(1, pp_descriptors_heap);
        command_list_->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        command_list_->IASetVertexBuffers(0, 1, &vb_view);
        command_list_->IASetIndexBuffer(&ib_view);

        DXGI_SWAP_CHAIN_DESC swap_desc;
        swap_chain_->GetDesc(&swap_desc);
        std::int32_t width = swap_desc.BufferDesc.Width;
        std::int32_t height = swap_desc.BufferDesc.Height;
        D3D12_VIEWPORT viewport = {};
        viewport.TopLeftX = 0.0f;
        viewport.TopLeftY = 0.0f;
        viewport.Width = static_cast<float>(width);
        viewport.Height = static_cast<float>(height);
        viewport.MinDepth = 0.0f;
        viewport.MaxDepth = 1.0f;
        command_list_->RSSetViewports(1, &viewport);

        D3D12_RECT scissor_rect = {};
        scissor_rect.left = 0;
        scissor_rect.top = 0;
        scissor_rect.right = width;
        scissor_rect.bottom = height;
        command_list_->RSSetScissorRects(1, &scissor_rect);
    }

    d3d12::utils::Reporter reporter_;
    d3d12::ShaderCompiler shader_compiler_;
    d3d12::Context context_;
    d3d12::ResourceFactory resource_factory_;

    // frame
    d3d12::CommandList command_list_;
    std::vector<d3d12::CommandAllocator> command_allocators_;
    UINT64 frame_fence_values_[2] = {0, 0};

    // one obj
    d3d12::SwapChain swap_chain_;
    d3d12::DepthStencil depth_stencil_;
    d3d12::DSVDescriptorHeap dsv_descriptor_heap_; // TODO: rename to dsv_handle, make an global descriptor heap
    //

    d3d12::ResourceDescriptorHeap resource_descriptor_heap_;

    // pipeline
    d3d12::RootSignature root_signature_;
    // Shader manager
    d3d12::VertexShader vertex_shader_;
    d3d12::PixelShader pixel_shader_;
    //
    d3d12::ComputeShader compute_shader_;
    d3d12::PipelineStateObject pso_;

    d3d12::VertexBuffer vertex_buffer_;
    d3d12::IndexBuffer index_buffer_;

    d3d12::UploadBuffer constant_upload_buffer_;
    d3d12::ConstantBuffer constant_buffer_;
    d3d12::Texture2D rainbow_texture_;
};
} // namespace render