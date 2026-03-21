#pragma once

#include <Engine/Core/Types.hpp>
#include <Engine/Core/Memory/Memory.hpp>

struct PFile {
    void* data;
    u64   size;
};

bool    PFileReadAll(const char* path, PFile* out, PMemoryArena* arena);
PFile*  PFileReadAll(const char* path, PMemoryArena* arena);