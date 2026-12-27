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
            if (!v || !canHit(e, *v) || (map.mission && !e.side && v->skin == RelayLab))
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

// Ranged infantry use the pause between shots to duck into adjacent
// cover. This is a single local step, not a new order or a pursuit.
// It may never pull a guard, sentry or entrenched unit out of position.
void World::reposition(Entity &e, const Entity &enemy) {
    if (!e.stats().infantry() || e.reach() < 3 || e.entrenched || e.carrier || e.duty != Stop ||
        e.stance == HoldFire || e.shooting <= 0)
        return;
    int c = e.pos();
    auto clear = [&](int n) {
        return players[e.side].sight[n] == 2 && pass(e.kind, n) && (!busy[n] || busy[n] == e.id) &&
               inReach(e, enemy, gap(wx(n), wy(n), enemy.x, enemy.y));
    };
    if (!e.reaction && (e.suppression || e.mode == Sweep)) {
        e.reaction = 2 * Hz;
        auto score = [&](int n) {
            int s = cover(n, e.side);
            // Suppressed squads disperse when neighbours would be caught
            // in the same blast. Count friendly soldiers only.
            if (e.suppression)
                disk(n, 1, [&](int j) {
                    if (busy[j] && busy[j] != e.id)
                        if (auto *v = find(busy[j]); v && v->side == e.side && v->stats().infantry())
                            s -= 5;
                });
            return s;
        };
        int best = score(c);
        orientedDisk(map, e.side, c, 1, [&](int n) {
            if (n == c || !clear(n))
                return;
            int value = score(n);
            if (value > best) {
                best = value;
                e.shelter = n;
            }
        });
    }
    int n = e.shelter;
    if (!valid(n))
        return;
    if (dist2(c, n) > 1 || !clear(n)) {
        e.shelter = -1;
        return;
    }
    int dx = wx(n) - e.x, dy = wy(n) - e.y;
    int den = std::max(1, abs(dx) + abs(dy));
    int speed = std::max(1, e.stats().speed / (e.slow ? 2 : 1) * (e.suppression ? 2 : 3) / 3);
    if (den <= speed) {
        e.x = wx(n);
        e.y = wy(n);
        e.shelter = -1;
    } else {
        e.x += dx * speed / den;
        e.y += dy * speed / den;
    }
    if (c != e.pos()) {
        busy[c] = 0;
        busy[e.pos()] = e.id;
    }
    e.dx = dx;
    e.dy = dy;
}

static WeaponCycle firingCycle(const World &g, int side, const Spec &k, const Entity *actor) {
    if (!k.damage)
        return {};
    int rank = actor ? actor->rank : 0;
    int hit = k.damage * (100 + rank * 12 + (actor ? actor->entrenched : 0) * 25) / 100;
    int kind = actor ? actor->kind : k.role;
    if (g.map.landing) {
        const auto &rules = doctrines[g.players[side].faction];
        if (kind == Tank)
            hit = hit * rules.armorPercent / 100;
        if (kind == Jet)
            hit += rules.airBonus;
    }
    if (k.ability == Ambush && actor && actor->hidden && !actor->marked)
        hit = hit * 3 / 2;
    if (k.ability == Volley && kind == Heavy)
        hit = g.map.beta ? hit * 2 / 3 : hit * 3 / 4;
    if (g.map.beta && k.ability == ArcBolt && kind == Heavy)
        hit = hit * 11 / 10;
    if (k.ability == Quake)
        hit = k.damage;
    if (k.seats && actor)
        hit += g.passengers(actor->id) * 5;
    int delay = std::max(2, k.delay - rank * 2);
    if (g.map.advanced && actor) {
        if (actor->suppression)
            delay += delay / 2;
        if (actor->veteranTicks)
            delay = std::max(2, delay * 2 / 3);
    }
    return {hit, k.ability == Volley ? 2 : 1, delay};
}

WeaponCycle baseCycle(const World &g, int side, const Spec &weapon) {
    return firingCycle(g, side, weapon, nullptr);
}
WeaponCycle weaponCycle(const World &g, const Entity &actor) {
    return firingCycle(g, actor.side, actor.stats(), &actor);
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
    if (map.beta && e.shooting)
        reposition(e, v);
    if (e.shooting || (e.building() && !players[e.side].powered()))
        return;
    if (map.advanced && e.ammoCapacity()) {
        if (!e.ammo)
            return;
        --e.ammo;
    }
    int t = e.kind == Scout ? 2 : 4 + (abs(e.x - v.x) + abs(e.y - v.y)) / 400;
    const auto cycle = weaponCycle(*this, e);
    e.hidden = 0;
    if (k.ability == Quake)
        e.hp = 0;
    if (e.skin == 99)
        e.launchTick = tick;
    for (int salvo = 0; salvo < cycle.rounds; ++salvo) {
        int time = t + salvo * 3;
        shots.push_back({e.x, e.y, v.x, v.y, time, time, cycle.hit, e.side, v.id, e.kind, e.id, e.skin,
                         e.kind == Jet ? e.air : 0, v.kind == Jet ? v.air : 0, e.dx, e.dy,
                         k.ability == Volley ? (salvo ? 1 : -1) : 0, v.skin});
    }
    e.shooting = cycle.delay;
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
    if ((map.advanced || map.region) && !s.targetAir) {
        int r = s.kind == Array                              ? doctrines[players[s.side].faction].radius
                : s.kind == Pad || weapon.ability == Barrage ? 2
                : weapon.ability == Quake                    ? 3
                : weapon.ability == Scatter                  ? 1
                                                             : 0;
        int center = cell(x / U, y / U);
        if (map.region && (s.target < 0 || r))
            hitLocals(s, x, y, r);
        if (map.advanced && valid(center))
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
            if (map.beta && a == Barrage && id != s.target && !other.building())
                scale = d <= sq(U) ? 42 : 18;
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
