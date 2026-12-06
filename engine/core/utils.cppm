/* SPDX-License-Identifier: Apache-2.0 */

/**
 * @file    utils.cppm
 * @brief
 *
 * @date    15/11/2026
 *
 * @copyright Copyright (c) 2026 The Project Contributors
 */
module;
#include <atomic>
#include <cstdint>
export module core.utils;

export namespace core
{
namespace detail
{
std::uint32_t next_type_id() noexcept
{
    static std::atomic<std::uint32_t> type_id{0};
    return type_id.fetch_add(1, std::memory_order_acq_rel);
}
} // namespace detail

template <typename T> constexpr std::uint32_t type_id() noexcept
{
    static const std::uint32_t id = detail::next_type_id();
    return id;
}
} // namespace core
