// All gameplay effects live on the fixed tick and go through the same
// order validator on the local client, replay and authoritative server.
bool World::canHit(const Entity &actor, const Entity &enemy) const {
    if (actor.side == enemy.side || enemy.hp <= 0 || enemy.carrier || !actor.stats().damage)
        return false;
    int type = enemy.building()                 ? Site
               : enemy.stats().infantry()       ? Foot
               : enemy.kind == Boat             ? Hull
               : enemy.kind == Jet && enemy.air ? Wing
                                                : Armor;
    return (actor.stats().targets & type) != 0;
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
    if (!ferry.stats().seats)
        return false;
    std::vector<int> free;
    disk(ferry.pos(), 2, [&](int c) {
        if (!pass(Scout, c) || c == ferry.pos())
            return;
        for (auto &[id, u] : units)
            if (!u.carrier && u.pos() == c && (u.kind != Jet || !u.air))
                return;
        free.push_back(c);
    });
    bool changed = false;
    for (auto &[id, e] : units)
        if (e.carrier == ferry.id && !free.empty()) {
            int c = free.back();
            free.pop_back();
            e.carrier = 0;
            e.x = e.oldX = wx(c);
            e.y = e.oldY = wy(c);
            e.mode = Stop;
            e.focus = 0;
            e.moveTo = -1;
            changed = true;
        }
    return changed;
}

void World::pulse(Entity &emitter) {
    auto a = emitter.stats().ability;
    if (!emitter.ready() || emitter.disabled || (emitter.building() && !players[emitter.side].powered()))
        return;
    if (a == Ambush && !emitter.shooting && emitter.moveTo < 0)
        emitter.hidden = Hz + 1;
    if (a == Refit && !emitter.building())
        emitter.hp = std::min(emitter.stats().hp, emitter.hp + 9);
    if (a == HarvestPower)
        players[emitter.side].money += 6;
    if (a != Mend && a != Restore && a != Ward && a != Guard && a != Cloak && a != Reveal && a != Detector &&
        a != Hunter)
        return;
    for (auto &[id, v] : units) {
        if (!v.ready())
            continue;
        int range = (a == Reveal || a == Detector || a == Hunter) ? emitter.stats().sight
                    : emitter.building()                          ? 6
                                                                  : 4;
        if (dist2(v.pos(), emitter.pos()) > range * range)
            continue;
        if (v.side != emitter.side) {
            if (a == Reveal || a == Detector || (a == Hunter && v.kind == Boat))
                v.marked = Hz * 2;
            continue;
        }
        if (v.building() || v.id == emitter.id)
            continue;
        if (a == Cloak)
            v.hidden = Hz + 1;
        if (a == Ward || (a == Guard && v.stats().infantry()))
            v.shield = Hz + 1;
        if ((a == Restore && v.stats().infantry()) || (a == Mend && !v.stats().infantry()))
            v.hp = std::min(v.stats().hp, v.hp + (a == Mend ? 22 : 14));
    }
}

// Carry the firing design in the projectile. A delayed shot still resolves
// its intended payload when the launcher has already been destroyed.
void World::payload(const Shot &s, Entity &victim) {
    auto ability = spec[s.sourceSlot].ability;
    switch (ability) {
    case Suppress:
        victim.slow = 2 * Hz;
        break;
    case Scramble:
        victim.focus = 0;
        victim.mode = Stop;
        victim.moveTo = -1;
        victim.disabled = Hz;
        break;
    case Jammer:
        if (!victim.building() && !victim.stats().infantry())
            victim.disabled = 16;
        break;
    case Stasis:
        if (!victim.building())
            victim.disabled = Hz;
        break;
    case Infiltrate: {
        int stolen = std::min(120, players[victim.side].money);
        players[victim.side].money -= stolen;
        players[s.side].money += stolen;
        victim.disabled = Hz;
        break;
    }
    case Blight:
        victim.burn = Hz * 5;
        break;
    case Leech:
        if (auto u = find(s.shooter); u && u->hp > 0)
            u->hp = std::min(u->stats().hp, u->hp + s.damage / 3);
        break;
    case StaticField:
        victim.disabled = 10;
        break;
    default:
        break;
    }
    int r = ability == Quake                                                     ? 3
            : ability == Scatter                                                 ? 1
            : ability == Barrage || ability == StaticField || ability == ArcBolt ? 2
                                                                                 : 0;
    if (!r)
        return;
    effects.push_back({s.tx, s.ty, 0, ability == Quake ? 1 : 4});
    for (auto &[id, other] : units) {
        if (id == victim.id || other.side == s.side || other.carrier ||
            dist2(victim.pos(), other.pos()) > r * r)
            continue;
        if (ability == StaticField)
            other.disabled = 10;
        if (ability != ArcBolt && (victim.kind == Jet) != (other.kind == Jet))
            continue;
        damage(other, s.damage / (ability == ArcBolt ? 3 : 2), s.shooter);
    }
}
