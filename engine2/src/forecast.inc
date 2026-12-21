// The setup screen edits a private draft. Escape leaves the match and the
// custom map alone. All labels derive from the same clock used by the host.
static constexpr const char *skies[] = {"Clear", "Changing", "Rain", "Storm", "Fog", "Sandstorm"};
static constexpr const char *strengths[] = {"Off", "Light", "Normal", "Heavy"};
static string solarTime(int minute) {
    return string(minute < 600 ? "0" : "") + to_string(minute / 60) + (minute % 60 < 10 ? ":0" : ":") +
           to_string(minute % 60);
}
string forecastLabel(const Environment &e) const {
    return solarTime(e.startHour * 60) +
           (e.cycleMinutes ? "   /   " + to_string(e.cycleMinutes) + " min" : "   /   Fixed") + "   /   " +
           skies[e.intensity ? e.pattern : 0];
}
void skyDial(float l, float t, float span) {
    // A 24-hour coastal horizon. The marker follows the selected start hour.
    const float step = span / 24;
    const unsigned palette[] = {0x10204a, 0x121d47, 0x152553, 0x213368, 0x49487a, 0xb76968,
                                0xffa63d, 0xffd789, 0x98dadd, 0x64c6ef, 0x44b1ed, 0x2998ed,
                                0x188bee, 0x168de8, 0x2699df, 0x54b0dc, 0x9abdc7, 0xfcb576,
                                0xff823f, 0xa34d66, 0x493571, 0x273167, 0x142857, 0x10224c};
    const float marker = l + (skyDraft.startHour + .5f) * step;
    for (int j = 0; j < 24; ++j) {
        float x0 = l + j * step;
        ramp(x0, t, step + .45f, 87, palette[j], palette[(j + 1) % 24], true);
        buttons.push_back({x0, t, step, 108, SolarHour, j});
    }
    ramp(l, t, span, 82, Color(0x031434, .49f), Color(0x173056, 0.f));
    for (int j = 0; j < 84; ++j) {
        int pos = j * 79 % 791;
        if (pos > 152 && pos < 669)
            continue;
        ui.rect(l + pos, t + 3 + j * 17 % 52, 1.5f, 1.5f, Color(0xe8f7ff, .62f));
    }
    for (int j = 0; j < 136; ++j) {
        auto peak = [](int i) { return 68.f + sinf(i * .27f) * 7 + sinf(i * .9f) * 2 + sinf(i * .14f) * 4; };
        float x0 = l + j * span / 136, x1 = l + (j + 1) * span / 136;
        ui.ink.quad({x0, t + peak(j)}, {x1, t + peak(j + 1)}, {x1, t + 87}, {x0, t + 87},
                    Color(0x0b2543, .76f));
    }
    ramp(l, t + 82, span, 17, Color(0x184268, .85f), Color(0x041121, .98f));
    for (int i = 0; i < 24; ++i) {
        float x0 = l + (i + .5f) * step;
        ui.rect(x0, t + (i % 3 ? 93 : 87), 1, i % 3 ? 4 : 10, Color(Light, .6f));
        if (i % 3 == 0)
            text(solarTime(i * 60).substr(0, 2), x0, t + 101, 12, i == skyDraft.startHour ? Gold : Dim, true,
                 1);
    }
    {
        const int j = skyDraft.startHour;
        const bool night = j < 6 || j > 18;
        const float y0 = t + 45 - 21 * std::abs(cosf(j * Pi / 12));
        ui.rect(marker - 1, t + 1, 2, 97, Color(Light, .79f));
        glow(marker, y0, 43, 43, Color(night ? Sky : Gold, .54f));
        ui.circle(marker, y0, 12, night ? Sky : 0xffefb4);
        if (night)
            ui.circle(marker + 4, y0 - 3, 9, 0x162c4b);
    }
}
void forecastPanel() {
    float l = (w - 856) / 2, t = (h - 644) / 2, a = l + 32;
    ui.rect(0, 0, w, h, Color(0x010814, .74f));
    commandPanel(l, t, 856, 644);
    text("Time & weather", a, t + 21, 27, Light, true);
    text(fieldName(battlefield), l + 823, t + 31, 15, Teal, true, 2);
    ui.rect(a, t + 70, 792, 1, Edge);
    text("START TIME", a, t + 90, 13, Sky, true);
    text("Choose an hour on the horizon", a + 119, t + 89, 14, Dim);
    btn(a + 563, t + 81, 46, 35, "−", HourStep, -1);
    text(solarTime(skyDraft.startHour * 60), a + 678, t + 85, 21, Light, true, 1);
    btn(a + 746, t + 81, 46, 35, "+", HourStep, 1);
    skyDial(a, t + 130, 792);
    auto row = [&](int index, const string &name) {
        float y = t + 266 + 59 * index;
        text(name, a, y + 11, 14, Sky, true);
        return y;
    };
    float y0 = row(0, "DAY LENGTH");
    int durations[] = {0, 2, 5, 10, 15, 30};
    if (std::find(std::begin(durations), std::end(durations), skyDraft.cycleMinutes) == std::end(durations))
        durations[5] = skyDraft.cycleMinutes;
    for (int i = 0; i < 6; i++) {
        int v = durations[i];
        btn(a + 150 + 108 * i, y0, 102, 40, v ? to_string(v) + " min" : "Fixed", CycleSpeed, v,
            skyDraft.cycleMinutes == v);
    }
    y0 = row(1, "WEATHER");
    for (int i = 0; i < 6; i++)
        btn(a + 150 + 108 * i, y0, 102, 40, skies[i], SkyPattern, i, skyDraft.pattern == i);
    y0 = row(2, "INTENSITY");
    if (skyDraft.pattern)
        for (int i = 0; i < 4; i++)
            btn(a + 150 + 162 * i, y0, 156, 40, strengths[i], SkyIntensity, i, skyDraft.intensity == i);
    else
        text("Clear skies throughout the match", a + 155, y0 + 10, 16, Dim);
    y0 = row(3, "GAMEPLAY");
    btn(a + 150, y0, 213, 40, "Visual only", WeatherImpact, 0, !skyDraft.tactical);
    if (setup.advanced)
        btn(a + 370, y0, 272, 40, "Affect sight & radar", WeatherImpact, 1, skyDraft.tactical);
    else
        text("Sight and radar effects require Advanced Warfare.", a + 380, y0 + 11, 14, Dim);
    string line = skyDraft.tactical ? "Darkness and bad weather reduce vision. Storms interfere with radar."
                  : !skyDraft.cycleMinutes ? "The sun stays fixed. Weather has no effect on your units."
                                           : "Each day lasts " + to_string(skyDraft.cycleMinutes) +
                                                 " minutes of match time. Unit statistics stay the same.";
    ui.text(line, a, t + 509, 15, Light, false, 0, 790);
    ui.rect(a, t + 550, 792, 1, Edge);
    btn(a, t + 571, 180, 45, "Clear noon", ClearNoon);
    btn(a + 195, t + 571, 180, 45, "Defaults", SkyDefaults);
    btn(a + 452, t + 571, 124, 45, "Cancel", SkyCancel);
    commandKey(a + 588, t + 571, 204, 45, "Apply    /    Enter", SkyApply, 0, GoldKey);
}
string currentWeather(const Conditions &c) const {
    return c.storm > 95   ? "Storm"
           : c.rain > 55  ? "Rain"
           : c.fog > 80   ? "Fog"
           : c.dust > 70  ? "Sandstorm"
           : c.dark > 900 ? "Clear night"
           : c.dark > 40  ? c.minute < 720 ? "Dawn" : "Dusk"
                          : "Clear";
}
void skyReadout() {
    auto &e = g.map.environment;
    if (e == Environment{} || standings || mapOpen)
        return;
    const auto state = conditionsAt(e, g.tick);
    const bool observing = watching() || page == Replay;
    float right = w - (observing ? 18 : sidebar + 16);
    bool compact = !observing && right < 952;
    float l = observing ? 19 : compact ? 486 : right - 190;
    float t = observing ? 79 : compact ? 108 : 18;
    if (compact && ordersOpen)
        return;
    bool loss = e.tactical && (g.sightLoss() || g.radarLoss());
    bevel(l, t, 190, 46, 5, 0x193551, 0x051329);
    unsigned accent = state.dark > 690 ? 0x9dc1ff : state.storm > 100 ? 0x65e8ff : Gold;
    ui.rect(l, t, 3, 46, accent);
    text(solarTime(state.minute), l + 13, t + 5, 16, accent, true);
    ui.text(currentWeather(state), l + 177, t + 5, 15, Light, true, 2, 100);
    string lower = loss
                       ? "Sight −" + to_string(g.sightLoss()) + "%   Radar −" + to_string(g.radarLoss()) + "%"
                   : e.pattern == 1 && e.intensity
                       ? string("Next   /   ") + skies[patternAt(e, g.tick / frontDuration + 1)]
                   : e.tactical ? "Tactical weather"
                                : "Visual only";
    ui.text(lower, l + 13, t + 26, 12, loss ? Gold : Dim, true, 0, 169);
}
