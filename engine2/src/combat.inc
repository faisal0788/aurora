// Measure to a building's perimeter. Melee units can reach a 3x3 site
// without trying to enter its blocked center cell.
static bool inReach(const Entity &actor, const Entity &target, int distance) {
    return distance <= sq((actor.reach() + target.stats().radius) * U);
}

int World::query(const Entity &e) const {
    const auto &weapon = e.stats();
    if (!weapon.damage || (weapon.ability == Quake && e.mode == Stop) ||
        (map.advanced && (e.stance == HoldFire || (e.ammoCapacity() && !e.ammo))))
        return 0;
    int best = std::numeric_limits<int>::min(), distance = 0, id = 0;
    // One cell for building footprints and one for subcell motion.
    int pursue = map.advanced && !e.building() && !e.entrenched && !e.garrisoned() ? e.duty == Intercept ? 5
                                                                                     : e.stance == Aggressive
                                                                                         ? 3
                                                                                         : 0
                                                                                   : 0;
    disk(e.pos(), e.reach() + 2 + pursue, [&](int c) {
        for (int n = spatial[c]; n != -1; n = next[n]) {
            const auto *v = find(n);
            if (!v || !canHit(e, *v))
                continue;
            int d = gap(v->x, v->y, e.x, e.y);
            if (d > sq((e.reach() + v->stats().radius + pursue) * U) || !visible(e.side, *v) ||
                !targetInSector(e, *v))
                continue;
            // Ambushers hold fire while lying in wait. Attack-move or an
            // explicit attack releases them, as does a close enemy.
            if (weapon.ability == Ambush && e.mode == Stop && d > sq(2 * U))
                continue;
            int score = effectiveness(weapon, protection(*v)) + (v->stats().damage ? 25 : 0) -
                        30 * d / sq(e.reach() * U);
            if (pursue && !inReach(e, *v, d))
                score -= 150;
            if (score > best || (score == best && (d < distance || (d == distance && n < id)))) {
                id = n;
                distance = d;
                best = score;
            }
        }
    });
    return id;
}

void World::strike(Entity &e, Entity &v) {
    const auto &k = e.stats();
    e.aimX = v.x;
    e.aimY = v.y;
    if (!inReach(e, v, gap(e.x, e.y, v.x, v.y))) {
        bool pursue = map.advanced && (e.stance == Aggressive || e.duty == Intercept) &&
                      dist2(e.pos(), v.pos()) <= sq(e.reach() + (e.duty == Intercept ? 6 : 4));
        if ((e.mode == Attack || pursue) && !e.building() && !e.entrenched && !e.garrisoned()) {
            int leg = e.moveTo;
            travel(e, v.pos(), v.stats().radius + std::max(1, e.reach() - 1));
            if (pursue && e.mode != Attack && valid(leg))
                e.moveTo = leg;
        } else
            e.focus = 0;
        return;
    }
    if (e.shooting || (e.building() && !players[e.side].powered()))
        return;
    if (map.advanced && e.ammoCapacity()) {
        if (!e.ammo)
            return;
        --e.ammo;
    }
    int t = e.kind == Scout ? 2 : 4 + (abs(e.x - v.x) + abs(e.y - v.y)) / 400;
    int hit = k.damage * (100 + e.rank * 12 + e.entrenched * 25) / 100;
    if (map.landing) {
        const auto &rules = doctrines[players[e.side].faction];
        if (e.kind == Tank)
            hit = hit * rules.armorPercent / 100;
        if (e.kind == Jet)
            hit += rules.airBonus;
    }
    if (k.ability == Ambush && e.hidden && !e.marked)
        hit = hit * 3 / 2;
    e.hidden = 0;
    if (k.ability == Volley && e.kind == Heavy)
        hit = hit * 3 / 4;
    if (k.ability == Quake) {
        hit = k.damage;
        e.hp = 0;
    }
    if (k.seats)
        hit += passengers(e.id) * 5;
    if (e.skin == 99)
        e.launchTick = tick;
    for (int salvo = 0; salvo <= int(k.ability == Volley); ++salvo) {
        int time = t + salvo * 3;
        shots.push_back({e.x, e.y, v.x, v.y, time, time, hit, e.side, v.id, e.kind, e.id, e.skin,
                         e.kind == Jet ? e.air : 0, v.kind == Jet ? v.air : 0, e.dx, e.dy,
                         k.ability == Volley ? (salvo ? 1 : -1) : 0, v.skin});
    }
    e.shooting = std::max(2, k.delay - e.rank * 2);
    if (map.advanced) {
        if (e.suppression)
            e.shooting += e.shooting / 2;
        if (e.veteranTicks)
            e.shooting = std::max(2, e.shooting * 2 / 3);
    }
}

