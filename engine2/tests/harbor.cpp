// Play the operation through ordinary journaled orders, including the enemy
// director. Neither side receives test-only money, hits, units or vision.
#include "harbor.hpp"
#include <iostream>
#include <stdexcept>

using namespace tide;
namespace {
void check(bool ok, const char *reason) {
    if (!ok)
        throw std::runtime_error(reason);
}

enum class Defense { Idle, Light, Combined };
struct Outcome {
    int result = -1, end = 0, battery = 0, delivery = 0;
    uint64_t hash = 0;
};

Outcome play(Defense strategy, bool resume = false) {
    World g(Harbor::map(), 0);
    Harbor mission;
    mission.identify(g);
    check(g.map.playable() && mission.active() && mission.gun && mission.land && mission.sea &&
              mission.boats[0] && mission.boats[1],
          "Mission placements are missing");
    const int land = g.closest(0, Mill, g.map.home[0]);
    const int sea = g.closest(0, Pier, g.map.home[0]);
    auto train = [&](int id, int kind) {
        check(g.command(0, {Train, id, 0, kind}), "Could not fund reinforcement");
    };
    if (strategy != Defense::Idle) {
        train(mission.refinery, Miner);
        train(mission.refinery, Miner);
        check(g.command(0, {Rally, land, cell(17, 15)}) && g.command(0, {Rally, sea, cell(16, 5)}),
              "Could not set rally");
        for (int i = 0; i < 3; ++i) {
            train(land, Tank);
            train(sea, Boat);
        }
    }
    Outcome out;
    while (mission.result < 0 && g.tick < Harbor::hold + 1) {
        g.step();
        mission.advance(g);
        if (!out.battery && mission.silenced(g))
            out.battery = g.tick;
        if (!out.delivery && mission.delivered)
            out.delivery = g.tick;
        if (mission.result >= 0)
            break;
        if (resume && (g.tick == Harbor::sail - Hz || g.tick == Harbor::sail + 30 * Hz)) {
            bool reached = mission.delivered;
            // Match the session loader. Recover original entity IDs from
            // the map, including the battery already lost in combat.
            World restored;
            check(restored.restore(g.save()) && restored.hash() == g.hash(), "Checkpoint did not restore");
            mission.identify(World(restored.start, 0));
            mission.delivered = reached;
            g = std::move(restored);
        }
        if (strategy == Defense::Idle || g.tick % Hz)
            continue;
        int seconds = g.tick / Hz;
        if (seconds % 55 == 0) {
            train(land, Tank);
            train(land, Tank);
            if (strategy == Defense::Combined)
                train(land, Heavy);
        }
        if (strategy == Defense::Combined && seconds % 80 == 0)
            train(sea, Boat);
        if (seconds % 60 == 45)
            for (const auto &[id, e] : g.units)
                if (e.side == 0 && e.kind == Boat && e.stats().damage)
                    g.command(0, {Sweep, id, cell(34, 4 + id % 2)});
    }
    out.result = mission.result;
    out.end = g.tick;
    out.hash = g.hash();
    return out;
}
} // namespace

int main() {
    try {
        auto idle = play(Defense::Idle);
        check(idle.result == 1 && idle.end < Harbor::sail, "Idle commander survived");
        for (auto strategy : {Defense::Light, Defense::Combined}) {
            auto run = play(strategy);
            check(run.battery > 0 && run.delivery > Harbor::sail && run.delivery < Harbor::hold,
                  "Combat or escorted convoy objective failed");
            if (strategy == Defense::Combined)
                check(run.result == 0 && run.end == Harbor::hold, "Combined defense failed");
            else
                check(run.result == 1 && run.end > run.delivery, "Delivery bypassed refinery defense");
            auto replay = play(strategy, true);
            check(run.result == replay.result && run.hash == replay.hash && run.end == replay.end &&
                      run.delivery == replay.delivery && run.battery == replay.battery,
                  "Mission diverged after checkpoint");
            std::cout << "Harbor result " << run.result << " tick " << run.end << " battery " << run.battery
                      << " delivered " << run.delivery << " idle defeat " << idle.end << '\n';
        }
    } catch (const std::exception &ex) {
        std::cerr << ex.what() << '\n';
        return 1;
    }
}
