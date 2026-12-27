inline void Campaign::identify(const World &initial, int i, int ease) {
    *this = {};
    chapter = i;
    relaxed = ease;
    auto at = [&](int x, int y) {
        for (const auto &[id, e] : initial.units)
            if (e.pos() == cell(x, y))
                return id;
        return 0;
    };
    auto bind = [&](std::initializer_list<std::pair<int, int>> places) {
        int n = 0;
        for (auto [x, y] : places)
            sites[n++] = at(x, y);
    };
    switch (i) {
    case LowWater:
        bind({{51, 18}});
        for (auto [x, y] : {std::pair{36, 20}, {37, 22}, {44, 20}, {45, 22}, {46, 20}})
            squad.push_back(at(x, y));
        break;
    case Foothold: bind({{46, 29}, {44, 16}}); break;
    case HarborWatch:
        bind({{0, 0}, {40, 10}, {4, 4}, {5, 5}, {47, 20}, {53, 5}});
        for (const auto &[id, e] : initial.units)
            if (e.side == 0 && e.kind == Depot)
                sites[0] = id;
        break;
    case CinderPass: bind({{21, 21}, {40, 10}, {40, 33}}); break;
    case DeadAir: bind({{27, 13}, {31, 18}}); break;
    case CommonFrequency: bind({{31, 30}, {14, 13}, {49, 13}}); break;
    case TheLight: bind({{53, 15}, {43, 33}, {44, 17}, {56, 24}}); break;
    }
}
inline bool Campaign::say(int bit, int line) {
    if (flags & (1 << bit))
        return false;
    flags |= 1 << bit;
    if (line >= 0)
        radio.push_back(line);
    return true;
}
inline void Campaign::enter(const World &g, int next, int line) {
    stage = next;
    since = g.tick;
    if (line >= 0)
        radio.push_back(line);
}
inline bool Campaign::routed(const World &g, int first, int n) const {
    for (int j = first; j < first + n; ++j)
        if (g.find(squad[j]))
            return false;
    return true;
}
inline void Campaign::muster(World &g, int side, int producer, int slot, int n) const {
    int id = g.closest(side, producer, g.map.home[side]);
    while (id && n-- > 0)
        g.command(side, {Train, id, 0, slot});
}
// The newest recruits go first. The garrison placed on the map stays with the
// base until a wave grows large enough to need it.
inline void Campaign::assault(World &g, int side, int dest, int most, int via, bool naval) const {
    std::vector<int> group;
    for (auto it = g.units.rbegin(); it != g.units.rend() && int(group.size()) < most; ++it) {
        const auto &e = it->second;
        if (e.side == side && e.ready() && !e.building() && e.stats().damage && (e.kind == Boat) == naval)
            group.push_back(it->first);
    }
    std::sort(group.begin(), group.end());
    if (valid(via))
        for (auto order : g.formation(side, group, via, Sweep))
            g.command(side, order);
    for (auto order : g.formation(side, group, dest, Sweep, valid(via)))
        g.command(side, order);
}
// Attack schedules run in whole seconds from the start of the stage. The
// relaxed setting starts later and leaves half as much time again between.
inline bool Campaign::wave(const World &g, int first, int period) const {
    int s = g.tick - since;
    if (s % Hz)
        return false;
    s /= Hz;
    if (relaxed) {
        first = first * 3 / 2;
        period = period * 3 / 2;
    }
    return s >= first && (s - first) % period == 0;
}
// Attack size grows with every minute of the stage.
inline int Campaign::strength(const World &g, int first, int each) const {
    int minutes = (g.tick - since) / (60 * Hz);
    return relaxed ? std::max(2, first * 2 / 3) + minutes * each / 2 : first + minutes * each;
}

inline void Campaign::lowWater(World &g) {
    bool alive = false, contact = false, armor = false;
    int pier = cell(27, 18);
    for (const auto &[id, e] : g.units)
        if (!e.side && !e.building() && e.stats().damage) {
            alive = true;
            if (!stage && dist2(e.pos(), pier) <= 20) {
                enter(g, 1);
                say(1, script::LowPier);
            }
        }
    if (!alive) {
        result = 1;
        return;
    }
    if (g.tick == 2 * Hz)
        say(0, script::LowStart);
    auto seen = [&](int n) {
        auto e = g.find(squad[n]);
        return e && g.visible(0, *e);
    };
    contact = seen(0) || seen(1);
    armor = seen(2);
    if (stage == 1 && contact)
        say(2, script::LowContact);
    if (stage == 1 && routed(g, 0, 2))
        enter(g, 2, script::LowClear);
    if (stage == 2 && armor)
        say(3, script::LowArmor);
    if (stage == 2 && routed(g, 2, 3))
        enter(g, 3, script::LowRelay);
    if (offline(g, 0)) {
        result = 0;
        radio.push_back(script::LowThanks);
    }
}

