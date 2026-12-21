#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cmath>

namespace tide {
// Map metadata. A fixed clear noon is the original renderer and preserves legacy tapes.
struct Environment {
    int startHour = 12, cycleMinutes = 0, pattern = 0, intensity = 2;
    bool tactical = false;
    bool valid() const {
        return startHour >= 0 && startHour < 24 && cycleMinutes >= 0 && cycleMinutes <= 120 && pattern >= 0 &&
               pattern <= 5 && intensity >= 0 && intensity <= 3;
    }
    bool operator==(const Environment &e) const {
        return startHour == e.startHour && cycleMinutes == e.cycleMinutes && pattern == e.pattern &&
               intensity == e.intensity && tactical == e.tactical;
    }
    bool operator!=(const Environment &e) const { return !(*this == e); }
};
struct Conditions {
    int rain = 0, storm = 0, fog = 0, dust = 0, dark = 0, minute = 720;
};
inline int easeWeather(int x) {
    x = std::clamp(x, 0, 1000);
    return (x * x / 1000) * (3000 - 2 * x) / 1000;
}
inline constexpr int envHz = 20;
inline constexpr int frontDuration = 52 * envHz;
inline int patternAt(const Environment &e, int front) {
    // Marine fog, two differently shaped squalls and a drier offshore gust.
    constexpr int fronts[] = {0, 4, 2, 3, 2, 0, 5, 0, 2, 3, 4, 0};
    return e.pattern != 1 ? e.pattern : fronts[unsigned(front) % 12];
}
inline Conditions conditionsAt(const Environment &e, int tick) {
    Conditions out;
    tick = std::max(tick, 0);
    if (e.cycleMinutes > 0) {
        int64_t period = int64_t(e.cycleMinutes) * 60 * envHz;
        out.minute = int((e.startHour * 60 + (tick % period) * 1440 / period) % 1440);
    } else
        out.minute = e.startHour * 60;
    out.dark = easeWeather((std::abs(out.minute - 720) - 295) * 1000 / 130);
    if (!e.pattern || !e.intensity)
        return out;
    int front = tick / frontDuration;
    int a = patternAt(e, front), b = patternAt(e, front + 1);
    int w = easeWeather((tick % frontDuration - 27 * envHz) * 1000 / (25 * envHz));
    const auto weight = [&](int pattern) {
        int strength = e.intensity == 1 ? 390 : e.intensity == 2 ? 720 : 1000;
        return ((a == pattern ? 1000 - w : 0) + (b == pattern ? w : 0)) * strength / 1000;
    };
    out.storm = weight(3);
    out.rain = weight(2) * 3 / 4 + out.storm;
    out.fog = weight(4);
    out.dust = weight(5);
    return out;
}
} // namespace tide
