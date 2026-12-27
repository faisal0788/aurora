#include "replay.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace tide;

static void check(bool ok, const char *reason) {
    if (!ok)
        throw std::runtime_error(reason);
}

static void routes(const World &g) {
    // Test actual passability with all the neutral buildings and bridge decks.
    auto &m = g.map;
    int first = m.offset(m.home[0], -1, 3);
    std::vector<int> open{first};
    std::array<bool, Cells> seen{};
    seen[first] = true;
    for (size_t i = 0; i < open.size(); ++i) {
        int c = open[i];
        for (int k : {cell(cx(c) + 1, cy(c)), cell(cx(c) - 1, cy(c)),
                      cell(cx(c), cy(c) - 1), cell(cx(c), cy(c) + 1)})
            if (valid(k) && !seen[k] && g.pass(Tank, k)) {
                seen[k] = true;
                open.push_back(k);
            }
    }
    for (int s = 0; s < m.count; ++s) {
        check(seen[m.offset(m.home[s], -1, 3)], "Unreachable start");
        int seam = m.offset(m.home[s], -3, -4);
        check(seen[seam] && m.amount[seam] == 3600, "Unreachable refinery seam");
    }
}
static void battle(int id, bool advanced) {
    auto m = Map::regional(id);
    m.advanced = m.beta = advanced;
    m.environment = {15, 10, 1, 2, advanced};
    check(m.playable() && m.count == regions[id].seats, "Unplayable region");
    auto text = m.encode();
    Map decoded;
    check(decoded.decode(text) && decoded.encode() == text, "Map format did not round-trip");
    check(!decoded.decode("TIDE7 2 0 99 1 1 12 0 0 2 0\n"), "Bad region accepted");
    World g(m, 1, advanced);
    routes(g);
    check(!g.locals.empty() && g.mobileLocals && !m.placements.empty(), "Empty region");
    auto state = g.hash();
    g.locals.front().hp--;
    check(state != g.hash(), "Local health excluded from hash");
    g.locals.front().hp++;
    int tank = g.closest(0, Tank, m.home[0]);
    int start = g.find(tank)->pos();
    bool hidden = false;
    std::array<int, 4> nearest{-1, -1, -1, -1};
    for (int i = 0; i < int(g.locals.size()); ++i) {
        const auto &a = g.locals[i];
        if (g.players[0].sight[a.pos()] != 2) {
            if (!hidden)
                check(!g.command(0, {AttackLocal, tank, a.pos(), i + 1}), "Hidden target accepted");
            hidden = true;
            continue;
        }
        int &best = nearest[a.tree() ? 0 : a.animal() ? 1 : a.vehicle() ? 2 : 3];
        if (best < 0 || dist2(start, a.pos()) < dist2(start, g.locals[best].pos()))
            best = i;
    }
    check(hidden && !g.command(0, {AttackLocal, tank, start, int(g.locals.size()) + 1}),
          "Missing or invalid fog check");
    check(!g.command(0, {AttackLocal, tank, start, 0}) && !g.command(1, {AttackLocal, tank, start, 1}),
          "Invalid attack accepted");
    check(nearest[0] >= 0 && nearest[2] >= 0 && (id == Calder || nearest[1] >= 0),
          "No nearby wildlife, trees or traffic");
    if (id == Calder)
        check(nearest[3] >= 0, "Missing city buildings");
    for (int index : nearest) {
        if (index < 0)
            continue;
        // No opposing AI orders during the reward check. A simultaneous
        // military kill would legitimately raise the side-wide counter.
        World attack(m, 0);
        auto &a = attack.locals[index];
        int pos = a.pos();
        check(attack.command(0, {AttackLocal, tank, pos, index + 1}), "Order rejected");
        check(attack.journal.back().order.verb == AttackLocal, "Journal lost attack type");
        int shot = 0;
        for (int t = 0; t < 600 && a.hp; ++t) {
            attack.step();
            for (auto &s : attack.shots)
                shot += s.target == -index - 1;
        }
        check(shot && !a.hp, "Weapon did not destroy target");
        check(attack.players[0].kills == 0 && !attack.find(tank)->rank, "Scenery farmed for rewards");
        check(!attack.command(0, {AttackLocal, tank, pos, index + 1}), "Attacked destroyed target");
        if (!a.vehicle() && !a.animal())
            check(attack.pass(Tank, pos), "Destroyed object still blocks movement");
        World playback;
        ReplayTape tape;
        check(tape.load(attack.save(), playback) && tape.advance(playback, attack.tick, attack.tick) &&
                  playback.hash() == attack.hash(), "Attack replay mismatch");
    }
    bool carMoved = false, wildlifeMoved = false;
    for (int n = 0; n < 600; ++n) {
        g.step();
        for (int i = 0; i < g.mobileLocals; ++i) {
            auto &a = g.locals[i];
            check(valid(a.pos()), "Civilian out of bounds");
            if (!a.hp)
                continue;
            int t = g.map.tile[a.pos()];
            check(a.vehicle() ? t == Road : t == Grass || t == Sand, "Civilian left its habitat");
            if (a.oldX != a.x || a.oldY != a.y) {
                carMoved |= a.vehicle();
                wildlifeMoved |= a.animal();
            }
        }
        for (auto &[key, e] : g.units)
            check(e.focus >= 0, "Automatic targeting of a local");
    }
    check(carMoved && (id == Calder || wildlifeMoved), "Static traffic or wildlife");
    World saved;
    check(saved.restore(g.save()) && g.hash() == saved.hash(), "Simulation diverged");
    std::cout << regions[id].name << "  " << (advanced ? "advanced" : "classic") << "  " << g.hash()
              << std::endl;
}
// Drivers under the WATCH15 rules: no pivots, no weaving, no collisions.
static void traffic(int id) {
    auto m = Map::regional(id);
    World g(m, 0, false, true);
    check(g.streets && g.save().find("WATCH15 ") == 0, "Streets rules not recorded");
    check(World(m, 0).save().find("WATCH13 ") == 0, "Older traffic lost its version");
    int cars = 0, moving = 0, total = 0, turns = 0, abouts = 0, cells = 0;
    static constexpr int east[]{1, 0, -1, 0}, south[]{0, 1, 0, -1};
    int overlaps = 0, stuck = 0;
    double sharpest = 0;
    std::map<int, std::array<int, 3>> before;
    std::map<int, int> parked;
    for (int n = 0; n < 2400; ++n) {
        g.step();
        for (int i = 0; i < g.mobileLocals; ++i) {
            auto &a = g.locals[i];
            if (!a.vehicle())
                continue;
            cars += !n;
            ++total;
            check(g.map.tile[a.pos()] == Road, "Car left the road");
            const int dx = a.x - a.oldX, dy = a.y - a.oldY;
            const bool still = !dx && !dy;
            moving += !still;
            check(dx * dx + dy * dy <= 30 * 30, "Car jumped");
            parked[i] = still ? parked[i] + 1 : 0;
            // Waiting behind a parked army is fine. Waiting on nothing is a deadlock.
            const int ahead = cell(cx(a.at) + east[a.out], cy(a.at) + south[a.out]);
            stuck += parked[i] == 400 && !g.busy[ahead];
            if (auto old = before.find(i); old != before.end()) {
                double angle = std::abs(std::remainder(std::atan2(a.dy, a.dx) -
                                                       std::atan2(old->second[1], old->second[0]), 2 * M_PI));
                sharpest = std::max(sharpest, angle);
                if (a.leg != old->second[2]) {
                    ++cells;
                    turns += a.in != a.out;
                    abouts += ((a.in + 2) & 3) == a.out;
                }
            }
            before[i] = {a.dx, a.dy, a.leg};
            for (int j = 0; j < i; ++j)
                if (auto &b = g.locals[j]; b.vehicle() && std::hypot(a.x - b.x, a.y - b.y) <= 80)
                    ++overlaps;
        }
    }
    std::cout << regions[id].name << "  " << cars << " cars, " << 100 * moving / std::max(1, total) << "% moving, "
              << cells << " cells, " << turns << " bends, " << abouts << " U-turns, sharpest "
              << sharpest * 180 / M_PI << " degrees a tick" << std::endl;
    check(!stuck, "Car stuck");
    check(!overlaps, "Cars overlap");
    check(sharpest < .75 && moving * 10 > total * 6 && turns * 3 < cells, "Traffic is erratic");
    World copy;
    check(copy.restore(g.save()) && copy.streets && copy.hash() == g.hash(), "Traffic replay mismatch");
}
int main() {
    World coast(Map::coast());
    check(coast.locals.empty() && !coast.command(0, {AttackLocal, 1, 0, 1}), "Legacy map changed");
    for (int i = 1; i < RegionCount; ++i)
        for (bool advanced : {false, true})
            battle(i, advanced);
    for (int i = 1; i < RegionCount; ++i)
        traffic(i);
}
