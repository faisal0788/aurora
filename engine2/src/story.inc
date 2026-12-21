// This state belongs to the local commander. The director only issues ordinary orders.
int chapterChoice = 0, cleared = 0, shotIndex = 0;
std::array<int, Campaign::count> bestTimes{};
float shotAge = 0, shotDuration = 0;
bool largeCaptions = false;
bool unlocked(int index) const {
    return index >= 0 && index < Campaign::count &&
           (index <= Campaign::watch || (cleared & (1 << (index - 1))));
}
void readCareer() {
    for (auto file : {"campaign.progress", "campaign.progress.bak"}) {
        std::istringstream in(load(profile / file));
        std::string header;
        std::array<int, Campaign::count> times{};
        if (!(in >> header) || header != "CHANNEL1")
            continue;
        int index = 0;
        for (int &time : times) {
            if (!(in >> time) || time < 0 || time > 360000)
                break;
            ++index;
        }
        if (index != Campaign::count)
            continue;
        bestTimes = times;
        for (int i = 0; i < index; i++)
            if (times[i])
                cleared |= 1 << i;
        break;
    }
    for (int i = 0; i < Campaign::count; i++)
        if (!bestTimes[i] && unlocked(i)) {
            chapterChoice = i;
            break;
        }
}
void completeChapter() {
    int i = mission.chapter;
    if (i < 0 || mission.result != 0)
        return;
    if (!bestTimes[i] || g.tick < bestTimes[i])
        bestTimes[i] = g.tick;
    cleared |= 1 << i;
    std::string data = "CHANNEL1";
    for (int t : bestTimes)
        data += " " + to_string(t);
    if (!storeFile(profile / "campaign.progress", data + "\n"))
        note("Could not save campaign progress");
    chapterChoice = std::min(Campaign::count - 1, i + 1);
    sound.reset();
    sound.cue(S::Story + i * 4 + 3, S::Radio, .89f);
}
void beginScene(int n) {
    shotIndex = n;
    shotAge = 0;
    sound.reset();
    auto id = S::Story + mission.chapter * 4 + n;
    shotDuration = std::max(4.4f, sound.samples[id].size() / float(S::Rate) + .65f);
    sound.cue(id, S::Radio, .93f);
}
void finishIntro() {
    sound.reset();
    switchPage(Game);
    scene.reveal = false;
    scene.cam.side = sidebar;
    scene.clearPoses();
    home();
    if (mission.chapter == Campaign::watch)
        dispatch("Rally escorts at the shipyard", cell(10, 5), 1, S::Complete);
}
void launchChapter(int i, bool cinema) {
    if (i < 0 || i >= Campaign::count)
        return;
    start(World(Campaign::map(i), 0), Game);
    mission.identify(g, i);
    checkpoint = sessionState();
    message.clear();
    if (cinema) {
        switchPage(Film);
        scene.reveal = true;
        beginScene(0);
    } else
        finishIntro();
}
// Keep the stage filled at the board edge, including on ultrawide displays.
float filmBand() const {
    return captions ? (largeCaptions ? 144.f : 123.f) : 39.f;
}
void frameStage(float top, float bottom) {
    auto &cam = scene.cam;
    float xmin = 0, xmax = 0, ymin = 0, ymax = 0;
    for (float sx : {0.f, cam.w})
        for (float sy : {top, cam.h - bottom}) {
            auto p = cam.ground(sx, sy);
            xmin = std::min(xmin, p.x - cam.x);
            xmax = std::max(xmax, p.x - cam.x);
            ymin = std::min(ymin, p.y - cam.y);
            ymax = std::max(ymax, p.y - cam.y);
        }
    float magnify = std::max({1.f, (xmax - xmin) / (Width - .4f), (ymax - ymin) / (Height - .4f)});
    cam.zoom *= magnify;
    cam.x = std::clamp(cam.x, .1f - xmin / magnify, Width - .1f - xmax / magnify);
    cam.y = std::clamp(cam.y, .1f - ymin / magnify, Height - .1f - ymax / magnify);
}
void directScene(float dt) {
    shotAge += dt;
    if (shotAge >= shotDuration) {
        if (shotIndex == 2) {
            finishIntro();
            return;
        }
        beginScene(shotIndex + 1);
    }
    auto &shot = Campaign::brief(mission.chapter).scenes[shotIndex];
    float t = scene.reduceMotion ? 1.f : std::min(1.f, shotAge / shotDuration);
    float u = t * t * (3 - 2 * t);
    auto p = center(shot.from) * (1 - u) + center(shot.to) * u;
    scene.cam.x = p.x;
    scene.cam.y = p.y;
    scene.cam.side = 0;
    scene.cam.zoom = 1.34f + .39f * u;
    scene.cam.turn = (shotIndex == 1 ? -1 : 1) * (.16f + .19f * u);
    scene.cam.tilt = .81f + .11f * u;
    frameStage(78, filmBand());
}
float coastMix() const {
    if (page != Game && page != Film && page != Replay)
        return 0;
    int total = 0, sea = 0;
    for (int i = -6; i <= 6; i += 2)
        for (int j = -6; j <= 6; j += 2) {
            int c = cell(int(scene.cam.x) + i, int(scene.cam.y) + j);
            if (valid(c) && (page == Film || (page == Replay && showAll) || g.players[me()].sight[c])) {
                total++;
                if (g.map.tile[c] == Water || g.map.tile[c] == Sand)
                    sea++;
            }
        }
    return std::min(1.f, sea * 2.3f / std::max(1, total));
}
