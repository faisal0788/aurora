#pragma once
#include "environment.hpp"
namespace tide {
struct Climate {
    bool enabled = false;
    float hour = 12, rain = 0, storm = 0, fog = 0, dust = 0, cloud = 0, wind = 0, wet = 0;
    float night = 0, flash = 0, seconds = 0;
    int strike = 0;
    float strikeAge = 0;
};
inline Climate climateAt(const Environment &e, float elapsed, bool reduceFlash = false) {
    Climate a;
    if (e.startHour == 12 && e.cycleMinutes == 0 && (e.pattern == 0 || !e.intensity))
        return a;
    a.enabled = true;
    a.seconds = std::max(0.f, elapsed);
    const int tick = int(a.seconds * envHz);
    auto c = conditionsAt(e, tick);
    a.hour = e.cycleMinutes ? std::fmod(e.startHour + std::fmod(a.seconds, 60.f * e.cycleMinutes) * 24.f /
                                                          (60.f * e.cycleMinutes),
                                        24.f)
                            : float(e.startHour);
    a.rain = c.rain * .001f;
    a.storm = c.storm * .001f;
    a.fog = c.fog * .001f;
    a.dust = c.dust * .001f;
    // Smooth the astronomical twilight between whole simulation minutes.
    float dusk = std::clamp((std::abs(a.hour * 60 - 720) - 295) / 130, 0.f, 1.f);
    a.night = dusk * dusk * (3 - 2 * dusk);
    a.cloud = std::min(1.f, 1.05f * a.rain + .76f * a.fog + .53f * a.dust);
    a.wind = std::clamp(.18f + (.46f * a.rain + .45f * a.storm + .87f * a.dust) *
                                   (.90f + .1f * std::sin(1.53f * elapsed)),
                        0.f, 1.f);
    a.wet = std::min(1.f, 1.5f * a.rain);
    // Reconstruct drying analytically, including after a seek or cold reconnect.
    if (e.pattern == 1)
        for (int s = 5; s <= 75; s += 5)
            a.wet = std::max(a.wet, std::min(1.f, conditionsAt(e, tick - s * envHz).rain * .0015f) *
                                        (1.f - s / 80.f));
    auto strikeTime = [](int index) {
        return index * 8.f + 1.35f + ((uint32_t(index) * 2654435761u) >> 20) * .00088f;
    };
    a.strike = int(a.seconds / 8);
    if (a.seconds < strikeTime(a.strike))
        --a.strike;
    a.strikeAge = a.seconds - strikeTime(a.strike);
    if (a.storm > .12f && !reduceFlash && a.strikeAge < .58f && a.strike >= 0) {
        float t = a.strikeAge;
        a.flash = a.storm * (.66f * std::exp(-t * 8.f) + .52f * std::exp(-std::abs(t - .14f) * 16.f));
    }
    return a;
}
} // namespace tide
