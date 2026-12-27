// Cutscenes play on a separate copy of the battlefield that is thrown away
// before the mission starts. The actors take the same orders as any player.
inline Map Campaign::stageMap(int i, bool ending) {
    Map m = map(i);
    canvas::Canvas c{m};
    auto site = [&](int x, int y, int slot, int owner = 0) { c.site(x, y, slot, owner); };
    auto drop = [&](int owner) {
        for (auto it = m.placements.begin(); it != m.placements.end();)
            it = it->second.side == owner && fieldRole(it->second.slot) >= 0 ? m.placements.erase(it)
                                                                          : std::next(it);
    };
    // Civilians on foot. CIV and CTECH bodies belong to nobody's army list.
    auto people = [&](std::initializer_list<std::pair<int, int>> spots) {
        int n = 0;
        for (auto [x, y] : spots)
            site(x, y, 210 + n++ % 4);
    };
    switch (i) {
    case LowWater:
        if (ending) {
            drop(1);
            m.placements.erase(cell(51, 18));
            site(51, 18, 371);
            for (auto [x, y] : {std::pair{48, 21}, {49, 22}, {47, 22}, {46, 20}})
                site(x, y, 200);
            site(45, 21, 100);
            site(30, 6, 160);
        } else {
            m.environment.startHour = 5;
            site(3, 20, 160);
            site(33, 5, 160);
        }
        break;
    case Foothold:
        people({{16, 15}, {17, 14}, {20, 16}, {21, 15}, {23, 16}, {24, 15}, {19, 15}});
        if (ending) {
            drop(1);
            site(44, 16, 326);
            site(50, 13, 327);
            for (auto [x, y] : {std::pair{45, 22}, {46, 24}, {47, 22}, {48, 24}})
                site(x, y, 200);
            site(44, 24, 100);
            site(15, 19, 104);
        }
        break;
    case HarborWatch:
        site(8, 2, 170);
        site(6, 3, 170);
        if (ending) {
            drop(1);
            site(47, 5, 153, 1);
            site(49, 6, 153, 1);
            site(40, 10, 338);
            m.placements.erase(cell(4, 4));
            m.placements.erase(cell(5, 5));
            site(29, 5, 160);
            site(24, 4, 160);
            people({{27, 8}, {28, 10}, {29, 10}, {31, 11}, {32, 10}, {30, 12}, {33, 11}});
        } else {
            site(45, 4, 153, 1);
            site(47, 5, 153, 1);
        }
        break;
    case CinderPass:
        people({{19, 24}, {20, 24}, {22, 24}, {23, 23}, {24, 22}});
        if (ending) {
            drop(1);
            site(24, 21, 91);
            site(24, 19, 123);
            site(39, 33, 245); // Sen, alone on the coast road.
        } else
            site(12, 24, 99);
        break;
    case DeadAir:
        if (ending) {
            drop(1);
            site(27, 13, 371);
            site(25, 15, 247);
            site(29, 15, 247);
            site(24, 14, 101);
            site(40, 39, 162);
            site(43, 40, 161);
        }
        break;
    case CommonFrequency:
        if (ending) {
            drop(1);
            drop(2);
            for (auto [x, y] : {std::pair{27, 28}, {28, 29}, {34, 28}, {35, 29}})
                site(x, y, x < 31 ? 201 : 200);
            site(33, 33, 247);
            people({{29, 33}, {30, 34}, {32, 34}, {33, 32}});
            site(31, 22, 160);
            site(29, 20, 155);
        }
        break;
    case TheLight:
        site(22, 22, 153);
        site(23, 26, 153);
        site(27, 23, 162);
        site(22, 18, 160);
        if (ending) {
            // Morning, a day later. Boats are moving again.
            drop(1);
            m.environment = {9, 0, 0, 2};
            site(53, 15, 371);
            for (int n = 0; n < 5; ++n)
                site(26 + 3 * n, 6 + (n * 3) % 7, n % 2 ? 160 : 161);
            for (auto [x, y] : {std::pair{51, 13}, {54, 12}, {55, 13}, {52, 12}})
                site(x, y, x < 53 ? 201 : 200);
        }
        break;
    }
    return m;
}

// Call once before every step while a cutscene is on screen.
inline void Campaign::perform(World &g, int i, bool ending, int) {
    auto go = [&](float when, int side, std::initializer_list<int> slots, int x, int y, int verb = Move) {
        if (g.tick != int(when * Hz))
            return;
        std::vector<int> group;
        for (const auto &[id, e] : g.units)
            if (e.side == side && e.ready() && !e.building() &&
                std::find(slots.begin(), slots.end(), e.skin) != slots.end())
                group.push_back(id);
        if (!group.empty())
            for (auto order : g.formation(side, group, cell(x, y), verb))
                g.command(side, order);
    };
    switch (i) {
    case LowWater:
        if (!ending) {
            go(.05f, 0, {160}, 8, 12);
            go(10.5f, 0, {200}, 17, 20);
            go(11.5f, 0, {100}, 14, 22);
        } else
            go(.05f, 0, {160}, 24, 6);
        break;
    case Foothold:
        go(.05f, 0, {210, 211, 212, 213}, 19, 18);
        if (ending)
            go(.05f, 0, {100, 200}, 44, 22);
        else {
            go(4, 1, {201}, 40, 23);
            go(5, 1, {91}, 47, 24);
            go(10, 0, {200, 100}, 16, 22);
        }
        break;
    case HarborWatch:
        go(.05f, 0, {160}, ending ? 28 : 14, 4);
        go(ending ? 9 : 2, 0, {170}, 42, 5);
        go(ending ? 1.5f : .05f, 1, {153}, ending ? 59 : 38, 4);
        go(.05f, 0, {210, 211, 212, 213}, 31, 15);
        if (!ending)
            go(10, 0, {200, 203, 100}, 29, 12);
        break;
    case CinderPass:
        go(.05f, 0, {210, 211, 212, 213}, 21, 24);
        if (!ending) {
            go(4, 1, {101, 247}, 32, 21);
            go(9, 0, {91, 99, 123}, 25, 21);
        } else
            go(.05f, 0, {99, 91}, 27, 21);
        break;
    case DeadAir:
        if (ending)
            go(5, 0, {161, 162}, 24, 39);
        else {
            go(.5f, 0, {245, 262, 263}, 19, 17);
            go(4, 1, {100, 200}, 43, 18);
        }
        break;
    case CommonFrequency:
        go(.05f, 0, {90, 91, 123}, ending ? 26 : 24, 30);
        go(9, 0, {151, 168}, ending ? 31 : 35, ending ? 12 : 22);
        go(ending ? 4 : 9, 0, {155, 160}, 31, ending ? 9 : 18);
        break;
    case TheLight:
        go(ending ? .05f : 5, 0, {155, 152, 153, 162}, 33, ending ? 16 : 19);
        go(ending ? 9 : 5, 0, {160, 161}, ending ? 30 : 30, ending ? 8 : 16);
        break;
    }
}
