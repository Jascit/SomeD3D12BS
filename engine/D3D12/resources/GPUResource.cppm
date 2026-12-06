/* SPDX-License-Identifier: Apache-2.0 */

/**
 * @file    GPUResource.cppm
 * @brief
 *
 * @date    03/11/2026
 *
 * @copyright Copyright (c) 2026 The Project Contributors
 */
module;
#include <d3d12.h>
#include <memory>
#include <optional>
#include <vector>
export module d3d12.resources:gpu_resource;
import d3d12.com_resource;
inline constexpr auto invalid_state = static_cast<D3D12_RESOURCE_STATES>(0xFFFFFFFF);
export namespace d3d12
{
class Barrier
{
  public:
    static D3D12_RESOURCE_BARRIER transition(
        ID3D12Resource *resource, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after,
        std::uint32_t subresource_index, D3D12_RESOURCE_BARRIER_FLAGS flags = D3D12_RESOURCE_BARRIER_FLAG_NONE) noexcept
    {
        D3D12_RESOURCE_BARRIER barrier{};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Flags = flags;
        barrier.Transition.pResource = resource;
        barrier.Transition.StateBefore = before;
        barrier.Transition.StateAfter = after;
        barrier.Transition.Subresource = subresource_index;
        return barrier;
    }

    static D3D12_RESOURCE_BARRIER aliasing(
        ID3D12Resource *resource_before, ID3D12Resource *resource_after,
        D3D12_RESOURCE_BARRIER_FLAGS flags = D3D12_RESOURCE_BARRIER_FLAG_NONE) noexcept
    {
        D3D12_RESOURCE_BARRIER barrier{};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_ALIASING;
        barrier.Flags = flags;
        barrier.Aliasing.pResourceBefore = resource_before;
        barrier.Aliasing.pResourceAfter = resource_after;
        return barrier;
    }

    static D3D12_RESOURCE_BARRIER uav(ID3D12Resource *resource,
                                      D3D12_RESOURCE_BARRIER_FLAGS flags = D3D12_RESOURCE_BARRIER_FLAG_NONE) noexcept
    {
        D3D12_RESOURCE_BARRIER barrier{};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
        barrier.Flags = flags;
        barrier.UAV.pResource = resource;
        return barrier;
    }
};
class ResourceFactory;
class GPUResourceKey
{
    friend class ResourceFactory;
    GPUResourceKey() noexcept
    {
    }
};

class GPUResource : public ComResource<ID3D12Resource>
{
  public:
    ~GPUResource() noexcept = default;
    GPUResource() noexcept = default;
    GPUResource(GPUResourceKey, ComResource &&other, D3D12_RESOURCE_STATES initial_state,
                std::uint32_t subresource_count) noexcept;
    GPUResource(GPUResource &&other) noexcept = default;
    GPUResource(const GPUResource &other) noexcept = delete;
    auto operator=(const GPUResource &other) noexcept -> GPUResource & = delete;
    auto operator=(GPUResource &&other) noexcept -> GPUResource & = default;

    [[nodiscard]] std::vector<D3D12_RESOURCE_BARRIER> transition(D3D12_RESOURCE_STATES target_state) noexcept;

    [[nodiscard]] std::optional<D3D12_RESOURCE_BARRIER> transition_subresource(
        std::uint32_t subresource_index, D3D12_RESOURCE_STATES target_state) noexcept;

    [[nodiscard]] std::vector<D3D12_RESOURCE_BARRIER> transition_subresource(
        std::uint32_t subresource_index, std::uint32_t count, D3D12_RESOURCE_STATES target_state) noexcept;

  private:
    void try_unify(D3D12_RESOURCE_STATES target_state) noexcept;

    D3D12_RESOURCE_STATES unified_state_{invalid_state};
    std::unique_ptr<D3D12_RESOURCE_STATES[]> resource_states_;
    std::uint32_t subresource_count_;
};
} // namespace d3d12
