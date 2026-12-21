namespace ashfall {
// Tip, tail and light are all derived from the same interpolated shot. No
// renderer state is carried across cameras, replay seeks or fog boundaries.
static void render(Scene &scene, const World &g, Plume &plume) {
    if (g.winner >= 0 || scene.editing || scene.exhibit)
        return;
    for (const auto &shot : g.shots) {
        if (shot.kind != Array || g.players[shot.side].faction != Ember)
            continue;
        float progress = radiance::progress(shot, scene.blend);
        Point tip{float(shot.tx) / U, float(shot.ty) / U, 9.f * (1 - progress)};
        if (!radiance::visible(scene, g, tip))
            continue;
        art::Instance body{};
        body.slot = art::ashfallSlot;
        body.pos = tip;
        body.scale = art::ashfall::scale;
        body.side = shot.side;
        body.yaw = body.aim = scene.reduceMotion ? .33f : .075f + progress * .64f;
        art::queue.push_back(body);

        Point bell = tip + Point{0, 0, body.scale * art::ashfall::bell};
        rockets::emitters.push_back({bell + Point{0, 0, .23f}, 4.3f, 0xff742c, .82f});
        // Emit at fixed world-height intervals. Older clouds drift downwind
        // while the bright, narrow core stays attached to the bell.
        float fall = 9.f * progress;
        if (!scene.reduceMotion && scene.quality > 0) {
            constexpr float spacing = .135f;
            int last = int(fall / spacing);
            for (int i = std::max(0, last - 23); i <= last; ++i) {
                float u = (fall - i * spacing) / (24 * spacing);
                unsigned seed = unsigned(i + 17 * shot.side);
                Point offset{rand01(seed + 83) - .5f, rand01(seed + 727) - .5f, 0};
                Point p = bell + Point{0, 0, .52f + 3.55f * u} + offset * (.04f + .53f * u) +
                          plume.wind * (.34f * u * u);
                float alpha = .65f * auSmooth(5.f * u) * (1.f - u) * (1.f - u);
                plume.puff(p, .14f + u * (.48f + .39f * rand01(seed + 11)), Color(0x78818b, alpha), 1.16f,
                           true);
            }
        }
        const float flare =
            scene.reduceMotion || scene.reduceFlash ? 1.f : 1.f + .052f * sinf(118.f * progress);
        for (int i = 13; i >= 0; --i) {
            float u = i / 14.f;
            Point p = bell + Point{0, 0, .025f + .97f * u * flare};
            plume.puff(p, (.23f - .14f * u) * flare, Color(0xff6b13, .59f * (1 - u)).lit(1.52f), 1.38f);
            if (u < .68f)
                plume.puff(p, .167f - .16f * u, Color(2.55f, 1.94f, 1.04f, 1.f - 1.45f * u), 1.32f);
        }
    }
}
} // namespace ashfall
