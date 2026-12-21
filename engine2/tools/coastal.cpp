// Matched opening experiment. Each fixture holds map, fleets, seats, styles
// and difficulty fixed. Only the raider's proactive opening is toggled.
// Print in schedule order so a diff of two runs is a determinism check.
#include "sim.hpp"
#include <atomic>
#include <iostream>
#include <sstream>
#include <thread>

using namespace tide;
namespace {
struct Fixture {
    int terrain, landing, level, raider, fleet, opponent, style, rival;
};

struct Log {
    int ore = 0, deposit = 0, expansion = 0, exposed = 0, counter = 0;
    int yard = 0, ship = 0, spotted = 0, intercept = 0, raid = 0, retreat = 0;
    int board = 0, drop = 0, capture = 0, income = -1, afloat = 0;
};

void first(int &stamp, int tick) {
    if (!stamp)
        stamp = tick;
}

std::string duel(Fixture f, int variant, int pair, bool advanced, bool beta, bool adaptive, int limit) {
    auto map = f.terrain == 0 ? Map::coast() : Map::arena(2, f.terrain - 1);
    map.landing = f.landing;
    map.advanced = advanced;
    map.beta = beta;
    map.bots[0] = map.bots[1] = f.level;
    int a = f.raider, d = 1 - a;
    map.crews[a] = f.fleet;
    map.crews[d] = f.opponent;
    map.personalities[a] = f.style;
    map.personalities[d] = f.rival;
    World g(map, 0, adaptive);
    auto &p = g.players[a];
    auto &other = g.players[d];
    if (!f.terrain)
        p.brain.opening = variant ? SeaOpening::Prefer : SeaOpening::Never;
    BattleStats stats{};
    g.metrics = &stats;
    Log l;
    int passenger = 0, second = 0;
    while (g.winner < 0 && g.tick < limit) {
        g.step();
        int t = g.tick;
        if (t == 90 * Hz)
            l.income = other.banked;
        if (p.banked)
            first(l.deposit, t);
        l.afloat = 0;
        int depots = 0;
        for (const auto &[id, e] : g.units) {
            auto target = g.find(e.focus);
            if (e.side == d) {
                if (e.mode == Attack && target && target->kind == Boat)
                    first(l.intercept, t);
                if (e.ready() && e.kind != Boat && e.stats().damage && e.reach() >= 7 &&
                    effectiveness(e.stats(), ArmorClass::Heavy) > 100 && e.release.tick >= 0)
                    first(l.counter, t);
                continue;
            }
            if (e.kind == Tech) {
                if (e.carrier) {
                    first(l.board, t);
                    passenger = e.id;
                } else if (e.id == passenger)
                    first(l.drop, t);
                if (e.captureTicks)
                    first(l.capture, t);
            }
            if (!e.ready())
                continue;
            if (e.kind == Miner && e.cargo)
                first(l.ore, t);
            if (e.kind == Pier)
                first(l.yard, t);
            if (e.kind == Boat) {
                ++l.afloat;
                first(l.ship, t);
                if (g.visible(d, e))
                    first(l.spotted, t);
                if (e.mode == Move)
                    first(l.retreat, t);
                if (e.mode == Attack && target && (target->kind == Miner || target->kind == Depot))
                    first(l.raid, t);
            }
            if (e.kind == Depot && ++depots == 2 && !second) {
                first(l.expansion, t);
                second = e.id;
            }
            if (id == second && e.hp < e.stats().hp)
                first(l.exposed, t);
        }
    }
    int damage = 0, ships = 0, support = 0;
    for (int i = 0; i < CardLimit; ++i) {
        if (spec[i].faction != p.faction)
            continue;
        if (spec[i].role == Boat) {
            damage += stats[i].damage;
            ships += stats[i].deployed;
        }
        if (!spec[i].site() && (spec[i].ability == Mend || spec[i].ability == Restore))
            support += stats[i].deployed;
    }
    std::ostringstream row;
    row << pair << ',' << variant << ',' << f.terrain << ',' << f.landing << ',' << f.level << ',' << a
        << ',' << f.style << ',' << f.rival << ',' << doctrines[f.fleet].name << ',' << doctrines[f.opponent].name << ','
        << (g.winner < 0 ? "timeout" : g.winner == Draw ? "draw" : g.winner == a ? "win" : "loss")
        << ',' << g.tick << ',' << l.ore << ',' << l.deposit << ',' << l.expansion << ',' << l.exposed
        << ',' << l.counter << ',' << l.yard << ',' << l.ship << ',' << l.spotted << ',' << l.intercept
        << ',' << l.raid << ',' << l.retreat << ',' << l.board << ',' << l.drop << ',' << l.capture
        << ',' << support << ',' << ships << ',' << l.afloat << ',' << damage << ',' << l.income << ','
        << p.banked << ',' << other.banked << ',' << g.hash() << '\n';
    return row.str();
}
} // namespace

int main(int argc, char **argv) {
    bool advanced = false, glasswater = false, styles = false;
    bool beta = false, adaptive = false;
    int limit = 480 * Hz;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--adaptive")
            adaptive = beta = advanced = true;
        else if (arg == "--beta")
            beta = advanced = true;
        else if (arg == "--advanced")
            advanced = true;
        else if (arg == "--glasswater")
            glasswater = true;
        else if (arg == "--all-styles")
            styles = true;
        else if (arg == "--smoke")
            limit = 180;
        else {
            std::cerr << "tide-coastal [--advanced | --beta | --adaptive] [--glasswater] [--all-styles] [--smoke]\n";
            return arg != "--help";
        }
    }
    std::vector<Fixture> jobs;
    // 72 matched Coast fixtures. Follow with the full Expedition
    // Crosswind duel schedule on each seed (3 pairings x 16 styles x
    // 3 levels x 2 orientations). Crosswind reports the left bank.
    for (int level : {1, 2, 3})
        for (int a : {0, 1, 2})
            for (int b : {0, 1, 2}) {
                if (a == b)
                    continue;
                for (int mode : {0, 1})
                    for (int mix = 0; mix < (styles ? 16 : 1); ++mix)
                        for (int side : {0, 1})
                            jobs.push_back({0, mode, level, side, a, b,
                                            styles ? mix / 4 : int(Personality::Raider),
                                            styles ? mix % 4 : int(Personality::Balanced)});
                if (glasswater)
                    continue;
                for (int map : {1, 2})
                    for (int style = 0; style < 4; ++style)
                        for (int rival = 0; rival < 4; ++rival)
                            jobs.push_back({map, 1, level, 0, a, b, style, rival});
            }
    std::atomic<size_t> next{0};
    std::vector<std::string> rows(jobs.size());
    std::vector<std::thread> pool;
    for (int i = 0; i < 8; ++i)
        pool.emplace_back([&] {
            for (;;) {
                size_t n = next++;
                if (n >= jobs.size())
                    return;
                rows[n] = duel(jobs[n], 0, int(n), advanced, beta, adaptive, limit);
                if (!jobs[n].terrain)
                    rows[n] += duel(jobs[n], 1, int(n), advanced, beta, adaptive, limit);
            }
        });
    for (auto &thread : pool)
        thread.join();
    std::cout << "pair,sea,terrain,expedition,level,seat,style,rivalStyle,raider,defender,result,ticks,firstOre,firstBank,"
                 "secondDepot,secondDepotHit,defenderArmorCounter,shipyard,ship,spotted,intercept,"
                 "economyTarget,withdraw,board,unload,captureProgress,support,ships,survivors,"
                 "navalDamage,defenderBank90s,raiderBank,defenderBank,hash\n";
    for (const auto &row : rows)
        std::cout << row;
}
