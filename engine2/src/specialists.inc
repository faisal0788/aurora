// All gameplay effects live on the fixed tick and go through the same
// order validator on the local client, replay and authoritative server.
static ArmorClass protection(const Entity &e) {
    return armorClass(e.stats(), e.air > 0);
}

bool World::canHit(const Entity &actor, const Entity &enemy) const {
    return actor.ready() && enemy.hp > 0 && !enemy.carrier && !allied(actor.side, enemy.side) &&
           effectiveness(actor.stats(), protection(enemy)) > 0;
}

bool World::benefit(int s, Ability a) const {
    if (!players[s].powered())
        return false;
    for (const auto &[id, e] : units)
        if (e.side == s && e.building() && e.ready() && !e.disabled && e.stats().ability == a)
            return true;
    return false;
}

int World::passengers(int id) const {
    int count = 0;
    for (const auto &[i, u] : units)
        if (u.carrier == id)
            count++;
    return count;
}

void World::board(Entity &e) {
    Entity *ferry = find(e.focus);
    if (!ferry || !ferry->ready() || ferry->side != e.side || ferry->stats().seats <= passengers(ferry->id)) {
        e.mode = Stop;
        e.focus = 0;
        return;
    }
    if (dist2(e.pos(), ferry->pos()) > 2) {
        travel(e, ferry->pos(), 1);
        return;
    }
    busy[e.pos()] = 0;
    e.carrier = ferry->id;
    e.x = e.oldX = ferry->x;
    e.y = e.oldY = ferry->y;
    e.mode = Stop;
    e.focus = 0;
    e.detour.clear();
    e.routeGoal = -1;
}

bool World::unload(Entity &ferry) {
    bool occupied = map.advanced && ferry.building();
    if (!ferry.stats().seats && !occupied)
        return false;
    std::vector<int> free;
    disk(ferry.pos(), occupied ? 3 : 2, [&](int c) {
        if (!pass(Scout, c) || c == ferry.pos())
            return;
        for (auto &[id, u] : units)
            if (!u.carrier && u.pos() == c && (u.kind != Jet || !u.air))
                return;
        free.push_back(c);
    });
    if (map.advanced && ferry.duty == BeachAssault)
        std::stable_sort(free.begin(), free.end(),
                         [&](int a, int b) { return dist2(a, ferry.station) > dist2(b, ferry.station); });
    bool changed = false;
    for (auto &[id, e] : units)
        if (e.carrier == ferry.id && !free.empty()) {
            int c = free.back();
            free.pop_back();
            e.carrier = e.occupation = 0;
            if (map.advanced)
                busy[c] = e.id;
            e.x = e.oldX = wx(c);
            e.y = e.oldY = wy(c);
            e.mode = Stop;
            e.focus = 0;
            e.moveTo = -1;
            if (map.advanced && ferry.duty == BeachAssault) {
                e.duty = GuardArea;
                e.station = c;
                e.stance = Aggressive;
            }
            changed = true;
        }
    return changed;
}

void World::pulse(Entity &emitter) {
    auto a = emitter.stats().ability;
    if (!emitter.ready() || emitter.disabled || (emitter.building() && !players[emitter.side].powered()))
        return;
    if (a == Ambush && !emitter.shooting && emitter.mode == Stop && emitter.moveTo < 0)
        emitter.hidden = Hz + 1;
    if (a == Refit && !emitter.building())
        emitter.hp = std::min(emitter.stats().hp, emitter.hp + 9);
    if (a == HarvestPower)
        players[emitter.side].money += 6;
    if (a != Mend && a != Restore && a != Ward && a != Guard && a != Cloak)
        return;
    const int range = emitter.building() ? 6 : 4;
    for (auto &[id, v] : units) {
        if (!v.ready() || v.building() || id == emitter.id || !allied(v.side, emitter.side) ||
            dist2(v.pos(), emitter.pos()) > range * range)
            continue;
        if (a == Cloak)
            v.hidden = Hz + 1;
        if (a == Ward || (a == Guard && v.stats().infantry()))
            v.shield = Hz + 1;
        if ((a == Restore && v.stats().infantry()) || (a == Mend && !v.stats().infantry())) {
            v.hp = std::min(v.stats().hp, v.hp + (a == Mend ? 22 : 14));
            v.burn = v.slow = 0;
        }
    }
}

// Shot damage includes the launcher's buffs. Apply each victim's own
// armor and any blast falloff once, even if the launcher has been lost.
static int hitStrength(const Shot &s, const Entity &v, int scale = 100) {
    int percent = effectiveness(spec[s.sourceSlot], protection(v));
    return percent ? std::max(1, (s.damage * percent * scale + 5000) / 10000) : 0;
}

void World::payload(const Shot &s, Entity &victim) {
    switch (spec[s.sourceSlot].ability) {
    case Suppress:
        if (!victim.building())
            victim.slow = std::max(victim.slow, 2 * Hz);
        break;
    case Scramble:
        victim.focus = victim.strip = victim.extend = victim.captureTicks = 0;
        victim.mode = victim.duty = Stop;
        victim.escort = 0;
        victim.station = victim.anchor = victim.facing = -1;
        victim.moveTo = victim.orbit = victim.routeGoal = -1;
        victim.detour.clear();
        victim.waypoints.clear();
        victim.blocked = 0;
        victim.disabled = std::max(victim.disabled, Hz);
        break;
    case Jammer:
        if (!victim.building() && !victim.stats().infantry())
            victim.disabled = std::max(victim.disabled, 16);
        break;
    case Stasis:
        if (!victim.building())
            victim.disabled = std::max(victim.disabled, Hz);
        break;
    case Infiltrate: {
        int stolen = std::min(120, players[victim.side].money);
        players[victim.side].money -= stolen;
        players[s.side].money += stolen;
        victim.disabled = std::max(victim.disabled, Hz);
        break;
    }
    case Marksman:
        victim.marked = std::max(victim.marked, 4 * Hz);
        break;
    case Hunter:
        if (victim.kind == Boat)
            victim.marked = std::max(victim.marked, 3 * Hz);
        break;
    case Blight:
        victim.burn = std::max(victim.burn, 5 * Hz);
        break;
    case ArcBolt: {
        // Jump twice, selecting the closest eligible conductor from each
        // successive impact. Equal distances resolve in entity ID order.
        Entity *from = &victim;
        for (int scale : {50, 25}) {
            int best = sq(2 * U) + 1;
            Entity *to = nullptr;
            for (auto &[id, other] : units) {
                if (&other == from || &other == &victim || other.hp <= 0 || other.carrier ||
                    allied(other.side, s.side))
                    continue;
                int d = gap(from->x, from->y, other.x, other.y);
                if (d < best && effectiveness(spec[s.sourceSlot], protection(other))) {
                    to = &other;
                    best = d;
                }
            }
            if (!to)
                break;
            effects.push_back({to->x, to->y, 0, 4, 0, 0, 0, to->kind == Jet ? to->air : 0});
            damage(*to, adjustedHit(s, *to, hitStrength(s, *to, scale)), s.shooter, s.sourceSlot);
            from = to;
        }
        break;
    }
    default:
        break;
    }
}
