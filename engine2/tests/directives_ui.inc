// Exercise the field controls by sending the same SDL events used in a real match.
{
    auto stream = [&](Point q, int type, int which) {
        SDL_Event e{};
        e.type = type;
        if (type == SDL_MOUSEMOTION) {
            e.motion.x = lroundf(q.x / a.ratioX);
            e.motion.y = lroundf(q.y / a.ratioY);
        } else {
            e.button.button = which;
            e.button.x = lroundf(q.x / a.ratioX);
            e.button.y = lroundf(q.y / a.ratioY);
        }
        a.event(e);
    };
    a.menu();
    a.setup = Map::coast();
    a.setup.bots[0] = a.setup.bots[1] = 0;
    a.setup.landing = 0;
    a.battlefield = Glasswater;
    a.seat = 0;
    a.switchPage(Setup);
    render();
    hit(Rules);
    render("rules");
    check(a.setup.advanced, "Advanced rules selector");
    hit(Play);
    a.guidance = false;
    a.scene.cam.zoom = .83f;
    render();
    auto &match = a.g;
    auto tank = match.closest(0, Tank, 0), camp = match.closest(0, Camp, 0);
    check(tank && camp && match.map.advanced, "Advanced game starts correctly");
    for (auto &[id, u] : match.units)
        if (!u.side && (u.kind == Tank || u.kind == Scout))
            a.selection().insert(id);
    check(a.selection().size() == 3, "Starting squad");
    hit(OpenOrders);
    render();
    hit(SelectShape, WedgeFormation);
    hit(SetPolicy, Aggressive);
    render("orders");
    check(a.shape == WedgeFormation && match.find(tank)->stance == Aggressive, "Orders panel changes stance");
    hit(OpenOrders);
    render();
    auto &cam = a.scene.cam;
    Point goal = cam.screen(center(cell(15, 18)));
    auto finish = cam.screen(center(cell(18, 18)));
    button(goal, SDL_BUTTON_RIGHT, false);
    stream(finish, SDL_MOUSEMOTION, 0);
    render("formation");
    check(a.facingDrag && a.faceAngle() == 0, "Right-drag facing preview");
    stream(finish, SDL_MOUSEBUTTONUP, SDL_BUTTON_RIGHT);
    check(!a.facingDrag && match.find(tank)->facing == 0, "Formation release sets facing");
    render();
    hit(OpenMap);
    render("tactical");
    if (SDL_getenv("TIDELINE_REQUIRE_GPU_MAP")) {
        check(a.chartRenderer.tactical.texture != 0, "Native tactical map required");
        auto &chart = a.chartRenderer.tactical;
        for (int c = 0; c < Cells; ++c)
            if (!match.players[a.me()].sight[c] && !a.scene.reveal)
                check(!chart.previous[c].visible && !chart.previous[c].feature && !chart.previous[c].kind,
                      "Undiscovered tile leaked to native chart");
        check(!chart.last.empty(), "Missing visible contacts");
        for (auto &marker : chart.last)
            check(marker.relation != 2, "Unexpected enemy contact at match start");
        // The final marker can't be covered by other units. Verify the actual
        // readback so a blank, flipped or channel-swapped render fails here.
        const auto &mark = chart.last.back();
        const int mx = int(mark.x * chart.width / board::columns);
        const int my = int(mark.y * chart.height / board::rows);
        check(mx >= 0 && mx < chart.width && my >= 0 && my < chart.height, "Map contact off screen");
#ifdef TIDE_NATIVE
        auto &radar = a.chartRenderer.radar;
        check(radar.texture && radar.texture != chart.texture && radar.height >= a.ux * 158,
              "Missing or undersampled minimap");
        for (int c = 0; c < Cells; ++c)
            if (!match.players[a.me()].sight[c])
                check(!radar.previous[c].visible && !radar.previous[c].feature && !radar.previous[c].kind,
                      "Undiscovered tile leaked to minimap");
        check(chart.width >= Width * 24 && chart.width >= a.ux * a.chartArea().step * Width,
              "Tactical chart undersampled");
        std::cout << "Chart resolution " << chart.width << " x " << chart.height << "\n";
        unsigned char rgba[4]{};
        gpu::device::read({chart.texture, 0}, {mx, my, 1, 1}, rgba);
#else
        const auto *rgba = chart.pixels.data() + 4 * (my * chart.width + mx);
#endif
        check(std::abs(rgba[0] - 247 * mark.red) < 10 && std::abs(rgba[1] - 247 * mark.green) < 10 &&
              std::abs(rgba[2] - 247 * mark.blue) < 10 && rgba[3] == 255, "Native map contact mismatch");
    }
    auto [ml, mt, scale] = a.chartArea();
    auto target = cell(13, 16);
    button({ml + 13.5f * scale, mt + 16.5f * scale}, SDL_BUTTON_LEFT);
    check(!a.mapOpen && a.scene.signal == target, "Tactical map jump");
    a.selection() = {camp};
    a.showProducer(*match.find(camp));
    a.buy(Scout);
    a.buy(Scout);
    a.buy(Tech);
    render();
    hit(OpenOrders);
    render("reorder");
    hit(QueueMove, 2);
    auto &line = match.find(camp)->queue;
    check(line.size() == 3 && line[1] == Tech && line[0] == Scout, "Prioritize a waiting unit");
    hit(OpenOrders);
    a.action(OpenMap);
    render();
    button({ml + 13.5f * scale, mt + 16.5f * scale}, SDL_BUTTON_RIGHT);
    check(match.find(camp)->rally == target, "Tactical rally");
    a.key(SDLK_ESCAPE, KMOD_NONE);
    render();
    a.key(SDLK_1, SDL_Keymod(KMOD_ALT | KMOD_CTRL));
    float original = cam.x;
    cam.x += 3;
    a.key(SDLK_1, KMOD_ALT);
    check(fabsf(cam.x - original) < .001f, "Saved camera location");
    a.selection().clear();
    int wall = 307, first = -1;
    for (int c = 0; c < Cells; c++) {
        if (cx(c) < 3 || cx(c) > 15 || cy(c) < 10 || cy(c) > 18)
            continue;
        bool legal = true;
        for (int i = 0; i < 4; i++)
            legal &= match.canBuild(0, wall, c + i);
        if (legal) {
            first = c;
            break;
        }
    }
    check(first != -1, "Open construction lane");
    cam.x = cx(first) + 2;
    cam.y = cy(first) + .5f;
    cam.zoom = 1.35f;
    a.buy(wall);
    render();
    check(a.scene.ghost == wall, "Wall design unlocked");
    button(cam.screen(center(first)), SDL_BUTTON_LEFT, false);
    auto endPoint = cam.screen(center(first + 3));
    stream(endPoint, SDL_MOUSEMOTION, 0);
    render("walls");
    stream(endPoint, SDL_MOUSEBUTTONUP, SDL_BUTTON_LEFT);
    for (int i = 0; i < 4; i++)
        check(match.walls[first + i] > 0, "Wall line spending and placement");
    for (int i = 0; i < 72; ++i)
        a.update(1.f / Hz);
    auto hash = match.hash();
    check(a.recordMatch(), "Record Advanced Warfare");
    a.browse();
    check(!a.archive.empty() && a.archive.front().path.extension() == ".watch9", "Advanced recording listed");
    a.openReplay(0);
    check(a.page == Replay, "Advanced recording opens");
    a.playing = false;
    a.jumpReplay(a.tape.end);
    a.update(.001f);
    check(hash == a.g.hash(), "Advanced replay matches original");
    a.key(SDLK_b, KMOD_NONE);
    check(a.markers.count(a.tape.end), "Timeline marker");
    a.key(SDLK_COMMA, KMOD_NONE);
    a.update(.002f);
    check(match.tick == a.tape.end - 1, "Single tick back");
    a.key(SDLK_n, KMOD_NONE);
    a.update(.001f);
    check(match.tick == a.tape.end, "Find next marker");
    a.key(SDLK_LEFT, KMOD_CTRL);
    a.update(.001f);
    check(match.tick < a.tape.end, "Navigate to order");
    a.key(SDLK_2, KMOD_NONE);
    check(a.me() == 1 && !a.showAll, "Switch player vision");
    a.browse();
    a.openReplay(0);
    check(a.markers.count(a.tape.end), "Replay marker persisted");
    a.playing = false;
    a.showAll = true;
    int bridge = -1;
    for (int i = 0; i < Cells; i++)
        if (match.bridges[i] > 0) {
            bridge = i;
            break;
        }
    check(bridge != -1, "Visible bridge fixture");
    cam.x = cx(bridge) + 1;
    cam.y = cy(bridge) + .5f;
    cam.zoom = 2.24f;
    render("bridge");
    {
        auto m = Map::coast();
        m.advanced = true;
        m.landing = 1;
        m.bots[0] = m.bots[1] = 0;
        a.start(World(m, 0));
        auto &owner = match.players[0];
        auto run = [&](int ticks) {
            while (ticks--) {
                match.step();
                a.pumpLine();
            }
        };
        check(a.send({Deploy, match.closest(0, Rig, 0)}), "Deploy expedition rig");
        run(51);
        check(a.send({Commission, 0, 0, Reactor}), "Commission expedition reactor");
        run(owner.item(Reactor).build + 2);
        check(a.send({Build, 0, cell(14, 17), Reactor}), "Place expedition reactor");
        run(52);
        int funds = owner.money;
        a.buy(wall);
        run(owner.item(wall).build + 2);
        a.buy(wall);
        check(a.scene.ghost == wall && owner.finished(), "Funded first segment");
        int c = -1;
        for (int i = 0; i < Cells - 2; i++)
            if (cx(i) < Width - 2 && match.canBuild(0, wall, i) && match.canBuild(0, wall, i + 1) &&
                match.canBuild(0, wall, i + 2)) {
                c = i;
                break;
            }
        check(valid(c), "Expedition construction lane");
        cam.x = cx(c) + 1;
        cam.y = cy(c);
        cam.zoom = 1;
        render();
        button(cam.screen(center(c)), SDL_BUTTON_LEFT, false);
        stream(cam.screen(center(c + 2)), SDL_MOUSEBUTTONUP, SDL_BUTTON_LEFT);
        check(a.linePlan.cells.size() == 2 && match.walls[c] > 0, "Queue remaining expedition segments");
        run(3 * owner.item(wall).build + 4);
        check(match.walls[c + 2] > 0 && a.linePlan.cells.empty() &&
                  owner.money == funds - 3 * owner.item(wall).cost,
              "All expedition segments individually funded");
        auto restored = std::make_unique<World>();
        check(restored->restore(match.save()) && restored->hash() == match.hash(), "Expedition line replay");
        int raid = cell(cx(m.home[0]) + 6, cy(m.home[0]));
        match.create(1, Tank, raid);
        a.beginWatch();
        owner.sight[raid] = 1;
        ++match.tick;
        a.watchBattle();
        check(a.logbook.lastThreat < 0, "No contact warning through fog");
        owner.sight[raid] = 2;
        match.tick += Hz;
        a.watchBattle();
        check(a.logbook.lastThreat == match.tick, "Visible attackers trigger an alert");
        a.dispatch("Smart alert probe", raid, 1, -1);
        a.key(SDLK_j, KMOD_SHIFT);
        check(a.scene.signal == raid, "Cycle alert targets by priority");
    }
    {
        auto m = Map::coast();
        m.bots[0] = m.bots[1] = 0;
        a.start(World(m, 0));
        int barracks = match.closest(0, Camp, 0);
        int second = match.create(0, Camp, cell(20, 13));
        SDL_SetModState(SDL_Keymod(KMOD_CTRL | KMOD_SHIFT));
        a.buy(Scout);
        SDL_SetModState(KMOD_NONE);
        check(match.find(barracks)->queue.size() == 3 && match.find(second)->queue.size() == 2,
              "Spread training across available factories");
        a.action(Settings);
        render();
        hit(HotkeyPage);
        render("bindings");
        hit(Bind, 8);
        a.key(SDLK_o, KMOD_NONE);
        check(a.shortcut(SDLK_o) == SDLK_t && a.shortcut(SDLK_t) == SDLK_o, "Swap extended field keys");
        a.action(ResetKeys);
        a.action(Back);
    }
    a.menu();
    a.action(Multiplayer);
    render("online");
    a.link = std::make_unique<Client>();
    a.link->spectator = true;
    check(!a.send({Stop, tank}), "Spectator command barrier");
    a.link.reset();
    std::cout << "PASS Advanced field controls, camera, line construction, queues, tactical map, replay "
                 "tools, spectator barrier\n";
}
