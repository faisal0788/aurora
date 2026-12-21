// Reproducible player-camera shots for comparing rendering changes. Only
// initial placement is scripted. All travel, shots and hits use World::step.
static void comparisonScenes(GameApp &app, bool movie) {
    auto &s = app.scene;
    s.quality = 3;
    s.renderScale = 100;
    app.guidance = false;
    app.x = app.y = -100;
    app.scroll = false;
    for (int sequence = 0; sequence < 4; ++sequence) {
        const string name = sequence == 0   ? "coast"
                            : sequence == 1 ? "column"
                            : sequence == 2 ? "battle"
                                            : "siege";
        auto field = Map::coast();
        field.crews[0] = Azure;
        field.crews[1] = Ember;
        app.start(World(field, 0));
        auto &world = app.g;
        auto place = [&](int side, int role, int x, int y) {
            int id = world.create(side, role, cell(x, y));
            if (!id)
                throw std::runtime_error("Invalid comparison actor");
            return id;
        };
        auto send = [&](int side, int role, int x, int y, int dx, int dy, int order = Move) {
            int id = place(side, role, x, y);
            if (!world.command(side, {order, id, cell(dx, dy)}))
                throw std::runtime_error("Invalid comparison order " + to_string(id));
            return id;
        };
        place(0, Mill, 11, 10);
        place(0, Pad, 16, 10);
        place(0, Pier, 9, 6);
        place(0, Reactor, 7, 10);
        place(0, Reactor, 5, 13);
        if (sequence == 0) {
            send(0, Boat, 6, 4, 22, 4);
            send(0, Boat, 20, 6, 11, 6);
            place(0, Boat, 7, 6);
            send(0, Tank, 8, 9, 18, 16);
            send(0, Scout, 14, 11, 6, 8);
            send(0, Jet, 22, 12, 7, 8);
        } else if (sequence == 1) {
            for (int i = 0; i < 4; ++i) {
                send(0, i % 2 ? Tank : Heavy, 17 - 2 * i, 15, 30 - 2 * i, 15);
                send(0, Scout, 15 - i, 16, 26 - i, 16);
            }
            send(0, Tank, 16, 17, 24, 17);
        } else if (sequence == 2) {
            for (int i = 0; i < 4; ++i) {
                send(0, i % 2 ? Tank : Heavy, 16 - 2 * i, 15, 29, 15, Sweep);
                send(1, i % 2 ? Heavy : Tank, 25 + 2 * i, 16, 13, 16, Sweep);
                send(0, Scout, 17 + i, 14, 27, 14, Sweep);
                send(1, Scout, 25 + i, 17, 16, 17, Sweep);
            }
            place(1, Gun, 23, 13);
            place(1, Reactor, 22, 10);
            send(0, Jet, 12, 11, 24, 14, Sweep);
            send(1, Jet, 29, 18, 16, 14, Sweep);
        } else {
            // A damaged industrial outpost at the edge of the road.
            int site = place(1, Mill, 20, 12);
            place(1, Reactor, 23, 11);
            place(1, Camp, 24, 9);
            world.find(site)->hp = world.find(site)->stats().hp * 2 / 3;
            int armor[] = {place(0, Heavy, 18, 15), place(0, Tank, 21, 16), place(0, Tank, 19, 16)};
            send(1, Scout, 23, 14, 19, 14, Sweep);
            send(1, Tank, 25, 15, 20, 15, Sweep);
            world.survey();
            for (int id : armor)
                if (!world.command(0, {Attack, id, 0, site}))
                    throw std::runtime_error("Comparison outpost not visible");
        }
        world.survey();
        s.reveal = true;
        for (int i = 0; i < (sequence == 3 ? 300 : 180); ++i) {
            int tick = 1 + i * Hz / 30;
            while (world.tick < tick && world.winner < 0)
                world.step();
            if (world.tick != tick)
                throw std::runtime_error("Unexpected end of comparison");
            float sec = i / 30.f;
            app.clock = 12 + sec;
            s.time = sec;
            s.blend = (i * Hz % 30) / 30.f;
            auto &c = s.cam;
            c.x = sequence == 0 ? 12.7f : sequence == 1 ? 13.2f + sec * 1.03f : 21.1f;
            c.y = sequence == 0 ? 9.75f : sequence == 1 ? 14.87f : 15.45f;
            c.turn = (sequence == 2 ? .28f : -.53f) + sec * .031f;
            c.tilt = sequence == 0 ? .81f : sequence == 1 ? .62f : .78f;
            c.zoom = sequence == 0 ? 1.22f : sequence == 1 ? 2.11f : 1.32f;
            if (sequence == 3) {
                c.x = 20.85f;
                c.y = 13.65f;
                c.turn = -.25f + .07f * sec;
                c.zoom = 1.91f;
                c.tilt = .70f;
            }
            app.frame();
            if (glGetError() != GL_NO_ERROR)
                throw std::runtime_error("Comparison render error");
            if (movie || i == 24 || i == 60 || i == 93 || i == 126 || i == 147 || i == 162 || i == 207 ||
                i == 252 || i == 288) {
                char number[16];
                std::snprintf(number, sizeof number, "%03d", i);
                grab(app, app.profile / (name + "-" + number + ".bmp"));
                if (!movie || i % 3 == 0)
                    std::cout << name << " frame " << number << " tick " << tick << " hash " << world.hash()
                              << " camera " << c.x << " " << c.y << " " << c.turn << " " << c.tilt << " "
                              << c.zoom << " actors " << world.units.size() << "\n";
            }
        }
    }
}
