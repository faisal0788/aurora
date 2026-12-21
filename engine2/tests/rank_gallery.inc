// Reproducible battlefield and selection-card comparisons across builds.
// Only the initial state is staged. A real hit resolves at the next simulation tick.
static void rankGallery(GameApp &app) {
    auto &s = app.scene;
    auto &g = app.g;
    auto &c = s.cam;
    stageCoast(app, 0);
    app.guidance = false;
    app.sound.levels[Sound::Radio] = 0;
    app.x = app.y = -100;
    s.quality = 3;
    s.renderScale = 100;
    s.selected.clear();
    for (auto it = g.units.begin(); it != g.units.end();) {
        if (!it->second.building())
            it = g.units.erase(it);
        else
            ++it;
    }
    for (int k = 0; k < Cells; ++k)
        if (g.map.tile[k] == Forest && cy(k) >= 15 && cy(k) <= 19 && cx(k) <= 27)
            g.map.tile[k] = Grass;
    s.build(g.map);
    int tanks[4]{};
    for (int j = 0; j < 4; ++j) {
        tanks[j] = g.create(0, Tank, cell(10 + j * 2, 16));
        auto &e = g.units.at(tanks[j]);
        e.oldX = e.x = lroundf((13.f + (j - 1.5f) * 1.78f) * U);
        e.oldY = e.y = 16 * U;
        e.dx = 210;
        e.dy = 127;
        e.aimX = e.x + e.dx;
        e.aimY = e.y + e.dy;
        e.rank = std::min(2, j);
        s.selected.insert(e.id);
    }
    int victim = g.create(1, Scout, cell(20, 16));
    auto &target = g.units.at(victim);
    target.hp = 1;
    auto &elite = g.units.at(tanks[3]);
    g.shots.push_back({elite.x, elite.y, target.x, target.y, 1, 7, 60, 0, victim, Tank, elite.id, elite.skin});
    g.survey();
    app.beginWatch();
    auto snap = [&](const char *name) {
        auto before = g.hash();
        app.frame();
        if (glGetError() != GL_NO_ERROR || g.hash() != before)
            throw std::runtime_error("Rank gallery changed world");
        grab(app, app.profile / (string(name) + ".bmp"));
        s.endFrame();
        std::cout << name << " tick " << g.tick << " hash " << before << "\n";
    };
    c.zoom = 2.74f;
    c.turn = 0;
    c.tilt = .80f;
    c.x = 13.f;
    c.y = 15.88f;
    s.time = 3;
    g.step();
    app.watchBattle();
    if (elite.rank != 3)
        throw std::runtime_error("Missed promotion");
    for (int i = 0; i < 7; ++i) {
        g.step();
        app.watchBattle();
    }
    s.time += .4f;
    snap("promotion");
    for (int i = 0; i < 39; ++i) {
        g.step();
        app.watchBattle();
    }
    s.time += 1.95f;
    snap("formation");
    c.turn = -.32f;
    c.x = 14.8f;
    c.y = 15.8f;
    c.zoom = 1.3f;
    s.selected = {elite.id};
    app.x = 175;
    app.y = app.h - 58;
    snap("inspection");
    app.x = app.y = -100;
    c.zoom = 3.2f;
    c.x = elite.x / float(U) - .6f;
    c.y = 16.12f;
    c.tilt = .65f;
    c.turn = .03f;
    snap("elite");
}
