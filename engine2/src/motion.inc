// Short-lived field animation. Positions are in map space, never screen pixels.
namespace motionfx {
static bool personnel(const Effect &f) {
    return f.type == 1 && f.slot >= AU_P_E1 && f.slot < AU_P_DLPH;
}
static bool burning(const Entity &e) {
    return e.ready() && (e.burn || (!e.stats().infantry() && e.hp < e.stats().hp * .45f));
}
static float radius(const Effect &f) {
    if (f.type == 5) {
        float r = fieldRole(f.slot) >= 0 && f.slot && !spec[f.slot].radius ? 1.25f : 2.6f;
        return f.duration ? r * (1 - .65f * f.work / f.duration) : r;
    }
    return f.type == 1 ? 1.f : f.type == 4 ? .15f : .54f;
}

static void sparks(Plume &plume, Point p, unsigned seed, float age, float size, int count) {
    // Sample the tip and tail on the same parabola. No streak changes length
    // when the framerate changes or a camera turns.
    for (int i = 0; i < count; ++i) {
        float k = rand01(seed + i * 47);
        float t = age - .06f * k;
        if (t < 0 || t > .17f + .23f * k)
            continue;
        float angle = 2.4f * i + seed % 73;
        Point v{cosf(angle) * (1.9f + 1.6f * k), sinf(angle) * (1.9f + 1.6f * k),
                .55f + 3.1f * rand01(seed + i * 19)};
        Point tip = p + (v * t - Point{0, 0, 8 * t * t}) * size;
        if (tip.z <= .04f)
            continue;
        float lag = std::min(t, .026f + .019f * k);
        Point tail = tip - (v - Point{0, 0, 16 * t - 8 * lag}) * (lag * size);
        plume.ember(tip, tail, (.0041f + .0034f * k) * size, 1 - t * 2.4f);
    }
}

static void site(const Scene &scene, const Entity &e, const art::Instance &a, Plume &plume) {
    if ((!e.work && !e.selling) || scene.cam.scale() < 19)
        return;
    float r = e.stats().radius ? 1.34f : .54f;
    float stage = a.stage;
    float t = (scene.tick + scene.blend) / Hz;
    float strength = auSmooth(stage * 9) * auSmooth((1 - stage) * 6);
    // Dust at the rising slab, then two travelling welds along the shell.
    for (int j = 0; j < 10; ++j) {
        float angle = j * 2.4f + e.id;
        float u = fmodf(1.42f * t + j * .37f, 1.f);
        float spread = r * (.46f + .53f * auSmooth(stage * 3) + .26f * u);
        Point p = a.pos + Point{cosf(angle) * spread, sinf(angle) * spread, .13f + .23f * u};
        float opacity = strength * (e.selling || stage < .4f ? .5f : .18f);
        plume.puff(p, r * (.2f + .28f * u), Color(0x877c69, opacity * (1 - u)), .74f, true);
    }
    if (a.fold || e.selling || stage < .12f || stage > .98f || scene.cam.scale() < 32)
        return;
    float z = a.scale * art::models[a.slot].top * (.10f + .56f * auSmooth(stage));
    for (int j = 0; j < 2; ++j) {
        float phase = t * 3.7f + .49f * j + e.id;
        float pulse = phase - floorf(phase);
        float path = 3.8f * stage + j * 2;
        float along = (2 * (path - floorf(path)) - 1) * .84f;
        Model edge(plume.mesh, a.pos, int(path) * Pi / 2);
        Point p = edge.tr({.79f * r, along * r, z});
        float flash = strength * (1 - auSmooth(pulse * 2.2f));
        plume.puff(p, .27f, Color(0x65baff, flash).lit(2.2f));
        plume.puff(p, .086f, Color(2.6f, 3.f, 3.f, flash));
        sparks(plume, p, int(phase), pulse * .31f, .59f, 6);
    }
}

// Leave dust and bow waves at the actual sampled wheel and hull positions.
// A stop drains the last samples. A teleport or a hidden interval breaks the trail.
static void trail(Scene &scene, const World &g, const Entity &e, const art::Instance &a, art::State &state,
                  Plume &plume) {
    bool boat = e.kind == Boat;
    auto &track = state.track;
    float t = (g.tick + scene.blend + scene.afterMatch) / Hz;
    float life = boat ? 1.52f : .90f;
    if (scene.cam.scale() < (boat ? 21 : 35) || (!track.empty() && t < track.back().t)) {
        track.clear();
        return;
    }
    while (!track.empty() && t - track.front().t >= life)
        track.erase(track.begin());
    float length = a.scale * art::models[a.slot].radius;
    Point back{-cosf(a.yaw), -sinf(a.yaw)};
    Point stern = a.pos + back * (length * (boat ? .52f : .59f));
    stern.z = boat ? .044f : .12f;
    if (boat && a.speed > .1f && g.winner < 0) {
        // Two narrow sheets diverge from the bow at water level. The hull
        // occludes the inner edge and the wake samples below carry the turn.
        Point across{back.y, -back.x};
        for (float sign : {-1.f, 1.f}) {
            Vertex last{}, outer{};
            for (int j = 0; j <= 9; ++j) {
                float f = j / 9.f, width = .055f + .18f * f;
                float ripple = .014f * sinf(e.id + 14 * f - 6 * t);
                Point p = a.pos + back * (length * (1.14f * f - .81f)) +
                          across * (sign * length * (.065f + .30f * sqrtf(f) + ripple));
                p.z = .043f;
                int c = cell(int(floorf(p.x)), int(floorf(p.y)));
                if (!valid(c) || g.map.tile[c] != Water ||
                    (!scene.reveal && g.players[scene.me].sight[c] != 2))
                    break;
                float foam = a.speed * (.55f - .45f * f) * auSmooth((1 - f) * 4);
                Vertex tip{p, Color(0xdaf9ff, foam)};
                Vertex edge{p + across * (sign * width), Color(0xabecfb, 0)};
                if (j)
                    scene.lights.v.insert(scene.lights.v.end(), {last, tip, outer, tip, edge, outer});
                last = tip;
                outer = edge;
            }
        }
    }
    if (a.speed > .25f && g.winner < 0 && (track.empty() || t - track.back().t > .105f)) {
        if (!track.empty()) {
            Point delta = stern - track.back().p;
            if (hypotf(delta.x, delta.y) > 1.32f)
                track.clear();
        }
        track.push_back({stern, {back.y, -back.x}, t});
    }
    if (track.empty())
        return;
    struct Line {
        Point tip, spread;
        float alpha = 0;
    } last[2];
    for (auto &k : track) {
        float u = (t - k.t) / life;
        float fade = 1 - auSmooth(u);
        int c = cell(int(floorf(k.p.x)), int(floorf(k.p.y)));
        if (!valid(c) || (!scene.reveal && g.players[scene.me].sight[c] != 2) ||
            (g.map.tile[c] == Water) != boat) {
            last[0] = last[1] = {};
            continue;
        }
        bool paved = g.map.tile[c] == Road;
        unsigned seed = unsigned(k.t * 83) + e.id;
        if (boat) {
            for (int i = 0; i < 2; ++i) {
                Point side = k.side * (i ? -1.f : 1.f);
                // Feather both edges and join the sampled sections through a turn.
                float noise = rand01(seed + 39 * i);
                Point tip = k.p + side * (length * .18f + u * .83f + .085f * noise);
                Point spread = side * (.13f + .14f * noise + .20f * u);
                Line &l = last[i];
                float alpha = .72f * fade;
                if (l.tip.z > 0) {
                    Color foam(0xd6fcff);
                    Vertex a{l.tip, foam.alpha(l.alpha)}, b{tip, foam.alpha(alpha)};
                    for (float sign : {-1.f, 1.f}) {
                        Vertex left{l.tip + l.spread * sign, foam.alpha(0)},
                            right{tip + spread * sign, foam.alpha(0)};
                        scene.lights.v.insert(scene.lights.v.end(), {a, b, left, b, right, left});
                    }
                }
                l = {tip, spread, alpha};
            }
        }
        if (!boat && t - k.t < .9f) {
            float v = (t - k.t) / .9f;
            Point p = k.p + k.side * ((rand01(seed) - .5f) * .71f) + Point{.26f * v, .08f * v, .43f * v};
            float density = (paved ? .26f : .57f) * (1 - auSmooth(v));
            plume.puff(p, .23f + v * .36f, Color(g.map.tile[c] == Sand ? 0x897c63 : 0x7e715e, density), .84f,
                       true);
        }
    }
}

// Two-sided torn plates with an angled edge and a raised lip. Compute the
// tumble in three dimensions so the shard also casts a changing shadow.
static void plate(Mesh &mesh, Point p, float yaw, float pitch, float size, Color paint) {
    float x = cosf(yaw), y = sinf(yaw), c = cosf(pitch), s = sinf(pitch);
    Point a = Point{x * c, y * c, s} * size, b = Point{-y, x, 0} * (.56f * size);
    Point n = Point{-x * s, -y * s, c} * (.14f * size);
    // Buckle one end and shear a notch out of the opposite edge.
    Point v[] = {
        p - a - b,        p + a * .69f - b,        p + a - b * .24f + n * 1.87f, p + a * .58f + b + n * 1.23f,
        p + a * .13f + b, p - a * .21f + b * .44f, p - a * .41f + b * .93f,      p - a + b * .68f};
    for (int j = 0; j < 8; ++j) {
        Point from = v[j], to = v[(j + 1) % 8];
        mesh.tri(p + n, from + n, to + n, paint.lit(.83f + c * .38f + (j == 2 ? .27f : 0.f)));
        mesh.tri(p - n, to - n, from - n, paint.lit(.58f));
        mesh.quad(from - n, to - n, to + n, from + n, j == 1 || j == 4 ? Color(0xb6aa8e) : paint.lit(.42f));
    }
}

// Angular fragments use a broken ridge and chipped corners. Offset tips and
// asymmetric shoulders keep the silhouette faceted even when resting.
static void rubble(Mesh &mesh, Point p, float yaw, float pitch, float size, unsigned key, Color color) {
    float c = cosf(yaw), s = sinf(yaw), u = cosf(pitch), v = sinf(pitch);
    Point a = Point{c * u, s * u, v} * size, b = Point{-s, c, 0} * size, n = Point{-c * v, -s * v, u} * size;
    Point top = p + n * (.46f + .47f * rand01(key)) + a * (rand01(key + 1) - .5f) + b * .16f;
    Point foot = p - n * .53f - a * .11f;
    Point sides[] = {p + a - b * .37f,        p + a * .63f - b * .81f, p - a * .43f - b * .86f,
                     p - a * .92f + b * .16f, p - a * .81f + b * .68f, p + a * .56f + b * .71f};
    for (int k = 0; k < 6; ++k) {
        Point x = sides[k], y = sides[(k + 1) % 6];
        Point lip = top + (x - top) * (.41f + .39f * rand01(key + 11 * k));
        Point end = top + (y - top) * (.41f + .39f * rand01(key + 11 * ((k + 1) % 6)));
        lip = lip + n * .11f;
        end = end + n * .11f;
        mesh.tri(lip, end, top, color.lit(.91f + .41f * rand01(key + k * 41)));
        mesh.quad(x, y, end, lip, color.lit(.57f + .39f * rand01(key + k * 63)));
        mesh.tri(y, x, foot, color.lit(.38f + .21f * rand01(key + k * 53)));
    }
}
static void spray(Plume &plume, Point p, float t, float size, int seed) {
    if (t < 0 || t >= .86f)
        return;
    float u = t / .86f;
    p.z = .06f;
    halo(plume.mesh, p, size * (.26f + 1.28f * sqrtf(u)), .043f, Color(0xc1f5ff, .53f * (1 - u)));
    for (int i = 0; i < 10; ++i) {
        float k = rand01(seed + 37 * i), a = 2.4f * i;
        Point d{cosf(a) * .81f, sinf(a) * .81f, (1 - u) * (2.7f + k * 3.f)};
        Point q = p + d * (u * size);
        plume.puff(q, (.18f + .18f * u) * size, Color(0xd1f6ff, .73f * (1 - u)), 1.9f - u);
    }
}

static void wreck(Scene &scene, const World &g, const Effect &f, Plume &plume, int &budget) {
    float t = scene.effectTicks(f) / Hz;
    bool site = f.type == 5;
    float life = float(f.lifetime()) / Hz;
    if (t >= life || personnel(f) || budget <= 0 || !scene.detail())
        return;
    float size = radius(f);
    Point p{float(f.x) / U, float(f.y) / U, .035f};
    unsigned seed = f.x * 71 + f.y * 157 + f.slot;
    bool water = g.map.tile[cell(f.x / U, f.y / U)] == Water;
    float crash = f.air ? sqrtf(effectHeight(f) / 5.f) : 0.f;
    if (water)
        spray(plume, p, t - crash, size, seed);
    else if (t >= crash) {
        float fade = (1 - auSmooth((t / life - .61f) / .39f)) * auSmooth((t - crash) * 9);
        // A feathered, irregular burn pattern. Every tip is fixed at the same
        // location for the entire life of the event, including during zoom.
        auto tip = [&](int i) {
            i %= 39;
            float a = 2 * Pi * i / 39;
            return p + Point{cosf(a), .92f * sinf(a)} * (size * (.66f + .59f * rand01(seed + i)));
        };
        auto edge = Color(0x472919, 0);
        Point last = tip(0);
        for (int j = 1; j <= 39; ++j) {
            Point next = tip(j);
            Color soot(0x181317, .91f * fade);
            scene.shadows.v.insert(scene.shadows.v.end(), {{p, soot}, {last, edge}, {next, edge}});
            last = next;
        }
    }

    int pieces = site ? 22 : 9;
    if (scene.quality < 2 || scene.cam.scale() < 38)
        pieces /= 2;
    pieces = std::min(budget, pieces);
    budget -= pieces;
    for (int i = 0; i < pieces; ++i) {
        unsigned key = seed + i * 59;
        float a = i * 2.4f + rand01(key + 2), k = rand01(key + 3);
        float start = site ? .07f + .54f * k : .015f * k;
        float age = t - start;
        if (age < 0)
            continue;
        float speed = (site ? 3.9f : 2.35f) * (.54f + .77f * rand01(key + 7));
        float h = .29f * size + effectHeight(f);
        float up = (site ? 4.8f : 3.f) * (.36f + .68f * rand01(key + 19));
        // Large pieces absorb less launch energy per unit mass, then
        // crush on contact. Gravity is the same for all fragments.
        bool block = site && i % 3 == 2;
        float impulse = block ? .57f : i % 3 == 1 ? .83f : 1.f;
        up *= impulse;
        float vx = cosf(a) * speed * impulse, vy = sinf(a) * speed * impulse;
        auto pose = debris::at(g.map, p.x, p.y, p.z + h, vx, vy, up, age, block ? .49f : 1.f);
        auto visible = [&](float x, float y) {
            int tile = cell(int(floorf(x)), int(floorf(y)));
            return valid(tile) && (scene.reveal || g.players[scene.me].sight[tile] == 2);
        };
        // Keep the splash or the puff at the point of contact, even when
        // the fragment has already rebounded onto another surface.
        if (pose.contacts && pose.material >= 0 && pose.sinceImpact < .23f &&
            visible(pose.impactX, pose.impactY)) {
            float u = pose.sinceImpact / .23f;
            Point hit{pose.impactX, pose.impactY, pose.impactZ + .06f};
            if (pose.material == Water) {
                plume.puff(hit + Point{0, 0, .26f * u}, .13f, Color(0xc4f6ff, .75f * (1 - u)), 2.f);
                halo(plume.mesh, hit, .08f + .31f * u, .026f, Color(0xc7f9ff, .67f * (1 - u)));
            } else if (pose.material == Road || pose.material == Rock) {
                if (!scene.reduceFlash && pose.contacts == 1)
                    sparks(plume, hit, key, pose.sinceImpact, .34f, 3);
            } else if (pose.contacts == 1) {
                unsigned dust = pose.material == Sand ? 0x988463 : 0x75634b;
                plume.puff(hit + Point{.08f * u, 0, .12f * u}, .12f + .21f * u, Color(dust, .51f * (1 - u)),
                           .76f, true);
            }
        }
        if (pose.gone || !visible(pose.x, pose.y))
            continue;
        Point q{pose.x, pose.y, pose.z};
        float w = (.038f + .10f * rand01(key + 9)) * (site ? 1.29f : .83f);
        w *= 1 - auSmooth((t / life - .73f) / .27f);
        float pitch = (3.f + 12.f * k) * pose.spin * auSmooth(q.z / .24f);
        q.z += .034f + w * .16f;
        Color paint(i % 2 ? 0x786658 : 0x464b53);
        if (i % 4 == 0 && f.owner >= 0 && f.owner < MaxPlayers) {
            Color team(PaintColors[f.owner]);
            paint = Color(.137f + .33f * team.r, .12f + .33f * team.g, .124f + .33f * team.b, 1);
        }
        float yaw = a + pose.spin * (4.f + 5.f * k);
        if (block) {
            q.z += w * .47f;
            rubble(scene.actors, q, yaw, pitch, w * 1.25f, key, Color(0x6c6358));
        } else if (i % 3 == 1) {
            Model girder(scene.actors, q, yaw);
            Point d{cosf(pitch) * 1.47f * w, 0, sinf(pitch) * 1.47f * w};
            girder.beam(d * (-1.f), d, .17f * w, paint);
            girder.beam(d, d + Point{.55f * w, .34f * w, .19f * w}, .13f * w, paint.lit(.67f));
        } else {
            plate(scene.actors, q, yaw, pitch, w, paint.lit(.83f));
        }
        if (!pose.contacts && i % 3 == 0) {
            float flight = (up + sqrtf(up * up + 2 * debris::gravity * (p.z + h))) / debris::gravity;
            float glow = (1 - age / flight) * (1 - auSmooth(t / life));
            plume.puff(q, w * 1.93f, Color(2.f, .48f, .04f, glow));
            for (int j = 1; j <= 3; ++j) {
                float lag = .042f * j;
                if (age < lag)
                    break;
                Point prev = q - Point{vx, vy, up - debris::gravity * (age - .5f * lag)} * lag;
                plume.puff(prev, w * (1.24f + .33f * j), Color(0x49443f, .48f * glow), 1, true);
            }
        }
    }
}

// The main flash predates structural failure. Small fuel pockets then ignite
// along the roofline before a heavier ring of dust reaches the ground.
static void destruction(Plume &plume, Point p, float t, const Effect &f, float size) {
    int seed = f.x + 51 * f.y;
    if (personnel(f)) {
        if (t < .45f && !f.air)
            plume.puff(p, .19f + .36f * t, Color(0x766956, .36f * (1 - t / .45f)), .71f, true);
        return;
    }
    bool site = f.type == 5;
    float life = float(f.lifetime()) / Hz;
    float age = t / life;
    p.z += size * .28f;
    plume.burst(p, size * (site ? .72f : .89f), age, seed);
    if (t < .52f)
        sparks(plume, p, seed, t, site ? 1.55f : 1.f, site ? 21 : 11);
    if (site) {
        for (int i = 0; i < 4; ++i) {
            float start = .19f + i * .29f;
            float u = (t - start) / 1.48f;
            if (u < 0 || u >= 1)
                continue;
            float a = i * 2.4f + seed % 23;
            Point q = p + Point{cosf(a) * .44f, sinf(a) * .44f, .29f - i * .11f} * size;
            plume.burst(q, size * .34f, u, seed + i * 19);
            sparks(plume, q, seed + i, t - start, 1.18f, 9);
        }
        if (t > .82f) {
            float u = (t - .82f) / (life - .82f);
            for (int i = 0; i < 18; ++i) {
                float a = i * 2.4f, k = rand01(i + seed);
                float reach = (.36f + sqrtf(u) * (.48f + .31f * k)) * size;
                Point q{p.x + cosf(a) * reach + u * .66f, p.y + sinf(a) * reach, .19f + u * (.61f + k)};
                plume.puff(q, size * (.24f + .31f * u), Color(0x776e63, .75f * auSmooth(u * 8) * (1 - u)),
                           .8f, true);
            }
        }
    } else if (f.air) {
        float drop = std::max(0.f, effectHeight(f) - 5 * t * t);
        Point q{p.x, p.y, .18f + drop};
        plume.puff(q, .45f, Color(1.9f, .43f, .04f, 1 - age));
        float impact = (t - sqrtf(effectHeight(f) / 5.f)) / .49f;
        if (impact >= 0 && impact < 1)
            plume.burst(q, .76f, impact, seed + 4);
    }
}
// Keep the danger ring at the simulation radius for the entire fallout
// window. The blast front outruns the column and fades independently.
static void fallout(Plume &plume, Point p, float age, float fade, bool detail) {
    halo(plume.mesh, p, 4, .095f, Color(0xb6fc3c, fade * .81f));
    for (int i = 0; i < (detail ? 36 : 14); ++i) {
        float u = fmodf(age * .46f + rand01(i * 7), 1.f);
        Point q = p + Point{cosf(4 * i), sinf(4 * i)} * (3.56f * sqrtf(rand01(i)));
        q = q + Point{u * .29f, .06f * u, .38f * u};
        plume.puff(q, .33f + .52f * u, Color(0xb0ec52, fade * .41f * sinf(Pi * u)), .84f);
    }
    if (age >= 4.8f)
        return;
    float rise = 1 - expf(-1.37f * age);
    if (age < 1.35f) {
        float u = age / 1.35f;
        plume.puff(p + Point{0, 0, .81f}, 2.74f + u, Color(3.43f, 2.16f, 1.06f, 1 - auSmooth(u * 2.35f)));
        for (int i = 0; i < (detail ? 28 : 12); ++i) {
            float a = i * 2.4f;
            Point q = p + Point{cosf(a), sinf(a)} * (4.36f * sqrtf(u));
            plume.puff(q, .6f + u * .54f, Color(0x897a68, .74f * (1 - u)), .57f, true);
        }
    }
    float alpha = 1 - auSmooth((age - 1.7f) / 3.1f);
    float fire = 1 - auSmooth((age - .45f) / 2.4f);
    float height = 3.26f * rise + .33f * age;
    Point wind{.13f * age, .06f * age, height};
    for (int i = 0; i < 10; ++i) {
        float u = i / 10.f;
        Point q = p + wind * u + Point{.12f * cosf(i * 2 + age), .12f * sinf(i * 2 + age), 0};
        float r = .58f + 1.12f * fabsf(u - .51f);
        plume.puff(q, r, Color(0x393635, alpha * .91f), 1.15f, true);
        plume.puff(q, r * .74f, Color(2.f, .53f, .08f, .76f * fire));
    }
    // A rolling torus curls out and back over the top of the column.
    for (int j = 0; j < (detail ? 36 : 15); ++j) {
        float a = j * 2.4f, roll = age * 2.65f + rand01(j) * 6.28f;
        float span = rise * (1.21f + .27f * cosf(roll) + .11f * age);
        Point q = p + wind + Point{span * cosf(a), span * sinf(a), .39f * sinf(roll)};
        float r = (.83f + .46f * rand01(j + 3)) * (.69f + .45f * rise);
        plume.puff(q, r, Color(j % 2 ? 0x353338 : 0x615952, alpha * .89f), 1.f, true);
        if (fire > 0)
            plume.puff(q - Point{0, 0, .19f}, r * .91f, Color(2.42f, .59f + rand01(j) * .45f, .09f, fire));
    }
    plume.puff(p + wind, .65f + 1.11f * rise, Color(0x5c554f, alpha * .81f), .87f, true);
}
#include "aftermath.inc"
} // namespace motionfx
