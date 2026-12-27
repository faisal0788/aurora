// Six hand-laid skirmishes. Fold only the coordinates that define routes,
// ore and cover so every start sees the same distances to those resources.
Map Map::regional(int id) {
    if (id <= StandardMap || id >= RegionCount)
        throw std::invalid_argument("Unknown region");
    Map m;
    m.region = id;
    m.count = regions[id].seats;
    const bool duel = m.count == 2;
    m.home[0] = cell(9, duel ? 20 : 9);
    m.home[1] = cell(54, duel ? 20 : 9);
    if (!duel) {
        m.home[2] = cell(54, 34);
        m.home[3] = cell(9, 34);
    }
    for (int c = 0; c < Cells; ++c) {
        int x = std::min(cx(c), 63 - cx(c)), y = std::min(cy(c), 43 - cy(c));
        auto d = [&](int a, int b) { return sq(x - a) + sq(y - b); };
        int noise = (x * 59 + y * 31 + x * y * 13 + id * 41) % 97;
        int &t = m.tile[c];
        switch (id) {
        case Calder: {
            // Quays, a working port and three parallel east-west crossings.
            int bank = 29 - std::max(0, 8 - y) / 2;
            if (x >= bank || y < 2 || (x < 4 && y < 10))
                t = Water;
            else if (x == bank - 1 || y == 2)
                t = Sand;
            else if ((d(13, 9) < 12 || d(5, 7) < 10 || (x < 3 && y > 10)) && noise < 64)
                t = Forest;
            if ((y == 9 && x >= 6) || (y == 21 && x >= 2) ||
                (y == 15 && x >= 11 && x <= 27) ||
                ((x == 16 || x == 22 || x == 27) && y >= 6) || (x == 6 && y >= 9))
                t = Road;
            break;
        }
        case Ibis: {
            // Four bays. Curving tidal inlets leave a small inland island.
            int channel = std::min({x - 1, y - 1, 29 - x - (y / 4) % 3, 19 - y - (x / 5) % 2});
            if (d(31, 21) < 33)
                channel = 32 - d(31, 21) < 10 ? 0 : 3;
            if (d(22, 1) < 17 || d(1, 17) < 19)
                channel = -1;
            if (channel < 0)
                t = Water;
            else if (channel <= 1 || noise < 7)
                t = Sand;
            else if ((d(21, 13) < 19 || d(20, 6) < 10 || channel == 2) && noise < 62)
                t = Forest;
            if ((x == 9 && y >= 13) || (x == 24 && y >= 7) || (y == 8 && x >= 14) ||
                (y == 16 && x >= 9))
                t = Road;
            break;
        }
        case Cedar: {
            int ridge = 27 + (y / 3) % 4;
            if (y < 2 || d(3, 1) < 29 || d(18, 1) < 21)
                t = Water;
            else if (x >= ridge && (y < 8 || (y > 12 && y < 20)))
                t = Rock;
            else if ((x <= 3 || y < 6 || d(20, 15) < 16 || d(11, 8) <= 9 ||
                      (x > 23 && (y < 8 || (y >= 14 && y < 19)))) && noise < 57)
                t = Forest;
            if ((y == 10 && x >= 19) || (y == 21 && x >= 3) ||
                (y >= 10 && (x == 19 - (y - 10) / 3 || x == 19 - (y - 9) / 3)))
                t = Road;
            break;
        }
        case Saltwind: {
            int lake = std::min(d(31, 21) - 31, d(7, 21) - 11);
            t = Sand;
            if (lake < 0)
                t = Water;
            else if (lake < 30)
                t = lake < 18 && noise < 43 ? Forest : Grass;
            else if (d(23, 4) < 13 || d(17, 16) < 8 || (x < 2 && noise < 60))
                t = Rock;
            if ((y == 10 && x >= 13) || (x == 21 && y >= 10) || (x == 3 && y > 9) ||
                (y == 18 && x >= 13 && x <= 21))
                t = Road;
            break;
        }
        case Frostline: {
            int ice = 17 - y - (31 - x) * 2 / 3 + (x / 3) % 2;
            if (ice > 0 || y < 2)
                t = Water;
            else if (ice == 0 || y == 2)
                t = Sand;
            else if (d(20, 17) < 10 || d(3, 10) < 13)
                t = Rock;
            else if ((d(9, 8) < 24 || d(25, 17) < 13 || x <= 2 || ice <= 2) && noise < 62)
                t = Forest;
            if ((y == 20 && x >= 5) || (y == 13 && x >= 8 && x <= 18) ||
                (x == 16 && y >= 13))
                t = Road;
            break;
        }
        case Orchard: {
            int lake = sq(31 - x) + 2 * sq(21 - y) + noise / 18;
            if (lake < 86 || x < 2 || (x < 4 && y >= 19))
                t = Water;
            else if (lake < 105 || x == 2)
                t = Sand;
            else if (((x == 18 && y % 3) || (y == 3 && x > 15) || d(9, 18) < 7 ||
                      (x >= 25 && y == 11)) && noise < 86)
                t = Forest;
            if ((y == 8 && x >= 13) || (x == 15 && y >= 5) || (x == 5 && y >= 10) ||
                (y == 15 && x >= 5 && x <= 21))
                t = Road;
            break;
        }
        }
    }
    for (int s = 0; s < m.count; ++s) {
        int h = m.home[s];
        for (int u = -6; u <= 6; ++u)
            for (int v = -5; v <= 5; ++v) {
                int &t = m.tile[m.offset(h, u, v)];
                if (t != Road)
                    t = id == Saltwind ? Sand : Grass;
            }
        disk(m.offset(h, -3, -4), 1, [&](int c) { m.tile[c] = Ore; });
    }
    // Richer seams are contested, away from each starting refinery.
    const int seamX = id == Ibis ? 21 : id == Orchard ? 23 : 18;
    const int seamY = id == Frostline || id == Orchard ? 11 : id == Saltwind ? 6 : id == Ibis ? 10 : 7;
    for (int a : {seamX, 63 - seamX})
        for (int b : {seamY, 43 - seamY})
            disk(cell(a, b), 2, [&](int c) {
                if (m.tile[c] != Road && m.tile[c] != Water)
                    m.tile[c] = Ore;
            });
    if (duel)
        for (int x : {22, 41})
            disk(cell(x, 23), 1, [&](int c) {
                if (m.tile[c] != Road)
                    m.tile[c] = Ore;
            });
    for (int c = 0; c < Cells; ++c)
        m.amount[c] = m.tile[c] == Ore ? 3600 : 0;

    auto district = [&](int x, int y, int first, int variants) {
        for (int a : {x, 63 - x})
            for (int b : {y, 43 - y}) {
                int c = cell(a, b);
                unsigned pattern = unsigned(c) * 2654435761u;
                Placement p{first + int((pattern >> 17) % variants), 0};
                if (m.tile[c] != Road && m.canPlace(c, p))
                    m.placements.emplace(c, p);
            }
    };
    switch (id) {
    case Calder:
        for (int x : {18, 20, 24, 26})
            for (int y : {7, 11, 13, 17, 19})
                if (x == 24 && (y == 11 || y == 19))
                    district(x, y, 525, 4);
                else if (x == 26 && y == 17)
                    district(x, y, 524, 1);
                else
                    district(x, y, x <= 20 ? 442 : 673, x <= 20 ? 10 : 6);
        district(12, 13, 685, 7);
        district(8, 11, 439, 1);
        break;
    case Ibis:
        for (int x : {16, 18, 26})
            district(x, 10, 679, 1);
        district(16, 14, 685, 7);
        break;
    case Cedar:
        district(15, 13, 685, 4);
        district(23, 9, 680, 4);
        district(14, 9, 700, 1);
        break;
    case Saltwind:
        for (int x : {17, 19, 23, 25, 27})
            for (int y : {9, 12, 14})
                district(x, y, 511, 10);
        break;
    case Frostline:
        district(14, 11, 685, 4);
        district(12, 11, 685, 4);
        district(18, 19, 685, 4);
        district(22, 19, 685, 4);
        break;
    case Orchard:
        district(17, 13, 700, 1);
        district(19, 13, 680, 5);
        district(20, 6, 685, 7);
        district(13, 17, 680, 5);
        break;
    }
    return m;
}

