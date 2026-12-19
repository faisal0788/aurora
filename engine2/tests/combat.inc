void combatTests() {
    using A = ArmorClass;
    std::set<A> classes;
    std::set<std::string> weapons;
    for (const auto &d : spec) {
        if (!d.slot)
            continue;
        classes.insert(armorClass(d));
        if (d.damage)
            weapons.insert(weaponName(d));
        CHECK(bool(d.damage) == !counterText(d).empty());
        int i = 0;
        for (auto mask : {Foot, Foot, Armor, Armor, Wing, Hull, Site, Site}) {
            int percent = effectiveness(d, A(i++));
            CHECK((percent > 0) == bool(d.targets & mask));
        }
    }
    CHECK(classes.size() == int(A::Count) && weapons.size() == 17);
    CHECK(effectiveness(spec[200], A::Infantry) > effectiveness(spec[200], A::Heavy));
    CHECK(effectiveness(spec[117], A::Heavy) == 165);
    CHECK(effectiveness(spec[207], A::Fortified) == 400);
    CHECK(!effectiveness(spec[308], A::Light) && armorClass(spec[170], false) == A::Light);
    CHECK(!effectiveness(spec[100], A::Air) && !effectiveness(spec[100], A::Count));

    auto hit = [](int slot, int percent, int scale = 100) {
        return (spec[slot].damage * percent * scale + 5000) / 10000;
    };
    const int c = cell(26, 16);
    auto attack = [](World &g, int id, int target) {
        g.survey();
        CHECK(g.command(g.find(id)->side, {Attack, id, 0, target}));
        g.step();
    };
    {
        // Beyond four cells the old search silently ignored every target.
        // A Pike now prefers heavy armor, but always honors explicit orders.
        World g(Map::coast(), 0);
        int pike = g.create(0, 117, c), light = g.create(1, 123, c + 3), heavy = g.create(1, Rig, c + 8);
        g.survey();
        run(g, 15);
        CHECK(g.find(heavy)->hp == spec[Rig].hp - hit(117, 165));
        CHECK(g.find(light)->hp == spec[123].hp);
        attack(g, pike, light);
        run(g, 28);
        CHECK(g.find(light)->hp == spec[123].hp - hit(117, 115));
    }
    {
        // A suicide unit can approach the perimeter of a blocked 3x3 site.
        World g(Map::coast(), 0);
        int sapper = g.create(0, 226, c), site = g.create(1, Mill, c + 5);
        attack(g, sapper, site);
        run(g, 32);
        CHECK(!g.find(sapper) && g.find(site)->hp == spec[Mill].hp - hit(226, 140));
    }
    for (bool land : {false, true}) {
        World g(Map::coast(), 0);
        int aa = g.create(0, 308, c), plane = g.create(1, 172, c + 9);
        auto &wing = *g.find(plane);
        wing.dx = U;
        CHECK(g.command(1, {Move, plane, c + 20}));
        attack(g, aa, plane);
        CHECK(g.shots.size() == 2);
        if (land) {
            wing.air = 0;
            wing.mode = Stop;
            CHECK(!g.canHit(*g.find(aa), wing));
            CHECK(g.canHit(*g.find(g.closest(0, Tank, c)), wing));
        }
        g.find(aa)->hp = 0;
        run(g, 14);
        CHECK(land || dist2(wing.pos(), c + 9) > 4);
        CHECK(wing.hp == spec[172].hp - (land ? 0 : 2 * hit(308, 150)));
    }

    auto arena = Map::arena(4);
    arena.teams[3] = arena.teams[0];
    const int center = cell(29, 21);
    {
        World g(arena, 0);
        int arc = g.create(0, 312, center - 5), primary = g.create(1, Rig, center);
        int ally = g.create(3, Rig, center + 1), next = g.create(2, Rig, center + 2);
        int last = g.create(1, Rig, center + 4), extra = g.create(2, Rig, center + 5);
        CHECK(!g.canHit(*g.find(arc), *g.find(ally)));
        attack(g, arc, primary);
        g.find(arc)->hp = 0;
        run(g, 9);
        CHECK(g.find(primary)->hp == spec[Rig].hp - hit(312, 110));
        CHECK(g.find(next)->hp == spec[Rig].hp - hit(312, 110, 50));
        CHECK(g.find(last)->hp == spec[Rig].hp - hit(312, 110, 25));
        CHECK(g.find(extra)->hp == spec[Rig].hp && g.find(ally)->hp == spec[Rig].hp);
    }
    {
        // Ground burst survives the primary's destruction. Each body uses
        // its own armor. Allies and aircraft directly above are untouched.
        World g(arena, 0);
        int gun = g.create(0, 99, center - 5), target = g.create(1, Rig, center);
        int ally = g.create(3, Rig, center - Width), air = g.create(1, 146, center);
        int light = g.create(2, 118, center + 1), heavy = g.create(2, Rig, center - 1);
        attack(g, gun, target);
        g.find(target)->hp = 0;
        run(g, 9);
        CHECK(g.find(ally)->hp == spec[Rig].hp && g.find(air)->hp == spec[146].hp);
        CHECK(g.find(light)->hp == spec[118].hp - hit(99, 130, 60));
        CHECK(g.find(heavy)->hp == spec[Rig].hp - hit(99, 85, 60));
    }
    {
        World g(arena, 0);
        int field = g.create(0, 111, center - 5), primary = g.create(1, Rig, center);
        int ally = g.create(3, Rig, center + 1), air = g.create(1, 146, center);
        int other = g.create(2, Rig, center - 1);
        g.find(primary)->disabled = 120;
        attack(g, field, primary);
        run(g, 9);
        CHECK(g.find(primary)->disabled == 110 && g.find(other)->disabled > 0);
        CHECK(!g.find(air)->disabled && !g.find(ally)->disabled);
    }
    {
        // Field medicine cleanses nearby allies regardless of commander.
        World g(arena, 0);
        g.create(0, 118, center);
        int ally = g.create(3, Tech, center + 1), foe = g.create(2, Tech, center - 1);
        for (int id : {ally, foe}) {
            g.find(id)->slow = g.find(id)->burn = 80;
            g.find(id)->hp -= 25;
        }
        run(g, Hz);
        CHECK(!g.find(ally)->slow && !g.find(ally)->burn && g.find(ally)->hp == spec[Tech].hp - 11);
        CHECK(g.find(foe)->slow && g.find(foe)->burn && g.find(foe)->hp == spec[Tech].hp - 36);
    }
    {
        World g(arena, 0);
        int hidden = g.create(1, 130, center);
        g.create(0, 228, center - 5);
        g.create(2, Tech, center + 5);
        run(g, Hz + 1);
        CHECK(g.visible(0, *g.find(hidden)) && g.visible(3, *g.find(hidden)));
        CHECK(!g.visible(2, *g.find(hidden)));
        CHECK(!g.find(hidden)->shooting);
    }
    {
        // Life steal is based on actual damage, even on overkill.
        World g(Map::coast(), 0);
        int tank = g.create(0, 101, c), foe = g.create(1, Rig, c + 4);
        g.find(tank)->hp -= 100;
        g.find(foe)->hp = 6;
        attack(g, tank, foe);
        run(g, 10);
        CHECK(!g.find(foe) && g.find(tank)->hp == spec[101].hp - 98);
    }
    {
        World g(Map::coast(), 0);
        int thief = g.create(0, 216, c), site = g.create(1, Reactor, c + 2);
        int cash = g.players[0].money;
        g.players[1].money = 19;
        attack(g, thief, site);
        g.step();
        CHECK(!g.players[1].money && g.players[0].money == cash + 19 && g.find(site)->disabled == Hz);
    }
    {
        World g(Map::coast(), 0);
        int disruptor = g.create(0, 206, c), mover = g.create(1, Rig, c + 4);
        CHECK(g.command(1, {Move, mover, c + 10}));
        attack(g, disruptor, mover);
        g.step();
        const auto &v = *g.find(mover);
        CHECK(v.disabled == Hz && v.mode == Stop && !v.focus && v.moveTo < 0 && v.routeGoal < 0);
    }
    {
        // Capture before a delayed round arrives makes the site friendly.
        World g(arena, 0);
        int gun = g.create(0, 117, center - 6), site = g.create(1, Mill, center);
        attack(g, gun, site);
        CHECK(!g.shots.empty());
        g.find(site)->side = 3;
        run(g, 12);
        CHECK(g.find(site)->hp == spec[Mill].hp);
    }
    {
        // Residual Ashfall must use the firing seat, not the fleet index.
        arena.crews[3] = Ember;
        World g(arena, 0);
        g.create(3, Array, center - 7);
        int ally = g.create(0, Rig, center + 1), foe = g.create(1, Rig, center);
        g.players[3].charge = 60 * Hz;
        g.survey();
        CHECK(g.command(3, {Ultimate, 0, center}));
        run(g, 4 * Hz + 1);
        CHECK(g.find(ally)->hp == spec[Rig].hp);
        CHECK(g.find(foe)->hp == spec[Rig].hp - doctrines[Ember].damage - 12);
    }
    std::cout
        << "Armor, counter selection, tracking, chain fire, specialist effects and team safety passed\n";
}
