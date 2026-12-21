#include "sim.hpp"
#include <iostream>
#include <stdexcept>

using namespace tide;
namespace {
void check(bool ok, const char *reason) {
    if (!ok)
        throw std::runtime_error(reason);
}
void run(World &g, int end) {
    while (g.tick < end && g.winner < 0)
        g.step();
}
Map battle(Personality style = Personality::Balanced, int level = 3) {
    auto m = Map::coast();
    m.advanced = true;
    m.bots[0] = level;
    m.personalities[0] = int(style);
    return m;
}
void personalities() {
    struct Opening {
        int launch = 0, secondDepot = 0, pier = 0, lab = 0;
    };
    auto play = [](Personality style) {
        World g(battle(style), 0);
        Opening record;
        auto &b = g.players[0].brain;
        while (g.tick < 1400 && g.winner < 0) {
            g.step();
            if (!record.launch && b.launch) {
                record.launch = g.tick;
                check(b.scout && !b.contacts.empty(), "Launch without scouting the enemy");
            }
            int depots = 0;
            for (auto &[id, e] : g.units) {
                if (e.side || !e.ready())
                    continue;
                if (e.kind == Depot && ++depots == 2 && !record.secondDepot)
                    record.secondDepot = g.tick;
                if (e.kind == Lab && !record.lab)
                    record.lab = g.tick;
                if (e.kind == Pier && !record.pier)
                    record.pier = g.tick;
            }
        }
        check(record.launch && record.secondDepot, "Failed to attack or expand");
        return record;
    };
    auto combined = play(Personality::Balanced), raider = play(Personality::Raider);
    auto builder = play(Personality::Builder), siege = play(Personality::Siege);
    check(raider.pier && !combined.pier && raider.launch < combined.launch, "No early naval raid");
    check(builder.secondDepot < combined.secondDepot && builder.launch > combined.launch,
          "Builder did not prioritize expansion");
    check(siege.lab && siege.lab < combined.lab && siege.launch > combined.launch,
          "Siege did not prepare artillery research");
}

void mirroredStarts() {
    for (int level = 1; level <= 3; ++level) {
        auto m = battle(Personality::Balanced, level);
        m.bots[1] = level;
        m.crews[1] = m.crews[0];
        World g(m, 0);
        int end = level == 1 ? 32 : level == 2 ? 18 : 10;
        run(g, end - 1);
        check(!g.players[0].brain.scout && !g.players[1].brain.scout,
              "One bank got an early scouting order");
        run(g, end);
        check(g.players[0].brain.scout && g.players[1].brain.scout,
              "Paired commanders did not mobilize together");
        int sites[]{-1, -1};
        for (const auto &[id, unit] : g.units)
            if (unit.kind == Mill)
                sites[unit.side] = unit.pos();
        check(valid(sites[0]) && valid(sites[1]) && cy(sites[0]) == cy(sites[1]) &&
                  cx(sites[0]) + cx(sites[1]) == Width - 1,
              "Paired bases did not plan mirrored production exits");
    }
}

void replay() {
    auto m = Map::arena(4, 19);
    m.advanced = true;
    m.landing = 1;
    for (int s = 0; s < m.count; ++s) {
        m.bots[s] = 3;
        m.teams[s] = s / 2;
        m.personalities[s] = s;
    }
    World g(m, 0);
    run(g, 1300);
    for (int s = 0; s < m.count; ++s) {
        auto &p = g.players[s];
        check(p.banked && p.brain.built && p.brain.waves, "Commander failed to mobilize");
        check(!g.allied(s, p.brain.opponent), "Commander targeted a teammate");
    }
    World copy;
    check(g.journal.empty() && copy.restore(g.save()) && copy.hash() == g.hash(),
          "Bot commands leaked into replay or advanced plan lost");
    run(g, 1700);
    run(copy, 1700);
    check(g.hash() == copy.hash(), "Divergent commander orders after replay");
}
void maneuvers() {
    World g(battle(Personality::Raider), 0);
    for (int i = 0; i < 8; ++i)
        g.create(0, Tank, cell(13 + i, 15));
    g.create(0, Tank, cell(29, 19)); // Reports a dry path around the river.
    g.survey();
    g.tick = 590;
    run(g, 600);
    auto &b = g.players[0].brain;
    auto &op = b.operation;
    check(b.launch > g.tick && op.pullback < b.launch && op.bait && op.wing[0] &&
              valid(op.ambush) && valid(op.flank) && dist2(op.flank, op.ambush) > 16,
          "No staged feint or flank");
    auto bait = g.find(op.bait);
    auto lead = g.find(op.wing[0]);
    check(bait->mode == Move && dist2(bait->moveTo, g.map.home[1]) < dist2(op.ambush, g.map.home[1]),
          "Bait failed to advance beyond ambush");
    check(lead->mode == Sweep && dist2(lead->moveTo, op.flank) <= 9, "Wing ignored flank");
    int holding = 0;
    for (const auto &[id, e] : g.units)
        holding += e.side == 0 && e.stance == HoldFire;
    check(holding >= 3, "Ambush not holding fire");
    run(g, op.pullback);
    check(dist2(bait->pos(), op.ambush) <= 4 ||
              (bait->mode == Move && dist2(bait->moveTo, op.ambush) <= 9),
          "Bait did not withdraw");
    auto &v = *g.find(g.create(1, Tank, op.ambush + 2));
    v.disabled = 100;
    g.survey();
    int timeout = b.launch;
    run(g, g.tick + 10);
    check(b.column && b.launch < timeout && b.launch <= g.tick, "Ambush trap did not spring");
    for (const auto &[id, e] : g.units)
        check(e.side || e.stance != HoldFire, "Soldier left on hold fire after ambush");
}

void withdraw() {
    World g(battle(), 0);
    auto &u = *g.find(g.create(0, Tank, cell(27, 14)));
    auto &p = g.players[0];
    u.hp = 40;
    p.pulse = 20;
    p.brain.launch = 1;
    p.brain.column = u.id;
    p.brain.operation.front = g.map.home[1];
    p.brain.operation.strength = 15;
    g.survey();
    run(g, 10);
    check(!p.brain.launch && p.brain.regroup > g.tick, "Routed column did not regroup");
    check(p.brain.operation.recovering.count(u.id) && u.mode == Move &&
              dist2(u.moveTo, g.map.home[0]) < dist2(u.pos(), g.map.home[0]),
          "Damaged unit did not disengage");
    run(g, 20);
    check(u.hp > 40 && p.pulse, "No field repairs");
    u.hp = u.stats().hp;
    run(g, 30);
    check(!p.brain.operation.recovering.count(u.id), "Repaired armor failed to rejoin");
}

void combinedArms() {
    World g(battle(), 0);
    auto &tank = *g.find(g.create(0, Tank, cell(24, 10)));
    auto &ship = *g.find(g.create(0, Boat, cell(24, 7)));
    auto &jet = *g.find(g.create(0, Jet, cell(10, 15)));
    auto &target = *g.find(g.create(1, Tank, cell(26, 10)));
    tank.rank = 1;
    target.disabled = 100;
    auto &b = g.players[0].brain;
    b.operation.front = g.map.home[1];
    b.launch = b.waves = 1;
    g.survey();
    run(g, 10);
    for (auto unit : {&tank, &ship, &jet})
        check(unit->mode == Attack && unit->focus == target.id, "No joint strike");
    check(tank.veteranCooldown && tank.veteranTicks, "Veteran did not use ability under fire");
}

void counters() {
    auto response = [](int kind, bool hidden) {
        World g(battle(), 0);
        for (int i = 0; i < 4; ++i) {
            auto &u = *g.find(g.create(1, kind, cell(9 + i, 23)));
            u.disabled = 2 * Hz;
            u.hidden = hidden ? 2 * Hz : 0;
        }
        g.survey();
        run(g, 10);
        auto &p = g.players[0];
        const auto &queue = g.find(g.closest(0, Camp, g.map.home[0]))->queue;
        check(!queue.empty(), "Commander failed to produce a counter");
        return std::make_pair(p.brain.hash(), p.item(queue.front()).slot);
    };
    check(response(Jet, true) == response(Heavy, true), "Hidden contacts affected production");
    int air = response(Jet, false).second, heavy = response(Heavy, false).second;
    int foot = response(Scout, false).second;
    check(effectiveness(spec[air], ArmorClass::Air) > effectiveness(spec[heavy], ArmorClass::Air) &&
              effectiveness(spec[heavy], ArmorClass::Heavy) > effectiveness(spec[foot], ArmorClass::Heavy) &&
              effectiveness(spec[foot], ArmorClass::Infantry) > effectiveness(spec[heavy], ArmorClass::Infantry),
          "Commander ignored visible counter-composition");
}
} // namespace
int main() {
    try {
        mirroredStarts();
        personalities();
        maneuvers();
        combinedArms();
        withdraw();
        counters();
        replay();
        std::cout << "Advanced commanders passed\n";
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
