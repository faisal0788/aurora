// Player preferences are local. Only accepted world orders enter the simulation journal.
int bindingPage = 0;
int keyCapture = -1, uiScale = 100, slider = -1, saveSlot = 0;
static constexpr const char *slots[] = {"Command", "North", "South", "Reserve", "Auto"};
static constexpr const char *keysLabel[] = {
    "Deploy",       "Unload", "Service", "Range",  "Attack move", "Stop",   "Pause",  "Last alert",
    "Tactical map", "Orders", "Guard",   "Patrol", "Formation",   "Stance", "Escort", "Same type"};
static constexpr std::array<int, 16> defaults{SDLK_d, SDLK_u, SDLK_f, SDLK_r, SDLK_a, SDLK_x, SDLK_p, SDLK_j,
                                              SDLK_t, SDLK_o, SDLK_g, SDLK_y, SDLK_v, SDLK_h, SDLK_m, SDLK_c};
std::array<int, 16> keymap = defaults;
void sanitizeBindings() {
    std::set<int> used;
    for (int &key : keymap)
        if (key < int(SDLK_a) || key > int(SDLK_z) || key == SDLK_q || key == SDLK_e || !used.insert(key).second)
            key = 0;
    for (int &key : keymap)
        if (!key)
            for (int candidate : defaults)
                if (used.insert(candidate).second) {
                    key = candidate;
                    break;
                }
}
string checkpoint;
int saveStamp = 0;
bool briefing = false;
fs::path slotPath(int i) const {
    return profile / (string("tideline-8-") + slots[i] + ".save");
}
string sessionState() const {
    if (link || g.tick > 360000 || g.journal.size() > 120000 || g.winner >= 0 || mission.result >= 0)
        return {};
    auto data = g.save();
    string header = "SESSION3 " + to_string(me()) + " " + to_string(mission.chapter);
    for (int v : {mission.stage, mission.since, mission.flags, mission.relaxed})
        header += " " + to_string(v);
    header += "\n";
    if (header.size() + data.size() > 8000000)
        return {};
    return header + data;
}
bool saveSlotTo(int i) {
    auto data = sessionState();
    return !data.empty() && storeFile(slotPath(i), data);
}
bool resumeData(const string &data) {
    if (link || data.empty())
        return false;
    std::istringstream in(data.substr(0, data.find('\n')));
    string tag;
    int s;
    int operation, stage = 0, since = 0, flags = 0, pace = 0;
    if (!(in >> tag >> s >> operation) || data.find('\n') == string::npos)
        return false;
    // Beta 5 skirmish saves are still good. Its campaign has been replaced.
    if (tag == "SESSION2") {
        if (operation >= 0) {
            note("This save is from the earlier campaign");
            return false;
        }
    } else if (tag != "SESSION3" || !(in >> stage >> since >> flags >> pace) || stage < 0 || stage > 7 ||
               since < 0 || flags < 0 || pace < 0 || pace > 1)
        return false;
    World old;
    if (!old.restore(data.substr(data.find('\n') + 1)) || !old.active(s) || old.botLevel(s) ||
        old.winner != -1)
        return false;
    Campaign initial;
    if (operation < -1 || operation >= Campaign::count)
        return false;
    if (operation >= 0) {
        if (s || old.start.encode() != Campaign::map(operation).encode())
            return false;
        initial.identify(World(old.start, 0), operation, pace);
        initial.stage = stage;
        initial.since = std::min(since, old.tick);
        initial.flags = flags;
    }
    clearRadio();
    epilogue = false;
    start(std::move(old), Game, s);
    mission = initial;
    resetCoach();
    checkpoint = data;
    return true;
}
void restoreSlot(int i) {
    message.clear();
    if (resumeData(load(slotPath(i))))
        note(string(slots[i]) + " restored");
    else {
        auto backup = slotPath(i);
        backup += ".bak";
        auto previous = load(backup);
        if (!resumeData(previous)) {
            if (message.empty() || clock >= messageEnd)
                note(string(slots[i]) + "   /   No compatible save");
            return;
        }
        // Rotate the damaged primary separately. The known-good backup remains recoverable.
        note(storeFile(slotPath(i), previous, true) ? "Recovered previous save"
                                                    : "Recovered backup   /   Could not repair save");
    }
}
// Goals as they stood on the last tick, to announce each one as it is met.
std::vector<Goal> known;
void missionTick() {
    if (mission.active()) {
        mission.advance(g);
        auto goals = mission.goals(g);
        for (const auto &goal : goals)
            if (goal.done && valid(goal.at))
                for (const auto &old : known)
                    if (old.at == goal.at && !old.done && old.label.substr(0, 9) == goal.label.substr(0, 9))
                        dispatch("Done   /   " + goal.label, goal.at, 1, S::Complete);
        known = std::move(goals);
    }
    if (g.tick - saveStamp >= 90 * Hz && g.winner < 0 && mission.result < 0) {
        saveStamp = g.tick;
        auto data = sessionState();
        if (!data.empty()) {
            checkpoint = std::move(data);
            if (!storeFile(slotPath(4), checkpoint))
                note("Could not write autosave");
        }
    }
}
void updateSlider() {
    if (slider >= 0 && slider < Sound::Buses) {
        sound.levels[slider] = std::clamp(int(std::round((x - (w / 2 + 88)) * 100.f / 211)), 0, 100);
    }
}
int shortcut(int k) const {
    for (int i = 0; i < int(keymap.size()); i++)
        if (keymap[i] == k)
            return defaults[i];
    for (int key : defaults)
        if (k == key)
            return 0;
    return k;
}
void bindKey(SDL_Keycode k) {
    int i = keyCapture;
    if (k == SDLK_ESCAPE) {
        keyCapture = -1;
        return;
    }
    if (k < SDLK_a || k > SDLK_z || k == SDLK_q || k == SDLK_e) {
        note("Use a letter other than Q or E");
        return;
    }
    for (int &code : keymap)
        if (code == int(k))
            code = keymap[i];
    keymap[i] = k;
    keyCapture = -1;
}
