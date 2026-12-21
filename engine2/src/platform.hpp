#pragma once
#define SDL_MAIN_HANDLED
#ifdef TIDE_NATIVE
// Shared key names also keep the serialized bindings compatible with SDL2.
#define SDL_ENABLE_OLD_NAMES
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#else
#include <SDL.h>
#endif
