// Traverse the real technology tree and construct every design, including
// coastal sites. Extra credits are the only fixture grant in this test.
void completeFleet(int crew) {
    Map m = Map::coast();
    m.crews[0] = crew;
    m.crews[1] = (crew + 1) % FactionCount;
    m.landing = 1;
    World g(m, 0);
    auto &player = g.players[0];
    player.money = 250000;
    const int home = m.home[0];
    CHECK(g.command(0, {Deploy, g.closest(0, Rig, home)}));
    run(g, 50);
    std::set<int> seen;
    for (int mobile : {0, 1}) {
        for (int key : roster(crew, mobile)) {
            const auto &d = player.item(key);
            CHECK(d.faction == crew && d.slot && design(d.slot) && seen.insert(d.slot).second);
            CHECK(d.site() != bool(mobile) && d.cost > 0 && d.hp > 0 && d.build > 0);
            CHECK(!mobile || d.speed > 0);
            CHECK(!d.damage || (d.targets && d.range > 0 && d.delay > 0));
            CHECK(g.requirement(1, d.slot));
        }
    }
    CHECK(!g.command(0, {Commission, 0, 0, 999999}));
    CHECK(!g.command(0, {Commission, 0, 0, 370}));
    CHECK(!g.command(0, {Commission, 0, 0, fleetSlot(m.crews[1], Reactor)}));
    auto site = [&](int key) {
        const auto &d = player.item(key);
        if (g.requirement(0, key))
            throw std::runtime_error(std::string(d.name) + " missing " + g.requirement(0, key));
        CHECK(g.command(0, {Commission, 0, 0, key}));
        run(g, d.build * 3 + 1);
        CHECK(player.finished());
        int c = -1, score = 100000;
        for (int i = 0; i < Cells; i++)
            if (g.canBuild(0, key, i) && dist2(home, i) < score) {
                score = dist2(home, i);
                c = i;
            }
        if (c < 0)
            throw std::runtime_error(std::string("No site for ") + d.name);
        CHECK(g.command(0, {Build, 0, c, key}));
        run(g, 55);
        const auto *u = g.find(g.walls[c]);
        CHECK(u && u->ready() && u->skin == d.slot && u->hp == d.hp && u->kind == d.role);
    };
    site(Reactor);
    site(Depot);
    site(Pier);
    for (int k : roster(crew, 0)) {
        if (k == Pier || k == Reactor || k == Depot)
            continue;
        if (player.power - player.load < 80)
            site(Reactor);
        site(k);
    }
    CHECK(g.requirement(0, Array));
    CHECK(!g.command(0, {Train, g.closest(0, Camp, home), 0, 999999}));
    for (int k : roster(crew, 1)) {
        // Exercise an independent queue on a copy to avoid crowding exits.
        World copy = g;
        auto &d = player.item(k);
        int id = copy.closest(0, d.producer, home);
        if (!id || copy.requirement(0, k))
            throw std::runtime_error(std::string("Cannot queue ") + d.name);
        CHECK(!copy.command(0, {Train, copy.closest(0, Hub, home), 0, k}));
        CHECK(!copy.command(1, {Train, id, 0, k}));
        CHECK(copy.command(0, {Train, id, 0, k}));
        run(copy, 12);
        int paid = copy.find(id)->paid(copy.players[0]);
        CHECK(paid > 0 && paid <= d.cost);
        int funds = copy.players[0].money;
        CHECK(copy.command(0, {Cancel, id}));
        CHECK(copy.players[0].money == funds + paid);
        CHECK(copy.command(0, {Train, id, 0, k}));
        int next = copy.nextId;
        run(copy, 3 * d.build + 3);
        auto *trained = copy.find(next);
        if (!trained || trained->skin != d.slot)
            throw std::runtime_error(std::string("Training failed for ") + d.name);
        CHECK(trained->kind == d.role && trained->hp == d.hp && trained->stats().ability == d.ability);
    }
    std::cout << doctrines[crew].name << " trained " << roster(crew, 1).size() << " units and built "
              << roster(crew, 0).size() << " structures plus HQ\n";
}
void fieldTests() {
    for (int f = 0; f < FactionCount; f++)
        completeFleet(f);
    {
        auto m = Map::coast();
        int c = cell(25, 16);
        m.placements[c] = {146, 0};
        m.placements[c - 1] = {200, 0};
        World g(m, 0);
        int bus = g.nextId - 1, troop = bus - 1;
        CHECK(g.command(0, {Board, troop, 0, bus}));
        g.step();
        CHECK(g.passengers(bus) == 1 && !g.visible(0, *g.find(troop)));
        CHECK(!g.command(0, {Move, troop, c + 2}));
        CHECK(!g.command(1, {Unload, bus}));
        CHECK(g.command(0, {Move, bus, c + 3}));
        run(g, 30);
        CHECK(g.find(bus)->pos() == c + 3);
        World restored;
        CHECK(restored.restore(g.save()) && restored.hash() == g.hash());
        CHECK(g.command(0, {Unload, bus}));
        CHECK(!g.passengers(bus));
        CHECK(g.visible(0, *g.find(troop)) && dist2(g.find(troop)->pos(), c + 3) <= 4);
        CHECK(g.command(0, {Board, troop, 0, bus}));
        run(g, 25);
        CHECK(g.passengers(bus) == 1);
        g.find(bus)->hp = 0;
        g.step();
        CHECK(!g.find(troop));
    }
    {
        World g(Map::coast(), 0);
        int camp = g.closest(0, Camp, g.map.home[0]);
        int initial = g.players[0].money;
        CHECK(g.command(0, {Train, camp, 0, 218}));
        CHECK(g.command(0, {Train, camp, 0, Scout}));
        CHECK(!g.command(0, {Cancel, camp, 0, 221}));
        CHECK(g.command(0, {Cancel, camp, 0, 218}));
        CHECK(g.find(camp)->queue.size() == 1 && g.find(camp)->queue.front() == Scout);
        CHECK(g.players[0].money == initial - g.players[0].item(Scout).cost);
        run(g, 49);
        World restored;
        CHECK(restored.restore(g.save()) && restored.hash() == g.hash());
    }
    auto source = cell(26, 16), target = cell(30, 16);
    {
        World g(Map::coast(), 0);
        int gun = g.create(0, 308, source), tank = g.create(1, Tank, target), jet = g.create(1, Jet, target);
        g.survey();
        CHECK(!g.command(0, {Attack, gun, 0, tank}));
        CHECK(g.command(0, {Attack, gun, 0, jet}));
        g.step();
        CHECK(g.find(gun)->shooting);
        g.find(gun)->hp = 0;
        run(g, 14);
        CHECK(g.find(jet)->hp < g.find(jet)->stats().hp);
    }
    {
        World g(Map::coast(), 0);
        int u = g.create(0, 99, source), primary = g.create(1, Rig, target),
            neighbor = g.create(1, Tank, target + 1);
        g.survey();
        CHECK(g.command(0, {Attack, u, 0, primary}));
        g.step();
        g.find(u)->hp = 0;
        run(g, 14);
        CHECK(g.find(neighbor)->hp < g.find(neighbor)->stats().hp);
    }
    {
        World g(Map::coast(), 0);
        int hidden = g.create(0, 130, source);
        g.create(1, Scout, target);
        run(g, 21);
        CHECK(!g.visible(1, *g.find(hidden)));
        g.create(1, Ranger, target + 1);
        g.survey();
        CHECK(g.visible(1, *g.find(hidden)));
    }
    {
        World g(Map::coast(), 0);
        int tank = g.create(0, 100, source);
        int foot = g.create(0, 200, source + 1);
        g.create(0, 118, source + 2);
        g.create(0, 305, source + 4);
        g.find(tank)->hp -= 40;
        g.find(foot)->hp -= 30;
        run(g, 20);
        CHECK(g.find(tank)->hp == g.find(tank)->stats().hp - 18);
        CHECK(g.find(foot)->hp == g.find(foot)->stats().hp - 16);
        CHECK(!spec[119].damage && !spec[212].damage && !spec[165].slot);
    }
    for (int crew = 0; crew < FactionCount; crew++) {
        auto bay = Map::breakwater();
        bay.crews[0] = crew;
        bay.crews[1] = (crew + 1) % FactionCount;
        CHECK(bay.playable());
        World g(bay, 1);
        run(g, 6000);
        CHECK(g.players[1].banked > 0 && g.winner == 1);
        World replay;
        CHECK(replay.restore(g.save()) && replay.hash() == g.hash());
    }
    std::cout << "Transport, targeting, delayed payloads, detection, repairs and Breakwater replays passed\n";
}

