// Deterministic AI league. Workers run separate, real games. Results are
// reduced in schedule order, never in wall-clock completion order.
#include "sim.hpp"
#include <atomic>
#include <fstream>
#include <iostream>
#include <thread>
#include <stdexcept>

using namespace tide;
namespace {
struct Fixture {
    int seats, terrain, landing, level, a, b, left, right;
};
struct Result {
    BattleStats stats{};
    int winner = -1, ticks = 0, bank[2]{};
    uint64_t checksum = 0;
};

void play(const Fixture &f, Result &out, int limit, bool advanced, bool beta, bool adaptive) {
    auto map = f.terrain == 0   ? Map::coast()
               : f.terrain == 1 ? Map::breakwater()
                                : Map::arena(f.seats, f.terrain - 2);
    map.landing = f.landing;
    map.advanced = advanced;
    map.beta = beta;
    for (int i = 0; i < f.seats; ++i) {
        int team = i * 2 / f.seats;
        map.teams[i] = team;
        map.crews[i] = team ? f.b : f.a;
        map.bots[i] = f.level;
        map.personalities[i] = ((team ? f.right : f.left) + i % (f.seats / 2)) % 4;
    }
    World world(map, 0, adaptive);
    world.metrics = &out.stats;
    for (auto &[id, unit] : world.units)
        ++out.stats[unit.skin].deployed;
    while (world.winner < 0 && world.tick < limit)
        world.step();
    for (int i = 0; i < f.seats; ++i)
        out.bank[map.teams[i]] += world.players[i].banked;
    out.winner = world.winner == Draw ? 2 : world.winner < 0 ? -1 : map.teams[world.winner];
    out.ticks = world.tick;
    out.checksum = world.hash();
}

std::vector<Fixture> schedule(bool quick, bool smoke, bool validation, bool teams) {
    std::vector<Fixture> jobs;
    for (int seats : {2, 4, 6, 8})
        for (int terrain = seats == 2 ? 0 : 2; terrain < 4; ++terrain)
            for (int landing : {0, 1})
                for (int a = 0; a < 3; ++a)
                    for (int b = a + 1; b < 3; ++b)
                        for (int level = 1; level <= 3; ++level)
                            for (int mix = 0; mix < (!quick && (seats == 2 || teams) ? 16 : 1); ++mix) {
                                if (teams && seats == 2)
                                    continue;
                                if (smoke && (a || b != 1 || terrain != 2 || level != 1 || landing))
                                    continue;
                                if (seats > 2 && quick && !smoke && (level != 2 || terrain != 2))
                                    continue;
                                int left = mix / 4, right = mix % 4;
                                if ((seats > 2 && !teams) || quick) {
                                    left = (terrain + a + level) % 4;
                                    right = (b + landing + level) % 4;
                                }
                                int map = validation ? terrain + 102 : terrain;
                                jobs.push_back({seats, map, landing, level, a, b, left, right});
                                jobs.push_back({seats, map, landing, level, b, a, right, left});
                            }
    return jobs;
}

// Separate terrain and fleet effects from asymmetric personality pairings.
// Keep both commanders on the same strategy and reverse the banks.
std::vector<Fixture> crosswind(int start, int count) {
    std::vector<Fixture> jobs;
    for (int seed = start; seed < start + count; ++seed)
        for (int landing : {0, 1})
            for (int a = 0; a < FactionCount; ++a)
                for (int b = a + 1; b < FactionCount; ++b)
                    for (int level = 1; level <= 3; ++level)
                        for (int style = 0; style < int(std::size(personalityNames)); ++style) {
                            jobs.push_back({2, seed + 2, landing, level, a, b, style, style});
                            jobs.push_back({2, seed + 2, landing, level, b, a, style, style});
                        }
    return jobs;
}
} // namespace

