#include "replay.hpp"
#include <iostream>

using namespace tide;
static void check(bool ok) {
    if (!ok)
        throw std::runtime_error("Playback mismatch");
}
int main() {
    auto m = Map::coast();
    m.bots[1] = 1;
    World g(m, 0);
    int tank = g.closest(0, Tank, m.home[0]);
    check(g.command(0, {Move, tank, cell(12, 24)}));
    check(g.command(0, {Move, tank, cell(15, 23), AppendWaypoint}));
    std::vector<uint64_t> hashes;
    while (g.tick < 470) {
        if (g.tick == 113)
            check(g.command(0, {Stop, tank}));
        hashes.push_back(g.hash());
        g.step();
    }
    check(g.command(0, {Move, tank, cell(15, 22)}));
    hashes.push_back(g.hash());
    World player;
    ReplayTape tape;
    check(!tape.load("bad", player));
    check(tape.load(g.save(), player));
    for (int tick : {0, 470, 112, 113, 25, 392, 470}) {
        while (!tape.advance(player, tick, 30))
            check(player.hash() == hashes.at(player.tick));
        check(player.hash() == hashes.at(tick));
    }
    std::cout << "PASS backward and forward seeks, endpoints, AI and waypoints\n";
}
