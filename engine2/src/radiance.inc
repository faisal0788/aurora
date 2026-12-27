// Combat emitters use the same interpolated world coordinates and line of sight
// as the visible effects. No simulation state survives a frame.
namespace radiance {
static bool visible(const Scene &scene, const World &g, Point p) {
    int i = cell(int(floorf(p.x)), int(floorf(p.y)));
    return valid(i) && (scene.reveal || g.players[scene.me].sight[i] == 2);
}
struct Tracer {
    Point p, tail;
    unsigned color;
};
// Shots lose their first tick in the step that creates them. The final
// interpolation interval must reach the impact point even for a two-tick shot.
static float progress(const Shot &s, float blend) {
    return std::clamp((s.total - s.life - 1 + blend) / std::max(1, s.total - 1), 0.f, 1.f);
}
static float launchHeight(const Shot &s) {
    if (s.kind == Pad)
        return 6.52f;
    return s.launchAir ? .16f + s.launchAir * (Entity::fixedWingSlot(s.sourceSlot) ? 2.6f : 1.54f) / Hz
           : spec[s.sourceSlot].infantry() ? .37f
           : s.kind < Miner                ? .92f
                                           : .53f;
}
static Tracer tracer(const Scene &scene, const World &g, const Shot &s) {
    float f = progress(s, scene.blend);
    float from = launchHeight(s), to = s.targetAir ? .14f + s.targetAir * 2.42f / Hz : .31f;
    float tx = s.tx, ty = s.ty;
    auto a = spec[s.sourceSlot].ability;
    if (auto *v = g.find(s.target); v && (scene.reveal || g.visible(scene.me, *v))) {
        auto q = scene.at(*v);
        if (s.targetAir)
            to = q.z + .14f;
        if ((s.targetAir && v->kind == Jet && v->air) || (a == Hunter && v->kind == Boat)) {
            tx = q.x * U;
            ty = q.y * U;
        } else if (!v->building()) {
            // Meet the target where it is drawn.
            auto lag = scene.slip(*v);
            tx += lag.x * U * f;
            ty += lag.y * U * f;
        }
    }
    Point start{s.x / float(U), s.y / float(U), from};
    if (auto *v = g.find(s.shooter); v && (scene.reveal || g.visible(scene.me, *v)))
        start = start + scene.slip(*v) * (1 - f);
    Point end{tx / U, ty / U, to};
    float distance = hypotf(end.x - start.x, end.y - start.y);
    if (s.shooter && spec[s.sourceSlot].range > 1) {
        float reach = spec[s.sourceSlot].infantry() ? .24f : .78f;
        start = start + Point{end.x - start.x, end.y - start.y} * (reach / std::max(reach, distance));
    }
    float arc = s.launchAir || s.targetAir || spec[s.sourceSlot].infantry() ? .5f : 2.7f;
    auto at = [&](float u) { return start + (end - start) * u + Point{0, 0, arc * u * (1 - u)}; };
    Point p = at(f);
    unsigned color = a == ArcBolt                                                      ? 0x53caff
                     : a == Stasis || a == StaticField || a == Scramble || a == Jammer ? 0xd586ff
                     : a == Leech || a == Blight                                       ? 0x96ef70
                     : a == Barrage || a == SiegeFire                                  ? 0xff8043
                                                                                       : 0xffe172;
    return {p, at(std::max(0.f, f - .092f)) - p, color};
}
// A shot outlives a destroyed or concealed source. Gate the barrel flash
// separately, including when the visible tracer crosses a sight boundary.
static bool origin(const Scene &scene, const World &g, const Shot &s, Point &p) {
    if (!s.shooter || spec[s.sourceSlot].range <= 1)
        return false;
    auto *actor = g.find(s.shooter);
    if (!actor || actor->carrier || (!scene.reveal && !g.visible(scene.me, *actor)))
        return false;
    Point d{float(s.tx - s.x), float(s.ty - s.y)};
    float reach = spec[s.sourceSlot].infantry() ? .24f : .78f;
    p = scene.at(*actor) + d * (reach / std::max(1.f, hypotf(d.x, d.y)));
    p.z += actor->building() ? .89f : s.launchAir ? .13f : actor->stats().infantry() ? .34f : .5f;
    return visible(scene, g, p);
}
static float muzzle(const Scene &scene, const World &g, const Shot &s, Point &p) {
    float u = (s.total - s.life - 1 + scene.blend) / 2.6f;
    return u >= 0 && u < 1 && origin(scene, g, s, p) ? (1 - u) * (1 - u) : 0;
}
static void flare(Plume &plume, const Scene &scene, const World &g, const Shot &s, unsigned color) {
    if (!scene.quality || scene.reduceFlash)
        return;
    Point p;
    float f = muzzle(scene, g, s, p);
    if (f > 0) {
        // Burning propellant leaves as a narrow forward cone and two brake
        // jets. A round glow alone reads as a lamp instead of a gunshot.
        bool rifle = spec[s.sourceSlot].infantry();
        float r = rifle ? .10f : .23f;
        float dx = float(s.tx - s.x), dy = float(s.ty - s.y), n = std::max(1.f, hypotf(dx, dy));
        Point ahead{dx / n, dy / n, 0}, side{-ahead.y, ahead.x, 0};
        float jitter = .82f + .36f * rand01(s.shooter * 31 + s.total * 7 + s.tx);
        float reach = r * (rifle ? 2.5f : 3.4f) * f * jitter;
        plume.puff(p, r * (1.05f - .3f * f), Color(color, .55f * f).lit(1.45f));
        plume.jet(p, p + ahead * reach, r * .50f, .95f * f);
        if (!rifle)
            for (float sign : {-1.f, 1.f})
                plume.jet(p, p + (side * (sign * .92f) - ahead * .24f) * (reach * .52f), r * .36f, .7f * f);
        plume.puff(p, r * .34f, Color(2.6f, 2.25f, 1.65f, f));
    }
    // Pale smoke hangs at the muzzle after the flash and drifts off downwind.
    if (scene.quality < 2 || spec[s.sourceSlot].infantry() || scene.cam.scale() < 30 || s.total <= 0)
        return;
    float age = (s.total - s.life + scene.blend) / float(Hz);
    float gone = age / std::min(.55f, s.total / float(Hz)); // Clear before the shell lands.
    if (gone <= 0 || gone >= 1 || !origin(scene, g, s, p))
        return;
    float dx = float(s.tx - s.x), dy = float(s.ty - s.y), n = std::max(1.f, hypotf(dx, dy));
    for (int i = 0; i < 3; ++i) {
        float push = (.16f + .15f * i) * sqrtf(gone);
        Point q = p + Point{dx / n * push, dy / n * push, .10f * gone} + plume.wind * (.18f * gone * gone);
        plume.puff(q, .07f + (.16f + .03f * i) * gone, Color(0xa9a59c, .34f * (1 - gone)), .92f, true);
    }
}

// Keep a small fixed budget even in a 1,000-piece battle. Rank by intensity,
// radius and viewport overlap. Coalesce nearby impacts from a salvo so a
// single cluster cannot crowd out the rest of the battlefield.
constexpr int MaxLights = 12;
struct Emitter {
    Point p;
    Color rgb;
    float radius, score;
};
static Emitter lamps[MaxLights];
static int count;
static void reset() {
    count = 0;
}
static void prepare(const Scene &scene, const World &g) {
    reset();
    if (!scene.quality || scene.reduceFlash || scene.editing || scene.exhibit)
        return;
    int limit = std::min(MaxLights, 4 * scene.quality);
    auto add = [&](Point p, float radius, Color rgb, float strength) {
        if (strength < .025f || !visible(scene, g, p))
            return;
        auto q = scene.cam.screen(p);
        float reach = scene.cam.scale() * radius;
        float overlap = std::min({q.x, scene.cam.w - scene.cam.side - q.x, q.y, scene.cam.h - q.y});
        if (overlap < -reach)
            return;
        float score = strength * radius * std::min(1.f, 1 + overlap / reach);
        int slot = count;
        for (int i = 0; i < count; ++i) {
            Point d = lamps[i].p - p;
            float nearby = .37f * std::min(lamps[i].radius, radius);
            if (d.x * d.x + d.y * d.y + d.z * d.z < nearby * nearby) {
                slot = i;
                break;
            }
        }
        if (slot == limit) {
            slot = 0;
            for (int i = 1; i < limit; ++i)
                if (lamps[i].score < lamps[slot].score)
                    slot = i;
        }
        if (slot == count)
            ++count;
        else if (lamps[slot].score >= score)
            return;
        lamps[slot] = {p, rgb.lit(strength), radius, score};
    };
    for (auto &jet : rockets::emitters)
        add(jet.at, jet.radius, jet.color, jet.intensity);
    for (auto &s : g.shots) {
        if (g.winner >= 0)
            break;
        if (rockets::enabled(s) || s.kind == Array)
            continue; // The projectile renderers supplied their nozzle lights above.
        if (s.kind != Pad && spec[s.sourceSlot].range <= 1)
            continue;
        auto trace = tracer(scene, g, s);
        Point p;
        bool small = spec[s.sourceSlot].infantry();
        float flash = muzzle(scene, g, s, p);
        add(p, small ? 1.15f : 2.05f, trace.color, flash * (small ? .52f : .93f));
        add(trace.p, small ? .91f : 1.8f, trace.color, small ? .16f : .34f);
    }
    for (auto &hit : g.effects) {
        const Effect f = scene.placed(hit);
        Point p{float(f.x) / U, float(f.y) / U, .28f + effectHeight(f)};
        if (rockets::enabled(f.exhaust))
            continue;
        if (motionfx::personnel(f))
            continue;
        float ticks = scene.effectTicks(f);
        if (ticks >= f.lifetime())
            continue;
        if (f.type == 7) {
            // Fireball, then a much fainter glow at the fallout plume.
            p.z += 1.2f;
            add(p, 8.4f, 0xff9b40, 2.6f * std::max(0.f, 1 - ticks / 53));
            add(p, 4.8f, 0xb1f942, .24f * (1 - ticks / 301));
        } else if (f.type == 6 || f.type == 8) {
            p.z += .72f;
            float arc = f.type == 6 && ticks < 18 ? .6f + .37f * cosf(ticks * 2.1f) : 0;
            add(p, 5.5f, f.type == 6 ? 0x5ecaff : 0xd566ff, (1 - ticks / 47) * (.56f + arc));
        } else if (f.type == 4) {
            add(p, .81f, 0xffae60, .32f * std::max(0.f, 1 - ticks / 2.4f));
        } else if (f.type != 2 && f.type != 3) {
            bool site = f.type == 5;
            float size = motionfx::radius(f);
            p.z += size * .42f;
            float heat = std::max(0.f, 1 - ticks / (site ? 44.f : 14.f));
            add(p, .86f + 2.28f * size, 0xff7226, (.4f + .64f * size) * heat * heat);
        }
    }
    for (auto &[id, e] : g.units) {
        if (!motionfx::burning(e) || (!scene.reveal && !g.visible(scene.me, e)))
            continue;
        bool site = e.building();
        Point p = scene.at(e) + Point{0, 0, site ? 1.f : e.kind == Jet ? .12f : .38f};
        add(p, site ? 3.55f : 1.44f, 0xff611d,
            (.82f + .13f * sinf(scene.time * 23 + id)) * (site ? .62f : .36f));
    }
}

static void apply(GLuint program) {
    art::u1i(location(program, "lampCount"), count);
    if (!count)
        return;
    static auto upload = art::entry<PFNGLUNIFORM4FVPROC>("glUniform4fv");
    GLfloat position[MaxLights * 4], color[MaxLights * 4];
    for (int i = 0; i < count; ++i) {
        auto &l = lamps[i];
        int k = i * 4;
        position[k] = l.p.x;
        position[k + 1] = l.p.y;
        position[k + 2] = l.p.z;
        position[k + 3] = 1 / (l.radius * l.radius);
        color[k] = l.rgb.r;
        color[k + 1] = l.rgb.g;
        color[k + 2] = l.rgb.b;
        color[k + 3] = 0;
    }
    upload(location(program, "lampPosition[0]"), count, position);
    upload(location(program, "lampColor[0]"), count, color);
}
static const char *source = R"(
uniform int lampCount;
uniform vec4 lampPosition[12],lampColor[12];
vec3 combatLight(vec3 worldPos,vec3 normal){
    vec3 sum=vec3(0.);
    for(int i=0;i<lampCount;++i){
        vec3 d=lampPosition[i].xyz-worldPos;
        float d2=dot(d,d),r2=d2*lampPosition[i].w;
        if(r2<1.){
            float facing=max(0.,dot(normal,d)*inversesqrt(.001+d2));
            float edge=1.-r2;
            sum+=lampColor[i].rgb*(.23+.77*facing)*(edge*edge/(1.+2.7*r2));
        }
    }
    // Preserve the hue of saturated lights during overlapping salvos.
    return sum/(1.+.49*max(sum.r,max(sum.g,sum.b)));
}
)";
} // namespace radiance
