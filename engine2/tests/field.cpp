// Exercise odd-size free-for-alls and mixed-fleet alliances across fresh
// terrain. An unresolved game is recorded, never awarded on resources.
#include "sim.hpp"
#include <atomic>
#include <iostream>
#include <sstream>
#include <thread>
using namespace tide;
int main() {
    constexpr int cases = 144;
    std::array<std::string, cases> logs;
    std::atomic<int> next{0};
    std::atomic<bool> mismatch{false};
    auto work = [&] {
        for (;;) {
            int i = next++;
            if (i >= cases)
                break;
            int count = 3 + i % 6, seed = 250 + i / 12;
            Map m = Map::arena(count, seed);
            m.landing = (i / 6) % 2;
            for (int s = 0; s < count; ++s) {
                m.bots[s] = 1 + ((i / 12 + s) % 3);
                m.crews[s] = (i / 12 + s) % 3;
                m.personalities[s] = (i / 12 + s) % 4;
                if (count % 2 == 0)
                    m.teams[s] = s / (count / 2);
            }
            World g(m, 0);
            while (g.winner < 0 && g.tick < 9600) {
                g.step();
                if (g.tick == 800) {
                    World check;
                    if (!check.restore(g.save()) || check.hash() != g.hash())
                        mismatch.store(true);
                }
            }
            std::ostringstream out;
            out << count << ',' << (count % 2 ? "free-for-all" : "mixed teams") << ',' << seed << ','
                << m.landing << ',' << g.tick << ',' << g.winner << ',' << g.hash() << '\n';
            logs[i] = out.str();
        }
    };
    std::vector<std::thread> jobs;
    for (int i = 0; i < 10; ++i)
        jobs.emplace_back(work);
    for (auto &job : jobs)
        job.join();
    if (mismatch) {
        std::cerr << "Replay diverged in the mixed-roster suite\n";
        return 1;
    }
    std::cout << "seats,format,seed,expedition,ticks,winner,checksum\n";
    for (auto &log : logs)
        std::cout << log;
}
