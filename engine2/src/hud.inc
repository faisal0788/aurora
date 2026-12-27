// Positions in this file use the same scaled canvas as input hit testing.
void text(const string &s, float x, float y, int size, Color c = Light, bool bold = false, int align = 0) {
    ui.text(s, x, y, size, c, bold, align);
}
bool over(float l, float t, float width, float height) const {
    return x >= l && y >= t && x < l + width && y < t + height;
}
#include "console.inc"
void logo(float a, float b, float size) {
    for (int i = 0; i < 3; i++) {
        float u = a + i * .26f * size, v = b + (2 - i) * size * .108f;
        ui.ink.quad({u, v + .64f * size}, {u + .31f * size, v}, {u + .523f * size, v},
                    {u + .21f * size, v + .64f * size}, Color(Teal, 1 - .22f * i));
    }
}
void btn(float l, float t, float b, float ht, const string &label, int code, int arg = 0,
         bool active = false) {
    const bool primary = code == Play || code == Resume || code == Launch || code == ConnectNow ||
                         (page == Options && code == Back);
    commandKey(l, t, b, ht, label, code, arg, active ? (primary ? GoldKey : BlueKey) : SteelKey);
}
void icon(int k, float l, float t, Color c) {
    auto line = [&](float a, float b, float d, float f, float r = 2.f) {
        ui.line(l + a, t + b, l + d, t + f, r, c);
    };
    auto box = [&](float a, float b, float w, float h) { ui.rect(l + a, t + b, w, h, c); };
    if (k == Reactor) {
        line(0, 0, 0, 14);
        line(-5, 14, 5, 14);
        for (int j = 0; j < 3; j++) {
            float a = clock * .9 + j * Pi * 2 / 3;
            line(0, 0, cosf(a) * 13, sinf(a) * 13, 3);
        }
    }
    if (k == Depot) {
        for (int j : {-1, 1}) {
            ui.outline(l + j * 7 - 5, t - 8, 10, 20, c, 2);
            line(j * 7 - 4, -9, j * 7, -14);
            line(j * 7, -14, j * 7 + 4, -9);
            line(j * 7 - 4, 5, j * 7 + 4, 5);
        }
    }
    if (k == Mill || k == Camp || k == Hub) {
        line(-14, 9, -14, -3);
        line(14, 9, 14, -3);
        line(-15, -3, 0, -12);
        line(0, -12, 15, -3);
        line(-16, 10, 16, 10);
        if (k == Mill) {
            box(-8, 0, 16, 3);
            box(-8, 5, 16, 3);
            box(7, -15, 4, 10);
        } else {
            box(-2, -5, 4, 12);
            box(-6, -1, 12, 4);
        }
    }
    if (k == Gun) {
        box(-13, 8, 26, 4);
        box(-7, 1, 14, 7);
        line(-6, 0, 4, -6, 6);
        line(1, -6, 14, -13, 4);
    }
    if (k == Pier || k == Boat) {
        box(-6, -4, 13, 7);
        box(-2, -11, 3, 7);
        if (k == Pier)
            line(-8, -10, 10, -10);
        line(-13, 1, -7, 7, 3);
        line(-7, 7, 8, 7, 3);
        line(8, 7, 14, 1, 3);
        line(-14, 1, 14, 1);
        line(-13, 12, 13, 12);
    }
    if (k == Pad || k == Jet) {
        line(0, 12, 0, -13, 4);
        line(0, -5, -14, 3, 3);
        line(0, -5, 14, 3, 3);
        line(-6, 10, 6, 10);
    }
    if (k == Lab || k == Array || k == Facility) {
        ui.circle(l, t, 11, c);
        ui.circle(l, t, 8, Panel);
        ui.circle(l, t, 3, c);
        if (k == Array) {
            line(-13, 0, 13, 0);
            line(0, -13, 0, 13);
        }
    }
    if (k == Ranger) {
        line(-11, -5, 8, 0, 6);
        line(7, -8, 8, 8, 4);
        line(-8, -2, -8, 10, 4);
        box(4, -10, 10, 8);
    }
    if (k == Tech) {
        box(-10, -3, 20, 6);
        box(-3, -10, 6, 20);
    }
    if (k == Miner || k == Tank || k == Heavy || k == Rig) {
        box(-14, 1, 28, 5);
        ui.outline(l - 13, t + 6, 26, 6, c, 2);
        box(-8, -6, 14, 8);
        if (k == Heavy) {
            line(2, -5, 16, -9, 3);
            line(2, -10, 16, -14, 3);
        } else if (k == Tank)
            line(3, -5, 17, -9, 3);
        else
            box(-15, -9, 13, 10);
    }
    if (k == Scout) {
        ui.circle(l, t - 7, 6, c);
        line(-10, 11, -6, 1, 5);
        line(10, 11, 6, 1, 5);
        box(-6, 0, 12, 12);
        line(4, 9, 15, -8, 3);
    }
}
string armament(const Spec &d) const {
    string line = string(armorName(armorClass(d))) + " armor";
    if (d.damage)
        line += string("   /   ") + weaponName(d);
    return line;
}
#include "studio.inc"