inline void Campaign::foothold(World &g) {
    if (offline(g, 0) && offline(g, 1)) {
        result = 0;
        return;
    }
    auto ready = [&](int kind) {
        for (const auto &[id, e] : g.units)
            if (!e.side && e.kind == kind && e.ready())
                return true;
        return false;
    };
    int rifles = 0, close = 0;
    for (const auto &[id, e] : g.units) {
        rifles += !e.side && e.kind == Scout;
        close += e.side == 1 && !e.building() && e.stats().damage && cx(e.pos()) < 38;
    }
    const bool done[] = {ready(Hub), ready(Reactor), ready(Depot), g.players[0].banked > 0, ready(Camp),
                         rifles >= 6};
    constexpr int lines[] = {script::FootPower, script::FootOre, script::None,
                             script::FootLoad,  script::FootTrain, script::FootRaid};
    if (stage < 6) {
        if (done[stage]) {
            int line = lines[stage];
            enter(g, stage + 1);
            if (line >= 0)
                say(stage, line);
            if (stage == 5 || stage == 6)
                muster(g, 1, Camp, 201, 2);
        }
    } else if (stage == 6) {
        int s = g.tick - since;
        if (s == 5 * Hz)
            assault(g, 1, cell(20, 23), relaxed ? 2 : 4);
        if (s > 25 * Hz && !close) {
            enter(g, 7, script::FootDriver);
            radio.push_back(script::FootPush);
        }
    } else {
        if (wave(g, 40, 80)) {
            muster(g, 1, Camp, 201, 2);
            muster(g, 1, Mill, 95);
        }
        if (wave(g, 70, 80))
            assault(g, 1, cell(20, 23), strength(g, 3, 1));
    }
}

inline void Campaign::harborWatch(World &g) {
    bool afloat = false;
    for (int n : {2, 3})
        if (friendly(g, sites[n])) {
            afloat = true;
            if (stage == 1 && dist2(g.find(sites[n])->pos(), cell(31, 5)) <= 6 && !(flags & FerryIn)) {
                flags |= FerryIn;
                enter(g, 2, script::HarborQuay);
            }
        }
    if (!friendly(g, sites[0]) || (!afloat && !(flags & FerryIn))) {
        result = 1;
        return;
    }
    const int s = g.tick - since;
    if (!stage && g.tick == 3 * Hz)
        say(0, script::HarborStart);
    if (!stage && offline(g, 1)) {
        enter(g, 1, script::HarborQuiet);
        muster(g, 1, Pier, 153, relaxed ? 1 : 2);
        return;
    }
    if (stage == 1) {
        if (s == 14 * Hz)
            say(1, script::HarborBoats);
        if (s == 16 * Hz)
            assault(g, 1, cell(35, 4), 4, -1, true);
        if (s == 34 * Hz)
            say(2, script::HarborKids);
        if (s == 35 * Hz)
            say(3, script::HarborLook);
        // Captains sail together. The player may also take the helm early.
        if (s == 45 * Hz)
            for (int n : {2, 3})
                if (friendly(g, sites[n]))
                    g.command(0, {Move, sites[n], cell(31, 2 + n)});
    }
    if (stage == 2 && s >= WatchHold) {
        result = 0;
        return;
    }
    int home = cell(7, 15), quay = cell(30, 13);
    if (wave(g, stage == 2 ? 2 : 75, 65)) {
        muster(g, 1, Mill, Tank, stage && !relaxed ? 2 : 1);
        if (stage)
            muster(g, 1, Camp, 201, 2);
    }
    if (wave(g, stage == 2 ? 20 : 100, 65))
        assault(g, 1, stage == 2 ? quay : home, strength(g, stage == 2 ? 6 : 2, 1));
}

inline void Campaign::cinderPass(World &g) {
    if (!friendly(g, sites[0])) {
        result = 1;
        return;
    }
    if (g.tick == 3 * Hz)
        say(0, script::PassStart);
    const int left = !offline(g, 1) + !offline(g, 2);
    if (left == 1 && !stage) {
        // Waves keep the mission clock, so the second road is no quieter.
        stage = 1;
        radio.push_back(script::PassFirst);
        radio.push_back(script::PassKeep);
    }
    if (!left) {
        result = 0;
        radio.push_back(script::PassSecond);
        return;
    }
    const int s = g.tick / Hz;
    if (wave(g, 75, 60)) {
        muster(g, 1, Mill, Tank, 1);
        if (s > 80)
            muster(g, 1, Mill, relaxed ? Tank : Heavy);
        if (s > 160)
            muster(g, 1, Camp, 249);
    }
    if (wave(g, 98, 60)) {
        say(1, script::PassWave);
        int road = (s / 60) % 3;
        bool live = road && !offline(g, road);
        assault(g, 1, cell(22, 21), strength(g, 2, 1), live ? cell(25, road == 1 ? 10 : 33) : -1);
    }
}

