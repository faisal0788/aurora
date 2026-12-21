#include "replay.hpp"
#include "climate.hpp"
#include <iostream>

using namespace tide;
namespace {
void check(bool value, const char *reason) {
    if (!value)
        throw std::runtime_error(reason);
}

Map weatherMap(int pattern = 3) {
    auto m = Map::coast();
    m.advanced = true;
    m.environment = {12, 0, pattern, 3, true};
    return m;
}

void sky() {
    check(!climateAt({}, 1).enabled, "Legacy noon changed");
    Environment day{0, 10, 1, 3};
    for (int t = 0; t <= 2 * 600; ++t) {
        const Climate a = climateAt(day, float(t));
        const auto c = conditionsAt(day, t * Hz);
        check(std::abs(a.hour * 60 - c.minute) < 1.01f && std::abs(a.night - c.dark * .001f) < .02f,
              "Renderer diverged from the simulation clock");
    }
    check(climateAt(day, 0).night == 1 && climateAt(day, 300).night == 0 &&
              climateAt(day, 600).hour == 0, "Full day failed to wrap");
    check(climateAt(day, 39).fog > 0 && climateAt(day, 39).fog < 1 &&
              climateAt(day, 52).fog == 1 && climateAt(day, 104).rain > .7f &&
              climateAt(day, 156).storm == 1 && climateAt(day, 312).dust == 1,
          "Changing weather missed a front");
    const auto drying = climateAt(day, 260);
    check(drying.rain == 0 && drying.wet > 0 && drying.wet < 1 && climateAt(day, 340).wet == 0,
          "Surface wetness did not survive clearing or dry on seek");
    Environment storm{19, 0, 3, 3};
    auto bolt = climateAt(storm, 1.37f);
    auto safe = climateAt(storm, 1.37f, true);
    check(bolt.flash > 0 && safe.flash == 0 && bolt.strike == safe.strike && safe.rain == 1 &&
              safe.hour == 19 && climateAt(storm, 7).flash == 0, "Reduced flashes disrupted the storm");
    day.intensity = 0;
    check(climateAt(day, 156).rain == 0 && climateAt(day, 156).hour > 6,
          "Weather intensity disabled the day clock");
}

void formats() {
    auto m = weatherMap();
    m.environment = {5, 1, 3, 3, true};
    auto text = m.encode();
    std::string header = "TIDE5 2 0 1 5 1 3 3 1";
    Map parsed;
    check(text.find(header + " ") == 0 && parsed.decode(text) && parsed.encode() == text,
          "Weather map failed to round-trip");
    for (auto fields : {"0 5 1 3 3 1", "1 24 1 3 3 1", "1 5 121 3 3 1", "1 5 1 6 3 1",
                        "1 5 1 3 -1 1", "1 5 1 3 3 2", "2 5 1 3 3 1"})
        check(!parsed.decode("TIDE5 2 0 " + std::string(fields) + text.substr(header.size())) &&
                  parsed.encode() == text,
              "Invalid weather replaced a valid map");
    m.advanced = false;
    check(!m.playable(), "Classic map accepted tactical weather");
    check(parsed.decode(Map::breakwater().encode()) && parsed.environment == Environment{},
          "Legacy map did not reset weather");
}

void legacy(bool advanced) {
    auto m = Map::coast();
    m.advanced = advanced;
    m.bots[1] = 2;
    World base(m, 0);
    // Captured on the unmodified Alpha 14 build at bf34870418.
    check(base.hash() == (advanced ? 14835538806631945269ull : 1153121783902598132ull),
          "Legacy start changed");
    check(m.encode().find(advanced ? "TIDE4 " : "TIDE3 ") == 0, "Changed default map version");
    m.environment = {1, 1, 1, 3, false};
    World cosmetic(m, 0);
    check(!cosmetic.sightLoss() && !cosmetic.radarLoss() && cosmetic.hash() == base.hash(),
          "Cosmetic weather changed the opening");
    for (auto w : {&base, &cosmetic})
        check(w->command(0, {Sweep, w->closest(0, Tank, m.home[0]), cell(25, 14)}), "Route rejected");
    for (int i = 0; i < 1200; ++i) {
        base.step();
        cosmetic.step();
        if (i % 50 == 0)
            check(base.hash() == cosmetic.hash(), "Cosmetic weather affected the simulation");
    }
    check(base.hash() == (advanced ? 1360870640275260414ull : 13963973793240221371ull) &&
              base.hash() == cosmetic.hash(),
          "Legacy battle changed");
    auto copy = std::make_unique<World>();
    for (auto w : {&base, &cosmetic}) {
        auto data = w->save();
        check(data.find(advanced ? "WATCH9 " : "WATCH8 ") == 0 && copy->restore(data) &&
                  copy->hash() == w->hash() && copy->start.environment == w->map.environment,
              "Legacy or cosmetic replay failed");
    }
}

// An isolated scout shares contacts with an ally. A severe storm leaves
// the outer contacts visible on the field but absent from the radar.
void coverage() {
    auto m = Map::arena(4, 21);
    m.teams[1] = 0;
    m.advanced = true;
    m.environment = weatherMap().environment;
    World g(m, 0);
    g.units.clear();
    g.walls.fill(0);
    for (auto &p : g.players)
        p.sight.fill(0);
    auto &observer = *g.find(g.create(0, Scout, cell(12, 20)));
    auto &near = *g.find(g.create(2, Tank, cell(16, 20)));
    auto &rim = *g.find(g.create(2, Tank, cell(20, 20)));
    g.survey();
    check(g.sightLoss() == 22 && g.radarLoss() == 55, "Unexpected storm strength");
    for (int s : {0, 1})
        check(g.radarVisible(s, observer) && g.radarVisible(s, near) && g.visible(s, rim) &&
                  !g.radarVisible(s, rim),
              "Lost allied contact or incorrect storm coverage");
    check(!g.radarVisible(3, rim) && !g.radarVisible(-1, rim), "Radar leaked a hidden unit");
    g.create(0, 228, observer.pos()); // Detector
    rim.hidden = 10;
    g.survey();
    check(!g.visible(0, rim), "Storm did not degrade the detector");
    g.map.environment.pattern = 1;
    g.survey();
    check(g.visible(0, rim) && g.radarVisible(1, rim), "Clear weather did not restore detection");
    rim.hidden = 0;
    g.tick = frontDuration;
    g.survey();
    check(g.sightLoss() == 40 && !g.visible(0, rim) && g.players[1].sight[rim.pos()] == 1,
          "Fog did not preserve remembered terrain");
    g.tick = 2 * frontDuration;
    g.survey();
    check(g.radarVisible(1, rim) && g.players[1].sight[rim.pos()] == 2, "Retreating fog did not reveal");
    g.map.environment = {0, 0, 5, 3, true};
    g.survey();
    check(g.sightLoss() == 42 && g.radarLoss() == 24, "Night or dust penalty missing");
    g.map.environment.intensity = 0;
    g.survey();
    check(g.sightLoss() == 10 && !g.radarLoss(), "Intensity zero still causes precipitation");
}

// The commander may engage a unit it can see directly even if the marker
// has faded. A hidden unit outside detector range must be indistinguishable
// from an empty field, including the commander's next purchase.
void commander() {
    auto decision = [](int pattern, bool hidden, bool absent, bool seen, bool signal) {
        auto m = weatherMap(pattern);
        m.bots[0] = 3;
        World g(m, 0);
        auto &tank = *g.find(g.create(0, Tank, cell(27, 31)));
        g.create(0, 228, cell(27, 32)); // Allied detector
        int contact = 0;
        if (!absent) {
            contact = g.create(1, Tank, cell(34, 31));
            auto &enemy = *g.find(contact);
            enemy.disabled = 100;
            enemy.hidden = hidden ? 100 : 0;
        }
        g.survey();
        if (contact)
            check(g.visible(0, *g.find(contact)) == seen &&
                      g.radarVisible(0, *g.find(contact)) == signal,
                  "Unexpected field or map marker visibility");
        for (int t = 0; t < 10; ++t)
            g.step();
        const auto &b = g.players[0].brain;
        check(bool(b.threat[int(ArmorClass::Heavy)]) == seen &&
                  (tank.mode == Attack && tank.focus == contact) == seen,
              "AI failed to respect weather-limited intelligence");
        auto &queue = g.find(g.closest(0, Camp, m.home[0]))->queue;
        check(!queue.empty(), "Missing AI production order");
        return std::make_pair(b.hash(), queue.front());
    };
    decision(0, true, false, true, true);
    decision(3, false, false, true, false);
    check(decision(3, true, false, false, false) == decision(3, false, true, false, false),
          "AI detected a concealed target through interference");
    check(decision(4, false, false, false, false) == decision(4, false, true, false, false),
          "AI saw armor through fog");
}

void playback() {
    auto m = weatherMap(1);
    m.environment.cycleMinutes = 1;
    m.bots[1] = 0;
    World g(m, 0);
    check(g.command(0, {Move, g.closest(0, Tank, m.home[0]), cell(10, 22)}), "Move rejected");
    std::map<int, uint64_t> marks;
    while (g.tick < 3 * frontDuration && g.winner < 0) {
        g.step();
        if (g.tick % frontDuration == 0)
            marks[g.tick] = g.hash();
    }
    check(marks.size() == 3, "Weather test ended before a storm");
    auto data = g.save();
    World restored;
    check(data.find("WATCH10 ") == 0 && restored.restore(data) && restored.hash() == g.hash() &&
              restored.map.environment == m.environment,
          "Tactical save did not restore");
    auto damaged = data;
    damaged.replace(0, 7, "WATCH9");
    check(!restored.restore(damaged), "Weather replay accepted a downgraded version");
    damaged = data;
    const std::string header = "TIDE5 2 0 1 12 1 1 3 1";
    damaged.replace(damaged.find(header), header.size(), "TIDE5 2 0 1 12 1 1 2 1");
    check(!restored.restore(damaged) && restored.hash() == g.hash(), "Changed weather escaped validation");
    ReplayTape tape;
    check(tape.load(data, restored), "Tactical recording not recognized");
    for (int front : {2, 1, 3}) {
        int t = front * frontDuration;
        check(tape.advance(restored, t, tape.end) && restored.hash() == marks.at(t),
              "Weather diverged on seek");
    }
}
} // namespace
int main() {
    try {
        sky();
        formats();
        legacy(false);
        legacy(true);
        coverage();
        commander();
        playback();
        std::cout << "Tactical weather, radar, fog, opt-in, legacy hashes and seeking passed\n";
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
