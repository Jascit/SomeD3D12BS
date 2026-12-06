/* SPDX-License-Identifier: Apache-2.0 */

/**
 * @file    ResourceFactory.cppm
 * @brief
 *
 * @date    31/10/2026
 *
 * @copyright Copyright (c) 2026 The Project Contributors
 */
module;
#include <cstdint>
#include <d3d12.h>
export module d3d12.resources:resource_factory;
import :texture_2d;
import :render_target;
import :depth_stencil;
import :upload_buffer;
import :vertex_buffer;
import :index_buffer;

export namespace d3d12
{
struct BufferDesc
{
    std::uint64_t total_bytes = 0;
    const char *name = nullptr;
};
using ConstantBuffer = GPUResource;
class ResourceFactory
{
  public:
    [[nodiscard]] static ResourceFactory create(ID3D12Device *device) noexcept;
    [[nodiscard]] static GPUResource adopt(ComResource<ID3D12Resource> &&resource,
                                           D3D12_RESOURCE_STATES current_state) noexcept;
    [[nodiscard]] DepthStencil create_depth_stencil(const DepthStencilDesc &desc) noexcept;
    [[nodiscard]] UploadBuffer create_upload_buffer(const BufferDesc &desc) noexcept;
    [[nodiscard]] RenderTarget create_render_target(const RenderTargetDesc &desc) noexcept;
    [[nodiscard]] Texture2D create_texture_2d(const Texture2DDesc &desc) noexcept;
    [[nodiscard]] VertexBuffer create_vertex_buffer(const BufferDesc &desc) noexcept;
    [[nodiscard]] IndexBuffer create_index_buffer(const BufferDesc &desc) noexcept;
    [[nodiscard]] ConstantBuffer create_constant_buffer(const BufferDesc &desc) noexcept;

  private:
    ID3D12Device *device_{};
};
} // namespace d3d12