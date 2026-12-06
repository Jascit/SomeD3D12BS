/* SPDX-License-Identifier: Apache-2.0 */

/**
 * @file    resources.cpp
 * @brief
 *
 * @date    31/10/2026
 *
 * @copyright Copyright (c) 2026 The Project Contributors
 */
module;
#include <cassert>
#include <cstdint>
#include <d3d12.h>
#include <memory>
#include <optional>
module d3d12.resources;
import core.log;
import core.types;
using namespace d3d12;

ResourceFactory ResourceFactory::create(ID3D12Device *device) noexcept
{
    ResourceFactory resource_factory{};
    resource_factory.device_ = device;
    return resource_factory;
}

GPUResource ResourceFactory::adopt(ComResource<ID3D12Resource> &&resource, D3D12_RESOURCE_STATES current_state) noexcept
{
    auto desc = resource->GetDesc();
    std::uint16_t mip_levels = desc.MipLevels;

    std::uint16_t plane_count = 1;

    std::uint16_t array_size = desc.Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE3D ? 1u : desc.DepthOrArraySize;

    ComResource<ID3D12Device> device;
    if (SUCCEEDED(resource->GetDevice(IID_PPV_ARGS(device.put()))))
    {
        D3D12_FEATURE_DATA_FORMAT_INFO info{.Format = desc.Format, .PlaneCount = 0};
        if (SUCCEEDED(device->CheckFeatureSupport(D3D12_FEATURE_FORMAT_INFO, &info, sizeof(info))))
        {
            plane_count = info.PlaneCount;
        }
    }

    return {GPUResourceKey{}, std::move(resource), current_state,
            subresource_count(mip_levels, array_size, plane_count)};
}

DepthStencil ResourceFactory::create_depth_stencil(const DepthStencilDesc &desc) noexcept
{
    D3D12_HEAP_PROPERTIES heap_properties{};
    heap_properties.Type = D3D12_HEAP_TYPE_DEFAULT;

    D3D12_RESOURCE_DESC resource_desc;
    resource_desc.Width = desc.width;
    resource_desc.Height = desc.height;
    resource_desc.Format = desc.format;
    resource_desc.Alignment = D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT;
    resource_desc.DepthOrArraySize = 1;
    resource_desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    resource_desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    resource_desc.MipLevels = 1;
    resource_desc.SampleDesc.Count = 1;
    resource_desc.SampleDesc.Quality = 0;
    resource_desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

    D3D12_CLEAR_VALUE clear_value;
    clear_value.Format = desc.format;
    clear_value.DepthStencil.Depth = desc.clear_depth;
    clear_value.DepthStencil.Stencil = 0;

    ComResource<ID3D12Resource> res;
    HRESULT result =
        device_->CreateCommittedResource(&heap_properties, D3D12_HEAP_FLAG_NONE, &resource_desc,
                                         D3D12_RESOURCE_STATE_DEPTH_WRITE, &clear_value, IID_PPV_ARGS(res.put()));
    if (FAILED(result))
    {
        core::diagnostics::log_error("Failed to create depth stencil buffer! Name: {}, HRESULT: 0x{:08X}", desc.name,
                                     static_cast<std::uint32_t>(result));
        return DepthStencil(GPUResourceKey{}, {}, D3D12_RESOURCE_STATE_COMMON, 0);
    }
    // TODO: DXGI_FORMAT_D24_UNORM_S8_UINT and others | 2 plane shit
    DepthStencil depth_stencil(GPUResourceKey{}, std::move(res), D3D12_RESOURCE_STATE_DEPTH_WRITE,
                               subresource_count(1, 1, 1));

    depth_stencil.set_name(desc.name);
    return depth_stencil;
}

