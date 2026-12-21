// Report observations from explicitly supplied, verified Glasswater recordings.
// The controller type is a seat setting, never evidence of human participation.
#include "replay.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <set>

using namespace tide;
namespace fs = std::filesystem;

struct Opening {
    int yard = -1, vessel = -1, contact = -1, order = -1, loss = -1, orders = 0;
    std::set<int> depots;
};
static void first(int &field, int tick) {
    if (field < 0)
        field = tick;
}
static bool report(const fs::path &path, int number) {
    std::error_code ec;
    if (!fs::is_regular_file(path, ec) || fs::file_size(path, ec) > 8000000 || ec)
        return false;
    std::ifstream file(path, std::ios::binary);
    std::string header, version;
    int side, end;
    if (!std::getline(file, header) || !(std::istringstream(header) >> version >> side >> end) ||
        (version != "RECORD9" && version != "RECORD8"))
        return false;
    std::string data{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    ReplayTape tape;
    auto current = std::make_unique<World>();
    auto &g = *current;
    if (!tape.load(data, g) || end != tape.end || !g.active(side) || g.map.advanced != (version == "RECORD9"))
        return false;
    auto m = Map::coast();
    if (g.map.count != 2 || !g.start.placements.empty() || g.start.tile != m.tile ||
        g.start.amount != m.amount || g.start.home[0] != m.home[0] || g.start.home[1] != m.home[1] ||
        g.allied(0, 1))
        return false;
    Opening seats[2];
    size_t commands = 0;
    do {
        for (auto &[id, e] : g.units) {
            auto &a = seats[e.side];
            if (e.kind == Depot)
                a.depots.insert(id);
            if (e.kind == Pier && e.ready())
                first(a.yard, g.tick);
            if (e.kind == Boat && e.ready()) {
                first(a.vessel, g.tick);
                if (g.visible(1 - e.side, e))
                    first(seats[1 - e.side].contact, g.tick);
            }
        }
        for (int s = 0; s < 2; ++s)
            if (seats[s].loss < 0)
                for (auto id : seats[s].depots) {
                    auto u = g.find(id);
                    if (!u || u->side != s) {
                        seats[s].loss = g.tick;
                        break;
                    }
                }
        while (commands < g.journal.size()) {
            auto &a = seats[g.journal[commands++].side];
            ++a.orders;
            if (a.contact >= 0 && g.tick > a.contact)
                first(a.order, g.tick);
        }
        if (g.tick == end)
            break;
        if (!tape.advance(g, g.tick + 1, 1))
            return false;
    } while (true);
    for (int s = 0; s < 2; ++s) {
        auto &a = seats[s];
        std::cout << number << ',' << g.hash() << ',' << (g.map.beta ? "beta" : g.map.advanced ? "advanced" : "classic") << ','
                  << (g.map.landing ? "expedition" : "rapid") << ',' << (s ? "east" : "west") << ','
                  << doctrines[g.players[s].faction].name << ',' << (g.botLevel(s) ? "bot" : "nonbot") << ','
                  << a.orders << ',' << a.yard << ',' << a.vessel << ',' << a.contact << ',' << a.order << ','
                  << a.loss << ',' << g.tick << ','
                  << (g.winner < 0       ? "incomplete"
                      : g.winner == Draw ? "draw"
                      : g.won(s)         ? "win"
                                         : "loss")
                  << ',' << g.start.environment.tactical << ',' << g.start.environment.pattern
                  << ',' << g.start.environment.intensity << ',' << g.start.environment.startHour
                  << ',' << g.start.environment.cycleMinutes << '\n';
    }
    return true;
}
int main(int argc, char **argv) {
    if (argc < 2) {
        std::cerr << "Usage: tide-field-report MATCH.watch9 [MATCH.watch8 ...]\n";
        return 2;
    }
    std::cout << "input,hash,rules,start,bank,fleet,seat,orders,yard_tick,first_vessel_tick,first_visible_"
                 "ship_tick,next_order_tick,first_depot_removed_tick,end_tick,outcome,tactical_weather,"
                 "weather_pattern,intensity,start_hour,cycle_minutes\n";
    int code = 0;
    for (int i = 1; i < argc; ++i)
        if (!report(fs::u8path(argv[i]), i)) {
            std::cerr << "Input " << i << " is not a verified Glasswater duel\n";
            code = 1;
        }
    return code;
}
