#pragma once
#include "sim.hpp"

// Presentation only. Reconstruct a fragment from its launch state and age.
// The same elapsed time gives the same result after a replay seek or orbit.
namespace tide::debris {
constexpr float gravity = 13.f;
struct Sample {
    float x, y, z, spin;
    float impactX = 0, impactY = 0, impactZ = 0, sinceImpact = -1;
    int material = -1, contacts = 0;
    bool gone = false;
};
inline Sample at(const Map &map, float x, float y, float height, float vx, float vy, float rise, float age) {
    Sample s{x, y, height, 0};
    float rotation = 1;
    // At most a main flight and two smaller arcs. Trace crossed cell edges
    // analytically so a fast plate cannot skip over a narrow ledge.
    for (int arc = 0; arc < 3; ++arc) {
        float down = sqrtf(rise * rise + 2 * gravity * s.z);
        float flight = (rise + down) / gravity;
        float dt = std::min(age, flight);
        auto z = [&](float t) { return std::max(0.f, s.z + t * (rise - .5f * gravity * t)); };
        int ix = int(floorf(s.x)), iy = int(floorf(s.y));
        int dx = vx > 0 ? 1 : -1, dy = vy > 0 ? 1 : -1;
        while (true) {
            float tx = vx ? (ix + (dx > 0) - s.x) / vx : dt + 1;
            float ty = vy ? (iy + (dy > 0) - s.y) / vy : dt + 1;
            float cross = std::min(tx, ty);
            if (cross > dt)
                break;
            if (tx <= ty)
                ix += dx;
            if (ty <= tx)
                iy += dy;
            int tile = cell(ix, iy);
            // Rock cells approximate the irregular shelf by a one-tile
            // high face. Low fragments shatter on contact with the wall.
            if (!valid(tile) || (map.tile[tile] == Rock && z(cross) < 1.f)) {
                s.x = s.impactX = s.x + vx * cross;
                s.y = s.impactY = s.y + vy * cross;
                s.z = s.impactZ = z(cross);
                s.sinceImpact = age - cross;
                s.material = valid(tile) ? Rock : -1;
                s.gone = true;
                ++s.contacts;
                return s;
            }
        }
        s.x += vx * dt;
        s.y += vy * dt;
        s.z = z(dt);
        s.spin += rotation * dt;
        if (dt < flight)
            return s;
        age -= flight;
        s.sinceImpact = age;
        s.impactX = s.x;
        s.impactY = s.y;
        s.z = 0;
        ++s.contacts;
        int tile = cell(int(floorf(s.x)), int(floorf(s.y)));
        s.material = valid(tile) ? map.tile[tile] : -1;
        if (s.material < 0 || s.material == Water || s.material == Rock) {
            s.gone = true;
            return s;
        }
        // Sand absorbs most of the impulse. Pavement retains momentum
        // along the contact plane, with less energy in the vertical axis.
        bool paved = s.material == Road, soft = s.material == Sand;
        rise = down * (paved ? .42f : soft ? .09f : .24f);
        float drag = paved ? .69f : soft ? .20f : .42f;
        if (rise < .46f)
            break;
        vx *= drag;
        vy *= drag;
        rotation *= drag * .64f;
    }
    return s;
}
} // namespace tide::debris