void World::impact(const Shot &s) {
    const auto &weapon = spec[s.sourceSlot];
    auto *v = find(s.target);
    const bool enemy = v && v->hp > 0 && !v->carrier && !allied(v->side, s.side);
    // Air defenses track fast aircraft through a pass. A plane that has
    // landed before impact is now a ground target. Sonar tracks ships too.
    const bool tracking =
        enemy && ((s.targetAir && v->kind == Jet && v->air) || (weapon.ability == Hunter && v->kind == Boat));
    int x = tracking ? v->x : s.tx, y = tracking ? v->y : s.ty;
    effects.push_back({x, y, 0, s.kind == Scout ? 4 : 0, 0, 0, 0, s.targetAir});
    if (s.missile()) {
        auto &track = effects.back().exhaust;
        track = s;
        track.tx = x;
        track.ty = y;
    }
    if (map.advanced && !s.targetAir) {
        int r = s.kind == Array                              ? doctrines[players[s.side].faction].radius
                : s.kind == Pad || weapon.ability == Barrage ? 2
                : weapon.ability == Quake                    ? 3
                : weapon.ability == Scatter                  ? 1
                                                             : 0;
        int center = cell(x / U, y / U);
        if (valid(center))
            disk(center, r, [&](int c) { terrainHit(c, s.damage / (c == center ? 1 : 2)); });
    }
    if (s.kind == Array || s.kind == Pad) {
        int f = players[s.side].faction;
        bool ultimate = s.kind == Array;
        if (ultimate)
            effects.push_back({x, y, 0, 6 + f, 0, f, 0, 0, s.side});
        for (auto &[id, other] : units) {
            if (other.carrier || allied(s.side, other.side))
                continue;
            int d = gap(other.x, other.y, x, y);
            if (d > sq((ultimate ? doctrines[f].radius : 2) * U))
                continue;
            if (ultimate && f == Veil)
                other.disabled = std::max(other.disabled, 9 * Hz);
            damage(other, ultimate && d >= sq(2 * U) ? s.damage / 2 : s.damage, s.shooter, s.sourceSlot);
        }
        return;
    }

    auto a = weapon.ability;
    int radius = a == Quake ? 3 : a == Scatter ? 1 : a == Barrage || a == StaticField ? 2 : 0;
    if (radius) {
        // A burst is anchored at its impact point even when the primary
        // was removed. It cannot jump between ground and air layers.
        effects.push_back({x, y, 0, a == Quake ? 1 : 4, 0, 0, 0, s.targetAir});
        for (auto &[id, other] : units) {
            if (other.hp <= 0 || other.carrier || allied(other.side, s.side) ||
                bool(s.targetAir) != (other.kind == Jet && other.air))
                continue;
            int d = gap(other.x, other.y, x, y);
            if (d > sq(radius * U))
                continue;
            int scale = id == s.target ? 100 : d <= sq(U) ? 60 : 35;
            if (int hit = hitStrength(s, other, scale)) {
                if (a == StaticField)
                    other.disabled = std::max(other.disabled, Hz / 2);
                damage(other, adjustedHit(s, other, hit), s.shooter, s.sourceSlot);
            }
        }
        return;
    }

    if (!enemy || gap(v->x, v->y, x, y) >= sq(U * 2))
        return;
    int hit = hitStrength(s, *v);
    if (!hit)
        return;
    int before = v->hp;
    damage(*v, adjustedHit(s, *v, hit), s.shooter, s.sourceSlot);
    if (a == Leech) {
        // Overkill and damage absorbed by shields never fund a repair.
        if (auto *u = find(s.shooter); u && u->hp > 0 && u->side == s.side)
            u->hp = std::min(u->stats().hp, u->hp + (before - std::max(0, v->hp)) / 3);
    } else
        payload(s, *v);
}
