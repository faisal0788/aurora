#include "net.hpp"
#include <iostream>
#include <fstream>
#include <stdexcept>
#include <thread>

using namespace tide;
using namespace std::chrono_literals;
static void check(bool ok, const char *reason) {
    if (!ok)
        throw std::runtime_error(reason);
}
namespace fs = std::filesystem;
static void playlist(const fs::path &file) {
    auto arena = Map::coast();
    arena.landing = 1;
    auto base = arena.home[1];
    // A real, short battle so the host can hand the arena to the next pair.
    for (int y = -4; y <= -3; ++y)
        for (int x = -2; x <= 2; ++x) {
            int c = arena.offset(base, x, y);
            if (arena.canPlace(c, {90, 0}))
                arena.placements[c] = {90, 0};
        }
    check(arena.playable(), "Invalid matchmaking fixture");
    std::ofstream(file) << arena.encode();
}
static void spectatorFinish(int port) {
    auto first = std::make_unique<Client>();
    Client second, viewer;
    World x, y;
    auto feed = std::make_unique<World>();
    first->join("127.0.0.1", port);
    second.join("127.0.0.1", port);
    viewer.join("127.0.0.1", port, JoinMode::Watch);
    bool voted = false;
    for (int i = 0; i < 3000; i++) {
        if (first)
            first->poll(x);
        second.poll(y);
        viewer.poll(*feed);
        if (!voted && viewer.connected == 2 && first->lobby && second.lobby) {
            first->setReady(true);
            second.setReady(true);
            voted = true;
        }
        if (x.winner >= 0 && y.winner >= 0 && feed->winner >= 0) {
            first.reset();
            if (!viewer.lobby) {
                check(feed->hash() == x.hash() && y.hash() == x.hash(),
                      "Observer result changed on host close");
                std::cout << "Observer kept the validated result after private host closed\n";
                return;
            }
        }
        std::this_thread::sleep_for(4ms);
    }
    throw std::runtime_error("Observer did not return to results");
}
static void quick(int port, const fs::path &dir) {
    struct Peer {
        Client client;
        World world;
    };
    std::vector<std::unique_ptr<Peer>> peers;
    auto connect = [&](std::string name, JoinMode mode = JoinMode::Quick) -> Peer & {
        auto &p = *peers.emplace_back(std::make_unique<Peer>());
        p.client.setStatsPath(dir / name);
        p.client.join("127.0.0.1", port, mode);
        return p;
    };
    int phase = 0;
    auto wait = [&](auto done) {
        ++phase;
        for (int i = 0; i < 3500; i++) {
            for (auto &p : peers)
                if (p && p->world.winner < 0)
                    p->client.poll(p->world);
            if (done())
                return;
            std::this_thread::sleep_for(4ms);
        }
        throw std::runtime_error("Quick match timed out at step " + std::to_string(phase));
    };
    auto &a = connect("a");
    wait([&] { return a.client.queuePosition == 1 && a.client.hasPreview; });
    check(a.client.queueSize == 1 && a.client.side < 0 && !a.client.started && a.client.advanced &&
              !a.client.send({Boost}),
          "Invalid queue preview");
    auto &b = connect("b");
    wait([&] { return a.world.tick >= 2 && b.world.tick >= 2; });
    int tank = a.world.closest(0, Tank, a.world.map.home[0]);
    check(a.client.side == 0 && b.client.side == 1 && a.client.matchmaking && b.client.matchmaking &&
              a.world.map.advanced && a.client.send({SetStance, tank, 0, Defensive}),
          "Missing advanced group");
    wait([&] { return a.world.journal.size() == 1; });
    auto &watch = connect("audience", JoinMode::Watch);
    wait([&] { return watch.client.started && watch.world.tick > 4; });
    check(watch.client.spectator && watch.client.advanced && watch.client.resumeCode().empty() &&
              !watch.client.send({Boost}) && watch.world.winner < 0 && watch.world.journal.size() == 1,
          "Live observer snapshot diverged");
    auto &cancel = connect("cancel");
    auto &c = connect("c");
    wait([&] {
        return cancel.client.queuePosition == 1 && c.client.queuePosition == 2 && c.client.arenaBusy;
    });
    peers[3].reset();
    wait([&] { return c.client.queuePosition == 1 && c.client.queueSize == 1; });
    auto &d = connect("d");
    wait([&] { return c.client.started && d.client.started && a.world.winner >= 0 && b.world.winner >= 0; });
    // Different sockets can legitimately be one or more ticks apart.
    // Compare the complete, identical final tick before accepting the handoff.
    wait([&] { return watch.world.winner >= 0; });
    check(watch.world.hash() == a.world.hash() && a.world.hash() == b.world.hash() && a.world.won(0) &&
              c.client.side == 0 && d.client.side == 1,
          "Queue order or first winner");
    wait([&] { return c.world.winner >= 0 && d.world.winner >= 0; });
    check(c.world.hash() == d.world.hash() && c.world.journal.empty(),
          "Previous match leaked into new match");
    auto win = Client::readStats(dir / "a"), loss = Client::readStats(dir / "b");
    check(win.wins == 1 && win.matches == 1 && !win.losses && win.kills > 0 &&
              win.deployed == uint64_t(a.world.players[0].deployed) && win.ticks == uint64_t(a.world.tick) &&
              loss.losses == 1 && !loss.wins && loss.matches == 1 && !fs::exists(dir / "audience") &&
              !fs::exists(dir / "cancel"),
          "Personal statistics counted a viewer, departure or wrong seat");
    std::cout
        << "FIFO handoff, cancellation, Advanced Warfare, observer catch-up and player statistics passed\n";
}
int main(int argc, char **argv) {
    try {
        if (argc == 3 && std::string(argv[1]) == "--private-result") {
            spectatorFinish(std::stoi(argv[2]));
            return 0;
        }
        if (argc == 3 && std::string(argv[1]) == "--playlist") {
            playlist(fs::u8path(argv[2]));
            return 0;
        }
        if (argc == 4 && std::string(argv[1]) == "--quick") {
            quick(std::stoi(argv[2]), fs::u8path(argv[3]));
            return 0;
        }
        const bool beta = argc == 3 && std::string(argv[2]) == "--beta";
        const bool storm = beta || (argc == 3 && std::string(argv[2]) == "--storm");
        const Environment expected = storm ? Environment{23, 12, 3, 3, true} : Environment{};
        check(argc == 2 || storm, "Expected test port");
        Client a, observer;
        auto feed = std::make_unique<World>();
        auto client = std::make_unique<Client>();
        World x, y;
        int port = std::stoi(argv[1]);
        observer.join("127.0.0.1", port, JoinMode::Watch);
        a.join("127.0.0.1", port);
        client->join("127.0.0.1", port);
        auto wait = [&](auto done) {
            for (int i = 0; i < 2000; ++i) {
                a.poll(x);
                client->poll(y);
                observer.poll(*feed);
                if (done())
                    return;
                std::this_thread::sleep_for(4ms);
            }
            throw std::runtime_error("Private lobby timed out");
        };
        wait([&] { return a.connected == 2 && client->connected == 2 && observer.connected == 2; });
        check(a.lobby && client->lobby && !a.started && !client->started && a.side == 0 && client->side == 1,
              "Expected explicit ready check");
        check(a.hasPreview && a.preview.encode() == client->preview.encode() && a.seats == 3,
              "Missing map or seats");
        check(a.preview.environment == expected && observer.preview.environment == expected &&
                  a.preview.beta == beta && observer.preview.beta == beta,
              "Weather missing from lobby preview");
        check(observer.spectator && !observer.started && observer.lobby && observer.hasPreview &&
                  a.spectators == 1 && !observer.ready,
              "Unexpected spectator");
        observer.setReady(true);
        a.setReady(true);
        wait([&] { return a.ready && client->votes == 1; });
        a.setReady(false);
        wait([&] { return !a.ready && !client->votes; });
        check(!a.started && !client->started, "Started before unanimous vote");
        a.setReady(true);
        client->setReady(true);
        wait([&] { return a.started && client->started; });
        check(x.map.environment == expected && y.map.environment == expected &&
                  x.radarLoss() == (storm ? 55 : 0),
              "Client did not apply host weather");
        int tank = x.closest(a.side, Tank, x.map.home[a.side]);
        int camp = x.closest(a.side, Camp, x.map.home[a.side]);
        int facing = (a.advanced ? 16 : 0) + (beta ? 23 * PaceUnit : 0);
        check(a.send({Move, tank, cell(10, 22), facing}) &&
                  a.send({Move, tank, cell(15, 22), facing | AppendWaypoint}),
              "Failed to send route");
        check(a.send({Train, camp, 0, Scout}) && a.send({Train, camp, 0, Tech}) &&
                  a.send({Train, camp, 0, Ranger}) && a.send({Resequence, camp, 2, 1}),
              "Failed to reorder production queue");
        if (a.advanced)
            check(a.send({SetStance, tank, 0, HoldFire}), "Failed to send stance");
        const size_t accepted = a.advanced ? 7 : 6;
        client->send({Stop, tank}); // Wrong seat. It must never enter the authoritative log.
        // Miss several authoritative frames, including the production orders.
        std::this_thread::sleep_for(200ms);
        client->reconnect();
        check(client->reconnecting && !client->send({Boost}), "Accepted local input while disconnected");
        wait([&] { return a.connected == 1; });
        int paused = x.tick;
        std::this_thread::sleep_for(120ms);
        a.poll(x);
        check(x.tick == paused && x.journal.size() == accepted, "Host did not pause or validate orders");
        wait(
            [&] { return !client->reconnecting && a.connected == 2 && x.tick == y.tick && x.tick > paused; });
        check(x.hash() == y.hash() && y.journal.size() == accepted && client->side == 1 && client->round == 1,
              "Rejoin diverged, reassigned a seat or restarted the round");
        check(y.units.at(camp).queue == std::deque<int>{Scout, Ranger, Tech} &&
                  (!a.advanced || y.units.at(tank).stance == HoldFire) &&
                  y.journal.at(1).order.arg == (facing | AppendWaypoint),
              "Lost queue, facing or stance");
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
        check(x.hash() == y.hash() && client->side == 1 && client->round == 1 &&
                  client->hasPreview && client->preview.environment == expected &&
                  y.map.environment == expected && y.map.beta == beta,
              "Cold rejoin diverged");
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
        wait([&] { return observer.round == 2 && feed->tick == 24; });
        check(x.hash() == y.hash() && feed->hash() == x.hash() && !observer.ready &&
                  feed->map.environment == expected && x.map.environment == expected,
              "Rematch diverged");
        std::cout << "Ready check, queue, paused reconnect, replay and rematch passed\n";
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
