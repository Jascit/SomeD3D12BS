/* SPDX-License-Identifier: Apache-2.0 */

/**
 * @file    assert.hpp
 * @brief
 *
 * @date    15/11/2026
 *
 * @copyright Copyright (c) 2026 The Project Contributors
 */
#pragma once
#include <format>
#include <source_location>
#include <string_view>

namespace core::diagnostics
{
[[noreturn]] void assert_failed(std::string_view expr, std::string_view msg, std::source_location loc) noexcept;
}

#ifndef CORE_ENABLE_ASSERTS
#ifdef NDEBUG
#define CORE_ENABLE_ASSERTS 0
#else
#define CORE_ENABLE_ASSERTS 1
#endif
#endif

#define ENGINE_ASSERT_IMPL(cond, ...)                                                                                  \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(cond)) [[unlikely]]                                                                                      \
        {                                                                                                              \
            ::core::diagnostics::assert_failed(#cond, std::format("" __VA_ARGS__), std::source_location::current());   \
        }                                                                                                              \
    } while (0)

#if CORE_ENABLE_ASSERTS
#define ENGINE_ASSERT(cond, ...) ENGINE_ASSERT_IMPL(cond, __VA_ARGS__)
#else
#define ENGINE_ASSERT(cond, ...) ((void)sizeof(!(cond)))
#endif

#define ENGINE_VERIFY(cond, ...) ENGINE_ASSERT_IMPL(cond, __VA_ARGS__)