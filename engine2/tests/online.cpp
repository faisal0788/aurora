#include <SDL3/SDL.h>
#include "online.hpp"
#include <iostream>
#include <thread>
#include <chrono>
using namespace tide;
using namespace std::chrono_literals;
int main(int argc, char **argv) try {
    if (argc != 3 || !SDL_Init(0))
        return 2;
    auto dir = std::filesystem::absolute(argv[1]);
    auto client = [&] {
        auto c = std::make_unique<Client>();
        c->setTransport([&](const std::string &r) { return std::make_unique<OnlinePipe>(dir, r); });
        return c;
    };
    auto a = client(), b = client();
    World x, y;
    std::string id = argv[2];
    auto mode = id == "quick" ? JoinMode::Quick : JoinMode::Play;
    auto poll = [&](auto predicate) {
        auto end = std::chrono::steady_clock::now() + 18s;
        while (!predicate()) {
            if (a)
                a->poll(x);
            if (b)
                b->poll(y);
            if (std::chrono::steady_clock::now() > end)
                throw std::runtime_error("Timed out at ticks " + std::to_string(x.tick) + ", " +
                                         std::to_string(y.tick));
            std::this_thread::sleep_for(4ms);
        }
    };
    a->join("@" + id, 443, mode);
    b.reset();
    poll([&] { return a->hasPreview; });
    std::cout << "Preview loaded for " << id << std::endl;
    if (id == "new" && a->room().size() != 10)
        throw std::runtime_error("No invitation");
    b = client();
    b->join("@" + a->room(), 443, mode);
    if (mode != JoinMode::Quick) {
        poll([&] { return a->connected == 2 && b->connected == 2; });
        a->setReady(true);
        b->setReady(true);
    }
    poll([&] { return a->started && b->started; });
    if (a->side == b->side || !x.map.beta)
        throw std::runtime_error("Wrong seats or rules");
    for (auto &p : {std::pair{a.get(), &x}, std::pair{b.get(), &y}}) {
        int side = p.first->side;
        int home = p.second->map.home[side];
        if (p.second->map.landing)
            p.first->send({Deploy, p.second->closest(side, Rig, home)});
        else
            p.first->send({Train, p.second->closest(side, Camp, home), 0, Scout});
    }
    poll([&] { return x.tick >= 63 && x.tick == y.tick; });
    if (x.hash() != y.hash() || x.journal.size() != 2)
        throw std::runtime_error("Orders or state mismatch");
    auto code = b->resumeCode();
    int side = b->side;
    std::cout << "2 orders agreed at tick " << x.tick << " hash " << x.hash() << std::endl;
    b.reset();
    poll([&] { return a->connected == 1; });
    auto paused = x.tick;
    b = client();
    b->resume(code);
    poll([&] { return b->started && x.tick >= paused + 10 && x.tick == y.tick; });
    if (x.hash() != y.hash() || side != b->side)
        throw std::runtime_error("Seat restore diverged");
    std::cout << "PASS " << id << " pause and rejoin at tick " << x.tick << " hash " << x.hash() << std::endl;
    a.reset();
    b.reset();
    SDL_Quit();
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << std::endl;
    return 1;
}
