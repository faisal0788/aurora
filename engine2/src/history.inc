struct Recording {
    fs::path path;
    string label;
    int length = 0, seat = 0;
};
std::vector<Recording> archive;
ReplayTape tape;
int archivePage = 0, seekTick = -1, playSpeed = 1;
bool playing = false, showAll = false;
float playbackClock = 0;
string savedSeat;
fs::path seatFile() const {
    return profile / "private-seat-9";
}
void keepSeat(const string &code) {
    if (code == savedSeat)
        return;
    auto path = seatFile();
    std::error_code ec;
    if (code.empty()) {
        fs::remove(path, ec);
        savedSeat.clear();
        return;
    }
    // A short-lived bearer ticket. Never copy to a save, a replay or a diagnostic.
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out)
        return;
#ifndef _WIN32
    fs::permissions(path, fs::perms::owner_read | fs::perms::owner_write, fs::perm_options::replace, ec);
    if (ec) {
        out.close();
        fs::remove(path, ec);
        return;
    }
#endif
    out << code;
    out.close();
    if (out)
        savedSeat = code;
}
void reconnectSeat() {
    auto c = std::make_unique<Client>();
    try {
        c->setStatsPath(profile / "multiplayer.stats");
#ifdef TIDE_NATIVE
        addTransport(*c);
#endif
        c->resume(savedSeat);
        std::istringstream in(savedSeat);
        string host, port;
        in >> host >> port;
        if (host.empty() || host[0] != '@')
            endpoint = host + ":" + port;
        link = std::move(c);
        switchPage(Waiting);
    } catch (const std::exception &e) {
        note(e.what());
    }
}
bool recordMatch() {
    if (g.tick <= 0 || g.tick > 360000 || g.journal.size() > 120000)
        return false;
    auto folder = profile / "replays";
    std::error_code ec;
    fs::create_directories(folder, ec);
    if (ec)
        return false;
    auto stamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                     std::chrono::system_clock::now().time_since_epoch())
                     .count();
    const bool modern = g.map.advanced;
    auto name = folder / (to_string(stamp) + "-" + to_string(g.hash()) + (modern ? ".watch9" : ".watch8"));
    auto title = mission.active() ? string(Campaign::brief(mission.chapter).title)
                                  : string(watching()                  ? "Spectated"
                                           : link && link->matchmaking ? "Quick match"
                                           : link                      ? "Private match"
                                                                       : "Skirmish") +
                                        "   /   " + doctrines[g.players[me()].faction].name;
    if (modern)
        title += "   /   Advanced";
    string data = (modern ? "RECORD9 " : "RECORD8 ") + to_string(me()) + " " + to_string(g.tick) + " " +
                  title + "\n" + g.save();
    return data.size() <= 8000000 && storeFile(name, data);
}
void browse() {
    menu();
    switchPage(Archive);
    archive.clear();
    archivePage = 0;
    std::error_code ec;
    fs::directory_iterator it(profile / "replays", ec), end;
    for (; !ec && it != end; it.increment(ec)) {
        bool modern = it->path().extension() == ".watch9";
        if ((!modern && it->path().extension() != ".watch8") || !it->is_regular_file(ec))
            continue;
        Recording r;
        r.path = it->path();
        std::ifstream file(r.path, std::ios::binary);
        string header;
        if (!(file >> header >> r.seat >> r.length) || header != (modern ? "RECORD9" : "RECORD8") ||
            r.seat < 0 || r.seat >= MaxPlayers || r.length < 0 || r.length > 360000)
            continue;
        char label[80]{};
        if (!(file >> std::ws).getline(label, sizeof(label)))
            continue;
        r.label = label;
        archive.push_back(std::move(r));
    }
    std::sort(archive.begin(), archive.end(), [](auto &a, auto &b) { return a.path > b.path; });
}
void openReplay(int n) {
    if (n < 0 || n >= int(archive.size()))
        return;
    auto data = load(archive[n].path);
    auto pos = data.find('\n');
    auto world = std::make_unique<World>();
    if (pos == string::npos || !tape.load(data.substr(pos + 1), *world) || !world->active(archive[n].seat) ||
        world->map.advanced != (archive[n].path.extension() == ".watch9") || tape.end != archive[n].length) {
        note("Recording is damaged or incompatible");
        return;
    }
    markerFile = archive[n].path;
    markerFile += ".marks";
    markers.clear();
    std::istringstream marks(load(markerFile));
    for (int at, count = 0; count < 64 && marks >> at; ++count)
        if (at >= 0 && at <= tape.end)
            markers.insert(at);
    start(std::move(*world), Replay, archive[n].seat);
    scene.cam.side = 0;
    frameStage(0, 0);
    playing = true;
    showAll = false;
    playSpeed = 1;
    playbackClock = 0;
    seekTick = -1;
}
fs::path markerFile;
std::set<int> markers;
void markReplay() {
    if (markerFile.empty() || seekTick >= 0)
        return;
    if (!markers.erase(g.tick)) {
        if (markers.size() >= 64) {
            note("64 markers saved");
            return;
        }
        markers.insert(g.tick);
    }
    string data;
    for (int tick : markers)
        data += to_string(tick) + "\n";
    if (!storeFile(markerFile, data))
        note("Could not save markers");
    else
        note(markers.count(g.tick) ? "Marker saved" : "Marker removed");
}
void seekMark(int dir) {
    if (markers.empty()) {
        note("Press B to mark a moment");
        return;
    }
    auto it = dir > 0 ? markers.upper_bound(g.tick) : markers.lower_bound(g.tick);
    if (dir < 0)
        it = std::prev(it == markers.begin() ? markers.end() : it);
    playing = false;
    jumpReplay(it == markers.end() ? *markers.begin() : *it);
}
void findOrder(int dir) {
    playing = false;
    jumpReplay(tape.adjacentOrder(seekTick < 0 ? g.tick : seekTick, dir));
}
bool replayKey(SDL_Keycode k, SDL_Keymod mods) {
    if (k == SDLK_b)
        markReplay();
    else if (k == SDLK_n)
        seekMark(mods & KMOD_SHIFT ? -1 : 1);
    else if (k == SDLK_COMMA || k == SDLK_PERIOD)
        action(TickStep, k == SDLK_COMMA ? -1 : 1);
    else if ((mods & KMOD_CTRL) && (k == SDLK_LEFT || k == SDLK_RIGHT))
        findOrder(k == SDLK_LEFT ? -1 : 1);
    else if (k >= SDLK_1 && k <= SDLK_8)
        observerSeat(k - SDLK_1);
    else
        return false;
    return true;
}
void jumpReplay(int t) {
    followUnit = 0;
    seekTick = std::clamp(t, 0, tape.end);
    scene.clearPoses();
    playbackClock = 0;
    sound.reset();
}
void advanceReplay(float dt) {
    if (seekTick >= 0) {
        if (tape.advance(g, seekTick, 180)) {
            seekTick = -1;
            beginWatch();
            scene.clearPoses();
        }
    } else if (playing) {
        playbackClock += dt * playSpeed * Hz;
        int frames = int(playbackClock);
        playbackClock -= frames;
        while (frames-- > 0) {
            tape.advance(g, g.tick + 1, 1);
            scene.follow(g);
        }
        watchBattle();
    }
    if (g.tick == tape.end)
        playing = false;
    scene.blend = playbackClock;
}