inline void Campaign::deadAir(World &g) {
    if (!g.find(sites[0]) || !friendly(g, sites[1]) || (stage && !friendly(g, sites[0]))) {
        result = 1;
        return;
    }
    if (g.tick == 3 * Hz)
        say(0, script::AirStart);
    if (!stage) {
        if (friendly(g, sites[0]))
            enter(g, 1, script::AirInside);
        // A lone patrol keeps the forward Academy honest before the alarm.
        if (wave(g, 80, 75))
            muster(g, 1, Camp, 200, 2);
        if (wave(g, 100, 75))
            assault(g, 1, cell(33, 18), strength(g, stage ? 3 : 2, stage ? 2 : 1));
        return;
    }
    const int s = g.tick - since;
    if (s >= LabHold) {
        result = 0;
        return;
    }
    if (s == 95 * Hz)
        say(2, script::AirCounts);
    if (wave(g, 3, 42)) {
        muster(g, 1, Mill, Tank);
        if (s > 40 * Hz)
            muster(g, 1, Mill, 109);
        if (s > 80 * Hz)
            muster(g, 1, relaxed ? Camp : Pad, relaxed ? 200 : 168);
    }
    if (wave(g, 24, 42)) {
        say(1, script::AirWave);
        assault(g, 1, cell(33, 18), strength(g, stage ? 3 : 2, stage ? 2 : 1));
    }
}

inline void Campaign::commonFrequency(World &g) {
    if (!friendly(g, sites[0]) || g.tick >= limit()) {
        result = 1;
        return;
    }
    if (g.tick == 3 * Hz)
        say(0, script::CommonStart);
    if (g.tick == 60 * Hz)
        say(1, script::CommonHelp);
    const bool west = offline(g, 1), east = offline(g, 2);
    if (west && east) {
        result = 0;
        return;
    }
    if (west)
        say(2, script::CommonWest);
    if (east)
        say(3, script::CommonEast);
    if (!west && !east && g.tick == limit() / 2)
        say(4, script::CommonHalf);
    for (int side : {1, 2}) {
        if (offline(g, side))
            continue;
        int first = side == 1 ? 55 : 85;
        if (wave(g, first, 66)) {
            muster(g, side, Mill, Tank, relaxed ? 1 : 2);
            if (g.tick > 110 * Hz)
                muster(g, side, Mill, Heavy);
            if (side == 2)
                muster(g, side, Pier, Boat);
        }
        if (wave(g, first + 24, 66)) {
            assault(g, side, cell(31, 28), strength(g, 2, 1), cell(side == 1 ? 14 : 49, 29));
            if (side == 2)
                assault(g, side, cell(31, 23), 2, -1, true);
        }
    }
}

inline void Campaign::theLight(World &g) {
    if (g.tick == 3 * Hz)
        say(0, script::LastStart);
    if (offline(g, 0) && offline(g, 1) && offline(g, 2) && offline(g, 3)) {
        if (friendly(g, sites[0]))
            flags |= LampSaved;
        result = 0;
        return;
    }
    int dark = offline(g, 1) + offline(g, 2) + offline(g, 3);
    if (dark >= 1)
        say(1, script::LastForty);
    if (dark >= 2)
        say(2, script::LastWrong);
    if (dark == 3 && !stage) {
        stage = 1;
        radio.push_back(script::LastOrrin);
        if (!offline(g, 0))
            radio.push_back(script::LastChoice);
    }
    if (wave(g, 55, 60)) {
        muster(g, 1, Mill, Tank, relaxed || g.tick < 90 * Hz ? 1 : g.tick < 240 * Hz ? 2 : 4);
        if (g.tick > 80 * Hz)
            muster(g, 1, Mill, 111);
        muster(g, 1, Pier, 162, g.tick > 150 * Hz && !relaxed ? 2 : 1);
    }
    if (wave(g, 85, 60)) {
        assault(g, 1, cell(18, 33), strength(g, 4, 4), cell(34, 36));
        assault(g, 1, cell(23, 22), strength(g, 1, 1), -1, true);
    }
}

