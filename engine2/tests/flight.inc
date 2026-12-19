void flight() {
    auto map = Map::coast();
    // All fixed wings can fly without a base, including a scout and the
    // transports. Rotary-wing aircraft retain their station-keeping.
    for (int slot : {145, 169, 170, 171, 172, 173, 174, 175, 176}) {
        World g(map, 0);
        int id = g.create(0, slot, cell(17, 26));
        auto &plane = *g.find(id);
        plane.hp = 100000; // Isolate edge navigation from opposing base fire.
        CHECK(plane.fixedWing());
        int goal = cell(32, 26);
        CHECK(g.command(0, {Move, id, goal}));
        std::set<int> visited;
        for (int i = 0; i < 380; i++) {
            g.step();
            CHECK(plane.air == Hz && valid(plane.pos()));
            CHECK(plane.oldX != plane.x || plane.oldY != plane.y);
            if (i > 210) {
                CHECK(plane.mode == Stop && dist2(goal, plane.pos()) < 64);
                visited.insert(plane.pos());
            }
        }
        CHECK(visited.size() >= 10);
        for (int edge : {cell(63, 0), cell(0, 43), cell(0, 0)}) {
            CHECK(g.command(0, {Move, id, edge}));
            for (int i = 0; i < 780; i++) {
                g.step();
                CHECK(g.find(id));
                CHECK(valid(plane.pos()) && (plane.oldX != plane.x || plane.oldY != plane.y));
            }
            CHECK(plane.mode == Stop && plane.orbit == edge);
        }
    }
    {
        World g(map, 0);
        int helicopter = g.create(0, 168, cell(20, 20));
        int goal = cell(25, 20);
        CHECK(!g.find(helicopter)->fixedWing() && g.command(0, {Move, helicopter, goal}));
        run(g, 160);
        CHECK(g.find(helicopter)->pos() == goal);
    }
    {
        World g(map, 0);
        auto pad = g.create(0, Pad, cell(18, 11));
        int id = g.create(0, Jet, cell(27, 18));
        int target = g.create(1, Mill, cell(33, 18));
        auto &e = *g.find(id);
        g.survey();
        CHECK(g.command(0, {Attack, id, 0, target}));
        bool passed = false, returned = false;
        int bursts = 0;
        for (int i = 0; i < 190; i++) {
            g.step();
            CHECK(e.air == Hz && (e.x != e.oldX || e.y != e.oldY));
            passed |= e.x > g.find(target)->x;
            returned |= passed && e.x < g.find(target)->x;
            for (auto &s : g.shots)
                if (s.shooter == id && s.life == s.total - 1) {
                    CHECK((s.tx - s.x) * (e.x - e.oldX) + (s.ty - s.y) * (e.y - e.oldY) > 0);
                    bursts++;
                }
        }
        CHECK(passed && returned && bursts >= 3);
        g.find(target)->hp = 0;
        run(g, 260);
        CHECK(!e.air && dist2(e.pos(), g.find(pad)->pos()) <= 16);
    }
    {
        World g(map, 0);
        int pad = g.create(0, Pad, cell(18, 11));
        std::vector<int> squadron;
        for (int i = 0; i < 6; ++i) {
            int id = g.create(0, Jet, cell(28 + i, 16));
            squadron.push_back(id);
            CHECK(g.command(0, {ReturnToBase, id, 0, pad}));
        }
        // A ground vehicle steals a reserved parking spot on final.
        auto blocked = g.find(squadron[0])->moveTo;
        g.create(0, Tank, blocked);
        for (int i = 0; i < 450; i++) {
            std::set<int> occupied;
            g.step();
            for (int id : squadron) {
                auto *e = g.find(id);
                CHECK(occupied.insert(e->pos()).second);
                CHECK(abs(e->air - e->oldAir) <= 3);
                if (e->air)
                    CHECK(e->x != e->oldX || e->y != e->oldY);
                else
                    CHECK(e->pos() != blocked && g.pass(Tank, e->pos()));
            }
        }
        for (int id : squadron)
            CHECK(!g.find(id)->air);
        CHECK(g.command(0, {Move, squadron[0], cell(26, 15)}));
        run(g, 15);
        CHECK(g.command(0, {Stop, squadron[0]}));
        g.find(pad)->hp = 0;
        run(g, 110);
        CHECK(g.find(squadron[0])->air == Hz && g.find(squadron[0])->strip == 0);
    }
    std::cout << "Continuous flight, attack passes, helicopter hover, return and diverted parking passed\n";
}
