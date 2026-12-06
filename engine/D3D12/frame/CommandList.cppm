/* SPDX-License-Identifier: Apache-2.0 */

/**
 * @file    CommandList.cppm
 * @brief
 *
 * @date    31/10/2026
 *
 * @copyright Copyright (c) 2026 The Project Contributors
 */
module;
#include <d3d12.h>
#include <type_traits>
#include <vector>
#include <wrl/client.h>
export module d3d12.command_list;
import d3d12.resources;
import d3d12.com_resource;
import core.log;

using Microsoft::WRL::ComPtr;
export namespace d3d12
{

class CommandAllocator : public ComResource<ID3D12CommandAllocator>
{
    using base = ComResource;

  public:
#pragma region factory
    [[nodiscard]] static auto create(ID3D12Device *device, const char *name,
                                     D3D12_COMMAND_LIST_TYPE type = D3D12_COMMAND_LIST_TYPE_DIRECT) noexcept
        -> CommandAllocator
    {
        CommandAllocator allocator;
        HRESULT result = device->CreateCommandAllocator(type, IID_PPV_ARGS(allocator.put()));
        if (FAILED(result))
        {
            core::diagnostics::log_error("Failed to create command allocator! Name: {}, HRESULT: {}", name, result);
            return {};
        }
        allocator.set_name(name);
        return allocator;
    }
#pragma endregion
};

class CommandList : public ComResource<ID3D12GraphicsCommandList10>
{

  public:
    [[nodiscard]] static auto create(ID3D12Device *device, const CommandAllocator &allocator, const char *name,
                                     D3D12_COMMAND_LIST_TYPE type = D3D12_COMMAND_LIST_TYPE_DIRECT,
                                     ID3D12PipelineState *state = nullptr) noexcept -> CommandList
    {
        CommandList command_list;
        HRESULT result = device->CreateCommandList(0, type, allocator.get(), state, IID_PPV_ARGS(command_list.put()));
        if (FAILED(result))
        {
            core::diagnostics::log_error("Failed to create command list! Name: {}, HRESULT: {}", name, result);
            return {};
        }
        command_list.set_name(name);
        return command_list;
    }

    void copy_texture_2d(const UploadBuffer &src, Texture2D &dst, const PlacedSubresourceFootprint &footprints,
                         D3D12_RESOURCE_STATES after_state) noexcept
    {
        for (std::uint32_t i = 0; i < footprints.layouts.size(); i++)
        {
            D3D12_TEXTURE_COPY_LOCATION src_location{};
            src_location.pResource = src.get();
            src_location.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
            src_location.PlacedFootprint = footprints.layouts[i];

            D3D12_TEXTURE_COPY_LOCATION dst_location{};
            dst_location.pResource = dst.get();
            dst_location.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
            dst_location.SubresourceIndex = footprints.first_subresource + i;

            interface_->CopyTextureRegion(&dst_location, 0, 0, 0, &src_location, nullptr);
        }
        auto barriers =
            dst.transition_subresource(footprints.first_subresource, footprints.layouts.size(), after_state);
        interface_->ResourceBarrier(barriers.size(), barriers.data());
    }
    void copy_buffer(const UploadBuffer &src, std::uint64_t src_offset, GPUResource &dst, std::uint64_t dst_offset,
                     std::uint64_t total_bytes, D3D12_RESOURCE_STATES after_state) noexcept
    {
        auto barrier = dst.transition(D3D12_RESOURCE_STATE_COPY_DEST);
        if (!barrier.empty())
        {
            interface_->ResourceBarrier(1, barrier.data());
        }

        interface_->CopyBufferRegion(dst.get(), dst_offset, src.get(), src_offset, total_bytes);

        barrier = dst.transition(after_state);
        if (!barrier.empty())
        {
            interface_->ResourceBarrier(1, barrier.data());
        }
    }
};
} // namespace d3d12