UploadBuffer ResourceFactory::create_upload_buffer(const BufferDesc &desc) noexcept
{
    D3D12_HEAP_PROPERTIES heap_properties{};
    heap_properties.Type = D3D12_HEAP_TYPE_UPLOAD;

    D3D12_RESOURCE_DESC resource_desc;
    resource_desc.Width = desc.total_bytes;
    resource_desc.Height = 1;
    resource_desc.Format = DXGI_FORMAT_UNKNOWN;
    resource_desc.Alignment = D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT;
    resource_desc.DepthOrArraySize = 1;
    resource_desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    resource_desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    resource_desc.MipLevels = 1;
    resource_desc.SampleDesc.Count = 1;
    resource_desc.SampleDesc.Quality = 0;
    resource_desc.Flags = D3D12_RESOURCE_FLAG_NONE;

    ComResource<ID3D12Resource> res;
    HRESULT result =
        device_->CreateCommittedResource(&heap_properties, D3D12_HEAP_FLAG_NONE, &resource_desc,
                                         D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(res.put()));
    if (FAILED(result))
    {
        core::diagnostics::log_error("Failed to create upload buffer! Name: {}, HRESULT: 0x{:08X}", desc.name,
                                     static_cast<std::uint32_t>(result));
        return {GPUResourceKey{}, {}, D3D12_RESOURCE_STATE_COMMON, 0};
    }
    UploadBuffer upload_buffer(GPUResourceKey{}, std::move(res), D3D12_RESOURCE_STATE_GENERIC_READ, 1);
    upload_buffer.set_name(desc.name);
    return upload_buffer;
}