inline void Campaign::advance(World &g) {
    if (!active() || result >= 0)
        return;
    if (g.eliminated(0) || (g.winner >= 0 && !g.won(0))) {
        result = 1;
        return;
    }
    // Wiping out every opposing command always ends the mission.
    if (g.winner >= 0) {
        if (chapter == TheLight && friendly(g, sites[0]))
            flags |= LampSaved;
        result = chapter == DeadAir && !friendly(g, sites[0]) ? 1 : 0;
        return;
    }
    switch (chapter) {
    case LowWater: return lowWater(g);
    case Foothold: return foothold(g);
    case HarborWatch: return harborWatch(g);
    case CinderPass: return cinderPass(g);
    case DeadAir: return deadAir(g);
    case CommonFrequency: return commonFrequency(g);
    case TheLight: return theLight(g);
    }
}

inline int Campaign::clock(const World &g) const {
    int end = chapter == HarborWatch && stage == 2 ? since + WatchHold
              : chapter == DeadAir && stage == 1   ? since + LabHold
              : chapter == CommonFrequency         ? limit()
                                                   : -1;
    return end < 0 ? -1 : std::max(0, (end - g.tick + Hz - 1) / Hz);
}

inline std::vector<Goal> Campaign::goals(const World &g) const {
    std::vector<Goal> out;
    auto add = [&](const std::string &label, int at, bool done) { out.push_back({label, at, done}); };
    // Tutorials show one step at a time, under the steps already finished.
    auto steps = [&](std::initializer_list<std::pair<const char *, int>> list) {
        int n = 0;
        for (auto [label, at] : list) {
            if (n >= stage - 2 && n <= stage)
                add(label, at, n < stage || result == 0);
            ++n;
        }
    };
    auto at = [&](int id, int otherwise) {
        auto e = g.find(id);
        return e ? e->pos() : otherwise;
    };
    const int home = active() ? g.map.home[0] : 0;
    switch (chapter) {
    case LowWater:
        steps({{"Reach the pier", cell(27, 18)},
               {"Clear the main street", cell(36, 21)},
               {"Knock out the gun truck", cell(44, 21)},
               {"Capture the relay", cell(51, 18)}});
        break;
    case Foothold: {
        int base = at(g.closest(0, Hub, home), at(g.closest(0, Rig, home), home));
        int rifles = 0;
        for (const auto &[id, e] : g.units)
            rifles += !e.side && e.kind == Scout;
        const std::string squadLabel =
            stage > 5 ? "Train six riflemen" : "Train six riflemen   " + std::to_string(std::min(rifles, 6)) + " / 6";
        steps({{"Deploy the headquarters", base},
               {"Build a turbine", base},
               {"Build a refinery by the crystals", cell(6, 16)},
               {"Deliver a load of crystals", cell(6, 16)},
               {"Build a garrison", base},
               {squadLabel.c_str(), base},
               {"Beat back the raid", cell(20, 23)}});
        if (stage >= 7) {
            add("Destroy the drill hall", cell(44, 16), offline(g, 1));
            add("Destroy the steelworks", cell(46, 29), offline(g, 0));
        }
        break;
    }
    case HarborWatch: {
        add("Keep the refinery standing", at(sites[0], cell(5, 13)), result == 0);
        add("Silence the headland battery", cell(40, 10), offline(g, 1));
        if (stage) {
            int boat = friendly(g, sites[2]) ? at(sites[2], 0) : at(sites[3], cell(31, 5));
            add("Bring a ferry to the quay", stage == 1 ? boat : cell(31, 5), stage > 1);
        }
        if (stage > 1)
            add("Hold while they get off", cell(30, 11), result == 0);
        break;
    }
    case CinderPass:
        add("Protect the clinic", cell(21, 21), result == 0);
        add("Silence the north antenna", cell(40, 10), offline(g, 1));
        add("Silence the south antenna", cell(40, 33), offline(g, 2));
        break;
    case DeadAir:
        add("Capture the lab intact", cell(27, 13), friendly(g, sites[0]));
        add("Protect the forward academy", cell(31, 18), result == 0);
        if (stage)
            add("Hold while Sen reads the archive", cell(29, 15), result == 0);
        break;
    case CommonFrequency:
        add("Protect the ferry station", cell(31, 30), result == 0);
        add("Destroy the west battery", cell(14, 13), offline(g, 1));
        add("Destroy the east battery", cell(49, 13), offline(g, 2));
        break;
    case TheLight:
        add("Cut the causeway generator", cell(43, 33), offline(g, 1));
        add("Cut the shore generator", cell(44, 17), offline(g, 2));
        add("Cut the ridge generator", cell(56, 24), offline(g, 3));
        if (stage || result == 0)
            add("Capture or destroy the control house", cell(53, 15), offline(g, 0));
        break;
    }
    return out;
}

