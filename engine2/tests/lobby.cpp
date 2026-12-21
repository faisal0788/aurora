#include "net.hpp"
#include <iostream>
#include <stdexcept>
#include <thread>

using namespace tide;
using namespace std::chrono_literals;
static void check(bool ok, const char *reason) {
    if (!ok)
        throw std::runtime_error(reason);
}
int main(int argc, char **argv) {
    try {
        check(argc == 2, "Expected test port");
        Client a;
        auto client = std::make_unique<Client>();
        World x, y;
        int port = std::stoi(argv[1]);
        a.join("127.0.0.1", port);
        client->join("127.0.0.1", port);
        auto wait = [&](auto done) {
            for (int i = 0; i < 2000; ++i) {
                a.poll(x);
                client->poll(y);
                if (done())
                    return;
                std::this_thread::sleep_for(4ms);
            }
            throw std::runtime_error("Private lobby timed out");
        };
        wait([&] { return a.connected == 2 && client->connected == 2; });
        check(a.lobby && client->lobby && !a.started && !client->started && a.side == 0 && client->side == 1,
              "Expected explicit ready check");
        check(a.hasPreview && a.preview.encode() == client->preview.encode() && a.seats == 3,
              "Missing map or seats");
        a.setReady(true);
        wait([&] { return a.ready && client->votes == 1; });
        a.setReady(false);
        wait([&] { return !a.ready && !client->votes; });
        check(!a.started && !client->started, "Started before unanimous vote");
        a.setReady(true);
        client->setReady(true);
        wait([&] { return a.started && client->started; });
        int tank = x.closest(a.side, Tank, x.map.home[a.side]);
        check(a.send({Move, tank, cell(10, 22)}) && a.send({Move, tank, cell(15, 22), AppendWaypoint}),
              "Failed to send route");
        client->send({Stop, tank}); // Wrong seat. It must never enter the authoritative log.
        // Miss several authoritative frames, including both accepted commands.
        std::this_thread::sleep_for(200ms);
        client->reconnect();
        check(client->reconnecting && !client->send({Boost}), "Accepted local input while disconnected");
        wait([&] { return a.connected == 1; });
        int paused = x.tick;
        std::this_thread::sleep_for(120ms);
        a.poll(x);
        check(x.tick == paused && x.journal.size() == 2, "Host did not pause or validate orders");
        wait(
            [&] { return !client->reconnecting && a.connected == 2 && x.tick == y.tick && x.tick > paused; });
        check(x.hash() == y.hash() && y.journal.size() == 2 && client->side == 1 && client->round == 1,
              "Rejoin diverged, reassigned a seat or restarted the round");
        auto code = client->resumeCode();
        check(!code.empty(), "No resume code");
        client.reset();
        while (a.connected != 1) {
            a.poll(x);
            std::this_thread::sleep_for(4ms);
        }
        int held = x.tick;
        y = World();
        client = std::make_unique<Client>();
        client->resume(code);
        wait([&] { return client->started && a.connected == 2 && x.tick == y.tick && x.tick > held; });
        check(x.hash() == y.hash() && client->side == 1 && client->round == 1, "Cold rejoin diverged");
        wait([&] { return x.tick == 24 && y.tick == 24; });
        World replay;
        check(replay.restore(y.save()) && replay.hash() == x.hash(), "Rejoined replay diverged");
        a.setReady(true);
        wait([&] { return client->votes == 1; });
        check(a.round == 1 && client->round == 1, "Rematch started early");
        client->setReady(true);
        wait([&] { return a.round == 2 && client->round == 2; });
        check(x.journal.empty() && y.journal.empty() && !a.ready && !client->ready, "Stale rematch state");
        wait([&] { return x.tick == 24 && y.tick == 24; });
        check(x.hash() == y.hash(), "Rematch diverged");
        std::cout << "Ready check, queue, paused reconnect, replay and rematch passed\n";
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
