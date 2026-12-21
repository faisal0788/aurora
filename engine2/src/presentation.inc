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
    for (int j = 0; j < Campaign::count; j++) {
        float a = l + 296 + j * 24;
        ui.rect(a, t + 18, 20, 5, (cleared & (1 << j)) ? 0x37ffcf : j == chapterChoice ? 0xffbc36 : 0x496583);
    }
    text("The Silent Channel", l + 17, t + 30, 25, 0xffffff, true);
    ui.text("0"+to_string(chapterChoice+1)+"   /   "+Campaign::brief(chapterChoice).title,l+20,t+63,14,0xc1daef,false,0,394);
    commandKey(l+18,t+89,253,36,cleared?"Continue campaign":"Start campaign",Operation,0,BlueKey);
    commandKey(l+278,t+89,137,36,"Replays",Library);
}
void missionBrief() {
    auto &b = Campaign::brief(chapterChoice);
    auto m = Campaign::map(chapterChoice);
    float l = w / 2 - 449, t = h / 2 - 295, r = l + 316;
    ui.rect(0, 0, w, h, Color(Shade, .76));
    commandPanel(l - 26, t - 21, 950, 638);
    text("CAMPAIGN     /     THE SILENT CHANNEL", l, t + 6, 13, Gold, true);
    text("CHAPTER  0" + to_string(chapterChoice + 1) + "    /    " + doctrines[b.faction].name, r, t + 6, 13,
         Teal, true);
    text(b.type, r + 583, t + 6, 13, Dim, true, 2);
    text(b.title, r, t + 36, 32, Light, true);
    text(b.story, r, t + 94, 14, Light);
    for (int i = 0; i < Campaign::count; i++) {
        float y = t + 48 + i * 92;
        bool available = unlocked(i);
        auto &entry = Campaign::brief(i);
        ui.rect(l, y, 284, 81, i == chapterChoice ? Deck : available && over(l, y, 284, 81) ? Edge : Shade);
        ui.rect(l, y, 3, 81, i == chapterChoice ? Gold : bestTimes[i] ? Teal : Edge);
        text("0" + to_string(i + 1), l + 16, y + 17, 13, available ? Gold : Dim, true);
        text(entry.title, l + 50, y + 13, 18, available ? Light : Dim, true);
        text(bestTimes[i] ? "Complete    /    " + timeLabel(bestTimes[i])
             : available  ? entry.type
                          : "Locked",
             l + 50, y + 45, 14, bestTimes[i] ? Teal : Dim);
        if (available)
            buttons.push_back({l, y, 284, 81, SelectChapter, i});
    }
    float a = r + 8, v = t + 136, step = 4.3f;
    chart(m, a, v, step);
    text("MISSION AREA", r + 320, t + 154, 13, Dim, true);
    text(string(doctrines[b.faction].name) + " fleet", r + 320, t + 181, 21, Light, true);
    text(string(chapterChoice == 1 ? "Hold for " : "Time limit    ") + timeLabel(b.seconds * Hz), r + 320,
         t + 218, 16, Gold, true);
    text(to_string(m.count) + " commands on the field", r + 320, t + 250, 14, Dim);
    text("Select an objective in play", r + 320, t + 281, 14, Dim);
    text("to center the camera.", r + 320, t + 302, 14, Dim);
    for (int i = 0; i < 3; i++) {
        auto &task = b.tasks[i];
        float y = t + 346 + i * 55;
        text("0" + to_string(i + 1), r + 8, y, 14, Teal, true);
        text(task.text, r + 44, y, 16, Light, true);
        text(task.help, r + 44, y + 23, 14, Dim);
        float mx = a + (cx(task.at) + .5f) * step, my = v + (cy(task.at) + .5f) * step;
        ui.circle(mx, my, 11, Shade);
        text(to_string(i + 1), mx, my - 9, 14, Gold, true, 1);
    }
    ui.rect(l, t + 517, 898, 1, Edge);
    btn(l, t + 537, 284, 46, "Back", Operation);
    btn(r + 225, t + 537, 356, 46, "Begin chapter     /     Enter", Launch, 0, true);
}
void filmPanel() {
    auto &b = Campaign::brief(mission.chapter);
    auto &s = b.scenes[shotIndex];
    float band = filmBand();
    ui.rect(0, 0, w, 78, Shade);
    ui.rect(0, h - band, w, band, Shade);
    text("0" + to_string(mission.chapter + 1) + "     /     " + b.title, 42, 24, 22, Light, true);
    btn(w - 223, 20, 186, 39, "Skip    /    Space", SkipIntro);
    if (captions) {
        text(s.speaker, w / 2, h - band + 16, 16, Gold, true, 1);
        text(s.line, w / 2, h - band + 49, largeCaptions ? 23 : 18, Light, true, 1);
    }
    for (int i = 0; i < 3; i++) {
        float a = w / 2 - 98 + 67 * i;
        ui.rect(a, h - 22, 60, 3, Edge);
        ui.rect(a, h - 22,
                60 * (i == shotIndex ? std::min(1.f, shotAge / shotDuration) : float(i < shotIndex)), 3,
                Teal);
    }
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
