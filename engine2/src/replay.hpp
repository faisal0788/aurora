#pragma once
#include "sim.hpp"
#include <stdexcept>
#include <memory>
#include <algorithm>

namespace tide {
// Playback only consumes previously accepted orders. The world restores and verifies the
// terminal hash before a recording can enter the browser's playback mode.
class ReplayTape {
    Map map;
    int difficulty = 0;
    bool adaptiveAI = false, streets = false;
    uint64_t expected = 0;
    std::vector<Entry> timeline;

    void orders(World &world) const {
        while (world.journal.size() < timeline.size()) {
            auto &entry = timeline[world.journal.size()];
            if (entry.tick != world.tick)
                break;
            if (!world.command(entry.side, entry.order))
                throw std::runtime_error("Recording contains a rejected order");
        }
        if (world.tick == end && world.hash() != expected)
            throw std::runtime_error("Playback state differs from recording");
    }

  public:
    int end = 0;
    // Search by tick rather than entry index so mass orders are a single stop.
    int adjacentOrder(int tick, int direction) const {
        auto it = std::lower_bound(timeline.begin(), timeline.end(), tick + (direction > 0),
                                   [](const Entry &e, int t) { return e.tick < t; });
        if (direction > 0)
            return it == timeline.end() ? end : it->tick;
        return it == timeline.begin() ? 0 : std::prev(it)->tick;
    }
    bool load(const std::string &data, World &world) {
        auto final = std::make_unique<World>();
        if (!final->restore(data))
            return false;
        expected = final->hash();
        end = final->tick;
        difficulty = final->difficulty;
        adaptiveAI = final->adaptiveAI;
        streets = final->streets;
        map = final->start;
        timeline = std::move(final->journal);
        rewind(world);
        return true;
    }
    void rewind(World &world) const {
        world = World(map, difficulty, adaptiveAI, streets);
        orders(world);
    }
    bool advance(World &world, int target, int budget) const {
        target = std::clamp(target, 0, end);
        if (target < world.tick)
            rewind(world);
        while (world.tick < target && budget-- > 0) {
            if (world.winner >= 0)
                throw std::runtime_error("Recording ended early");
            world.step();
            orders(world);
        }
        return world.tick == target;
    }
};
} // namespace tide
