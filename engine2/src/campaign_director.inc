inline void Campaign::identify(const World &initial, int i) {
    *this = {};
    const auto &tasks = brief(i).tasks;
    chapter = i;
    if (chapter == watch) {
        Harbor::identify(initial);
        return;
    }
    for (const auto &[id, e] : initial.units) {
        for (int j = 0; j < 3; ++j)
            if (e.pos() == tasks[j].at)
                sites[j] = id;
        if (e.side == 0 && e.kind == Depot)
            refinery = id;
    }
}

// Keep the mission rules independent of presentation strings. Completion
// must also be reconstructible when an original site has been destroyed.
inline std::array<bool, 3> Campaign::completed(const World &g) const {
    auto offline = [&](int n) { return !g.find(sites[n]) || friendly(g, sites[n]); };
    switch (chapter) {
    case tutorial:
        return {g.closest(0, Hub, g.map.home[0]) != 0, g.players[0].banked > 0, offline(2)};
    case watch:
        return {g.tick >= hold && friendly(g, refinery), delivered, silenced(g)};
    case echo:
        return {friendly(g, sites[0]), g.players[0].banked >= 4500,
                friendly(g, sites[2]) && (g.tick >= brief(echo).seconds * Hz || g.won(0))};
    case kiln:
    case dawn:
        return {friendly(g, sites[0]) && offline(1) && offline(2), offline(1), offline(2)};
    default:
        return {};
    }
}

inline std::array<Goal, 3> Campaign::goals(const World &g) const {
    std::array<Goal, 3> out{};
    if (!active())
        return out;
    const auto &b = brief(chapter);
    const auto done = completed(g);
    for (int n = 0; n < 3; ++n) {
        out[n].at = b.tasks[n].at;
        out[n].done = done[n];
    }
    if (chapter == tutorial) {
        out[0].label = "Deploy the mobile HQ";
        out[1].label = "Bank one load of crystals";
        out[2].label = "Silence the relay by 08:00";
        int mobile = g.closest(0, done[0] ? Hub : Rig, g.map.home[0]);
        if (mobile)
            out[0].at = g.find(mobile)->pos();
    } else if (chapter == watch) {
        out[0].label = "Hold the refinery to 10:00";
        out[1].label = delivered       ? "Convoy delivered"
                       : g.tick < sail ? "Escort ferries   /   Sail 06:00"
                                       : "Get one ferry to the quay";
        out[2].label = done[2] ? "Battery silenced" : "Neutralize the battery";
    } else if (chapter == echo) {
        out[0].label = "Capture the relay lab intact";
        out[1].label = "Crystals   " + std::to_string(std::min(4500, g.players[0].banked)) + " / 4500";
        out[2].label = "Hold the Academy until 05:00";
    } else {
        out[0].label = chapter == kiln ? "Protect the clinic" : "Defend the ferry station";
        out[1].label = chapter == kiln ? "Silence the north antenna" : "Disable the west silo";
        out[2].label = chapter == kiln ? "Silence the south antenna" : "Disable the east array";
    }
    return out;
}

inline std::string Campaign::hint(const World &g) const {
    if (!active())
        return {};
    if (chapter == watch) {
        if (g.tick < sail)
            return silenced(g) ? "Guard the inland road and the quay" : "Silence the battery before 06:00";
        if (!delivered)
            return "Escort a ferry to the central quay";
        return silenced(g) ? "Hold the refinery until 10:00" : "Neutralize the eastern battery";
    }
    const auto &p = g.players[0];
    if (chapter == tutorial) {
        auto has = [&](int kind) { return g.closest(0, kind, g.map.home[0]) != 0; };
        if (!has(Hub)) {
            auto rig = g.find(g.closest(0, Rig, g.map.home[0]));
            if (!rig)
                return "Wait for your HQ to deploy";
            return g.canDeploy(*rig) ? "Select mobile HQ, then click Deploy" : "Move the HQ to clear ground";
        }
        if (p.finished())
            return "Click Place now, then a green site";
        if (p.plan >= 0)
            return p.held ? "Click the paused build to resume" : "Wait for the build card to finish";
        for (const auto &[id, site] : g.units)
            if (!site.side && site.work && (site.kind == Reactor || site.kind == Depot))
                return "Wait for construction to finish";
        if (!has(Reactor))
            return "Choose Turbine in Build to power your base";
        if (!has(Depot))
            return "Build a Refinery next to crystals";
        if (!has(Miner))
            return "Train a Skipper in Units if none are queued";
        if (p.banked == 0)
            return "The Skipper returns crystals automatically";
        return "Drag over troops, choose Advance, click by relay";
    }
    int s = g.tick / Hz;
    if (chapter == echo) {
        if (s + 10 >= labRaid && (s + 10 - labRaid) % labPeriod < 10)
            return "Incoming patrol. Defend the forward Academy.";
        if (!friendly(g, sites[0])) {
            auto lab = g.find(sites[0]);
            if (!lab || !g.visible(0, *lab))
                return "Move one Artificer up the north trail";
            return "Select only an Artificer and right-click the lab";
        }
        return p.banked < 4500 ? "Train Crawlers and defend the Academy"
                               : "Reinforce the Academy on the rise";
    }
    if (chapter == kiln) {
        if (s + 10 >= passRaid && (s + 10 - passRaid) % passPeriod < 10)
            return "Incoming armor. Cover the clinic.";
        return s < passRaid ? "Guard the fork. Train Anvils at the Steelworks."
                            : "Cover your artillery on the ridge roads";
    }
    return !g.find(sites[1]) || friendly(g, sites[1]) ? "Use gunships to finish the east array"
                                                      : "Send armor west. Cover the station.";
}

