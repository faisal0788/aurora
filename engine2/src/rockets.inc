// Field animation uses world coordinates and the simulation clock. The flight
// can be reconstructed from a shot alone, even after losing the launcher.
namespace rockets {
using art::Instance;
constexpr float bind = .3665f, travel = .228f, raised = .882f, lift = .090f;
constexpr float length = 55.70f;
constexpr Point hinge{-24.91f, 0, 11.68f}, nozzle{-31.73f, 0, 14.22f};
struct Light {
    Point at;
    float radius;
    unsigned color;
    float intensity;
};
static std::vector<Light> emitters;
static bool enabled(const Shot &s) {
    return s.missile() && art::launcher.ready();
}
static float norm(Point p) {
    return sqrtf(p.x * p.x + p.y * p.y + p.z * p.z);
}
static Point unit(Point p) {
    return p * (1 / std::max(.0001f, norm(p)));
}
static Point forward(float yaw, float pitch = 0) {
    return {cosf(yaw) * cosf(pitch), sinf(yaw) * cosf(pitch), sinf(pitch)};
}
static Point orient(Point v, float yaw, float pitch) {
    float x = v.x * cosf(pitch) - v.z * sinf(pitch);
    return {x * cosf(yaw) - v.y * sinf(yaw), x * sinf(yaw) + v.y * cosf(yaw),
            v.x * sinf(pitch) + v.z * cosf(pitch)};
}
static int lod(float size) {
    return size >= 1.55f ? 0 : size >= .69f ? 1 : 2;
}
// The shared vehicle shader pitches around the suspension, four units up.
static void align(Instance &a, Point local, Point world, float yaw, float pitch) {
    constexpr Point spring{0, 0, 4};
    a.ride = {};
    a.ride.pitch = pitch;
    a.yaw = a.aim = yaw;
    a.pos = world - (orient(local - spring, yaw, pitch) + spring) * a.scale;
}
static Point tailAt(Point base, float scale, float yaw, float pitch) {
    return base + (orient(hinge, yaw, 0) + orient(nozzle - hinge, yaw, pitch - bind)) * scale;
}
static void round(const Scene &scene, Point tail, Point axis, int side, float scale, float feed = 0) {
    Instance body{};
    body.slot = 99;
    body.side = side;
    body.scale = scale;
    body.piece = art::launcher.round[lod(scale * scene.cam.scale())];
    body.feed = feed;
    align(body, nozzle, tail - axis * (feed * scale), atan2f(axis.y, axis.x),
          atan2f(axis.z, hypotf(axis.x, axis.y)) - bind);
    art::queue.push_back(body);
}
static float elevation(float age) {
    return travel + (raised - travel) * auSmooth(age / lift);
}
static void assemble(Scene &scene, float age, float cycle) {
    auto &truck = art::queue.back();
    int level = lod(truck.scale * scene.cam.scale());
    truck.piece = art::launcher.body[level];
    auto base = truck.pos;
    float yaw = truck.yaw, scale = truck.scale;
    int side = truck.side;
    // The spent rail descends, then the loading shoe drives the next round
    // through the rear collar. The short lift uses real ticks, independent of buffs.
    float angle =
        cycle < .21f ? elevation(age) : raised + (travel - raised) * auSmooth((cycle - .21f) / .19f);
    if (scene.reduceMotion)
        angle = travel;
    float feed = length * (1 - auSmooth((cycle - .44f) / .40f));
    const Point pivot = base + orient(hinge, yaw, 0) * scale;
    Instance rail = truck, feet = truck;
    rail.piece = art::launcher.rail[level];
    align(rail, hinge, pivot, yaw, angle - bind);
    feet.piece = art::launcher.feet[level];
    feet.ride = {};
    feet.pos.z += scale * 4.9f * auSmooth(truck.speed * 1.6f);
    // The suspension and gun kick belong to conventional vehicles. Leave
    // the sprung wheel spin on the truck, but lock the body to its jacks.
    truck.ride.pitch = truck.ride.bank = truck.ride.spring = 0;
    art::queue.push_back(rail);
    art::queue.push_back(feet);
    Point axis = forward(yaw, angle), tail = tailAt(base, scale, yaw, angle);
    if (feed < length)
        round(scene, tail, axis, side, scale, feed);
    if (scene.cam.scale() < 24)
        return;
    // Each chrome rod slides in a fixed-length sleeve between two pins.
    Model ram(scene.actors, {});
    for (float sign : {-1.f, 1.f}) {
        Point foot = base + orient({-7.8f, 4.6f * sign, 8.72f}, yaw, 0) * scale;
        Point head =
            pivot + orient({-8.2f - hinge.x, 3.12f * sign, 18.37f - hinge.z}, yaw, angle - bind) * scale;
        Point d = unit(head - foot);
        float sleeve = std::min(.82f * norm(head - foot), 6.4f * scale);
        ram.beam(foot, head, .46f * scale, 0xb9c7d0);
        ram.beam(foot, foot + d * sleeve, .91f * scale, 0x34404d);
        ram.beam(foot + d * (sleeve - .023f), foot + d * sleeve, 1.03f * scale, 0xd59642);
        Point baseShoe = tail + orient({.8f, sign * 3.7f, -2.1f}, yaw, angle) * scale;
        ram.beam(baseShoe, baseShoe + axis * (4 * scale), scale * .84f, 0x2e3846);
        if (!scene.reduceMotion && cycle > .38f && cycle < .96f) {
            auto p = baseShoe +
                     axis * (scale * 32 * (auSmooth((cycle - .44f) / .4f) - auSmooth((cycle - .84f) / .12f)));
            ram.beam(p, p + axis * scale * 2.2f, scale * .78f, 0xe9a042);
        }
    }
}
static void mount(Scene &scene, const Entity &e) {
    float age = (scene.tick - e.launchTick + scene.blend + scene.afterMatch) / Hz;
    float cycle = e.shooting && e.launchTick >= 0
                      ? std::clamp(1 - (e.shooting - scene.blend - scene.afterMatch) /
                                           std::max(2.f, e.stats().delay - e.rank * 2.f),
                                   0.f, 1.f)
                      : 1.f;
    assemble(scene, age, cycle);
}
// The studio uses the same joints and reloading shoe as a live match.
// Slow the first few ticks so the round clearing the guide is easy to see.
static void preview(Scene &scene, Plume *plume) {
    if (scene.exhibit != 99 || scene.motion != 7 || !art::launcher.ready())
        return;
    const auto truck = art::queue.back();
    float elapsed = fmodf(scene.examine, 5.f) - .34f;
    float age = elapsed < .88f ? elapsed * .25f : elapsed - .66f;
    float cycle = age < 0 ? 1.f : std::min(1.f, age * Hz / spec[99].delay);
    assemble(scene, age, cycle);
    if (age < 0 || age > .22f)
        return;
    float angle = scene.reduceMotion ? travel : elevation(age);
    float burn = std::max(0.f, (age - lift) / .13f);
    Point axis = forward(truck.yaw, angle);
    Point tail = tailAt(truck.pos, truck.scale, truck.yaw, angle) + axis * (truck.scale * 140 * burn * burn);
    round(scene, tail, axis, truck.side, truck.scale);
    if (plume && burn > 0 && !scene.reduceMotion) {
        for (int j = 0; j < 12; j++) {
            float k = j / 12.f;
            auto p = tail - axis * (truck.scale * (1 + 19 * k));
            plume->puff(p, truck.scale * (5 - 3 * k),
                        Color(0xff8625, .77f * (1 - k)).lit(scene.reduceFlash ? 1.f : 2.f));
            if (k < .5f && !scene.reduceFlash)
                plume->puff(p, truck.scale * 2.7f, Color(2.8f, 2.3f, 1.3f, 1 - 2 * k));
        }
    }
}
struct Pose {
    Point tail, dir;
};
struct Flight {
    Point base, origin, first, second, target;
    float scale, yaw, delay, seconds;
    bool heavy;
    Pose at(float age) const {
        if (heavy && age < delay) {
            float angle = elevation(age);
            return {tailAt(base, scale, yaw, angle), forward(yaw, angle)};
        }
        float t = std::clamp((age - delay) / std::max(.001f, seconds - delay), 0.f, 1.f), u = 1 - t;
        // Accelerate off the rail. Orient the airframe along the curve tangent.
        t = t * t * (2.f - t);
        u = 1 - t;
        auto dir =
            unit((first - origin) * (u * u) + (second - first) * (2 * u * t) + (target - second) * (t * t));
        Point nose =
            origin * (u * u * u) + first * (3 * u * u * t) + second * (3 * u * t * t) + target * (t * t * t);
        return {nose - dir * (scale * length), dir};
    }
};
static Flight trajectory(const Scene &scene, const World &world, const Shot &s) {
    Flight path{};
    path.heavy = s.sourceSlot == 99;
    path.seconds = std::max(1, s.total - 1) / float(Hz);
    path.delay = path.heavy && !scene.reduceMotion ? std::min(lift, .54f * path.seconds)
                 : s.port > 0                      ? .052f
                                                   : 0;
    path.base = {s.x / float(U), s.y / float(U), .03f};
    Point end{s.tx / float(U), s.ty / float(U), .29f};
    if (s.impactSlot > 0 && s.impactSlot < 300 && s.targetAir)
        end.z = .17f + s.targetAir * (Entity::fixedWingSlot(s.impactSlot) ? 2.46f : 1.54f) / Hz;
    if (s.targetAir && s.life > 0) {
        auto *v = world.find(s.target);
        if (v && v->air && (scene.reveal || world.visible(scene.me, *v)))
            end = scene.at(*v) + Point{0, 0, .14f};
    }
    if (s.impactSlot >= 300 && s.impactSlot < CardLimit && s.impactSlot < AU_SLOT_COUNT) {
        const auto &m = art::models[s.impactSlot];
        if (m.radius > 0)
            end.z =
                std::clamp(m.top * (spec[s.impactSlot].radius ? 1.98f : .76f) / m.radius * .82f, .46f, 2.2f);
    }
    path.target = end;
    Point delta = end - path.base;
    float yaw = atan2f(delta.y, delta.x), distance = hypotf(delta.x, delta.y);
    path.yaw = atan2f(float(s.launchY), float(s.launchX));
    Point launch{};
    if (path.heavy) {
        float angle = scene.reduceMotion ? travel : elevation(path.delay);
        path.scale = art::models[99].fieldScale;
        launch = forward(path.yaw, angle);
        path.origin = tailAt(path.base, path.scale, path.yaw, angle) + launch * (length * path.scale);
    } else {
        path.scale = s.sourceSlot == 109 ? .0065f : .008f;
        float altitude =
            s.launchAir
                ? s.launchAir *
                      (Entity::fixedWingSlot(s.sourceSlot) ? 2.46f + .083f * (s.shooter % 4) : 1.54f) / Hz
                : 0;
        Point offset = s.sourceSlot == 109   ? Point{.148f, s.port * .105f, .515f}
                       : s.sourceSlot == 153 ? Point{.38f, s.port * .156f, .48f}
                                             : Point{.29f, .26f, std::max(.19f, altitude - .085f)};
        path.origin = path.base + orient(offset, s.launchAir ? path.yaw : yaw, 0);
        launch = forward(yaw + s.port * .16f, s.launchAir ? -.05f : .41f);
    }
    float rise =
        path.heavy ? std::clamp(distance * .53f, 1.95f, 5.7f) : std::clamp(distance * .22f, .55f, 1.8f);
    path.first = path.origin + launch * rise;
    path.second = end + orient({-distance * .3f, s.port * .46f, rise * (s.launchAir ? .4f : .91f)}, yaw, 0);
    return path;
}
static bool seen(const Scene &scene, const World &g, Point p) {
    int c = cell(int(floorf(p.x)), int(floorf(p.y)));
    return valid(c) && (scene.reveal || g.players[scene.me].sight[c] == 2);
}
static void hit(Scene &scene, Plume &plume, const Flight &path, float age, int seed, bool rich) {
    Point p = path.target;
    float r = path.heavy ? 1.54f : .65f;
    float u = std::clamp(age / 1.02f, 0.f, 1.f);
    if (u >= 1)
        return;
    if (scene.reduceMotion || scene.reduceFlash || !rich) {
        if (u < .35f)
            plume.puff(p, .74f * r, Color(0xffbb60, .71f * (1 - u / .35f)));
        return;
    }
    plume.burst(p, r, u, seed);
    if (u < .26f)
        emitters.push_back({p, r * 3.3f, 0xff8134, 1.46f * (1 - u / .26f)});
    if (scene.strategic())
        return;
    motionfx::sparks(plume, p, seed, age, r, 12);
    if (path.heavy && age < .34f)
        halo(scene.lights, {p.x, p.y, .065f}, r * sqrtf(age / .34f) * 1.38f, .052f,
             Color(0xf0c287, .56f * (1 - age / .34f)));
    for (int i = 0; i < (path.heavy ? 12 : 4); i++) {
        float w = rand01(seed + 41 * i), az = 2.4f * i + seed * .01f;
        Point v = forward(az, .37f + .8f * w) * (r * (3.5f + 2.6f * rand01(seed + 89 * i)));
        Point q = p + v * age - Point{0, 0, 10 * age * age};
        if (q.z < .04f)
            continue;
        float b = r * (.025f + .041f * w) * (1 - u);
        Model fragment(scene.actors, q, az + age * (8 + 19 * w));
        fragment.beam({}, Point{b * cosf(age * 16), .28f * b, b * sinf(age * 16)}, b * .28f,
                      i % 2 ? 0x3e4045 : 0x734b33);
        if (u < .5f)
            plume.puff(q, .085f * r, Color(0xff8530, .6f - u));
    }
}
static void render(Scene &scene, const World &g, Plume &plume) {
    emitters.clear();
    if (scene.exhibit || scene.editing || !art::launcher.ready())
        return;
    int budget = scene.quality == 0 ? 0 : scene.quality == 1 ? 28 : 76;
    auto withinView = [&](Point p, float radius) {
        auto q = scene.cam.screen(p);
        float m = scene.cam.scale() * radius;
        return q.x >= -m && q.x <= scene.cam.w - scene.cam.side + m && q.y >= -m && q.y <= scene.cam.h + m;
    };
    auto draw = [&](const Shot &s, float elapsed, bool done) {
        if (!enabled(s))
            return;
        auto path = trajectory(scene, g, s);
        float t = done ? elapsed + path.seconds : elapsed;
        int seed = (s.x * 13u + s.ty * 41u + s.shooter * 929u + s.port * 79u) & 65535;
        const bool big = path.heavy;
        float size = big ? 1.f : .48f;
        auto q = path.at(t);
        // Follow the actual interpolated mount during lift. Ease out steering
        // lag as the exhaust clears the rail, then rely only on the snapshot.
        if (big && !done && t < path.delay + .075f) {
            auto it = art::poses.find(s.shooter);
            if (it != art::poses.end() && it->second.slot == 99 && it->second.clock == scene.time) {
                const auto &pose = it->second;
                float follow = 1 - auSmooth((t - path.delay) / .075f);
                Flight carried = path;
                carried.yaw += art::deltaAngle(path.yaw, pose.yaw) * follow;
                carried.base = path.base + (Point{pose.x, pose.y, .03f} - path.base) * follow;
                float angle = scene.reduceMotion ? travel : elevation(path.delay);
                Point axis = forward(carried.yaw, angle);
                carried.origin =
                    tailAt(carried.base, path.scale, carried.yaw, angle) + axis * (length * path.scale);
                carried.first = carried.origin + axis * norm(path.first - path.origin);
                q = carried.at(t);
            }
        }
        if (!done) {
            Point middle = q.tail + q.dir * (length * path.scale * .5f);
            if (!seen(scene, g, middle) || !withinView(middle, 4))
                return;
            if (t >= path.delay || big)
                round(scene, q.tail, q.dir, s.side, path.scale);
            if (t < path.delay)
                return;
        } else if (!withinView(path.target, 6))
            return;
        bool rich = budget > 0;
        if (done && seen(scene, g, path.target))
            hit(scene, plume, path, elapsed, seed, rich);
        if (scene.reduceMotion)
            return;
        if (!done) {
            float heat = scene.reduceFlash ? .73f : 1 + .13f * sinf(t * 148 + seed);
            Point jet = q.tail - q.dir * (.04f * size);
            if (seen(scene, g, jet)) {
                emitters.push_back({jet, 2.1f * size, 0xff9234, 1.24f * heat});
                int steps = rich && !scene.strategic() ? 10 : 3;
                for (int n = steps; n >= 0; --n) {
                    float u = n / float(steps);
                    auto p = jet - q.dir * (u * .52f * size * heat);
                    if (!seen(scene, g, p))
                        continue;
                    plume.puff(p, size * (.063f + .084f * (1 - u)),
                               Color(0xff581a, (1 - u) * .87f).lit(2.28f));
                    if (!scene.reduceFlash && u < .59f)
                        plume.puff(p, size * .077f, Color(3.6f, 2.65f, 1.12f, 1 - u));
                }
            }
        }
        if (!rich || t - path.seconds > .94f)
            return;
        --budget;
        // Avoid a dotted trail during fast passes. Limit the sampling cost on
        // distant views and fade each smaller puff to keep density consistent.
        bool close = scene.closeView() && scene.quality >= 2;
        float step = scene.strategic() ? .043f : big ? .0055f : close ? .0038f : .008f;
        int n = 0;
        // Sample the same past positions on every frame, including during replay seeks.
        // The outgoing and retired shot meet at exactly the same simulation tick.
        for (float birth = path.delay; birth < std::min(path.seconds, t); birth += step, ++n) {
            float age = t - birth, life = big ? .94f : .54f;
            if (age >= life)
                continue;
            float f = age / life, noise = rand01(seed + n * 113) - .5f;
            auto start = path.at(birth);
            Point p = start.tail - start.dir * (size * (.13f + std::min(.26f, age * 2.8f))) +
                      Point{.49f + noise * .31f, noise * .5f, .38f + .34f * noise} * age;
            if (!seen(scene, g, p))
                continue;
            float r = size * ((big ? .154f : .19f) + .32f * sqrtf(f) + noise * .083f);
            plume.puff(p, r,
                       Color(0xcac4b6, ((big || !close ? .63f : .42f) + .13f * noise) * (1 - f) * (1 - f)),
                       1.16f, true);
        }
        if (big && t < .83f) {
            Point base = path.at(path.delay).tail;
            float age = t - path.delay;
            for (int j = 0; j < 11; ++j) {
                float k = rand01(seed + j * 77);
                Point p = base + forward(2.4f * j) * ((.18f + .88f * k) * sqrtf(std::max(0.f, age)));
                p.z = .10f + age * (.29f + .35f * k);
                if (seen(scene, g, p))
                    plume.puff(p, .25f + .49f * age, Color(0xbba887, .46f * (1 - t / .83f)), .84f, true);
            }
        }
    };
    if (g.winner < 0)
        for (auto &s : g.shots)
            if (s.missile())
                draw(s, (s.total - s.life - 1 + scene.blend) / Hz, false);
    for (auto &f : g.effects)
        if (f.exhaust.missile())
            draw(f.exhaust, scene.effectTicks(f) / Hz, true);
}
} // namespace rockets
