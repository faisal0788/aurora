// Procedural, world-anchored precipitation. Seed and time alone determine
// each trajectory, including on replay seeks. Nothing lives in the world or
// becomes a target. The existing transparent pass supplies depth and sight.
namespace weatherfx {
struct Air {
    Mesh &mesh;
    Point eye;
    float pixel;
    Air(Scene &scene)
        : mesh(scene.lights), eye{sinf(scene.cam.turn) * cosf(scene.cam.tilt),
                                  cosf(scene.cam.turn) * cosf(scene.cam.tilt), sinf(scene.cam.tilt)},
          pixel(1.f / scene.cam.scale()) {}

    // Extrude perpendicular to both the view and the actual path in space.
    // An end-on stroke foreshortens naturally when the camera rotates.
    void strand(Point p, Point q, float radius, Color head, Color tail, float taper = .44f) {
        auto d = q - p;
        Point r{eye.y * d.z - eye.z * d.y, eye.z * d.x - eye.x * d.z, eye.x * d.y - eye.y * d.x};
        r = r * (radius / sqrtf(std::max(.00000001f, r.x * r.x + r.y * r.y + r.z * r.z)));
        auto &v = mesh.v;
        v.push_back({p - r, head});
        v.push_back({p + r, head});
        v.push_back({q + r * taper, tail});
        v.push_back({q + r * taper, tail});
        v.push_back({q - r * taper, tail});
        v.push_back({p - r, head});
    }

