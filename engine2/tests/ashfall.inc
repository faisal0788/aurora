// Capture the same real Ember command at native game speed on each renderer.
// The inspection camera can move closer than the player camera.
static void ashfallScenes(GameApp &app, bool movie) {
    auto &s = app.scene;
    auto &g = app.g;
    stageCoast(app, 0);
    const int target = cell(13, 12);
    if (!g.create(1, Array, cell(30, 25)))
        throw std::runtime_error("Missing Ashfall silo");
    g.survey();
    auto &ember = g.players[1];
    ember.charge = 60 * Hz;
    ember.sight[target] = 2;
    if (!g.command(1, {Ultimate, 0, target}))
        throw std::runtime_error("Missing Ashfall command");
    s.quality = 3;
    s.renderScale = 100;
    auto &c = s.cam;
    c.side = 0;
    const auto aim = center(target);
    const int fps = 30;
    for (int frame = 0; frame < 5 * fps; ++frame) {
        int tick = 1 + frame * Hz / fps;
        while (g.tick < tick && g.winner < 0)
            g.step();
        if (!movie && frame != 40 && frame != 63 && frame != 81 && frame != 94 && frame != 107)
            continue;
        s.time = frame / float(fps);
        s.blend = (frame * Hz % fps) / float(fps);
        const bool inspect = !movie && frame == 40;
        c.turn = -1.98f + s.time * .068f;
        c.tilt = inspect ? .47f : .68f;
        c.zoom = inspect ? 3.65f : 1.38f;
        float shift = (inspect ? 6.53f : 4.75f) / tanf(c.tilt);
        c.x = aim.x - sinf(c.turn) * shift;
        c.y = aim.y - cosf(c.turn) * shift;
        auto before = g.hash();
        s.render(g);
        if (glGetError() != GL_NO_ERROR || g.hash() != before)
            throw std::runtime_error("Ashfall capture failed");
        char name[32];
        std::snprintf(name, sizeof name, "ashfall-%03d.bmp", frame);
        grab(app, app.profile / name);
        s.endFrame();
        if (!movie || frame % 15 == 0)
            std::cout << name << " tick " << g.tick << " hash " << before << "\n";
    }
}