const char *Local::label() const {
    switch (slot) {
    case 222: return "Cattle";
    case 223: return "Alligator";
    case 243: return "Polar bear";
    case 254: return "Camel";
    case 119: return "Bus";
    case 142: case 143: return "Taxi";
    case 126: case 127: case 138: return "Truck";
    default: return tree() ? "Tree" : vehicle() ? "Car" : "Civilian building";
    }
}
void World::seedLocals() {
    auto add = [&](int c, int slot, int dx = 0, int dy = 0) {
        Local a{slot, 0, wx(c), wy(c), wx(c), wy(c), dx, dy};
        a.hp = a.maxHP();
        locals.push_back(a);
    };
    constexpr int cars[] = {119, 142, 132, 140, 138, 143, 141, 126};
    constexpr int herds[] = {0, 0, 223, 222, 254, 243, 222};
    // Distribute vehicles along uninterrupted streets. Never consume AI randomness.
    auto street = [&](int c) { return valid(c) && map.tile[c] == Road && !walls[c] && !bridges[c]; };
    for (int axis : {0, 1}) {
        int dx = 1 - axis, dy = axis;
        for (int c = 0; c < Cells; ++c) {
            if (!street(c) || street(cell(cx(c) - dx, cy(c) - dy)))
                continue;
            int len = 1;
            while (street(cell(cx(c) + dx * len, cy(c) + dy * len)))
                ++len;
            for (int i = 4; i + 3 < len; i += map.region == Calder ? 12 : 20) {
                int p = cell(cx(c) + i * dx, cy(c) + i * dy);
                if (busy[p] || std::any_of(locals.begin(), locals.end(),
                                         [&](const Local &other) { return dist2(p, other.pos()) < 4; }))
                    continue;
                int s = (cx(p) + cy(p) + axis) % 2 ? 1 : -1;
                int slot = cars[(locals.size() + map.region) % std::size(cars)];
                if (map.region != Calder)
                    slot = locals.size() % 2 ? 138 : 141;
                add(p, slot, s * dx, s * dy);
                if (streets) {
                    int heading = dx ? (s > 0 ? 0 : 2) : s > 0 ? 1 : 3;
                    auto &a = locals.back();
                    streets::enter(a, p, heading, heading);
                    a.part = streets::Span / 2;
                    streets::settle(a);
                    a.oldX = a.x;
                    a.oldY = a.y;
                }
            }
        }
    }
    if (int species = herds[map.region]) {
        for (int x : {12, 51})
            for (int y : {14, 29}) {
                int n = 0;
                for (int j = 0; j < 99 && n < (species == 243 ? 2 : 4); ++j) {
                    int c = cell(x + (j * 7 + 9) % 11 - 5, y + (j * 5 + 3) % 9 - 4);
                    if (walls[c] || busy[c] || (map.tile[c] != Grass && map.tile[c] != Sand))
                        continue;
                    bool open = true;
                    for (int i = 0; i < map.count; ++i)
                        open &= dist2(c, map.home[i]) >= 36;
                    if (!open)
                        continue;
                    add(c, species, n % 2 ? 1 : -1, 0);
                    locals.back().rest = (j * 17 + c) % 63;
                    ++n;
                }
            }
    }
    mobileLocals = int(locals.size());
    for (auto &[c, p] : map.placements)
        if (p.slot >= 400 && fieldRole(p.slot) < 0)
            add(c, p.slot);
    for (int c = 0; c < Cells; ++c)
        if (map.tile[c] == Forest)
            add(c, map.treeSlot(c));
}
void World::moveLocals() {
    // Yield to military traffic. Civilians never reserve a pathfinding cell.
    if (streets)
        moveTraffic();
    std::array<bool, Cells> occupied{};
    for (int i = 0; i < mobileLocals; ++i)
        if (locals[i].hp)
            occupied[locals[i].pos()] = true;
    for (int i = 0; i < mobileLocals; ++i) {
        auto &a = locals[i];
        if (!a.hp || (streets && a.vehicle()))
            continue;
        a.oldX = a.x;
        a.oldY = a.y;
        int c = a.pos();
        auto open = [&](int p) {
            if (!valid(p) || walls[p] || busy[p] || occupied[p] || bridges[p])
                return false;
            return a.vehicle() ? map.tile[p] == Road : map.tile[p] == Grass || map.tile[p] == Sand;
        };
        // A new foundation has priority. Move a displaced local to the nearest
        // free edge instead of leaving it trapped inside the building.
        if (walls[c]) {
            int escape = -1;
            disk(c, 4, [&](int p) {
                if (open(p) && (escape < 0 || dist2(p, c) < dist2(escape, c)))
                    escape = p;
            });
            if (escape < 0)
                continue;
            occupied[c] = false;
            occupied[escape] = true;
            a.x = a.oldX = wx(escape);
            a.y = a.oldY = wy(escape);
            a.leg = 0;
            continue;
        }
        if (a.rest) {
            --a.rest;
            continue;
        }
        if (!a.leg) {
            bool forward = open(cell(cx(c) + a.dx, cy(c) + a.dy));
            // Take occasional side streets. At a blocked junction prefer a turn
            // over a U-turn. Both peers choose from the same ordered exits.
            int fork = (tick + c + i * 17) % 7;
            if (!forward || (a.vehicle() && fork < 3)) {
                int sign = fork % 2 ? 1 : -1;
                for (int turn : {sign, -sign}) {
                    int dx = -a.dy * turn, dy = a.dx * turn;
                    if (open(cell(cx(c) + dx, cy(c) + dy))) {
                        a.dx = dx;
                        a.dy = dy;
                        forward = true;
                        break;
                    }
                }
            }
            if (!forward) {
                a.dx = -a.dx;
                a.dy = -a.dy;
                a.rest = 5 + i % 11;
                continue;
            }
            a.leg = U;
        }
        int step = std::min(a.leg, a.vehicle() ? 18 + i % 5 : 5 + i % 3);
        int x = a.x + step * a.dx, y = a.y + step * a.dy, p = cell(x / U, y / U);
        if (p != c && (busy[p] || occupied[p] || walls[p])) {
            a.dx = -a.dx;
            a.dy = -a.dy;
            a.leg = U - a.leg;
            continue;
        }
        occupied[c] = false;
        occupied[p] = true;
        a.x = x;
        a.y = y;
        a.leg -= step;
        if (!a.leg && a.animal()) {
            unsigned r = unsigned(tick + 13 * i + 1) * 2654435761u;
            a.rest = (r >> 16) % 60;
            a.dx = (r & 4) ? 0 : (r & 8) ? 1 : -1;
            a.dy = a.dx ? 0 : (r & 16) ? 1 : -1;
        }
    }
}
Entity *World::focusTarget(int id) {
    if (id >= 0)
        return find(id);
    if (id < -int(locals.size()))
        return nullptr;
    auto &a = locals[-id - 1];
    if (!a.hp)
        return nullptr;
    // Only used synchronously during validation, pursuit and shot creation.
    auto &e = localTarget;
    e.id = id;
    e.side = -1;
    e.kind = a.animal() ? Scout : a.vehicle() ? Tank : Gun;
    e.hp = a.hp;
    e.x = a.x;
    e.y = a.y;
    e.air = 0;
    return &e;
}
void World::hitLocals(const Shot &s, int x, int y, int radius) {
    auto hit = [&](int i) {
        auto &a = locals[i];
        bool direct = -i - 1 == s.target;
        if (!a.hp || gap(x, y, a.x, a.y) > sq(direct ? U * 3 / 2 : radius * U))
            return;
        int percent = direct || gap(x, y, a.x, a.y) <= sq(U) ? 100 : 50;
        int amount = s.kind == Array || s.kind == Pad ? s.damage * percent / 100
                                                       : hitStrength(s, *focusTarget(-i - 1), percent);
        a.hp = std::max(0, a.hp - amount);
        if (a.hp)
            return;
        if (i >= mobileLocals) {
            int p = a.pos();
            if (a.tree())
                map.tile[p] = map.region == Saltwind ? Sand : Grass;
            else
                walls[p] = 0;
            flow.clear();
        }
        effects.push_back({a.x, a.y, 0, a.tree() || a.animal() ? 4 : 1});
    };
    if (radius) {
        for (int i = 0; i < int(locals.size()); ++i)
            hit(i);
    } else if (s.target < 0 && s.target >= -int(locals.size()))
        hit(-s.target - 1);
}