void printRoster() {
    std::cout
        << "Fleet,Type,Name,Studio ID,Producer,Additional unlock,Specialty,Cost,HP,Production "
           "ticks,Power,Speed,Base hit,Range,Reload ticks,Sight,Seats,Targets,Armor,Weapon,Best counters";
    for (int i = 0; i < int(ArmorClass::Count); ++i)
        std::cout << ",vs " << armorName(ArmorClass(i)) << " %";
    std::cout << '\n';
    for (int f = 0; f < FactionCount; ++f)
        for (const auto &d : spec)
            if (d.faction == f && d.slot) {
                auto name = [&](int key) { return key < 0 ? "" : lookup(f, key).name; };
                const char *group = d.site()         ? "Structure"
                                    : d.infantry()   ? "Personnel"
                                    : d.role == Jet  ? "Aircraft"
                                    : d.role == Boat ? "Naval"
                                                     : "Vehicle";
                const char *factory = d.role == Hub ? name(Rig) : d.site() ? name(Hub) : name(d.producer);
                std::string need = name(d.requiresKey);
                if (d.requiresKey < 0) {
                    switch (d.role) {
                    case Array:
                    case Heavy:
                        need = name(Lab);
                        break;
                    case Lab:
                    case Pad:
                        need = name(Mill);
                        break;
                    case Gun:
                        need = name(Camp);
                        break;
                    case Mill:
                        need = std::string(name(Camp)) + " + " + name(Depot);
                        break;
                    case Pier:
                    case Facility:
                        need = name(Depot);
                        break;
                    case Camp:
                    case Depot:
                        need = name(Reactor);
                        break;
                    default:
                        break;
                    }
                }
                std::string targets;
                if (d.damage)
                    for (auto [bit, label] : {std::pair{Foot, "Infantry"},
                                              {Armor, "Ground"},
                                              {Wing, "Air"},
                                              {Hull, "Naval"},
                                              {Site, "Structure"}})
                        if (d.targets & bit) {
                            if (!targets.empty())
                                targets += " / ";
                            targets += label;
                        }
                std::cout << doctrines[f].name << ',' << group << ',' << d.name << ',' << design(d.slot)->id
                          << ',' << factory << ',' << need << ',' << specialty(d) << ',' << d.cost << ','
                          << d.hp << ',' << (d.role == Hub ? 48 : d.build) << ',' << d.watts << ',' << d.speed
                          << ',' << d.damage << ',' << d.range << ',' << d.delay << ',' << d.sight << ','
                          << d.seats << ',' << targets << ',' << armorName(armorClass(d)) << ','
                          << weaponName(d) << ',' << counterText(d);
                for (int i = 0; i < int(ArmorClass::Count); ++i)
                    std::cout << ',' << effectiveness(d, ArmorClass(i));
                std::cout << '\n';
            }
}
