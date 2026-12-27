// Play through the campaign via the client order interface. All units,
// economy, damage, sight and time come from the authored map and simulation.
#include "routes.hpp"
#include <cstring>
#include <iostream>
#include <set>
#include <stdexcept>
#include <utility>
using namespace tide;

namespace {
void check(bool ok, const std::string &message) {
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
    // Only these integers are external to the simulation journal.
    Campaign loaded;
    loaded.identify(World(restored.start, 0), mission.chapter, mission.relaxed);
    loaded.stage = mission.stage;
    loaded.since = mission.since;
    loaded.flags = mission.flags;
    mission = loaded;
    g = std::move(restored);
    auto after = mission.goals(g);
    check(after.size() == objectives.size(), "Objective count changed on resume");
    for (size_t i = 0; i < after.size(); i++)
        check(after[i].at == objectives[i].at && after[i].done == objectives[i].done &&
                  after[i].label == objectives[i].label,
              "Objective diverged on resume");
    check(hint == mission.hint(g) && target == mission.target(g), "Guidance changed on resume");
}

struct Result {
    std::string journal, reason;
    int tick, result;
    uint64_t hash;
    std::vector<int> spoken;
};

Result play(int chapter, int ease, bool idle, bool resume) {
    auto map = Campaign::map(chapter);
    check(map.playable(), "Invalid campaign map");
    for (auto &[c, item] : map.placements)
        check(map.canPlace(c, item), "Blocked placement");
    Map copy;
    check(copy.decode(map.encode()) && copy.encode() == map.encode() && copy.mission == chapter + 1,
          "Mission map format");
    check(Campaign::recognize(copy) == chapter, "Mission not recognized");
    World g(map, 0, false, true);
    Campaign c;
    c.identify(g, chapter, ease);
    check(c.active() && Campaign::brief(chapter).faction == g.players[0].faction, "Wrong fleet");
    for (int i = 0; i < map.count; ++i)
        check(!g.botLevel(i), "Unexpected AI");
    Result out{};
    size_t shown = 0;
    while (g.tick <= 1200 * Hz && c.result < 0) {
        check(g.winner < 0, "Campaign continued after end of battle");
        if (resume && g.tick && g.tick % (31 * Hz) == 0)
            restore(g, c);
        if (!idle)
            campaignOrders(g, c);
        if (g.tick % Hz == 0) {
            check(valid(c.target(g)) && !c.hint(g).empty(), "Missing guidance");
            auto goals = c.goals(g);
            check(!goals.empty() && goals.size() <= 4, "Objective panel size");
            for (auto &goal : goals)
                check(valid(goal.at) && !goal.label.empty(), "Objective without a place");
            shown = std::max(shown, goals.size());
        }
        g.step();
        c.advance(g);
        out.spoken.insert(out.spoken.end(), c.radio.begin(), c.radio.end());
        c.radio.clear();
    }
    check(c.result < 0 || !c.outcome(g).empty(), "Mission did not explain itself");
    if (c.result == 0)
        for (const auto &o : c.goals(g))
            check(o.done, "Unfinished objective: " + o.label);
    out.journal = g.save();
    out.reason = c.outcome(g);
    out.tick = g.tick;
    out.result = c.result;
    out.hash = g.hash();
    if (c.result >= 0) {
        c.advance(g);
        check(g.save() == out.journal, "Resolved mission still issuing orders");
    }
    World replay;
    check(replay.restore(out.journal) && replay.hash() == out.hash, "Final journal diverged");
    World fresh(map, 0);
    c.identify(fresh, chapter);
    check(c.active() && c.result == -1 && !c.stage && !c.flags, "Restart leaked old outcome");
    return out;
}

// Troops hold fire on a lab they may need, but still obey a direct order.
void heldFire() {
    auto attack = [](bool ordered) {
        World g(Campaign::map(Campaign::DeadAir), 0);
        Campaign c;
        c.identify(g, Campaign::DeadAir);
        const int lab = c.site(0);
        std::vector<int> squad;
        for (const auto &[id, u] : g.units)
            if (!u.side && !u.building() && u.stats().damage && u.kind != Ranger)
                squad.push_back(id);
        for (auto order : g.formation(0, squad, cell(23, 14), Sweep))
            g.command(0, order);
        while (c.result < 0 && g.tick < 75 * Hz) {
            if (ordered && g.tick == 20 * Hz)
                for (int id : squad)
                    if (g.find(id))
                        g.command(0, {Attack, id, 0, lab});
            g.step();
            c.advance(g);
        }
        return std::pair{g.find(lab) ? g.find(lab)->hp : 0, c.outcome(g)};
    };
    check(attack(false).first == spec[RelayLab].hp, "Troops damaged the lab without an order");
    auto broken = attack(true);
    check(!broken.first && broken.second == "The lab was destroyed", "Direct attack on the lab ignored");
    // The rule belongs to the mission maps alone.
    Map plain = Campaign::map(Campaign::DeadAir);
    plain.mission = 0;
    World g(plain, 0);
    int lab = g.walls[cell(27, 13)];
    std::vector<int> squad;
    for (const auto &[id, u] : g.units)
        if (!u.side && !u.building() && u.stats().damage)
            squad.push_back(id);
    for (auto order : g.formation(0, squad, cell(23, 14), Sweep))
        g.command(0, order);
    while (g.tick < 75 * Hz)
        g.step();
    check(!g.find(lab) || g.find(lab)->hp < spec[RelayLab].hp, "Skirmish rules changed");
}

void script_() {
    std::set<int> used;
    for (int i = 0; i < Campaign::count; ++i) {
        const auto &b = Campaign::brief(i);
        for (auto reel : {&b.opening, &b.ending, &b.alternate})
            for (auto &shot : *reel) {
                check(shot.line >= 0 && shot.line < script::Count && shot.hold > 1 && shot.zoom0 > .8f &&
                          shot.tilt0 > .5f && valid(cell(int(shot.x0), int(shot.y0))) &&
                          valid(cell(int(shot.x1), int(shot.y1))),
                      "Bad camera move");
                used.insert(shot.line);
            }
        check(b.opening.size() == 3 && b.ending.size() >= 2, "Scene count");
        for (bool ending : {false, true}) {
            World stage(Campaign::stageMap(i, ending), 0);
            for (int n = 0; n < 30 * Hz; ++n) {
                Campaign::perform(stage, i, ending, 0);
                stage.step();
            }
            check(stage.winner < 0 && !stage.journal.empty(),
                  std::string("Cutscene ended early or never moved: ") + b.title + (ending ? " closing" : " opening"));
        }
    }
    for (int ease : {0, 1})
        for (int i = 0; i < Campaign::count; ++i)
            for (int line : play(i, ease, false, false).spoken)
                used.insert(line);
    // Every recorded line must be reachable, apart from the two that need
    // slower play than the scripted commander: the halfway warning and the
    // alternate ending already counted above.
    for (int i = 0; i < script::Count; ++i)
        if (!used.count(i) && i != script::CommonHalf)
            std::cout << "Not heard in the scripted run: " << script::lines[i].text << '\n';
}
} // namespace

