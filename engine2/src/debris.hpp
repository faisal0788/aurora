#pragma once
#include "sim.hpp"
#include <unordered_map>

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
inline Sample at(const Map &map, float x, float y, float height, float vx, float vy, float rise, float age,
                 float rebound = 1.f) {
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
        rise = down * rebound * (paved ? .42f : soft ? .09f : .24f);
        float drag = (paved ? .69f : soft ? .20f : .42f) * sqrtf(rebound);
        if (rise < .46f)
            break;
        vx *= drag;
        vy *= drag;
        rotation *= drag * .64f;
    }
    return s;
}
// The presentation keeps the trail when its actor dies, teleports or moves
// out of sight. Distance sampling avoids stamping more tracks at higher FPS.
enum class Print { Left, Right, Tire, Tread };
struct Impression {
    float x, y, dx, dy, spread;
    Print shape;
    int tick;
};
class Footfall {
    struct Cursor {
        int tick = -1;
        float x = 0, y = 0, carry = 0;
        bool right = false;
    };
    std::unordered_map<int, Cursor> cursors;

  public:
    static constexpr size_t maxMarks = 2048;
    static constexpr int lifetime = Hz * 28;
    std::deque<Impression> marks;
    void sample(int id, int tick, float x, float y, float spread, Print shape) {
        auto &p = cursors[id];
        float dx = x - p.x, dy = y - p.y;
        float len = hypotf(dx, dy);
        // An unseen interval or a jump must not draw a straight path across
        // the fog. A clock discontinuity starts a fresh stamp sequence.
        if (p.tick < 0 || tick - p.tick > 3 || tick < p.tick || len > .88f) {
            p = Cursor{tick, x, y, 0, bool(id & 1)};
            return;
        }
        if (len < .0001f) {
            p.tick = tick;
            return;
        }
        dx /= len;
        dy /= len;
        bool foot = shape == Print::Left || shape == Print::Right;
        float step = foot ? .184f : .21f;
        for (float along = step - p.carry; along <= len; along += step) {
            Print mark = foot ? (p.right ? Print::Right : Print::Left) : shape;
            marks.push_back({p.x + dx * along, p.y + dy * along, dx, dy, spread, mark, tick});
            if (marks.size() > maxMarks)
                marks.pop_front();
            p.right = !p.right;
        }
        p.carry = fmodf(p.carry + len, step);
        p.tick = tick;
        p.x = x;
        p.y = y;
    }
    void finish(int tick) {
        // A hidden unit leaves no bridge to its next visible location.
        for (auto it = cursors.begin(); it != cursors.end();)
            if (it->second.tick != tick)
                it = cursors.erase(it);
            else
                ++it;
        while (!marks.empty() && tick - marks.front().tick >= lifetime)
            marks.pop_front();
    }
};

struct Scar {
    int born, x, y, slot, owner, type;
    float yaw, span, impact;
    bool building() const { return type == 5; }
    bool crater() const { return !slot; }
    float lifetime() const { return building() ? 81.f : (type == 7 ? 103.f : (crater() ? 24.f : 53.f)); }
};
class Scars {
  public:
    // Separate bounds prevent a barrage erasing every recognisable wreck.
    std::deque<Scar> shells, wrecks;
    void remember(Scar scar) {
        auto &list = scar.crater() && scar.type != 7 ? shells : wrecks;
        const size_t limit = &list == &shells ? 96 : 72;
        list.push_back(scar);
        if (list.size() > limit)
            list.pop_front();
    }
    void age(int tick) {
        for (auto *list : {&shells, &wrecks})
            list->erase(std::remove_if(list->begin(), list->end(),
                                       [&](const Scar &s) { return tick - s.born >= Hz * s.lifetime(); }),
                        list->end());
    }
};
} // namespace tide::debris
