/* SPDX-License-Identifier: Apache-2.0 */

/**
 * @file    UploadBuffer.cppm
 * @brief
 *
 * @date    31/10/2026
 *
 * @copyright Copyright (c) 2026 The Project Contributors
 */
module;
#include <cstdint>
export module d3d12.resources:upload_buffer;
import :gpu_resource;

export namespace d3d12
{
using UploadBuffer = GPUResource;
} // namespace d3d12