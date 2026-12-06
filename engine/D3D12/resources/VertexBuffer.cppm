/* SPDX-License-Identifier: Apache-2.0 */

/**
 * @file    VertexBuffer.cppm
 * @brief
 *
 * @date    29/11/2026
 *
 * @copyright Copyright (c) 2026 The Project Contributors
 */
module;
#include <d3d12.h>
export module d3d12.resources:vertex_buffer;
import :gpu_resource;

export namespace d3d12
{
class VertexBuffer : public GPUResource
{
public:
    using GPUResource::GPUResource;
    [[nodiscard]] D3D12_VERTEX_BUFFER_VIEW view() noexcept;
};
} // namespace d3d12