// Advanced warfare uses integer, map-space directions in the order E, SE, S, SW, W, NW, N, NE.
static constexpr int headingX[]{1, 1, 0, -1, -1, -1, 0, 1};
static constexpr int headingY[]{0, 1, 1, 1, 0, -1, -1, -1};
int facing8(int dx, int dy) {
    if (!dx && !dy)
        return -1;
    if (abs(dx) * 1000 < abs(dy) * 414)
        return dy < 0 ? 6 : 2;
    if (abs(dy) * 1000 < abs(dx) * 414)
        return dx < 0 ? 4 : 0;
    return dy > 0 ? (dx > 0 ? 1 : 3) : (dx > 0 ? 7 : 5);
}

int World::cover(int c, int viewer) const {
    if (!map.advanced || !valid(c))
        return 0;
    int best = 0;
    disk(
        c, 1,
        [&](int n) {
            if (viewer >= 0 && (!active(viewer) || !players[viewer].sight[n]))
                return;
            bool live = viewer < 0 || players[viewer].sight[n] == 2;
            if ((live && wrecks[n]) || map.tile[n] == Rock)
                best = std::max(best, 18);
            if (map.tile[n] == Forest)
                best = std::max(best, 25);
            if (auto wall = find(walls[n]); live && wall && wall->ready() && wall->stats().ability == Guard)
                best = 35;
        },
        true);
    return best;
}

int World::elevation(int c) const {
    if (!map.advanced || !valid(c) || map.tile[c] == Water || map.tile[c] == Sand)
        return 0;
    int height = 1;
    disk(
        c, 1,
        [&](int n) {
            if (map.tile[n] == Rock)
                height = 2;
        },
        true);
    return height;
}

// Bridge decks occupy a real, shallow cut beneath an existing road. Keep the
// channel clear of deposits, deployments, buildings and all starting zones.
// The original map remains in start, so playback constructs it exactly once.
void World::crossings() {
    int column = Width / 2 - 1, row = -1;
    int best = Cells;
    for (int y = 4; y < Height - 4; ++y) {
        int first = y * Width + column;
        if (map.tile[first] != Road || map.tile[first + 1] != Road || !pass(Tank, first - 1) ||
            !pass(Tank, first + 2))
            continue;
        bool clear = true;
        for (int i = 0; i < map.count; ++i)
            if (dist2(first, map.home[i]) < sq(8))
                clear = false;
        for (int j = -2; j <= 2; ++j)
            for (int i = 0; i < 2; ++i) {
                int c = (y + j) * Width + column + i;
                if (walls[c] || map.tile[c] == Ore || map.placements.count(c))
                    clear = false;
            }
        if (clear && abs(Height / 2 - y) < best) {
            row = y;
            best = abs(Height / 2 - y);
        }
    }
    if (row < 0)
        return;
    for (int j = -2; j <= 2; ++j)
        for (int i = 0; i < 2; ++i) {
            int c = (row + j) * Width + column + i;
            map.tile[c] = Water;
            if (!j)
                bridges[c] = BridgeHP;
        }
}

// The assignment and the current leg are independent. An interceptor can
// break off, rearm and return to the same patrol without a new player order.
static void dismiss(Entity &e) {
    e.escort = 0;
    e.station = e.anchor = e.facing = -1;
    e.duty = Stop;
    e.dock = e.unloadTicks = 0;
}
bool World::assignment(Entity &e, Order o) {
    if (o.verb == SetStance) {
        e.stance = o.arg;
        if (o.arg == HoldFire && e.mode != Attack && e.mode != Board && e.mode != Capture)
            e.focus = 0;
        return true;
    }
    if (e.building())
        return false;
    if (o.verb == Veteran) {
        if (e.veteranCooldown || !e.rank || !e.stats().damage)
            return false;
        e.veteranTicks = (3 + e.rank) * Hz;
        e.veteranCooldown = 35 * Hz;
        e.suppression = e.slow = 0;
        e.shield = std::max(e.shield, 2 * Hz);
        return true;
    }
    int c = o.at, target = 0;
    switch (o.verb) {
    case Escort:
    case Occupy: {
        auto *v = find(o.arg);
        if (!v || !v->ready() || !allied(v->side, e.side))
            return false;
        if (o.verb == Occupy &&
            (!e.stats().infantry() || !e.stats().damage || v->side != e.side || !v->building() ||
             !v->stats().radius || passengers(v->id) >= 4 || v->kind == Pier))
            return false;
        if (o.verb == Escort && v->building())
            return false;
        c = v->pos();
        target = v->id;
        if (distances(e.kind, c, 2)[e.pos()] == 32000)
            return false;
        break;
    }
    case Intercept:
        if (!e.ammoCapacity() || !(e.stats().targets & Wing))
            return false;
        break;
    case BeachAssault:
        if (e.kind != Boat || !passengers(e.id) || !pass(Scout, c) || distances(Boat, c, 1)[e.pos()] == 32000)
            return false;
        break;
    case Demolish:
        if (!e.stats().damage || e.kind == Jet || players[e.side].sight[c] != 2 ||
            !(bridges[c] > 0 || wrecks[c]) || distances(e.kind, c, e.reach())[e.pos()] == 32000)
            return false;
        break;
    case GuardArea:
    case Patrol:
        if (!pass(e.kind, c) || distances(e.kind, c, 0)[e.pos()] == 32000)
            return false;
        break;
    default:
        return false;
    }
    dismiss(e);
    e.waypoints.clear();
    beginLeg(e, {Sweep, e.id, c});
    e.moveFailed = -1;
    e.duty = o.verb;
    e.station = c;
    e.anchor = e.pos();
    e.escort = target;
    return true;
}