int main() {
    try {
        Campaign inactive;
        World skirmish;
        inactive.advance(skirmish);
        check(!inactive.active() && inactive.result == -1 && skirmish.journal.empty(), "Active in skirmish");
        for (int i = 0; i < Campaign::count; ++i)
            for (int ease : {0, 1}) {
                auto idle = play(i, ease, true, false);
                // The two tutorials wait for the player. Everything else pushes back.
                check(i <= Campaign::Foothold ? idle.result < 0 : idle.result == 1 || ease,
                      "Unexpected idle outcome");
                auto run = play(i, ease, false, false);
                check(run.result == 0, std::string("Scripted commander lost ") + Campaign::brief(i).title);
                if (!ease) {
                    auto resumed = play(i, ease, false, true);
                    check(run.journal == resumed.journal && run.hash == resumed.hash && run.tick == resumed.tick &&
                              run.reason == resumed.reason && run.spoken == resumed.spoken,
                          "Checkpoint changed the course of the mission");
                }
                std::cout << Campaign::brief(i).title << (ease ? " relaxed" : " standard") << " idle "
                          << idle.tick / Hz << "s won " << run.tick / Hz << "s hash " << run.hash << " "
                          << run.reason << '\n';
            }
        heldFire();
        script_();
    } catch (const std::exception &ex) {
        std::cerr << ex.what() << '\n';
        return 1;
    }
}
