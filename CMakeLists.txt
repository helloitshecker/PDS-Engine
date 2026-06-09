cmake_minimum_required(VERSION 3.10)

project(PDS_Engine)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_C_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(BUILD_SHARED_LIBS ON)

find_package(Vulkan REQUIRED)
find_package(SDL3 REQUIRED CONFIG COMPONENTS SDL3-shared)

include_directories(${CMAKE_SOURCE_DIR})

add_library(Engine STATIC
        Engine/platform/Window.cpp
        Engine/platform/Window.hpp
        Engine/Core/Memory.cpp
        Engine/Core/Memory.hpp
        Engine/Core/Types.hpp
        Engine/renderer/Renderer.cpp
        Engine/renderer/Renderer.hpp
        Engine/Core/Logger.cpp
        Engine/Core/Logger.hpp
        Engine/Core/Asserts.hpp
        Engine/platform/Filesystem.cpp
        Engine/platform/Filesystem.hpp
        Engine/Shader/GLSL/Compiler.cpp
        Engine/Shader/GLSL/Compiler.hpp
)

target_link_libraries(Engine PUBLIC 
    Vulkan::Vulkan
    SDL3::SDL3-shared
)

add_executable(Test
    Test/Test.cpp
)

target_link_libraries(Test PRIVATE Engine)
