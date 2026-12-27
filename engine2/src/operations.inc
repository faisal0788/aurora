// Authoritative commands and economy for Expedition matches.
bool Map::canPlace(int c, Placement object) const {
    if (!valid(c) || !design(object.slot) || object.side < 0 || object.side >= count)
        return false;
    int k = fieldRole(object.slot), r = k < 0 ? 0 : spec[object.slot].radius;
    for (int n = 0; n < count; ++n) {
        int h = home[n];
        int dy = (cy(c) - cy(h)) * (count > 2 && cy(h) >= Height / 2 ? -1 : 1);
        if (std::abs(cx(h) - cx(c)) <= 5 + r && dy >= -2 - r && dy <= 4 + r)
            return false;
    }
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
            int role = fieldRole(other.slot), span = r + (role < 0 ? 0 : spec[other.slot].radius);
            if (abs(cx(i) - cx(c)) <= span && abs(cy(i) - cy(c)) <= span)
                return false;
        }
    return placements.size() < 256 || placements.count(c);
}
const char *World::requirement(int side, int key) const {
    if (eliminated(side))
        return "Unavailable";
    const auto &p = players[side];
    const auto &d = p.item(key);
    int k = d.role;
    if (!d.slot || k == Hub || d.faction != p.faction)
        return "Unavailable";
    auto missing = [&](int required) -> const char * {
        if (required < 0)
            return nullptr;
        for (const auto &[id, u] : units)
            if (u.side == side && u.ready() &&
                (required < KindCount ? u.kind == required : u.skin == required))
                return nullptr;
        return p.item(required).name;
    };
    if (auto need = missing(d.producer))
        return need;
    if (k == Array)
        for (const auto &[id, e] : units)
            if (e.side == side && e.kind == Array)
                return "Limit reached";
    if (!map.landing)
        return nullptr;
    if (d.site() && missing(Hub))
        return "Deployed HQ";
    if (d.site() && k != Reactor)
        if (auto need = missing(Reactor))
            return need;
    if (d.requiresKey >= 0)
        return missing(d.requiresKey);
    if (k == Mill || k == Pad || k == Pier || k == Lab || k == Facility)
        if (auto need = missing(Depot))
            return need;
    if (k == Gun || k == Mill)
        if (auto need = missing(Camp))
            return need;
    if (k == Lab || k == Pad)
        return missing(Mill);
    if (k == Array || k == Heavy)
        return missing(Lab);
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
            if (!pass(Tank, i) || map.tile[i] == Ore || (map.advanced && bridges[i]))
                ok = false;
        },
        true);
    for (auto &[id, v] : units)
        if (id != e.id && !v.carrier && (v.kind != Jet || v.air == 0) && std::abs(cx(v.pos()) - cx(c)) <= 1 &&
            std::abs(cy(v.pos()) - cy(c)) <= 1)
            ok = false;
    return ok;
}
static void morph(Entity &e, int k) {
    int hp = std::max(1, e.hp * spec[k].hp / e.stats().hp);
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
    int to = std::min(p.item(kind).build, clock + rate);
    int due = to * p.item(kind).cost / p.item(kind).build - clock * p.item(kind).cost / p.item(kind).build;
    if (p.money < due)
        return false;
    p.money -= due;
    clock = to;
    return true;
}
void World::logistics() {
    for (int side = 0; side < map.count; side++) {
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
        for (int *timer : {&e.disabled, &e.recharge, &e.shield, &e.marked, &e.slow, &e.hidden})
            if (*timer)
                --*timer;
        if (e.carrier)
            continue;
        if (e.burn > 0) {
            if (tick % Hz == 0)
                damage(e, 11);
            --e.burn;
        }
        if (tick % Hz == 0)
            pulse(e);
        if (e.selling) {
            if (!--e.selling) {
                players[e.side].money += e.stats().cost / 2;
                e.dismantled = true;
                e.hp = 0;
            }
            continue;
        }
        if (e.ready() && e.repairing && !(tick % 4) && e.hp < e.stats().hp && players[e.side].money >= 3) {
            players[e.side].money -= 3;
            e.hp = std::min(e.stats().hp, e.hp + 9);
            if (e.hp == e.stats().hp)
                e.repairing = 0;
        }
        if (e.ready() && e.rank >= 3 && tick % Hz == 0)
            e.hp = std::min(e.stats().hp, e.hp + 3);
    }
    // Residual damage is deterministic and belongs to the world, not a particle emitter.
    if (tick % Hz == 0)
        for (auto &f : effects)
            if (f.type == 7)
                for (auto &[id, e] : units)
                    if (!allied(f.owner, e.side) && !e.carrier && !e.building() && e.kind != Jet &&
                        gap(f.x, f.y, e.x, e.y) < sq(4 * U))
                        damage(e, 12);
}
void World::damage(Entity &v, int amount, int attacker, int sourceSlot) {
    if (v.hp <= 0 || v.carrier)
        return;
    // A relay lab in a story mission only takes hits that were meant for it.
    if (map.mission && v.skin == RelayLab && v.side)
        if (auto source = find(attacker); source && !source->side && source->focus != v.id)
            return;
    if (v.shield)
        amount = std::max(1, amount * 2 / 3);
    if (v.stats().ability == Plating)
        amount = std::max(1, amount * 4 / 5);
    int dealt = std::min(v.hp, v.entrenched ? std::max(1, amount * 3 / 5) : amount);
    v.hp -= dealt;
    if (v.hp <= 0) {
        auto source = find(attacker);
        v.lethalSlot = sourceSlot ? sourceSlot : source ? source->skin : 0;
    }
    if (metrics && attacker) {
        // Delayed shots (including the demolition crew's one-way blast)
        // outlive the attacker. Count them against the launch design.
        if (!sourceSlot)
            if (auto *a = find(attacker))
                sourceSlot = a->skin;
        if (sourceSlot > 0 && sourceSlot < CardLimit) {
            auto &row = (*metrics)[sourceSlot];
            row.kills += v.hp == 0;
            row.damage += dealt;
            // Credit the corresponding fraction of replacement cost.
            int cost = v.stats().cost, hp = v.stats().hp;
            row.value += cost * (v.hp + dealt) / hp - cost * v.hp / hp;
        }
    }
    if (v.hp <= 0 && attacker) {
        if (auto a = find(attacker); a && !allied(a->side, v.side) && benefit(a->side, Recycle))
            players[a->side].money += v.stats().cost / 8;
        if (auto a = find(attacker); a && !allied(a->side, v.side)) {
            ++players[a->side].kills;
            if (!a->building())
                a->rank = std::min(3, a->rank + 1);
        }
    }
}
void World::takeover(Entity &tech) {
    auto target = find(tech.focus);
    if (players[tech.side].count >= SideLimit || !target || !target->building() || !target->ready() ||
        allied(target->side, tech.side) || !visible(tech.side, *target) ||
        (map.advanced && passengers(target->id))) {
        tech.focus = 0;
        tech.mode = Stop;
        return;
    }
    int distance = target->stats().radius + 1;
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
