#include "net.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace tide;

static int number(const std::string &text, int lo, int hi) {
    size_t end = 0;
    int n = std::stoi(text, &end);
    if (end != text.size() || n < lo || n > hi)
        throw std::invalid_argument("Value out of range: " + text);
    return n;
}
static int weatherPattern(const std::string &value) {
    static constexpr const char *names[] = {"clear", "changing", "rain", "storm", "fog", "dust"};
    for (int i = 0; i < int(std::size(names)); ++i)
        if (value == names[i])
            return i;
    if (value == "thunderstorm")
        return 3;
    throw std::invalid_argument("Unknown weather: " + value);
}
static void seats(const std::string &list, int *dest, int count, int max) {
    if (list.empty())
        return;
    std::istringstream in(list);
    std::string item;
    for (int k = 0; k < count; ++k) {
        if (!std::getline(in, item, ',') || item.empty())
            throw std::invalid_argument("Provide one index per seat");
        dest[k] = number(item, 0, max);
    }
    if (!in.eof())
        throw std::invalid_argument("Too many seat indices");
}
int main(int argc, char **argv) {
    try {
        int port = 48900, ticks = 0, players = 0, seed = 0, spectators = 0;
        std::string addr = "127.0.0.1", file, crews, teams, bots, styles;
        bool bay = false, expedition = false, lobby = false, matchmaking = false, advanced = false;
        bool beta = false;
        int pattern = -1, intensity = -1, hour = -1, cycle = -1;
        bool tactical = false, cosmetic = false;
        for (int i = 1; i < argc; i++) {
            std::string v = argv[i];
            if (v == "--help") {
                std::cout << "tideline-server [--bind IPv4] [--port 48900] [--map file.tide | --bay | "
                             "--players 2..8 [--seed N]] [--ticks count] [--expedition]\n"
                             "  --lobby           Ready check, 60s rejoin window and rematch vote\n"
                             "  --matchmaking     Start queued groups automatically on a reusable host\n"
                             "  --spectators N    Allow 0..8 read-only observers (implies --lobby)\n"
                             "  --advanced        Enable Advanced Warfare for every player\n"
                             "  --beta            Use Beta 1 Advanced Warfare rules\n"
                             "  --weather NAME    clear, changing, rain, storm, fog or dust\n"
                             "  --intensity N     Weather strength from 0 to 3\n"
                             "  --hour N          Starting hour from 0 to 23\n"
                             "  --cycle N         Minutes per day, 0 to 120 (0 holds time fixed)\n"
                             "  --tactical-weather  Apply sight and radar loss (Advanced Warfare only)\n"
                             "  --cosmetic-weather  Disable tactical weather on a saved map\n"
                             "  --crews 0,1       Azure 0, Ember 1, Veil 2\n"
                             "  --teams 0,1       Same team shares vision and victory (0..7)\n"
                             "  --bots 0,0        Human 0, Regular 1, Veteran 2, Expert 3, Beginner 4\n"
                             "  --styles 0,1      Balanced 0, Raider 1, Builder 2, Siege 3\n"
                             "Provide one index per seat. Human seats fill in connection order.\n";
                return 0;
            }
            if (v == "--lobby") {
                lobby = true;
                continue;
            }
            if (v == "--advanced" || v == "--beta") {
                advanced = true;
                beta |= v == "--beta";
                continue;
            }
            if (v == "--tactical-weather" || v == "--cosmetic-weather") {
                tactical |= v == "--tactical-weather";
                cosmetic |= v == "--cosmetic-weather";
                continue;
            }
            if (v == "--matchmaking") {
                matchmaking = true;
                continue;
            }
            if (v == "--bay") {
                bay = true;
                continue;
            }
            if (v == "--expedition") {
                expedition = true;
                continue;
            }
            if (i + 1 == argc || !*argv[i + 1])
                throw std::invalid_argument("Missing argument");
            std::string value = argv[++i];
            if (v == "--crews")
                crews = value;
            else if (v == "--weather")
                pattern = weatherPattern(value);
            else if (v == "--intensity")
                intensity = number(value, 0, 3);
            else if (v == "--hour")
                hour = number(value, 0, 23);
            else if (v == "--cycle")
                cycle = number(value, 0, 120);
            else if (v == "--spectators")
                spectators = number(value, 0, MaxPlayers);
            else if (v == "--port")
                port = number(value, 1, 65535);
            else if (v == "--bind")
                addr = value;
            else if (v == "--ticks")
                ticks = number(value, 0, 10000000);
            else if (v == "--seed")
                seed = number(value, 0, 2147483647);
            else if (v == "--players")
                players = number(value, 2, MaxPlayers);
            else if (v == "--map")
                file = value;
            else if (v == "--teams")
                teams = value;
            else if (v == "--bots")
                bots = value;
            else if (v == "--styles")
                styles = value;
            else
                throw std::invalid_argument("Unknown option: " + v);
        }
        if (bay + int(!file.empty()) + int(players > 0) > 1 || (seed && !players))
            throw std::invalid_argument("Choose one battlefield. --seed requires --players");
        Map map = players ? Map::arena(players, seed) : bay ? Map::breakwater() : Map::coast();
        if (!file.empty()) {
            std::ifstream f(file);
            std::ostringstream data;
            data << f.rdbuf();
            if (!map.decode(data.str()))
                throw std::runtime_error("Invalid map");
        }
        if (advanced)
            map.advanced = true;
        if (beta)
            map.beta = true;
        if (expedition)
            map.landing = 1;
        if (tactical && cosmetic)
            throw std::invalid_argument("Choose either tactical or cosmetic weather");
        if (tactical && !map.advanced)
            throw std::invalid_argument("Tactical weather requires Advanced Warfare");
        auto &env = map.environment;
        if (pattern >= 0)
            env.pattern = pattern;
        if (intensity >= 0)
            env.intensity = intensity;
        if (hour >= 0)
            env.startHour = hour;
        if (cycle >= 0)
            env.cycleMinutes = cycle;
        if (tactical || cosmetic)
            env.tactical = tactical;
        seats(crews, map.crews, map.count, FactionCount - 1);
        seats(teams, map.teams, map.count, MaxPlayers - 1);
        seats(bots, map.bots, map.count, Beginner);
        seats(styles, map.personalities, map.count, 3);
        return serve(addr, port, map, ticks, lobby, spectators, matchmaking);
    } catch (std::exception &e) {
        std::cerr << e.what() << std::endl;
        return 1;
    }
}
