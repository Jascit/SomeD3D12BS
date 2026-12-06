/* SPDX-License-Identifier: Apache-2.0 */

/**
 * @file    Context.cppm
 * @brief
 *
 * @date    31/10/2026
 *
 * @copyright Copyright (c) 2026 The Project Contributors
 */
module;
#include <d3d12.h>
#include <dxgi1_6.h>
export module d3d12.context;
export import :command_queue;
export import :device;
export import :factory;
export import :fence;

export namespace d3d12
{
class Context
{
  public:
    [[nodiscard]] static auto create() noexcept -> Context;
    [[nodiscard]] const Device& device() const noexcept;
    [[nodiscard]] const Factory& factory() const noexcept;
    [[nodiscard]] const CommandQueue& queue() const noexcept;
    [[nodiscard]] Device& device() noexcept;
    [[nodiscard]] Factory& factory() noexcept;
    [[nodiscard]] CommandQueue& queue() noexcept;
    explicit operator bool() const noexcept;

  private:
    Factory factory_;
    Device device_;
    CommandQueue command_queue_;
};
} // namespace d3d12
