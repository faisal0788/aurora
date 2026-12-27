#include "opening.hpp"
#include "audio_device.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <vector>
#define PL_MPEG_IMPLEMENTATION
#include "../third_party/pl_mpeg.h"

namespace tide {
namespace {
struct Line {
    double start, end;
    std::string text;
};

// The bundled SRT uses a single line per cue, also used for the standalone cut.
std::vector<Line> readLines(const std::filesystem::path &path) {
    std::ifstream file(path);
    std::vector<Line> result;
    std::string row;
    while (std::getline(file, row)) {
        int h, m, s, ms, h2, m2, s2, ms2;
        if (std::sscanf(row.c_str(), "%2d:%2d:%2d,%3d --> %2d:%2d:%2d,%3d",
                        &h, &m, &s, &ms, &h2, &m2, &s2, &ms2) != 8 || !std::getline(file, row))
            continue;
        if (!row.empty() && row.back() == '\r')
            row.pop_back();
        result.push_back({h*3600 + m*60 + s + .001*ms, h2*3600 + m2*60 + s2 + .001*ms2, row});
    }
    return result;
}

struct Projection {
    Playback device = 0;
    unsigned texture = 0;
    int width = 0, height = 0, decoded = 0, presented = 0;
    std::vector<uint8_t> pixels;
    ~Projection() {
        if (device) {
            closePlayback(device);
        }
        if (texture)
            glDeleteTextures(1, &texture);
    }
    static void video(plm_t *, plm_frame_t *frame, void *data) {
        auto &p = *static_cast<Projection *>(data);
        if (int(frame->width) != p.width || int(frame->height) != p.height)
            return;
        plm_frame_to_rgb(frame, p.pixels.data(), p.width * 3);
        ++p.decoded;
    }
    static void audio(plm_t *, plm_samples_t *pcm, void *data) {
        auto &p = *static_cast<Projection *>(data);
#ifdef TIDE_NATIVE
        SDL_PutAudioStreamData(p.device, pcm->interleaved, pcm->count * 2 * sizeof(float));
#else
        SDL_QueueAudio(p.device, pcm->interleaved, pcm->count * 2 * sizeof(float));
#endif
    }
    void draw(SDL_Window *window, Painter &ui, const std::vector<Line> &script, double clock,
              bool captions, bool large, bool paused, bool hint) {
        int w, h;
        drawableSize(window, w, h);
        if (w < 1 || h < 1)
            return;
        glViewport(0, 0, w, h);
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        ui.begin(w, h, 1);
        if (presented != decoded) {
            glBindTexture(GL_TEXTURE_2D, texture);
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
            presented = decoded;
        }
        float scale = std::min(float(w) / width, float(h) / height);
        float l = (w - width * scale) / 2, bottom = (h + height * scale) / 2;
        ui.portrait(texture, l, bottom, width * scale, -height * scale, false);
        if (captions) {
            int size = std::max(16, int(std::min(w / 1.78f, float(h)) * (large ? .046f : .032f)));
            float top = std::min(bottom + .44f*size, h - 1.72f*size);
            for (const auto &line : script) {
                if (clock < line.start || clock >= line.end)
                    continue;
                ui.text(line.text, w*.5f+1, top+2, size, 0x000000, true, 1, w*.93f);
                ui.text(line.text, w*.5f, top, size, 0xffffff, true, 1, w*.93f);
                break;
            }
        }
        if (paused || hint) {
            auto msg = paused ? "Space   Resume      C   Subtitles      Esc   Skip"
                              : "Space   Pause      C   Subtitles      Esc   Skip";
            ui.text(msg, w*.97f, h*.032f, std::max(13, h/53), 0xc2dae0, false, 2, w*.9f);
        }
        ui.flush();
        presentFrame(window);
    }
};
} // namespace

IntroResult playOpening(SDL_Window *window, Painter &ui, bool audio, bool captions, bool large) {
    const auto assets = std::filesystem::u8path(ui.assets);
    const auto file = assets / "SilentChannel.mpg";
#ifdef _WIN32
    auto *input = _wfopen(file.c_str(), L"rb");
#else
    auto *input = std::fopen(file.c_str(), "rb");
#endif
    if (!input)
        return IntroResult::Unavailable;
    std::unique_ptr<plm_t, decltype(&plm_destroy)> movie(plm_create_with_file(input, 1), plm_destroy);
    auto *film = movie.get();
    if (!film || !plm_has_headers(film))
        return IntroResult::Unavailable;
    Projection p;
    p.width = plm_get_width(film);
    p.height = plm_get_height(film);
    if (p.width != 1536 || p.height != 640 || plm_get_framerate(film) != 24)
        return IntroResult::Unavailable;
    const auto lines = readLines(assets / "SilentChannel.srt");
    p.pixels.resize(p.width * p.height * 3);
    glGenTextures(1, &p.texture);
    glBindTexture(GL_TEXTURE_2D, p.texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, p.width, p.height, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
    plm_set_video_decode_callback(film, Projection::video, &p);
    if (audio && plm_get_samplerate(film) == 48000) {
        SDL_AudioSpec spec{};
        spec.freq = 48000;
        spec.format = AUDIO_F32SYS;
        spec.channels = 2;
#ifdef TIDE_NATIVE
        p.device = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
#else
        spec.samples = 512;
        p.device = SDL_OpenAudioDevice(nullptr, 0, &spec, nullptr, 0);
#endif
    }
    if (p.device) {
        plm_set_audio_decode_callback(film, Projection::audio, &p);
        plm_set_audio_lead_time(film, .16);
    } else {
        plm_set_audio_enabled(film, 0);
    }
    // Prebuffer before starting the clock. Keep input responsive between video frames.
    plm_decode(film, .001);
    if (!p.decoded)
        return IntroResult::Unavailable;
    bool paused = false, redraw = true;
    if (p.device)
        pausePlayback(p.device, 0);
    auto last = SDL_GetPerformanceCounter();
    double elapsed = 0, hintUntil = 0;
    while (!plm_has_ended(film) && elapsed < 65.) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT || (windowEvent(e, SDL_WINDOWEVENT_CLOSE)))
                return IntroResult::Quit;
            bool down = e.type == SDL_KEYDOWN && !e.key.repeat;
            if (e.type == SDL_MOUSEBUTTONDOWN || (down && (keyCode(e) == SDLK_ESCAPE ||
                                                        keyCode(e) == SDLK_RETURN)))
                return IntroResult::Shown;
            if (windowEvent(e))
                redraw = true;
            if ((down && keyCode(e) == SDLK_SPACE) ||
                (!paused && windowEvent(e, SDL_WINDOWEVENT_MINIMIZED))) {
                paused = !paused;
                if (p.device)
                    pausePlayback(p.device, paused);
                redraw = true;
            }
            if (down && keyCode(e) == SDLK_c) {
                captions = !captions;
                redraw = true;
            }
            if (down || (e.type == SDL_MOUSEMOTION && elapsed > .5))
                hintUntil = elapsed + 2;
        }
        auto now = SDL_GetPerformanceCounter();
        if (!paused) {
            double dt = double(now - last) / SDL_GetPerformanceFrequency();
            elapsed += dt;
            plm_decode(film, dt);
        }
        last = now;
        if (redraw || p.presented != p.decoded) {
            p.draw(window, ui, lines, elapsed, captions, large, paused, elapsed < hintUntil);
            redraw = false;
        }
        SDL_Delay(paused ? 12 : 2);
    }
    return IntroResult::Shown;
}
}
