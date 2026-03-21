#pragma once

void PLogCreate();
void PLogDestroy();

void PLogBroadcast(const char* level, const char* fmt, ...);

#define PLOG_INFO(...)  PLogBroadcast("INFO", __VA_ARGS__)
#define PLOG_WARN(...)  PLogBroadcast("WARN", __VA_ARGS__)
#define PLOG_ERROR(...) PLogBroadcast("ERROR", __VA_ARGS__)