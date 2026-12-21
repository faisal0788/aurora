// Play through the campaign via the client order interface. All units,
// economy, damage, sight and time come from the authored map and simulation.
#include "routes.hpp"
#include <iostream>
#include <stdexcept>
#include <utility>
using namespace tide;

namespace {
void check(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
}

void restore(World &g, Campaign &mission) {
    auto objectives = mission.goals(g);
    auto hint = mission.hint(g);
    auto target = mission.target(g);
    World restored;
    check(restored.restore(g.save()) && restored.hash() == g.hash(), "Checkpoint replay diverged");
    check(restored.start.encode() == Campaign::map(mission.chapter).encode(), "Restored wrong battlefield");

    // Only these two fields are external to the simulation journal. The
    // initial world still knows the identity of destroyed or captured sites.
    int chapter = mission.chapter;
    bool delivered = mission.delivered;
    mission.identify(World(restored.start, 0), chapter);
    mission.delivered = delivered;
    g = std::move(restored);
    auto after = mission.goals(g);
    for (int i = 0; i < 3; i++)
        check(after[i].at == objectives[i].at && after[i].done == objectives[i].done &&
                  after[i].label == objectives[i].label,
              "Objective diverged on resume");
    check(hint == mission.hint(g) && target == mission.target(g), "Guidance changed on resume");
}

struct Result {
    std::string journal, reason;
    int tick;
    uint64_t hash;
};

Result play(int chapter, bool idle, bool resume) {
    auto map = Campaign::map(chapter);
    check(map.playable(), "Invalid campaign map");
    World g(map, 0);
    Campaign c;
    c.identify(g, chapter);
    auto &b = Campaign::brief(chapter);
    check(c.active() && b.faction == g.players[0].faction, "Wrong fleet");
    for (int i = 0; i < map.count; ++i)
        check(!g.botLevel(i), "Unexpected AI");
    for (const auto &scene : b.scenes)
        check(valid(scene.from) && valid(scene.to) && *scene.speaker && *scene.line, "Missing scene");

    // Mid-build and post-deployment, either side of the convoy sailing,
    // between attacks on the antennas, during capture, and across the delta.
    constexpr int checkpoints[Campaign::count][2] = {{33, 72}, {359, 390}, {66, 96}, {21, 241}, {63, 87}};
    int restored = 0;
    while (g.tick <= b.seconds * Hz && c.result < 0) {
        check(g.winner < 0, "Campaign continued after end of battle");
        if (resume &&
            (idle ? g.tick == 18 * Hz
                  : g.tick == checkpoints[chapter][0] * Hz || g.tick == checkpoints[chapter][1] * Hz)) {
            restore(g, c);
            ++restored;
        }
        if (!idle)
            campaignOrders(g, c);
        if (g.tick % Hz == 0) {
            check(valid(c.target(g)) && !c.hint(g).empty(), "Missing guidance");
            if (chapter == Campaign::tutorial && !idle && g.tick == 70 * Hz)
                check(g.players[0].banked > 0 && c.goals(g)[0].done, "Missing tutorial income or HQ");
        }
        g.step();
        c.advance(g);
    }

    check(!resume || restored == (idle ? 1 : 2), "Missed checkpoint");
    check(c.result == (idle ? 1 : 0), "Unexpected mission outcome");
    check(g.tick <= b.seconds * Hz && !c.outcome(g).empty(), "Mission did not resolve");
    if (!idle) {
        for (const auto &o : c.goals(g))
            check(o.done && valid(o.at), "Unfinished objective");
        if (chapter == Campaign::echo || chapter == Campaign::watch)
            check(g.tick == b.seconds * Hz, "Won before the end of the defense");
    }
    for (int side = 1; side < map.count; ++side)
        check(std::any_of(g.journal.begin(), g.journal.end(), [&](const Entry &e) { return e.side == side; }),
              "An opposing director issued no journaled orders");
    Result result{g.save(), c.outcome(g), g.tick, g.hash()};
    c.advance(g);
    check(c.result == (idle ? 1 : 0) && g.save() == result.journal, "Resolved mission still issuing orders");
    World replay;
    check(replay.restore(result.journal) && replay.hash() == result.hash, "Final journal diverged");

    // Reuse the same director for a fresh run after a win or a loss.
    World fresh(map, 0);
    c.identify(fresh, chapter);
    check(c.active() && c.result == -1 && !c.delivered, "Restart leaked old outcome");
    for (const auto &goal : c.goals(fresh))
        check(!goal.done, "Restart leaked objective state");
    return result;
}

// Lab capture is a distinct objective. A combat squad that destroys the
// archive instead must fail even while the Academy is standing.
void lostArchive() {
    World g(Campaign::map(Campaign::echo), 0);
    Campaign c;
    c.identify(g, Campaign::echo);
    int lab = g.walls[c.goals(g)[0].at];
    for (const auto &[id, u] : g.units)
        if (u.side == 0 && !u.building() && u.stats().damage)
            check(g.command(0, {Attack, id, 0, lab}), "Lab attack rejected");
    while (c.result < 0 && g.tick < 38 * Hz) {
        g.step();
        c.advance(g);
    }
    check(!g.find(lab) && c.result == 1 && c.outcome(g) == "The relay lab was destroyed",
          "Destruction counted as lab capture");
}
} // namespace

int main() {
    try {
        Campaign inactive;
        World skirmish;
        inactive.advance(skirmish);
        check(!inactive.active() && inactive.result == -1 && skirmish.journal.empty(), "Active in skirmish");
        for (int i = 0; i < Campaign::count; ++i) {
            for (bool idle : {true, false}) {
                auto run = play(i, idle, false);
                auto resumed = play(i, idle, true);
                check(run.journal == resumed.journal && run.hash == resumed.hash &&
                          run.tick == resumed.tick && run.reason == resumed.reason,
                      "Checkpoint changed the course of the mission");
                std::cout << Campaign::brief(i).title << (idle ? " idle " : " active ") << "tick " << run.tick
                          << " hash " << run.hash << " " << run.reason << '\n';
            }
        }
        lostArchive();
    } catch (const std::exception &ex) {
        std::cerr << ex.what() << '\n';
        return 1;
    }
}
