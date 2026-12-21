// Run four instances against a test host. Every seat trains a scout and
// verifies the same simulated position after the orders have settled.
#include <SDL3/SDL.h>
#include "online.hpp"
#include <chrono>
#include <iostream>
#include <thread>
using namespace tide;
using namespace std::chrono_literals;
int main(int argc, char **argv) try {
    if (argc != 2 || !SDL_Init(0))
        return 2;
    auto dir = std::filesystem::absolute(argv[1]);
    Client c;
    c.setTransport([&](const std::string &r) { return std::make_unique<OnlinePipe>(dir, r); });
    World world;
    c.join("@basin", 443);
    bool ready = false, ordered = false;
    auto end = std::chrono::steady_clock::now() + 65s;
    while (std::chrono::steady_clock::now() < end) {
        c.poll(world);
        if (!ready && c.connected == 4) {
            c.setReady(true);
            ready = true;
        }
        if (c.started && !ordered) {
            if (world.map.count != 4 || !world.allied(0, 1) || world.allied(0, 2) || !world.allied(2, 3))
                throw std::runtime_error("Incorrect sides");
            ordered = c.send({Train, world.closest(c.side, Camp, world.map.home[c.side]), 0, Scout});
        }
        if (world.tick >= 170) {
            if (world.journal.size() != 4)
                throw std::runtime_error("Missing orders");
            // Compare a common tick even if a client drained several frames.
            while (world.tick < 200)
                world.step();
            std::cout << "PASS seat " << c.side << " tick " << world.tick << " hash " << world.hash()
                      << std::endl;
            return 0;
        }
        std::this_thread::sleep_for(4ms);
    }
    throw std::runtime_error("No four-player start");
} catch (const std::exception &e) {
    std::cerr << e.what() << std::endl;
    return 1;
}
