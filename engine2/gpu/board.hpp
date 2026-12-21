#pragma once
#include <cstdint>

// Keep SDL2 and SDL3 types and ownership on opposite sides of this boundary.
// Both storage buffer layouts are multiples of a 16-byte shader register.
namespace tide::board {
constexpr int columns = 64, rows = 44, cells = columns * rows, capacity = 4096;
constexpr int width = columns * 16, height = rows * 16;
// Preserve the two feature bits for bridges and wrecks in the same GPU register.
constexpr float feature(int region, float state) { return float(region * 4) + state; }
struct Tile {
    float kind, visible, altitude, feature;
};
struct Contact {
    float x, y, size, relation, red, green, blue, selected;
};
static_assert(sizeof(Tile) == 16 && sizeof(Contact) == 32);
#ifdef TIDE_NATIVE
using Output = uint32_t; // Color attachment in the shared renderer
#else
using Output = unsigned char *; // SDL2 compatibility module ABI
#endif
struct API {
    const char *(*driver)();
    bool (*render)(const Tile *, const Contact *, int, Output);
    const char *(*error)();
    void (*close)();
};
using Load = const API *(*)();
} // namespace tide::board
#ifdef TIDE_NATIVE
extern "C" const tide::board::API *tideline_chart_v1();
#endif
