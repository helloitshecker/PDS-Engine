#include <Engine/Core/Logger.hpp>
#include <Engine/Core/Asserts.hpp>
int main() {

    PDE::Log(PDE::LogLevel::DEBUG,"you noob");
    PDE::Log(PDE::LogLevel::INFO,"you noob");
    PDE::Log(PDE::LogLevel::WARN,"you noob");
    PDE::Log(PDE::LogLevel::ERROR,"you noob");
    PDE::Log(PDE::LogLevel::FATAL,"you noob");

    PDE_ASSERT("you noob");
    PDE_ASSERT(false);
}