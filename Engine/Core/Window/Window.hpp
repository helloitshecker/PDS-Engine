#pragma once

#include <Engine/Core/Types.hpp>
#include <Engine/Core/Memory/Memory.hpp>

struct PWindow;
struct PWindowCreateInfo;

struct PWindow {
    void* handle;
    i32 width;
    i32 height;
    bool should_close;
};

struct PWindowCreateInfo {
    const wchar_t* title;
    i32 width;
    i32 height;
    PMemoryArena* arena;
};

PWindow*    PWindowCreate(const PWindowCreateInfo* create_info);
void        PWindowDestroy(PWindow* window);
void        PWindowPollEvents(PWindow* window);