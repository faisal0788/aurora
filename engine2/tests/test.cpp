#include "benchmark.hpp"
#include "net.hpp"
#include "catalog.hpp"
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <set>
using namespace tide;
#define CHECK(p)                                                                                             \
    do {                                                                                                     \
        if (!(p))                                                                                            \
            throw std::runtime_error(std::string("Line ") + std::to_string(__LINE__) + " failed: " #p);      \
    } while (0)
void run(World &g, int ticks) {
    for (int i = 0; i < ticks && g.winner < 0; i++)
        g.step();
}
#include "flight.inc"
void productionEvents() {
    World g(Map::coast(), 0);
    int camp = g.closest(0, Camp, g.map.home[0]);
    int id = g.nextId;
    CHECK(g.command(0, {Train, camp, 0, Scout}));
    int build = g.players[0].item(Scout).build;
    run(g, build - 1);
    CHECK(!g.find(id) && g.find(camp)->release.tick == -1);
    g.step();
    CHECK(g.find(id));
    auto r = g.find(id)->release;
    CHECK(r.tick == build && r.tick == g.find(camp)->release.tick);
    CHECK(r.factory == g.find(camp)->pos() && r.exit == g.find(id)->pos());
    World replay;
    CHECK(replay.restore(g.save()) && replay.hash() == g.hash());
    CHECK(replay.find(id)->release.exit == r.exit && replay.find(id)->release.tick == r.tick);
    replay.find(id)->release = {};
    CHECK(replay.hash() == g.hash());

    auto c = g.find(camp)->pos();
    CHECK(g.command(0, {Sell, camp}));
    run(g, 24);
    CHECK(!g.find(camp));
    for (auto &f : g.effects)
        CHECK(f.type != 5);
    auto &site = g.units.at(g.create(0, Camp, c, false));
    int slot = site.skin;
    site.hp = 0;
    g.step();
    bool lost = false;
    for (auto &f : g.effects)
        if (f.type == 5 && f.slot == slot && f.work && f.duration)
            lost = true;
    CHECK(lost);
    std::cout << "Production, replay, sale and partial structure loss passed\n";
}
void gameplay() {
    auto m = Map::coast();
    CHECK(m.playable());
    Map copy;
    CHECK(copy.decode(m.encode()));
    CHECK(copy.encode() == m.encode());
    CHECK(!copy.decode("bad"));
    auto custom = m;
    custom.tile[cell(26, 20)] = Forest;
    CHECK(copy.decode(custom.encode()));
    CHECK(!copy.decode(custom.encode() + "x"));
    auto bad = m;
    bad.home[1] = bad.home[0];
    CHECK(!bad.playable());
    World a(m, 0);
    int h = m.home[0], home = a.closest(0, Hub, h), t = a.closest(0, Tank, h), mine = a.closest(0, Miner, h),
        b = a.closest(0, Camp, h);
    CHECK(!a.command(1, {Move, t, cell(1, 12)}));
    CHECK(!a.command(0, {Move, t, cell(8, 2)}));
    CHECK(!a.command(0, {Attack, t, 0, a.closest(1, Hub, h)}));
    CHECK(!a.command(0, {Build, 0, h, Mill}));
    CHECK(!a.command(0, {Build, 0, Cells + 1, Mill}));
    CHECK(!a.command(0, {Build, 0, cell(4, 13), 9999}));
    CHECK(a.command(0, {Train, b, 0, Scout}));
    CHECK(a.command(0, {Cancel, b}));
    CHECK(a.players[0].money == 3600);
    auto blocked = cell(18, 19), dest = cell(22, 19);
    CHECK(!a.pass(Tank, blocked));
    CHECK(a.command(0, {Move, t, dest}));
    for (int i = 0; i < 200; i++) {
        a.step();
        CHECK(a.pass(Tank, a.find(t)->pos()));
    }
    CHECK(a.find(t)->pos() == dest);
    CHECK(a.players[0].banked > 0 && a.find(mine));
    CHECK(a.players[0].sight[dest] == 2);
    CHECK(a.command(0, {Move, t, cell(8, 16)}));
    run(a, 180);
    CHECK(a.players[0].sight[dest] == 1);
    std::cout << "Terrain, map format, blocked movement, harvesting, memory and ownership passed\n";
    for (int k : {Mill, Pad, Pier}) {
        bool ok = false;
        for (int i = 0; i < Cells; i++)
            if (a.command(0, {Build, 0, i, k})) {
                ok = true;
                break;
            }
        CHECK(ok);
        run(a, 180);
        int id = a.closest(0, k, h);
        CHECK(id);
        int u = k == Mill ? Tank : k == Pad ? Jet : Boat;
        CHECK(a.command(0, {Train, id, 0, u}));
        run(a, 150);
        int v = a.closest(0, u, h);
        CHECK(v && a.pass(u, a.find(v)->pos()));
        if (k != Mill) {
            CHECK(a.command(0, {Move, v, cell(20, 3)}));
            if (u == Jet) {
                bool reached = false;
                for (int i = 0; i < 240; ++i) {
                    a.step();
                    reached |= dist2(a.find(v)->pos(), cell(20, 3)) <= 2;
                }
                CHECK(reached && a.find(v)->mode == Stop && a.find(v)->air == Hz);
            } else {
                run(a, 240);
                CHECK(a.find(v)->pos() == cell(20, 3));
            }
        }
    }
    // Airspace is independent of land traffic but shared by all aircraft.
    int jet = a.closest(0, Jet, h), pad = a.closest(0, Pad, h);
    CHECK(a.command(0, {Train, pad, 0, Jet}));
    CHECK(a.command(0, {Train, pad, 0, Jet}));
    CHECK(a.command(0, {Move, jet, a.find(t)->pos()}));
    bool crossed = false;
    for (int i = 0; i < 260; ++i) {
        a.step();
        crossed |= dist2(a.find(jet)->pos(), a.find(t)->pos()) <= 2;
    }
    CHECK(crossed && a.find(jet)->air == Hz && a.find(jet)->mode == Stop);
    std::array<bool, Cells> flight{};
    int aircraft = 0;
    for (auto &entry : a.units)
        if (entry.second.kind == Jet) {
            int location = entry.second.pos();
            CHECK(!flight[location]);
            flight[location] = true;
            aircraft++;
        }
    CHECK(aircraft == 3);
    CHECK(a.command(0, {Boost}));
    CHECK(!a.command(0, {Boost}));
    CHECK(a.players[0].rush > 0);
    CHECK(a.command(0, {Salvo, 0, h}));
    CHECK(!a.command(0, {Salvo, 0, h}));
    run(a, 50);
    CHECK(a.hash() != 0);
    World restored;
    CHECK(restored.restore(a.save()));
    CHECK(restored.hash() == a.hash());
    CHECK(!restored.restore(a.save() + "bad"));
    CHECK(restored.hash() == a.hash());
    run(a, 120);
    run(restored, 120);
    CHECK(restored.hash() == a.hash());
    std::cout << "Air, naval, queues, cooldowns and deterministic save continuation passed\n";
    World g(m, 0);
    int gunner = g.closest(0, Tank, h);
    auto *victim = g.find(g.create(1, Scout, cell(13, 16)));
    int victimId = victim->id;
    g.survey();
    CHECK(g.command(0, {Attack, gunner, 0, victimId}));
    g.step();
    CHECK(!g.shots.empty());
    CHECK(g.find(victimId)->hp == spec[Scout].hp);
    run(g, 100);
    CHECK(!g.find(victimId));
    g.find(home)->hp -= 300;
    CHECK(g.command(0, {Repair, 0, h}));
    CHECK(g.find(home)->hp == spec[Hub].hp);
    int p = g.closest(0, Reactor, h);
    g.find(p)->hp = 0;
    g.create(0, Mill, cell(13, 22));
    g.step();
    CHECK(!g.players[0].powered());
    CHECK(!g.command(0, {Boost}));
    int enemy = g.closest(1, Hub, h);
    for (int i = 0; i < 7; i++)
        g.create(0, Tank, cell(48, 10 + i));
    g.survey();
    for (auto &[id, u] : g.units)
        if (u.side == 0 && u.kind == Tank)
            CHECK(g.command(0, {Attack, id, 0, enemy}));
    run(g, 700);
    CHECK(g.winner == 0);
    std::cout << "Projectile delay, healing, grid shortage, destruction and victory passed\n";
    World bot;
    run(bot, 6000);
    CHECK(bot.winner == 1);
    CHECK(restored.restore(bot.save()));
    CHECK(restored.hash() == bot.hash());
    std::cout << "AI defeated idle commander at tick " << bot.tick << ", hash " << bot.hash() << "\n";
}
#include "expedition.inc"
#include "roster.inc"
#include "combat.inc"
#include "ai.inc"
#include "teams.inc"
void bench() {
    auto w = benchmarkWorld(true);
    auto then = std::chrono::steady_clock::now();
    run(w, 300);
    auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - then).count();
    CHECK(w.tick == 300 && w.units.size() < 1000);
    std::cout << "1000 starting pieces, " << ms / 300 << " ms per simulation tick, " << w.units.size()
              << " survivors, hash " << w.hash() << std::endl;
}
int main(int argc, char **argv) {
    try {
        if (argc == 2 && std::string(argv[1]) == "--roster") {
            printRoster();
            return 0;
        }
        if (argc >= 3 && std::string(argv[1]) == "--connect") {
            World g;
            Client c;
            c.join("127.0.0.1", std::stoi(argv[2]));
            bool sent = false;
            bool stall = std::getenv("TIDE_PAUSE_PEER") != nullptr;
            int end = argc > 3 ? std::stoi(argv[3]) : 60;
            for (int i = 0; i < 13000; i++) {
                c.poll(g);
                if (c.started && !sent) {
                    int h = g.map.home[c.side];
                    if (g.map.count > 2 && !g.map.landing) {
                        int camp = g.closest(c.side, Camp, h);
                        c.send({Train, camp, 0, Scout});
                        c.send({Train, camp, 0, fleetSlot((g.players[c.side].faction + 1) % 3, Scout)});
                    } else if (g.map.landing) {
                        c.send({Deploy, g.closest(c.side, Rig, h)});
                        c.send({Commission, 0, 0, Array}); // Locked prerequisite.
                    } else {
                        int camp = g.closest(c.side, Camp, h);
                        int key = g.players[c.side].faction == Azure ? 246 : 225;
                        c.send({Train, camp, 0, key});
                        c.send({Train, camp, 0, key == 225 ? 246 : 225}); // Foreign design
                    }
                    int tank = g.closest(c.side, Tank, h);
                    int dest = g.map.count > 2 ? g.map.offset(h, 0, 2) : cell(c.side ? 42 : 21, 15);
                    c.send({Move, tank, dest, 0});
                    c.send({Stop, g.closest((c.side + 1) % g.map.count, Tank,
                                            h)}); // Server must reject other player's unit.
                    sent = true;
                }
                if (stall && c.started && c.side == 0 && g.tick >= end - 4 && g.tick < end) {
                    // Leave the last few frames queued past shutdown of a fixed-length match.
                    stall = false;
                    std::this_thread::sleep_for(std::chrono::milliseconds(450));
                }
                if (c.started && g.tick == end) {
                    std::cout << "FINAL " << g.tick << " " << g.hash() << " " << g.journal.size()
                              << std::endl;
                    int humans = 0;
                    for (int i = 0; i < g.map.count; i++)
                        humans += g.botLevel(i) == 0;
                    CHECK(int(g.journal.size()) == 2 * humans);
                    World copy;
                    CHECK(copy.restore(g.save()) && copy.hash() == g.hash());
                    if (!g.map.landing && g.map.count == 2) {
                        int camp = g.closest(c.side, Camp, g.map.home[c.side]);
                        if (g.players[c.side].faction == Azure)
                            CHECK(g.find(camp)->queue.front() == 246);
                        else
                            CHECK(g.find(g.nextId - 1)->skin == 225);
                    }
                    return 0;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
            throw std::runtime_error("Timed out");
        }
        flight();
        gameplay();
        productionEvents();
        expedition();
        fieldTests();
        teamTests();
        aiTests();
        combatTests();
        bench();
        return 0;
    } catch (std::exception &e) {
        std::cerr << e.what() << std::endl;
        return 1;
    }
}