inline int Campaign::target(const World &g) const {
    if (!active())
        return -1;
    auto list = goals(g);
    // Standing orders come first in the list, so look for the newest task.
    bool standing = chapter == HarborWatch || chapter == CinderPass || chapter == CommonFrequency;
    for (size_t n = standing ? 1 : 0; n < list.size(); ++n)
        if (!list[n].done && !(chapter == DeadAir && n == 1))
            return list[n].at;
    return list.empty() ? g.map.home[0] : list.front().at;
}

inline std::string Campaign::hint(const World &g) const {
    if (!active())
        return {};
    const auto &p = g.players[0];
    auto engineer = [&] { return g.closest(0, Tech, g.map.home[0]) != 0; };
    switch (chapter) {
    case LowWater:
        return stage == 0   ? "Drag a box over the squad, then right-click near the pier"
               : stage == 1 ? "Choose Advance, then click up the road"
               : stage == 2 ? "Send the Bastion in front of the riflemen"
               : engineer() ? "Select the engineer and right-click the relay"
                            : "The engineer is down. Destroy the relay instead";
    case Foothold: {
        if (stage == 6)
            return "Keep your squad on the road in front of the base";
        if (stage == 7)
            return g.closest(0, Mill, g.map.home[0]) ? "Train tanks, then attack along the road"
                                                        : "Build a foundry for tanks, then attack along the road";
        if (!stage) {
            auto rig = g.find(g.closest(0, Rig, g.map.home[0]));
            return rig && !g.canDeploy(*rig) ? "Move the command truck to open ground"
                                             : "Select the command truck and deploy it";
        }
        if (stage == 3)
            return "The hauler collects crystals by itself";
        if (p.finished())
            return "It's ready. Click the card again, then click a green spot";
        if (p.plan >= 0)
            return p.held ? "Construction is paused. Click the card to resume" : "Wait for the card to fill";
        for (const auto &[id, e] : g.units)
            if (!e.side && e.building() && e.work)
                return "Your crew is putting it up";
        return stage == 1   ? "Click Turbine in the Build tab"
               : stage == 2 ? "Click Refinery and place it near the crystals"
               : stage == 4 ? "Click Garrison in the Build tab"
                            : "Open Units and click Rifleman four times";
    }
    case HarborWatch:
        return stage == 0   ? "Send the engineer and escort up to the headland"
               : stage == 1 ? "Meet the gunboats with Corsairs from the shipyard"
                            : "Bring everyone back to the quay";
    case CinderPass:
        return stage ? "Move on to the other antenna. Leave a guard at the clinic"
                     : "Tanks in front, Long fuses behind. Take one road first";
    case DeadAir:
        return stage ? "Train Gliders at the Shaper and hold the rise"
                     : "Take the north trail. Right-click the lab with an Artificer";
    case CommonFrequency:
        return offline(g, 1)   ? "Send everything at the east battery"
               : offline(g, 2) ? "Send everything at the west battery"
                               : "Send armor west and aircraft east. Guard the station";
    default:
        return stage         ? "Capture the control house with an engineer, or destroy it"
               : offline(g, 1) ? "Ships can shell the shore generator"
                               : "Cross the causeway with armor. Screen it with ships";
    }
}

inline std::string Campaign::outcome(const World &g) const {
    if (!active())
        return {};
    if (result < 0)
        return hint(g);
    if (!result) {
        constexpr const char *won[] = {"The relay is yours, and Salt Bay is quiet",
                                       "Salt Bay's people have a safe camp",
                                       "The ferries are in and the guns are quiet",
                                       "The clinic is safe and both antennas are dead",
                                       "Sen has the archive",
                                       "Both batteries are down",
                                       "The channel is open"};
        return won[chapter];
    }
    if (g.eliminated(0))
        return "Your headquarters was destroyed";
    switch (chapter) {
    case LowWater: return "The landing party was lost";
    case HarborWatch: return !friendly(g, sites[0]) ? "The refinery was lost" : "Both ferries were lost";
    case CinderPass: return "The clinic was lost";
    case DeadAir:
        return !friendly(g, sites[1]) ? "The forward academy was lost"
               : g.find(sites[0])     ? "The lab was retaken"
                                      : "The lab was destroyed";
    case CommonFrequency: return friendly(g, sites[0]) ? "The batteries opened fire" : "The ferry station was lost";
    default: return "The fleet was lost";
    }
}
