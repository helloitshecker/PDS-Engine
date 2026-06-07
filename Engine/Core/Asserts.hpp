#pragma once
#include <cstdio>

#include "Logger.hpp"

#if defined(_MSC_VER)
    #define PDE_DEBUG_BREAK() __debugbreak()
#elif defined(__GNUC__) || defined(_clang__)
    #define PDE_DEBUG_BREAK() __builtin_trap()
#else
    #define PDE_DEBUG_BREAK() (*(volatile int *)0 = 0)
#endif


namespace PDE {
    inline void AssertFailed(const char* expression , const char* file , int line) {
        Log(LogLevel::FATAL,"Assertion Failed");
        std::fprintf(stderr,"Expression: %s\n" "File: %s\n" "Line %d\n",expression,file,line);

        PDE_DEBUG_BREAK();
    }
}

#ifndef NDEBUG
   #define PDE_ASSERT(expr)                      \
        do                                       \
        {                                        \
            if (!(expr))                         \
            {                                    \
                PDE::AssertFailed(               \
                    #expr,                       \
                    __FILE__,                    \
                    __LINE__                     \
                );                               \
            }                                    \
        } while (0)
#else
    #define PDE_ASSERT(expr) ((void)0)
#endif