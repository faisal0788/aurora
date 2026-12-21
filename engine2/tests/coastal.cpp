#include "sim.hpp"
#include <iostream>
#include <stdexcept>

using namespace tide;
namespace {
void check(bool ok, const char *reason) {
    if (!ok)
        throw std::runtime_error(reason);
}

void run(World &g, int to) {
    while (g.tick < to && g.winner < 0)
        g.step();
}

void opening(int fleet, int landing) {
    auto map = Map::coast();
    map.landing = landing;
    map.crews[0] = fleet;
    map.personalities[0] = int(Personality::Raider);
    map.bots[0] = 3;
    World g(map, 0);
    bool scouted = false;
    while (!scouted && g.tick < 1350 && g.winner < 0) {
        g.step();
        for (const auto &[id, e] : g.units)
            if (e.side == 0 && e.kind == Boat && e.stats().damage && dist2(e.pos(), map.home[0]) > 144)
                scouted = true;
    }
    check(g.closest(0, Pier, map.home[0]), "No proactive shipyard");
    check(scouted, "No offshore patrol");
    check(!g.players[0].brain.threat[int(ArmorClass::Naval)], "Phantom enemy fleet");
    World replay;
    check(g.journal.empty() && replay.restore(g.save()), "Naval replay failed");
    run(g, 1500);
    run(replay, 1500);
    check(g.hash() == replay.hash(), "Naval continuation diverged");
}

void decline() {
    auto m = Map::coast();
    m.bots[0] = 3;
    m.personalities[0] = int(Personality::Raider);
    // A legal dock fits in this inlet, but it goes nowhere.
    for (int c = 0; c < Cells; ++c)
        if (m.tile[c] == Water && (cx(c) < 7 || cx(c) > 14 || cy(c) < 3))
            m.tile[c] = Sand;
    World g(m, 0);
    check(g.canBuild(0, Pier, cell(10, 6)), "Invalid inlet fixture");
    run(g, 900);
    check(!g.closest(0, Pier, m.home[0]) && g.closest(0, Mill, m.home[0]), "Stranded dock");
}

uint64_t response(bool hidden, bool absent) {
    auto map = Map::coast();
    map.bots[0] = 3;
    World g(map, 0);
    if (!absent) {
        auto ship = g.find(g.create(1, Boat, cell(12, 5)));
        ship->disabled = 100;
        ship->hidden = hidden ? 100 : 0;
    }
    g.survey();
    run(g, 10);
    check(bool(g.players[0].brain.threat[int(ArmorClass::Naval)]) == !(hidden || absent),
          "Response bypassed fog");
    bool intercept = false;
    for (auto &[id, e] : g.units)
        if (!e.side && e.mode == Attack)
            intercept = true;
    check(intercept == !(hidden || absent), "No interception or leaked hidden target");
    return g.players[0].brain.hash();
}

void retreat() {
    auto map = Map::coast();
    map.bots[0] = 3;
    World g(map, 0);
    auto &boat = *g.find(g.create(0, Boat, cell(45, 6)));
    boat.hp = 120;
    g.survey();
    run(g, 10);
    check(boat.mode == Move && valid(boat.moveTo) &&
              dist2(boat.moveTo, map.home[0]) < dist2(boat.pos(), map.home[0]),
          "Damaged patrol did not retreat");
    check(boat.hp > 120, "Repair not used");
}

void combinedArms(int hp) {
    auto map = Map::coast();
    map.bots[0] = 3;
    World g(map, 0);
    auto &tank = *g.find(g.create(0, Tank, cell(24, 10)));
    auto &ship = *g.find(g.create(0, Boat, cell(24, 7)));
    auto &first = *g.find(g.create(1, Tank, cell(25, 10)));
    auto &second = *g.find(g.create(1, Tank, cell(26, 10)));
    // Let the commander make one decision before any shot can land.
    first.hp = hp;
    first.disabled = second.disabled = 100;
    tank.shooting = ship.shooting = 16;
    g.survey();
    run(g, 10);
    check(tank.mode == Attack && tank.focus == first.id, "No lead attack");
    check(ship.mode == Attack && ship.focus == (hp == 1 ? second.id : first.id),
          "Fleet failed to coordinate its volley with ground fire");
}

void expansionDefense(bool hidden) {
    auto map = Map::coast();
    map.bots[0] = 3;
    World g(map, 0);
    g.create(0, Depot, cell(23, 16));
    auto &tank = *g.find(g.create(0, Tank, cell(16, 15)));
    auto &enemy = *g.find(g.create(1, Tank, cell(27, 15)));
    enemy.hidden = hidden ? 100 : 0;
    enemy.shooting = 0;
    enemy.disabled = 100;
    g.survey();
    run(g, 10);
    check(g.visible(0, enemy) != hidden, "Invalid refinery raid fixture");
    if (hidden)
        check(!valid(tank.moveTo) && tank.mode != Attack, "Defense detected an unseen raider");
    else
        check(tank.mode == Attack && tank.focus == enemy.id, "Reserves ignored exposed refinery");
}

void patrol() {
    auto map = Map::coast();
    map.bots[0] = 3;
    World g(map, 0);
    auto &one = *g.find(g.create(0, Boat, cell(14, 6)));
    auto &two = *g.find(g.create(0, Boat, cell(16, 6)));
    g.survey();
    run(g, 10);
    check(valid(one.moveTo) && valid(two.moveTo) && dist2(one.moveTo, two.moveTo) >= 4,
          "Patrol ships assigned overlapping stations");
}

void startingOre() {
    auto reference = Map::arena(2, 0);
    for (int seed = 0; seed < 24; ++seed) {
        auto map = Map::arena(2, seed);
        for (int y = -6; y <= 5; ++y)
            for (int x = -8; x <= 6; ++x) {
                int left = map.offset(map.home[0], x, y), right = map.offset(map.home[1], x, y);
                check(map.tile[left] == reference.tile[left] && map.tile[right] == map.tile[left],
                      "Seed changed starting ore or blocked a bank's refinery access");
            }
        check(map.tile[cell(21, 21)] == Ore && map.tile[cell(21, 22)] == Ore,
              "Windbreak closed the crossing");
    }
}

void specialists(int fleet) {
    auto map = Map::coast();
    map.bots[0] = 3;
    map.crews[0] = fleet;
    map.personalities[0] = int(Personality::Raider);
    World g(map, 0);
    g.create(0, Pad, cell(12, 20));
    auto engineer = g.create(0, Tech, cell(11, 18));
    auto transport = g.create(0, fleet == Azure ? 146 : fleet == Ember ? 175 : 176, cell(12, 18));
    g.find(transport)->air = 0;
    auto target = g.create(1, Reactor, cell(21, 12));
    g.survey();
    run(g, 20);
    check(g.passengers(transport) == 1, "Transport failed to load engineer");
    run(g, 400);
    check(!g.find(engineer) && g.find(target) && g.find(target)->side == 0, "No airborne capture");
}
} // namespace

int main() {
    try {
        for (int fleet : {Azure, Ember, Veil}) {
            for (int mode : {0, 1})
                opening(fleet, mode);
            specialists(fleet);
        }
        startingOre();
        combinedArms(1);
        combinedArms(300);
        expansionDefense(false);
        expansionDefense(true);
        patrol();
        decline();
        retreat();
        check(response(true, false) == response(false, true), "Hidden ship affected decisions");
        response(false, false);
        std::cout << "Coastal scouting, interception, retreat, fog, airlift, capture and replay passed\n";
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
