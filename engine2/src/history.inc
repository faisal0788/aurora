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
    return profile / "private-seat-8";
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
        c->resume(savedSeat);
        std::istringstream in(savedSeat);
        string host, port;
        in >> host >> port;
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
    auto name = folder / (to_string(stamp) + "-" + to_string(g.hash()) + ".watch8");
    auto title = mission.active() ? string(Campaign::brief(mission.chapter).title)
                                  : string(link ? "Private match" : "Skirmish") + "   /   " +
                                        doctrines[g.players[me()].faction].name;
    string data = "RECORD8 " + to_string(me()) + " " + to_string(g.tick) + " " + title + "\n" + g.save();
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
        if (it->path().extension() != ".watch8" || !it->is_regular_file(ec))
            continue;
        Recording r;
        r.path = it->path();
        std::ifstream file(r.path, std::ios::binary);
        string header;
        if (!(file >> header >> r.seat >> r.length) || header != "RECORD8" || r.seat < 0 ||
            r.seat >= MaxPlayers || r.length < 0 || r.length > 360000)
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
        tape.end != archive[n].length) {
        note("Recording is damaged or incompatible");
        return;
    }
    start(std::move(*world), Replay, archive[n].seat);
    scene.cam.side = 0;
    frameStage(0, 0);
    playing = true;
    showAll = false;
    playSpeed = 1;
    playbackClock = 0;
    seekTick = -1;
}
void jumpReplay(int t) {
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
        tape.advance(g, g.tick + frames, frames);
        watchBattle();
    }
    if (g.tick == tape.end)
        playing = false;
    scene.blend = playbackClock;
}
