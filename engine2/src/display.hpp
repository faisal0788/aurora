#pragma once
#include "platform.hpp"
#ifdef TIDE_NATIVE
#include <SDL3_ttf/SDL_ttf.h>
#include "../gpu/window.hpp"
#include "../gpu/commands.hpp"
#else
#include <SDL_ttf.h>
#include <SDL_opengl.h>
#endif

namespace tide {
inline void presentFrame(SDL_Window *window) {
#ifdef TIDE_NATIVE
    (void)window;
    gpu::screen.display();
#else
    SDL_GL_SwapWindow(window);
#endif
}
inline void drawableSize(SDL_Window *window, int &width, int &height) {
#ifdef TIDE_NATIVE
    (void)window;
    gpu::screen.dimensions(width, height);
#else
    SDL_GL_GetDrawableSize(window, &width, &height);
#endif
}
inline SDL_Surface *convertSurface(SDL_Surface *source, Uint32 format) {
#ifdef TIDE_NATIVE
    return SDL_ConvertSurface(source, static_cast<SDL_PixelFormat>(format));
#else
    return SDL_ConvertSurfaceFormat(source, format, 0);
#endif
}
inline bool windowEvent(const SDL_Event &e) {
#ifdef TIDE_NATIVE
    return e.type >= SDL_EVENT_WINDOW_FIRST && e.type <= SDL_EVENT_WINDOW_LAST;
#else
    return e.type == SDL_WINDOWEVENT;
#endif
}
inline bool windowEvent(const SDL_Event &e, Uint32 type) {
#ifdef TIDE_NATIVE
    return e.type == type;
#else
    return windowEvent(e) && e.window.event == type;
#endif
}
inline SDL_Keycode keyCode(const SDL_Event &e) {
#ifdef TIDE_NATIVE
    return e.key.key;
#else
    return e.key.keysym.sym;
#endif
}
inline SDL_Keymod modifiers(const SDL_Event &e) {
#ifdef TIDE_NATIVE
    return e.key.mod;
#else
    return SDL_Keymod(e.key.keysym.mod);
#endif
}
} // namespace tide
