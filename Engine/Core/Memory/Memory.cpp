#include "Memory.hpp"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

constexpr u64 PDS_DEFAULT_ALIGNMENT = 8;

static u64 PDS_AlignForward(u64 ptr, u64 align) {
    const u64 mask = align - 1;
    return (ptr + mask) & ~mask;
}

PMemoryArena* PMemoryArenaCreate(u64 size) {
    auto* arena = static_cast<PMemoryArena *>(VirtualAlloc(nullptr, sizeof(PMemoryArena), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    if (!arena) {
        return nullptr;
    }

    arena->base = VirtualAlloc(nullptr, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!arena->base) {
        return nullptr;
    }

    arena->size = size;
    arena->offset = 0;

    return arena;
}

void PMemoryArenaDestroy(PMemoryArena* arena) {
    VirtualFree(arena->base, 0, MEM_RELEASE);
    arena->base = nullptr;
    arena->size = 0;
    arena->offset = 0;
    VirtualFree(arena, 0, MEM_RELEASE);
}

void* PMemoryArenaAlloc(PMemoryArena* arena, u64 size) {
    return PMemoryArenaAllocAligned(arena, size, PDS_DEFAULT_ALIGNMENT);
}

void* PMemoryArenaAllocAligned(PMemoryArena* arena, u64 size, u64 alignment) {

    // alignment must be power of 2
    if ((alignment & (alignment - 1)) != 0) {
        return nullptr;
    }

    const u64 current = reinterpret_cast<u64>(arena->base) + arena->offset;
    const u64 aligned = PDS_AlignForward(current, alignment);

    const u64 new_offset = (aligned - reinterpret_cast<u64>(arena->base)) + size;

    if (new_offset > arena->size) {
        return nullptr;
    }

    arena->offset = new_offset;

    return reinterpret_cast<void *>(aligned);
}

void PMemoryArenaReset(PMemoryArena* arena) {
    if (!arena) return;
    arena->offset = 0;
}