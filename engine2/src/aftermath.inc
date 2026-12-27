// Aftermath belongs to the observing commander, never to World. Sample at
// game ticks even outside the camera frustum; turn, zoom and UI frame rate
// cannot stretch a rut or move a scar. Replays and perspective changes reset.
namespace fieldfx {
struct Surface {
    debris::Footfall paths;
    debris::Scars scars;
    std::array<int, Cells> nextShell{};
    std::array<Point, Cells> bend{};
    int tick = -1, viewer = -1;
};
static Surface field;

static bool seen(const Scene &s, const World &g, int tile) {
    return valid(tile) && (s.reveal || g.players[s.me].sight[tile] == 2);
}
static bool nearView(const Scene &s, Point p, float margin) {
    auto q = s.cam.screen(p);
    float d = margin * s.cam.scale();
    return q.x > -d && q.x < s.cam.w + d && q.y > -d && q.y < s.cam.h + d;
}
// Accumulate a bounded deflection in model space. Trees are fixed to the
// same map cell, and share this bend in both shadow and colour passes.
static void push(const World &g, float x, float y, float radius, float force) {
    int centerX = int(x), centerY = int(y), reach = int(ceilf(radius));
    for (int yy = centerY - reach; yy <= centerY + reach; ++yy)
        for (int xx = centerX - reach; xx <= centerX + reach; ++xx) {
            int c = cell(xx, yy);
            if (!valid(c) || g.map.tile[c] != Forest)
                continue;
            Point d{xx + .5f - x, yy + .5f - y};
            float r2 = d.x * d.x + d.y * d.y;
            if (r2 >= radius * radius || r2 <= .001f)
                continue;
            float r = sqrtf(r2);
            field.bend[c] = field.bend[c] + d * ((1 - r / radius) * force / r);
        }
}

static void sample(const Scene &scene, const World &g) {
    int tick = g.tick;
    int dt = field.tick < 0 ? 1 : std::max(1, tick - field.tick);
    field.scars.age(tick);
    float spring = expf(-.254f * dt);
    for (auto &tilt : field.bend)
        tilt = tilt * spring;
    std::array<bool, Cells> rebuilt{};
    for (auto &[id, e] : g.units) {
        if (e.carrier || (!scene.reveal && !g.visible(scene.me, e)))
            continue;
        if (e.building()) {
            rebuilt[e.pos()] = true;
            continue;
        }
        if (e.kind == Jet || e.kind == Boat || !e.ready() || scene.exitProgress(e) < 1)
            continue;
        // Press tracks where the hull is drawn, not where the order has reached.
        auto *drive = scene.glide(e);
        if (drive ? !drive->moving() : e.oldX == e.x && e.oldY == e.y)
            continue;
        int c = e.pos();
        if (!seen(scene, g, c) || g.map.tile[c] == Water)
            continue;
        bool person = e.stats().infantry(), wheels = e.kind == Rig || e.kind == Miner;
        const float x = drive ? drive->to.x : e.x / float(U), y = drive ? drive->to.y : e.y / float(U);
        float width = .042f;
        if (!person) {
            int slot = e.skin ? e.skin : fleetSlot(g.players[e.side].faction, e.kind);
            auto &model = art::models[slot];
            width = std::clamp(model.radius * model.fieldScale * .38f, .18f, .365f);
            if (e.kind == Heavy || wheels || e.kind == Tank)
                push(g, x, y, 1.49f, 3.25f);
        }
        auto mark = person ? debris::Print::Left : wheels ? debris::Print::Tire : debris::Print::Tread;
        field.paths.sample(id, tick, x, y, width, mark);
    }
    field.paths.finish(tick);
    auto &wrecks = field.scars.wrecks;
    wrecks.erase(
        std::remove_if(wrecks.begin(), wrecks.end(),
                       [&](const debris::Scar &s) { return !s.crater() && rebuilt[cell(s.x / U, s.y / U)]; }),
        wrecks.end());
    for (const auto &hit : g.effects) {
        const Effect f = scene.placed(hit);
        // Only discover impacts seen as they happen. Entering a previously
        // dark area cannot reconstruct how an unseen base was destroyed.
        const int born = tick - f.age;
        if (field.tick >= 0 && born <= field.tick)
            continue;
        if (f.type != 0 && f.type != 1 && f.type != 5 && f.type != 7)
            continue;
        if (personnel(f) || (!f.slot && f.air))
            continue;
        int c = cell(f.x / U, f.y / U);
        if (!seen(scene, g, c))
            continue;
        const bool site = f.type == 5, fallout = f.type == 7, impact = !f.slot && !fallout;
        if (impact && tick < field.nextShell[c])
            continue;
        if (impact)
            field.nextShell[c] = tick + 2 * Hz;
        float size = fallout ? 4.0f : impact ? (f.exhaust.total ? .48f : .29f) : radius(f);
        push(g, f.x / float(U), f.y / float(U), 1.6f + size * 1.48f,
             fallout  ? 31.f
             : impact ? 4.f
             : site   ? 21.f
                      : 12.f);
        if (g.map.tile[c] == Water || g.map.tile[c] == Rock || (f.slot && fieldRole(f.slot) == Boat))
            continue;
        float crash = f.air ? sqrtf(effectHeight(f) / 5.f) : 0;
        field.scars.remember(
            {born, f.x, f.y, f.slot, f.owner, f.type, atan2f(float(f.dy), float(f.dx)), size, crash});
    }
    field.tick = tick;
}

static void impressions(Scene &scene, const World &g, float ticks) {
    if (scene.strategic())
        return;
    auto &mesh = scene.shadows;
    float scale = scene.cam.scale();
    int available = scene.quality >= 2 ? 1420 : 512;
    const auto &marks = field.paths.marks;
    for (auto it = marks.rbegin(); it != marks.rend() && available > 0; ++it) {
        const auto &m = *it;
        Point p{m.x, m.y, .012f};
        if (!nearView(scene, p, .58f))
            continue;
        int c = cell(int(p.x), int(p.y));
        if (!seen(scene, g, c))
            continue;
        int tile = g.map.tile[c];
        if (tile == Water || tile == Rock)
            continue;
        bool paved = tile == Road, sand = tile == Sand;
        bool foot = m.shape == debris::Print::Left || m.shape == debris::Print::Right;
        if (foot && (paved || scale < 44.f))
            continue;
        float age = (ticks - m.tick) / debris::Footfall::lifetime;
        float fade = 1 - auSmooth((age - (foot ? .20f : .45f)) / (foot ? .29f : .55f));
        if (fade < .025f)
            continue;
        --available;
        float depth = fade * (paved ? .20f : sand ? .48f : .34f);
        Point d{m.dx, m.dy}, across{-m.dy, m.dx};
        Color soil(paved ? 0x0d1922 : sand ? 0x5b4326 : 0x382715, depth);
        auto stamp = [&](Point a, Point b, Point side, Color col) {
            mesh.quad(a - side, a + side, b + side, b - side, col);
        };
        if (foot) {
            // Left and right toe splay and the separate, narrower heel.
            float side = m.shape == debris::Print::Right ? 1 : -1;
            Point loc = p + across * (m.spread * side);
            Point toe = d * .05f + across * (.009f * side);
            stamp(loc, loc + toe, across * .023f, soil);
            stamp(loc - d * .014f, loc - d * .041f, across * .018f, soil);
            continue;
        }
        bool tracked = m.shape == debris::Print::Tread;
        for (float sign : {-1.f, 1.f}) {
            Point tread = p + across * (sign * m.spread) - d * .105f;
            int at = cell(int(floorf(tread.x)), int(floorf(tread.y)));
            if (!seen(scene, g, at) || g.map.tile[at] == Water || g.map.tile[at] == Rock)
                continue;
            Point half = across * (tracked ? .062f : .041f);
            stamp(tread - d * .113f, tread + d * .113f, half, soil.alpha(depth * .68f));
            if (scale < 43 || scene.quality < 2)
                continue;
            if (tracked) {
                // Transverse cleats emboss the sand; their tips catch light.
                for (float step : {-.055f, .05f}) {
                    Point a = tread + d * step;
                    stamp(a - d * .018f, a + d * .018f, half * 1.06f, soil);
                    if (sand && scale > 72)
                        stamp(a + d * .019f, a + d * .028f, half, Color(0xf0cd98, depth * .62f));
                }
            } else {
                Point rim = tread + half * (sign * .74f);
                stamp(rim - d * .109f, rim + d * .109f, half * .26f, soil);
            }
        }
    }
}
// Cut a sunlit lip and a charred inner bowl into the ground using concentric
// irregular rings. Transparent edge vertices leave the terrain grain intact.
static void crater(Mesh &mesh, Point p, float radius, float fade, unsigned seed, int tile, bool small) {
    p.z = .016f;
    const int edges = small ? 11 : 23;
    float yaw = rand01(seed) * 2 * Pi;
    auto ring = [&](int i) {
        i %= edges;
        float theta = yaw + 2 * Pi * i / edges;
        return Point{cosf(theta), .86f * sinf(theta)} * (radius * (.78f + .43f * rand01(seed + 43 * i)));
    };
    unsigned mid = tile == Sand ? 0x382715 : tile == Road ? 0x171b1d : 0x241c15;
    Color dark(mid, fade * .68f);
    Point previous = ring(0);
    for (int j = 1; j <= edges; ++j) {
        Point next = ring(j);
        Point a = p + previous * .49f, b = p + next * .49f;
        mesh.tri(p, a, b, dark);
        float side = ((next.x + previous.x) * .39f - (next.y + previous.y) * .49f) / radius;
        Color rim = (tile == Sand   ? Color(0xb99162)
                     : tile == Road ? Color(0x63625a)
                                    : Color(0x765f3f))
                        .lit(.68f + .28f * side)
                        .alpha(fade * (.39f + .23f * rand01(seed + j)));
        Point lo = p + previous * .65f, hi = p + next * .65f;
        // Vary the edge so no hard polygonal targeting ring appears under
        // machinery. Ash scatters outwards beyond the broken lip.
        auto edge = dark.alpha(0);
        mesh.v.insert(mesh.v.end(), {{a, dark},
                                     {lo, rim},
                                     {hi, rim},
                                     {hi, rim},
                                     {b, dark},
                                     {a, dark},
                                     {lo, rim},
                                     {p + previous, edge},
                                     {p + next, edge},
                                     {p + next, edge},
                                     {hi, rim},
                                     {lo, rim}});
        if (!small) {
            float f = .52f + .38f * rand01(seed + j * 57);
            // Small feathered deposits of ash, elongated along the ejecta.
            // A flat translucent triangle reads as a floating shard on grass.
            Point q = p + next * f, d = next * .072f, side{-d.y * .52f, d.x * .52f};
            Color ash = dark.alpha(fade * .36f);
            Point last = q + d;
            for (auto tip : {q + side, q - d, q - side, q + d}) {
                mesh.v.insert(mesh.v.end(), {{q, ash}, {last, edge}, {tip, edge}});
                last = tip;
            }
        }
        previous = next;
    }
}

static void framework(Scene &s, Point p, float span, float age, float scale, unsigned seed, bool compact) {
    // Posts are anchored to the surviving slab. Each bay loses its roof
    // support at a different instant, then settles against broken concrete.
    float half = span * .41f, height = std::min(1.46f, .66f * span) * scale;
    Model frame(s.actors, p);
    // Broken perimeter footing and a ragged field of concrete aggregate.
    for (int i = 0; i < (compact ? 12 : 59); ++i) {
        unsigned key = seed + 111 * i;
        float yaw = i * 2.4f + rand01(key) * 1.3f;
        float r = span * (.08f + .63f * sqrtf(rand01(key + 63)));
        float size = span * (.024f + .11f * rand01(key + 27)) * (1.23f - r / span);
        Point at = p + Point{cosf(yaw) * r, sinf(yaw) * r, .44f * size * scale};
        rubble(s.actors, at, yaw, rand01(key + 9) * .49f, size * scale, key,
               Color(i % 4 ? 0x4e4941 : 0x262421).lit(.61f + .57f * rand01(key + 7)));
    }
    const int n = compact ? 4 : 8;
    Point top[8], base[8];
    for (int i = 0; i < n; ++i) {
        float a = i * 2 * Pi / n + .25f * Pi;
        Point lateral{cosf(a), sinf(a)};
        base[i] =
            lateral * (half / std::max(fabsf(lateral.x), fabsf(lateral.y))) + Point{0, 0, height * .05f};
        float phase = rand01(seed + 11 * i);
        float fall = auSmooth((age - .45f - .96f * phase) / .51f);
        float length = (.78f + phase * .22f) * height;
        float angle = fall * (.46f + .93f * rand01(seed + 57 * i));
        // Some beams shear instead of rotating as an intact post.
        length *= 1 - fall * (.16f + (i % 3 == 2 ? .68f : .38f) * phase);
        // One bay buckles first. Neighbouring frames pull sideways as
        // their ties fail, instead of converging at the slab centre.
        float sway = a + 1.48f * (rand01(seed + 41 * i) - .5f);
        if (i % 3 == 2)
            sway += Pi;
        top[i] = base[i] + Point{-cosf(sway) * sinf(angle), -sinf(sway) * sinf(angle), cosf(angle)} * length;
        frame.beam(base[i], top[i], .013f * span, Color(i % 2 ? 0x5b3726 : 0x443c38));
        if (!compact) {
            Point edge = Point{-lateral.y, lateral.x} * (.014f * span);
            frame.beam(base[i] - edge, top[i] - edge, .0045f * span, 0x797264);
            frame.beam(base[i] + edge, top[i] + edge, .0045f * span, 0x292626);
            auto stub = top[i] + Point{-.08f, .03f, .065f} * height;
            frame.beam(top[i], stub, .006f * span, 0x604733);
            frame.beam(stub, stub + Point{-.02f, -.04f, .12f} * height, .003f * span, 0x777169);
            frame.beam(top[i], top[i] + Point{.07f, -.02f, .11f} * height, .004f * span, 0x26201c);
            frame.box(base[i].x, base[i].y, 0, .071f * span, .065f * span, .10f * height, 0x534b43);
        }
    }
    for (int i = 0; i < n; ++i) {
        int j = (i + 1) % n;
        float failure = auSmooth((age - .66f - .57f * rand01(seed + 97 * i)) / .64f);
        Point end = top[j];
        if (i % 3 != 0)
            end = top[j] + (base[j] - top[j]) * failure;
        frame.beam(top[i], end, .011f * span, 0x352f29);
        if (!compact && i % 2 == 0)
            frame.beam(base[i], end, .005f * span, 0x7a5c3f);
    }
    // Old sheet steel lies across the twisted trusses, exposing an open core.
    for (int i = 0; i < (compact ? 2 : 7); ++i) {
        unsigned k = seed + i * 93;
        float a = 2.4f * i + seed % 7 + rand01(k) * .73f;
        float r = span * (.13f + .48f * rand01(k + 83));
        float fall = auSmooth((age - .62f - .31f * rand01(k)) / .72f);
        Point platePos =
            p + Point{cosf(a) * r, sinf(a) * r, height * (.073f + .46f * (1 - fall) + .08f * rand01(k))};
        auto paint = Color(i % 3 == 0 ? 0x533b2c : 0x414246);
        float tilt = .11f + .76f * rand01(k + 7);
        float length = span * (.054f + .061f * rand01(k + 23)) * scale;
        plate(s.actors, platePos, a, tilt, length, paint);
        if (!compact) {
            Point rise = Point{cosf(a) * cosf(tilt), sinf(a) * cosf(tilt), sinf(tilt)} * length;
            Point edge = Point{-sinf(a), cosf(a), 0} * (length * .22f);
            Point top =
                platePos + Point{-cosf(a) * sinf(tilt), -sinf(a) * sinf(tilt), cosf(tilt)} * (length * .15f);
            Model rib(s.actors, top);
            for (int j = -1; j <= 1; ++j)
                rib.beam(edge * j - rise * .86f, edge * j + rise * .67f, length * .035f, paint.lit(1.43f));
        }
    }
}

// Continue the actual falling actor with the same mesh and an arrested
// roll. Wrecks are never added to World, picking, team markers or radar.
static void settle(art::Instance &a, float elapsed, float altitude, float life) {
    const auto &m = art::models[a.slot];
    const bool air = fieldRole(a.slot) == Jet;
    float contact = air ? sqrtf(altitude / 5.f) : .13f;
    float landing = auSmooth((elapsed - contact + .11f) / .38f);
    float side = a.seed < .5f ? -1.f : 1.f;
    float tip = auSmooth(elapsed * 3.f);
    a.scale = m.fieldScale;
    a.age = 2;
    a.integrity = -.1f;
    a.blackout = 1;
    a.ride.bank = side * (air ? (2.4f * std::min(contact, elapsed) * (1 - landing) + .36f * landing)
                              : (.22f + .27f * a.seed) * tip);
    a.ride.pitch =
        air ? (-.98f * elapsed * (1 - landing) - .21f * landing) : -(.09f + .13f * a.seed) * landing;
    a.aim = a.yaw + side * landing * (.54f + a.seed * .51f);
    float height = m.top * a.scale;
    float depth = std::max(.10f, height * (air ? .45f : .32f));
    a.pos.z = .03f + std::max(0.f, altitude - 5 * elapsed * elapsed) - depth * landing -
              (1 - life) * (height + .73f);
}
// Arrest the buckled shell on its frame rather than letting it vanish.
// Suppress all live machinery and leave the exposed trusses visible.
static void ruin(art::Instance &a, float fall, float life) {
    const auto &m = art::models[a.slot];
    a.scale = (fieldRole(a.slot) >= 0 && spec[a.slot].radius ? 1.98f : .76f) / m.radius;
    a.yaw = a.aim = Pi / 2;
    a.blackout = 1;
    a.age = 2;
    a.lean = std::min(fall, .69f + .047f * a.seed);
    a.integrity = a.lean > .47f ? -.1f : .03f;
    a.pos.z = .03f - (1 - life) * (m.top * a.scale + .1f);
}
static void hulk(const debris::Scar &s, Point p, float life) {
    art::Instance a{};
    a.slot = s.slot;
    a.side = std::clamp(s.owner, 0, MaxPlayers - 1);
    a.pos = p;
    a.seed = rand01(s.x * 31 + s.y);
    a.yaw = s.yaw;
    if (s.building()) {
        float r = fieldRole(s.slot) >= 0 && !spec[s.slot].radius ? 1.25f : 2.6f;
        a.stage = std::clamp(1.f - (1.f - s.span / r) / .65f, 0.f, 1.f);
        ruin(a, 1.f, life);
    } else
        settle(a, 2.f, 0, life);
    art::queue.push_back(a);
}

static void remains(Scene &scene, const World &g, float ticks, Plume &plume) {
    const bool compact = scene.cam.scale() < 43 || scene.quality < 2;
    int shells = compact ? 18 : 64;
    int structures = compact ? 12 : 32;
    int smokes = compact ? 4 : 10;
    for (auto *list : {&field.scars.wrecks, &field.scars.shells})
        for (auto it = list->rbegin(); it != list->rend(); ++it) {
            auto &s = *it;
            float age = (ticks - s.born) / Hz - s.impact;
            if (age < 0 || age >= s.lifetime())
                continue;
            Point p{float(s.x) / U, float(s.y) / U, .028f};
            int c = cell(s.x / U, s.y / U);
            if (!seen(scene, g, c) || !nearView(scene, p, 2 * s.span + 1))
                continue;
            if (s.crater() && s.type != 7 && shells-- <= 0)
                break;
            float life = 1 - auSmooth((age / s.lifetime() - .79f) / .21f);
            unsigned seed = s.x * 71 + s.y * 157 + s.slot;
            float dark = life * auSmooth(age * 4);
            if (dark <= 0)
                continue;
            crater(scene.shadows, p, s.span, dark, seed, g.map.tile[c],
                   compact || (s.crater() && s.type != 7));
            if (s.crater() || structures-- <= 0)
                continue;
            if (s.building()) {
                float scale = life * auSmooth((age - .49f) * 4.f);
                if (scale < .007f)
                    continue;
                if ((ticks - s.born) >= 1.9f * Hz && design(s.slot))
                    hulk(s, p, life);
                framework(scene, p, s.span, age, scale, seed, compact);
            } else if ((ticks - s.born) >= 22 && design(s.slot) && fieldRole(s.slot) >= Miner) {
                // During its first 22 ticks the original Effect owns the mesh.
                hulk(s, p, life);
            }
            if (age < .42f)
                continue;
            if (smokes > 0 && !scene.strategic()) {
                float strength = 1 - auSmooth(age / (s.building() ? 13.f : 7.f));
                if (strength > .05f) {
                    --smokes;
                    Point vent = p + Point{-.08f, .044f, .15f} * s.span;
                    plume.burning(vent, s.building() ? .75f : .48f, ticks / Hz, int(seed % 1999), strength);
                    if (s.building() && !compact) {
                        Point edge = vent + Point{.33f, -.28f, 0} * s.span;
                        plume.leak(edge, .92f, ticks / Hz, int(seed % 100), strength);
                    }
                }
            }
        }
}

} // namespace fieldfx
static void reset() {
    fieldfx::field = {};
}
static void history(Scene &s, const World &g, Plume &plume) {
    auto &history = fieldfx::field;
    if (s.exhibit || s.editing || !s.detail() || s.reduceMotion) {
        if (history.tick >= 0)
            reset();
        return;
    }
    auto observer = s.reveal ? MaxPlayers : s.me;
    if (observer != history.viewer || g.tick < history.tick) {
        reset();
        history.viewer = observer;
    }
    if (history.tick != g.tick)
        fieldfx::sample(s, g);
    float ticks = g.tick + s.blend + s.afterMatch;
    fieldfx::impressions(s, g, ticks);
    if (s.afterMatch < 2 * Hz)
        fieldfx::remains(s, g, ticks, plume);
}
static void disturb(const Scene &s, const World &g, int i, art::Instance &tree) {
    if (s.reduceMotion || !fieldfx::seen(s, g, i))
        return;
    auto d = fieldfx::field.bend[i];
    float decay = expf(-.254f * (s.blend + s.afterMatch));
    float k = decay / std::max(1.f, hypotf(d.x, d.y) / 15.f);
    tree.ride.pitch = d.x * k;
    tree.ride.bank = d.y * k;
}
static void remnant(const Scene &scene, const World &g, const Effect &f) {
    auto count = art::queue.size();
    art::remnant(scene, f);
    if (count == art::queue.size() || !scene.detail() || personnel(f) || fieldRole(f.slot) == Boat)
        return;
    const int c = cell(f.x / U, f.y / U);
    if (!valid(c) || g.map.tile[c] == Water || g.map.tile[c] == Rock)
        return;
    auto &a = art::queue.back();
    if (f.type == 5)
        fieldfx::ruin(a, a.lean, 1);
    else if (f.type == 1)
        fieldfx::settle(a, scene.effectTicks(f) / Hz, effectHeight(f), 1);
}
