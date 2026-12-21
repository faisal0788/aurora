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
    string header = "SESSION2 " + to_string(me()) + " " + to_string(mission.chapter) + " " +
                    to_string(mission.delivered) + "\n";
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
    int operation;
    bool delivered;
    if (!(in >> tag >> s >> operation >> delivered) || tag != "SESSION2" || data.find('\n') == string::npos)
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
        initial.identify(World(old.start, 0), operation);
        initial.delivered = delivered;
    }
    start(std::move(old), Game, s);
    mission = initial;
    checkpoint = data;
    return true;
}
void restoreSlot(int i) {
    if (resumeData(load(slotPath(i))))
        note(string(slots[i]) + " restored");
    else {
        auto backup = slotPath(i);
        backup += ".bak";
        auto previous = load(backup);
        if (!resumeData(previous)) {
            note(string(slots[i]) + "   /   No compatible save");
            return;
        }
        // Rotate the damaged primary separately. The known-good backup remains recoverable.
        note(storeFile(slotPath(i), previous, true) ? "Recovered previous save"
                                                    : "Recovered backup   /   Could not repair save");
    }
}
void missionTick(bool wasSilenced) {
    auto &m = mission;
    if (m.active()) {
        bool reached = m.delivered;
        m.advance(g);
        if (m.chapter == Campaign::watch) {
            if (!reached && m.delivered) {
                dismissAlert("Escort the ferries to the quay");
                dismissAlert("Ferries depart in 30 seconds");
                dispatch("Convoy delivered", Harbor::harbor(), 2, S::Complete);
            }
            if (!wasSilenced && m.silenced(g))
                dispatch("Battery silenced", Harbor::battery(), 2, S::Complete);
            if (g.tick == Harbor::sail - Hz * 30 && !m.delivered)
                dispatch("Ferries depart in 30 seconds", cell(5, 5), 2, S::Warning);
            if (g.tick == Harbor::sail && !m.delivered)
                dispatch("Escort the ferries to the quay", Harbor::harbor(), 2, S::Warning);
        }
    }
    if (g.tick - saveStamp >= 90 * Hz && g.winner < 0 && m.result < 0) {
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
