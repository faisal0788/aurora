#include "sim.hpp"
#include <iostream>
#include <set>
#include <stdexcept>

using namespace tide;
static void check(bool pass, const char *reason) {
    if (!pass)
        throw std::runtime_error(reason);
}
static void advance(World &g, int ticks) {
    while (ticks--) {
        check(g.winner < 0, "fixture ended early");
        g.step();
    }
}
static Map coast() {
    auto m = Map::coast();
    m.advanced = true;
    return m;
}
static World arena() {
    auto m = coast();
    m.tile.fill(Grass);
    m.amount.fill(0);
    World g(m, 0);
    g.units.clear();
    g.walls.fill(0);
    g.create(0, Hub, cell(3, 3));
    g.create(1, Hub, cell(59, 38));
    return g;
}
static void orders() {
    World classic(Map::coast(), 0);
    auto id = classic.closest(0, Tank, 0);
    check(!classic.command(0, {SetStance, id, 0, HoldFire}) &&
              !classic.command(0, {Move, id, cell(9, 18), 2}) && classic.save().find("WATCH8 ") == 0 &&
              classic.map.encode().find("TIDE3 ") == 0,
          "Classic isolation");
    Map m;
    std::string encoded = coast().encode();
    check(m.decode(encoded) && m.advanced && m.encode() == encoded, "Advanced map round trip");
    check(!m.decode(encoded.replace(10, 1, "2")), "Unknown rules accepted");
    World g(coast(), 0);
    check(g.hash() != classic.hash(), "Rules hash");
    check(g.command(0, {SetStance, id, 0, HoldFire}) && !g.command(1, {SetStance, id, 0, Aggressive}),
          "Stance authority");
    check(!g.command(0, {SetStance, id, 0, 3}) && !g.command(0, {Move, id, cell(9, 18), 18}),
          "Invalid arguments");
    auto first = g.formation(0, {id}, cell(9, 18), Move, false, LineFormation, 2);
    auto second = g.formation(0, {id}, cell(9, 21), Move, true, ColumnFormation, 4);
    check(first.size() == 1 && second.size() == 1 && g.command(0, first.front()) &&
              g.command(0, second.front()),
          "Append faced movement");
    for (auto *world : {&g, &classic}) {
        int camp = world->closest(0, Camp, 0);
        for (int card : {Scout, Ranger, Tech})
            check(world->command(0, {Train, camp, 0, card}), "Train");
        check(!world->command(0, {Resequence, camp, 0, 1}) && !world->command(0, {Resequence, camp, 1, 3}) &&
                  !world->command(1, {Resequence, camp, 1, 2}) &&
                  world->command(0, {Resequence, camp, 2, 1}) &&
                  world->find(camp)->queue == std::deque<int>{Scout, Tech, Ranger},
              "Protect active production");
    }
    advance(g, 120);
    auto &unit = *g.find(id);
    check(unit.dx < 0 && !unit.dy && unit.pos() == cell(9, 21), "Final facing");
    check(g.command(0, {Patrol, id, cell(10, 23)}), "Patrol leg");
    advance(g, 26);
    auto data = g.save();
    check(data.find("WATCH9 ") == 0 && classic.restore(data) && g.hash() == classic.hash(),
          "Advanced playback");
    check(!classic.restore(data.replace(5, 1, "8")), "Rules downgrade accepted");
    auto hash = g.hash();
    unit.stance = Aggressive;
    check(g.hash() != hash, "Missing stance hash");
    unit.stance = HoldFire;
    ++g.wrecks[cell(28, 31)];
    check(g.hash() != hash, "Missing wreck hash");
}
static void shapes() {
    World g = arena();
    for (int y = 25; y < 40; ++y)
        for (int x = 5; x < 54; ++x)
            g.map.tile[cell(x, y)] = Water;
    for (int role : {Tank, Boat}) {
        int y = role == Boat ? 32 : 12;
        std::vector<int> group;
        for (int i = 0; i < 5; ++i)
            group.push_back(g.create(0, role, cell(10, y + i)));
        int target = cell(22, y);
        for (int shape : {LineFormation, ColumnFormation, WedgeFormation, DefensiveFormation}) {
            auto plan = g.formation(0, group, target, Move, false, shape, 0);
            check(plan.size() == 5, "Missing formation member");
            std::set<int> sites;
            for (auto o : plan) {
                check(sites.insert(o.at).second && g.pass(role, o.at), "Formation overlaps");
                int x = cx(o.at) - 22, d = cy(o.at) - y;
                if (shape == LineFormation)
                    check(!x, "Line geometry");
                if (shape == ColumnFormation)
                    check(!d, "Column geometry");
                if (shape == WedgeFormation)
                    check(-x == abs(d), "Wedge geometry");
                int heading = shape == DefensiveFormation ? facing8(x, d) : 0;
                check((o.arg >> 1) - 1 == heading, "Facing bits");
            }
        }
    }
    for (int d = 0; d < 8; ++d)
        check(facing8(int(100 * cos(d * 3.14159265 / 4)), int(100 * sin(d * 3.14159265 / 4))) == d, "Octant");
}
// Exercise travel as well as previews. The inner ranks must still be
// reachable after the first units have taken their stations.
static void assembly() {
    for (int kind : {Tank, Boat})
        for (int shape : {LineFormation, ColumnFormation, WedgeFormation, DefensiveFormation}) {
            auto g = arena();
            if (kind == Boat)
                g.map.tile.fill(Water);
            std::vector<int> group;
            for (int n = 0; n < 24; ++n)
                group.push_back(g.create(0, kind, cell(9 + n / 8, 15 + n % 8)));
            auto plan = g.formation(0, group, cell(40, 19), Move, false, shape, 0);
            check(plan.size() == group.size(), "Lost a formation member");
            for (auto o : plan)
                check(g.command(0, o), "Formation not reachable");
            advance(g, 650);
            for (auto o : plan) {
                const auto &e = *g.find(o.who);
                check(e.pos() == o.at && e.moveTo < 0 && facing8(e.dx, e.dy) == (o.arg >> 1) - 1,
                      "Wrong rank or arrival heading");
            }
        }
}
static void missions() {
    auto g = arena();
    int escort = g.create(0, Tank, cell(20, 20)), leader = g.create(0, Miner, cell(21, 20));
    check(g.command(0, {Escort, escort, 0, leader}) && g.command(0, {Move, leader, cell(30, 20)}),
          "Order escort");
    advance(g, 140);
    check(dist2(g.find(escort)->pos(), g.find(leader)->pos()) <= 4, "Escort lost convoy");
    check(g.command(0, {GuardArea, escort, cell(27, 18)}), "Area guard");
    advance(g, 70);
    check(g.find(escort)->pos() == cell(27, 18), "Guard did not return");
    check(g.command(0, {Patrol, escort, cell(27, 23)}), "Patrol");
    bool reached = false, returned = false;
    for (int j = 0; j < 160; ++j) {
        g.step();
        auto c = g.find(escort)->pos();
        reached |= c == cell(27, 23);
        returned |= reached && c == cell(27, 18);
    }
    check(returned, "Patrol did not reverse");
    check(g.command(0, {Stop, escort}) && !g.command(0, {Veteran, escort}), "Stop / novice");
    g.find(escort)->rank = 2;
    g.find(escort)->suppression = 20;
    check(g.command(0, {Veteran, escort}) && !g.command(0, {Veteran, escort}) &&
              !g.find(escort)->suppression && g.find(escort)->veteranTicks > 0,
          "Veteran ability");
    advance(g, 6 * Hz);
    check(!g.find(escort)->veteranTicks && g.find(escort)->veteranCooldown, "Veteran timers");
}
static void occupation() {
    auto g = arena();
    int base = g.create(0, Camp, cell(22, 21));
    int soldier = g.create(0, Scout, cell(18, 21));
    check(g.command(0, {Occupy, soldier, 0, base}), "Send to garrison");
    advance(g, 40);
    check(g.find(soldier)->garrisoned() && !g.visible(1, *g.find(soldier)) && !g.command(0, {Sell, base}),
          "Garrison safety");
    int enemy = g.create(1, Scout, cell(26, 21));
    g.command(1, {SetStance, enemy, 0, HoldFire});
    advance(g, 20);
    check(g.find(enemy)->hp < g.find(enemy)->stats().hp && g.find(enemy)->suppression, "Garrison fire");
    check(g.command(0, {Unload, base}) && !g.find(soldier)->garrisoned() && !g.find(soldier)->carrier &&
              g.pass(Scout, g.find(soldier)->pos()),
          "Exit building");
}
static int hit(int x, int y, int kind = Tank, int terrain = Grass, bool hill = false) {
    auto g = arena();
    int victim = g.create(1, kind, cell(28, 21));
    g.map.tile[cell(28, 22)] = terrain;
    if (hill)
        g.map.tile[cell(x, y + 1)] = Rock;
    g.shots.push_back(
        {x * U + U / 2, y * U + U / 2, 28 * U + U / 2, 21 * U + U / 2, 1, 1, 42, 0, victim, Tank, 0, 100});
    g.step();
    auto *e = g.find(victim);
    check(e && e->hp > 0, "Test target");
    return e->stats().hp - e->hp;
}
static void combat() {
    int front = hit(22, 21), flank = hit(28, 15), rear = hit(34, 21);
    check(front < flank && flank < rear, "Directional protection");
    check(hit(22, 21, Tank, Grass, true) > front, "Elevation");
    check(hit(22, 21, Scout, Forest) < hit(22, 21, Scout), "Infantry cover");
    auto g = arena();
    int tank = g.create(0, Tank, cell(21, 22));
    int enemy = g.create(1, Tank, cell(30, 22));
    check(g.command(1, {SetStance, enemy, 0, HoldFire}), "Hold fire");
    advance(g, 25);
    check(g.find(tank)->pos() == cell(21, 22), "Defensive unit chased enemy");
    check(g.command(0, {SetStance, tank, 0, Aggressive}), "Pursuit");
    advance(g, 85);
    check(g.find(enemy)->hp < g.find(enemy)->stats().hp && g.find(tank)->hp == g.find(tank)->stats().hp,
          "Aggressive pursuit or hold fire");
}
static void sea() {
    auto g = arena();
    for (int y = 6; y < 19; ++y)
        for (int x = 8; x < 52; ++x)
            g.map.tile[cell(x, y)] = Water;
    int submarine = g.create(1, 164, cell(23, 14));
    g.create(0, Scout, cell(23, 19));
    g.survey();
    check(g.players[0].sight[cell(23, 14)] == 2 && !g.visible(0, *g.find(submarine)),
          "No passive land sonar");
    g.create(0, 155, cell(16, 14));
    g.survey();
    check(g.visible(0, *g.find(submarine)), "Hunter detection");
    int ferry = g.create(0, 160, cell(34, 18)), soldier = g.create(0, Scout, cell(34, 19));
    check(g.command(0, {Board, soldier, 0, ferry}), "Board");
    advance(g, 2);
    check(!g.command(0, {BeachAssault, ferry, cell(38, 23)}) &&
              g.command(0, {BeachAssault, ferry, cell(42, 19)}),
          "Beach validation");
    advance(g, 90);
    auto &e = *g.find(soldier);
    check(!e.carrier && e.duty == GuardArea && dist2(e.pos(), cell(42, 19)) <= 5 && g.pass(Scout, e.pos()),
          "Amphibious landing");
}
static void air(int role) {
    auto g = arena();
    int pad = g.create(0, Pad, cell(19, 20)), id = g.create(0, role, cell(21, 20));
    auto &pilot = *g.find(id);
    pilot.air = 0;
    pilot.ammo = 1;
    int enemy = g.create(1, 148, cell(30, 20));
    g.survey();
    check(g.command(0, {Intercept, id, cell(27, 20)}), "Intercept");
    bool fired = false, landed = false, rearmed = false, resumed = false;
    for (int j = 0; j < 720; ++j) {
        g.step();
        fired |= !pilot.ammo;
        landed |= fired && !pilot.air && dist2(pilot.pos(), g.find(pad)->pos()) <= 16;
        rearmed |= landed && pilot.ammo == pilot.ammoCapacity();
        resumed |= rearmed && pilot.air > 0;
        if (resumed)
            break;
    }
    check(fired && (!g.find(enemy) || g.find(enemy)->hp < g.find(enemy)->stats().hp), "No interception");
    check(landed && rearmed && resumed, "Intercept, rearm and resume");
}
static void grounded() {
    auto g = arena();
    g.create(0, Pad, cell(20, 20));
    g.create(0, Mill, cell(24, 24));
    int id = g.create(0, Jet, cell(22, 20));
    auto &plane = *g.find(id);
    plane.air = plane.ammo = 0;
    advance(g, 3 * Hz);
    check(!g.players[0].powered() && plane.resupply && !plane.ammo && !plane.air, "Blackout refilled plane");
    g.create(0, Reactor, cell(25, 17));
    advance(g, 3 * Hz);
    check(plane.ammo == plane.ammoCapacity() && !plane.resupply && !plane.air,
          "Resupply blocked after power restored");
}
static void logistics() {
    auto g = arena();
    int depot = g.create(0, Depot, cell(26, 22));
    for (int y : {20, 24}) {
        int id = g.create(0, Miner, cell(26, y));
        g.find(id)->cargo = g.holdSize(0);
    }
    g.step();
    check(g.find(depot)->dock && !g.players[0].banked, "Instant ore credit");
    advance(g, 18);
    check(g.players[0].banked == g.holdSize(0), "Single loading bay");
    advance(g, 19);
    check(g.players[0].banked == 2 * g.holdSize(0), "Hauler queue stalled");
}
static void obstacles() {
    World g(coast(), 0);
    int c = cell(31, 16), tank = g.create(0, Tank, cell(29, 16));
    g.survey();
    check(g.bridges[c] > 0 && g.pass(Tank, c) && !g.pass(Boat, c), "Bridge traversal");
    int crossing = g.create(0, Scout, c);
    check(g.command(0, {Demolish, tank, c}), "Target bridge");
    advance(g, 220);
    check(!g.find(crossing) && g.bridges[c] == -1 && !g.pass(Tank, c) && g.pass(Boat, c), "Bridge collapse");
    int j = cell(30, 16);
    auto *v = g.find(g.create(1, Tank, j));
    v->hp = 0;
    g.step();
    check(g.wrecks[j] > 0 && !g.pass(Tank, j) && !g.pass(Scout, j), "Wreck obstruction");
    g.players[0].sight[j] = 1;
    check(!g.cover(j, 0) && g.cover(j) && !g.command(0, {Demolish, tank, j}), "Hidden wreck revealed");
    g.players[0].sight[j] = 2;
    check(g.command(0, {Demolish, tank, j}), "Clear debris");
    advance(g, 60);
    check(!g.wrecks[j] && g.pass(Tank, j), "Wreck not cleared");
    v = g.find(g.create(1, Heavy, j));
    v->hp = 0;
    advance(g, 17 * Hz);
    check(!g.wrecks[j] && g.pass(Tank, j), "Wreck not expired");
}
int main() {
    orders();
    shapes();
    assembly();
    missions();
    occupation();
    combat();
    sea();
    air(Jet);
    air(204);
    grounded();
    logistics();
    obstacles();
    std::cout << "PASS Advanced Warfare orders, combat, formations, flights, logistics, terrain and saves\n";
}
