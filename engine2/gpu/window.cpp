#include "window.hpp"
#include "commands.hpp"
#include <iostream>
#include <stdexcept>
#include <string>

namespace tide::gpu {
Window screen;
static void fail(const char *what) {
    throw std::runtime_error(std::string(what) + ": " + SDL_GetError());
}
void Window::create(bool hidden, int w, int h) {
    headless = hidden;
    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN;
    if (!headless)
        flags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;
    handle = SDL_CreateWindow("Aurora 2.0  /  Tideline", w, h, flags);
    if (!handle)
        fail("Window creation");
#if defined(__APPLE__)
    constexpr auto format = SDL_GPU_SHADERFORMAT_MSL;
    constexpr auto api = "metal";
#elif defined(_WIN32)
    constexpr auto format = SDL_GPU_SHADERFORMAT_DXIL;
    constexpr auto api = "direct3d12";
#else
    constexpr auto format = SDL_GPU_SHADERFORMAT_SPIRV;
    constexpr auto api = "vulkan";
#endif
    gpu = SDL_CreateGPUDevice(format, SDL_getenv("TIDELINE_GPU_DEBUG") != nullptr, api);
    if (!gpu)
        fail("SDL3 GPU device creation");
    if (!headless) {
        claimed = SDL_ClaimWindowForGPUDevice(gpu, handle);
        if (!claimed)
            fail("SDL3 GPU swapchain");
        SDL_ShowWindow(handle);
    }
    if (!SDL_GetWindowSizeInPixels(handle, &w, &h))
        fail("Window size");
    device::init(gpu, claimed ? handle : nullptr, w, h);
    started = true;
    viewportSize(w, h);
    std::cout << "Battlefield | SDL3 GPU | " << driver() << " | "
              << SDL_GetStringProperty(SDL_GetGPUDeviceProperties(gpu), SDL_PROP_GPU_DEVICE_NAME_STRING,
                                       "default adapter")
              << std::endl;
}
void Window::dimensions(int &w, int &h) {
    int x = 0, y = 0;
    if (SDL_GetWindowSizeInPixels(handle, &x, &y) && x > 0 && y > 0) {
        w = x;
        h = y;
        device::resize(w, h);
        viewportSize(w, h);
    }
}
const char *Window::driver() const {
    return SDL_GetGPUDeviceDriver(gpu);
}
void Window::display() {
    if (claimed)
        device::present();
    else
        device::flush();
}
void Window::destroy() {
    if (started) {
        resetCommands();
        device::shutdown();
    }
    if (claimed)
        SDL_ReleaseWindowFromGPUDevice(gpu, handle);
    if (gpu)
        SDL_DestroyGPUDevice(gpu);
    if (handle)
        SDL_DestroyWindow(handle);
    *this = Window{};
}
} // namespace tide::gpu
