#include <Engine/Core/Memory/Memory.hpp>
#include <Engine/Core/Window/Window.hpp>
#include <Engine/Core/Logger/Logger.hpp>
#include <Engine/Core/Renderer/Renderer.hpp>

constexpr u64 PDS_MEMORY_ARENA_COMMON_SIZE = 8192;

int main(int argc, char* argv[]) {

#ifndef NDEBUG
    PLogCreate();
#endif

    PLOG_INFO("Welcome to PDS Engine ;)");

    PMemoryArena* arena = PMemoryArenaCreate(PDS_MEMORY_ARENA_COMMON_SIZE);
    PLOG_INFO("Common Arena Allocator Initialized with Memory: %d bytes", arena->size);

    const PWindowCreateInfo windowCreateInfo {
        .title = L"PDS Engine Demo",
        .width = 1280,
        .height = 720,
        .arena = arena
    };

    PWindow* window = PWindowCreate(&windowCreateInfo);

    if (!window) {
        PLOG_ERROR("Window Creation Failed!");
        exit(EXIT_FAILURE);
    }

    PLOG_INFO("Window Created!");

    PRendererCreateInfo rendererCreateInfo {};
    rendererCreateInfo.window = window;
    rendererCreateInfo.arena = arena;

    PRenderer* renderer = PRendererCreate(&rendererCreateInfo);

    if (!renderer) {
        PLOG_ERROR("Renderer Creation Failed!");
        exit(EXIT_FAILURE);
    }

    PLOG_INFO("Renderer Created!");

    while (!window->should_close) {
        PWindowPollEvents(window);
        PRendererDraw(renderer);
    }

    PRendererDestroy(renderer);
    PWindowDestroy(window);
    PMemoryArenaDestroy(arena);
#ifndef NDEBUG
    PLogDestroy();
#endif
}