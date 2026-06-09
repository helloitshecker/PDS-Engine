#include <Engine/Core/Logger.hpp>
#include <Engine/Core/Asserts.hpp>
#include <Engine/Platform/Window.hpp>
int main() {

    PDE::Log(PDE::LogLevel::DEBUG,"you noob");
    PDE::Log(PDE::LogLevel::INFO,"you noob");
    PDE::Log(PDE::LogLevel::WARN,"you noob");
    PDE::Log(PDE::LogLevel::ERROR,"you noob");
    PDE::Log(PDE::LogLevel::FATAL,"you noob");

    PDE_ASSERT("you noob");

    PDE::Window window{};

    if (!PDE::Window_Create(&window, 800, 600, "PDS Engine")) {
        return -1;
    }

    while (PDE::Window_IsRunning(&window)) {
        PDE::Window_PollEvents(&window);
    }

    PDE::Window_Destroy(&window);

    return 0;
    
}