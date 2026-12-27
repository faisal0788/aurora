// Render the actual scenario chart so the briefing and the field use the same coordinates.
void chart(const Map &m, float l, float t, float step) {
    bool shaded = false;
#ifdef TIDE_NATIVE
    if (chartRenderer.ready()) {
        std::vector<board::Tile> tiles(Cells);
        for (int c = 0; c < Cells; ++c)
            tiles[c] = {float(m.tile[c]), 2.f, 0.f, board::feature(m.region, 0.f)};
        shaded = chartRenderer.draw(ui, chartRenderer.preview, ux, tiles, {}, l, t, Width * step, Height * step);
    }
#endif
    if (!shaded)
        for (int c = 0; c < Cells; ++c)
            ui.rect(l + cx(c) * step, t + cy(c) * step, step + .18f, step + .18f, radarColors[m.tile[c]]);
    ui.outline(l, t, Width * step, Height * step, Edge);
}
void operationsCard() {
    float l = w - 472, t = h - 169;
    bevel(l - 1, t - 1, 435, 140, 13, 0x72c9ff, 0x12316b);
    bevel(l, t, 433, 138, 13, 0x132b4c, 0x030e20);
    ramp(l + 15, t, 290, 3, 0x47eaff, Color(0x018aff, 0), true);
    text("STORY CAMPAIGN", l + 19, t + 13, 12, 0x67e1ff, true);
    for (int j = 0; j < Campaign::count; j++)
        ui.rect(l + 262 + j * 22, t + 18, 18, 5,
                (cleared & (1 << j)) ? 0x37ffcf : j == chapterChoice ? 0xffbc36 : 0x496583);
    text("The Silent Channel", l + 17, t + 30, 25, 0xffffff, true);
    ui.text("Mission " + to_string(chapterChoice + 1) + "   /   " + Campaign::brief(chapterChoice).title, l + 20,
            t + 63, 14, 0xc1daef, false, 0, 394);
    commandKey(l + 18, t + 89, 253, 36, cleared ? "Continue campaign" : "Start campaign", Operation, 0, BlueKey);
    commandKey(l + 278, t + 89, 137, 36, "Replays", Library);
}
// The chart and first goals only change with the chosen mission.
struct {
    int chapter = -1;
    Map map;
    std::vector<Goal> goals;
} preview;
void missionBrief() {
    auto &b = Campaign::brief(chapterChoice);
    if (preview.chapter != chapterChoice) {
        preview.chapter = chapterChoice;
        preview.map = Campaign::map(chapterChoice);
        World fresh(preview.map, 0);
        Campaign plan;
        plan.identify(fresh, chapterChoice);
        preview.goals = plan.goals(fresh);
    }
    float l = w / 2 - 449, t = h / 2 - 295, r = l + 316;
    ui.rect(0, 0, w, h, Color(Shade, .76));
    commandPanel(l - 26, t - 21, 950, 638);
    text("THE SILENT CHANNEL", l, t + 6, 13, Gold, true);
    text(b.place, r, t + 6, 14, Teal, true);
    text(string(b.type) + "   /   " + doctrines[b.faction].name, r + 583, t + 6, 14, Dim, true, 2);
    text(b.title, r, t + 28, 34, Light, true);
    auto story = ui.wrap(b.story, 16, false, 578);
    for (size_t n = 0; n < story.size(); ++n)
        text(story[n], r, t + 78 + n * 22, 16, Light);
    for (int i = 0; i < Campaign::count; i++) {
        float y = t + 40 + i * 67;
        bool available = unlocked(i);
        auto &entry = Campaign::brief(i);
        ui.rect(l, y, 284, 60, i == chapterChoice ? Deck : available && over(l, y, 284, 60) ? Edge : Shade);
        ui.rect(l, y, 3, 60, i == chapterChoice ? Gold : bestTimes[i] ? Teal : Edge);
        text(to_string(i + 1), l + 24, y + 17, 20, available ? Gold : Dim, true, 1);
        text(entry.title, l + 48, y + 8, 18, available ? Light : Dim, true);
        text(bestTimes[i] ? "Complete   /   " + timeLabel(bestTimes[i])
             : available  ? entry.type
                          : "Locked",
             l + 48, y + 33, 14, bestTimes[i] ? Teal : Dim);
        if (available)
            buttons.push_back({l, y, 284, 60, SelectChapter, i});
    }
    float a = r, v = t + 156, step = 5.1f;
    chart(preview.map, a, v, step);
    // Crop marks for the landing zone and the first goals.
    auto pin = [&](int at, const string &label, Color c) {
        float mx = a + (cx(at) + .5f) * step, my = v + (cy(at) + .5f) * step;
        ui.circle(mx, my, 10, Shade);
        ui.circle(mx, my, 8, c);
        text(label, mx, my - 9, 13, Shade, true, 1);
    };
    pin(preview.map.home[0], "H", Teal);
    float x0 = r + 346;
    text("FIRST GOALS", x0, v, 13, Dim, true);
    int row = 0;
    for (auto &goal : preview.goals) {
        pin(goal.at, to_string(row + 1), Gold);
        text(to_string(row + 1), x0, v + 26 + row * 27, 15, Gold, true);
        ui.text(goal.label, x0 + 20, v + 26 + row * 27, 15, Light, true, 0, 216);
        ++row;
    }
    text("IN THIS MISSION", x0, v + 128, 13, Dim, true);
    auto learn = ui.wrap(b.lesson, 15, false, 236);
    for (size_t n = 0; n < learn.size(); ++n)
        text(learn[n], x0, v + 152 + n * 21, 15, Light);
    text("Pace", r, t + 412, 15, Light, true);
    btn(r + 56, t + 404, 130, 34, "Standard", relaxedPace ? TogglePace : 0, 0, !relaxedPace);
    btn(r + 192, t + 404, 130, 34, "Relaxed", relaxedPace ? 0 : TogglePace, 0, relaxedPace);
    text(relaxedPace ? "Smaller attacks and more time between them." : "Steady attacks that grow over time.",
         r + 336, t + 413, 14, Dim);
    ui.rect(l, t + 524, 898, 1, Edge);
    btn(l, t + 541, 284, 46, "Back", Operation);
    btn(r + 225, t + 541, 356, 46, "Begin mission     /     Enter", Launch, 0, true);
}
int reelEnd() const {
    auto &b = Campaign::brief(mission.chapter);
    return (b.alternate.empty() || mission.lampSaved() ? b.ending : b.alternate).back().line;
}
void filmPanel() {
    auto &b = Campaign::brief(mission.chapter);
    float band = filmBand(), top = filmTop();
    if (float dark = filmFade(); dark > 0)
        ui.rect(0, 0, w, h, Color(0, 0, 0, dark));
    ui.rect(0, 0, w, top, Color(0, 0, 0, 1));
    ui.rect(0, h - band, w, band, Color(0, 0, 0, 1));
    btn(w - 174, top / 2 - 16, 148, 32, "Skip   /   Space", SkipIntro);
    // Chapter title over the first shot only.
    if (!shotIndex && !epilogue) {
        float seen = std::clamp(std::min((shotAge - .5f) / .6f, (4.6f - shotAge) / .7f), 0.f, 1.f);
        if (seen > 0) {
            float y = top + (h - top - band) * .5f - 62;
            glow(w / 2, y + 56, 420, 120, Color(0x01040a, .62f * seen));
            text("MISSION " + to_string(mission.chapter + 1), w / 2, y, 15, Color(Gold, seen), true, 1);
            text(b.title, w / 2, y + 20, 54, Color(Light, seen), true, 1);
            text(b.place, w / 2, y + 88, 18, Color(Sky, seen), false, 1);
        }
    }
    if (onAir < 0 || airAge > airTime)
        return;
    auto &line = script::lines[onAir];
    auto &role = script::cast[line.who];
    if (!captions)
        return;
    int size = largeCaptions ? 24 : 20;
    float y = h - band + 14;
    speakerMark(w / 2 - ui.text(role.name, w / 2, y, 16, role.color, true, 1) / 2 - 24, y + 11, 11, line.who,
                airAge, 1);
    auto rows = ui.wrap(line.text, size, true, std::min(w - 80, 1050.f));
    for (size_t n = 0; n < rows.size(); ++n)
        text(rows[n], w / 2, y + 26 + n * (size + 7), size, Light, true, 1);
}
// A short banner while the last radio call plays out.
void outcomeBanner() {
    if (curtain < 0)
        return;
    bool win = mission.result == 0;
    float seen = std::min(1.f, curtain / .35f), mid = (w - sidebar) / 2, y = h * .30f;
    ramp(mid - 330, y, 330, 92, Color(0x020812, 0), Color(0x020812, .86f * seen), true);
    ramp(mid, y, 330, 92, Color(0x020812, .86f * seen), Color(0x020812, 0), true);
    text(win ? "MISSION COMPLETE" : "MISSION FAILED", mid, y + 13, 32, Color(win ? Teal : Gold, seen), true, 1);
    text(mission.outcome(g), mid, y + 56, 17, Color(Light, seen), false, 1);
}
void lobbyPanel() {
    auto &m = link->preview;
    float l = w / 2 - 414, t = h / 2 - 257;
    ui.rect(0, 0, w, h, Color(Shade, .71));
    ui.rect(l - 27, t - 19, 882, 563, Panel);
    ui.rect(l - 27, t - 19, 882, 3, Teal);
    const bool queued = link->matchmaking && !link->spectator;
    bool invite = link->room().size() == 10;
    text(link->spectator ? "OBSERVER" : queued ? "QUICK MATCH" : invite ? "PRIVATE LOBBY" :
         !link->room().empty() ? "PUBLIC ROOM" : "DIRECT LOBBY", l, t + 5, 14, Teal, true);
    if (invite)
        btn(l + 492, t - 10, 335, 38, roomName() + "   /   Copy", CopyInvitation, 0, true);
    else
        text(roomName(), l + 826, t + 5, 14, Dim, true, 2);
    text(string(m.landing ? "Expedition" : "Rapid") + (m.beta ? "   /   Advanced Warfare" : link->advanced ? "   /   Advanced" : "   /   Classic"),
         l, t + 35, 30, Light, true);
    text(queued ? "Queue position " + to_string(link->queuePosition) + " of " + to_string(link->queueSize)
                : to_string(link->votes) + " / " + to_string(link->humans) + " ready",
         l + 826, t + 45, 18, Gold, true, 2);
    ui.text(forecastLabel(m.environment) + (m.environment.tactical ? "   /   Tactical weather" : "   /   Visual only"),
            l, t + 78, 14, Teal, true, 0, 808);
    chart(m, l, t + 110, 5.3f);
    for (int i = 0; i < m.count; i++) {
        int c = m.home[i];
        float ax = l + (cx(c) + .5f) * 5.3f, ay = t + 110 + (cy(c) + .5f) * 5.3f;
        ui.circle(ax, ay, 11, Shade);
        text(to_string(i + 1), ax, ay - 9, 14, MarkColors[i], true, 1);
        bool local = !link->spectator && link->side == i, bot = m.bots[i] > 0, here = link->seats & (1 << i),
             voted = link->votesBySeat & (1 << i);
        float z = l + 377, y = t + 100 + 42 * i;
        ui.rect(z, y, 450, 37, local ? Deck : Shade);
        text("P" + to_string(i + 1) + (local ? "  You" : ""), z + 12, y + 9, 14, MarkColors[i], true);
        text(doctrines[m.crews[i]].name, z + 113, y + 9, 14, Light, true);
        text("Team " + to_string(m.teams[i] + 1), z + 212, y + 9, 14, Dim);
        text(bot     ? "Computer"
             : voted ? "Ready"
             : here  ? "Joined"
                     : "Open",
             z + 432, y + 9, 14,
             bot     ? Dim
             : voted ? Teal
             : here  ? Gold
                     : Dim,
             true, 2);
    }
    if (queued) {
        text(link->arenaBusy ? "A match is underway on this host." : "Waiting for more commanders…", l,
             t + 365, 14, Dim);
        text("Starts automatically with " + to_string(link->humans) + " players.", l, t + 387, 14, Dim);
    } else if (link->spectator) {
        text("Live view only. No seat or vote needed.", l, t + 365, 14, Dim);
        text("The host starts once the players are ready.", l, t + 387, 14, Dim);
    } else {
        text("If disconnected, reopen Multiplayer within", l, t + 365, 14, Dim);
        text("60 seconds and choose Rejoin.", l, t + 387, 14, Dim);
    }
    if (!queued)
        text("Observers   /   " + to_string(link->spectators), l, t + 414, 14, Teal, true);
    btn(l, t + 465, 240, 46, queued ? "Leave queue" : "Leave lobby", Back);
    if (!queued && !link->spectator)
        btn(l + 488, t + 465, 339, 46, link->ready ? "Withdraw ready" : "Ready", LobbyReady, 0, true);
}
void archivePanel() {
    float l = w / 2 - 350, t = h / 2 - 266;
    ui.rect(0, 0, w, h, Color(Shade, .67));
    ui.rect(l - 30, t - 24, 760, 590, Panel);
    ui.rect(l - 30, t - 24, 760, 3, Teal);
    text("MATCH RECORDINGS", l, t, 13, Teal, true);
    text("Replays", l, t + 29, 32, Light, true);
    text(to_string(archive.size()) + " saved", l + 694, t + 42, 15, Dim, true, 2);
    if (archive.empty()) {
        text("Your finished matches appear here.", w / 2, t + 209, 21, Light, true, 1);
        text("You can also save a recording from the pause menu.", w / 2, t + 248, 15, Dim, false, 1);
    }
    for (int i = 0; i < 6; i++) {
        int n = archivePage * 6 + i;
        if (n >= int(archive.size()))
            break;
        auto &r = archive[n];
        float y = t + 96 + 60 * i;
        ui.rect(l, y, 700, 54, Shade);
        text(r.label, l + 14, y + 6, 16, Light, true);
        auto stamp = r.path.stem().string();
        std::time_t moment = std::strtoll(stamp.c_str(), nullptr, 10) / 1000;
        char date[32] = "";
        if (auto tm = std::localtime(&moment))
            std::strftime(date, sizeof(date), "%Y-%m-%d     %H:%M", tm);
        text(date, l + 14, y + 29, 12, Dim);
        text(timeLabel(r.length), l + 454, y + 16, 15, Light, true, 2);
        btn(l + 490, y + 7, 196, 40, "Watch", Watch, n);
    }
    btn(l, t + 488, 210, 44, "Back", Back);
    if (archivePage)
        btn(l + 402, t + 488, 132, 44, "Previous", TurnPage, -1);
    if ((archivePage + 1) * 6 < int(archive.size()))
        btn(l + 548, t + 488, 152, 44, "Next", TurnPage, 1);
}
void replayPanel() {
    float l = w / 2 - 372, t = h - 116;
    ui.rect(l - 21, t - 56, 786, 43, Color(Shade, .96f));
    btn(l, t - 53, 113, 33, "−1 tick", TickStep, -1);
    btn(l + 120, t - 53, 113, 33, "+1 tick", TickStep, 1);
    text("Tick " + to_string(g.tick), l + 329, t - 46, 14, Light, true, 1);
    btn(l + 426, t - 53, 154, 33, "Previous order", FindOrder, -1);
    btn(l + 589, t - 53, 155, 33, "Next order", FindOrder, 1);
    ui.rect(l - 21, t - 13, 786, 111, Color(Shade, .965));
    text("REPLAY", l, t + 1, 14, Teal, true);
    text(timeLabel(g.tick) + "   /   " + timeLabel(tape.end), l + 740, t + 1, 14, Light, true, 2);
    text(seekTick >= 0 ? "Seeking..." : "Middle drag to pan     /     Q and E to orbit", w / 2, t + 1, 13,
         Dim, false, 1);
    ui.rect(l, t + 32, 744, 4, Edge);
    float u = float(g.tick) / std::max(1, tape.end);
    ui.rect(l, t + 32, u * 744, 4, Teal);
    for (int tick : markers)
        ui.rect(l + 744.f * tick / std::max(tape.end, 1) - 1.5f, t + 27, 3, 14, Gold);
    ui.circle(l + 744 * u, t + 34, 6, Light);
    buttons.push_back({l, t + 23, 744, 21, Scrub, 0});
    btn(l, t + 50, 120, 35, playing ? "Pause" : g.tick >= tape.end ? "Restart" : "Play", PlayPause, 0, true);
    btn(l + 130, t + 50, 83, 35, "-10 s", StepTape, -10);
    btn(l + 223, t + 50, 83, 35, "+10 s", StepTape, 10);
    btn(l + 316, t + 50, 82, 35, to_string(playSpeed) + "x", PlaybackRate);
    btn(l + 408, t + 50, 165, 35, showAll ? "All vision" : "Player vision", WatchFog);
    btn(l + 583, t + 50, 161, 35, "Close replay", Library);
}
