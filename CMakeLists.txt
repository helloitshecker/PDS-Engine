cmake_minimum_required(VERSION 3.10)

project(PDS_Engine)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_C_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(BUILD_SHARED_LIBS ON)

find_package(Vulkan REQUIRED)

include_directories(${CMAKE_SOURCE_DIR})

add_library(Engine STATIC
        Engine/Core/Window/Window.cpp
        Engine/Core/Window/Window.hpp
        Engine/Core/Memory/Memory.cpp
        Engine/Core/Memory/Memory.hpp
        Engine/Core/Types.hpp
        Engine/Core/Renderer/Renderer.cpp
        Engine/Core/Renderer/Renderer.hpp
        Engine/Core/Logger/Logger.cpp
        Engine/Core/Logger/Logger.hpp
        Engine/Core/Filesystem/Filesystem.cpp
        Engine/Core/Filesystem/Filesystem.hpp
        Engine/Shader/GLSL/Compiler.cpp
        Engine/Shader/GLSL/Compiler.hpp
)

add_executable(Test WIN32
    Test/Test.cpp
)

target_link_libraries(Engine PUBLIC Vulkan::Vulkan PRIVATE ${Vulkan_INCLUDE_DIR}/../Lib/shaderc_shared.lib)
target_link_libraries(Test PUBLIC Engine)
target_link_options(Test PRIVATE "/ENTRY:mainCRTStartup")