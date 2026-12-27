// The simulation walks from cell to cell in eight directions and picks each
// new heading in a single tick. Draw every body along a moving average of that
// path, with a hull that has to swing around. Corners become curves, starts and
// stops gain weight, and nothing here ever reaches an order or a hash.
namespace {
struct Handling {
    int window;  // Ticks averaged. The body trails its order by half of this.
    float swing; // Fastest turn, in radians per second.
    float grip;  // How long a hull may hold back to face a sharp turn, in ticks.
};
Handling handling(const Entity &e) {
    if (e.stats().infantry())
        return {6, 9.f, 0};
    if (e.fixedWing())
        return {3, 9.f, 0};
    switch (e.kind) {
    case Jet: return {6, 4.2f, 0};
    case Boat: return {9, 2.4f, 3};
    case Heavy: return {11, 3.3f, 6};
    case Miner:
    case Rig: return {11, 3.1f, 5};
    default: return {9, 4.6f, 5};
    }
}
Point mix(Point a, Point b, float t) {
    return a + (b - a) * t;
}
} // namespace
void Glide::reset(Point p, float yaw) {
    path.fill(p);
    from = to = p;
    yaw0 = yaw1 = goal = yaw;
    spin = hold = 0;
}
Point Glide::back(float ticks) const {
    int n = int(ticks);
    auto past = [&](int i) { return path[(head - std::min(i, Size - 1) + Size) % Size]; };
    return mix(past(n), past(n + 1), ticks - n);
}
void Glide::advance(Point p, int window, float swing, float grip, const float *face) {
    constexpr float dt = 1.f / Hz;
    head = (head + 1) % Size;
    path[head] = p;
    from = to;
    Point sum{};
    for (int i = 0; i < window; ++i)
        sum = sum + back(hold + i);
    to = sum * (1.f / window);
    Point v = to - from;
    if (face)
        goal = *face;
    else if (hypotf(v.x, v.y) > .004f)
        goal = atan2f(v.y, v.x);
    float error = art::deltaAngle(yaw1, goal);
    // Finish an about-turn the way it began.
    if (fabsf(error) > 2.6f && error * spin < 0)
        error += copysignf(2 * Pi, spin);
    // Brake in time to arrive on the new heading without overshooting it.
    const float want = std::clamp(5.5f * error, -swing, swing), gain = swing * 4.5f * dt;
    spin += std::clamp(want - spin, -gain, gain);
    yaw0 = yaw1;
    yaw1 += spin * dt;
    if (grip > 0) {
        float astray = std::clamp((fabsf(error) - .7f) / .9f, 0.f, 1.f);
        hold += astray * (1 - hold / grip) - (1 - astray) * std::min(.3f, .2f * hold);
        hold = std::clamp(hold, 0.f, grip);
    }
}
void Scene::follow(const World &g) {
    if (followed == g.tick)
        return;
    int steps = g.tick - followed;
    if (followed < 0 || steps < 0 || steps > 8) {
        glides.clear();
        slips.clear();
        steps = 1;
    }
    followed = g.tick;
    for (auto &f : g.effects) {
        if (f.age >= steps || (f.type != 0 && f.type != 1 && f.type != 4) || f.exhaust.missile())
            continue;
        const Glide *hit = nullptr;
        float best = .3f;
        for (auto &[id, s] : glides)
            if (float d = hypotf(float(s.x - f.x), float(s.y - f.y)) / U; d < best) {
                best = d;
                hit = &s;
            }
        if (hit)
            slips[{g.tick - f.age, f.type, f.x, f.y}] = hit->to - Point{float(hit->x) / U, float(hit->y) / U};
    }
    while (!slips.empty() && slips.begin()->first[0] < g.tick - 60)
        slips.erase(slips.begin());
    auto track = [&](int id, int slot, int x, int y, int oldX, int oldY, float yaw, Handling h, const float *face) {
        Point now{float(x) / U, float(y) / U}, old{float(oldX) / U, float(oldY) / U};
        auto &s = glides[id];
        const Point last{float(s.x) / U, float(s.y) / U};
        const bool fresh = s.tick < 0 || s.slot != slot || s.tick != g.tick - steps ||
                           hypotf(now.x - last.x, now.y - last.y) > .45f * steps;
        if (fresh) {
            s.reset(hypotf(now.x - old.x, now.y - old.y) > .45f ? now : old, yaw);
            s.advance(now, h.window, h.swing, h.grip, face);
        } else
            for (int i = 1; i <= steps; ++i)
                s.advance(mix(last, now, float(i) / steps), h.window, h.swing, h.grip, face);
        s.slot = slot;
        s.x = x;
        s.y = y;
        s.tick = g.tick;
        return &s;
    };
    for (auto &[id, e] : g.units) {
        if (e.building() || e.carrier)
            continue;
        float yaw = atan2f(float(e.dy), float(e.dx));
        const bool still = e.x == e.oldX && e.y == e.oldY;
        const float *face = nullptr;
        bool leaving = false;
        if (e.stats().infantry() && e.focus) {
            yaw = atan2f(float(e.aimY - e.y), float(e.aimX - e.x));
            face = &yaw;
        } else if (e.fixedWing() || (still && e.facing >= 0))
            face = &yaw;
        else if (still && e.release.tick >= 0 && g.tick - e.release.tick < 14) {
            Point lane = center(e.release.exit) - center(e.release.factory);
            yaw = atan2f(lane.y, lane.x);
            face = &yaw;
            leaving = true;
        }
        auto *s = track(id, e.skin, e.x, e.y, e.oldX, e.oldY, yaw, handling(e), face);
        if (leaving)
            s->yaw0 = s->yaw1 = yaw;
    }
    for (int i = 0; i < g.mobileLocals; ++i) {
        auto &a = g.locals[i];
        if (!a.hp)
            continue;
        float yaw = atan2f(float(a.dy), float(a.dx));
        const bool lanes = g.streets && a.vehicle();
        track(-1 - i, a.slot, a.x, a.y, a.oldX, a.oldY, yaw,
              lanes ? Handling{3, 7.f, 0} : a.vehicle() ? Handling{9, 4.6f, 4} : Handling{12, 2.8f, 3},
              lanes ? &yaw : nullptr);
    }
    for (auto i = glides.begin(); i != glides.end();)
        i = i->second.tick == g.tick ? std::next(i) : glides.erase(i);
}
const Glide *Scene::glide(int id, int x, int y) const {
    auto i = glides.find(id);
    return i != glides.end() && i->second.tick == followed && i->second.x == x && i->second.y == y ? &i->second
                                                                                                   : nullptr;
}
const Glide *Scene::glide(const Entity &e) const {
    return glide(e.id, e.x, e.y);
}
Point Scene::slip(const Entity &e) const {
    auto *s = glide(e);
    if (!s)
        return {};
    Point raw = mix({float(e.oldX) / U, float(e.oldY) / U}, {float(e.x) / U, float(e.y) / U}, blend);
    return mix(s->from, s->to, blend) - raw;
}
Effect Scene::placed(const Effect &f) const {
    Effect out = f;
    if (auto i = slips.find({followed - f.age, f.type, f.x, f.y}); i != slips.end()) {
        out.x += int(i->second.x * U);
        out.y += int(i->second.y * U);
    }
    return out;
}
float Glide::yaw(float blend) const {
    return yaw0 + (yaw1 - yaw0) * blend;
}
Point Scene::localAt(const Local &a, int index) const {
    Point p = mix({float(a.oldX) / U, float(a.oldY) / U}, {float(a.x) / U, float(a.y) / U}, blend);
    if (auto *s = glide(-1 - index, a.x, a.y))
        p = mix(s->from, s->to, blend);
    p.z = .035f;
    return p;
}
