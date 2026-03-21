#include "Logger.hpp"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <cstdio>
#include <cstdarg>

static HANDLE g_console = nullptr;

void PLogCreate() {
    AllocConsole();

    FILE* f;    
    freopen_s(&f, "CONOUT$", "w", stdout);
    freopen_s(&f, "CONOUT$", "w", stderr);

    g_console = GetStdHandle(STD_OUTPUT_HANDLE);

    SetConsoleTitleA("PDS Debug Console");
}

void PLogDestroy() {
    FreeConsole();
}

void PLogBroadcast(const char* level, const char* fmt, ...) {

    char buffer[2048];

    va_list args;
    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);

    char final[2200];
    snprintf(final, sizeof(final), "[%s] %s\n", level, buffer);

    DWORD written;
    WriteConsoleA(g_console, final, (DWORD)strlen(final), &written, nullptr);
}