inline int Campaign::target(const World &g) const {
    if (!active())
        return -1;
    if (chapter == watch)
        return Harbor::target(g);
    auto objectives = goals(g);
    if (chapter == kiln || chapter == dawn)
        return objectives[objectives[1].done ? 2 : 1].at;
    for (const auto &goal : objectives)
        if (!goal.done)
            return goal.at;
    return objectives[0].at;
}

inline std::string Campaign::outcome(const World &g) const {
    if (!active())
        return {};
    if (result < 0)
        return hint(g);
    if (!result) {
        if (g.won(0))
            return "Enemy command eliminated";
        switch (chapter) {
        case tutorial:
            return "Landing secured and false signal silenced";
        case watch:
            return "Convoy delivered and refinery secured";
        case kiln:
            return "Clinic secured and both antennas offline";
        case echo:
            return "Archive recovered and Academy secured";
        default:
            return "Barrage cancelled and station secured";
        }
    }
    if (g.eliminated(0))
        return "Your command was eliminated";
    switch (chapter) {
    case watch:
        return !friendly(g, refinery) ? "Western refinery lost" : "Both ferries lost";
    case tutorial:
        if (!g.closest(0, Hub, g.map.home[0]))
            return "HQ was not deployed";
        return !g.players[0].banked ? "No crystals banked" : "The relay was still transmitting at 08:00";
    case kiln:
        return !friendly(g, sites[0]) ? "Pass clinic lost" : "An antenna was still live at 06:00";
    case echo:
        if (!friendly(g, sites[2]))
            return "Forward Academy lost";
        if (!g.find(sites[0]))
            return "The relay lab was destroyed";
        return !friendly(g, sites[0]) ? "Lab not captured by 05:00" : "Crystal quota missed";
    default:
        return !friendly(g, sites[0]) ? "Ferry station lost" : "The barrage began at 08:00";
    }
}

inline void Campaign::advance(World &g) {
    if (!active() || result >= 0)
        return;
    if (chapter == watch)
        return Harbor::advance(g);
    const auto &b = brief(chapter);
    bool lost = g.eliminated(0) || (g.winner >= 0 && !g.won(0));
    if (chapter == kiln || chapter == dawn)
        lost |= !friendly(g, sites[0]);
    if (chapter == echo)
        lost |= !g.find(sites[0]) || !friendly(g, sites[2]);
    if (lost) {
        result = 1;
        return;
    }
    const auto done = completed(g);
    if (done[0] && done[1] && done[2])
        result = 0;
    else if (g.tick >= b.seconds * Hz || g.winner >= 0)
        result = 1;
    else if (g.tick % Hz == 0)
        orders(g);
}

// Reinforcements consume the same credits and producer slots as player
// purchases. Silencing a transmitter disables the associated attack route.
inline void Campaign::orders(World &g) const {
    const int s = g.tick / Hz;
    auto train = [&](int side, int producer, int slot) {
        int factory = g.closest(side, producer, g.map.home[side]);
        if (factory)
            g.command(side, {Train, factory, 0, slot});
    };
    auto raid = [&](int side, int dest, int via = -1) {
        std::vector<int> group;
        for (const auto &[id, e] : g.units)
            if (e.side == side && e.ready() && !e.building() && e.stats().damage && e.kind != Boat)
                group.push_back(id);
        if (valid(via))
            for (auto order : g.formation(side, group, via, Sweep))
                g.command(side, order);
        for (auto order : g.formation(side, group, dest, Sweep, valid(via)))
            g.command(side, order);
    };
    if (chapter == tutorial) {
        if (s == 1)
            g.command(1, {Deploy, g.closest(1, Rig, g.map.home[1])});
        if (s == 50)
            for (const auto &[id, e] : g.units)
                if (e.side == 1 && e.kind == Scout && cx(e.pos()) < 40)
                    g.command(1, {Sweep, id, cell(13, 22)});
        return;
    }
    if (s == 3) {
        train(1, Depot, Miner);
        if (chapter == dawn)
            train(2, Depot, Miner);
    }
    if (chapter == kiln) {
        if (due(s, passRaid - 23, passPeriod)) {
            train(1, Mill, Tank);
            train(1, Mill, s < 75 ? Tank : Heavy);
            if (s > 145)
                train(1, Camp, 249);
        }
        if (due(s, passRaid, passPeriod)) {
            int flank = ((s - passRaid) / passPeriod) % 3;
            bool intact = flank && g.find(sites[flank]) && !friendly(g, sites[flank]);
            raid(1, cell(22, 21), intact ? cell(25, flank == 1 ? 10 : 33) : -1);
        }
    } else if (chapter == echo) {
        if (due(s, labRaid - 23, labPeriod)) {
            train(1, Mill, Tank);
            if (s > 90)
                train(1, Mill, 109);
            if (s > 130)
                train(1, Pad, 168);
        }
        if (due(s, labRaid, labPeriod)) {
            g.command(1, {Boost});
            raid(1, cell(33, 18));
        }
    } else {
        for (int side : {1, 2}) {
            if (!g.find(sites[side]) || friendly(g, sites[side]))
                continue;
            if (s % 48 == (side == 1 ? 5 : 17)) {
                train(side, Mill, Tank);
                train(side, Mill, s < 110 ? Tank : Heavy);
                if (side == 2)
                    train(side, Pier, Boat);
            }
            if (s % 48 == (side == 1 ? 27 : 39)) {
                int x = side == 1 ? 14 : 49;
                raid(side, cell(31, 28), cell(x, 29));
                if (side == 2)
                    for (const auto &[id, e] : g.units)
                        if (e.side == side && e.kind == Boat && e.ready())
                            g.command(side, {Sweep, id, cell(30 + id % 4, 23)});
            }
        }
    }
}
