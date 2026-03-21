#pragma once

#include <Engine/Core/Types.hpp>
#include <Engine/Core/Memory/Memory.hpp>

constexpr i32 PSHADER_STAGE_VERTEX      = 0;
constexpr i32 PSHADER_STAGE_FRAGMENT    = 1;
constexpr i32 PSHADER_STAGE_COMPUTE     = 2;

struct PShaderBytecode {
    void* data;
    u64 size;
};

bool                PGLSLCompile(const char* path, const char* entry, i32 stage, PShaderBytecode* out, PMemoryArena* arena);
PShaderBytecode*    PGLSLCompile(const char* path, const char* entry, i32 stage, PMemoryArena* arena);