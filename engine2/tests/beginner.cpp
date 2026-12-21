#include "sim.hpp"
#include <iostream>
#include <stdexcept>

using namespace tide;

namespace {
void check(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
}

// Use a passive human so that casualties do not hide fast production.
int orders(const World &g) {
    int total = 0;
    for (auto &[id, unit] : g.units) {
        if (unit.side != 1)
            continue;
        if (!unit.building() && unit.kind != Miner && unit.kind != Rig)
            ++total;
        for (int key : unit.queue) {
            int role = g.players[1].item(key).role;
            total += role != Miner && role != Rig;
        }
    }
    return total;
}

int run(Map m, int level) {
    m.bots[0] = 0;
    m.bots[1] = level;
    check(m.playable(), "New difficulty rejected");
    World g(m, 0);
    int initial = orders(g), last = initial, lastTick = -1, atNinety = 0;
    const int end = (level == Beginner ? 218 : 90) * Hz;
    while (g.tick < end) {
        if (g.winner >= 0) {
            check(level == Beginner && g.tick > 180 * Hz, "Unexpected early defeat");
            break;
        }
        g.step();
        if (g.tick == 90 * Hz)
            atNinety = orders(g) - initial;
        if (level != Beginner)
            continue;
        const auto &brain = g.players[1].brain;
        if (g.tick < 180 * Hz) {
            check(!brain.waves && !brain.launch, "Beginner initiated a raid during grace period");
            int total = orders(g);
            if (total > last) {
                check(total == last + 1, "Multiple simultaneous recruits");
                check(g.tick >= 30 * Hz && (lastTick < 0 || g.tick - lastTick >= 12 * Hz),
                      "Beginner recruiting too quickly");
                lastTick = g.tick;
            }
            last = total;
        }
        if (g.tick == 121 * Hz) {
            World replay;
            check(replay.restore(g.save()) && g.hash() == replay.hash() && replay.botLevel(1) == Beginner,
                  "Beginner replay diverged");
        }
    }
    if (level == Beginner)
        check(g.players[1].brain.waves && g.closest(1, Hub, m.home[1]), "Beginner never attacks or deploys");
    return atNinety;
}

// A scripted first session checks that a counterattack opportunity exists.
// Only real participants can establish whether the controls are discoverable.
void scriptedOpening(bool advanced, int fleet, int opponent, int seat) {
    auto m = Map::coast();
    m.landing = 1;
    m.advanced = m.beta = advanced;
    m.crews[seat] = fleet;
    m.crews[1 - seat] = opponent;
    m.bots[seat] = 0;
    m.bots[1 - seat] = Beginner;
    World g(m, 0, advanced);
    const int home = m.home[seat];
    auto wait = [&](int seconds) {
        while (g.tick < seconds * Hz) {
            check(g.winner < 0, "First session ended before income");
            g.step();
        }
    };
    wait(12);
    check(g.command(seat, {Deploy, g.closest(seat, Rig, home)}), "Deployment rejected");
    auto place = [&](int kind, int when, int x, int y) {
        wait(when);
        check(g.command(seat, {Commission, 0, 0, kind}), "Commission rejected");
        wait(when + 10);
        check(g.command(seat, {Build, 0, m.offset(home, x, y), kind}), "Placement rejected");
    };
    place(Reactor, 24, 3, 4);
    place(Depot, 44, -4, 0);
    while (!g.players[seat].banked && g.tick < 120 * Hz && g.winner < 0)
        g.step();
    check(g.players[seat].banked > 0, "No initial crystal delivery");
    int income = g.tick;
    while (g.tick < 300 * Hz && g.winner == -1) {
        g.step();
        for (const auto &shot : g.shots) {
            auto *target = g.find(shot.target);
            if (shot.side == seat || !target || target->side != seat)
                continue;
            auto *attacker = g.find(shot.shooter);
            if (!attacker || !g.visible(seat, *attacker))
                continue;
            for (const auto &[id, u] : g.units) {
                if (u.side != seat || u.building() || !u.ready() || !g.canHit(u, *attacker))
                    continue;
                check(g.tick >= 180 * Hz, "Unexpected hostile fire during the opening");
                check(g.command(seat, {Attack, id, 0, attacker->id}), "Counterattack rejected");
                std::cout << (advanced ? "Advanced" : "Classic") << " seat " << seat << " "
                          << doctrines[fleet].name << " vs " << doctrines[opponent].name << " first delivery "
                          << double(income) / Hz << " s, counter " << double(g.tick) / Hz << " s\n";
                return;
            }
        }
    }
    throw std::runtime_error("No reachable attacker within five minutes");
}
} // namespace

int main() try {
    for (bool landing : {false, true})
        for (int fleet = 0; fleet < FactionCount; ++fleet) {
            auto m = Map::coast();
            m.advanced = m.beta = true;
            m.landing = landing;
            m.crews[1] = fleet;
            int regular = run(m, 1), beginner = run(m, Beginner);
            std::cout << (landing ? "Expedition" : "Rapid") << " " << doctrines[fleet].name
                      << " orders by 1:30, Regular " << regular << ", Beginner " << beginner << std::endl;
            check(beginner >= 1 && beginner < regular, "Beginner production not reduced");
        }
    for (bool advanced : {false, true})
        for (int seat : {0, 1})
            for (int fleet = 0; fleet < FactionCount; ++fleet)
                for (int opponent = 0; opponent < FactionCount; ++opponent)
                    scriptedOpening(advanced, fleet, opponent, seat);
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
