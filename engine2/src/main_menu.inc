// The wordmark is vector geometry so its facets stay sharp at any UI scale.
void wordmark(float l, float t) {
    for (int depth = 5; depth >= 0; --depth) {
        auto stroke = [&](int x0, int y0, int x1, int y1, int offset = 0) {
            bool orange = x0 >= 196;
            auto vertex = [&](int x, int y) { return Point{l + x + (74 - y) * .145f, t + y + depth}; };
            auto tint = [&](int y) {
                if (depth)
                    return Color(orange ? 0x883007 : 0x31547b).lit(1.f - .11f * depth);
                auto a = orange ? Color(0xfff083) : Color(0xffffff);
                auto b = orange ? Color(0xff7a08) : Color(0x8ac9ff);
                float v = y / 74.f;
                return Color(a.r + (b.r - a.r) * v, a.g + (b.g - a.g) * v, a.b + (b.b - a.b) * v, 1.f);
            };
            shadeQuad(vertex(x0, y0), vertex(x1, y0), vertex(x1 + offset, y1), vertex(x0 + offset, y1),
                      tint(y0), tint(y1));
        };
        stroke(0, 0, 52, 14);
        stroke(18, 12, 34, 74);
        stroke(58, 0, 74, 74);
        stroke(81, 0, 97, 74);
        stroke(97, 0, 123, 14);
        stroke(97, 60, 123, 74);
        stroke(119, 12, 135, 62);
        stroke(107, 0, 123, 12, 12);
        stroke(119, 62, 135, 74, -12);
        auto e = [&](int x) {
            stroke(x, 0, x + 16, 74);
            stroke(x + 16, 0, x + 48, 14);
            stroke(x + 16, 30, x + 42, 44);
            stroke(x + 16, 60, x + 48, 74);
        };
        e(142);
        stroke(199, 0, 215, 74);
        stroke(215, 60, 243, 74);
        stroke(249, 0, 265, 74);
        stroke(272, 0, 287, 74);
        stroke(312, 0, 327, 74);
        stroke(272, 0, 289, 74, 38);
        e(334);
    }
}
void menuGlyph(int code, float cx, float cy, Color c) {
    auto line = [&](float a, float b, float d, float e) { ui.line(cx + a, cy + b, cx + d, cy + e, 1.9f, c); };
    switch (code) {
    case Continue:
        line(-10, -7, -2, -7);
        line(-2, -7, 1, -4);
        line(1, -4, 9, -4);
        line(-10, -7, -10, 7);
        line(-10, 7, 7, 7);
        line(7, 7, 11, -1);
        line(11, -1, -6, -1);
        line(-6, -1, -10, 7);
        break;
    case Multiplayer:
        for (int i = 0; i < 18; ++i) {
            float a = Pi * i / 9, b = Pi * (i + 1) / 9;
            for (float r : {4.f, 9.f})
                line(r * cosf(a), 9 * sinf(a), r * cosf(b), 9 * sinf(b));
        }
        line(-9, 0, 9, 0);
        break;
    case Workshop:
        for (int i = -1; i <= 1; ++i)
            line(9 * i, -7 + 2 * abs(i), 9 * i, 7 + 2 * abs(i));
        for (int s : {-1, 1}) {
            line(-9, 7 * s + 2, 0, 7 * s);
            line(0, 7 * s, 9, 7 * s + 2);
        }
        line(-9, 2, 0, 0);
        line(0, 0, 9, 2);
        break;
    case Browser:
        for (int s : {-1, 1}) {
            line(0, -10, 9 * s, -5);
            line(9 * s, -5, 9 * s, 5);
            line(9 * s, 5, 0, 10);
            line(0, 0, 9 * s, -5);
        }
        line(0, 0, 0, 10);
        break;
    case Settings:
        for (int i = -1; i <= 1; ++i) {
            line(-9, 6 * i, 9, 6 * i);
            ui.circle(cx + (i ? 4 : -4), cy + 6 * i, 2.8f, c);
        }
        break;
    case Quit:
        line(0, -10, 0, 1);
        for (int i = 0; i < 15; i++) {
            float a = i * Pi / 9 - Pi / 3, b = a + Pi / 9;
            line(cosf(a) * 8, sinf(a) * 8, cosf(b) * 8, sinf(b) * 8);
        }
        break;
    }
}
float menuLeft() const {
    return std::clamp(w * .044f, 36.f, 84.f);
}
void hangarBackdrop() {
    const float end = menuLeft() + 392;
    int fleet = setup.crews[seat];
    // Crop at the sides on narrow displays. Keep the carrier deck at the horizon.
    float bw = std::max(w, h * 1672 / 941), bh = std::min(h * 1.35f, bw * 941 / 1672);
    ui.portrait(scene.hangar, (w - bw) * .62f, h + (bh - h) * .54f, bw, -bh, false);
    float mid = (end + w) * .5f, deck = h * .606f, radius = std::min((w - end) * .44f, h * .435f);
    glow(mid, deck, radius * 1.2f, radius * .35f, Color(0x02071a, .83f));
    glow(mid, deck, radius * .88f, radius * .20f, Color(0x020617, .94f));
    ui.flush();
    int slot = fleetSlot(fleet, fleet == Azure ? Tank : Heavy);
    scene.showcase(slot, fleet == Veil ? 3 : fleet, mid, deck, radius, true);
    ramp(0, h * .73f, w, h * .27f, Color(0x020818, 0), Color(0x010716, .82f));
    ramp(0, 0, end, h, Color(0x030915, .98f), Color(0x061529, .93f), true);
    ramp(end, 0, 200, h, Color(0x061529, .93f), Color(0x061529, 0), true);
}
void menuTitle(float left, float top) {
    glow(left + 156, top + 77, 302, 175, Color(0x046dd4, .35f));
    for (int i = 0; i < 3; i++) {
        float u = left + i * 10, v = top + 3 + (2 - i) * 3;
        shadeQuad({u + 10, v}, {u + 18, v}, {u + 8, v + 20}, {u, v + 20}, 0x8affff, 0x0479fc);
    }
    text("A U R O R A    /    E N G I N E   2.0", left + 50, top + 8, 13, 0x81e2ff, true);
    wordmark(left, top + 44);
    for (int side = 0; side <= 1; ++side)
        ramp(left + side * 313, top + 150, 79, 2, Color(0x38c8ff, float(side)), Color(0x38c8ff, float(!side)),
             true);
    text("C O A S T A L    C O M M A N D", left + 196, top + 141, 14, 0xbceaff, true, 1);
}
void landingMenu() {
    const float left = menuLeft(), width = 392, end = left + width, top = (h - 710) * .5f;
    int fleet = setup.crews[seat];
    menuTitle(left, top);
    float t = top + 184;
    bool hot = over(left, t, width, 58);
    buttons.push_back({left, t, width, 58, Play, 0});
    glow(left + 196, t + 30, 265, 65, Color(0xff8f08, hot ? .65f : .35f));
    keyFace(left, t, width, 58, hot, GoldKey);
    for (int i = 0; i < 2; i++) {
        float a = left + 19 + i * 10 + (hot && !scene.reduceMotion ? 3 : 0);
        ui.ink.quad({a, t + 17}, {a + 7, t + 17}, {a + 15, t + 27}, {a + 8, t + 27}, 0x321909);
        ui.ink.quad({a + 8, t + 27}, {a + 15, t + 27}, {a + 7, t + 37}, {a, t + 37}, 0x321909);
    }
    text("START SKIRMISH", left + 62, t + 13, 23, 0x231405, true);
    ui.outline(end - 80, t + 15, 62, 25, 0x945009);
    text("ENTER", end - 49, t + 19, 13, 0x481f04, true, 1);
    auto select = [&](int col, int row, const string &title, const string &value, int cmd, int arg = 0,
                      int faction = -1) {
        float a = left + col * 200, b = t + 70 + row * 58;
        bool hover = over(a, b, 192, 51);
        buttons.push_back({a, b, 192, 51, cmd, arg});
        keyFace(a, b, 192, 51, hover);
        if (faction >= 0)
            ui.rect(a + 1, b + 10, 4, 33, fleetLight(faction));
        text(title, a + 13, b + 5, 11, 0x8dddff, true);
        ui.text(value, a + 13, b + 20, 16, 0xffffff, true, 0, 151);
        arrowMark(a + 172, b + 25, 5, hover ? 0xffffff : 0x58caff);
    };
    int rival = 1 - seat;
    if (setup.count == 2) {
        int level = setup.bots[rival];
        select(0, 0, "BATTLEFIELD", fieldName(battlefield), MapSelect);
        select(1, 0, level == Beginner ? "ENEMY AI   /   3 MIN GRACE" : "ENEMY AI",
               level ? difficultyNames[level] : "Off", AiSelect, rival);
        select(1, 1, "RIVAL FLEET", doctrines[setup.crews[rival]].name, Scheme, rival, setup.crews[rival]);
    } else {
        select(0, 0, "BATTLEFIELD", fieldName(battlefield), MapSelect);
        select(1, 0, "COMMANDERS", to_string(setup.count) + " players", Players);
        select(1, 1, "YOUR TEAM", "P" + to_string(seat + 1) + "  /  Team " + to_string(setup.teams[seat] + 1),
               Players);
    }
    select(0, 1, "YOUR FLEET", doctrines[fleet].name, Scheme, seat, fleet);
    select(0, 2, setup.landing ? "EXPEDITION" : "RAPID START",
           setup.landing ? "Mobile HQ" : "Established base", StartMode);
    select(1, 2, setup.advanced ? "ADVANCED WARFARE" : "CLASSIC RULES", "Players & teams", Players);
    float row = top + 428;
    keyFace(left, row, width, 39, over(left, row, width, 39));
    buttons.push_back({left, row, width, 39, OpenForecast, 0});
    text("TIME & WEATHER", left + 13, row + 12, 12, 0x8dddff, true);
    ui.text(forecastLabel(setup.environment), end - 33, row + 10, 14, Light, true, 2, 222);
    arrowMark(end - 18, row + 19, 5, 0x58caff);
    int i = 0;
    for (auto pair : {std::pair{"Load game", Continue},
                      {"Multiplayer", Multiplayer},
                      {"Map editor", Workshop},
                      {"Model library", Browser},
                      {"Settings", Settings},
                      {"Exit", Quit}}) {
        float b = top + 470 + 40 * i++;
        float span = pair.second == Continue ? 255 : width;
        bool hover = over(left, b, span, 39);
        buttons.push_back({left, b, span, 39, pair.second, 0});
        if (hover) {
            ramp(left, b, span, 39, Color(0x0968c7, .82), Color(0x1393fb, .06), true);
            ui.rect(left, b, 3, 39, 0x6efbff);
        }
        menuGlyph(pair.second, left + 21, b + 22, hover ? 0xffffff : 0x53cfff);
        text(pair.first, left + 47, b + 10, 17, hover ? 0xffffff : 0xe2edff, true);
        if (pair.second == Continue)
            commandKey(end - 130, b + 5, 130, 33, string(slots[saveSlot]) + "   ›", ChangeSlot);
        else
            arrowMark(end - 21, b + 22, 5, hover ? 0xffffff : 0x70a3c8);
        ramp(left, b + 39, width, 1, Color(0x446e93, .74), Color(0x446e93, .23), true);
    }
    operationsCard();
}
