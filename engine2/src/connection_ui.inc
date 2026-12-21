// Address entry, host-selected playlist, and a private record for this profile.
PlayerStats personalRecord{};
float recordRead = -100;
void connectionPanel() {
    float a = menuLeft(), b = (h - 710) * .5f, top = b + 184;
    menuTitle(a, b);
    if (page == Connect) {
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
        btn(a, top + 453, 392, 43, "Back", Back);
        return;
    }
    text(endpoint, a, top, 15, Teal, true);
    text(link->spectator     ? "Connecting to observer feed…"
         : link->matchmaking ? "Joining match queue…"
         : link->side >= 0   ? "Waiting for commanders…"
                             : "Connecting…",
         a, top + 37, 19, Light, true);
    if (!link->spectator && link->side >= 0)
        text("Player " + to_string(link->side + 1), a, top + 79, 15, Dim);
    btn(a, top + 130, 336, 44, "Cancel", Back);
}
