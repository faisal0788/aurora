// Positions in this file use the same scaled canvas as input hit testing.
void text(const string &s, float x, float y, int size, Color c = Light, bool bold = false, int align = 0) {
    ui.text(s, x, y, size, c, bold, align);
}
bool over(float l, float t, float width, float height) const {
    return x >= l && y >= t && x < l + width && y < t + height;
}
void logo(float a, float b, float size) {
    for (int i = 0; i < 3; i++) {
        float u = a + i * .26f * size, v = b + (2 - i) * size * .108f;
        ui.ink.quad({u, v + .64f * size}, {u + .31f * size, v}, {u + .523f * size, v},
                    {u + .21f * size, v + .64f * size}, Color(Teal, 1 - .22f * i));
    }
}
void btn(float l, float t, float b, float ht, const string &label, int code, int arg = 0,
         bool active = false) {
    bool high = over(l, t, b, ht);
    buttons.push_back({l, t, b, ht, code, arg});
    ui.rect(l, t, b, ht, active ? Color(high ? 0x97ffe7 : Teal) : Color(high ? 0x23475a : Deck, .97));
    if (!active)
        ui.outline(l, t, b, ht, high ? Sky : Edge);
    text(label, l + b * .5f, t + (ht - 18) * .5f, 14, active ? Shade : Light, true, 1);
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

void setupPanel() {
    float l = (w - 1024) / 2, t = (h - 688) / 2, a = l + 28, r = l + 664;
    ui.rect(0, 0, w, h, Color(Shade, .7));
    ui.rect(l, t, 1024, 688, Color(Panel, .987));
    ui.rect(l, t, 1024, 3, Teal);
    logo(a, t + 31, 32);
    text("Players & teams", a + 48, t + 24, 28, Light, true);
    text("PLAYERS", r - 84, t + 37, 13, Dim, true);
    for (int i = 2; i <= MaxPlayers; ++i)
        btn(r + (i - 2) * 48, t + 24, 44, 39, to_string(i), SeatCount, i, setup.count == i);
    ui.rect(a, t + 83, 968, 1, Edge);
    btn(a, t + 106, 155, 40, "Free for all", TeamPreset, 0);
    btn(a + 163, t + 106, 155, 40, "Two teams", TeamPreset, 1);
    if (setup.count > 2)
        btn(a + 326, t + 106, 130, 40, "Pairs", TeamPreset, 2);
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
    for (int c = 0; c < Cells; ++c)
        ui.rect(r + cx(c) * step, top + cy(c) * step, step + .3f, step + .3f, radarColors[setup.tile[c]]);
    ui.outline(r, top, 332, step * Height, Edge);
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
    btn(r, t + 346, 191, 39, mapNames[battlefield], MapSelect);
    btn(r + 199, t + 346, 133, 39, battlefield == Basin ? "Seed  " + to_string(seed) : "Crosswind", Reroll);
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
    text(focus == seat        ? "Your starting position"
         : !setup.bots[focus] ? "Passive defense"
                              : styles[setup.personalities[focus]],
         r + 17, t + 524, 14, Dim);
    ui.rect(a, t + 588, 968, 1, Edge);
    text("Pick your seat in the list or on the map.", a, t + 613, 15, Light, true);
    text(hasRival() ? "Allies share vision. Select any setting to cycle it."
                    : "Assign at least two different teams.",
         a, t + 640, 14, hasRival() ? Dim : Gold);
    btn(l + 526, t + 611, 122, 48, "Back", Back);
    if (hasRival())
        btn(r, t + 611, 332, 48, "Start skirmish    /    Enter", Play, 0, true);
}
void front() {
    float a = 68, b = h * .5f - 349;
    // A single interpolated ramp avoids seams at fractional display scales.
    ui.rect(0, 0, w * .27f, h, Color(0x06131f, .967));
    float from = w * .27f, to = w * .74f;
    Color dark(0x06131f, .967), clear(0x06131f, 0);
    ui.ink.v.insert(ui.ink.v.end(), {{{from, 0}, dark},
                                     {{to, 0}, clear},
                                     {{to, h}, clear},
                                     {{to, h}, clear},
                                     {{from, h}, dark},
                                     {{from, 0}, dark}});
    logo(a, b, 37);
    text("AURORA    /    ENGINE  2.0", a + 52, b + 7, 15, Teal, true);
    text("TIDELINE", a - 4, b + 52, 83, Light, true);
    text("C O A S T A L    C O M M A N D", a + 2, b + 156, 14, 0xb3cbd0, true);
    float top = b + 218;
    if (page == Menu) {
        btn(a, top, 336, 55, "Start skirmish    /    Enter", Play, 0, true);
        if (setup.count == 2) {
            int rival = 1 - seat, level = setup.bots[rival];
            btn(a, top + 65, 163, 42, mapNames[battlefield], MapSelect);
            btn(a + 173, top + 65, 163, 42, string("AI   /   ") + (level ? difficultyNames[level] : "Off"),
                AiSelect, rival);
            btn(a, top + 113, 163, 40, string("You   /   ") + doctrines[setup.crews[seat]].name, Scheme,
                seat);
            btn(a + 173, top + 113, 163, 40, string("Rival   /   ") + doctrines[setup.crews[rival]].name,
                Scheme, rival);
        } else {
            btn(a, top + 65, 336, 42,
                string(mapNames[battlefield]) + "    /    " + to_string(setup.count) + " players", Players);
            btn(a, top + 113, 336, 40,
                "P" + to_string(seat + 1) + "   /   " + doctrines[setup.crews[seat]].name + "   /   Team " +
                    to_string(setup.teams[seat] + 1),
                Players);
        }
        btn(a, top + 161, 336, 39,
            setup.landing ? "Expedition    /    Mobile HQ" : "Rapid    /    Established base", StartMode);
        btn(a, top + 208, 336, 39, "Players & teams    /    2–8", Players);
        int i = 0;
        for (auto pair : {std::pair{"Load skirmish", Continue},
                          {"Multiplayer", Multiplayer},
                          {"Map editor", Workshop},
                          {"Model library", Browser},
                          {"Settings", Settings},
                          {"Exit", Quit}}) {
            float t = top + 255 + 39 * i++;
            bool hot = over(a, t, 336, 38);
            buttons.push_back({a, t, 336, 38, pair.second, 0});
            if (hot)
                ui.rect(a, t, 336, 38, Color(Teal, .11));
            text(pair.first, a + 5, t + 8, 17, hot ? Teal : Light, true);
            text("›", a + 312, t + 1, 24, hot ? Teal : Dim);
            ui.rect(a, t + 38, 336, 1, Edge);
        }
    } else if (page == Connect) {
        text("PRIVATE MATCH    /    2–8 PLAYERS", a, top, 15, Teal, true);
        text("Server address and TCP port", a, top + 41, 15);
        ui.rect(a, top + 74, 360, 52, Panel);
        ui.outline(a, top + 74, 360, 52, Teal);
        text(endpoint + (int(clock * 2) % 2 ? "|" : ""), a + 14, top + 87, 19);
        btn(a, top + 143, 360, 49, "Join server", ConnectNow, 0, true);
        btn(a, top + 204, 360, 43, "Back", Back);
        text("The server assigns seats, fleets and teams.", a, top + 276, 14, Dim);
        text("Host with the included tideline-server.", a, top + 302, 14, Dim);
    } else {
        text(link->side >= 0 ? "Player " + to_string(link->side + 1) + "   /   " + endpoint : endpoint, a,
             top, 15, Teal, true);
        text("Waiting for commanders…", a, top + 37, 19, Light, true);
        btn(a, top + 95, 336, 44, "Leave lobby", Back);
    }
    ui.rect(0, h - 4, w, 4, Teal);
    text("01    /    GLASSWATER BAY", w - 33, h - 44, 13, Light, true, 2);
}
void modal() {
    ui.rect(0, 0, w, h, Color(Shade, .68));
    float l = w / 2 - 222, t = h / 2 - 246;
    ui.rect(l, t, 444, 492, Color(Panel, .985));
    ui.rect(l, t, 444, 3, Teal);
    logo(l + 33, t + 28, 32);
    text("AURORA   /   TIDELINE", l + 81, t + 35, 14, Teal, true);
    l += 34;
    t += 87;
    auto bar = [&](int i, const string &label, int code, bool active = false) {
        btn(l, t + 70 + i * 49, 376, 42, label, code, 0, active);
    };
    if (page == Options) {
        text("Settings", l, t, 32, Light, true);
        bar(0, fullscreen ? "Display    /    Fullscreen" : "Display    /    Windowed", ToggleFullscreen);
        static constexpr const char *tiers[] = {"Low", "Medium", "High", "Ultra"};
        bar(1, string("Graphics    /    ") + tiers[scene.quality] + "    ›", ToggleDetail);
        bar(2, sound.on ? "Audio    /    On" : "Audio    /    Off", ToggleAudio);
        bar(3, scroll ? "Edge scrolling    /    On" : "Edge scrolling    /    Off", ToggleScroll);
        bar(4,
            speed == 0   ? "Pan speed    /    Slow"
            : speed == 1 ? "Pan speed    /    Medium"
                         : "Pan speed    /    Fast",
            Speed);
        bar(5, "Save and return", Back, true);
    } else if (page == Finished) {
        text(g.won(me())        ? "Victory"
             : g.winner == Draw ? "Draw"
                                : "Defeat",
             l, t, 42, g.won(me()) ? Teal : Gold, true);
        auto &p = g.players[me()];
        text("Duration", l, t + 87, 16, Dim);
        text(duration(), l + 375, t + 87, 17, Light, true, 2);
        text("Crystal income", l, t + 128, 16, Dim);
        text(to_string(p.banked), l + 375, t + 128, 17, Light, true, 2);
        text("Remaining forces", l, t + 169, 16, Dim);
        text(to_string(p.count), l + 375, t + 169, 17, Light, true, 2);
        if (g.winner != Draw) {
            text("Winning team", l, t + 210, 16, Dim);
            text(to_string(g.map.teams[g.winner] + 1), l + 375, t + 210, 17, Light, true, 2);
        }
        if (!link)
            bar(4, "Play again", Rematch, true);
        bar(5, "Return to menu", QuitMatch);
    } else {
        text(link ? "Online  /  Match live" : "Paused", l, t, 30, Light, true);
        bar(0, "Return to battle", Resume, true);
        if (!link) {
            bar(1, "Save skirmish    /    F5", SaveGame);
            bar(2, "Load skirmish    /    F9", Continue);
            bar(3, "Settings", Settings);
        } else
            text("Leaving ends the session for all players.", l, t + 149, 15, Gold);
        bar(5, link ? "Leave server" : "End skirmish", QuitMatch);
    }
}
string duration() const {
    int n = g.tick / Hz;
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
void radar(float l) {
    float a = l + 14, b = 64, dx = (sidebar - 28) / Width, dy = 158.f / Height;
    for (int i = 0; i < Cells; i++) {
        auto f = g.players[me()].sight[i];
        ui.rect(a + cx(i) * dx, b + cy(i) * dy, dx + .2f, dy + .2f,
                f ? Color(radarColors[g.map.tile[i]]).lit(f == 1 ? .56 : 1) : Color(0x08141e));
    }
    for (auto &[id, e] : g.units)
        if (g.visible(me(), e)) {
            float r = e.building() ? 3 : 2;
            ui.rect(a + e.x * dx / U - r, b + e.y * dy / U - r, r * 2, r * 2, MarkColors[e.side]);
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
    for (auto &[id, e] : g.units) {
        if (!g.visible(me(), e))
            continue;
        bool picked = selection().count(id) || scene.hover == id;
        if (!picked && e.hp == e.stats().hp && !e.work)
            continue;
        auto p = scene.cam.screen(scene.at(e) + Point{0, 0, e.building() ? 1.8f : .86f});
        if (p.x < 0 || p.x > w - sidebar || p.y < 54 || p.y > h)
            continue;
        float r = e.building() ? 62 : 36;
        ui.rect(p.x - r / 2 - 2, p.y - 9, r + 4, 8, Shade);
        float fraction = e.hp / float(e.stats().hp);
        ui.rect(p.x - r / 2, p.y - 7, r * fraction, 4,
                !g.allied(e.side, me()) ? Red
                : fraction < .38        ? Gold
                                        : Teal);
        if (picked && e.side != me()) {
            ui.rect(p.x - 16, p.y - 31, 32, 19, Shade);
            text("P" + to_string(e.side + 1), p.x, p.y - 30, 13, MarkColors[e.side], true, 1);
        }
        if (e.shield || e.hidden || e.burn || e.slow)
            ui.rect(p.x - r / 2, p.y - 11, r, 2, e.shield ? Sky : e.burn ? Red : e.hidden ? Dim : Gold);
        if (e.work)
            ui.rect(p.x - r / 2, p.y - 2, r * (1 - e.work / float(e.duration)), 3, Sky);
        if (e.kind == Miner)
            ui.rect(p.x - r / 2, p.y - 2, r * (float(e.cargo) / g.holdSize(e.side)), 3, Gold);
    }
    if (dragging) {
        float l = std::min(x, downX), t = std::min(y, downY), b = fabsf(x - downX), k = fabsf(y - downY);
        ui.rect(l, t, b, k, Color(Teal, .106));
        ui.outline(l, t, b, k, Teal);
    }
}
void teamPanel() {
    ui.rect(18, 18, 460, 46, Color(Shade, .95));
    ui.rect(18, 18, 3, 46, MarkColors[me()]);
    logo(32, 29, 28);
    text(g.eliminated(me()) ? "ELIMINATED"
         : link             ? "PRIVATE MATCH"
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
        ui.rect(32, y + 10, 15, 15, MarkColors[i]);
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
void hud() {
    auto &p = g.players[me()];
    float l = w - sidebar;
    badges();
    teamPanel();
    ui.rect(l, 0, sidebar, h, Color(Panel, .988));
    ui.rect(l, 0, 1, h, Edge);
    ui.rect(l + 14, 17, 29, 29, 0x1d4846);
    ui.ink.quad({l + 29, 21}, {l + 36, 30}, {l + 29, 43}, {l + 21, 30}, Teal);
    text(to_string(p.money), l + 51, 17, 23, Light, true);
    text("GRID", w - 16, 14, 10, Dim, true, 2);
    text(to_string(p.load) + " / " + to_string(p.power), w - 16, 28, 14, p.powered() ? Teal : Red, true, 2);
    radar(l);
    const char *tabs[] = {"Build", "Units", "Support"};
    for (int i = 0; i < 3; i++)
        btn(l + 14 + i * 80, 240, 76, 34, tabs[i], SelectTab, i, tab == i);
    desc.clear();
    if (tab < 2) {
        const auto &cards = roster(p.faction, tab);
        int pages = (int(cards.size()) + PageSize - 1) / PageSize;
        int offset = deckPage[tab] * PageSize;
        for (int j = 0; j < PageSize && j + offset < int(cards.size()); j++) {
            int k = cards[offset + j];
            const auto &info = p.item(k);
            auto missing = g.requirement(me(), k);
            float a = l + 14 + (j % 2) * 120, t = 282 + (j / 2) * 74;
            bool hot = over(a, t, 116, 70), active = scene.ghost == k || p.plan == k;
            buttons.push_back({a, t, 116, 70, Buy, k});
            ui.rect(a, t, 116, 70, hot || active ? 0x22435a : Deck);
            ui.portrait(scene.portraits.at(me() * CardLimit + info.slot), a + 3, t + 2, 62, 46, missing);
            text(to_string(info.cost), a + 109, t + 6, 13,
                 missing                ? Dim
                 : p.money >= info.cost ? Gold
                                        : Red,
                 true, 2);
            string timing = to_string((info.build + Hz - 1) / Hz) + "s";
            text(missing ? "LOCK" : timing, a + 109, t + 28, 11, missing ? Dim : Sky, true, 2);
            string caption = info.name;
            if (p.plan == k) {
                caption = p.held         ? "On hold"
                          : p.finished() ? "Place now"
                                         : to_string(p.progress * 100 / info.build) + "%";
                ui.rect(a + 1, t + 67, 114.f * p.progress / info.build, 3, Teal);
            }
            if (hot || active)
                ui.outline(a, t, 116, 70, Teal);
            text(caption, a + 7, t + 49, 13, active ? Teal : missing ? Dim : Light, true);
            if (hot) {
                desc = missing
                           ? (string(missing) == "Limit reached" ? missing : string("Requires ") + missing)
                           : specialty(info);
                bool depot = info.role == Depot;
                float tip = l - 344, ty = std::min(t, h - 305),
                      height = depot         ? 182
                               : info.damage ? 162
                                             : 138;
                ui.rect(tip, ty, 330, height, Color(Shade, .985));
                ui.rect(tip, ty, 3, height, Teal);
                text(info.name, tip + 15, ty + 11, 18, Light, true);
                text(specialty(info), tip + 15, ty + 38, 14, Teal);
                string detail = to_string(info.hp) + " HP";
                if (info.damage)
                    detail += "    " + to_string(info.damage) + " hit    " + to_string(info.range) + " range";
                if (info.watts)
                    detail += "    " + to_string(info.watts) + " grid";
                if (info.seats)
                    detail += "    " + to_string(info.seats) + " seats";
                text(detail, tip + 15, ty + 62, 13, Light);
                text(armament(info), tip + 15, ty + 85, 13, Sky, true);
                if (depot) {
                    text("Expand onto scouted ground within 14 cells", tip + 15, ty + 108, 13, Light);
                    text("of your base and 6 of a crystal deposit.", tip + 15, ty + 128, 13, Light);
                } else if (info.damage)
                    text(counterText(info), tip + 15, ty + 108, 13, Teal, true);
                text(missing       ? desc
                     : info.site() ? "Construction"
                                   : string("From ") + p.item(info.producer).name,
                     tip + 15, ty + height - 30, 13, missing ? Gold : Dim, true);
            }
        }
        btn(l + 14, 582, 51, 36, "‹", CardPage, -1);
        text(to_string(deckPage[tab] + 1) + "  /  " + to_string(pages), l + 132, 592, 14, Light, true, 1);
        btn(l + 199, 582, 51, 36, "›", CardPage, 1);
    } else {
        const char *titles[] = {"Repair field", "Air strike", "Overdrive"};
        const char *hint[] = {"Heal nearby allies   /   100", "Requires a powered airstrip",
                              "Faster fire for eight seconds"};
        int actions[] = {Repair, Salvo, Boost}, cooldowns[] = {p.pulse, p.salvo, p.boost};
        for (int i = 0; i < 3; i++) {
            float t = 294 + i * 93;
            string label = titles[i];
            if (cooldowns[i])
                label += "    " + to_string((cooldowns[i] + 19) / Hz) + " s";
            btn(l + 14, t, 236, 44, label, OrderMode, actions[i], mode == actions[i]);
            text(hint[i], l + 16, t + 51, 13, Dim);
        }
        string title = doctrines[p.faction].powerName;
        if (p.charge < 60 * Hz)
            title += "   " + to_string(60 - p.charge / Hz) + " s";
        btn(l + 14, 566, 236, 40, title, OrderMode, Ultimate, mode == Ultimate);
    }
    float b = h - 180;
    ui.rect(l + 14, b, 236, 1, Edge);
    text(desc.empty()
             ? (p.powered() ? (p.rush ? "OVERDRIVE   /   " + to_string((p.rush + 19) / 20) + " s" : "ORDERS")
                            : "GRID OVERLOAD")
             : desc,
         l + 15, b + 13, 13, p.powered() ? Dim : Gold, true);
    btn(l + 14, b + 41, 116, 38, "Advance  A", OrderMode, Sweep, mode == Sweep);
    btn(l + 134, b + 41, 116, 38, "Stop  X", OrderMode, Stop);
    btn(l + 14, b + 85, 116, 38, "Range  R", ShowRange, 0, scene.range);
    btn(l + 134, b + 85, 116, 38, "Home", GoHome);
    text("Q / E   Orbit       Wheel   Zoom", l + 16, h - 36, 13, Dim);
    if (selection().empty()) {
        ui.rect(18, h - 63, 388, 45, Color(Shade, .92));
        text(g.eliminated(me()) ? "Eliminated    /    F2 to check remaining teams"
             : g.map.landing    ? "Destroy enemy bases and mobile HQs"
                                : "Destroy all enemy HQs",
             33, h - 50, 14, Light, true);
    } else {
        auto &e = *g.find(*selection().begin());
        auto &d = e.stats();
        float top = h - 108;
        ui.rect(18, top, 375, 90, Color(Shade, .96));
        ui.rect(18, top, 3, 90, Teal);
        icon(e.kind, 52, top + 42, Teal);
        text(selection().size() > 1 ? to_string(selection().size()) + " units selected" : d.name, 85,
             top + 12, 19, Light, true);
        if (selection().size() == 1)
            text(to_string(e.hp) + " / " + to_string(d.hp), 377, top + 16, 14, Dim, true, 2);
        string status = specialty(d);
        if (e.kind == Tech)
            status = "Right-click a hostile building to capture";
        if (e.rank)
            status = "Veterancy   " + to_string(e.rank) + " / 3";
        if (e.disabled)
            status = "Disabled   " + to_string((e.disabled + 19) / 20) + " s";
        if (e.ready()) {
            int x0 = 18;
            auto order = [&](string label, int order) {
                btn(x0, top - 43, 119, 36, label, UnitOrder, order);
                x0 += 126;
            };
            if (d.seats && g.passengers(e.id))
                order("Unload   U", Unload);
            if (e.kind == Rig || (e.kind == Scout && d.ability == HoldFast) ||
                (e.kind == Hub && g.map.landing))
                order(e.kind == Hub ? "Pack   D" : e.entrenched ? "Stand   D" : "Deploy   D", Deploy);
            if (e.building()) {
                if (e.hp < d.hp)
                    order(e.repairing ? "Stop repair" : "Repair   F", Service);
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
            status = string(p.item(k).name) + "   " + to_string(e.queue.size()) + " queued";
            btn(288, top + 41, 87, 32, "Cancel", OrderMode, Cancel);
            ui.rect(85, top + 71, 190, 4, Edge);
            ui.rect(85, top + 71, 190 * e.wait / float(p.item(k).build), 4, Teal);
        }
        if (e.kind == Jet)
            status = !e.air                            ? "Parked   /   Give a flight order"
                     : e.mode == ReturnToBase          ? (e.air < Hz ? "Landing" : "Returning to airstrip")
                     : e.air < Hz                      ? (e.air > e.oldAir ? "Taking off" : "Landing")
                     : e.fixedWing() && e.focus        ? (e.extend ? "Breaking away" : "Attack run")
                     : e.fixedWing() && e.mode == Stop ? "Circling   /   X to return"
                                                       : "Right-click an airstrip to land";
        if (d.seats)
            status = to_string(g.passengers(e.id)) + " / " + to_string(d.seats) + " seats    Unload with U";
        if (e.captureTicks)
            status = "Capturing   " + to_string(100 * e.captureTicks / Hz) + "%";
        if (e.selling)
            status = "Selling";
        if (e.disabled)
            status = "Disabled   " + to_string((e.disabled + 19) / 20) + " s";
        if (e.kind == Rig)
            status = g.canDeploy(e) ? "Clear site   /   D to deploy" : "Move to clear 3 × 3 ground";
        text(status, 85, top + 44, 14, Dim);
    }
}
void frame() {
    buttons.clear();
    dimensions();
    if (page == Game && tab < 2) {
        const auto &p = g.players[me()];
        const auto &cards = roster(p.faction, tab);
        for (int j = deckPage[tab] * PageSize;
             j < std::min(int(cards.size()), (deckPage[tab] + 1) * PageSize); j++)
            scene.preparePortrait(p.item(cards[j]).slot, me());
    }
    scene.render(g);
    ui.begin(px, py, ux);
    if (page == Menu || page == Connect || page == Waiting)
        front();
    else if (page == Setup)
        setupPanel();
    else if (page == Studio)
        studioPanel();
    else if (page == Editor)
        editor();
    else if (page == Game)
        hud();
    else
        modal();
    if (clock < messageEnd && !message.empty()) {
        float l = (w - (field() ? sidebar : 0)) * .5f;
        float width = std::max(240.f, float(message.size() * 9 + 36));
        ui.rect(l - width / 2, 80, width, 38, Color(Shade, .95));
        text(message, l, 90, 14, Teal, true, 1);
    }
    bool enemy = false;
    if (auto *e = g.find(scene.hover))
        enemy = !g.allied(e->side, me());
    if (page == Game && (enemy || mode == Ultimate || mode == Salvo || mode == Sweep || mode == Repair) &&
        x < w - sidebar) {
        Color c = enemy || mode == Salvo ? Red : Teal;
        ui.circle(x, y, 10, Shade);
        ui.circle(x, y, 9, c);
        ui.circle(x, y, 7, Panel);
        ui.line(x - 14, y, x + 14, y, 2, c);
        ui.line(x, y - 14, x, y + 14, 2, c);
    } else {
        ui.ink.tri({x - 2, y - 3}, {x + 2, y + 21}, {x + 16, y + 12}, Shade);
        ui.ink.tri({x, y}, {x + 3, y + 17}, {x + 13, y + 11}, scene.hover ? Teal : Light);
    }
    ui.flush();
}
