// Run against an isolated loopback host, never a user's public server.
static void observerSmoke(GameApp &app, int port) {
    if (port < 1 || port > 65535)
        throw std::invalid_argument("Invalid test host");
    app.endpoint = "127.0.0.1:" + to_string(port);
    app.action(Multiplayer);
    auto shot = [&](string name) {
        app.frame();
        if (glGetError() != GL_NO_ERROR)
            throw std::runtime_error("Observer graphics failure");
        grab(app, app.profile / (name + ".bmp"));
        SDL_GL_SwapWindow(app.window);
    };
    auto wait = [&](auto done) {
        auto began = SDL_GetTicks();
        while (SDL_GetTicks() - began < 10000) {
            app.update(.01f);
            if (done())
                return;
            SDL_Delay(4);
        }
        throw std::runtime_error("Observer test timed out");
    };
    app.action(JoinQuick);
    wait([&] { return app.link->hasPreview && app.link->queuePosition == 1; });
    shot("queue");
    app.action(Back);
    app.action(Multiplayer);
    app.action(JoinWatch);
    wait([&] { return app.link->hasPreview && app.watching(); });
    shot("spectator");
    Client p, q;
    auto a = std::make_unique<World>(), b = std::make_unique<World>();
    p.join("127.0.0.1", port, JoinMode::Quick);
    q.join("127.0.0.1", port, JoinMode::Quick);
    wait([&] {
        p.poll(*a);
        q.poll(*b);
        return app.page == Game && app.g.tick >= 5;
    });
    if (!app.scene.reveal || !app.g.map.advanced || app.send({Boost}) || !app.savedSeat.empty())
        throw std::runtime_error("Invalid spectator state");
    shot("observer");
    app.key(SDLK_TAB, KMOD_NONE);
    app.update(.01f);
    if (app.me() != 1 || app.scene.reveal)
        throw std::runtime_error("Switching team vision failed");
    app.key(SDLK_SPACE, KMOD_NONE);
    app.key(SDLK_t, KMOD_NONE);
    app.update(.01f);
    if (!app.scene.reveal || !app.mapOpen)
        throw std::runtime_error("Observer chart failed");
    shot("overview");
    app.action(QuitMatch);
    std::cout << "PASS matchmaking queue, spectator join, live feed, team vision and read-only controls\n";
}
