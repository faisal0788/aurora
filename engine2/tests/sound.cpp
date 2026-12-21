#include "sound.hpp"
#include <iostream>
#include <stdexcept>
using namespace tide;
static void check(bool ok, const char *what) {
    if (!ok)
        throw std::runtime_error(what);
}
int main(int argc, char **argv) {
    check(argc == 2, "Expected asset path");
    {
        Sound gust;
        gust.levels[Sound::Music] = 0;
        gust.sync(false, false, 0, true);
        std::vector<float> sample(Sound::Rate * 2);
        gust.render(sample.data(), Sound::Rate);
        check(std::all_of(sample.begin(), sample.end(), [](float x){return x == 0;}), "No phantom rain");
        auto storm = climateAt({21, 0, 3, 3}, 1.69f, true);
        gust.sync(false, false, 0, true, false, false, storm);
        gust.render(sample.data(), Sound::Rate);
        check(gust.atmosphere.strike == 0 && *std::max_element(sample.begin(), sample.end()) > .12f, "Thunder");
        gust.sync(false, false, 0, true, false, false, storm);
        check(gust.atmosphere.crack < .001f, "One thunder cue per strike");
        gust.levels[Sound::Battle] = 0;
        gust.sync(false, false, 0, true, false, false, storm);
        gust.render(sample.data(), Sound::Rate);
        check(std::all_of(sample.begin(), sample.end(), [](float x){return x == 0;}), "Weather mute");
    }
    Sound s;
    s.prepare(argv[1]);
    check(s.loaded == Sound::Click, "Incomplete PCM bank");
    check(s.samples[Sound::BuildLoop].size() == 16 * Sound::Rate &&
              s.samples[Sound::BattleLoop].size() == 32 * Sound::Rate,
          "Loop duration");
    std::vector<float> mix(Sound::Rate * 2);
    auto energy = [&](int side = 0) {
        double sum = 0;
        for (size_t i = side; i < mix.size(); i += 2) {
            check(std::isfinite(mix[i]) && std::abs(mix[i]) <= 1, "Limiter");
            sum += double(mix[i]) * mix[i];
        }
        return sum;
    };
    s.sync(false, false);
    s.render(mix.data(), Sound::Rate);
    check(energy() > 0 && energy(1) > 0, "Build score");
    s.sync(true, false);
    s.render(mix.data(), Sound::Rate);
    check(s.combat > .99f && energy() > 0, "Combat transition");
    s.levels[Sound::Music] = 0;
    s.sync(false, false);
    check(s.cue(Sound::MainGun, Sound::Battle, 1, -.85f), "Cannon");
    check(!s.cue(Sound::MainGun, Sound::Battle), "Rate limit");
    s.render(mix.data(), Sound::Rate);
    check(energy() > energy(1) * 2, "Positional pan");
    s.reset();
    for (int i = 0; i < 18; i++)
        check(s.cue(Sound::Blast, Sound::Battle, 1, 0, 0), "Battle allocation");
    check(!s.cue(Sound::Blast, Sound::Battle), "Battle reserve");
    check(s.cue(Sound::TeamSelect, Sound::Radio), "Radio reserve");
    check(!s.cue(Sound::TankMove, Sound::Radio), "Overlapping speech");
    check(s.cue(Sound::Warning, Sound::Alerts), "Alert reserve");
    s.render(mix.data(), Sound::Rate);
    check(energy() > 0 && s.duck < .99f, "Radio duck");
    s.reset();
    s.sync(false, false, 1, true);
    s.render(mix.data(), Sound::Rate);
    check(energy() > 0 && s.sea > .9f, "Shore ambience");
    s.reset();
    s.levels[Sound::Music] = 50;
    s.sync(false, false, 0, false, true);
    s.render(mix.data(), Sound::Rate);
    check(energy() > 0 && s.menu > .99f, "Menu score");
    s.sync(false, false, 0, false, false, true);
    s.render(mix.data(), Sound::Rate);
    check(s.alternate > .99f && energy() > 0, "Campaign score");
    for (int id = Sound::FleetCalls; id < Sound::Crossing; id++) {
        s.reset();
        check(s.cue(id, Sound::Radio), "Missing spoken cue");
        double speech = 0;
        for (float x : s.samples[id].data)
            speech += x * x;
        check(speech > .001 * s.samples[id].size() && s.samples[id].size() < 9 * Sound::Rate,
              "Invalid dialogue");
    }
    s.on = false;
    s.sync(false, false);
    s.render(mix.data(), Sound::Rate);
    check(energy() + energy(1) == 0, "Master mute");
    Sound missing;
    missing.prepare(std::string(argv[1]) + "/absent");
    missing.sync(true, false);
    check(missing.loaded == 0 && missing.cue(Sound::Click, Sound::Alerts), "No-bank fallback");
    missing.render(mix.data(), Sound::Rate);
    check(energy() > 0, "Silent fallback");
    std::cout << s.loaded << " samples, score, panning, priorities, mute and fallback passed\n";
}
