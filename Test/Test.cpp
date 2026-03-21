#include <Engine/Core/Memory/Memory.hpp>
#include <Engine/Core/Window/Window.hpp>
#include <print>
#include <Engine/Core/Logger/Logger.hpp>

constexpr u64 PDS_MEMORY_ARENA_COMMON_SIZE = 8192;

int main(int argc, char* argv[]) {

#ifndef NDEBUG
    PLogCreate();
#endif

    PLOG_INFO("Welcome to PDS Engine ;)");

    PMemoryArena* arena = PMemoryArenaCreate(PDS_MEMORY_ARENA_COMMON_SIZE);

    const PWindowCreateInfo windowCreateInfo {
        .title = L"PDS Engine Demo",
        .width = 1280,
        .height = 720,
        .arena = arena
    };

    PWindow* window = PWindowCreate(&windowCreateInfo);

    if (!window) {
        PLOG_ERROR("Window Creation Failed!");
    }

    while (!window->should_close) {
        PWindowPollEvents(window);
    }

    PWindowDestroy(window);
    PMemoryArenaDestroy(arena);
#ifndef NDEBUG
    PLogDestroy();
#endif
}