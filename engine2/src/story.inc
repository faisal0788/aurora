// This state belongs to the local commander. The director only issues ordinary orders.
static_assert(S::StoryLines == script::Count, "Record every line in campaign_script.inc");
int chapterChoice = 0, cleared = 0, shotIndex = 0;
std::array<int, Campaign::count> bestTimes{};
float shotAge = 0, shotDuration = 0;
float handX = 0, handY = 0, handStill = 0;
bool largeCaptions = false, relaxedPace = false, epilogue = false;
World aftermath{Map::coast(), 0}; // The finished battle, held while its closing scene plays.
bool unlocked(int index) const {
    return index >= 0 && index < Campaign::count && (!index || (cleared & (1 << (index - 1))));
}
void storeCareer() {
    std::string data = "CHANNEL2 " + to_string(int(relaxedPace));
    for (int t : bestTimes)
        data += " " + to_string(t);
    if (!storeFile(profile / "silent-channel.progress", data + "\n"))
        note("Could not save campaign progress");
}
void readCareer() {
    for (auto file : {"silent-channel.progress", "silent-channel.progress.bak"}) {
        std::istringstream in(load(profile / file));
        std::string header;
        std::array<int, Campaign::count> times{};
        int pace = 0;
        if (!(in >> header >> pace) || header != "CHANNEL2" || pace < 0 || pace > 1)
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
        relaxedPace = pace;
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
    storeCareer();
    chapterChoice = std::min(Campaign::count - 1, i + 1);
}

// Radio. One voice at a time, and the subtitle stays up as long as the
// recording. With no sound the line is held for a comfortable reading time.
std::deque<int> radioQueue;
int onAir = -1;
float airAge = 0, airTime = 0;
float lineTime(int line) const {
    float voice = sound.samples[S::Story + line].size() / float(S::Rate);
    return std::max(voice, std::strlen(script::lines[line].text) * .048f + .6f);
}
void clearRadio() {
    radioQueue.clear();
    onAir = -1;
    sound.reserve(false);
}
void transmit(int line) {
    onAir = line;
    airAge = 0;
    airTime = lineTime(line) + .45f;
    sound.reserve(true);
    sound.speak(S::Story + line, script::lines[line].who == script::Light);
}
void pumpRadio(float dt) {
    for (int line : mission.radio)
        radioQueue.push_back(line);
    mission.radio.clear();
    if (onAir >= 0 && (airAge += dt) >= airTime) {
        onAir = -1;
        if (radioQueue.empty())
            sound.reserve(false);
    }
    if (onAir < 0 && !radioQueue.empty()) {
        int line = radioQueue.front();
        radioQueue.pop_front();
        transmit(line);
    }
}

// Cutscenes. The camera follows authored moves over a staged battlefield.
const std::vector<CameraMove> &reel() const {
    auto &b = Campaign::brief(mission.chapter);
    return !epilogue                                          ? b.opening
           : !b.alternate.empty() && !mission.lampSaved() ? b.alternate
                                                              : b.ending;
}
void raiseCurtain(World next) {
    g = std::move(next);
    acc = 0;
    selection().clear();
    scene.clearPoses();
    scene.build(g.map);
    scene.lampLit = !epilogue || mission.lampSaved();
}
void beginScene(int n) {
    shotIndex = n;
    shotAge = 0;
    sound.reset();
    auto &shot = reel()[n];
    shotDuration = std::max(shot.hold, lineTime(shot.line) + 1.1f);
    // Leave a beat of picture and weather before the first voice.
    onAir = -1;
}
void beginFilm(bool ending) {
    epilogue = ending;
    clearRadio();
    raiseCurtain(World(Campaign::stageMap(mission.chapter, ending), 0, false, true));
    switchPage(Film);
    scene.reveal = true;
    beginScene(0);
}
void finishFilm() {
    sound.reset();
    clearRadio();
    if (epilogue) {
        epilogue = false;
        raiseCurtain(std::move(aftermath));
        switchPage(Finished);
        return;
    }
    launchChapter(mission.chapter, false);
}
void launchChapter(int i, bool cinema) {
    if (i < 0 || i >= Campaign::count)
        return;
    epilogue = false;
    clearRadio();
    start(World(Campaign::map(i), 0, false, true), Game);
    mission.identify(g, i, relaxedPace);
    checkpoint = sessionState();
    message.clear();
    resetCoach();
    if (cinema)
        beginFilm(false);
    else {
        scene.cam.side = sidebar;
        scene.lampLit = true;
        home();
        if (g.map.landing)
            selection().clear();
    }
}
// Widescreen bars. The lower bar also holds the subtitles.
float filmBand() const {
    float bar = std::max(58.f, (h - w / 2.35f) / 2);
    return captions ? std::max(bar, largeCaptions ? 128.f : 104.f) : bar;
}
float filmTop() const { return std::max(58.f, (h - w / 2.35f) / 2); }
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
    // The pointer leaves the picture after two seconds without movement.
    handStill = x == handX && y == handY ? handStill + dt : 0;
    handX = x;
    handY = y;
    const float lead = shotIndex ? .30f : 1.6f;
    bool waiting = shotAge < lead;
    shotAge += dt;
    if (waiting && shotAge >= lead) {
        transmit(reel()[shotIndex].line);
        if (!shotIndex)
            shotDuration += lead - .3f;
    }
    if (shotAge >= shotDuration) {
        if (shotIndex + 1 >= int(reel().size())) {
            finishFilm();
            return;
        }
        beginScene(shotIndex + 1);
    }
    acc += std::min(dt, .25f);
    while (acc >= 1.f / Hz) {
        Campaign::perform(g, mission.chapter, epilogue, !mission.lampSaved());
        g.step();
        scene.follow(g);
        acc -= 1.f / Hz;
    }
    airAge += dt;
    auto &shot = reel()[shotIndex];
    float t = scene.reduceMotion ? 1.f : std::min(1.f, shotAge / shotDuration);
    // Ease in and out, but never come to a dead stop before the cut.
    float u = .35f * t + .65f * t * t * (3 - 2 * t);
    auto mix = [&](float a, float b) { return a + (b - a) * u; };
    scene.cam.x = mix(shot.x0, shot.x1) + .5f;
    scene.cam.y = mix(shot.y0, shot.y1) + .5f;
    scene.cam.side = 0;
    scene.cam.zoom = mix(shot.zoom0, shot.zoom1);
    scene.cam.turn = mix(shot.turn0, shot.turn1);
    scene.cam.tilt = mix(shot.tilt0, shot.tilt1);
    frameStage(filmTop(), filmBand());
}
// Fade between shots. The first and last fades are longer.
float filmFade() const {
    float in = shotIndex ? .28f : .9f, out = shotIndex + 1 == int(reel().size()) ? .8f : .28f;
    float left = shotDuration - shotAge;
    return 1 - std::clamp(std::min(shotAge / in, left / out), 0.f, 1.f);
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
