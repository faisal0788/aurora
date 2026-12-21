#include "net.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>
using namespace tide;

// A real TCP seat. Send patrol orders while the authoritative clock runs.
// Network timing can move an order to the next tick. Verify accepted orders
// against the server and every replay instead of assuming a scripted hash.
int main(int argc, char **argv) {
    try {
        if (argc != 4 || std::string(argv[1]) != "--connect")
            throw std::runtime_error("Use tests/soak.py");
        World g;
        Client peer;
        int ticks = std::stoi(argv[3]), next = 0;
        peer.join("127.0.0.1", std::stoi(argv[2]));
        auto end = std::chrono::steady_clock::now() + std::chrono::seconds(45 + ticks / Hz);
        while (std::chrono::steady_clock::now() < end) {
            peer.poll(g);
            if (peer.started && g.tick == ticks) {
                World copy;
                if (!g.map.beta || !g.map.environment.tactical || !copy.restore(g.save()) ||
                    copy.hash() != g.hash() || int(g.journal.size()) < ticks * g.map.count / (Hz * 2))
                    throw std::runtime_error("Soak replay or order coverage failed");
                std::cout << "FINAL " << g.tick << " " << g.hash() << " " << g.journal.size() << std::endl;
                return 0;
            }
            if (peer.started && g.tick >= next && g.tick + 4 < ticks) {
                int home = g.map.home[peer.side];
                int tank = g.closest(peer.side, Tank, home);
                if (tank)
                    peer.send({Move, tank, g.map.offset(home, (next / Hz) % 2 ? -1 : 2, 3)});
                next += Hz;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(3));
        }
        throw std::runtime_error("Peer timed out");
    } catch (const std::exception &e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
