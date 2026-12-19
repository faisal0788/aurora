void expedition() {
    auto m = Map::coast();
    m.landing = 1;
    auto h = m.home[0];
    {
        World air(Map::coast(), 0);
        int pad = air.create(0, Pad, cell(18, 11));
        CHECK(air.command(0, {Train, pad, 0, Jet}));
        run(air, 150);
        int jet = air.closest(0, Jet, h);
        CHECK(jet && air.find(jet)->air == 0 && air.pass(Tank, air.find(jet)->pos()));
        CHECK(air.command(0, {Move, jet, cell(21, 4)}));
        run(air, 100);
        CHECK(air.find(jet)->air == Hz);
        CHECK(!air.command(1, {ReturnToBase, jet, 0, pad}));
        CHECK(air.command(0, {ReturnToBase, jet, 0, pad}));
        run(air, 150);
        CHECK(air.find(jet)->air == 0 && air.pass(Tank, air.find(jet)->pos()));
    }
    {
        World supply(m, 0);
        int depot = supply.create(0, Depot, cell(18, 11), false);
        run(supply, supply.find(depot)->work);
        int money = supply.players[0].money;
        CHECK(supply.find(depot)->starter && supply.command(0, {Cancel, depot, 0}));
        CHECK(supply.players[0].money == money && !supply.find(depot)->starter);
    }
    for (int crew = 0; crew < 3; crew++)
        for (int role = 0; role < KindCount; role++) {
            int slot = fleetSlot(crew, role);
            CHECK(design(slot) && fieldRole(slot) == role);
        }
    for (auto &entry : designs) {
        int role = fieldRole(entry.slot);
        CHECK((role >= -1 && role < KindCount) && studioIndex(entry.id) >= 0);
        // Check every catalog item through the map serializer and live spawner.
        int c = role == Boat || role == Pier ? cell(22, 2) : cell(26, 16);
        auto custom = m;
        custom.placements[c] = {entry.slot, 1};
        Map copy;
        CHECK(copy.decode(custom.encode()));
        World loaded(copy, 0);
        if (role < 0)
            CHECK(loaded.walls[c] == -1);
        else {
            auto *v = loaded.find(loaded.nextId - 1);
            CHECK(v && v->kind == role && v->side == 1 && v->skin == entry.slot && v->pos() == c);
        }
    }
    auto bad = m;
    bad.crews[0] = bad.crews[1];
    CHECK(bad.playable()); // Mirror matches are legal.
    bad.teams[0] = bad.teams[1];
    CHECK(!bad.playable());
    bad = m;
    bad.placements[h] = {100, 0};
    CHECK(!bad.playable());
    bad.placements.clear();
    bad.placements[cell(26, 16)] = {999, 1};
    CHECK(!bad.playable());
    CHECK(studioIndex("CAMSC12A") == studioIndex("CAMSC12"));
    std::cout << "All " << DesignCount << " models survived scenario export, load and live placement\n";
    for (int side = 0; side < 3; side++) {
        m.crews[0] = side;
        m.crews[1] = (side + 1) % 3;
        World game(m, 0);
        auto &p = game.players[0];
        int rig = game.closest(0, Rig, h), initial = p.money;
        CHECK(rig && game.find(rig)->skin == fleetSlot(side, Rig));
        CHECK(!game.command(0, {Commission, 0, 0, Reactor}));
        CHECK(!game.command(1, {Deploy, rig}));
        CHECK(game.command(0, {Deploy, rig}));
        CHECK(!game.command(0, {Deploy, rig}));
        run(game, 50);
        CHECK(game.find(rig)->kind == Hub && game.find(rig)->ready());
        CHECK(game.command(0, {Deploy, rig}));
        CHECK(game.find(rig)->kind == Rig && !game.walls[h]);
        CHECK(game.command(0, {Deploy, rig}));
        run(game, 50);
        CHECK(!game.command(0, {Commission, 0, 0, Mill}));
        CHECK(!game.command(0, {Build, 0, cell(8, 13), Reactor}));
        CHECK(game.command(0, {Commission, 0, 0, Reactor}));
        run(game, 25);
        CHECK(p.funded() > 0 && initial - p.funded() == p.money);
        CHECK(game.command(0, {Hold}));
        int frozen = p.money;
        run(game, 40);
        CHECK(p.money == frozen);
        CHECK(game.command(0, {Scrap}));
        CHECK(p.money == initial);
        auto place = [&](int kind, int x, int y) {
            CHECK(game.command(0, {Commission, 0, 0, kind}));
            run(game, spec[kind].build + 1);
            CHECK(p.finished());
            int site = cell(x, y);
            CHECK(!game.command(0, {Build, 0, h, kind}));
            CHECK(p.finished());
            CHECK(game.command(0, {Build, 0, site, kind}));
            run(game, 52);
            int id = game.walls[site];
            CHECK(id > 0 && game.find(id)->ready());
            return id;
        };
        int generator = place(Reactor, 14, 17);
        int camp = place(Camp, 15, 13);
        CHECK(game.command(0, {Train, camp, 0, Tech}));
        CHECK(game.command(0, {Train, camp, 0, Scout}));
        int start = p.money;
        run(game, 16);
        CHECK(game.command(0, {Hold, camp}));
        int spent = start - p.money;
        CHECK(spent > 0);
        run(game, 35);
        CHECK(start - p.money == spent);
        CHECK(game.command(0, {Cancel, camp}));
        CHECK(start - p.money == spent);
        CHECK(game.command(0, {Cancel, camp}));
        CHECK(p.money == start);
        place(Depot, 7, 13);
        run(game, 3);
        CHECK(game.closest(0, Miner, h));
        CHECK(game.holdSize(0) == (side == 1 ? 450 : 300));
        CHECK(p.money == start - spec[Depot].cost);
        int scout = game.closest(0, Scout, h);
        CHECK(game.command(0, {Deploy, scout}));
        CHECK(game.find(scout)->reach() == spec[Scout].range + 2);
        CHECK(game.command(0, {Deploy, scout}));
        World replay;
        CHECK(replay.restore(game.save()) && game.hash() == replay.hash());
        run(game, 400);
        run(replay, 400);
        CHECK(p.banked > 0 && game.hash() == replay.hash());
        game.find(generator)->hp -= 50;
        CHECK(game.command(0, {Service, generator}));
        run(game, 32);
        CHECK(game.find(generator)->hp == spec[Reactor].hp);
        CHECK(game.command(0, {Sell, generator}));
        run(game, 25);
        CHECK(!game.find(generator));
        int engineer = game.create(0, Tech, cell(16, 16));
        int target = game.create(1, Gun, cell(17, 16));
        game.survey();
        CHECK(game.command(0, {Capture, engineer, 0, target}));
        game.step();
        CHECK(game.find(engineer)->captureTicks == 1 && game.find(target)->side == 1);
        CHECK(game.command(0, {Stop, engineer}));
        game.step();
        CHECK(!game.find(engineer)->captureTicks);
        CHECK(game.command(0, {Capture, engineer, 0, target}));
        run(game, Hz);
        CHECK(!game.find(engineer) && game.find(target)->side == 0);
        World siege(m, 0);
        siege.create(0, Reactor, cell(8, 12));
        siege.create(0, Array, cell(7, 15));
        run(siege, 1210);
        CHECK(siege.players[0].charge == 60 * Hz);
        CHECK(!siege.command(0, {Ultimate, 0, m.home[1]}));
        int mark = cell(8, 8);
        int victim = siege.create(1, Rig, mark);
        siege.survey();
        CHECK(siege.command(0, {Ultimate, 0, mark}));
        CHECK(!siege.command(0, {Ultimate, 0, mark}));
        run(siege, 69);
        CHECK(!siege.find(victim) || siege.find(victim)->hp < spec[Rig].hp);
        if (side == 2)
            CHECK(siege.find(victim)->disabled > 0);
        World ai(m);
        run(ai, 5400);
        CHECK(ai.winner == 1 && ai.players[1].banked > 0);
        CHECK(replay.restore(ai.save()) && replay.hash() == ai.hash());
        std::cout << doctrines[m.crews[1]].name << " AI won Expedition at tick " << ai.tick << ", hash "
                  << ai.hash() << "\n";
    }
    // The crew belongs to the commander, independent of spawn position,
    // menu order and which peer issues the order.
    for (int a = 0; a < FactionCount; a++)
        for (int b = 0; b < FactionCount; b++)
            if (a != b) {
                m.crews[0] = a;
                m.crews[1] = b;
                for (int s = 0; s < 2; s++) {
                    int crew = m.crews[s];
                    World wing(m, 0);
                    int arsenal = wing.create(s, Camp, cell(21, 16));
                    wing.create(s, Reactor, cell(18, 12));
                    int heavy = wing.create(s, Heavy, cell(26, 16));
                    int primary = wing.create(1 - s, Rig, cell(30, 16));
                    int other = wing.create(1 - s, Rig, cell(31, 16));
                    wing.survey();
                    CHECK(wing.find(heavy)->skin == fleetSlot(crew, Heavy));
                    CHECK(wing.holdSize(s) == (crew == Ember ? 450 : 300));
                    CHECK(wing.command(s, {Train, arsenal, 0, Scout}));
                    CHECK(wing.command(s, {Attack, heavy, 0, primary}));
                    wing.step();
                    CHECK(wing.shots.size() == size_t(crew == Ember ? 2 : 1));
                    run(wing, 15);
                    CHECK(wing.find(primary)->hp < spec[Rig].hp);
                    CHECK((wing.find(other)->hp < spec[Rig].hp) == (crew == Azure));
                    CHECK((wing.find(primary)->disabled > 0) == (crew == Veil));
                    CHECK(wing.find(arsenal)->wait == (crew == Veil ? 20 : 16));
                }
            }
    std::cout << "Both player slots passed all six faction pairings\n";
    World duel(m, 0);
    while (duel.winner < 0 && duel.tick < 3000) {
        if (!(duel.tick % 10))
            for (int side : {0, 1})
                for (auto order : expeditionOrders(duel, side))
                    CHECK(duel.command(side, order));
        duel.step();
    }
    CHECK(duel.winner == 0 && duel.players[0].banked > 0);
    World review;
    CHECK(review.restore(duel.save()) && review.hash() == duel.hash());
    std::cout << "Expedition assault and replay passed at tick " << duel.tick << "\n";
    World broke(m, 0);
    CHECK(broke.command(0, {Deploy, broke.closest(0, Rig, h)}));
    run(broke, 50);
    broke.players[0].money = 8;
    CHECK(broke.command(0, {Commission, 0, 0, Reactor}));
    run(broke, 180);
    CHECK(broke.players[0].money >= 0 && !broke.players[0].finished());
    broke.players[0].money += 300;
    run(broke, 100);
    CHECK(broke.players[0].finished());
    std::cout << "Deployment, funding, credit shortfall, repair, selling, engineering, faction powers and "
                 "replay passed\n";
}
