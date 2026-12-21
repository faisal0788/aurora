#include "benchmark.hpp"
#include <iostream>
using namespace tide;
int main() {
    auto g = massBattle();
    if (g.units.size() != 2048)
        throw std::runtime_error("Expected 2048 entities");
    std::array<bool, Cells> occupied{};
    for (const auto &[id, u] : g.units) {
        if (occupied[u.pos()])
            throw std::runtime_error("Overlapping benchmark units");
        occupied[u.pos()] = true;
    }
    for (int i = 0; i < 300; ++i)
        g.step();
    if (g.tick != 300 || g.units.size() >= 2048 || g.units.empty())
        throw std::runtime_error("Large battle did not run");
    std::cout << "Tick " << g.tick << ", " << g.units.size() << " survivors, hash " << g.hash() << "\n";
}
