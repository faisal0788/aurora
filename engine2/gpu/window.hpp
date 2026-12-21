#pragma once
#include <SDL3/SDL.h>
#include "device.hpp"

namespace tide::gpu {
struct Window {
    SDL_Window *handle = nullptr;
    SDL_GPUDevice *gpu = nullptr;
    bool headless = false;
    bool claimed = false;
    bool started = false;
    void create(bool hidden, int w, int h);
    void destroy();
    void dimensions(int &w, int &h);
    void display();
    const char *driver() const;
};
extern Window screen;
} // namespace tide::gpu
