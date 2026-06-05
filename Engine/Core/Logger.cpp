#include "Logger.hpp"
#include <cstdio>
namespace PDE {
    void Log(LogLevel level, const char* message){
        switch(level){

            case LogLevel::INFO:
                std::fprintf(stdout,"\033[92m[INFO ]\033[0m %s\n",message);
                break;

            case LogLevel::DEBUG:
                std::fprintf(stdout,"\033[96m[DEBUG]\033[0m %s\n",message);
                break;

            case LogLevel::WARN:
                std::fprintf(stdout,"\033[93m[WARN ]\033[0m %s\n",message);
                break;

            case LogLevel::ERROR:
                std::fprintf(stderr,"\033[91m[ERROR]\033[0m %s\n",message);
                break;

            case LogLevel::FATAL:
                std::fprintf(stderr,"\033[31m[FATAL]\033[0m %s\n",message);
                break;
        }
    }
}
