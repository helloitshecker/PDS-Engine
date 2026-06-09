#include"Window.hpp"
#include <SDL3/SDL.h>
#include "../Core/Logger.hpp"
namespace PDE {
	bool Window_Create(Window* window, int width, int height, const char* title)
	{
		if (!SDL_Init(SDL_INIT_VIDEO)) {
			Log(LogLevel::ERROR, SDL_GetError());
			return false;
		}

		window->handle = SDL_CreateWindow(title, width, height,0);
		if (!window->handle) {
			Log(LogLevel::ERROR, SDL_GetError());
			SDL_Quit();
			return false;
		}

		window->width = width;
		window->height = height;
		window->running = true;

		Log(LogLevel::INFO, "Window created succesfully");
		return true;
	}

	void Window_Destroy(Window* window)
	{
		if (window->handle)
		{
			SDL_DestroyWindow(window->handle);
			window->handle = nullptr;
		}

		SDL_Quit();
		Log(LogLevel::INFO, "Window destroyed");
	}

	void Window_PollEvents(Window* window)
	{
		SDL_Event event;

		while (SDL_PollEvent(&event)) {
			switch (event.type) {
			case SDL_EVENT_QUIT:
				window->running = false;
				break;

			default:
				break;
			}
		}
	}

	bool Window_IsRunning(const Window* window)
	{
		return window->running;
	}



	
}