static constexpr unsigned radarColors[] = {0x40533b, 0x164458, 0x987f54, 0x687270, 0x80756a, 0x183932, Teal};

#include "forecast.inc"
#include "map_choices.inc"
void setupPanel() {
    float l = (w - 1024) / 2, t = (h - 688) / 2, a = l + 28, r = l + 664;
    ui.rect(0, 0, w, h, Color(Shade, .7));
    commandPanel(l, t, 1024, 688);
    logo(a, t + 31, 32);
    if (choosingMap) {
        mapChoicesPanel(a, t, r);
        return;
    }
    text("Players & teams", a + 48, t + 24, 28, Light, true);
    btn(l + 341, t + 23, 208, 41, setup.advanced ? "Advanced Warfare" : "Classic rules", Rules, 0,
        setup.advanced);
    text("PLAYERS", r - 84, t + 37, 13, Dim, true);
    for (int i = 2; i <= MaxPlayers; ++i)
        btn(r + (i - 2) * 48, t + 24, 44, 39, to_string(i), SeatCount, i, setup.count == i);
    ui.rect(a, t + 83, 968, 1, Edge);
    btn(a, t + 106, 155, 40, "Free for all", TeamPreset, 0);
    btn(a + 163, t + 106, 155, 40, "Two teams", TeamPreset, 1);
    if (setup.count > 2)
        btn(a + 326, t + 106, 130, 40, "Pairs", TeamPreset, 2);
    btn(a + 464, t + 106, 134, 40, "Time & weather", OpenForecast);
    text("PLAYER", a, t + 171, 12, Dim, true);
    text("FLEET", a + 114, t + 171, 12, Dim, true);
    text("TEAM", a + 236, t + 171, 12, Dim, true);
    text("DIFFICULTY", a + 328, t + 171, 12, Dim, true);
    text("STRATEGY", a + 470, t + 171, 12, Dim, true);
    int focus = seat;
    for (int i = 0; i < setup.count; ++i) {
        float y = t + 198 + 47 * i;
        if (over(a, y, 600, 41))
            focus = i;
        bool local = i == seat, ally = setup.teams[seat] == setup.teams[i];
        btn(a, y, 106, 40, local ? "You" : ally ? "Ally" : "Rival", ChooseSeat, i);
        ui.rect(a, y, 25, 40, MarkColors[i]);
        text(to_string(i + 1), a + 12, y + 11, 14, Shade, true, 1);
        if (local)
            ui.outline(a, y, 106, 40, MarkColors[i], 2);
        btn(a + 114, y, 114, 40, doctrines[setup.crews[i]].name, Scheme, i);
        btn(a + 236, y, 84, 40, to_string(setup.teams[i] + 1), Team, i);
        if (local) {
            ui.rect(a + 328, y, 270, 40, Color(Teal, .08));
            text("Player controlled", a + 463, y + 11, 14, Teal, true, 1);
        } else {
            int level = setup.bots[i];
            btn(a + 328, y, 134, 40, level ? difficultyNames[level] : "Off", AiSelect, i);
            if (level)
                btn(a + 470, y, 128, 40, personalityNames[setup.personalities[i]], Style, i);
        }
    }
    // Preview the exact playable map. The map and the table use the same seat numbers.
    float top = t + 106, step = 332.f / Width;
    chart(setup, r, top, step);
    for (int i = 0; i < setup.count; ++i) {
        Point p = center(setup.home[i]);
        float x = r + step * p.x, y = top + step * p.y;
        buttons.push_back({x - 15, y - 15, 30, 30, ChooseSeat, i});
        if (over(x - 15, y - 15, 30, 30))
            focus = i;
        if (i == seat)
            ui.circle(x, y, 18, Light);
        ui.circle(x, y, 15, Shade);
        ui.circle(x, y, 12, MarkColors[i]);
        text(to_string(i + 1), x, y - 9, 14, Shade, true, 1);
    }
    if (battlefield == Basin) {
        btn(r, t + 346, 191, 39, "Change map", MapSelect);
        btn(r + 199, t + 346, 133, 39, "Seed  " + to_string(seed), Reroll);
    } else
        btn(r, t + 346, 332, 39, string("Change map    /    ") + fieldName(battlefield), MapSelect);
    btn(r, t + 395, 332, 39,
        setup.landing ? "Expedition    /    Mobile HQ" : "Rapid    /    Established base", StartMode);
    auto &d = doctrines[setup.crews[focus]];
    ui.rect(r, t + 452, 332, 115, Color(Shade, .8));
    ui.rect(r, t + 452, 3, 115, MarkColors[focus]);
    text("P" + to_string(focus + 1) + "   /   " + d.name + "   /   Team " + to_string(setup.teams[focus] + 1),
         r + 17, t + 465, 15, MarkColors[focus], true);
    text(setup.landing ? d.specialty : d.powerName, r + 17, t + 494, 14, Light);
    static constexpr const char *styles[] = {"Mixes defense and attack", "Raids crystal haulers early",
                                             "Expands the economy", "Uses armor and artillery"};
    ui.text(focus == seat ? (setup.advanced ? "Formations, cover and supply" : "Your starting position")
            : !setup.bots[focus] ? "Passive defense"
            : setup.bots[focus] == Beginner ? "Slow training, no raids for 3 minutes"
            : setup.advanced     ? commanderPlans[setup.personalities[focus]]
                                 : styles[setup.personalities[focus]],
            r + 17, t + 524, 14, Dim, false, 0, 298);
    ui.rect(a, t + 588, 968, 1, Edge);
    text(setup.advanced ? "Advanced combat and tactical commanders" : "Classic combat and commanders", a,
         t + 613, 15, Light, true);
    text(hasRival() ? "Allies share vision. Select any setting to cycle it."
                    : "Assign at least two different teams.",
         a, t + 640, 14, hasRival() ? Dim : Gold);
    btn(l + 526, t + 611, 122, 48, "Back", Back);
    if (hasRival())
        btn(r, t + 611, 332, 48, "Start skirmish    /    Enter", Play, 0, true);
}
#include "command_ui.inc"
#include "main_menu.inc"
#include "update_ui.inc"
#include "connection_ui.inc"
void front() {
    if (page == Menu) {
        if (briefing)
            missionBrief();
        else {
            landingMenu();
            updatePanel();
        }
        return;
    }
    if (page == Waiting && link && link->hasPreview) {
        lobbyPanel();
        return;
    }
    connectionPanel();
}
void modal() {
    ui.rect(0, 0, w, h, Color(Shade, .68));
    if (page == Options) {
        optionsPanel();
        return;
    }
    if (page == Finished) {
        debrief();
        return;
    }
    float l = w / 2 - 222, t = h / 2 - 246;
    commandPanel(l, t, 444, 492);
    logo(l + 33, t + 28, 32);
    text("AURORA   /   TIDELINE", l + 81, t + 35, 14, Teal, true);
    l += 34;
    t += 87;
    auto bar = [&](int i, const string &label, int code, bool active = false) {
        btn(l, t + 70 + i * 49, 376, 42, label, code, 0, active);
    };
    {
        text(link ? "Online  /  Match live" : "Paused", l, t, 30, Light, true);
        bar(0, "Return to battle", Resume, true);
        if (!link) {
            btn(l, t + 119, 182, 42, "Save    /    F5", SaveGame);
            btn(l + 194, t + 119, 182, 42, "Load    /    F9", Continue);
            bar(2, "Save replay", Record);
            bar(3, "Settings", Settings);
            bar(4, string("Save slot   /   ") + slots[saveSlot] + "    ›", ChangeSlot);
        } else
            text(link->lobby ? "Disconnected seats pause the match."
                             : "Leaving ends the session for all players.",
                 l, t + 149, 15, Gold);
        bar(5, link ? "Leave server" : mission.active() ? "End mission" : "End skirmish", QuitMatch);
    }
}
string duration() const {
    int n = (mission.active() && page == Finished ? finishTick : g.tick) / Hz;
    return to_string(n / 60) + ":" + (n % 60 < 10 ? "0" : "") + to_string(n % 60);
}
void editor() {
    float l = w - sidebar;
    for (int j = 0; j < draft.count; j++) {
        Point p = scene.cam.screen(center(draft.home[j]));
        ui.circle(p.x, p.y, 15, MarkColors[j]);
        text(to_string(j + 1), p.x, p.y - 10, 16, Shade, true, 1);
    }
    ui.rect(l, 0, sidebar, h, Panel);
    logo(l + 20, 24, 32);
    text("MAP EDITOR", l + 65, 29, 17, Light, true);
    text("COAST   /   64 × 44", l + 18, 84, 13, Teal, true);
    for (int i = 0; i <= TileCount; i++) {
        string title = i < TileCount ? terrainName(i) : "Base P" + to_string(brushSide + 1);
        btn(l + 16 + i % 2 * 119, 113 + i / 2 * 47, 113, 41, title, Paint, i, i == tool);
    }
    btn(l + 16, 301, 113, 41, "Player " + to_string(brushSide + 1), EditSide);
    ui.rect(l + 16, 301, 4, 41, MarkColors[brushSide]);
    btn(l + 16, 357, 232, 40, "Model library", Browser);
    btn(l + 16, 404, 113, 40, design(brushSlot)->id, Paint, TileCount + 2, tool == TileCount + 2);
    btn(l + 135, 404, 113, 40, doctrines[draft.crews[brushSide]].name, EditSide);
    btn(l + 135, 301, 113, 41, "Erase prop", Paint, TileCount + 3, tool == TileCount + 3);
    text("Cycle Player to change the owner", l + 15, 689, 12, Dim);
    text("of the base or model brush.", l + 15, 709, 12, Dim);
    btn(l + 16, 462, 113, 39, "Undo", Undo);
    btn(l + 135, 462, 113, 39, "Reset", ResetMap);
    btn(l + 16, 513, 232, 39, "Load saved map", LoadMap);
    btn(l + 16, 562, 232, 43, "Save map", SaveMap);
    btn(l + 16, 616, 232, 48, "Test skirmish", TestMap, 0, true);
    btn(l + 16, h - 62, 232, 41, "Return to menu", Back);
    text("Wheel to zoom     /     Middle drag to pan     /     Ctrl + Z to undo", 26, h - 42, 14, Light,
         true);
}
#include "unit_card.inc"
#include "tactical.inc"
void radar(float l) {
    float a = l + 14, b = 64, dx = (sidebar - 28) / Width, dy = 158.f / Height;
    bool shaded = false;
#ifdef TIDE_NATIVE
    if (chartRenderer.ready())
        shaded = chartRenderer.draw(ui, chartRenderer.radar, ux, fieldTiles(false, false), {}, a, b,
                                    sidebar - 28, 158);
#endif
    if (!shaded)
        for (int i = 0; i < Cells; i++) {
            auto f = g.players[me()].sight[i];
            ui.rect(a + cx(i) * dx, b + cy(i) * dy, dx + .2f, dy + .2f,
                    f ? Color(radarColors[g.map.tile[i]]).lit(f == 1 ? .56 : 1) : Color(0x08141e));
        }
    for (auto &[id, e] : g.units)
        if (g.radarVisible(me(), e)) {
            auto anchor = scene.at(e);
            contact(a + anchor.x * dx, b + anchor.y * dy, e.building() ? 3.f : 2.f, e.side);
        }
    Point prev;
    for (int i = 0; i < 5; i++) {
        Point q = scene.cam.ground(i == 1 || i == 2 ? l : 0, i == 2 || i == 3 ? h : 0);
        Point v{a + std::clamp(q.x, 0.f, float(Width)) * dx, b + std::clamp(q.y, 0.f, float(Height)) * dy};
        if (i)
            ui.line(prev.x, prev.y, v.x, v.y, 1.2, Light);
        prev = v;
    }
    ui.outline(a, b, sidebar - 28, 158, Edge);
}
void badges() {
    routes();
    if (scene.strategic())
        strategicBadges();
    individualBadges();
    promotionBadges();
    if (dragging) {
        float l = std::min(x, downX), t = std::min(y, downY), b = fabsf(x - downX), k = fabsf(y - downY);
        ui.rect(l, t, b, k, Color(Teal, .106));
        ui.outline(l, t, b, k, Teal);
    }
}
void teamPanel() {
    bevel(18,18,460,46,5,0x193551,0x051329);
    ui.rect(18, 18, 3, 46, MarkColors[me()]);
    logo(32, 29, 28);
    text(g.eliminated(me())          ? "ELIMINATED"
         : link && link->matchmaking ? "QUICK MATCH"
         : link                      ? "PRIVATE MATCH"
         : mission.active()          ? "MISSION"
                                     : "SKIRMISH",
         75, 25, 12, g.eliminated(me()) ? Gold : Teal, true);
    text("P" + to_string(me() + 1) + "   " + doctrines[g.players[me()].faction].name + "   /   T" +
             to_string(g.map.teams[me()] + 1),
         75, 40, 14, MarkColors[me()], true);
    text(duration(), 245, 32, 15, Light, true, 1);
    btn(288, 24, 99, 34, "Teams  F2", Standings, 0, standings);
    btn(394, 24, 76, 34, "Menu", PauseGame);
    if (!standings)
        return;
    ui.rect(18, 68, 460, 38 + g.map.count * 36, Color(Shade, .97));
    text("SELECT A PLAYER TO VIEW THEIR START", 31, 77, 12, Dim, true);
    for (int i = 0; i < g.map.count; ++i) {
        float y = 100 + 36 * i;
        int level = g.botLevel(i);
        bool ally = g.allied(me(), i);
        bool out = g.eliminated(i);
        buttons.push_back({18, y, 460, 36, Visit, i});
        if (over(18, y, 460, 36))
            ui.rect(18, y, 460, 36, Deck);
        contact(39, y + 17, 6, i);
        text("P" + to_string(i + 1) + "   " + doctrines[g.players[i].faction].name, 58, y + 9, 14, Light,
             true);
        text("T" + to_string(g.map.teams[i] + 1), 159, y + 9, 14, Dim, true);
        text(out         ? "Out"
             : i == me() ? "You"
             : ally      ? "Ally"
                         : "Rival",
             196, y + 9, 14,
             out    ? Dim
             : ally ? Teal
                    : Red,
             true);
        text(level ? string(difficultyNames[level]) + "   /   " + personalityNames[g.map.personalities[i]]
             : link || me() == i ? "Human"
                                 : "AI off",
             461, y + 10, 13, Dim, false, 2);
    }
}
#include "production.inc"
#include "field_console.inc"
void fieldCard(float l) {
    const std::pair<string, const char *> rows[] = {
        {"Left-click", "Select"},
        {"Left-drag", "Select a group"},
        {"Right-click", "Move or attack"},
        {string(SDL_GetKeyName(keymap[4])) + ", then click", "Advance and fight"},
        {"Wheel", "Zoom"},
        {"Q  /  E", "Turn the view"},
        {"Space", "Go home"},
        {"Z", "Hold time"},
    };
    text("FIELD CONTROLS", l + 16, 240, 13, Dim, true);
    const float step = std::min(43.f, (h - 360) / 8);
    for (int i = 0; i < 8; ++i) {
        float y = 264 + i * step;
        ui.rect(l + 14, y, 236, step - 4, Color(Shade, .7f));
        text(rows[i].first, l + 24, y + step / 2 - 11, 14, Gold, true);
        text(rows[i].second, l + 242, y + step / 2 - 11, 14, Light, false, 2);
    }
}
void hud() {
    auto &p = g.players[me()];
    float l = w - sidebar;
    badges();
    fieldPreview();
    teamPanel();
    productionConsole(l);
    // The first mission has no base. Show the controls instead of a wall of
    // locked construction cards.
    const bool lesson = mission.chapter == Campaign::LowWater;
    if (lesson)
        fieldCard(l);
    const char *tabs[] = {"Build", "Units", "Support"};
    for (int i = 0; i < 3 && !lesson; i++)
        commandKey(l + 14 + i * 80, 232, 76, 34, tabs[i], SelectTab, i, tab == i ? GoldKey : SteelKey);
    if (lesson) {
    } else if (tab < 2) {
        productionCards(l);
    } else {
        const char *titles[] = {"Repair field", "Air strike", "Overdrive"};
        const char *hint[] = {"Heal nearby allies   /   100", "Requires a powered airstrip",
                              "Faster fire for eight seconds"};
        int actions[] = {Repair, Salvo, Boost}, cooldowns[] = {p.pulse, p.salvo, p.boost};
        for (int i = 0; i < 3; i++) {
            float t = 282 + i * 82;
            string label = titles[i];
            if (cooldowns[i])
                label += "    " + to_string((cooldowns[i] + 19) / Hz) + " s";
            commandKey(l + 14, t, 236, 44, label, OrderMode, actions[i],
                       mode == actions[i] ? BlueKey : SteelKey);
            text(hint[i], l + 16, t + 51, 13, Dim);
        }
        string title = doctrines[p.faction].powerName;
        if (p.charge < 60 * Hz)
            title += "   " + to_string(60 - p.charge / Hz) + " s";
        commandKey(l + 14, 535, 236, 40, title, OrderMode, Ultimate, mode == Ultimate ? BlueKey : SteelKey);
    }
    if (!lesson)
        productionStrip(l, h - 166);
    commandKey(l + 14, h - 91, 116, 36, string("Advance  ") + SDL_GetKeyName(keymap[4]), OrderMode, Sweep,
               mode == Sweep ? BlueKey : SteelKey);
    commandKey(l + 134, h - 91, 116, 36, string("Stop  ") + SDL_GetKeyName(keymap[5]), OrderMode, Stop);
    commandKey(l + 14, h - 49, 116, 36, string("Range  ") + SDL_GetKeyName(keymap[3]), ShowRange, 0,
               scene.range ? BlueKey : SteelKey);
    commandKey(l + 134, h - 49, 116, 36, "Home", GoHome);
    if (selection().empty()) {
        if (!mission.active()) {
            ui.rect(18, h - 63, 388, 45, Color(Shade, .92));
            text(g.eliminated(me()) ? "Eliminated    /    F2 to check remaining teams"
                 : g.map.landing    ? "Destroy enemy bases and mobile HQs"
                                    : "Destroy all enemy HQs",
                 33, h - 50, 14, Light, true);
        }
    } else if (selection().size() > 1) {
        groupPanel();
    } else {
        auto &e = *g.find(*selection().begin());
        auto &d = e.stats();
        float top = unitTop();
        string status = specialty(d);
        if (e.kind == Tech)
            status = "Right-click a hostile building to capture";
        if (e.ready()) {
            int x0 = 18;
            auto order = [&](string label, int order) {
                btn(x0, top - 43, 119, 36, label, UnitOrder, order);
                x0 += 126;
            };
            if ((d.seats || (e.building() && g.map.advanced)) && g.passengers(e.id))
                order(string("Unload   ") + SDL_GetKeyName(keymap[1]), Unload);
            if (e.kind == Rig || (e.kind == Scout && d.ability == HoldFast) ||
                (e.kind == Hub && g.map.landing))
                order(string(e.kind == Hub  ? "Pack   "
                             : e.entrenched ? "Stand   "
                                            : "Deploy   ") +
                          SDL_GetKeyName(keymap[0]),
                      Deploy);
            if (e.building()) {
                if (e.hp < d.hp)
                    order(e.repairing ? "Stop repair" : string("Repair   ") + SDL_GetKeyName(keymap[2]),
                          Service);
                if (e.kind != Hub)
                    order("Sell", Sell);
                if (!e.queue.empty())
                    order(e.pause ? "Resume" : "Pause", Hold);
            }
        }
        if (e.building())
            status = "Right-click to set rally point";
        if (e.kind == Hub || e.kind == Reactor || e.kind == Gun)
            status = p.powered() ? "Operational" : "Grid overloaded";
        if (e.kind == Miner)
            status = "Crystals   " + to_string(e.cargo) + " / " + to_string(g.holdSize(me()));
        if (e.recharge)
            status = "Recall drive recharging";
        if (e.work)
            status = "Building   " + to_string(100 - 100 * e.work / e.duration) + "%";
        if (!e.queue.empty()) {
            int k = e.queue.front();
            Job job{e.id, k, e.wait, p.item(k).build, int(e.queue.size()), false};
            auto active = jobStatus(job);
            status = string(p.item(k).name) + "   " + job.percent() + "   " + active.label;
        }
        if (e.kind == Jet)
            status = !e.air                     ? "Parked   /   Give a flight order"
                     : e.mode == ReturnToBase   ? (e.air < Hz ? "Landing" : "Returning to airstrip")
                     : e.air < Hz               ? (e.air > e.oldAir ? "Taking off" : "Landing")
                     : e.fixedWing() && e.focus ? (e.extend ? "Breaking away" : "Attack run")
                     : e.fixedWing() && e.mode == Stop
                         ? string("Circling   /   ") + SDL_GetKeyName(keymap[5]) + " to return"
                         : "Right-click an airstrip to land";
        if (d.seats)
            status = to_string(g.passengers(e.id)) + " / " + to_string(d.seats) + " seats    Unload with " +
                     SDL_GetKeyName(keymap[1]);
        if (e.captureTicks)
            status = "Capturing   " + to_string(100 * e.captureTicks / Hz) + "%";
        if (e.selling)
            status = "Selling";
        if (e.disabled)
            status = "Disabled   " + to_string((e.disabled + 19) / 20) + " s";
        if (e.kind == Rig)
            status = g.canDeploy(e) ? string("Clear site   /   ") + SDL_GetKeyName(keymap[0]) + " to deploy"
                                    : "Move to clear 3 × 3 ground";
        drawUnitCard(e, status);
    }
}
void frame() {
    buttons.clear();
    dimensions();
    if (page == Game && !watching()) {
        readProduction();
        if (tab < 2)
            for (int key : currentCards())
                scene.preparePortrait(g.players[me()].item(key).slot, me());
    }
    const bool dock = page == Menu || page == Connect || page == Setup ||
                      (page == Options && previous == Menu) || (page == Waiting && link && !link->hasPreview);
    if (!dock)
        renderWorld();
    ui.begin(px, py, ux);
    if (dock)
        hangarBackdrop();
    if (forecastOpen)
        forecastPanel();
    else if (page == Film)
        filmPanel();
    else if (page == Replay) {
        observerBar(false);
        replayPanel();
    } else if (page == Archive)
        archivePanel();
    else if (page == Menu || page == Connect || page == Waiting)
        front();
    else if (page == Setup)
        setupPanel();
    else if (page == Studio)
        studioPanel();
    else if (page == Editor)
        editor();
    else if (page == Game && watching()) {
        observerBar(true);
    } else if (page == Game) {
        hud();
        battlefieldInfo();
        fieldBar();
        if (mission.active()) {
            coachPanel();
            outcomeBanner();
        }
        purchasePreview();
    } else
        modal();
    if (page == Game || page == Replay)
        skyReadout();
    if (page == Game && mapOpen)
        strategicMap();
    if (!mapOpen && clock < messageEnd && !message.empty()) {
        float l = (w - (field() ? sidebar : 0)) * .5f;
        float width = std::max(240.f, float(message.size() * 9 + 36));
        float top = page == Replay ? 86 : ordersOpen ? 117 : field() ? captionTop() - 44 : 56;
        ui.rect(l - width / 2, top, width, 38, Color(Shade, .95));
        text(message, l, top + 10, 14, Teal, true, 1);
    }
    bool enemy = false;
    if (page == Game && !watching() && !mapOpen && !ordersOpen && x < w - sidebar &&
        (mode == -1 || mode == Sweep) && scene.ghost < 0 && !dragging && !selection().empty() &&
        (!scene.hover || (SDL_GetModState() & KMOD_CTRL)) && valid(scene.target)) {
        if (int id = scene.pickLocal(g, x, y)) {
            const auto &object = g.locals[id - 1];
            enemy = (SDL_GetModState() & KMOD_CTRL) || mode == Sweep;
            float l = std::clamp(x + 20, 4.f, float(w - sidebar - 242)), top = y > 85 ? y - 72 : y + 25;
            ui.rect(l, top, 232, 55, Color(Shade, .96f));
            text(object.label(), l + 9, top + 6, 14, Light, true);
            text(to_string(object.hp) + " HP", l + 223, top + 6, 13, Teal, true, 2);
            text(mode == Sweep ? "Click to attack" : "Ctrl + right-click to attack", l + 9, top + 29, 13, Dim);
            ui.rect(l, top + 52, 232.f * object.hp / object.maxHP(), 3, enemy ? Red : Teal);
        }
    }
    if (auto *e = g.find(scene.hover); e && !enemy)
        enemy = !g.allied(e->side, me());
    if (page == Game && !watching() && !mapOpen &&
        (enemy || isTask(mode) || mode == Ultimate || mode == Salvo || mode == Sweep || mode == Repair) &&
        x < w - sidebar) {
        Color c = enemy || mode == Salvo ? Red : Teal;
        ui.circle(x, y, 10, Shade);
        ui.circle(x, y, 9, c);
        ui.circle(x, y, 7, Panel);
        ui.line(x - 14, y, x + 14, y, 2, c);
        ui.line(x, y - 14, x, y + 14, 2, c);
    } else if (page != Film || handStill < 2) {
        ui.ink.tri({x - 2, y - 3}, {x + 2, y + 21}, {x + 16, y + 12}, Shade);
        ui.ink.tri({x, y}, {x + 3, y + 17}, {x + 13, y + 11}, scene.hover ? Teal : Light);
    }
    ui.flush();
    scene.endFrame();
}