RenderTarget ResourceFactory::create_render_target(const RenderTargetDesc &desc) noexcept
{
    D3D12_HEAP_PROPERTIES heap_properties{};
    heap_properties.Type = D3D12_HEAP_TYPE_DEFAULT;

    D3D12_RESOURCE_DESC resource_desc;
    resource_desc.Width = desc.width;
    resource_desc.Height = desc.height;
    resource_desc.Format = desc.format;
    resource_desc.Alignment = D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT;
    resource_desc.DepthOrArraySize = 1;
    resource_desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    resource_desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    resource_desc.MipLevels = 1;
    resource_desc.SampleDesc.Count = 1;
    resource_desc.SampleDesc.Quality = 0;
    resource_desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;

    D3D12_CLEAR_VALUE clear_value;
    clear_value.Format = desc.format;
    clear_value.Color[0] = desc.clear_color[0];
    clear_value.Color[1] = desc.clear_color[1];
    clear_value.Color[2] = desc.clear_color[2];
    clear_value.Color[3] = desc.clear_color[3];

    ComResource<ID3D12Resource> res;
    HRESULT result =
        device_->CreateCommittedResource(&heap_properties, D3D12_HEAP_FLAG_NONE, &resource_desc,
                                         D3D12_RESOURCE_STATE_RENDER_TARGET, &clear_value, IID_PPV_ARGS(res.put()));
    if (FAILED(result))
    {
        core::diagnostics::log_error("Failed to create depth stencil buffer! Name: {}, HRESULT: 0x{:08X}", desc.name,
                                     static_cast<std::uint32_t>(result));
        return {GPUResourceKey{}, {}, D3D12_RESOURCE_STATE_COMMON, 0};
    }
    RenderTarget render_target(GPUResourceKey{}, std::move(res), D3D12_RESOURCE_STATE_RENDER_TARGET,
                               subresource_count(1, 1, 1));

    render_target.set_name(desc.name);
    return render_target;
}
Texture2D ResourceFactory::create_texture_2d(const Texture2DDesc &desc) noexcept
{
    D3D12_HEAP_PROPERTIES heap_properties{};
    heap_properties.Type = D3D12_HEAP_TYPE_DEFAULT;

    D3D12_RESOURCE_DESC resource_desc;
    resource_desc.Width = desc.width;
    resource_desc.Height = desc.height;
    resource_desc.Format = desc.format;
    resource_desc.DepthOrArraySize = desc.array_size;
    resource_desc.Alignment = D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT;
    resource_desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    resource_desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    resource_desc.MipLevels = desc.mip_levels;
    resource_desc.SampleDesc.Count = 1;
    resource_desc.SampleDesc.Quality = 0;
    resource_desc.Flags = D3D12_RESOURCE_FLAG_NONE;

    ComResource<ID3D12Resource> res;
    HRESULT result = device_->CreateCommittedResource(&heap_properties, D3D12_HEAP_FLAG_NONE, &resource_desc,
                                                      D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(res.put()));
    if (FAILED(result))
    {
        core::diagnostics::log_error("Failed to create texture2D! Name: {}, HRESULT: 0x{:08X}", desc.name,
                                     static_cast<std::uint32_t>(result));
        return {GPUResourceKey{}, {}, D3D12_RESOURCE_STATE_COMMON, 0};
    }
    Texture2D texture(GPUResourceKey{}, std::move(res), D3D12_RESOURCE_STATE_COPY_DEST,
                      subresource_count(desc.mip_levels, desc.array_size, 1));
    texture.set_name(desc.name);
    return texture;
}
VertexBuffer ResourceFactory::create_vertex_buffer(const BufferDesc &desc) noexcept
{

    D3D12_HEAP_PROPERTIES heap_properties{};
    heap_properties.Type = D3D12_HEAP_TYPE_DEFAULT;

    D3D12_RESOURCE_DESC resource_desc;
    resource_desc.Width = desc.total_bytes;
    resource_desc.Height = 1;
    resource_desc.Format = DXGI_FORMAT_UNKNOWN;
    resource_desc.Alignment = D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT;
    resource_desc.DepthOrArraySize = 1;
    resource_desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    resource_desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    resource_desc.MipLevels = 1;
    resource_desc.SampleDesc.Count = 1;
    resource_desc.SampleDesc.Quality = 0;
    resource_desc.Flags = D3D12_RESOURCE_FLAG_NONE;

    ComResource<ID3D12Resource> res;
    HRESULT result = device_->CreateCommittedResource(&heap_properties, D3D12_HEAP_FLAG_NONE, &resource_desc,
                                                      D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(res.put()));
    if (FAILED(result))
    {
        core::diagnostics::log_error("Failed to create Vertex Buffer! Name: {}, HRESULT: 0x{:08X}", desc.name,
                                     static_cast<std::uint32_t>(result));
        return {GPUResourceKey{}, {}, D3D12_RESOURCE_STATE_COMMON, 0};
    }
    VertexBuffer vertex_buffer(GPUResourceKey{}, std::move(res), D3D12_RESOURCE_STATE_COMMON, 1);
    vertex_buffer.set_name(desc.name);
    return vertex_buffer;
}
IndexBuffer ResourceFactory::create_index_buffer(const BufferDesc &desc) noexcept
{
    D3D12_HEAP_PROPERTIES heap_properties{};
    heap_properties.Type = D3D12_HEAP_TYPE_DEFAULT;

    D3D12_RESOURCE_DESC resource_desc;
    resource_desc.Width = desc.total_bytes;
    resource_desc.Height = 1;
    resource_desc.Format = DXGI_FORMAT_UNKNOWN;
    resource_desc.Alignment = D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT;
    resource_desc.DepthOrArraySize = 1;
    resource_desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    resource_desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    resource_desc.MipLevels = 1;
    resource_desc.SampleDesc.Count = 1;
    resource_desc.SampleDesc.Quality = 0;
    resource_desc.Flags = D3D12_RESOURCE_FLAG_NONE;

    ComResource<ID3D12Resource> res;
    HRESULT result = device_->CreateCommittedResource(&heap_properties, D3D12_HEAP_FLAG_NONE, &resource_desc,
                                                      D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(res.put()));
    if (FAILED(result))
    {
        core::diagnostics::log_error("Failed to create Index Buffer! Name: {}, HRESULT: 0x{:08X}", desc.name,
                                     static_cast<std::uint32_t>(result));
        return {GPUResourceKey{}, {}, D3D12_RESOURCE_STATE_COMMON, 0};
    }
    IndexBuffer index_buffer(GPUResourceKey{}, std::move(res), D3D12_RESOURCE_STATE_COMMON, 1);
    index_buffer.set_name(desc.name);
    return index_buffer;
}

