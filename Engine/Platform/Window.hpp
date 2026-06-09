#pragma once

struct  SDL_Window;

namespace  PDE {
    struct Window {
        SDL_Window* handle = nullptr;

        int width = 0;
        int height = 0;

        bool running = false;
    };

    bool Window_Create(Window* window , int width , int height , const char* title);

    void Window_Destroy(Window* window);
    void Window_PollEvents(Window* window);
    bool Window_IsRunning(const Window* window);
}
