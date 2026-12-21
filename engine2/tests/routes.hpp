#pragma once
#include "campaign.hpp"
#include <iostream>
#include <stdexcept>

namespace tide {
// Shared by the headless and client playthroughs. Call before World::step,
// including tick zero. Commands are timed in whole simulation seconds.
inline void campaignOrders(World &g, const Campaign &campaign) {
    if (g.tick % Hz || campaign.result >= 0)
        return;
    const int s = g.tick / Hz;
    auto owned = [&](int kind) { return g.closest(0, kind, g.map.home[0]); };
    auto order = [&](Order o) {
        if (!g.command(0, o)) {
            std::cerr << campaign.chapter << " at " << s << "s rejected " << o.verb << " " << o.who << " "
                      << o.at << " " << o.arg << "\n";
            throw std::runtime_error("Commander order rejected");
        }
    };
    auto train = [&](int producer, int type, int n = 1) {
        while (n-- > 0)
            order({Train, owned(producer), 0, type});
    };
    auto rally = [&](int producer, int x, int y) { order({Rally, owned(producer), cell(x, y)}); };
    auto advance = [&](int x, int y, int kind = -1) {
        std::vector<int> group;
        for (const auto &[id, e] : g.units)
            if (e.side == 0 && e.ready() && !e.building() && e.stats().damage &&
                (kind < 0 ? e.kind != Boat && e.kind != Jet : e.kind == kind))
                group.push_back(id);
        auto orders = g.formation(0, group, cell(x, y), Sweep);
        if (orders.empty())
            throw std::runtime_error("Formation cannot reach the objective");
        for (auto o : orders)
            order(o);
    };
    switch (campaign.chapter) {
    case Campaign::tutorial:
        if (s == 5)
            order({Deploy, owned(Rig)});
        if (s == 12)
            order({Commission, 0, 0, Reactor});
        if (s == 20)
            order({Build, 0, cell(14, 17), Reactor});
        if (s == 29)
            order({Commission, 0, 0, Depot});
        if (s == 40)
            order({Build, 0, cell(6, 18), Depot});
        if (s == 70)
            advance(26, 22);
        break;
    case Campaign::watch:
        if (s == 0) {
            train(Depot, Miner, 2);
            rally(Mill, 17, 15);
            rally(Pier, 16, 5);
            train(Mill, Tank, 3);
            train(Pier, Boat, 3);
        }
        if (s && s % 55 == 0) {
            train(Mill, Tank, 2);
            train(Mill, Heavy);
        }
        if (s && s % 80 == 0)
            train(Pier, Boat);
        if (s % 60 == 45)
            for (const auto &[id, e] : g.units)
                if (e.side == 0 && e.kind == Boat && e.stats().damage)
                    order({Sweep, id, cell(34, 4 + id % 2)});
        break;
    case Campaign::kiln:
        if (s == 5) {
            train(Depot, Miner);
            rally(Mill, 22, 19);
            train(Mill, Tank, 3);
            train(Mill, 99);
        }
        if (s == 29) {
            order({Build, 0, cell(23, 20), Gun});
            order({Build, 0, cell(23, 22), Gun});
        }
        if (s == 40)
            advance(32, 10);
        if (s == 47) {
            rally(Mill, 22, 22);
            train(Mill, Tank, 4);
            train(Mill, 99);
        }
        if (s == 95)
            advance(32, 33);
        break;
    case Campaign::echo:
        if (s == 6) {
            train(Depot, Miner);
            order({Move, owned(Tech), cell(23, 14)});
        }
        if (s == 20)
            order({Capture, owned(Tech), 0, g.walls[cell(27, 13)]});
        if (s == 25 || s == 70 || s == 120 || s == 180 || s == 240) {
            rally(Mill, 33, 18);
            train(Mill, Tank, 3);
            train(Mill, Heavy);
        }
        if (s == 28)
            advance(33, 18);
        break;
    case Campaign::dawn:
        if (s == 4) {
            train(Depot, Miner, 2);
            rally(Mill, 20, 31);
            train(Mill, Tank, 4);
            rally(Pad, 42, 29);
            train(Pad, 168);
        }
        if (s == 36)
            advance(14, 19);
        if (s == 42) {
            rally(Mill, 39, 30);
            train(Mill, Tank, 4);
            train(Pad, 168, 2);
        }
        if (s == 85) {
            advance(49, 19);
            advance(49, 14, Jet);
        }
        break;
    }
}
} // namespace tide
