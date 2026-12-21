// Address entry, host-selected playlist, and a private record for this profile.
PlayerStats personalRecord{};
float recordRead = -100;
void connectionPanel() {
    float a = menuLeft(), b = (h - 710) * .5f, top = b + 184;
    menuTitle(a, b);
    if (page == Connect) {
#ifdef TIDE_NATIVE
        if (internet) {
            auto &b = browser;
            text("ONLINE", a, top, 16, Teal, true);
            string state = b.latency == -1 ? "Finding rooms..." : b.latency < 0 ? "Reconnecting..." : "Live";
            text(state, a + 392, top + 1, 14, b.latency < 0 ? Dim : Teal, true, 2);
            commandKey(a, top + 31, 392, 50, "Quick match    /    1 vs 1", OnlineRoom, 3, GoldKey);
            text("PUBLIC ROOMS", a, top + 99, 13, Dim, true);
            text("AUTO REFRESH", a + 392, top + 99, 11, Dim, true, 2);
            static const char *titles[] = {"Glasswater Bay", "Breakwater Bay", "Crosswind Basin"};
            static const char *rules[] = {"Rapid", "Expedition", "2 vs 2"};
            for (int i = 0; i < 3; ++i) {
                float y = top + 121 + 49 * i;
                int seats = i == 2 ? 4 : 2;
                bool locked = b.latency < 0 || b.busy[i] || b.players[i] >= seats;
                keyFace(a, y, 392, 43, !locked && over(a, y, 392, 43));
                text(titles[i], a + 11, y + 5, 14, Light, true);
                text(rules[i], a + 11, y + 23, 12, Dim);
                string count = b.latency < 0 ? "" : to_string(b.players[i]) + " / " + to_string(seats);
                text(count, a + 267, y + 13, 14, Dim, true, 2);
                text(b.latency < 0 ? "..."
                     : b.busy[i]   ? "In battle"
                     : locked      ? "Full"
                                   : "Join",
                     a + 378, y + 12, 15, locked ? Dim : Teal, true, 2);
                if (!locked)
                    buttons.push_back({a, y, 392, 43, OnlineRoom, i});
            }
            btn(a, top + 282, 191, 42, "Create private", OnlineRoom, 4, true);
            btn(a + 201, top + 282, 191, 42, "Direct IP / LAN", NetTab);
            ui.rect(a, top + 335, 242, 43, Panel);
            ui.outline(a, top + 335, 242, 43, Teal);
            text(invitation.empty() ? "Type or paste room code" : invitation + "|", a + 12, top + 347, 15,
                 invitation.empty() ? Dim : Light, true);
            btn(a + 252, top + 335, 140, 43, "Join code", OnlinePrivate, 0, invitation.size() == 10);
            if (!savedSeat.empty())
                btn(a, top + 395, 392, 43, "Rejoin last match", RestoreSeat, 0, true);
            else
                text("Pick a room, then select Ready in the lobby.", a, top + 408, 14, Dim);
            btn(a, top + 453, 392, 43, "Back", Back);
            return;
        }
#endif
        text("MULTIPLAYER", a, top, 15, Teal, true);
        text("IPv4 address and TCP port", a + 392, top + 1, 14, Dim, false, 2);
        ui.rect(a, top + 32, 392, 49, Panel);
        ui.outline(a, top + 32, 392, 49, Teal);
        text(endpoint + (int(clock * 2) % 2 ? "|" : ""), a + 14, top + 44, 19);
        btn(a, top + 94, 392, 50, "Join server", ConnectNow, 0, true);
        btn(a, top + 154, 191, 45, "Quick match", JoinQuick, 0, true);
        btn(a + 201, top + 154, 191, 45, "Watch", JoinWatch, 0, true);
        text("Quick match joins the host’s queue.", a, top + 215, 14, Dim);
        text("Watch requires an open observer slot.", a, top + 237, 14, Dim);
        if (clock < recordRead || clock - recordRead > 3.f) {
            personalRecord = Client::readStats(profile / "multiplayer.stats");
            recordRead = clock;
        }
        auto &s = personalRecord;
        ui.rect(a, top + 272, 392, 113, Panel);
        ui.rect(a, top + 272, 392, 2, Edge);
        text("LOCAL RECORD", a + 14, top + 286, 13, Teal, true);
        text(to_string(s.matches) + (s.matches == 1 ? " match" : " matches"), a + 378, top + 286, 13, Dim,
             true, 2);
        text(to_string(s.wins) + " wins    /    " + to_string(s.losses) + " losses    /    " +
                 to_string(s.draws) + " draws",
             a + 14, top + 311, 17, Light, true);
        text(to_string(s.kills) + " kills    /    " + to_string(s.deployed) + " deployed    /    " +
                 to_string(s.credits) + " credits",
             a + 14, top + 347, 13, Dim);
        if (!savedSeat.empty()) {
            std::istringstream info(savedSeat);
            string host;
            int port;
            if (info >> host >> port && host.size() <= 15 &&
                host.find_first_not_of("0123456789.") == string::npos)
                btn(a, top + 398, 392, 43, "Rejoin   /   " + host + ":" + to_string(port), RestoreSeat);
        }
#ifdef TIDE_NATIVE
        btn(a, top + 453, 191, 43, "Online rooms", NetTab, 0, true);
        btn(a + 201, top + 453, 191, 43, "Back", Back);
#else
        btn(a, top + 453, 392, 43, "Back", Back);
#endif
        return;
    }
    text(roomName(), a, top, 15, Teal, true);
    text(link->spectator     ? "Connecting to observer feed…"
         : link->matchmaking ? "Joining match queue…"
         : link->side >= 0   ? "Waiting for commanders…"
                             : "Connecting…",
         a, top + 37, 19, Light, true);
    if (!link->spectator && link->side >= 0)
        text("Player " + to_string(link->side + 1), a, top + 79, 15, Dim);
    btn(a, top + 130, 336, 44, "Cancel", Back);
}
