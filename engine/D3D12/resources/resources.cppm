/* SPDX-License-Identifier: Apache-2.0 */

/**
 * @file    resources.cppm
 * @brief
 *
 * @date    31/10/2026
 *
 * @copyright Copyright (c) 2026 The Project Contributors
 */

module;
#include <cstdint>
#include <d3d12.h>
#include <vector>
export module d3d12.resources;
export import :render_target;
export import :resource_factory;
export import :upload_buffer;
export import :depth_stencil;
export import :texture_2d;
export import :gpu_resource;
export import :vertex_buffer;
export import :index_buffer;
export import :gpu_resource;

export namespace d3d12
{
struct PlacedSubresourceFootprint
{
    std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> layouts;
    std::vector<std::uint32_t> row_counts;
    std::vector<std::uint64_t> row_sizes;
    std::uint32_t first_subresource = 0;
    std::uint64_t total_bytes = 0;
};

[[nodiscard]] auto get_copyable_footprints(ID3D12Device *device, const D3D12_RESOURCE_DESC &resource_desc,
                                           std::uint32_t subresource_index, std::uint32_t num_subresources,
                                           std::uint64_t buffer_offset) noexcept -> PlacedSubresourceFootprint;

constexpr std::uint32_t subresource_index(std::uint16_t mip, std::uint16_t array_slice, std::uint16_t plane,
                                          std::uint16_t mip_levels, std::uint16_t array_size) noexcept
{
    return (mip) + (array_slice * mip_levels) + (plane * mip_levels * array_size);
}
constexpr std::uint32_t subresource_count(std::uint16_t mip_levels, std::uint16_t array_size,
                                          std::uint16_t plane) noexcept
{
    return mip_levels * array_size * plane;
}
} // namespace d3d12