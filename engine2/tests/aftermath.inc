// Continue the isolated field from checkMotion. No simulation particles or
// live actors remain when we inspect the persistent presentation geometry.
{
    const auto camera = scene.cam;
    const float oldTime = scene.time;
    const bool reduced = scene.reduceMotion;
    g.winner = -1;
    g.effects.clear();
    g.map.placements.clear();
    scene.clearPoses();
    scene.cam.zoom = 1.72f;
    scene.cam.turn = -.61f;
    scene.reduceMotion = false;
    auto show = [&](int tick) {
        g.tick = tick;
        scene.time = tick / float(Hz);
        const auto before = g.hash();
        scene.render(g);
        if (g.hash() != before || glGetError())
            throw std::runtime_error("Aftermath altered the match or raised a render error");
    };
    auto empty = [&] {
        return scene.shadows.v.empty() && scene.actors.v.empty() && scene.lights.v.empty();
    };
    auto fixed = [](const std::vector<Vertex> &original, const Mesh &mesh) {
        if (original.size() != mesh.v.size())
            return false;
        for (size_t i = 0; i < original.size(); ++i) {
            Point delta = original[i].p - mesh.v[i].p;
            if (delta.x || delta.y || delta.z)
                return false;
        }
        return true;
    };
    int t = 1;
    for (int role : {Tank, Miner, Scout}) {
        scene.clearPoses();
        int active = g.create(0, role, site);
        auto &mover = g.units.at(active);
        for (int step = 0; step < 8; ++step) {
            mover.oldX = mover.x;
            mover.x += U / 8;
            show(t++);
        }
        g.units.clear();
        show(t++);
        if (scene.shadows.v.empty())
            throw std::runtime_error("Visible ground trail vanished with its unit");
        const auto track = scene.shadows.v;
        scene.cam.turn += .32f;
        show(t - 1);
        if (!fixed(track, scene.shadows))
            throw std::runtime_error("Ground trail moved during camera turn");
    }
    scene.clearPoses();
    show(t++);
    if (!empty())
        throw std::runtime_error("Trail survived seek");
    auto detonate = [&] {
        g.effects.push_back({32 * U + U / 2, 22 * U + U / 2, 0, 5, slot, 0, U, 0, 0});
        show(t++);
        g.effects.clear();
        t += 5 * Hz;
        show(t++);
    };
    detonate();
    auto target = scene.cam.screen(center(site));
    if (scene.actors.v.empty() || scene.shadows.v.empty() || scene.lights.v.empty() ||
        scene.pick(g, target.x, target.y))
        throw std::runtime_error("Remnant missing or selectable after simulation effect expired");
    const auto frame = scene.actors.v;
    scene.cam.turn -= .68f;
    scene.cam.zoom = 2.18f;
    show(t - 1);
    if (!fixed(frame, scene.actors))
        throw std::runtime_error("Rubble moved during camera orbit");
    g.players[0].sight.fill(1);
    show(t++);
    if (!empty())
        throw std::runtime_error("Wreck visible through fog");
    scene.clearPoses();
    detonate();
    g.players[0].sight.fill(2);
    show(t++);
    if (!empty())
        throw std::runtime_error("Hidden destruction appeared on reveal");
    detonate();
    scene.reduceMotion = true;
    show(t++);
    if (!empty())
        throw std::runtime_error("Persistent effects ignored reduced motion");
    scene.reduceMotion = reduced;
    scene.clearPoses();
    scene.time = oldTime;
    scene.cam = camera;
    std::cout << "PASS tracks, footprints, ruins, fog, orbit, seek, reduced motion and simulation isolation\n";
}
