void optionsPanel() {
    float l = w / 2 - 393, r = w / 2 + 18, t = h / 2 - 320;
    commandPanel(l - 29, t - 12, 844, 664);
    logo(l, t + 18, 33);
    text("Settings", l + 52, t + 11, 30, Light, true);
    text("TIDELINE    /    COMMAND", r + 363, t + 23, 12, Teal, true, 2);
    ui.rect(l, t + 67, 785, 1, Edge);
    text("DISPLAY  &  CAMERA", l, t + 84, 13, Dim, true);
    text("SOUND & SUBTITLES", r, t + 84, 13, Dim, true);
    static constexpr const char *quality[] = {"Low", "Medium", "High", "Ultra"};
    static constexpr const char *speeds[] = {"Slow", "Medium", "Fast"};
    auto option = [&](float a, int row, const string &label, int id) {
        btn(a, t + 112 + row * 45, 368, 37, label, id);
    };
    option(l, 0, fullscreen ? "Fullscreen" : "Windowed", ToggleFullscreen);
    option(l, 1, string("Graphics     /     ") + quality[scene.quality], ToggleDetail);
    option(l, 2, scene.renderScale ? "World resolution     /     " + to_string(scene.renderScale) + "%"
                                  : "World resolution     /     Performance", RenderScale);
    option(l, 3, "Interface scale     /     " + to_string(uiScale) + "%", InterfaceSize);
    option(l, 4, scroll ? "Edge scrolling     /     On" : "Edge scrolling     /     Off", ToggleScroll);
    option(l, 5, string("Pan speed     /     ") + speeds[speed], Speed);
    option(l, 6, scene.contrast ? "High contrast     /     On" : "High contrast     /     Off",
           ToggleContrast);
    option(l, 7, scene.reduceFlash ? "Reduced flashes     /     On" : "Reduced flashes     /     Off",
           ToggleFlash);
    option(l, 8, guidance ? "Field guide     /     On" : "Field guide     /     Off", ToggleGuide);
    option(l, 9, scene.reduceMotion ? "Reduced motion     /     On" : "Reduced motion     /     Off",
           ToggleMotion);
    option(r, 0,
           !sound.dev ? "Audio device unavailable"
           : sound.on ? "Audio     /     On"
                      : "Audio     /     Off",
           ToggleAudio);
    static constexpr const char *tracks[] = {"Score", "Voices", "Battle", "Alerts"};
    for (int i = 0; i < S::Buses; ++i) {
        float y = t + 168 + i * 31, x = r + 70, value = sound.levels[i] * .01f;
        text(tracks[i], r, y - 8, 14);
        ui.rect(x, y, 211, 4, Edge);
        ui.rect(x, y, 211 * value, 4, Teal);
        ui.circle(x + 211 * value, y + 2, 6, slider == i ? Gold : Light);
        text(to_string(sound.levels[i]) + "%", r + 357, y - 8, 14, Light, true, 2);
        buttons.push_back({x - 9, y - 12, 229, 28, Adjust, i});
    }
    text("Subtitles", r, t + 290, 15, Light, true);
    btn(r + 140, t + 282, 111, 33, "On", SetSubtitles, 1, captions);
    btn(r + 257, t + 282, 111, 33, "Off", SetSubtitles, 0, !captions);
    text("Subtitle size", r, t + 330, 14, Light);
    btn(r + 140, t + 322, 111, 33, "Standard", SubtitleSize, 0, !largeCaptions);
    btn(r + 257, t + 322, 111, 33, "Large", SubtitleSize, 1, largeCaptions);
    btn(r, t + 362, 169, 28, bindingPage ? "Field keys   2 / 2" : "Hotkeys   1 / 2", HotkeyPage);
    text("Q / E rotate the view", r + 365, t + 371, 13, Dim, false, 2);
    for (int slot = 0; slot < 8; ++slot) {
        int i = bindingPage * 8 + slot;
        float a = r + slot % 2 * 190, b = t + 393 + slot / 2 * 34;
        text(keysLabel[i], a, b + 6, 14, Light, true);
        btn(a + 110, b, 65, 29, keyCapture == i ? "..." : SDL_GetKeyName(keymap[i]), Bind, i,
            keyCapture == i);
    }
    btn(r, t + 531, 368, 30, keyCapture < 0 ? "Reset hotkeys" : "Press a letter   /   Esc to cancel",
        ResetKeys);
    ui.rect(l, t + 572, 785, 1, Edge);
    text(scene.renderScale ? "World resolution keeps the interface at native detail."
                           : "Performance caps the battlefield at 1080p. The interface stays sharp.",
         l, t + 599, 14, Dim);
    btn(r + 126, t + 586, 242, 44, "Save and return", Back, 0, true);
}
#include "presentation.inc"
string timeLabel(int tick) const {
    int t = tick / Hz;
    return to_string(t / 60) + ":" + (t % 60 < 10 ? "0" : "") + to_string(t % 60);
}
string guidePrompt() {
    if (!guidance || link || mission.active())
        return {};
    auto &p = g.players[me()];
    auto has = [&](int k) { return g.closest(me(), k, g.map.home[me()]) != 0; };
    if (!has(Hub) && has(Rig))
        return string("Select mobile HQ, press ") + SDL_GetKeyName(keymap[0]) + " on clear ground";
    if (!has(Hub))
        return {};
    if (p.finished())
        return string("Select ") + p.item(p.plan).name + " again and place it";
    if (p.plan >= 0)
        return p.held ? "Resume the paused build" : "Construction funded as credits arrive";
    if (!has(Reactor))
        return "Build a " + string(p.item(Reactor).name) + " to power your base";
    if (!has(Depot))
        return "Place a " + string(p.item(Depot).name) + " near crystals";
    if (!has(Miner))
        return "Train a miner under Units  /  Ore";
    if (!logbook.hadIncome)
        return "Follow the miner to its first delivery";
    if (!has(Camp))
        return string("Build a ") + p.item(Camp).name + " for infantry";
    if (!logbook.rallied)
        return "Select a factory, then right-click a rally point";
    if (logbook.firstRaid < 0)
        return "Guard the approaches to your refinery";
    return {};
}
void battlefieldInfo() {
    bool lost = link && link->lobby && (link->reconnecting || link->connected < link->humans);
    if (lost) {
        ui.rect((w - sidebar) / 2 - 173, 128, 346, 42, Shade);
        text(link->reconnecting ? "Reconnecting to host…" : "Match paused   /   Reconnecting player",
             (w - sidebar) / 2, 140, 15, Gold, true, 1);
    }
    auto &info = logbook;
    float right = w - sidebar - 18;
    if (!ordersOpen && captions && info.until > g.tick) {
        float mid = (w - sidebar) * .5f;
        ui.rect(mid - 190, captionTop(), 380, 41, Color(Shade, .89));
        text(info.subtitle, mid, captionTop() + 10, largeCaptions ? 20 : 15, Light, true, 1);
    }
    if (!standings && !ordersOpen) {
        string hint = guidePrompt();
        if (mission.active()) {
            auto &b = Campaign::brief(mission.chapter);
            float top = 76;
            ui.rect(18, top, 336, 113, Color(Shade, .92f));
            text(b.title, 32, top + 9, 15, Gold, true);
            text(timeLabel(b.seconds * Hz), 338, top + 10, 14, Dim, true, 2);
            auto goals = mission.goals(g);
            for (int j = 0; j < 3; ++j) {
                auto &goal = goals[j];
                int dest = goal.at;
                if (mission.chapter == Campaign::watch && j == 1 && !mission.delivered)
                    for (int id : mission.boats)
                        if (mission.friendly(g, id)) {
                            dest = g.find(id)->pos();
                            break;
                        }
                float y = top + 34 + j * 24;
                if (over(24, y - 2, 323, 23))
                    ui.rect(24, y - 2, 323, 23, Deck);
                text(goal.done ? "✓" : "0" + to_string(j + 1), 32, y, 14, goal.done ? Teal : Gold, true);
                text(goal.label, 62, y, 14, goal.done ? Teal : Light);
                buttons.push_back({24, y - 2, 323, 23, Jump, dest});
                float mx = w - sidebar + 14 + (cx(goal.at) + .5f) * (sidebar - 28) / Width,
                      my = 64 + (cy(goal.at) + .5f) * 158 / Height;
                ui.outline(mx - 5, my - 5, 10, 10, goal.done ? Teal : Gold, 2);
            }
        } else if (!hint.empty()) {
            ui.rect(18, 76, 363, 35, Color(Shade, .87));
            text(hint, 30, 85, 13, Light, true);
            btn(346, 79, 31, 28, "×", ToggleGuide);
        }
    }
    int i = 0;
    for (auto &a : info.feed) {
        if (i >= 3 || (ordersOpen && right < 782))
            break;
        float y = (standings ? 128 + g.map.count * 36 : 137) + i++ * 39;
        float x = right - 294;
        unsigned col = a.success ? Teal : a.priority >= 2 ? Red : a.priority == 1 ? Gold : Dim;
        ui.rect(x, y, 294, 34, Color(over(x, y, 294, 34) ? Deck : Shade, .93));
        ui.rect(x, y, 3, 34, col);
        text(a.label, x + 12, y + 8, 14, Light, true);
        text("›", right - 17, y + 2, 21, col, true, 1);
        buttons.push_back({x, y, 294, 34, Jump, a.at});
        float mx = w - sidebar + 14 + (cx(a.at) + .5f) * (sidebar - 28) / Width,
              my = 64 + (cy(a.at) + .5f) * 158 / Height;
        ui.circle(mx, my, 5, col);
        ui.circle(mx, my, 2, Shade);
    }
}
// Use north on the minimap, independent of the player's camera rotation.
static string incomingFrom(int source, int target) {
    if (!valid(source) || !valid(target))
        return "No sighting";
    int dx = cx(source) - cx(target), dy = cy(source) - cy(target);
    if (!dx && !dy)
        return "Close range";
    string bearing = "From ";
    if (2 * std::abs(dy) >= std::abs(dx))
        bearing += dy < 0 ? "north" : "south";
    if (2 * std::abs(dx) >= std::abs(dy))
        bearing += dx < 0 ? "west" : "east";
    return bearing;
}
float captionTop() const {
    return h - (mission.active() && scene.selected.size() == 1 ? 286 :
                mission.active() && scene.selected.size() > 1 ? 266 : 242);
}
void debrief() {
    bool win = mission.active() ? mission.result == 0 : g.won(me());
    float a = w / 2 - 300, t = h / 2 - 257;
    ui.rect(a - 34, t - 26, 668, 566, Panel);
    ui.rect(a - 34, t - 26, 668, 3, win ? Teal : Gold);
    text(mission.active() ? string(Campaign::brief(mission.chapter).title) + "    /    AFTER ACTION"
                          : "SKIRMISH    /    AFTER ACTION",
         a, t, 13, Dim, true);
    text(watching()         ? "Match ended"
         : win              ? "Victory"
         : g.winner == Draw ? "Draw"
                            : "Defeat",
         a, t + 29, 39, win ? Teal : Gold, true);
    text(duration(), a + 598, t + 42, 21, Light, true, 2);
    auto &f = logbook;
    string reason;
    if (!win && f.hqKiller >= 0 && g.eliminated(me()))
        reason = f.hqKiller > 0 && f.hqKiller < CardLimit ? string("HQ destroyed by ") + spec[f.hqKiller].name
                                                          : "HQ destroyed";
    else if (mission.active()) {
        reason = mission.outcome(g);
    } else
        reason = win                ? "All rival teams eliminated"
                 : g.winner == Draw ? "No surviving command"
                                    : "Your team was eliminated";
    if (watching())
        reason =
            (g.winner == Draw ? string("Draw") : "Team " + to_string(g.map.teams[g.winner] + 1) + " won") +
            "   /   Viewing player " + to_string(me() + 1);
    text(reason, a, t + 92, 17, Light, true);
    auto line = [&](int n, string label, string value) {
        float y = t + 141 + n * 42;
        ui.rect(a, y - 9, 600, 1, Edge);
        text(label, a, y, 15, Dim);
        text(value, a + 598, y, 15, Light, true, 2);
    };
    line(0, "Crystal deliveries", to_string(g.players[me()].banked) + " credits");
    line(1, "Last gap over 45 seconds", f.incomeGap < 0 ? "None recorded" : timeLabel(f.incomeGap));
    auto incoming = incomingFrom(f.lastApproach, f.lastTarget);
    if (f.lastShotTick >= 0)
        incoming += "    /    " + timeLabel(f.lastShotTick);
    line(2, "Last visible incoming fire", incoming);
    int total = 0;
    std::vector<std::pair<int, string>> losses;
    for (int i = 0; i < CardLimit; i++)
        if (f.losses[i]) {
            total += f.losses[i];
            losses.emplace_back(f.losses[i], spec[i].name);
        }
    std::sort(losses.rbegin(), losses.rend());
    line(3, "Losses since launch or reload", to_string(total));
    int shown = 0;
    string row;
    for (auto &[count, name] : losses) {
        auto next = row + (shown ? "    " : "") + name + " × " + to_string(count);
        if (next.size() > 63)
            break;
        row = std::move(next);
        shown += count;
    }
    if (total > shown)
        row += "    +" + to_string(total - shown) + " more";
    text(row.empty() ? "No losses recorded" : row, a, t + 309, 14, Light);
    if (mission.active() && win && captions)
        text(Campaign::brief(mission.chapter).ending, a, t + 355, largeCaptions ? 15 : 14, Teal, true);
    else
        line(5, "Remaining forces", to_string(g.players[me()].count));
    if (!link) {
        btn(a, t + 410, 287, 44, "Play again", Rematch, 0, true);
        if (mission.active() && win) {
            if (mission.chapter + 1 < Campaign::count)
                btn(a + 300, t + 410, 300, 44, "Next chapter", NextChapter, mission.chapter + 1, true);
            else
                btn(a + 300, t + 410, 300, 44, "Campaign complete", NextChapter, mission.chapter, true);
        } else if (!checkpoint.empty())
            btn(a + 300, t + 410, 300, 44, "Retry checkpoint", Retry);
    } else if (link->lobby && !link->spectator && !link->matchmaking)
        btn(a, t + 410, 600, 44,
            string(link->ready ? "Withdraw rematch vote" : "Vote for rematch") + "   /   " +
                to_string(link->votes) + " of " + to_string(link->humans),
            LobbyReady, 0, true);
    btn(a, t + 466, 600, 42, "Return to menu", QuitMatch);
}
