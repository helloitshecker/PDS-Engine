#include "Filesystem.hpp"
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <Engine/Core/Logger/Logger.hpp>

bool PFileReadAll(const char* path, PFile* out, PMemoryArena* arena) {

    const HANDLE file = CreateFileA(
        path,
        GENERIC_READ,
        FILE_SHARE_READ,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );

    if (file == INVALID_HANDLE_VALUE) {
        PLOG_ERROR("Failed to open file: %s", path);
        return false;
    }

    LARGE_INTEGER size;
    if (!GetFileSizeEx(file, &size)) {
        PLOG_ERROR("Failed to get file size: %s", path);
        CloseHandle(file);
        return false;
    }

    void* data = PMemoryArenaAlloc(arena, size.QuadPart);
    if (!data) {
        PLOG_ERROR("Failed to allocate memory for file: %s", path);
        CloseHandle(file);
        return false;
    }

    DWORD read_bytes = 0;
    if (!ReadFile(file, data, static_cast<DWORD>(size.QuadPart), &read_bytes, nullptr)) {
        PLOG_ERROR("Failed to read file: %s", path);
        CloseHandle(file);
        return false;
    }

    CloseHandle(file);

    out->data = data;
    out->size = read_bytes;

    PLOG_INFO("Loaded file: %s (%llu bytes)", path, read_bytes);

    return true;
}


PFile* PFileReadAll(const char* path, PMemoryArena* arena) {
    auto* file = static_cast<PFile *>(PMemoryArenaAlloc(arena, sizeof(PFile)));
    if (!file) {
        PLOG_ERROR("Failed to allocate memory for \"%s\"", path);
        return nullptr;
    }

    if (!PFileReadAll(path, file, arena)) {
        return nullptr;
    }

    return file;
}