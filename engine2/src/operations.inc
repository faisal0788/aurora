// Authoritative commands and economy for Expedition matches.
bool Map::canPlace(int c, Placement object) const {
    if (!valid(c) || !design(object.slot) || unsigned(object.side) > 1)
        return false;
    int k = fieldRole(object.slot), r = k < 0 ? 0 : spec[k].radius;
    for (int h : home)
        if (std::abs(cx(h) - cx(c)) <= 5 + r && cy(c) >= cy(h) - 2 - r && cy(c) <= cy(h) + 4 + r)
            return false;
    for (int y = -r; y <= r; y++)
        for (int x = -r; x <= r; x++) {
            int i = cell(cx(c) + x, cy(c) + y);
            if (!valid(i))
                return false;
            int t = tile[i];
            if (k != Jet && (k == Boat || k == Pier ? t != Water : !dry(t) || t == Ore))
                return false;
        }
    for (auto &[i, other] : placements)
        if (i != c) {
            int role = fieldRole(other.slot), span = r + (role < 0 ? 0 : spec[role].radius);
            if (abs(cx(i) - cx(c)) <= span && abs(cy(i) - cy(c)) <= span)
                return false;
        }
    return placements.size() < 256 || placements.count(c);
}
const char *World::requirement(int side, int k) const {
    if (unsigned(k) >= KindCount || unsigned(side) > 1 || k == Hub)
        return "Unavailable";
    auto has = [&](int type) { return closest(side, type, map.home[side]) != 0; };
    if (k >= Miner && !has(spec[k].producer))
        return spec[spec[k].producer].name;
    if (!map.landing)
        return nullptr;
    if (k < Miner && !has(Hub))
        return "Deployed HQ";
    if (k == Reactor || k == Miner || k == Tech || k == Scout || k == Ranger || k == Tank || k == Boat ||
        k == Jet || k == Rig)
        return nullptr;
    if (k == Array)
        for (auto &[id, e] : units)
            if (e.side == side && e.kind == k)
                return "Limit reached";
    if (k < Miner && !has(Reactor))
        return "Turbine";
    if ((k == Mill || k == Pad || k == Pier || k == Lab) && !has(Depot))
        return "Refinery";
    if ((k == Gun || k == Mill) && !has(Camp))
        return "Garrison";
    if ((k == Lab || k == Pad) && !has(Mill))
        return "Foundry";
    if ((k == Array || k == Heavy) && !has(Lab))
        return "Lab";
    return nullptr;
}
bool World::canDeploy(const Entity &e) const {
    if (!e.ready() || e.kind != Rig)
        return false;
    int c = e.pos();
    if (cx(c) < 1 || cx(c) >= Width - 1 || cy(c) < 1 || cy(c) >= Height - 1)
        return false;
    bool ok = true;
    disk(
        c, 1,
        [&](int i) {
            if (!pass(Tank, i) || map.tile[i] == Ore)
                ok = false;
        },
        true);
    for (auto &[id, v] : units)
        if (id != e.id && (v.kind != Jet || v.air == 0) && std::abs(cx(v.pos()) - cx(c)) <= 1 &&
            std::abs(cy(v.pos()) - cy(c)) <= 1)
            ok = false;
    return ok;
}
static void morph(Entity &e, int k) {
    int hp = std::max(1, e.hp * spec[k].hp / spec[e.kind].hp);
    int id = e.id, s = e.side, c = e.pos();
    e = Entity{};
    e.id = id;
    e.side = s;
    e.kind = k;
    e.hp = hp;
    e.x = e.oldX = wx(c);
    e.y = e.oldY = wy(c);
    e.aimX = e.x + U;
    e.aimY = e.y;
}
// Cost advances by exact integer differences. The final payment always
// sums to the advertised price, including when a queue is paused or starved.
static bool pay(Side &p, int kind, int &clock, int rate) {
    int to = std::min(spec[kind].build, clock + rate);
    int due = to * spec[kind].cost / spec[kind].build - clock * spec[kind].cost / spec[kind].build;
    if (p.money < due)
        return false;
    p.money -= due;
    clock = to;
    return true;
}
void World::logistics() {
    for (int side = 0; side <= 1; side++) {
        auto &p = players[side];
        if (p.plan >= 0 && !p.held && !p.finished() && !requirement(side, p.plan) &&
            (p.powered() || tick % 3 == 0)) {
            int yards = 0;
            for (auto &[id, u] : units)
                if (u.side == side && u.kind == Hub && u.ready() && !u.disabled)
                    yards++;
            if (yards)
                pay(p, p.plan, p.progress, 1 + int(yards > 1 && tick % 3 == 0));
        }
        int generator = closest(side, Array, map.home[side]);
        if (!generator)
            p.charge = 0;
        else if (p.powered() && !find(generator)->disabled && p.charge < 60 * Hz)
            p.charge++;
    }
    for (auto &[id, e] : units) {
        if (e.disabled)
            --e.disabled;
        if (e.selling) {
            if (!--e.selling) {
                players[e.side].money += spec[e.kind].cost / 2;
                e.hp = 0;
            }
            continue;
        }
        if (e.ready() && e.repairing && !(tick % 4) && e.hp < spec[e.kind].hp && players[e.side].money >= 3) {
            players[e.side].money -= 3;
            e.hp = std::min(spec[e.kind].hp, e.hp + 9);
            if (e.hp == spec[e.kind].hp)
                e.repairing = 0;
        }
        if (e.ready() && e.rank >= 3 && tick % Hz == 0)
            e.hp = std::min(spec[e.kind].hp, e.hp + 3);
    }
    // Residual damage is deterministic and belongs to the world, not a particle emitter.
    if (tick % Hz == 0)
        for (auto &f : effects)
            if (f.type == 7)
                for (auto &[id, e] : units)
                    if (!e.building() && e.kind != Jet && gap(f.x, f.y, e.x, e.y) < sq(4 * U))
                        damage(e, 12);
}
void World::damage(Entity &v, int amount, int attacker) {
    if (v.hp <= 0)
        return;
    v.hp -= v.entrenched ? std::max(1, amount * 3 / 5) : amount;
    if (v.hp <= 0 && attacker) {
        if (auto a = find(attacker); a && a->side != v.side && !a->building())
            a->rank = std::min(3, a->rank + 1);
    }
}
void World::takeover(Entity &tech) {
    auto target = find(tech.focus);
    if (players[tech.side].count >= SideLimit || !target || !target->building() || !target->ready() ||
        target->side == tech.side || !visible(tech.side, *target)) {
        tech.focus = 0;
        tech.mode = Stop;
        return;
    }
    int distance = spec[target->kind].radius + 1;
    tech.aimX = target->x;
    tech.aimY = target->y;
    if (dist2(tech.pos(), target->pos()) > distance * distance) {
        tech.captureTicks = 0;
        travel(tech, target->pos(), distance);
        return;
    }
    if (++tech.captureTicks < Hz)
        return;
    target->side = tech.side;
    target->focus = target->starter = target->wait = target->pause = target->repairing = 0;
    target->rally = -1;
    target->queue.clear();
    // Retain the captured design. The captured building can immediately
    // produce using the new owner's supply and technology network.
    tech.hp = 0;
    effects.push_back({target->x, target->y, 0, 3});
}
