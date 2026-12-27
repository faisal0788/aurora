// Native rendering and pointer checks on the same maps shipped in Skirmish.
static void regionGallery(GameApp &app) {
    auto &s = app.scene;
    auto &g = app.g;
    app.guidance = false;
    s.quality = 3;
    s.renderScale = 100;
    auto snap = [&](const string &name) {
        auto before = g.hash();
        app.frame();
        if (glGetError() != GL_NO_ERROR || before != g.hash())
            throw std::runtime_error("Map rendering changed simulation");
        grab(app, app.profile / (name + ".bmp"));
        presentFrame(app.window);
        std::cout << name << " hash " << before << std::endl;
    };
    app.menu();
    app.action(MapSelect);
    app.update(.01f);
    app.x = (app.w - 1024) / 2 + 160;
    app.y = (app.h - 688) / 2 + 141;
    snap("chooser");
    for (int id = 1; id < RegionCount; ++id) {
        if (!app.choosingMap)
            app.action(MapSelect);
        app.action(PickMap, Custom + id);
        if (app.setup.region != id || !app.setup.playable())
            throw std::runtime_error("Failed to select region");
        app.setup.landing = 0;
        app.setup.environment = {10, 0, 0, 1, false};
        app.action(Play);
        if (app.page != Game || g.map.region != id)
            throw std::runtime_error("Wrong map loaded");
        std::ofstream(app.profile / (string(regions[id].name) + ".tide")) << g.start.encode();
        app.x = app.y = -100;
        for (int n = 0; n < 113; ++n)
            g.step();
        s.time = float(g.tick) / Hz;
        s.blend = .5f;
        s.selected.clear();
        s.reveal = true;
        auto &cam = s.cam;
        cam.turn = -.55f;
        cam.tilt = .78f;
        cam.zoom = 1.04f;
        cam.x = id == Calder ? 22 : id == Saltwind ? 23 : id == Ibis ? 22 : id == Frostline ? 16 : 15;
        cam.y = id == Calder ? 14 : id == Saltwind ? 12 : id == Ibis ? 13 : 14;
        snap("map-" + to_string(id));
        for (int i = 0; i < g.mobileLocals; ++i) {
            const Local &a = g.locals[i];
            if (!a.animal() && i != 0)
                continue;
            auto &c = s.cam;
            const Point seen = s.localAt(a, i);
            c.x = seen.x;
            c.y = seen.y;
            c.turn = .45f;
            c.zoom = 2.15f;
            c.tilt = .65f;
            auto q = c.screen({c.x, c.y, .1f});
            if (s.pickLocal(g, q.x, q.y) != i + 1)
                throw std::runtime_error("Rotated neutral pick failed");
            if (a.animal() || id == Calder) {
                snap("detail-" + to_string(id));
                break;
            }
        }
        app.menu();
    }

    // Exercise real event dispatch in player fog, including the right-drag
    // formation gesture that normally owns this button in Advanced mode.
    app.action(MapSelect);
    app.action(PickMap, Custom + Calder);
    app.setup.advanced = app.setup.beta = true;
    app.action(Play);
    int tank = g.closest(0, Tank, g.map.home[0]);
    app.selection() = {tank};
    int target = -1, best = Cells;
    for (int i = 0; i < g.mobileLocals; ++i) {
        auto &a = g.locals[i];
        int d = dist2(g.find(tank)->pos(), a.pos());
        if (d < best && g.players[0].sight[a.pos()] == 2 && a.vehicle() && !g.busy[a.pos()]) {
            best = d;
            target = i;
        }
    }
    if (target < 0)
        throw std::runtime_error("No nearby traffic");
    auto &a = g.locals[target];
    auto &cam = s.cam;
    cam.x = (a.x + g.find(tank)->x) / (2.f * U);
    cam.y = (a.y + g.find(tank)->y) / (2.f * U);
    cam.zoom = 1.8f;
    cam.turn = -.38f;
    cam.tilt = .86f;
    app.update(0);
    auto q = cam.screen({float(a.x) / U, float(a.y) / U, .12f});
    app.x = q.x;
    app.y = q.y;
    SDL_SetModState(KMOD_CTRL);
    app.update(0);
    snap("target");
    SDL_Event event{};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_RIGHT;
    event.button.x = lroundf(app.x / app.ratioX);
    event.button.y = lroundf(app.y / app.ratioY);
    app.event(event);
    SDL_SetModState(KMOD_NONE);
    if (g.find(tank)->focus != -target - 1 || app.facingDrag)
        throw std::runtime_error("Ctrl + right-click did not target the vehicle");
    app.x = app.y = -100;
    for (int n = 0; n < 300 && a.hp; ++n)
        g.step();
    if (a.hp)
        throw std::runtime_error("Vehicle survived direct attack");
    for (int n = 0; n < 4; ++n)
        g.step();
    s.time += float(g.tick) / Hz;
    app.update(0);
    snap("impact");
}
