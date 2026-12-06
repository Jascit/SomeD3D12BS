/* SPDX-License-Identifier: Apache-2.0 */

/**
 * @file    types.cppm
 * @brief
 *
 * @date    29/11/2026
 *
 * @copyright Copyright (c) 2026 The Project Contributors
 */
module;
#include <cstdint>
export module core.types;

export namespace core
{
struct Float3
{
    float x;
    float y;
    float z;
};
struct Float2
{
    float x;
    float y;
};

using position_t = Float3;
using normal_t = Float3;
using textcoord_t = Float2;
using vertex_index = std::uint32_t;

struct Vertex
{
    position_t position;
    normal_t normal;
    textcoord_t textcoord;
};

using entity_type = std::uint32_t;

} // namespace core
