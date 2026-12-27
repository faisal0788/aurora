#pragma once
#include "display.hpp"
#include "sim.hpp"
#include "climate.hpp"
#include <set>
#include <unordered_map>
#include <string>
namespace tide {
constexpr float Pi = 3.14159265359f;
// Paint is keyed to the seat, independent of both fleet and alliance.
// Lighter tints make small symbols legible over the dark radar.
constexpr unsigned PaintColors[MaxPlayers] = {0x0858f6, 0xf02b21, 0xb947f8, 0x17ce69,
                                              0xffbf0c, 0x0dc9dc, 0xff458e, 0xf1f3ee};
constexpr unsigned MarkColors[MaxPlayers] = {0x72bcff, 0xff735c, 0xcf8bff, 0x81e361,
                                             0xffce49, 0x38e1da, 0xff83b2, 0xf4f6f7};
struct Point {
    float x = 0, y = 0, z = 0;
};
inline Point operator+(Point a, Point b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}
inline Point operator-(Point a, Point b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
inline Point operator*(Point a, float f) {
    return {a.x * f, a.y * f, a.z * f};
}
inline Point center(int i) {
    return {cx(i) + .5f, cy(i) + .5f, 0};
}
struct Camera {
    float x = 11.5, y = 13.8f, turn = -.42f, tilt = .82f, zoom = 1;
    float w = 1280, h = 720, side = 258;
    float scale() const { return h / 14.f * zoom; }
    Point screen(Point p) const;
    Point ground(float px, float py) const;
    void pan(float dx, float dy);
    void clamp();
};
struct Color {
    float r = 0, g = 0, b = 0, a = 1;
    Color() = default;
    Color(unsigned c, float alpha = 1)
        : r(((c >> 16) & 255) / 255.f), g(((c >> 8) & 255) / 255.f), b((c & 255) / 255.f), a(alpha) {}
    Color(float r, float g, float b, float a) : r(r), g(g), b(b), a(a) {}
    Color lit(float f) const { return {r * f, g * f, b * f, a}; }
    Color alpha(float f) const { return {r, g, b, f}; }
};
struct Vertex {
    Point p;
    Color c;
};
struct Mesh {
    std::vector<Vertex> v;
    void tri(Point a, Point b, Point c, Color col);
    void quad(Point a, Point b, Point c, Point d, Color col);
    void draw() const;
};
// A body's recent path and the smoothed position and heading drawn from it,
// updated once per simulation tick.
struct Glide {
    static constexpr int Size = 24;
    std::array<Point, Size> path{};
    int head = 0, tick = -1, slot = 0, x = 0, y = 0;
    Point from, to;
    float yaw0 = 0, yaw1 = 0, goal = 0, spin = 0, hold = 0;
    void reset(Point p, float yaw);
    void advance(Point p, int window, float swing, float grip, const float *face);
    Point back(float ticks) const;
    float yaw(float blend) const;
    float pace() const { return hypotf(to.x - from.x, to.y - from.y); } // Cells per tick.
    bool moving() const { return pace() > .002f; }
};
struct Scene {
    Climate climate{};
    float environmentTime = -1.f; // Explicit clock only for offline in-engine captures.
    Camera cam;
    unsigned terrain = 0, effects = 0, mask = 0, habitat = 0, hangar = 0;
    std::array<unsigned char, Cells * 4> ground{};
    Mesh landscape, props, actors, shadows, lights, markers;
    float time = 0, blend = 0;
    int tick = 0;
    float finishedAt = -1, afterMatch = 0;
    float effectTicks(const Effect &f) const { return f.age + blend + afterMatch; }
    float exitProgress(const Entity &e) const;
    int me = 0, hover = 0, ghost = -1, target = -1, signal = -1;
    float signalTime = 0;
    int quality = 2, renderScale = 100;
    bool contrast = false, reduceFlash = false, reduceMotion = false;
    float aridity = 0;
    int region = 0;
    int lighthouse = -1; // Cell of the authored tower at Gannet Point.
    bool lampLit = true;
    bool strategic() const { return cam.zoom < .47f; }
    bool closeView() const { return cam.zoom >= 1.35f; }
    std::array<unsigned char, Cells> rolloutSight{};
    std::unordered_map<int, Point> barAnchors;
    bool detail() const { return quality != 0; }
    bool reveal = false, range = false, editing = false;
    unsigned scenery = 0;
    std::set<int> selected;
    bool audit = false;
    unsigned drawn = 0;
    int exhibit = 0, motion = 0, livery = 0;
    float examine = 0;
    void init(const std::string &assets, bool hidden = false);
    void shutdown();
    void clearPoses();
    unsigned triangleCount(int slot) const;
    void build(const Map &m);
    std::map<int, unsigned> portraits;
    void showcase(int slot, int side, float x, float y, float radius, bool hangarView) const;
    void preparePortrait(int slot, int side);
    static void auditMotion();
    void render(const World &g);
    void endFrame();
    int pick(const World &g, float x, float y) const;
    int pickLocal(const World &g, float x, float y) const;
    // Hulls are longer than the one-cell lane they occupy. Ease neighbours
    // apart on screen. Orders, collisions and firing solutions never see it.
    std::unordered_map<int, Point> spacing;
    void separate(const World &g);
    Point at(const Entity &e) const;
    Point localAt(const Local &a, int index) const;
    // Call after every simulation step, or at least before drawing one.
    void follow(const World &g);
    const Glide *glide(const Entity &e) const;
    const Glide *glide(int id, int x, int y) const;
    std::unordered_map<int, Glide> glides;
    // Blasts and wrecks belong where the body was drawn, not where its order
    // had already taken it. Keyed by effect type, position and first tick.
    std::map<std::array<int, 4>, Point> slips;
    Effect placed(const Effect &f) const;
    Point slip(const Entity &e) const; // Drawn position minus the simulated one.
    int followed = -1;
};
struct Painter {
    struct Text {
        unsigned tex;
        int w, h;
    };
    std::map<std::string, Text> cache;
    std::map<int, TTF_Font *> fonts, symbolFonts;
    std::string assets;
    float scale = 1;
    Mesh ink;
    void clear();
    void begin(int w, int h, float s);
    void portrait(unsigned texture, float x, float y, float w, float h, bool locked);
    void flush();
    void rect(float x, float y, float w, float h, Color c);
    void line(float x, float y, float u, float v, float size, Color c);
    void outline(float x, float y, float w, float h, Color c, float size = 1);
    void circle(float x, float y, float r, Color c, int n = 20);
    float text(std::string str, float x, float y, int pt, Color c, bool bold = false, int align = 0,
               float fit = 0);
    // Break a sentence into rows no wider than the given width.
    const std::vector<std::string> &wrap(const std::string &str, int pt, bool bold, float width);

  private:
    std::map<std::string, std::vector<std::string>> paragraphs;
    TTF_Font *face(int pt, bool bold);
};
} // namespace tide
