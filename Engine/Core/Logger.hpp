#pragma once

namespace PDE {
    enum class LogLevel {
        DEBUG,
        INFO,
        WARN,
        ERROR,
        FATAL
    };

    void Log(LogLevel level , const char* message);
}