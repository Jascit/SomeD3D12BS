/* SPDX-License-Identifier: Apache-2.0 */

/**
 * @file    ComResource.cppm
 * @brief
 *
 * @date    26/10/2026
 *
 * @copyright Copyright (c) 2026 The Project Contributors
 */
module;

#include <d3d12.h>
#include <dxgi1_6.h>
#include <memory>
#include <string>
#include <type_traits>
#include <wrl/client.h>
export module d3d12.com_resource;
import d3d12.utils;
import core.log;
using Microsoft::WRL::ComPtr;

template <typename ComObj>
concept d3d12_object = std::derived_from<ComObj, ID3D12Object>;
template <typename ComObj>
concept dxgi_object = std::derived_from<ComObj, IDXGIObject>;

export namespace d3d12
{

template <typename ComObj> class ComResource
{
  protected:
    using interface_type = ComObj;
    using interface_pointer = interface_type *;

  public:
    ~ComResource() noexcept = default;
    ComResource() noexcept = default;
    ComResource(ComResource &&other) noexcept = default;
    ComResource(const ComResource &other) noexcept = delete;
    auto operator=(const ComResource &other) noexcept -> ComResource & = delete;
    auto operator=(ComResource &&other) noexcept -> ComResource & = default;

    explicit ComResource(ComPtr<ComObj> &&obj, const char *name) noexcept : interface_(std::move(obj))
    {
        set_name(name);
    };

    [[nodiscard]] auto get() const noexcept -> interface_type *
    {
        return interface_.Get();
    };

    [[nodiscard]] auto put() noexcept -> interface_type **
    {
        return interface_.ReleaseAndGetAddressOf();
    };

    auto operator->() const noexcept
    {
        return interface_.Get();
    };

    explicit operator bool() const noexcept
    {
        return interface_ != nullptr;
    };

    void set_name(const char *name) noexcept
    {
        if (interface_ == nullptr || name == nullptr)
            return;

        std::string_view view(name);
        std::wstring const wide_name = utils::to_wide(view);

        if constexpr (d3d12_object<ComObj>)
        {
            if (FAILED(interface_->SetName(wide_name.c_str())))
                core::diagnostics::log_warning("Failed to name object! Name: {}", name);
        }
        else if constexpr (dxgi_object<ComObj>)
        {
            HRESULT const narrow =
                interface_->SetPrivateData(WKPDID_D3DDebugObjectName, static_cast<UINT>(view.size()), view.data());

            HRESULT const wide = interface_->SetPrivateData(
                WKPDID_D3DDebugObjectNameW, static_cast<UINT>(wide_name.size() * sizeof(wchar_t)), wide_name.data());

            if (FAILED(narrow) || FAILED(wide))
            {
                core::diagnostics::log_warning("Failed to name object! Name: {}", name);
            }
        }
        else
        {
            static_assert(false, "Undefined type!");
        }
    }

    [[nodiscard]] auto get_name() const noexcept -> std::string
    {
        if (interface_ == nullptr)
            return {};

        UINT bytes = 0;
        if (SUCCEEDED(interface_->GetPrivateData(WKPDID_D3DDebugObjectNameW, &bytes, nullptr)) && bytes > 0)
        {
            std::wstring wide(bytes / sizeof(wchar_t), L'\0');
            if (FAILED(interface_->GetPrivateData(WKPDID_D3DDebugObjectNameW, &bytes, wide.data())))
                return {};
            while (!wide.empty() && wide.back() == L'\0')
                wide.pop_back();
            return utils::to_utf8(wide);
        }

        bytes = 0;
        if (SUCCEEDED(interface_->GetPrivateData(WKPDID_D3DDebugObjectName, &bytes, nullptr)) && bytes > 0)
        {
            std::string narrow(bytes, '\0');
            if (FAILED(interface_->GetPrivateData(WKPDID_D3DDebugObjectName, &bytes, narrow.data())))
                return {};
            while (!narrow.empty() && narrow.back() == '\0')
                narrow.pop_back();
            return narrow;
        }

        return {};
    }

  protected:
    ComPtr<interface_type> interface_;
};
} // namespace d3d12