// Air combat is counted in attack passes, not individual rockets in a volley.
// The hangar needs power and a clear landing cell. A destroyed strip or an
// occupied approach triggers another attempt instead of silently refilling.
bool World::sortie(Entity &e) {
    if (!e.ammoCapacity() || e.ammo == e.ammoCapacity() || (e.ammo && (e.air || e.mode != Stop)))
        return false;
    Entity *strip = nullptr;
    int range = Cells * 4;
    for (auto &[id, pad] : units)
        if (pad.kind == Pad && pad.side == e.side && pad.ready() && !pad.disabled) {
            int d = dist2(e.pos(), pad.pos());
            if (d < range) {
                strip = &pad;
                range = d;
            }
        }
    if (!e.air && range <= 16) {
        e.mode = Stop;
        e.moveTo = e.orbit = -1;
        e.strip = e.focus = e.extend = 0;
        if (!e.resupply)
            e.resupply = Hz + 5 * (e.ammoCapacity() - e.ammo);
        if (!e.disabled && players[e.side].powered() && !--e.resupply) {
            e.ammo = e.ammoCapacity();
            e.shooting = 0;
        }
        return true;
    }
    e.resupply = 0;
    if (e.ammo)
        return false;
    e.focus = 0;
    if (e.fixedWing()) {
        if (e.mode == ReturnToBase) {
            auto *reserved = find(e.strip);
            if (reserved && reserved->ready() && !reserved->disabled && reserved->side == e.side)
                return false;
        }
        // No usable approach yet. Hold a circuit and recheck after one second.
        if (e.mode != Stop || (e.id + tick) % Hz == 0) {
            e.mode = Stop;
            e.moveTo = -1;
            e.strip = 0;
            e.orbit = e.pos();
            if (strip && (e.moveTo = parking(e, *strip)) >= 0) {
                e.strip = strip->id;
                e.mode = ReturnToBase;
            }
        }
    } else if (range <= 16 && pass(Tank, e.pos()) && (!busy[e.pos()] || busy[e.pos()] == e.id)) {
        e.mode = Stop;
        e.moveTo = -1;
    } else {
        if (!strip || e.mode != Move || !valid(e.moveTo) || dist2(e.moveTo, strip->pos()) > 16 ||
            busy[e.moveTo])
            e.moveTo = strip ? parking(e, *strip) : -1;
        e.mode = valid(e.moveTo) ? Move : Stop;
    }
    return false;
}

bool World::targetInSector(const Entity &e, const Entity &v) const {
    if (!map.advanced || e.mode == Attack)
        return true;
    if (e.stance == HoldFire || (e.ammoCapacity() && !e.ammo))
        return false;
    if (e.duty == Intercept && (v.kind != Jet || !v.air))
        return false;
    if (e.duty == GuardArea || e.duty == Escort || e.duty == Intercept)
        return dist2(v.pos(), e.station) <= sq(e.reach() + (e.duty == Intercept ? 6 : 3));
    return true;
}

static void finishDuty(Entity &e) {
    dismiss(e);
    beginLeg(e, {Stop, e.id});
}

