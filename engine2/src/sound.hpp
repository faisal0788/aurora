#pragma once
#include "audio_device.hpp"
#include "weather_audio.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include <string>
#include <string_view>
#include <filesystem>
#include <cstdint>

namespace tide {
// One immutable sample bank, one callback, no locks, allocations or file I/O on the audio thread.
// The main thread locks the device only to submit a cue or change the mix targets.
struct Sound {
    enum Bus { Music, Radio, Battle, Alerts, Buses };
    static constexpr int StoryLines = 78; // One clip for each row of campaign_script.inc.
    enum Cue {
        BuildLoop,
        BattleLoop,
        MainGun,
        Gate,
        Blast,
        TankSelect,
        TankReady,
        TankMove,
        TankFlank,
        TankTarget,
        TankFire,
        TankHit,
        TankClear,
        TeamSelect,
        TeamAlert,
        TeamMove,
        TeamCross,
        TeamCover,
        TeamContact,
        TeamAttack,
        TeamSecure,
        PilotSelect,
        PilotReady,
        PilotEast,
        PilotCoast,
        PilotTarget,
        PilotAttack,
        PilotBreak,
        PilotReturn,
        FleetCalls,
        Story = FleetCalls + 96,
        Construction = Story + StoryLines,
        Promotion,
        Crossing,
        Ridge,
        Surf,
        Gust,
        Flyby,
        Click,
        Confirm,
        Pick,
        Warning,
        Offline,
        Complete,
        Standby,
        Victory,
        Loss,
        Carrier,
        Rifle,
        Rocket,
        Impact,
        Wreck,
        Fleet0,
        Fleet1,
        Fleet2,
        Count
    };
    static constexpr int Rate = 32000;
    struct Sample {
        std::vector<float> data;
        int channels = 1;
        int size() const { return int(data.size()) / channels; }
        float at(int frame, int ch) const { return data[frame * channels + (channels == 2 ? ch : 0)]; }
    };
    struct Channel {
        int cue = -1, bus = Battle;
        float pos = 0, left = 0, right = 0, step = 1;
    };
    struct Guard {
        Playback d;
        explicit Guard(Playback device) : d(device) {
            if (d) {
#ifdef TIDE_NATIVE
                SDL_LockAudioStream(d);
#else
                SDL_LockAudioDevice(d);
#endif
            }
        }
        ~Guard() {
            if (d) {
#ifdef TIDE_NATIVE
                SDL_UnlockAudioStream(d);
#else
                SDL_UnlockAudioDevice(d);
#endif
            }
        }
    };
    std::array<Sample, Count> samples;
    std::array<Channel, 24> channels{};
    std::array<uint64_t, Count> next{};
    std::array<int, Buses> levels{48, 88, 74, 78};
    std::array<float, Buses> gain{};
    uint64_t cursor = 0, duckUntil = 0, radioUntil = 0;
    float combat = 0, tense = 0, duck = 1, room = 0;
    float sea = 0, weather = 0, menu = 0, menuTarget = 0, coast = 0, field = 0, alternate = 0,
          alternateTarget = 0;
    WeatherAudio atmosphere{};
    bool on = true, enabled = false, reserved = false;
    int loaded = 0;
    Playback dev = 0;
    bool loadClip(int i, const std::string &file) {
        SDL_AudioSpec fmt{};
        Uint8 *raw = nullptr;
        Uint32 bytes = 0;
        if (!SDL_LoadWAV(file.c_str(), &fmt, &raw, &bytes))
            return false;
        if (fmt.freq != Rate || fmt.format != AUDIO_S16LSB || fmt.channels < 1 || fmt.channels > 2 ||
            bytes < 2u * fmt.channels || bytes % (2 * fmt.channels)) {
            SDL_FreeWAV(raw);
            return false;
        }
        auto &out = samples[i];
        out.channels = fmt.channels;
        out.data.resize(bytes / 2);
        auto pcm = reinterpret_cast<const Sint16 *>(raw);
        for (unsigned j = 0; j < bytes / 2; ++j)
            out.data[j] = Sint16(SDL_SwapLE16(pcm[j])) / 32768.f;
        SDL_FreeWAV(raw);
        return true;
    }
    void prepare(const std::string &assets) {
        const char *names[] = {"Score/Build-120bpm-8bars",
                               "Score/Battle-120bpm-16bars",
                               "Effects/Main-gun",
                               "Effects/Foundry-door",
                               "Effects/Ashfall",
                               "Bastion/select",
                               "Bastion/ready",
                               "Bastion/move",
                               "Bastion/flank",
                               "Bastion/target",
                               "Bastion/fire",
                               "Bastion/damaged",
                               "Bastion/clear",
                               "Rifle-team/select",
                               "Rifle-team/alert",
                               "Rifle-team/move",
                               "Rifle-team/cross",
                               "Rifle-team/cover",
                               "Rifle-team/contact",
                               "Rifle-team/attack",
                               "Rifle-team/secure",
                               "Kestrel/select",
                               "Kestrel/takeoff",
                               "Kestrel/move",
                               "Kestrel/coast",
                               "Kestrel/target",
                               "Kestrel/attack",
                               "Kestrel/break",
                               "Kestrel/return"};
        static_assert(sizeof(names) / sizeof(*names) == FleetCalls);
        loaded = 0;
        for (int i = 0; i < FleetCalls; ++i)
            loaded +=
                loadClip(i, assets + "/audio/" + (i >= TankSelect ? "Voices/" : "") + names[i] + ".wav");
        for (int id = FleetCalls; id < Construction; ++id) {
            std::string name =
                id < Story ? std::to_string(id - FleetCalls) : "story" + std::to_string(id - Story);
            loaded += loadClip(id, assets + "/audio/Radio/" + name + ".wav");
        }
        loaded += loadClip(Construction, assets + "/audio/Radio/construction.wav");
        loaded += loadClip(Promotion, assets + "/audio/Radio/promoted.wav");
        const char *extra[] = {"Score/Crossing", "Score/Ridge", "Effects/Surf", "Effects/Gust",
                               "Effects/Flyby"};
        for (int id = Crossing; id < Click; ++id)
            loaded += loadClip(id, assets + "/audio/" + extra[id - Crossing] + ".wav");
        // Short earcons remain audible with a missing optional voice or score bank.
        auto pattern = [&](int id, float duration, std::initializer_list<float> pitches, float hiss = 0.f) {
            auto &wave = samples[id].data;
            float last = 0;
            unsigned rng = 2371u * id;
            for (float pitch : pitches)
                for (int i = 0; i < int(duration * Rate); ++i) {
                    float t = float(i) / Rate, u = t / duration;
                    rng = rng * 1664525u + 1013904223u;
                    float noise = float(rng >> 16) / 32768.f - 1;
                    last += std::clamp(pitch * .001f, .06f, .94f) * (noise - last);
                    float body = sinf(6.283185f * t * pitch * (1 - hiss * u * .38f));
                    float v = body * (1 - hiss) + hiss * (id == Rifle ? noise : last * 2);
                    wave.push_back(v * std::min(1.f, t * 500) * (1 - u) * (1 - u) * .62f);
                }
        };
        pattern(Click, .055f, {741});
        pattern(Confirm, .065f, {475});
        pattern(Pick, .062f, {882});
        pattern(Warning, .12f, {932, 698, 932});
        pattern(Offline, .18f, {523, 392, 261});
        pattern(Complete, .095f, {587, 880});
        pattern(Standby, .12f, {494, 392});
        pattern(Victory, .225f, {330, 494, 659, 740, 988});
        pattern(Loss, .28f, {330, 277, 220, 165});
        // The Light opens every call with the same three falling tones.
        pattern(Carrier, .17f, {784, 659, 523});
        pattern(Rifle, .073f, {760, 465, 605}, .9f);
        pattern(Rocket, .45f, {310}, .88f);
        pattern(Impact, .134f, {175}, .76f);
        pattern(Wreck, .49f, {91}, .79f);
        pattern(Fleet0, .075f, {620, 930});
        pattern(Fleet1, .088f, {330, 247});
        pattern(Fleet2, .08f, {784, 988, 740});
    }
    void init(const std::string &assets) {
        prepare(assets);
        SDL_AudioSpec fmt{};
        fmt.freq = Rate;
        fmt.format = AUDIO_F32SYS;
        fmt.channels = 2;
#ifdef TIDE_NATIVE
        dev = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &fmt,
            [](void *owner, SDL_AudioStream *stream, int additional, int) {
                // SDL requests bytes in the input format, before device conversion.
                float pcm[1024];
                constexpr int stride = 2 * sizeof(float);
                while (additional > 0) {
                    int frames = std::min(512, (additional + stride - 1) / stride);
                    static_cast<Sound *>(owner)->render(pcm, frames);
                    if (!SDL_PutAudioStreamData(stream, pcm, frames * stride))
                        break;
                    additional -= frames * stride;
                }
            }, this);
#else
        fmt.samples = 512;
        fmt.userdata = this;
        fmt.callback = [](void *self, Uint8 *stream, int bytes) {
            static_cast<Sound *>(self)->render(reinterpret_cast<float *>(stream),
                                               bytes / (2 * sizeof(float)));
        };
        dev = SDL_OpenAudioDevice(nullptr, 0, &fmt, nullptr, 0);
#endif
        if (dev)
            pausePlayback(dev, false);
    }
    void sync(bool hot, bool quiet, float water = 0, bool outdoors = false, bool inMenu = false,
              bool ridge = false, const Climate &conditions = {}) {

        Guard lock(dev);
        enabled = on;
        menuTarget = inMenu && samples[Crossing].size() ? 1.f : 0.f;
        alternateTarget = ridge && samples[Ridge].size() ? 1.f : 0.f;
        coast = std::clamp(water, 0.f, 1.f);
        field = outdoors ? 1 : 0;
        atmosphere.set(outdoors && on ? conditions : Climate{});
        for (int i = 0; i < Buses; ++i)
            gain[i] = .01f * levels[i];
        tense = hot && !quiet ? 1.f : 0.f;
        room = quiet ? .38f : 1.f;
        if (!on) {
            for (auto &ch : channels)
                ch.cue = -1;
            radioUntil = duckUntil = cursor;
        }
    }
    void reset() {
        Guard lock(dev);
        for (auto &ch : channels)
            ch.cue = -1;
        next.fill(0);
        duckUntil = radioUntil = cursor;
        tense = combat = 0;
        atmosphere = {};
    }
    bool cue(int id, int bus, float level = 1, float pan = 0, float cooldown = .09f, float pitch = 1) {
        if (!on || !levels[bus] || id < 0 || id >= Count || !samples[id].size())
            return false;
        Guard lock(dev);
        if (cursor < next[id] || (bus == Radio && (reserved || cursor < radioUntil)))
            return false;
        // Reserve channels even in a full-scale battle.
        int begin = bus == Battle  ? 0
                    : bus == Radio ? 18
                                   : 19,
            end = bus == Battle  ? 18
                  : bus == Radio ? 19
                                 : 24;
        int pick = -1;
        for (int i = begin; i < end; ++i)
            if (channels[i].cue < 0) {
                pick = i;
                break;
            }
        if (pick < 0) {
            if (bus != Alerts || level < .6f)
                return false;
            pick = 19;
        }
        float p = std::clamp(pan, -.95f, .95f);
        channels[pick] = {id, bus, 0, level * std::sqrt(1 - p), level * std::sqrt(1 + p), pitch};
        next[id] = cursor + uint64_t(cooldown * Rate);
        if (bus == Radio)
            radioUntil = cursor + uint64_t(samples[id].size() / pitch) + Rate / 6;
        if (bus == Radio || (bus == Alerts && level > .55f))
            duckUntil = std::max(duckUntil, cursor + uint64_t(samples[id].size() / pitch) + Rate / 5);
        return true;
    }
    // Story lines own the radio. A unit reply in progress gives way, and new
    // replies stay off the air until the conversation is over.
    void reserve(bool hold) {
        Guard lock(dev);
        reserved = hold;
        if (!hold)
            return;
        for (auto &ch : channels)
            if (ch.cue >= 0 && ch.bus == Radio)
                ch.cue = -1;
        radioUntil = cursor;
    }
    void speak(int id, bool tones) {
        reserve(true);
        if (!on || !levels[Radio] || id < 0 || id >= Count || !samples[id].size())
            return;
        Guard lock(dev);
        channels[18] = {id, Radio, 0, .95f, .95f, 1};
        radioUntil = cursor + samples[id].size();
        duckUntil = std::max(duckUntil, radioUntil + Rate / 5);
        if (tones && samples[Carrier].size() && channels[23].cue < 0)
            channels[23] = {Carrier, Radio, 0, .16f, .16f, 1};
    }
    void play(int note) { cue(note == 730 ? Click : note == 870 ? Pick : Confirm, Alerts, .24f); }
    void render(float *out, int frames) {
        std::fill_n(out, frames * 2, 0.f);
        if (!enabled)
            return;
        for (int n = 0; n < frames; n++, cursor++) {
            combat += std::clamp(tense - combat, -1.f / (Rate * 3), 1.f / Rate);
            duck += (cursor < duckUntil ? .39f - duck : 1.f - duck) * (cursor < duckUntil ? .004f : .00011f);
            menu += (menuTarget - menu) * .00016f;
            alternate += (alternateTarget - alternate) * .00019f;
            sea += (coast - sea) * .00008f;
            weather += (field - weather) * .00011f;
            atmosphere.frame(out + 2 * n, gain[Battle] * room);
            for (int i : {int(BuildLoop), int(BattleLoop), int(Crossing), int(Ridge), int(Surf), int(Gust)}) {
                auto &clip = samples[i];
                if (!clip.size())
                    continue;
                int pos = int(cursor % clip.size());
                float part = i == Crossing ? menu
                             : i == BattleLoop
                                 ? (1 - menu) * combat
                                 : (1 - menu) * (1 - combat) * (i == Ridge ? alternate : 1 - alternate);
                float v = i == Surf || i == Gust
                              ? gain[Battle] * weather * (i == Surf ? (.32f + .15f*atmosphere.wind) * sea : .13f * (1 - sea * .8f) + .22f*atmosphere.wind)
                              : part * gain[Music] * room * duck * .86f;
                if (v < .00005f)
                    continue;
                for (int c = 0; c < 2; ++c)
                    out[2 * n + c] += clip.at(pos, c) * v;
            }
        }
        for (auto &ch : channels)
            if (ch.cue >= 0) {
                const auto &clip = samples[ch.cue];
                float vol = gain[ch.bus];
                for (int n = 0; n < frames; n++) {
                    int i = int(ch.pos);
                    if (i >= clip.size()) {
                        ch.cue = -1;
                        break;
                    }
                    out[2 * n] += clip.at(i, 0) * ch.left * vol;
                    out[2 * n + 1] += clip.at(i, 1) * ch.right * vol;
                    ch.pos += ch.step;
                }
            }
        for (int i = 0; i < frames * 2; ++i)
            out[i] = out[i] / (1 + .45f * std::abs(out[i]) + out[i] * out[i] * .22f);
    }
};
} // namespace tide