ConstantBuffer ResourceFactory::create_constant_buffer(const BufferDesc &desc) noexcept
{
    D3D12_HEAP_PROPERTIES heap_properties{};
    heap_properties.Type = D3D12_HEAP_TYPE_DEFAULT;

    D3D12_RESOURCE_DESC resource_desc;
    resource_desc.Width = desc.total_bytes;
    resource_desc.Height = 1;
    resource_desc.Format = DXGI_FORMAT_UNKNOWN;
    resource_desc.Alignment = D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT;
    resource_desc.DepthOrArraySize = 1;
    resource_desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    resource_desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    resource_desc.MipLevels = 1;
    resource_desc.SampleDesc.Count = 1;
    resource_desc.SampleDesc.Quality = 0;
    resource_desc.Flags = D3D12_RESOURCE_FLAG_NONE;

    ComResource<ID3D12Resource> res;
    HRESULT result = device_->CreateCommittedResource(&heap_properties, D3D12_HEAP_FLAG_NONE, &resource_desc,
                                                      D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(res.put()));
    if (FAILED(result))
    {
        core::diagnostics::log_error("Failed to create Constant Buffer! Name: {}, HRESULT: 0x{:08X}", desc.name,
                                     static_cast<std::uint32_t>(result));
        return {GPUResourceKey{}, {}, D3D12_RESOURCE_STATE_COMMON, 0};
    }
    ConstantBuffer constant_buffer(GPUResourceKey{}, std::move(res), D3D12_RESOURCE_STATE_COMMON, 1);
    constant_buffer.set_name(desc.name);
    return constant_buffer;
}

PlacedSubresourceFootprint d3d12::get_copyable_footprints(ID3D12Device *device,
                                                          const D3D12_RESOURCE_DESC &resource_desc,
                                                          std::uint32_t subresource_index,
                                                          std::uint32_t num_subresources,
                                                          std::uint64_t buffer_offset) noexcept
{
    const std::uint32_t total_subresources =
        static_cast<std::uint32_t>(resource_desc.MipLevels) * resource_desc.DepthOrArraySize;
    assert((subresource_index + num_subresources) <= total_subresources);
    PlacedSubresourceFootprint result;
    if (num_subresources == 0)
    {
        return {};
    }

    result.layouts.resize(num_subresources);
    result.row_counts.resize(num_subresources);
    result.row_sizes.resize(num_subresources);
    result.first_subresource = subresource_index;
    device->GetCopyableFootprints(&resource_desc, subresource_index, num_subresources, buffer_offset,
                                  result.layouts.data(), result.row_counts.data(), result.row_sizes.data(),
                                  &result.total_bytes);
    return result;
}

GPUResource::GPUResource(GPUResourceKey, ComResource<ID3D12Resource> &&other, D3D12_RESOURCE_STATES initial_state,
                         std::uint32_t subresource_count) noexcept
    : ComResource(std::move(other)), unified_state_(initial_state), subresource_count_(subresource_count)
{
    resource_states_ = std::make_unique_for_overwrite<D3D12_RESOURCE_STATES[]>(subresource_count_);
    std::fill_n(resource_states_.get(), subresource_count_, initial_state);
}

std::vector<D3D12_RESOURCE_BARRIER> GPUResource::transition(D3D12_RESOURCE_STATES target_state) noexcept
{
    std::vector<D3D12_RESOURCE_BARRIER> list;
    if (unified_state_ != invalid_state)
    {
        if (unified_state_ == target_state)
        {
            return list;
        }

        list.push_back(Barrier::transition(interface_.Get(), unified_state_, target_state,
                                           D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES));
        unified_state_ = target_state;
    }
    else
    {
        for (std::uint32_t subresource_index = 0; subresource_index < subresource_count_; subresource_index++)
        {
            if (resource_states_[subresource_index] == target_state)
            {
                continue;
            }
            list.push_back(Barrier::transition(interface_.Get(), resource_states_[subresource_index], target_state,
                                               subresource_index));
        }
        unified_state_ = target_state;
    }
    return list;
}