// Advance an assigned mission before normal firing and navigation. Only
// dedicated tasks take over the tick. Guards and patrols retain auto-fire.
bool World::serviceDuty(Entity &e) {
    if (e.disabled || e.duty == Stop || (e.ammoCapacity() && !e.ammo))
        return false;
    switch (e.duty) {
    case Occupy: {
        auto *site = find(e.escort);
        if (!site || !site->ready() || site->side != e.side || !site->building() ||
            passengers(site->id) >= 4) {
            finishDuty(e);
            return false;
        }
        if (dist2(e.pos(), site->pos()) > 4) {
            travel(e, site->pos(), 2);
            if (e.moveTo < 0 && dist2(e.pos(), site->pos()) > 4)
                finishDuty(e);
        } else {
            busy[e.pos()] = 0;
            finishDuty(e);
            e.carrier = e.occupation = site->id;
            e.x = e.oldX = site->x;
            e.y = e.oldY = site->y;
        }
        return true;
    }
    case BeachAssault:
        if (!passengers(e.id))
            finishDuty(e);
        else if (dist2(e.pos(), e.station) <= 1) {
            // Deploy in one wave and immediately secure the beachhead.
            if (unload(e) && !passengers(e.id))
                finishDuty(e);
        } else {
            travel(e, e.station, 1);
            if (e.moveTo < 0 && dist2(e.pos(), e.station) > 1)
                finishDuty(e);
        }
        return true;
    case Demolish: {
        int c = e.station;
        if (!wrecks[c] && bridges[c] <= 0) {
            finishDuty(e);
            return false;
        }
        if (e.shooting)
            --e.shooting;
        int range = std::min(e.reach(), e.stats().sight);
        if (dist2(e.pos(), c) > sq(range)) {
            travel(e, c, range);
            if (e.moveTo < 0 && dist2(e.pos(), c) > sq(range))
                finishDuty(e);
        } else if (!e.shooting && players[e.side].sight[c] == 2) {
            e.aimX = wx(c);
            e.aimY = wy(c);
            int t = 4 + (abs(e.x - e.aimX) + abs(e.y - e.aimY)) / 400;
            shots.push_back({e.x, e.y, e.aimX, e.aimY, t, t, e.stats().damage, e.side, 0, e.kind, e.id,
                             e.skin, 0, 0, e.dx, e.dy});
            e.shooting = std::max(2, e.stats().delay - 2 * e.rank);
            e.hidden = 0;
            if (e.stats().ability == Quake)
                e.hp = 0;
        }
        return true;
    }
    case Escort: {
        auto *leader = find(e.escort);
        if (!leader || !leader->ready() || !allied(leader->side, e.side)) {
            finishDuty(e);
            return false;
        }
        e.station = leader->pos();
        if (!e.fixedWing()) {
            if (dist2(e.pos(), e.station) > 4 && !e.focus) {
                e.moveTo = e.station;
                travel(e, e.station, 2);
                if (e.shooting)
                    --e.shooting;
                if ((tick + e.id) % 5 == 0)
                    e.focus = query(e);
                return true;
            }
            e.moveTo = -1;
            e.mode = Stop;
            return false;
        }
        break;
    }
    case Patrol:
        if (!valid(e.moveTo)) {
            int target = dist2(e.pos(), e.station) < dist2(e.pos(), e.anchor) ? e.anchor : e.station;
            beginLeg(e, {Sweep, e.id, target});
        }
        return false;
    default:
        break;
    }
    if (e.fixedWing()) {
        if (e.mode == ReturnToBase || !e.air || !valid(e.orbit) || dist2(e.orbit, e.station) > 4)
            beginLeg(e, {Sweep, e.id, e.station});
    } else if (e.pos() != e.station && e.moveTo < 0 && !e.focus && (tick + e.id) % 5 == 0)
        beginLeg(e, {Sweep, e.id, e.station});
    return false;
}

void World::defendBuilding(Entity &e) {
    auto *host = find(e.occupation);
    if (!host || host->side != e.side || host->disabled || !host->ready() || e.disabled ||
        e.stance == HoldFire || host->stance == HoldFire)
        return;
    if (e.shooting)
        --e.shooting;
    if (!e.shooting && (e.id + tick) % 4 == 0) {
        // The occupant remains hidden inside the structure. Its firing
        // position is the host, never the cell where it boarded.
        e.carrier = 0;
        if (auto *v = find(query(e)))
            strike(e, *v);
        e.carrier = e.occupation;
    }
}

void World::terrainHit(int c, int amount) {
    if (!valid(c) || amount <= 0)
        return;
    if (wrecks[c]) {
        wrecks[c] = std::max(0, wrecks[c] - amount * 3);
        if (!wrecks[c])
            flow.clear();
    }
    if (bridges[c] <= 0 || (bridges[c] -= amount) > 0)
        return;
    bridges[c] = -1;
    wrecks[c] = 0;
    flow.clear();
    for (auto &[id, unit] : units)
        if (!unit.carrier && !(unit.kind == Jet && unit.air) && unit.pos() == c)
            unit.hp = 0;
    effects.push_back({wx(c), wy(c), 0, 1});
}

// Impact uses the original launch point even if the shooter moved or died.
// Compare front / side / rear with integer dot and cross products so peers
// agree on the exact 45 degree boundary without an angular float conversion.
int World::adjustedHit(const Shot &s, Entity &v, int hit) {
    if (!map.advanced || hit <= 0)
        return hit;
    int multiplier = 100;
    if (!s.launchAir && v.kind != Jet && !v.building()) {
        if (v.kind == Tank || v.kind == Heavy || v.kind == Rig || v.kind == Miner || v.kind == Boat) {
            int x = s.x - v.x, y = s.y - v.y;
            int dot = x * v.dx + y * v.dy;
            int cross = abs(x * v.dy - y * v.dx);
            if (dot > cross)
                multiplier = 75;
            else if (-dot > cross)
                multiplier = 145;
            else if (x || y)
                multiplier = 112;
        }
        int height = elevation(cell(s.x / U, s.y / U)) - elevation(v.pos());
        multiplier += 9 * std::clamp(height, -1, 1);
    }
    if (v.stats().infantry()) {
        int protection = cover(v.pos());
        multiplier = multiplier * (100 - protection) / 100;
        if (!v.veteranTicks) {
            int pressure = spec[s.sourceSlot].ability == Suppress ? 46 : 14;
            v.suppression = std::min(4 * Hz, v.suppression + pressure * (100 - protection) / 100);
        }
    }
    return std::max(1, (hit * multiplier + 50) / 100);
}
