cmake_minimum_required(VERSION 4.2)

add_library(Render STATIC)
target_link_libraries(Render PRIVATE CompileFlagsAllShitTogether)

target_sources(Render PRIVATE
        FrameManager.cpp
        PUBLIC
        FILE_SET CXX_MODULES FILES
        Renderer.cppm
        FrameManager.cppm)

target_link_libraries(Render PRIVATE Core D3D12)