std::optional<D3D12_RESOURCE_BARRIER> GPUResource::transition_subresource(std::uint32_t subresource_index,
                                                                          D3D12_RESOURCE_STATES target_state) noexcept
{
    assert(subresource_index < subresource_count_);
    D3D12_RESOURCE_BARRIER barrier{};
    if (unified_state_ != invalid_state)
    {
        if (unified_state_ == target_state)
        {
            return std::nullopt;
        }
        barrier = Barrier::transition(interface_.Get(), unified_state_, target_state, subresource_index);
        if (subresource_count_ == 1)
        {
            unified_state_ = target_state;
        }
        else
        {
            std::fill_n(resource_states_.get(), subresource_count_, unified_state_);
            resource_states_[subresource_index] = target_state;
            unified_state_ = invalid_state;
        }
    }
    else
    {
        if (resource_states_[subresource_index] == target_state)
        {
            return std::nullopt;
        }
        resource_states_[subresource_index] = target_state;
        try_unify(target_state);
    }
    return barrier;
}

std::vector<D3D12_RESOURCE_BARRIER> GPUResource::transition_subresource(std::uint32_t subresource_index,
                                                                        std::uint32_t count,
                                                                        D3D12_RESOURCE_STATES target_state) noexcept
{
    assert(subresource_index + count - 1 < subresource_count_);
    std::vector<D3D12_RESOURCE_BARRIER> barriers;
    if (unified_state_ != invalid_state)
    {
        if (unified_state_ == target_state)
        {
            return {};
        }
        if (subresource_index == 0 && count == subresource_count_)
        {
            barriers.push_back(Barrier::transition(interface_.Get(), unified_state_, target_state,
                                                   D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES));
            unified_state_ = target_state;
            return barriers;
        }
        for (std::uint32_t i = subresource_index; i < subresource_index + count; i++)
        {
            barriers.push_back(Barrier::transition(interface_.Get(), unified_state_, target_state, i));
        }
        std::fill_n(resource_states_.get() + subresource_index, count, target_state);
        unified_state_ = invalid_state;
    }
    else
    {
        for (std::uint32_t i = subresource_index; i < subresource_index + count; i++)
        {
            barriers.push_back(Barrier::transition(interface_.Get(), unified_state_, target_state, i));
            resource_states_[i] = target_state;
        }
        try_unify(target_state);
    }
    return barriers;
}

void GPUResource::try_unify(D3D12_RESOURCE_STATES target_state) noexcept
{
    auto temp = std::make_unique_for_overwrite<D3D12_RESOURCE_STATES[]>(subresource_count_);
    for (std::uint32_t index = 1; index < subresource_count_; index++)
    {
        if (resource_states_[index] != target_state)
        {
            return;
        }
        temp[index] = target_state;
    }
    resource_states_ = std::move(temp);
}

D3D12_INDEX_BUFFER_VIEW IndexBuffer::view() noexcept
{
    std::uint32_t size_in_bytes = interface_->GetDesc().Width;
    D3D12_INDEX_BUFFER_VIEW view;
    view.BufferLocation = interface_->GetGPUVirtualAddress();
    view.SizeInBytes = size_in_bytes;
    view.Format = DXGI_FORMAT_R32_UINT;
    return view;
}

D3D12_VERTEX_BUFFER_VIEW VertexBuffer::view() noexcept
{
    std::uint32_t size_in_bytes = interface_->GetDesc().Width;
    D3D12_VERTEX_BUFFER_VIEW view;
    view.BufferLocation = interface_->GetGPUVirtualAddress();
    view.SizeInBytes = size_in_bytes;
    view.StrideInBytes = sizeof(core::Vertex);
    return view;
}