    void impact(Point p, bool water, float age, float intensity, unsigned seed) {
        // A shallow ring expands as the crown falls back to the surface.
        p.z = .035f;
        float wave = (water ? .145f : .085f) * sqrtf(age);
        float width = std::max(.004f, .38f * pixel);
        Color c(0xb1e5fa, intensity * (1 - age));
        Point last = p + Point{wave, 0, 0};
        int count = water ? 11 : 8;
        for (int k = 1; k <= count; k++) {
            float theta = 2 * Pi * k / count;
            Point offset{cosf(theta), sinf(theta), 0};
            Point q = p + offset * wave;
            strand(last, q, width, c, c, .93f);
            last = q;
            if (k % 3 == 1 && age < .73f) {
                float u = age / .73f;
                Point tip = p + offset * (age * .12f);
                tip.z += u * (1 - u) * (.16f + .31f * rand01(seed + k));
                strand(tip, tip - offset * .014f + Point{0, 0, (.5f - u) * .072f}, width * 1.37f, c,
                       c.alpha(0));
            }
        }
    }
};

// A stratified six-strike sequence distributes lightning across the map.
// Seed changes choose the strike within its sector and the branching path.
static Point strikePoint(unsigned index) {
    return {Width * (index % 3 + .12f + .76f * rand01(index * 6 + 2)) / 3.f,
            Height * ((index / 3) % 2 + .12f + .76f * rand01(index * 6 + 3)) * .5f, .075f};
}
static void discharge(const Scene &scene, const World &g, Air &air) {
    auto &a = scene.climate;
    if (scene.reduceFlash || a.flash <= 0 || a.strike < 0)
        return;
    Point hit = strikePoint(a.strike);
    if (!radiance::visible(scene, g, hit))
        return;
    unsigned seed = uint32_t(a.strike) * 917u + 84u;
    float energy = std::min(1.f, 1.7f * a.flash);
    auto beam = [&](Point p, Point q, float width, float strength) {
        auto wire = [&](float size, Color hue, float alpha) {
            auto c = hue.alpha(strength * alpha * energy);
            air.strand(p, q, size, c, c, .91f);
        };
        wire(width * 7, Color(0x6c93ff), .139f);
        wire(width * 2.9f, Color(1.24f, 1.53f, 2.6f, 1.f), .43f);
        wire(width, Color(2.7f, 2.87f, 3.24f, 1.f), .91f);
    };
    float width = std::max(.018f, .81f * air.pixel);
    Point p = hit;
    // Shared junctions keep the forks attached through the return stroke.
    for (int i = 1; i <= 39; ++i) {
        Point q = p + Point{.57f * (rand01(seed + i) - .55f), .49f * (rand01(seed + 57 + i) - .56f),
                            .151f + .247f * rand01(seed + 100 + i)};
        beam(p, q, width * (1.02f - .37f * i / 39.f), 1.f);
        if ((i % 5) == 2) {
            Point fork = q;
            float angle = 2 * Pi * rand01(seed + 522 + i);
            int steps = std::min(11, i - 1);
            for (int j = 0; j < steps; ++j) {
                unsigned id = seed + 788 + i * 17 + j;
                Point branch = fork + Point{.18f * cosf(angle) + .21f * (rand01(id) - .5f),
                                            .19f * sinf(angle) + .24f * (rand01(id + 481) - .5f),
                                            -.088f - .12f * rand01(id + 900)};
                beam(fork, branch, width * .38f, .61f * (1.f - j / float(steps)));
                fork = branch;
            }
        }
        p = q;
    }
    // Spill on the ground, without a crater or a damage event.
    Color glow(1.39f, 1.58f, 2.28f, energy * .86f);
    Point prev = hit + Point{1.39f, 0};
    for (int k = 1; k <= 24; ++k) {
        Point q = hit + Point{1.39f * cosf(k * Pi / 12), 1.39f * sinf(k * Pi / 12)};
        air.mesh.v.insert(air.mesh.v.end(), {{hit, glow}, {prev, glow.alpha(0)}, {q, glow.alpha(0)}});
        prev = q;
    }
}

static void emit(Scene &scene, const World &g) {
    auto &a = scene.climate;
    if (!a.enabled || scene.editing || scene.exhibit || scene.audit || scene.reduceMotion ||
        (a.rain + a.dust <= .001f && a.flash <= 0))
        return;
    Air air(scene);
    auto &cam = scene.cam;
    const float strength = std::max(a.rain, a.dust);
    const float base = std::min(1.f, cam.zoom * cam.zoom);
    const float density = (scene.quality == 0   ? 3.3f
                           : scene.quality == 1 ? 6.1f
                           : scene.quality == 2 ? 10.7f
                                                : 13.3f) *
                          base;
    const float tracks = std::max(1.15f, density * (.53f + .47f * strength));
    const float radius = std::max(.0039f, .58f * air.pixel);
    const Point wind{.845f, .535f, 0};
    const float top = 4.72f, drift = .12f + .45f * a.wind;
    const Point slant = Point{0, 0, 1} - wind * drift;
    const Point slope = cam.screen(slant * top) - cam.screen({});
    const float pad = cam.scale() * 1.55f;
    const float fade = strength * (1.f - .41f * a.night) * (scene.contrast ? .73f : 1.f);
    const bool dusty = a.dust > a.rain;
    for (int cellId = 0; cellId < Cells; ++cellId) {
        if (!scene.reveal && g.players[scene.me].sight[cellId] != 2)
            continue;
        auto c = center(cellId);
        Point screen = cam.screen(c);
        if (screen.x + std::max(slope.x, 0.f) < -pad ||
            screen.x + std::min(slope.x, 0.f) > cam.w - cam.side + pad ||
            screen.y + std::max(slope.y, 0.f) < -pad || screen.y + std::min(slope.y, 0.f) > cam.h + pad)
            continue;
        bool water = g.map.tile[cellId] == Water;
        float front = sinf(a.seconds * 2.89f - (c.x * wind.x + c.y * wind.y) * .82f);
        Point down = slant - wind * (.061f * a.wind * front);
        int count = int(tracks + rand01(cellId + 35));
        for (int i = 0; i < count; ++i) {
            unsigned id = cellId * 41u + i + 437u;
            float rate = dusty ? .71f : 2.01f;
            float cycle = a.seconds * rate * (.93f + .16f * rand01(id)) + rand01(id + 511u);
            unsigned seed = id + uint32_t(cycle) * 18773u;
            float u = cycle - floorf(cycle);
            Point contact = c + Point{rand01(seed + 7912) - .5f, rand01(seed + 144) - .5f};
            float size = rand01(seed + 233);
            float opacity = fade * (.16f + .29f * size);
            if (dusty) {
                if (water || size < .33f)
                    continue;
                Point p =
                    contact + wind * ((u - .5f) * 2.78f) + Point{0, 0, .062f + size * .61f * sinf(Pi * u)};
                auto hue = Color(0xfab872, opacity * sinf(Pi * u));
                air.strand(p, p - wind * (.057f + .117f * size), radius, hue, hue.alpha(0));
                continue;
            }
            if (u < .78f) {
                float z = top * (1.f - u / .78f);
                Point p = contact + down * z;
                Color drop(0xb1dbf5, opacity * auSmooth((top - z) / .42f));
                float span = (.17f + .24f * size) * (.91f + .32f * a.storm);
                air.strand(p, p + down * span, radius * (.83f + .44f * size), drop, drop.alpha(.013f * fade),
                           .30f);
            } else if (scene.detail() && cam.scale() > 29 && size < (water ? .81f : .39f) &&
                       (water || (!g.walls[cellId] && g.map.tile[cellId] != Rock))) {
                air.impact(contact, water, (u - .78f) / .22f, fade * .49f, seed);
            }
        }
    }
    discharge(scene, g, air);
}
} // namespace weatherfx
