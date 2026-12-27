// Crosswind Basin. Keep the central lanes clear, put an identical seam
// behind each start, and place the richest fields between the two banks.
// The seed affects cover, never the size of a starting deposit.
Map Map::arena(int seats, int seed) {
    if (seats < 2 || seats > MaxPlayers)
        throw std::invalid_argument("Crosswind requires 2 to 8 players");
    Map m;
    m.count = seats;
    auto random = [state = uint32_t(seed)]() mutable {
        state = state * 1664525u + 1013904223u;
        return state >> 16;
    };
    for (int i = 0; i < seats; ++i) {
        bool lower = i >= seats / 2;
        int row = lower ? seats - seats / 2 : seats / 2;
        int j = lower ? i - seats / 2 : i;
        int x = row == 1 ? 31 : 8 + (47 * j + (row - 1) / 2) / (row - 1);
        m.home[i] = seats == 2 ? cell(i ? 53 : 10, 20) : cell(lower ? 63 - x : x, lower ? 34 : 9);
    }
    for (int i = 0; i < Cells; ++i) {
        int x = std::min(cx(i), Width - cx(i) - 1), y = std::min(cy(i), Height - cy(i) - 1);
        int shore = ((x + 3) / 5) % 2 + 3;
        m.tile[i] = x < 2 || y < shore ? Water : x == 2 || y == shore ? Sand : Grass;
        if ((x == 15 || x == 24 || y == 15 || y == 21) && m.tile[i] == Grass)
            m.tile[i] = Road;
    }
    for (int j = 0; j < 8; ++j) {
        int x = 4 + random() % 26, y = 6 + random() % 15, cover = j % 3 ? Forest : Rock;
        for (int a : {x, 63 - x})
            for (int b : {y, 43 - y})
                disk(cell(a, b), 1, [&](int c) {
                    if (m.tile[c] == Grass && cy(c) != 17 && cy(c) != 26)
                        m.tile[c] = cover;
                });
    }
    // In a duel the drop zones occupy the outer midfield deposits.
    // Split these reserves along the two flanks, with equal return routes.
    for (int x : {9, 23, 40, 54}) {
        bool flank = seats == 2 && (x == 9 || x == 54);
        for (int y : {flank ? 11 : 21, flank ? 30 : 22})
            disk(cell(x, y), 2, [&](int c) { m.tile[c] = Ore; });
    }
    // Clear the whole refinery footprint and access road in duels.
    // Otherwise a stray tree can force the depot across the seam.
    for (int i = 0; i < seats; ++i) {
        int h = m.home[i];
        for (int y = seats == 2 ? -6 : -4; y <= 5; ++y)
            for (int x = seats == 2 ? -8 : -6; x <= 6; ++x) {
                int c = m.offset(h, x, y);
                if (m.tile[c] != Road && m.tile[c] != Water && (seats != 2 || m.tile[c] != Ore))
                    m.tile[c] = Grass;
            }
        disk(m.offset(h, -3, -4), 1, [&](int c) { m.tile[c] = Ore; });
    }
    // Mark both sides of the main ore crossing with a windbreak.
    // Keep the centre road and its parallel lane open for haulers.
    if (seats == 2)
        for (int x : {21, 42})
            for (int y : {20, 23})
                if (int c = cell(x, y); valid(c) && m.tile[c] == Grass)
                    m.tile[c] = Forest;
    // Keep a screen along the inside of each flank mine. Both
    // banks retain a clear road behind it for their starting refinery.
    if (seats == 2)
        for (int x : {10, 53})
            for (int y : {13, 30})
                disk(cell(x, y), 1, [&](int c) {
                    if (m.tile[c] == Grass)
                        m.tile[c] = Forest;
                });
    for (int c = 0; c < Cells; ++c)
        m.amount[c] = m.tile[c] == Ore ? 3600 : 0;
    return m;
}

