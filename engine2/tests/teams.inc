void teamTests() {
    for (int seats = 2; seats <= MaxPlayers; ++seats) {
        for (int seed = 0; seed < 24; ++seed) {
            auto m = Map::arena(seats, seed);
            Map copy;
            CHECK(m.playable() && copy.decode(m.encode()) && copy.encode() == m.encode());
        }
        auto m = Map::arena(seats, 4);
        m.bots[0] = 0;
        for (int s = 1; s < seats; ++s) {
            m.bots[s] = (s % 3) + 1;
            m.teams[s] = s % 2;
            m.personalities[s] = s % 4;
        }
        World g(m, 0);
        CHECK(g.command(0, {Train, g.closest(0, Camp, m.home[0]), 0, Scout}));
        run(g, 210);
        CHECK(g.winner < 0);
        World replay;
        CHECK(replay.restore(g.save()) && replay.hash() == g.hash());
        run(g, 50);
        run(replay, 50);
        CHECK(g.hash() == replay.hash());
        CHECK(!g.command(-1, {Boost}) && !g.command(seats, {Boost}));
    }
    auto m = Map::arena(4);
    m.teams[0] = m.teams[3] = 7;
    m.teams[1] = m.teams[2] = 6;
    auto bad = m;
    bad.bots[3] = Beginner + 1;
    CHECK(!bad.playable());
    bad = m;
    bad.teams[3] = MaxPlayers;
    CHECK(!bad.playable());
    bad = m;
    bad.personalities[3] = -1;
    CHECK(!bad.playable());
    bad = m;
    bad.count = 9;
    CHECK(!bad.playable());
    Map tmp;
    CHECK(!tmp.decode("TIDE3 9 0"));
    CHECK(!tmp.decode("TIDE3 -1 1"));
    CHECK(tmp.decode("TIDE1 " + std::to_string(m.home[0]) + " " + std::to_string(m.home[1]) +
                     m.encode().substr(m.encode().find('\n'))));
    World g(m, 0);
    int ally = g.closest(3, Hub, m.home[3]);
    CHECK(g.players[0].sight[m.home[3]] == 2 && g.players[0].sight[m.home[1]] == 0);
    CHECK(g.visible(0, *g.find(ally)));
    CHECK(!g.command(0, {Attack, g.closest(0, Tank, m.home[0]), 0, ally}));
    CHECK(!g.command(0, {Capture, g.create(0, Tech, m.home[3] + 2), 0, ally}));
    CHECK(!g.command(0, {Sell, g.closest(3, Camp, m.home[3])}));
    g.find(ally)->hp -= 100;
    CHECK(g.command(0, {Repair, 0, m.home[3]}) && g.find(ally)->hp == spec[Hub].hp);
    g.find(g.closest(0, Hub, m.home[0]))->hp = 0;
    g.step();
    CHECK(g.eliminated(0) && !g.eliminated(3) && g.winner < 0);
    CHECK(!g.command(0, {Boost}) && !g.walls[m.home[0]]);
    g.find(g.closest(1, Hub, m.home[1]))->hp = 0;
    g.find(g.closest(2, Hub, m.home[2]))->hp = 0;
    g.step();
    CHECK(g.winner == 3 && g.won(0) && g.won(3) && !g.won(2));
    World draw(m, 0);
    for (auto &[id, v] : draw.units)
        if (v.kind == Hub)
            v.hp = 0;
    draw.step();
    CHECK(draw.winner == Draw && !draw.won(0));
    World economy(Map::coast(), 0);
    // An expansion needs explored ore. Other structures still have
    // normal reach and the extension stops at a depleted field.
    int at = cell(25, 17);
    CHECK(!economy.canBuild(0, Depot, at));
    economy.create(0, Scout, cell(22, 16));
    economy.survey();
    CHECK(economy.canBuild(0, Depot, at) && !economy.canBuild(0, Camp, at));
    economy.map.amount.fill(0);
    CHECK(!economy.canBuild(0, Depot, at));
    World miners(Map::coast(), 0);
    int one = miners.closest(0, Miner, miners.map.home[0]), two = miners.create(0, Miner, cell(8, 16));
    miners.step();
    CHECK(valid(miners.find(one)->mine) && valid(miners.find(two)->mine));
    CHECK(miners.find(one)->mine != miners.find(two)->mine);
    run(miners, 450);
    CHECK(miners.players[0].banked >= 600);
    // Block the centre of every face. The old circular arrival radius
    // left full haulers waiting forever even with eight open berths.
    World traffic(Map::coast(), 0);
    for (int c : {cell(5, 13), cell(9, 13), cell(7, 11), cell(7, 15)})
        traffic.create(0, Scout, c);
    for (int c : {cell(4, 12), cell(9, 15), cell(6, 15)})
        traffic.find(traffic.create(0, Miner, c))->cargo = 300;
    run(traffic, 60);
    CHECK(traffic.players[0].banked >= 900);
    std::cout
        << "Two to eight seats, legacy maps, team vision, defeat, expansion and ore reservations passed\n";
}
