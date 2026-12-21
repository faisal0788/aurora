#pragma once
#include "climate.hpp"
#include <cmath>
#include <cstdint>

namespace tide {
// A stereo weather bed at the mixer's fixed 32 kHz. Independent noise streams
// and resonators keep rainfall diffuse. The first thunder crack is centered,
// then the low rumble rolls out in stereo. No source of simulation entropy.
struct WeatherAudio {
    struct Air {
        uint32_t state;
        float fine = 0, mid = 0, gust = 0, low = 0, sub = 0, drop = 0;
        float sample(float rain, float wind, float roll, float crack) {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            float x = float(state >> 8) * (1.f / 8388608.f) - 1;
            drop = drop * .986f + (state < 2800000 ? 1.f : 0.f);
            fine += .66f * (x - fine);
            mid += .19f * (x - mid);
            gust += .046f * (x - gust);
            low += .019f * (x - low);
            sub += .006f * (low - sub);
            return rain * ((fine - mid) * (.043f + drop * .075f) + (mid - gust) * .055f) +
                   wind * (gust - low) * .19f + roll * (low - sub) * 1.9f + crack * (mid - low) * .45f;
        }
    };
    Air left{0xc0278f4u}, right{0x9ff3a61u};
    float rain = 0, wind = 0, targetRain = 0, targetWind = 0, roll = 0, crack = 0, tail = 0;
    int strike = -1;
    void set(const Climate &c) {
        targetRain = c.rain;
        targetWind = c.wind * std::min(1.f, c.storm + c.rain + 1.4f * c.dust);
        if (!c.enabled) {
            strike = -1;
            tail = crack = roll = 0;
        }
        // Delay sound after the visual strike. Seeking beyond a bolt must not
        // trigger a late crack, and holding a paused frame cannot repeat it.
        float delay = .28f + .07f * (c.strike & 3);
        if (c.strike >= 0 && c.strike != strike && c.strikeAge >= delay) {
            strike = c.strike;
            if (c.strikeAge < delay + .4f && c.storm > .12f) {
                crack = tail = c.storm;
                roll = 0;
            }
        }
    }
    void frame(float *out, float gain) {
        if (targetRain + targetWind + rain + wind + tail + roll < 1e-5f)
            return;
        rain += .00057f * (targetRain - rain);
        wind += .00038f * (targetWind - wind);
        roll += .00083f * (tail - roll);
        tail *= .99996f;
        crack *= .99952f;
        float a = left.sample(rain, wind, roll, crack);
        float b = right.sample(rain, wind, roll, crack);
        out[0] += gain * (a + b * .25f);
        out[1] += gain * (b + a * .25f);
    }
};
} // namespace tide
