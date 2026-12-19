void aiTests() {
    // The same commander sees either aircraft, armor or infantry. Moving
    // those units beyond vision must erase any difference in its decision.
    auto response = [](int kind, bool near, bool cloaked = false) {
        auto m = Map::coast();
        m.bots[0] = 3;
        World g(m, 0);
        for (int i = 0; i < 4; ++i) {
            auto &e = *g.find(g.create(1, kind, cell((near ? 9 : 44) + i, 23)));
            e.disabled = 2 * Hz;
            e.hidden = cloaked ? 2 * Hz : 0;
        }
        g.survey();
        run(g, 10);
        const auto &b = g.players[0].brain;
        CHECK((b.threat[int(armorClass(spec[kind]))] > 0) == (near && !cloaked));
        const auto &queue = g.find(g.closest(0, Camp, m.home[0]))->queue;
        CHECK(!queue.empty() && g.journal.empty());
        return std::make_pair(b.hash(), g.players[0].item(queue.front()).slot);
    };
    CHECK(response(Jet, false) == response(Heavy, false));
    CHECK(response(Heavy, true, true) == response(Heavy, false));
    auto air = response(Jet, true).second;
    auto tanks = response(Heavy, true).second;
    auto troops = response(Scout, true).second;
    CHECK(effectiveness(spec[air], ArmorClass::Air) > effectiveness(spec[tanks], ArmorClass::Air));
    CHECK(effectiveness(spec[tanks], ArmorClass::Heavy) > effectiveness(spec[troops], ArmorClass::Heavy));
    CHECK(effectiveness(spec[troops], ArmorClass::Infantry) >
          effectiveness(spec[tanks], ArmorClass::Infantry));

    auto opening = [](int level, Personality style) {
        auto m = Map::coast();
        m.bots[0] = level;
        m.personalities[0] = int(style);
        World g(m, 0);
        auto &p = g.players[0];
        run(g, 50);
        CHECK(p.brain.scout && g.find(p.brain.scout)->mode == Move);
        CHECK(p.money < 3600 && !p.brain.waves && g.players[1].brain.hash() == Brain{}.hash());
        int depots = 0;
        while (g.tick < 2100 && g.winner < 0 && !p.brain.column) {
            g.step();
            if (g.tick == 950)
                for (const auto &[id, e] : g.units)
                    depots += e.side == 0 && e.kind == Depot && e.ready();
        }
        CHECK(p.brain.waves && p.brain.launch <= g.tick && p.brain.column && valid(p.brain.rally));
        CHECK(p.banked && p.brain.built && p.sight[m.home[1]]);
        CHECK(p.brain.contacts.count(m.home[1]));
        if (style == Personality::Builder)
            CHECK(depots >= 2);
        return p.brain.launch;
    };
    int regular = opening(1, Personality::Balanced);
    int veteran = opening(2, Personality::Balanced);
    int expert = opening(3, Personality::Balanced);
    CHECK(expert < veteran && veteran < regular);
    CHECK(opening(1, Personality::Raider) < regular);
    CHECK(opening(1, Personality::Builder) > regular);
    CHECK(opening(1, Personality::Siege) > regular);

    // In Expedition each bot must deploy its own rig and pay for its base.
    // Resume a match while scouting reports and reinforcement groups are live.
    auto m = Map::arena(4, 9);
    m.landing = 1;
    for (int s = 0; s < m.count; ++s) {
        m.teams[s] = s / 2;
        m.bots[s] = 2;
        m.personalities[s] = s;
    }
    World g(m, 0);
    run(g, 800);
    for (int s = 0; s < m.count; ++s) {
        auto &p = g.players[s];
        CHECK(g.closest(s, Hub, m.home[s]) && p.banked > 0);
        auto depot = g.find(g.closest(s, Depot, m.home[s]));
        CHECK(depot && dist2(m.home[s], depot->pos()) <= 64);
        CHECK(g.active(p.brain.opponent) && !g.allied(s, p.brain.opponent));
        for (const auto &[c, contact] : p.brain.contacts)
            CHECK(p.sight[c] && !g.allied(s, contact.first));
    }
    CHECK(g.journal.empty());
    World replay;
    CHECK(replay.restore(g.save()) && replay.hash() == g.hash());
    run(g, 700);
    run(replay, 700);
    CHECK(g.hash() == replay.hash());
    std::cout << "AI fog, scouting, counters, expansion, wave timing and team replay passed\n";
}