bool Map::playable() const {
    if (unsigned(region) >= RegionCount || unsigned(mission) > MissionLimit || count < 2 || count > MaxPlayers || unsigned(landing) > 1 ||
        placements.size() > 256)
        return false;
    if (!environment.valid() || ((beta || environment.tactical) && !advanced))
        return false;
    bool opposition = false;
    for (int s = 0; s < count; ++s) {
        if (unsigned(crews[s]) >= FactionCount || unsigned(teams[s]) >= MaxPlayers || bots[s] < -1 ||
            bots[s] > Beginner || unsigned(personalities[s]) > 3 || !valid(home[s]))
            return false;
        opposition |= teams[s] != teams[0];
        for (int t = 0; t < s; ++t)
            if (dist2(home[s], home[t]) < (count == 2 ? 400 : 196))
                return false;
        for (int x = -5; x <= 5; x++)
            for (int y = -2; y <= 4; y++) {
                int k = offset(home[s], x, y);
                if (!valid(k) || !dry(tile[k]) || tile[k] == Ore)
                    return false;
            }
    }
    if (!opposition)
        return false;
    for (auto &[i, object] : placements)
        if (!canPlace(i, object))
            return false;
    for (int t : tile)
        if (t < 0 || t >= TileCount)
            return false;
    std::array<bool, Cells> seen{};
    std::deque<int> q;
    q.push_back(home[0]);
    seen[home[0]] = true;
    bool ore[MaxPlayers] = {};
    while (!q.empty()) {
        int c = q.front();
        q.pop_front();
        if (tile[c] == Ore)
            for (int s = 0; s < count; ++s)
                if (dist2(c, home[s]) <= 144)
                    ore[s] = true;
        disk(c, 1, [&](int n) {
            if (!seen[n] && dry(tile[n])) {
                seen[n] = true;
                q.push_back(n);
            }
        });
    }
    for (int s = 0; s < count; ++s)
        if (!seen[home[s]] || !ore[s])
            return false;
    return true;
}
std::string Map::encode() const {
    if (unsigned(region) >= RegionCount)
        throw std::invalid_argument("Unknown region");
    if (count < 2 || count > MaxPlayers)
        throw std::invalid_argument("Invalid seat count");
    if (!environment.valid() || ((beta || environment.tactical) && !advanced))
        throw std::invalid_argument("Invalid weather or rules");
    std::ostringstream out;
    const bool climate = environment != Environment{};
    out << (mission ? "TIDE8 " : region ? "TIDE7 " : beta ? "TIDE6 " : climate ? "TIDE5 " : advanced ? "TIDE4 " : "TIDE3 ") << count << ' '
        << landing;
    if (mission)
        out << ' ' << mission;
    if (region || mission)
        out << ' ' << region << ' ' << beta;
    if (region || mission || beta || climate)
        out << ' ' << advanced << ' ' << environment.startHour << ' ' << environment.cycleMinutes
            << ' ' << environment.pattern << ' ' << environment.intensity << ' ' << environment.tactical;
    else if (advanced)
        out << " 1";
    for (int i = 0; i < count; i++)
        out << ' ' << home[i] << ' ' << crews[i] << ' ' << teams[i] << ' ' << bots[i] << ' '
            << personalities[i];
    out << ' ' << placements.size();
    for (auto &[i, p] : placements)
        out << ' ' << i << ' ' << p.slot << ' ' << p.side;
    out << '\n';
    for (int c = 0; c < Cells; c++) {
        out << char('0' + tile[c]);
        if (cx(c) == Width - 1)
            out << '\n';
    }
    return out.str();
}
bool Map::decode(const std::string &str) {
    std::istringstream in(str);
    std::string magic;
    Map m;
    if (!(in >> magic))
        return false;
    if (magic == "TIDE3" || magic == "TIDE4" || magic == "TIDE5" || magic == "TIDE6" || magic == "TIDE7" ||
        magic == "TIDE8") {
        if (!(in >> m.count >> m.landing) || m.count < 2 || m.count > MaxPlayers)
            return false;
        m.beta = magic == "TIDE6";
        if (magic == "TIDE8" && (!(in >> m.mission) || m.mission < 1 || m.mission > MissionLimit))
            return false;
        const bool story = m.mission != 0;
        if ((story || magic == "TIDE7") &&
            (!(in >> m.region >> m.beta) || m.region < (story ? 0 : 1) || m.region >= RegionCount))
            return false;
        if (story || m.region || m.beta || magic == "TIDE5") {
            auto &e = m.environment;
            if (!(in >> m.advanced >> e.startHour >> e.cycleMinutes >> e.pattern >> e.intensity >>
                  e.tactical) || !e.valid() || ((m.beta || e.tactical) && !m.advanced))
                return false;
        } else if (magic == "TIDE4") {
            int rules;
            if (!(in >> rules) || rules != 1)
                return false;
            m.advanced = true;
        }
        for (int i = 0; i < m.count; i++)
            if (!(in >> m.home[i] >> m.crews[i] >> m.teams[i] >> m.bots[i] >> m.personalities[i]))
                return false;
    } else {
        if ((magic != "TIDE1" && magic != "TIDE2") || !(in >> m.home[0] >> m.home[1]))
            return false;
        if (magic == "TIDE2" && !(in >> m.crews[0] >> m.crews[1] >> m.landing))
            return false;
    }
    if (magic != "TIDE1") {
        int n;
        if (!(in >> n) || n < 0 || n > 256)
            return false;
        for (int i = 0; i < n; i++) {
            int c;
            Placement p;
            if (!(in >> c >> p.slot >> p.side) || !m.placements.emplace(c, p).second)
                return false;
        }
    }
    for (int i = 0; i < Cells; i++) {
        char v;
        if (!(in >> v) || v < '0' || v >= '0' + TileCount)
            return false;
        m.tile[i] = v - '0';
        m.amount[i] = m.tile[i] == Ore ? 3600 : 0;
    }
    if (in >> magic || !m.playable())
        return false;
    *this = m;
    return true;
}
