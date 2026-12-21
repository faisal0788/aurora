// Presentation-only field rig. The shared studio bones provide the authored
// proportions and gestures. These layers react to observed travel, actual
// weapon cooldowns and incoming damage, independent of the camera.
static bool footRig(int slot) {
    int style = auStyle(slot);
    return slot >= AU_P_E1 && slot < AU_P_DLPH && auBeast(slot).hip <= 0 && style != AU_FLOAT &&
           style != AU_THRONE;
}

static float strideLength(float sprint, float seed) {
    return 19.f + 2.f * seed + 15.f * sprint;
}

// Map tiles are flat. This continuous sub-tile relief supplies the small
// changes in ride height at verges, dunes and uneven ground. Blend material
// amplitudes across tile centres to avoid a kick at an invisible cell edge.
static float roadProfile(const Map &map, float x, float y) {
    int left = int(floorf(x - .5f)), top = int(floorf(y - .5f));
    auto roughness = [&](int x, int y) {
        int at = cell(x, y);
        if (!valid(at))
            return 0.f;
        switch (map.tile[at]) {
        case Road:
            return .08f;
        case Sand:
            return .49f;
        case Water:
            return 0.f;
        default:
            return .36f;
        }
    };
    float u = auSmooth(x - .5f - left), v = auSmooth(y - .5f - top);
    float base = (1 - v) * ((1 - u) * roughness(left, top) + u * roughness(left + 1, top)) +
                 v * ((1 - u) * roughness(left, top + 1) + u * roughness(left + 1, top + 1));
    return base * (sinf(3.9f * x + 2.f * y) + .47f * cosf(7.7f * y - 1.3f * x));
}
// Bilinear contact patch in the chassis frame. The same coefficients drive
// the sprung body, road wheels and moving belt links in all camera passes.
static void contactPatch(const Map &map, const ModelInfo &m, Instance &a) {
    float c = cosf(a.yaw), s = sinf(a.yaw);
    float span = std::clamp(m.radius * .54f, 9.f, 21.f);
    auto corner = [&](float fore, float side) {
        float x = fore * span * a.scale, y = side * m.gauge * a.scale;
        return roadProfile(map, a.pos.x + x * c - y * s, a.pos.y + x * s + y * c);
    };
    float fl = corner(1, 1), fr = corner(1, -1), rl = corner(-1, 1), rr = corner(-1, -1);
    a.contact = {(fl + fr + rl + rr) * .25f, (fl + fr - rl - rr) * (.25f / span), (fl - fr + rl - rr) * .25f,
                 (fl - fr - rl + rr) * (.25f / span)};
}

