/* SPDX-License-Identifier: Apache-2.0 */

/**
 * @file    assert.cpp
 * @brief
 *
 * @date    15/11/2026
 *
 * @copyright Copyright (c) 2026 The Project Contributors
 */
#include <Windows.h>
#include <chrono>
#include <diagnostic/assert.hpp>
#include <format>
import core.log;
using namespace core::diagnostics;

void core::diagnostics::assert_failed(std::string_view expr, std::string_view msg, std::source_location loc) noexcept
{
    std::string text =
        msg.empty() ? std::format("Assertion failed: {}", expr) : std::format("Assertion failed: {} | {}", expr, msg);

    auto &logger = Logger::instance();
    logger.write(
        {.level = Level::Fatal, .message = text, .timestamp = std::chrono::system_clock::now(), .location = loc});

    logger.flush();
#ifdef _WIN32
    if (IsDebuggerPresent() != 0)
    {
        __debugbreak();
    }
#endif
    std::abort();
}