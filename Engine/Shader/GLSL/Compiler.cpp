#include "Compiler.hpp"

#include <shaderc/shaderc.h>
#include <Engine/Core/Filesystem/Filesystem.hpp>
#include <Engine/Core/Logger/Logger.hpp>
#include <Engine/Core/Types.hpp>
#include <cstring>


bool PGLSLCompile(const char* path, const char* entry, i32 stage, PShaderBytecode* out, PMemoryArena* arena) {

    const PFile* file = PFileReadAll(path, arena);
    if (!file) {
        PLOG_ERROR("Invalid File Path \"%s\"", path);
        return false;
    }

    shaderc_compiler_t compiler = shaderc_compiler_initialize();
    shaderc_compile_options_t options = shaderc_compile_options_initialize();

    shaderc_compilation_result_t result = shaderc_compile_into_spv(
        compiler,
        static_cast<const char *>(file->data),
        file->size,
        static_cast<shaderc_shader_kind>(stage),
        path,
        entry,
        options
        );

    if (shaderc_result_get_compilation_status(result) != shaderc_compilation_status_success) {
        PLOG_ERROR("Failed to compile shader \"%s\"\nERROR: %s", path, shaderc_result_get_error_message(result));
        return false;
    }

    const u64 size = shaderc_result_get_length(result);
    const char* bytes = shaderc_result_get_bytes(result);

    void* data = PMemoryArenaAlloc(arena, size);
    std::memcpy(data, bytes, size);

    out->data = data;
    out->size = size;

    shaderc_result_release(result);
    shaderc_compile_options_release(options);
    shaderc_compiler_release(compiler);

    return true;
}

PShaderBytecode* PGLSLCompile(const char* path, const char* entry, i32 stage, PMemoryArena* arena) {
    auto* out = static_cast<PShaderBytecode *>(PMemoryArenaAlloc(arena, sizeof(PShaderBytecode)));
    if (!PGLSLCompile(path, entry, stage, out, arena)) return nullptr;
    else return out;
}