static void fieldPose(Instance &a, int seq, AUPalette &bones) {
    if (!footRig(a.slot) || seq == 11 || seq == 32 || seq == 8)
        return;
    auto *j = bones.joint;
    bool deployed = seq >= 27 && seq <= 31;
    bool authored = deployed && (a.slot == AU_P_E1 || a.slot == AU_P_GGI || a.slot == AU_P_DESO);
    float low = authored ? 0.f : a.crouch;
    // Follow a loaded stance with a short step out. The upper body dips on
    // a hit while both feet stay planted and the face pulls away from fire.
    if (low > .001f) {
        auto crouch = auTranslation(-.67f * low, 0, -3.57f * low);
        auto torso = auPivot(crouch, 0, -.18f * low, 0, 0, 11.4f);
        j[AU_HIPS] = auCompose(crouch, j[AU_HIPS]);
        for (int k = AU_CHEST; k < AU_FRONT; ++k)
            j[k] = auCompose(torso, j[k]);
        for (int k : {AU_HEAD, AU_ACCENT})
            j[k] = auPivot(j[k], 0, (.16f - .31f * a.flash) * low, .3f, 0, 19.1f);
    }
    if (a.kick > .001f && auStyle(a.slot) == AU_CARRY) {
        // The shoulder absorbs the first impulse and the stock rises.
        // Both hands follow the weapon, with a smaller correction at the neck.
        float force = a.kick * (1.f - .37f * a.crouch);
        auto shoulder = auPivot(auTranslation(-.52f * force, 0, 0), 0, .064f * force, 0, 0, 11.4f);
        for (int k = AU_CHEST; k < AU_FRONT; ++k)
            j[k] = auCompose(shoulder, j[k]);
        for (int k : {AU_HEAD, AU_ACCENT})
            j[k] = auPivot(j[k], 0, -.085f * force, .3f, 0, 19.1f);
    }
    if (a.reload > .001f && auStyle(a.slot) == AU_CARRY) {
        // Tuck the rifle in, roll its magazine well into view, then return
        // the support hand to the fore-end. Use the mesh's elbow socket.
        float pull = a.reload, sign = a.seed < .5f ? -1.f : 1.f;
        for (int k : {AU_LARM, AU_RARM, AU_LHAND, AU_RHAND, AU_PROP}) {
            j[k] = auPivot(j[k], 0, .47f * pull, .51f, 0, 17.66f);
            j[k] = auPivot(j[k], 1, .46f * pull, .51f, 0, 17.66f);
        }
        float w = auWidth(a.slot);
        float ez = a.slot == AU_P_GGI || a.slot == AU_P_FLAKT ? 15.838f : 15.008f;
        j[AU_LHAND] = auPivot(j[AU_LHAND], 0, -.61f * pull, 2.934f, 3.134f * w, ez);
        j[AU_LHAND] = auPivot(j[AU_LHAND], 1, -.27f * pull, 2.934f, 3.134f * w, ez);
        for (int k : {AU_HEAD, AU_ACCENT}) {
            j[k] = auPivot(j[k], 0, -.42f * pull, .3f, 0, 19.1f);
            j[k] = auPivot(j[k], 1, .12f * pull * sign, .3f, 0, 19.1f);
        }
    }
    if (authored || (low < .001f && a.speed < .01f))
        return;
    // Solve the thigh and shin lengths from the contact targets. A faster
    // actor lengthens its stride and shortens stance instead of cycling a
    // walking clip at an implausibly high cadence.
    const float sprint = auSmooth((a.speed - .32f) / .61f);
    const float stride = strideLength(sprint, a.seed);
    const float stance = (9.65f + 1.25f * sprint) / stride;
    const float moving = auSmooth(a.speed / .31f);
    for (int i = 0; i < 2; ++i) {
        float side = i ? -1.f : 1.f;
        float hx = j[AU_HIPS].m[12], hz = 11.4f + j[AU_HIPS].m[14];
        float kx = .83f + .70f * side, kz = 6.13f, ax = -.32f + 1.51f * side, az = 1.54f;
        float phase = a.gait + .58f * a.seed + .5f * i;
        phase -= floorf(phase);
        float u = auUnit((phase - stance) / (1 - stance));
        float lift = sinf(Pi * u) * auSmooth(5 * u) * auSmooth(5 - 5 * u);
        float rest = ax + (a.seed - .5f) * side * .53f + side * 2.03f * low;
        float swing =
            stride * (.5f * stance - phase + auSmooth(u)) - sprint * lift * std::max(0.f, 1 - 2 * u);
        float tx = rest + (swing - rest) * moving;
        float tz = az + moving * lift * (2.28f + 2.32f * sprint + .66f * cosf(Pi * u));
        float dx = tx - hx, dz = tz - hz, dist = std::max(.001f, hypotf(dx, dz));
        float upper = hypotf(kx, kz - 11.4f), lower = hypotf(ax - kx, az - kz);
        float along = (upper * upper - lower * lower + dist * dist) / (2 * dist);
        float bend = sqrtf(std::max(0.f, upper * upper - along * along));
        float bx = hx + (along * dx - bend * dz) / dist, bz = hz + (along * dz + bend * dx) / dist;
        j[AU_LTHIGH + i] = auPivot(j[AU_HIPS], 0, auTurn(kx, kz - 11.4f, bx - hx, bz - hz), 0, 0, 11.4f);
        j[AU_LSHIN + i] = auPivot(auTranslation(bx - kx, 0, bz - kz), 0,
                                  auTurn(ax - kx, az - kz, tx - bx, tz - bz), kx, 0, kz);
        float pitch = -(.49f + .23f * sprint) * moving * lift * cosf(Pi * u);
        j[AU_LBOOT + i] = auPivot(auTranslation(tx - ax, 0, tz - az), 0, pitch, ax, 0, az);
    }
    if (fabsf(a.sidestep) > .001f) {
        auto step = auPivot(auIdent(), 1, a.sidestep, 0, 0, 0);
        for (int k = AU_LTHIGH; k <= AU_HIPS; ++k)
            j[k] = auCompose(step, j[k]);
    }
}

static void flightPose(Instance &a, State &s, float up, bool descending, bool climbing, float dt, bool snap) {
    // Let the mains leave the ground before stow. On approach the nose
    // wheel extends first, then the aircraft flares and loads the struts.
    a.gear = auUnit((up - .065f) / .57f);
    float blend = snap ? 1.f : 1.f - expf(-10.f * dt);
    float flare = 1 - auSmooth(up / .26f);
    float target = descending ? -.162f + .29f * flare : climbing ? .21f : .018f;
    s.incidence += (target - s.incidence) * blend;
    a.ride.pitch = s.incidence * auSmooth(up / .095f) + .034f * s.ride.compression;
    a.ride.bank *= 1.28f * auSmooth((up - .085f) / .53f);
    a.ride.spring = -.8f * s.ride.compression;
}

// A mill faces +Y. Drive straight over its apron then steer into a side
// lane. The controls give the same point and tangent to all camera passes.
// The last term converges to the simulation even if a rally is in flight.
struct Ramp {
    Point point, tangent;
};
static Ramp releaseRamp(Point lane, float u) {
    Point start{0, 1.31f, 0};
    bool side = fabsf(lane.x) >= 2.f;
    float t = .54f * u + .46f * auSmooth(u), d = 1.f - t;
    Point a{0, side ? 2.32f : 1.54f, 0};
    Point b{lane.x, side ? std::max(1.84f, lane.y) : 1.73f, 0};
    Point p = start * (d * d * d) + a * (3 * d * d * t) + b * (3 * d * t * t) + lane * (t * t * t);
    Point heading = (a - start) * (d * d) + (b - a) * (2 * d * t) + (lane - b) * (t * t);
    // The textured concrete ramp sits .14 tiles above bare earth.
    p.z = .14f * (1 - auSmooth((p.y - 1.44f) / .49f)) * (1 - auSmooth((fabsf(p.x) - .27f) / .35f));
    return {p, heading};
}
static bool frontExit(const Entity &e, Point lane) {
    return e.stats().producer == Mill && lane.y >= 0 && (fabsf(lane.x) >= 2 || lane.y >= 2) &&
           cy(e.release.factory) + 2 < Height;
}
