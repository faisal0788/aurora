#pragma once
#include "sim.hpp"
#include <stdexcept>

namespace tide {
// Drive a complete two-player Expedition match through the normal order
// path. No grants or special movement. The second seat defends its base.
inline std::vector<Order> expeditionOrders(const World &g, int side) {
    int home = g.map.home[side];
    if (auto rig = g.closest(side, Rig, home))
        return {{Deploy, rig}};
    if (side || !g.closest(side, Hub, home))
        return {};
    const auto &player = g.players[side];
    for (auto site : {std::pair<int, int>{Reactor, cell(14, 17)},
                      {Depot, cell(7, 13)},
                      {Camp, cell(15, 13)},
                      {Mill, cell(10, 10)},
                      {Pad, cell(18, 11)}}) {
        auto [kind, at] = site;
        if (g.closest(0, kind, home))
            continue;
        if (g.walls[at])
            return {};
        if (player.plan < 0)
            return {{Commission, 0, 0, kind}};
        if (player.finished())
            return {{Build, 0, at, kind}};
        return {};
    }
    int pad = g.closest(0, Pad, home);
    std::vector<Order> orders;
    if (g.find(pad)->queue.empty() && player.money >= spec[Jet].cost)
        orders.push_back({Train, pad, 0, Jet});
    int dest = g.map.home[1];
    if (g.tick < 1550)
        return orders;
    bool visible = player.sight[dest] == 2;
    if (visible) {
        if (!player.boost)
            orders.push_back({Boost});
        if (!player.salvo)
            orders.push_back({Salvo, 0, dest});
    }
    for (auto &[id, u] : g.units)
        if (!u.side && u.kind == Jet && u.mode != Attack) {
            if (visible)
                orders.push_back({Attack, id, 0, g.closest(1, Hub, dest)});
            else if (u.mode != Move)
                orders.push_back({Move, id, cell(50 + id % 3, 11 + id % 3)});
        }
    return orders;
}
// The simulation-only and graphical tests must start from exactly the same
// state. Split the forces evenly and reserve the initial units' locations.
inline World benchmarkWorld(bool attack) {
    World w(Map::coast(), 0);
    std::array<bool, Cells> occupied{};
    for (const auto &piece : w.units)
        occupied[piece.second.pos()] = true;
    for (int c = 0; c < Cells && w.units.size() < 1000; c++) {
        int side = cx(c) < Width / 2 ? 0 : 1;
        if (cy(c) > 16 && w.players[side].count < 500 && !occupied[c] && w.pass(Tank, c))
            w.create(side, c % 2 ? Scout : Tank, c);
    }
    if (w.units.size() != 1000)
        throw std::runtime_error("Benchmark map lacks space");
    w.survey();
    if (attack) {
        for (auto &[id, v] : w.units)
            if ((v.kind == Tank || v.kind == Scout) &&
                !w.command(v.side, {Sweep, id, cell(v.side ? 20 : 44, 15)}))
                throw std::runtime_error("Benchmark attack order failed");
    }
    return w;
}

// Fill four real rosters up to the existing per-player cap. The two coalitions
// converge through separate lanes. Each starting actor gets its own free cell.
inline World massBattle() {
    Map map = Map::arena(4, 94);
    for (int s = 0; s < 4; ++s) {
        map.bots[s] = 0;
        map.teams[s] = s / 2;
    }
    World w(map, 0);
    std::array<bool, Cells> occupied{};
    for (const auto &[id, e] : w.units)
        occupied[e.pos()] = true;
    for (int s = 0; s < 4; ++s) {
        bool right = cx(map.home[s]) >= Width / 2;
        bool lower = cy(map.home[s]) >= Height / 2;
        // Populate from the fronts back toward the coast, reserving any
        // overflow for aircraft rather than stacking ground units.
        for (int pass = 0; pass < 2 && w.players[s].count < SideLimit; ++pass) {
            for (int i = 0; i < Cells / 4 && w.players[s].count < SideLimit; ++i) {
                int x = i % (Width / 2), y = i / (Width / 2);
                int c = cell(right ? Width - 1 - x : x, lower ? Height / 2 + y : Height / 2 - 1 - y);
                int role = pass ? Jet : i % 7 == 0 ? Heavy : i % 3 == 0 ? Tank : Scout;
                if (occupied[c] || w.walls[c] || !w.pass(role, c))
                    continue;
                if (!w.create(s, role, c))
                    throw std::runtime_error("Missing stress-test unit");
                occupied[c] = true;
            }
        }
        if (w.players[s].count != SideLimit)
            throw std::runtime_error("Could not fill player roster");
    }
    w.survey();
    for (auto &[id, u] : w.units) {
        if (u.building() || u.kind == Miner)
            continue;
        int goal = cell(cx(u.pos()) < Width / 2 ? 15 : 48, u.side < 2 ? 28 : 15);
        if (!w.command(u.side, {Sweep, id, goal}))
            throw std::runtime_error("Stress-test attack order failed");
    }
    return w;
}
} // namespace tide
