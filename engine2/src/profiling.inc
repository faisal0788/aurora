// Opt-in, nonblocking timestamp pairs. The renderer has one GL context.
// Skip a sample rather than synchronizing the game thread to a busy GPU.
struct GPUProfile {
    enum Stage { Shadows, Terrain, Models, Effects, Resolve, HUD, End };
    static constexpr int Frames = 8;
    GLuint ids[Frames][End + 1]{};
    PFNGLQUERYCOUNTERPROC stamp = nullptr;
    PFNGLGETQUERYOBJECTIVPROC available = nullptr;
    PFNGLGETQUERYOBJECTUI64VPROC result = nullptr;
    PFNGLDELETEQUERIESPROC release = nullptr;
    bool pending[Frames]{};
    int slot = 0, samples = 0;
    double times[End]{};
    bool recording = false;
    void init() {
        auto enabled = SDL_getenv("TIDELINE_GPU_PROFILE");
        if (!enabled || std::strcmp(enabled, "1"))
            return;
        const auto *version = reinterpret_cast<const char *>(glGetString(GL_VERSION));
        if (!SDL_GL_ExtensionSupported("GL_ARB_timer_query") &&
            (!version || std::strncmp(version, "3.3", 3) < 0)) {
            std::cerr << "GPU timing unavailable (no timestamp queries)\n";
            return;
        }
        try {
            auto generate = art::entry<PFNGLGENQUERIESPROC>("glGenQueries");
            auto info = art::entry<PFNGLGETQUERYIVPROC>("glGetQueryiv");
            available = art::entry<PFNGLGETQUERYOBJECTIVPROC>("glGetQueryObjectiv");
            result = art::entry<PFNGLGETQUERYOBJECTUI64VPROC>("glGetQueryObjectui64v");
            release = art::entry<PFNGLDELETEQUERIESPROC>("glDeleteQueries");
            GLint bits = 0;
            info(GL_TIMESTAMP, GL_QUERY_COUNTER_BITS, &bits);
            if (!bits)
                throw std::runtime_error("no timestamp bits");
            stamp = art::entry<PFNGLQUERYCOUNTERPROC>("glQueryCounter");
            for (auto &row : ids)
                generate(End + 1, row);
        } catch (const std::exception &e) {
            std::cerr << "GPU timing unavailable (" << e.what() << ")\n";
        }
    }
    void report() {
        if (!samples)
            return;
        constexpr const char *names[] = {"shadows", "terrain", "models", "effects", "resolve", "hud"};
        std::cerr << "GPU mean ms (" << samples << " frames)";
        for (int i = 0; i < End; ++i)
            std::cerr << " " << names[i] << "=" << times[i] / samples;
        std::cerr << '\n';
    }
    void collect(int frame) {
        if (!pending[frame])
            return;
        GLint ready = 0;
        available(ids[frame][End], GL_QUERY_RESULT_AVAILABLE, &ready);
        if (!ready)
            return;
        pending[frame] = false;
        GLuint64 previous = 0;
        for (int i = 0; i <= End; ++i) {
            GLuint64 now;
            result(ids[frame][i], GL_QUERY_RESULT, &now);
            if (i && now >= previous)
                times[i - 1] += double(now - previous) * 1.e-6;
            previous = now;
        }
        if (++samples % 240 == 0)
            report();
    }
    void mark(Stage stage) {
        if (!stamp)
            return;
        if (stage == Shadows) {
            slot = (slot + 1) % Frames;
            collect(slot);
            recording = !pending[slot];
        }
        if (!recording)
            return;
        stamp(ids[slot][stage], GL_TIMESTAMP);
        if (stage == End) {
            pending[slot] = true;
            recording = false;
        }
    }
    void shutdown() {
        if (!stamp)
            return;
        for (int i = 0; i < Frames; ++i) {
            collect(i);
            release(End + 1, ids[i]);
        }
        report();
        *this = {};
    }
};
GPUProfile gpuProfile;
