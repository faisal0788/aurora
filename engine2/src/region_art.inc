// The cursor and render queue use the same interpolation, scale and camera.
static Point localPoint(const Local &a, float blend) {
    return {(a.oldX + (a.x - a.oldX) * blend) / U,
            (a.oldY + (a.y - a.oldY) * blend) / U, .035f};
}
static float localScale(const Local &a) {
    const float radius = std::max(.1f, art::models[a.slot].radius);
    if (a.vehicle())
        return (a.slot == 119 || a.slot == 126 ? .62f : .49f) / radius;
    if (a.animal())
        return (a.slot == 223 ? .44f : .37f) / radius;
    // Service towers share the one-cell footprint but have tall antennas.
    return std::min(.84f / radius, 3.2f / std::max(.1f, art::models[a.slot].top));
}
int Scene::pickLocal(const World &world, float x, float y) const {
    int hit = 0;
    float best = 1;
    for (int i = 0; i < int(world.locals.size()); ++i) {
        const auto &a = world.locals[i];
        if (!a.hp || (!reveal && world.players[me].sight[a.pos()] != 2))
            continue;
        Point p = cam.screen(localPoint(a, blend));
        float h = a.tree() ? 1.65f : art::models[a.slot].top * localScale(a);
        float radius = a.tree() ? .42f : a.animal() ? .32f : a.vehicle() ? .4f : .57f;
        float rx = std::max(6.f, cam.scale() * radius);
        float rise = h * cam.scale() * cosf(cam.tilt);
        float u = (x - p.x) / rx;
        float v = (y - p.y + rise * .48f) / (.68f * rx + .5f * rise);
        if (float score = u * u + v * v; score < best) {
            best = score;
            hit = i + 1;
        }
    }
    return hit;
}
static void localModel(Scene &scene, const Local &a, int index, Point p) {
    art::Instance model{};
    model.slot = a.slot;
    model.pos = p;
    model.scale = localScale(a);
    model.seed = rand01(379 + index);
    model.integrity = float(a.hp) / a.maxHP();
    bool moving = a.oldX != a.x || a.oldY != a.y;
    model.yaw = model.aim = a.dx || a.dy ? atan2f(float(a.dy), float(a.dx)) : Pi * .5f;
    model.speed = moving ? 1.f : 0.f;
    model.age = scene.time;
    if (a.animal() || a.vehicle()) {
        int id = -10000 - index;
        auto &s = art::poses[id];
        float dt = scene.time - s.clock;
        bool snap = s.slot != a.slot || dt < 0 || dt > .29f;
        if (snap || scene.reduceMotion)
            s.yaw = model.yaw;
        else
            s.yaw += art::deltaAngle(s.yaw, model.yaw) * (1 - std::exp(-14 * dt));
        if (!snap)
            s.travel += hypotf(p.x - s.x, p.y - s.y) / model.scale;
        s.x = p.x;
        s.y = p.y;
        s.clock = scene.time;
        model.travel = s.travel;
        model.yaw = model.aim = s.yaw;
        if (a.animal())
            art::pose(model, s, id, moving ? 1 : 9, scene.time, snap);
        s.slot = a.slot;
    }
    shadow(scene.shadows, p, a.animal() ? .23f : a.vehicle() ? .37f : .68f);
    art::queue.push_back(model);
}
