#pragma once
#include "sim.hpp"
#include <stdexcept>

namespace tide {
// The simulation-only and graphical tests must start from exactly the same
// state. Split the forces evenly and reserve the initial units' locations.
inline World benchmarkWorld(bool attack) {
    World w(Map::coast(), 0);
    std::array<bool, Cells> occupied{};
    for (const auto &piece : w.units)
        occupied[piece.second.pos()] = true;
    for (int c = 0; c < Cells && w.units.size() < 1000; c++) {
        int side = cx(c) < Width / 2 ? 0 : 1;
        if (cy(c) > 16 && w.players[side].count < 500 && !occupied[c] && w.pass(Tank, c))
            w.create(side, c % 2 ? Scout : Tank, c);
    }
    if (w.units.size() != 1000)
        throw std::runtime_error("Benchmark map lacks space");
    w.survey();
    if (attack) {
        for (auto &[id, v] : w.units)
            if ((v.kind == Tank || v.kind == Scout) &&
                !w.command(v.side, {Sweep, id, cell(v.side ? 20 : 44, 15)}))
                throw std::runtime_error("Benchmark attack order failed");
    }
    return w;
}
} // namespace tide
