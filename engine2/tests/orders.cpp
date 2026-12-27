#include "campaign.hpp"
#include <iostream>
#include <set>
#include <stdexcept>

using namespace tide;
static void check(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
static void crossing(int width, int target, bool pass, bool advanced = false) {
    auto map = Map::coast();
    map.advanced = map.beta = advanced;
    if (pass) {
        map.tile.fill(Grass);
        map.amount.fill(0);
        for (int y = 0; y < Height; ++y)
            if (y != 27 && y != 28)
                map.tile[cell(26, y)] = Rock;
    }
    World g(map, 0);
    std::vector<int> ids;
    for (int y = 20; y < 42 && int(ids.size()) < width * width; ++y)
        for (int x = 5; x < 5 + width && int(ids.size()) < width * width; ++x)
            if (g.pass(Tank, cell(x, y)))
                ids.push_back(g.create(0, Tank, cell(x, y)));
    g.survey();
    auto before = g.hash();
    auto orders = g.formation(0, ids, target);
    std::reverse(ids.begin(), ids.end());
    auto preview = g.formation(0, ids, target);
    check(g.hash() == before && orders.size() == ids.size() && preview.size() == orders.size(),
          "Planner changed simulation state or omitted reachable tanks");
    std::set<int> goals;
    for (size_t i = 0; i < orders.size(); ++i) {
        auto o = orders[i];
        check(preview[i].who == o.who && preview[i].at == o.at, "Preview changed with selection order");
        check(goals.insert(o.at).second && g.command(0, o), "Duplicate or rejected goal");
    }
    int ticks = 0;
    for (; ticks < 120 * Hz; ++ticks) {
        g.step();
        bool arrived = true;
        std::set<int> occupied;
        for (int id : ids) {
            auto e = g.find(id);
            check(e && occupied.insert(e->pos()).second && g.pass(Tank, e->pos()), "Collision");
            check(e->moveFailed < 0 && e->blocked < 5 * Hz, "Formation stalled");
            arrived &= !valid(e->moveTo);
        }
        if (arrived)
            break;
    }
    for (auto o : orders) {
        auto e = g.find(o.who);
        check(!valid(e->moveTo) && dist2(e->pos(), o.at) <= 4, "Missed goal");
    }
    std::cout << orders.size() << " distinct goals near " << cx(target) << "," << cy(target)
              << (pass ? " via narrows" : " on Glasswater") << " in " << (ticks + 1) / float(Hz) << "s\n";
}
// Exercise real map serialization and traffic on both sides of the quay.
// Move the opposing start inland so a ship cannot end the match before
// the second leg of the test.
static void convoy(int target, int ships, bool advanced = false) {
    auto m = Campaign::map(Campaign::HarborWatch);
    m.advanced = m.beta = advanced;
    for (auto it = m.placements.begin(); it != m.placements.end();)
        if (it->second.side)
            it = m.placements.erase(it);
        else
            ++it;
    m.home[1] = cell(52, 32);
    for (int y = 30; y <= 36; ++y)
        for (int x = 47; x <= 57; ++x) {
            m.tile[cell(x, y)] = Grass;
            m.amount[cell(x, y)] = 0;
        }
    int boats = 2;
    for (int x = 6; x <= 22 && boats < ships; ++x)
        for (int y = 1; y < 7 && boats < ships; ++y) {
            int c = cell(x, y);
            Placement p{boats % 2 ? 155 : 158, 0};
            if (m.canPlace(c, p)) {
                m.placements[c] = p;
                ++boats;
            }
        }
    for (int x = 6; x < 21; ++x)
        for (int y = 18; y < 22; ++y) {
            int c = cell(x, y);
            Placement p{fleetSlot(Azure, (x + y) % 3 == 0 ? Ranger : (x + y) % 2 ? Heavy : Tank), 0};
            if (m.canPlace(c, p))
                m.placements[c] = p;
        }
    for (int x = 10; x < 20; ++x)
        m.placements[cell(x, 9)] = {168, 0};
    check(boats == ships && m.playable(), "Invalid combined arms fixture");
    World g(m, 0), replay;
    std::vector<int> ids;
    for (auto &[id, e] : g.units)
        if (e.side == 0 && !e.building() && m.placements.count(e.pos()))
            ids.push_back(id);
    std::vector<Order> plan;
    for (bool append : {false, true}) {
        int goal = append ? cell(43, 8) : target;
        plan = g.formation(0, ids, goal, Move, append);
        check(plan.size() == ids.size(), "Mixed group lost a movement layer");
        std::vector<int> berths;
        int ferry = Cells;
        for (auto o : plan) {
            auto &e = *g.find(o.who);
            check(g.command(0, o), "Invalid group destination");
            if (e.kind == Boat) {
                for (int c : berths)
                    check(dist2(o.at, c) >= 4, "Overlapping ship berths");
                berths.push_back(o.at);
                if (e.stats().ability == Freight)
                    ferry = std::min(ferry, dist2(goal, o.at));
            }
        }
        if (goal == cell(31, 5))
            check(ferry == 0, "Escort took ferry berth");
        check(int(berths.size()) == ships, "Missing ships");
    }
    for (int tick = 0; tick < 2 * Hz; ++tick)
        g.step();
    check(g.save().find(advanced ? "WATCH11 " : "WATCH8 ") == 0 && replay.restore(g.save()) &&
              replay.hash() == g.hash(),
          "Convoy replay failed");
    bool arrived = false;
    while (g.tick < 90 * Hz && !arrived && g.winner < 0) {
        g.step();
        replay.step();
        arrived = true;
        std::set<int> occupied;
        for (int id : ids) {
            auto u = g.find(id);
            check(u && u->moveFailed < 0, "Lost a convoy order");
            check(u->kind == Jet || occupied.insert(u->pos()).second, "Convoy collision");
            arrived &= !valid(u->moveTo) && u->waypoints.empty();
        }
    }
    check(arrived && replay.hash() == g.hash(), "Convoy stalled or replay diverged");
    for (auto o : plan)
        check(dist2(g.find(o.who)->pos(), o.at) <= 4, "Missed landing");
    std::cout << ids.size() << " mixed units, " << boats << " boats via " << cx(target) << ","
              << cy(target) << " in " << g.tick / float(Hz) << "s\n";
}

static void waypoints() {
    World g(Map::coast(), 0), replay;
    int id = g.closest(0, Tank, g.map.home[0]);
    auto &unit = *g.find(id);
    int a = cell(10, 22), b = cell(15, 22);
    check(g.command(0, {Move, id, a}) && g.command(0, {Sweep, id, b, AppendWaypoint}), "Queue move");
    check(unit.moveTo == a && unit.waypoints.size() == 1, "Waypoint interrupted active move");
    check(replay.restore(g.save()) && replay.hash() == g.hash(), "Queued replay mismatch");
    replay.find(id)->waypoints.clear();
    check(replay.hash() != g.hash() && replay.restore(g.save()), "Waypoints missing from hash");
    bool second = false;
    for (int i = 0; i < 400; ++i) {
        g.step();
        replay.step();
        check(replay.hash() == g.hash(), "Replay diverged");
        if (unit.mode == Sweep && !second) {
            check(unit.pos() == a, "Skipped first waypoint");
            second = true;
        }
    }
    check(second && unit.pos() == b && unit.waypoints.empty(), "Did not complete waypoints");
    check(g.command(0, {Move, id, a}), "Restart route");
    for (int i = 0; i < WaypointLimit; ++i)
        check(g.command(0, {Move, id, b, AppendWaypoint}), "Premature waypoint limit");
    check(!g.command(0, {Move, id, b, AppendWaypoint}) && !g.command(0, {Move, id, a, 2}), "Queue bounds");
    check(g.command(0, {Stop, id}) && unit.waypoints.empty() && !valid(unit.moveTo), "Stop did not cancel");
}
static void obstruction() {
    auto map = Map::coast();
    for (int y = 0; y < Height; ++y)
        map.tile[cell(26, y)] = Rock;
    World g(map, 0);
    int id = g.create(0, Tank, cell(12, 26));
    int other = g.create(0, Tank, cell(32, 26));
    int goal = cell(17, 26);
    auto orders = g.formation(0, {id, other}, goal);
    check(orders.size() == 1 && orders.front().who == id && !g.command(0, {Move, other, goal}),
          "Disconnected destination accepted");
    check(g.command(0, orders.front()), "Reachable order rejected");
    for (int d : {-1, 1, -Width, Width})
        g.create(0, Tank, g.find(id)->pos() + d);
    for (int i = 0; i < 5 * Hz; ++i)
        g.step();
    auto e = g.find(id);
    check(e->moveFailed == g.tick && !valid(e->moveTo) && e->mode == Stop, "Missing stall feedback");
}
static void fog() {
    // A 3x3 site at the pass can change both a nearby footprint and the
    // reachability of an otherwise legal goal on the far bank.
    auto map = Map::coast();
    map.tile.fill(Grass);
    map.amount.fill(0);
    for (int y = 0; y < Height; ++y)
        if (y < 26 || y > 28)
            map.tile[cell(26, y)] = Rock;
    World open(map, 0);
    std::vector<int> ids;
    for (int i = 0; i < 9; ++i)
        ids.push_back(open.create(0, Tank, cell(8 + i % 3, 26 + i / 3)));
    open.survey();
    int gap = cell(26, 27), beyond = cell(32, 27);
    open.players[0].sight[beyond] = 2;
    World hidden = open;
    int site = hidden.create(1, Camp, gap);
    check(site && !hidden.visible(0, *hidden.find(site)), "Test site must be hidden");
    for (int memory : {0, 1}) {
        open.players[0].sight[gap] = hidden.players[0].sight[gap] = memory;
        for (int goal : {gap, gap - 2, beyond})
            for (bool append : {false, true}) {
                auto reference = open.formation(0, ids, goal, Move, append);
                auto plan = hidden.formation(0, ids, goal, Move, append);
                check(!reference.empty() && plan.size() == reference.size(), "Fog leaked blocked route");
                for (size_t i = 0; i < reference.size(); ++i)
                    check(plan[i].at == reference[i].at && plan[i].who == reference[i].who,
                          "Fog leaked site footprint");
            }
    }
    check(!hidden.command(0, {Move, ids.front(), beyond}), "Hidden wall lost collision");
    hidden.players[0].sight[gap] = 2;
    check(hidden.formation(0, ids, beyond).empty(), "Visible site ignored at the pass");
    for (auto order : hidden.formation(0, ids, gap))
        check(hidden.pass(Tank, order.at), "Visible building footprint not respected");
    open.create(0, Camp, gap);
    check(open.formation(0, ids, beyond).empty(), "Friendly site ignored at the pass");
}
int main() {
    for (int width : {4, 6, 8}) {
        crossing(width, cell(43, 28), false);
        crossing(width, cell(45, 35), false);
        crossing(width, cell(42, 22), false);
        crossing(width, cell(43, 28), true);
    }
    convoy(cell(31, 5), 24);
    for (bool advanced : {false, true}) {
        std::cout << (advanced ? "Advanced Warfare" : "Classic") << " movement and convoy checks\n";
        crossing(10, cell(43, 28), true, advanced);
        convoy(cell(31, 5), 64, advanced);
        convoy(cell(32, 10), 64, advanced);
    }
    waypoints();
    obstruction();
    fog();
}
