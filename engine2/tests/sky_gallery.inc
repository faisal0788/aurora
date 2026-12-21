// These use the game renderer, world step, camera and skirmish settings. The
// accelerated solar clock is independent of unit motion for the time lapses.
static void skyGallery(GameApp &app, int shot) {
    auto &s = app.scene;
    s.quality = 3;
    s.renderScale = 100;
    app.guidance = false;
    app.x = app.y = -100;
    app.scroll = false;
    struct Take {
        int set;
        Environment env;
        float offset, rate;
        int frames;
    };
    const Take shots[] = {
        {0, {4, 1, 0, 3}, 0, 3, 600},     {0, {16, 0, 1, 3}, 235, 3.75f, 240}, {1, {22, 0, 0, 3}, 0, 1, 150},
        {0, {8, 0, 4, 3}, 0, 1, 150},     {1, {15, 0, 2, 3}, 0, 1, 150},       {0, {17, 0, 3, 3}, 0, 1, 150},
        {2, {21, 0, 3, 3}, 10, 1, 210},   {1, {16, 0, 5, 3}, 0, 1, 150},       {3, {23, 0, 0, 3}, 0, 1, 210},
        {0, {4, 1, 1, 3}, 0, 1.65f, 195},
    };
    auto render = [&](Take take, const char *still) {
        stageCoast(app, take.set, take.env);
        auto &g = app.g;
        app.dimensions();
        auto &c = s.cam;
        c.side = 0;
        // Render a separate mixer offline so frame capture never races the audio callback.
        Sound mix;
        std::ofstream audio;
        int lastTick = -1;
        if (!still) {
            mix.prepare(app.ui.assets);
            mix.levels[Sound::Music] = mix.levels[Sound::Radio] = 0;
            audio.exceptions(std::ios::badbit | std::ios::failbit);
            audio.open(app.profile / "field.f32", std::ios::binary);
        }
        for (int i = 0; i < take.frames; ++i) {
            int tick = 1 + i * Hz / 30;
            while (g.tick < tick && g.winner < 0)
                g.step();
            const float sec = i / 30.f;
            app.clock = sec + 10;
            s.time = sec;
            s.blend = (i * Hz % 30) / 30.f;
            s.environmentTime = take.offset + sec * take.rate;
            c.x = take.set == 0 ? 12.7f : take.set == 1 ? 14.f + sec * 2.12f : 21.1f;
            c.y = take.set == 0 ? 10.63f : take.set == 1 ? 15.8f : 15.45f;
            c.turn = (take.set == 2 ? .28f : -.53f) + (still ? 0.f : sec * .035f);
            c.tilt = take.set == 1 ? .62f : .81f;
            c.zoom = take.set == 0 ? 1.5f : take.set == 1 ? 2.07f : 1.55f;
            float u = float(i) / (take.frames - 1);
            if (shot == 0) {
                c.turn = -.53f + .68f * u;
                c.zoom = 1.58f - .12f * sinf(Pi * u);
            } else if (shot == 1) {
                c.turn = -.15f - .39f * u;
                c.zoom = 1.94f - .45f * u;
                c.y = 9.8f + u;
            } else if (shot == 3) {
                c.x = 11.1f + 2 * u;
                c.y = 8.45f;
                c.zoom = 2.03f;
                c.turn = .04f - .23f * u;
            } else if (shot == 4) {
                c.turn = .37f - u * .18f;
                c.tilt = .88f;
                c.zoom = 1.92f + .23f * u;
            } else if (shot == 5) {
                c.x = 11.1f + u;
                c.y = 10.f;
                c.zoom = 1.71f;
                c.turn = -.27f - .23f * u;
            } else if (shot == 7) {
                c.turn = -.2f - u * .25f;
                c.zoom = 1.6f;
                c.x += 1.1f;
                c.tilt = .75f;
            } else if (shot == 6) {
                c.turn = .33f - u * .38f;
                c.zoom = 1.48f + .23f * u;
            }
            if (take.set == 3) {
                c.x = 20.85f;
                c.y = 13.65f;
                c.turn = -.25f + .07f * sec;
                c.zoom = 1.91f;
                c.tilt = .70f;
            }
            if (still && i < take.frames - 3)
                continue;
            s.render(g);
            s.endFrame();
            if (glGetError() != GL_NO_ERROR)
                throw std::runtime_error("Weather render error");
            if (!still) {
                mix.sync(false, false, take.set == 0 ? 1.f : .22f, true, false, false, s.climate);
                if (i == 9 && (take.set == 0 || take.set == 2))
                    mix.cue(Sound::Flyby, Sound::Battle, .42f, .28f);
                if (lastTick != g.tick) {
                    lastTick = g.tick;
                    for (auto &v : g.shots)
                        if (v.total - v.life == 1)
                            mix.cue(v.missile() ? Sound::Rocket : Sound::MainGun, Sound::Battle, .44f,
                                    std::clamp((float(v.x) / U - c.x) * .13f, -.8f, .8f), .16f);
                    for (auto &f : g.effects)
                        if (!f.age && (f.type == 1 || f.type == 5))
                            mix.cue(Sound::Blast, Sound::Battle, .47f);
                }
                std::array<float, 2 * ((Sound::Rate + 29) / 30)> pcm{};
                int count = (i + 1) * Sound::Rate / 30 - i * Sound::Rate / 30;
                mix.render(pcm.data(), count);
                audio.write(reinterpret_cast<char *>(pcm.data()), 2 * count * sizeof(float));
            }
            if (!still || i == take.frames - 1) {
                char num[16];
                std::snprintf(num, sizeof num, "%04d", i);
                grab(app, app.profile / (string(still ? still : num) + ".bmp"));
            }
        }
        std::cout << (still ? still : "movie") << " tick " << g.tick << " hash " << g.hash() << " clock "
                  << s.climate.hour << " flash " << s.climate.flash << std::endl;
    };
    if (shot != -1) {
        render(shots[shot], nullptr);
        return;
    }
    const char *names[] = {"clear", "dawn",  "sunset", "midnight",   "fog",   "rain",
                           "storm", "flash", "dust",   "headlights", "combat"};
    for (int j = 0; j < 11; ++j) {
        int hour[] = {12, 6, 18, 0, 8, 15, 15, 15, 16, 22, 21};
        int pattern[] = {0, 0, 0, 0, 4, 2, 3, 3, 5, 0, 3};
        render({j == 9    ? 1
                : j == 10 ? 2
                          : 0,
                {hour[j], 0, pattern[j], 3},
                j == 7 ? 1.37f : 4.f,
                0,
                85},
               names[j]);
    }
}
