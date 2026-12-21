// The health strip and unit inspector share one rank glyph.
// Coordinates and the minimum hit area are in HUD units, independent of zoom.
static const char *rankName(int rank) {
    static constexpr const char *names[] = {"Rookie", "Trained", "Veteran", "Elite"};
    return names[std::clamp(rank, 0, 3)];
}
void rankChevrons(float x, float y, int rank, float scale = 1) {
    for (int i = 0; i < rank; ++i) {
        float top = y + ((rank - 1) * 3 - i * 6 - 3.75f) * scale;
        for (int dir : {-1, 1}) {
            float end = x + dir * 9 * scale, tip = top + 3.8f * scale;
            auto band = [&](float height, Color col) {
                float v = height * scale;
                ui.ink.quad({x, top}, {end, tip}, {end, tip + v}, {x, top + v}, col);
            };
            band(3.9f, 0xffbf37);
            band(1.25f, 0xffed98);
        }
    }
}
static constexpr float unitWidth = 430, unitHeight = 132;
float unitTop() const { return h - unitHeight - 18; }
bool unitCardHit() const {
    return !mapOpen && scene.selected.size() == 1 && over(18, unitTop(), unitWidth, unitHeight);
}
static string shotSeconds(int ticks) {
    int cs = ticks * 100 / Hz;
    return to_string(cs / 100) + "." + (cs % 100 < 10 ? "0" : "") + to_string(cs % 100) + " s";
}
static string hitLabel(const WeaponCycle &cycle) {
    return to_string(cycle.hit) + (cycle.rounds > 1 ? " × " + to_string(cycle.rounds) : "");
}
static string abilityState(const Entity &e) {
    if (!e.rank)
        return "Unlock at rank 1";
    auto remaining = [](int ticks) { return to_string((ticks + Hz - 1) / Hz) + " s"; };
    if (e.veteranTicks)
        return "Active  " + remaining(e.veteranTicks);
    if (e.veteranCooldown)
        return "Cooldown  " + remaining(e.veteranCooldown);
    return e.disabled || !e.ready() ? "Unavailable" : "Ready";
}
void damageTable(const Spec &d, float l, float t, float width) {
    // A zero is an illegal shot. Colour reinforces the percentage, never replaces it.
    text("DAMAGE BY TARGET", l, t, 12, Sky, true);
    text("100% = normal hit", l + width, t, 12, Light, false, 2);
    int n = int(ArmorClass::Count);
    float stride = (width + 6) / 4;
    for (int j = 0; j < n; j++) {
        auto kind = ArmorClass(j);
        int pct = effectiveness(d, kind);
        float x = l + (j % 4) * stride, y = t + 21 + (j / 4) * 41;
        Color ink = !pct ? Color(0xb6c3d4) : pct > 100 ? Teal : pct < 100 ? Gold : Light;
        ui.rect(x, y, stride - 6, 38, pct ? 0x132f4b : 0x101d30);
        ui.text(armorName(kind), x + 7, y + 2, 12, 0xd2e6f6, false, 0, stride - 15);
        ui.text(pct ? to_string(pct) + "%" : "No shot", x + 7, y + 17, 14, ink, true, 0, stride - 15);
    }
}
void weaponStrip(float l, float t, float width, const Spec &d, WeaponCycle shots, int range, bool boost) {
    ramp(l, t, width, 30, 0x061324, 0x10263b);
    auto field = [&](int col, const char *label, string value) {
        float a = l + width * col / 3;
        if (col)
            ui.rect(a, t + 6, 1, 18, 0x304f68);
        text(label, a + 10, t + 8, 11, 0xafc8df, true);
        ui.text(value, a + width / 3 - 9, t + 6, 15, Light, true, 2, width / 3 - (col == 1 ? 68 : 56));
    };
    field(0, "HIT", hitLabel(shots));
    field(1, "RELOAD", d.ability == Quake ? "Once" : shotSeconds(shots.interval(boost)));
    field(2, "RANGE", to_string(range));
}
void protectionInfo(const Entity &e, std::vector<string> &lines) {
    string result;
    auto add = [&](string s) {
        if (result.size() + s.size() > 47) {
            lines.push_back(result);
            result.clear();
        }
        result += (result.empty() ? "" : "   /   ") + s;
    };
    if (g.map.advanced) {
        if (e.stats().infantry()) {
            int cover = g.cover(e.pos(), me());
            add(cover ? "Cover −" + to_string(cover) + "%" : "Exposed");
        } else if (e.kind == Tank || e.kind == Heavy || e.kind == Boat || e.kind == Miner || e.kind == Rig)
            lines.push_back("Ground hits   75% front   112% side   145% rear");
    }
    if (e.shield)
        add("Shield −33%");
    if (e.stats().ability == Plating)
        add("Plating −20%");
    if (e.entrenched)
        add("Dug in −40%");
    if (e.suppression)
        add("Suppressed • slower fire");
    if (g.players[e.side].rush && e.stats().damage)
        add("Overdrive");
    if (e.stats().ability == Ambush && e.hidden && !e.marked)
        add("Ambush +50%");
    if (!result.empty())
        lines.push_back(result);
}
void inspectUnitCard(const Entity &e) {
    const auto &d = e.stats();
    const auto base = baseCycle(g, e.side, d);
    std::vector<string> lines;
    if (d.damage) {
        string detail = "Base hit  " + hitLabel(base) + "     ";
        if (d.ability != Quake)
            detail += "Reload  " + shotSeconds(base.delay) + "     ";
        lines.push_back(detail + "Range  " + to_string(d.range));
    }
    if (!e.building()) {
        if (d.damage && d.ability != Quake) {
            if (e.rank) {
                int ticks = base.delay - std::max(2, base.delay - e.rank * 2);
                lines.push_back("Rank  +" + to_string(e.rank * 12) + "% damage   −" + shotSeconds(ticks) +
                                " reload" + (e.rank == 3 ? "   +1 range   +3 HP/s" : ""));
            }
            lines.push_back(e.rank == 3 ? "Elite   /   Maximum rank"
                                        : "Next rank   /   One enemy kill to " + string(rankName(e.rank + 1)));
        } else if (!d.damage)
            lines.push_back("Unarmed   /   " + string(specialty(d)));
        else
            lines.push_back("One-way attack   /   No reload");
        if (g.players[e.side].faction == Veil && e.rank < 2)
            lines.push_back("Refit   /   A powered Mutation vat trains units at rank 1");
        if (g.map.advanced && d.damage)
            lines.push_back("Veteran ability   /   " + abilityState(e) + "   /   Orders  " +
                            SDL_GetKeyName(keymap[9]));
    } else if (!d.damage) {
        lines.push_back(d.ability == Refit ? "Refit   /   Trains units at rank 1 while powered" : specialty(d));
        lines.push_back("Unarmed   /   " + string(armorName(armorClass(d))) +
                        " armor   /   Base sight  " + to_string(d.sight));
    }
    protectionInfo(e, lines);
    float height = 48 + lines.size() * 21 + (d.damage ? 113 : 0);
    // Float above the action row, leaving room for live subtitles and mission hints.
    float bottom = unitTop() - 51;
    if (mission.active())
        bottom -= 45;
    if (clock < messageEnd && !message.empty())
        bottom = std::min(bottom, captionTop() - 52);
    else if (captions && logbook.until > g.tick)
        bottom = std::min(bottom, captionTop() - 8);
    float t = bottom - height;
    bevel(17, t - 1, unitWidth + 2, height + 2, 7, 0x69bfeb, 0x163652);
    bevel(18, t, unitWidth, height, 6, 0x143253, 0x051021);
    text("UNIT DETAILS", 32, t + 10, 13, Teal, true);
    ui.text(d.name, 433, t + 8, 15, Light, true, 2, 250);
    float y = t + 35;
    for (auto &line : lines) {
        ui.text(line, 32, y, 13, Light, false, 0, unitWidth - 28);
        y += 21;
    }
    if (d.damage)
        damageTable(d, 32, y + 5, unitWidth - 28);
}
void drawUnitCard(const Entity &e, const string &status) {
    const auto &d = e.stats();
    float t = unitTop();
    bool show = unitCardHit() && !ordersOpen && !standings && !dragging;
    Color edge = show ? Teal : Color(0x42749b);
    bevel(17, t - 1, unitWidth + 2, unitHeight + 2, 8, edge, 0x07213a);
    bevel(18, t, unitWidth, unitHeight, 7, 0x163356, 0x061427);
    ui.rect(18, t + 8, 3, unitHeight - 8, fleetLight(g.players[e.side].faction));
    ui.circle(49, t + 30, 21, 0x06152b);
    icon(e.kind, 49, t + 30, Teal);
    ui.text(d.name, 79, t + 7, 18, Light, true, 0, e.building() ? 215 : 133);
    ui.text(string(armorName(armorClass(d, e.air > 0))) + "  /  " + weaponName(d), 79, t + 32, 12,
            0xc2dced, false, 0, e.building() ? 215 : 133);
    if (!e.building()) {
        if (e.rank)
            rankChevrons(232, t + 28, e.rank);
        text(rankName(e.rank), 249, t + 10, 14, e.rank ? Gold : Light, true);
        text("Rank " + to_string(e.rank) + " / 3", 249, t + 29, 12, 0xc3d8ea);
    }
    text(to_string(e.hp) + " / " + to_string(d.hp) + " HP", 434, t + 11, 13, Light, true, 2);
    meter(332, t + 34, 102, 7, float(e.hp) / d.hp, e.hp * 3 < d.hp ? Gold : Teal);
    if (d.damage)
        weaponStrip(31, t + 57, unitWidth - 26, d, weaponCycle(g, e), e.reach(), g.players[e.side].rush);
    else {
        ramp(31, t + 57, unitWidth - 26, 30, 0x061324, 0x10263b);
        ui.text(status, 41, t + 63, 14, Light, true, 0, e.queue.empty() ? unitWidth - 48 : 292);
    }
    if (!e.queue.empty()) {
        int k = e.queue.front();
        Job job{e.id, k, e.wait, g.players[e.side].item(k).build, int(e.queue.size()), false};
        meter(41, t + 81, 278, 4, job.fraction(), jobStatus(job).color);
        btn(343, t + 56, 90, 32, "Cancel", OrderMode, Cancel);
    }
    string note = d.damage ? status : specialty(d);
    if (!d.damage && note == status)
        note = "Base sight   /   " + to_string(d.sight);
    if (d.site() && d.ability == Refit)
        note = "Refit trains units at rank 1 while powered";
    ui.text(note, 32, t + 92, 13, Light, false, 0, 286);
    string line;
    if (g.map.advanced && !e.building() && d.damage)
        line = "Veteran ability   /   " + abilityState(e);
    else if (!e.building() && d.damage && e.rank && d.ability != Quake)
        line = "+" + to_string(e.rank * 12) + "% damage" + (e.rank == 3 ? "   /   +1 range   /   +3 HP/s" : "");
    else if (d.damage && !e.building() && d.ability != Quake)
        line = "One enemy kill to Trained";
    else if (d.seats)
        line = "Capacity   /   " + to_string(d.seats);
    else if (d.watts)
        line = string(d.watts > 0 ? "Power output   /   " : "Power use   /   ") + to_string(std::abs(d.watts));
    ui.text(line, 32, t + 110, 12, Sky, true, 0, 286);
    text(show ? "DETAILS  ▲" : "Hover for details", 434, t + 100, 12, show ? Teal : 0xb8d5e7, true, 2);
    if (show)
        inspectUnitCard(e);
}
