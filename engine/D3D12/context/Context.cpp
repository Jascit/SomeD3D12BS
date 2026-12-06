/* SPDX-License-Identifier: Apache-2.0 */

/**
 * @file    Context.cpp
 * @brief
 *
 * @date    31/10/2026
 *
 * @copyright Copyright (c) 2026 The Project Contributors
 */
module;
#include <d3d12.h>
#include <dxgi1_6.h>
#include <memory>
#include <type_traits>
#include <wrl/client.h>
module d3d12.context;
import d3d12.com_resource;
import core.log;

using Microsoft::WRL::ComPtr;
using namespace d3d12;

namespace
{

[[nodiscard]] auto create_high_perf_device(IDXGIFactory6 *factory, ID3D12Device **device) noexcept -> HRESULT
{
    ComPtr<IDXGIAdapter1> adapter;
    HRESULT result = S_OK;
    for (UINT adapter_index = 0;
         factory->EnumAdapterByGpuPreference(adapter_index, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,
                                             IID_PPV_ARGS(&adapter)) != DXGI_ERROR_NOT_FOUND;
         ++adapter_index)
    {
        DXGI_ADAPTER_DESC1 desc;
        adapter->GetDesc1(&desc);

        if ((desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0U)
        {
            continue;
        }

        result = D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(device));
        if (SUCCEEDED(result))
        {
            return S_OK;
        }
    }
    return result;
}
} // namespace

// :device
auto Device::create(IDXGIFactory6 *factory, const char *name) noexcept -> Device
{
    Device device;
    HRESULT result = create_high_perf_device(factory, device.put());
    if (FAILED(result))
    {
        core::diagnostics::log_error("Failed to create device! Name: {}, HRESULT: {}", name,
                                     static_cast<std::uint32_t>(result));
        return {};
    }
    device.set_name(name);
    return device;
}

//: CommandQueue

auto CommandQueue::create(ID3D12Device *device, const char *name, D3D12_COMMAND_LIST_TYPE type,
                          D3D12_COMMAND_QUEUE_PRIORITY priority, D3D12_COMMAND_QUEUE_FLAGS flags) noexcept
    -> CommandQueue
{
    D3D12_COMMAND_QUEUE_DESC desc{};
    desc.Type = type;
    desc.Flags = flags;
    desc.Priority = priority;
    desc.NodeMask = 0;

    CommandQueue command_queue;
    HRESULT result = device->CreateCommandQueue(&desc, IID_PPV_ARGS(command_queue.put()));
    if (FAILED(result))
    {
        core::diagnostics::log_error("Failed to create command queue! HRESULT: 0x{:08X}", result);
        return {};
    }
    command_queue.set_name(name);
    command_queue.fence_ = Fence::create(device, "command_queue_fence");
    if (!command_queue.fence_)
    {
        return {};
    }
    return command_queue;
}

std::uint64_t CommandQueue::signal() noexcept
{
    return fence_.signal(get());
}

void CommandQueue::wait_cpu(std::uint64_t value) noexcept
{
    fence_.wait(value);
}

void CommandQueue::flush() noexcept
{
    fence_.wait(fence_.signal(get()));
}
Fence &CommandQueue::fence() noexcept
{
    return fence_;
}

// :Factory
auto Factory::create(const char *name) noexcept -> Factory
{
    Factory factory;
    HRESULT result = CreateDXGIFactory(IID_PPV_ARGS(factory.put()));
    if (FAILED(result))
    {
        core::diagnostics::log_error("Failed to create DXGI Factory! Name: {}, HRESULT: {}", name, result);
        return {};
    }
    factory.set_name(name);
    return factory;
}

Fence::~Fence() noexcept
{
    if (fence_event_)
    {
        CloseHandle(fence_event_);
    }
}

Fence::Fence(Fence &&other) noexcept
    : base(std::move(other)), fence_event_(std::exchange(other.fence_event_, nullptr)), fence_value_(other.fence_value_)
{
}
auto Fence::operator=(Fence &&other) noexcept -> Fence &
{
    if (this != &other)
    {
        if (fence_event_)
        {
            CloseHandle(fence_event_);
        }
        ComResource::operator=(std::move(other));
        fence_event_ = std::exchange(other.fence_event_, nullptr);
    }
    return *this;
}

Fence Fence::create(ID3D12Device *device, const char *name) noexcept
{
    Fence fence;
    HRESULT result = device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(fence.put()));
    if (FAILED(result))
    {
        core::diagnostics::log_error("Failed to create fence! Name: {}, HRESULT: 0x{:08X}", name,
                                     static_cast<std::uint32_t>(result));
        return {};
    }
    fence.fence_event_ = CreateEventA(nullptr, 0, 0, nullptr);
    fence.set_name(name);
    return fence;
}
std::uint64_t Fence::last_signaled_value() const noexcept
{
    return fence_value_;
}

std::uint64_t Fence::completed_value() const noexcept
{
    return interface_->GetCompletedValue();
}

bool Fence::is_complete(std::uint64_t value) noexcept
{
    return interface_->GetCompletedValue() >= value;
}

std::uint64_t Fence::signal(ID3D12CommandQueue *command_queue) noexcept
{
    const auto value = ++fence_value_;
    command_queue->Signal(interface_.Get(), value);
    return value;
}

void Fence::wait(std::uint64_t value) noexcept
{
    if (is_complete(value))
        return;
    if (SUCCEEDED(interface_->SetEventOnCompletion(value, fence_event_)))
    {
        WaitForSingleObject(fence_event_, INFINITE);
    }
}

auto Context::create() noexcept -> Context
{
    Context context;
    context.factory_ = Factory::create("main_factory");
    context.device_ = Device::create(context.factory_.get(), "main_device");
    context.command_queue_ = CommandQueue::create(context.device_.get(), "graphics_command_queue");
    return context;
}

const Device &Context::device() const noexcept
{
    return device_;
}

const Factory &Context::factory() const noexcept
{
    return factory_;
}

const CommandQueue &Context::queue() const noexcept
{
    return command_queue_;
}
Device &Context::device() noexcept
{
    return device_;
}

Factory &Context::factory() noexcept
{
    return factory_;
}

CommandQueue &Context::queue() noexcept
{
    return command_queue_;
}

Context::operator bool() const noexcept
{
    if (!device_ || !command_queue_ || !factory_)
    {
        return false;
    }
    return true;
}