int main(int argc, char **argv) {
    try {
        bool quick = false, smoke = false, validation = false, teams = false, advanced = false;
        bool beta = false, adaptive = false;
        int threads = std::clamp(int(std::thread::hardware_concurrency()), 1, 16);
        int limit = 9600;
        int start = 0, count = 0;
        std::string prefix = "league";
        for (int i = 1; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg == "--smoke") {
                smoke = quick = true;
                limit = 180;
            } else if (arg == "--quick")
                quick = true;
            else if (arg == "--validation")
                validation = true;
            else if (arg == "--teams")
                teams = true;
            else if (arg == "--adaptive")
                adaptive = beta = advanced = true;
            else if (arg == "--beta")
                beta = advanced = true;
            else if (arg == "--advanced")
                advanced = true;
            else if (arg == "--crosswind") {
                if (i + 2 >= argc)
                    throw std::invalid_argument("Expected a starting seed and count");
                start = std::stoi(argv[++i]);
                count = std::stoi(argv[++i]);
                if (start < 0 || count < 1 || count > 64 || start > 2147483645 - count)
                    throw std::invalid_argument("Invalid starting seed or count (1-64)");
            } else if (arg == "--help") {
                std::cout << "tide-balance [--quick | --smoke] [--advanced | --beta | --adaptive] [--validation] [--teams] "
                             "[--crosswind FIRST COUNT] [--threads N] "
                             "[--ticks N] [--out PREFIX]\n";
                return 0;
            } else if (i + 1 == argc)
                throw std::invalid_argument("Missing argument");
            else if (arg == "--out")
                prefix = argv[++i];
            else if (arg == "--ticks")
                limit = std::stoi(argv[++i]);
            else if (arg == "--threads")
                threads = std::stoi(argv[++i]);
            else
                throw std::invalid_argument("Unknown option");
        }
        if (threads < 1 || threads > 128 || limit < 1 || limit > 360000)
            throw std::invalid_argument("Invalid thread count or tick limit");
        if (count && (quick || validation || teams))
            throw std::invalid_argument("Crosswind uses its own paired duel schedule");
        auto jobs = count ? crosswind(start, count) : schedule(quick, smoke, validation, teams);
        std::vector<Result> scores(jobs.size());
        std::atomic<size_t> next{0}, completed{0};
        std::vector<std::thread> workers;
        for (int i = 0; i < std::min(threads, int(jobs.size())); ++i)
            workers.emplace_back([&] {
                while (true) {
                    size_t n = next++;
                    if (n >= jobs.size())
                        break;
                    play(jobs[n], scores[n], limit, advanced, beta, adaptive);
                    if (++completed % 100 == 0)
                        std::cerr << completed.load() << "/" << jobs.size() << " completed\n";
                }
            });
        for (auto &w : workers)
            w.join();
        std::ofstream csv(prefix + "-matches.csv"), units(prefix + "-units.csv");
        csv << "pair,seats,terrain,landing,level,first,second,styleA,styleB,outcome,ticks,bankA,bankB,"
               "checksum\n";
        units << "slot,fleet,name,deployed,kills,hpRemoved,creditsRemoved,deploymentValue\n";
        std::array<int64_t, CardLimit> deployed{}, kills{}, damage{}, credits{};
        int wins[3]{}, losses[3]{}, timeout = 0, ties = 0;
        for (size_t i = 0; i < jobs.size(); ++i) {
            auto &f = jobs[i];
            auto &r = scores[i];
            if (r.winner < 0)
                ++timeout;
            else if (r.winner == 2)
                ++ties;
            else if (f.seats == 2 || teams) {
                wins[r.winner ? f.b : f.a]++;
                losses[r.winner ? f.a : f.b]++;
            }
            csv << i / 2 << ',' << f.seats << ',' << f.terrain << ',' << f.landing << ',' << f.level << ','
                << doctrines[f.a].name << ',' << doctrines[f.b].name << ',' << personalityNames[f.left] << ','
                << personalityNames[f.right] << ','
                << (r.winner < 0    ? "timeout"
                    : r.winner == 2 ? "draw"
                                    : doctrines[r.winner ? f.b : f.a].name)
                << ',' << r.ticks << ',' << r.bank[0] << ',' << r.bank[1] << ',' << r.checksum << '\n';
            if (f.seats != 2 && !teams)
                continue;
            for (int k = 0; k < CardLimit; ++k) {
                auto &u = r.stats[k];
                deployed[k] += u.deployed;
                kills[k] += u.kills;
                damage[k] += u.damage;
                credits[k] += u.value;
            }
        }
        for (int k = 0; k < CardLimit; ++k)
            if (spec[k].slot == k && spec[k].faction >= 0) {
                auto &d = spec[k];
                units << k << ',' << doctrines[d.faction].name << ",\"" << d.name << "\"," << deployed[k]
                      << ',' << kills[k] << ',' << damage[k] << ',' << credits[k] << ','
                      << deployed[k] * d.cost << '\n';
            }
        if (!csv.flush() || !units.flush())
            throw std::runtime_error("Cannot write league CSV files");
        std::cout << jobs.size() << " games, " << timeout << " timeouts and " << ties << " draws.\n";
        for (int i = 0; i < 3; i++)
            std::cout << doctrines[i].name << (teams ? " team wins " : " duel wins ") << wins[i] << " losses "
                      << losses[i] << '\n';
    } catch (std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
