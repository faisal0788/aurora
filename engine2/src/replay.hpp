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
    bool load(const std::string &data, World &world) {
        auto final = std::make_unique<World>();
        if (!final->restore(data))
            return false;
        expected = final->hash();
        end = final->tick;
        difficulty = final->difficulty;
        map = final->start;
        timeline = std::move(final->journal);
        rewind(world);
        return true;
    }
    void rewind(World &world) const {
        world = World(map, difficulty);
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
