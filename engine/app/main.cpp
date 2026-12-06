#include <DirectXMath.h>
#include <Windows.h>
#include <filesystem>
#include <memory>
#include <wrl/client.h>
import core.log;
import platform.window;
import core.last_error;
import d3d12.context;
import d3d12.resources;
import d3d12.descriptor_heap;
import d3d12.utils;
import d3d12.pipeline;
import d3d12.swapchain;
import assets.obj_parser;
import render.renderer;
import core.types;
using Microsoft::WRL::ComPtr;
using namespace DirectX;

constexpr std::uint32_t buffer_count = 2;

int main()
{
    core::diagnostics::Logger::instance().register_sink(std::make_unique<core::diagnostics::ConsoleSink>());

    auto window = core::Window::create(L"Yay window!!", L"some bs class name for my klein Fenster");
    window.show();

    wchar_t exe_path[MAX_PATH];
    GetModuleFileNameW(nullptr, exe_path, MAX_PATH);
    std::filesystem::path cube_path(exe_path);
    cube_path = cube_path.parent_path().parent_path().parent_path() / "models\\Torus.obj";

    auto mesh_data = assets::ObjParser::parse(cube_path);
    render::Renderer renderer = render::Renderer::create(window.native_handle(), window.get_width(),
                                                         window.get_height(), buffer_count, mesh_data.vertices, mesh_data.indices);

    MSG msg;
    bool is_running = true;

    static auto start_time = std::chrono::steady_clock::now();
    static auto last_frame_time = start_time;
    std::vector<render::RenderItem> render_items;
    render_items.push_back(render::RenderItem{.position = {-2.F, 0.F, 0.F},
                                              .rotation = {},
                                              .scale = {1.F, 1.F, 1.F},
                                              .id = 0,
                                              .vb_offset = 0,
                                              .ib_offset = 0,
                                              .index_count = mesh_data.indices.size()});
    render_items.push_back(render::RenderItem{.position = {2.F, 0.F, 0.F},
                                              .rotation = {},
                                              .scale = {1.F, 1.F, 1.F},
                                              .id = 1,
                                              .vb_offset = 0,
                                              .ib_offset = 0,
                                              .index_count = mesh_data.indices.size()});
    while (is_running)
    {
#pragma region os_events
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
            {
                is_running = false;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (!is_running)
        {
            break;
        }
#pragma endregion
#pragma region update
        auto frame_time = std::chrono::steady_clock::now();

        float time = std::chrono::duration<float>(frame_time - last_frame_time).count();
        last_frame_time = frame_time;
        XMVECTOR eye = XMVectorSet(0.0f, 2.0f, -8.0f, 1.0f);
        XMVECTOR target = XMVectorSet(0.0f, 0.0f, 0.0f, 1.0f);
        XMVECTOR up = XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);
        XMMATRIX view = XMMatrixLookAtLH(eye, target, up);
        float aspect = static_cast<float>(window.get_width()) / static_cast<float>(window.get_height());
        XMMATRIX proj = XMMatrixPerspectiveFovLH(XMConvertToRadians(60), aspect, 0.1f, 100.0f);
        XMFLOAT4X4 view_proj;
        XMStoreFloat4x4(&view_proj, XMMatrixTranspose(view * proj));

        std::vector<render::ObjectConstants> constants;
        auto rot_speed = XMConvertToRadians(45.f);
        for (auto &item : render_items)
        {
            XMVECTOR zero = XMVectorZero();
            XMVECTOR scale = XMLoadFloat3(&item.scale);
            XMVECTOR pos = XMLoadFloat3(&item.position);
            XMVECTOR rot;
            if (item.id == 0)
            {
                rot = XMLoadFloat3(&item.rotation) +
                      XMVECTOR{.m128_f32 = {rot_speed * time, rot_speed * time, rot_speed * time, 0.f}};
            }
            else
            {
                rot = XMLoadFloat3(&item.rotation) -
                               XMVECTOR{.m128_f32 = {rot_speed * time, rot_speed * time, rot_speed * time, 0.f}};
            }
            XMStoreFloat3(&item.rotation, rot);
            auto world_matrix =
                XMMatrixAffineTransformation(scale, zero, XMQuaternionRotationRollPitchYawFromVector(rot), pos);
            XMFLOAT4X4 world;
            XMStoreFloat4x4(&world, XMMatrixTranspose(world_matrix));

            constants.push_back({world});
        }
        renderer.update_constant_buffer(constants.data(), 0,
                                        constants.size() * render::calc_cb_size(sizeof(render::ObjectConstants)));
#pragma endregion
        renderer.draw(render_items, view_proj, std::chrono::duration<float>(start_time - frame_time).count());
    }
    core::diagnostics::Logger::instance().flush();
}
