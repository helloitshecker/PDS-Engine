#pragma once

#include <Engine/Core/Types.hpp>

struct PMemoryArena {
    void* base;
    u64 size;
    u64 offset;
};

PMemoryArena*   PMemoryArenaCreate(u64 size);
void            PMemoryArenaDestroy(PMemoryArena* arena);

void*           PMemoryArenaAlloc(PMemoryArena* arena, u64 size);
void*           PMemoryArenaAllocAligned(PMemoryArena* arena, u64 size, u64 alignment);

void            PMemoryArenaReset(PMemoryArena* arena);