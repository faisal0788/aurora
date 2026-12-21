// Included inside AiTurn. Search the chart one connected sea at a time.
// Occupancy is current only inside vision. An uncharted channel is never
// assumed passable, even though the movement engine knows the whole map.
template <class F> void chart(int start, F visit) const {
    std::array<bool, Cells> seen{};
    std::array<int, Cells> queue;
    int n = 1;
    queue[0] = start;
    seen[start] = true;
    for (int i = 0; i < n; ++i) {
        int c = queue[i];
        visit(c);
        disk(c, 1, [&](int k) {
            if (seen[k] || !p.sight[k] || g.map.tile[k] != Water ||
                (p.sight[k] == 2 && !g.pass(Boat, k)))
                return;
            seen[k] = true;
            queue[n++] = k;
        });
    }
}

int harbor() const {
    int site = -1, best = 100000;
    int goal = intruder ? intruder->pos() : g.map.home[b.opponent];
    scan(home, 10, [&](int c) {
        if (p.sight[c] != 2 || g.map.tile[c] != Water)
            return;
        // Never sink a fresh yard under guns already covering its berth.
        // The foundry and aircraft can challenge a blockade from shore.
        if (g.map.advanced && intruder && (intruder->stats().targets & Site) &&
            dist2(c, intruder->pos()) <= sq(intruder->reach() + p.item(Pier).radius))
            return;
        int rank = 3 * dist2(home, c) + dist2(goal, c) / 8;
        if (g.map.advanced)
            disk(c, p.item(Pier).radius, [&](int n) {
                if (p.sight[n] != 2)
                    rank = 100000;
            }, true);
        if (rank >= best || !g.canBuild(s, Pier, c))
            return;
        // An inland pond or an edge running away from the enemy is a
        // poor opening. Demand a useful stretch of water beyond the dock.
        int size = 0, nearest = dist2(home, goal);
        chart(c, [&](int k) {
            ++size;
            nearest = std::min(nearest, dist2(k, goal));
        });
        if (size < 32 || (intruder ? nearest > 4 : nearest * 3 > dist2(home, goal) * 2))
            return;
        best = rank;
        site = c;
    });
    return site;
}

void commissionShip(const Entity &yard) {
    if (count[Boat] >= 2 || (!count[Boat] && !intruder && now < b.nextRaid))
        return;
    bool armed = false;
    for (auto ship : ships)
        armed |= ship->stats().damage && (ship->stats().targets & Hull);

    int key = Boat;
    if (armed) {
        // Pair the first scout with an escort suited to what it found.
        // Keep the second berth empty on a quiet coast.
        if (!intruder && !valid(softTarget) && !pressure(ArmorClass::Air))
            return;
        if (p.faction == Veil && !intruder && !copies[161])
            key = 161; // Drifter repairs the patrol.
        else if (intruder && p.faction == Ember)
            key = intruder->hp > 400 && count[Lab] ? 164 : 153;
        else if (intruder && p.faction == Azure && count[Lab])
            key = 265;
        else if (intruder && p.faction == Veil && !g.requirement(s, 266))
            key = 266;
        else if (p.faction == Azure && pressure(ArmorClass::Air) > 100 && !intruder)
            key = 152;
        else if (!intruder && count[Lab])
            key = p.faction == Azure ? 158 : p.faction == Ember ? 154 : 163;
        if (budget < p.item(key).cost || g.requirement(s, key))
            key = Boat;
    }
    if (order(yard, key)) {
        ++b.built;
        // A failed sortie must not sink all following land production.
        b.nextRaid = now + 45 * Hz;
    }
}

void navy() {
    // A support vessel needs an adjacent patrol station, not a second
    // order for its escort's occupied cell or planned anchorage.
    std::vector<int> stations;
    for (auto ship : ships) {
        int pos = ship->pos();
        const Entity *target = nullptr;
        int best = -10000, danger = 0, escort = 0;
        for (auto ally : ships)
            escort += ally->stats().damage && dist2(pos, ally->pos()) <= 64;
        for (auto v : enemies) {
            int d = dist2(pos, v->pos());
            bool armed = g.canHit(*v, *ship) && !v->disabled;
            danger += armed && d <= sq(v->reach() + 1);
            if (!g.canHit(*ship, *v) || d > sq(ship->reach() + v->stats().radius))
                continue;
            int score = (v->kind == Boat && armed ? 600 : v->kind == Miner ? 500 :
                         v->kind == Depot ? 450 : armed ? 300 : v->kind == Pier ? 250 : 120) - d;
            score += supportFire(*v);
            if (v == priorityTarget)
                score += 180;
            if (best < score) {
                best = score;
                target = v;
            }
        }
        bool hurt = ship->hp * 2 < ship->stats().hp;
        bool retreat = hurt || (danger > escort + 1 && dist2(home, pos) > 121);
        if (hurt && !p.pulse && budget >= 100 && g.command(s, {Repair, 0, pos}))
            budget -= 100;
        if (target && !retreat) {
            stations.push_back(pos);
            commit(*ship, *target);
            if (g.map.advanced && ship->rank && !ship->veteranCooldown)
                g.command(s, {Veteran, ship->id});
            if (ship->mode != Attack || ship->focus != target->id)
                g.command(s, {Attack, ship->id, 0, target->id});
            continue;
        }
        int goal = g.map.home[b.opponent];
        if (valid(softTarget) && b.contacts.at(softTarget).second == Depot)
            goal = softTarget;
        if (g.map.advanced && b.launch && now >= b.launch - 2 * Hz)
            goal = priorityTarget ? priorityTarget->pos() : b.objective;
        if (intruder && g.canHit(*ship, *intruder))
            goal = intruder->pos();
        if (!ship->stats().damage) {
            goal = home;
            for (auto ally : ships)
                if (ally->stats().damage)
                    goal = ally->pos();
        }
        if (retreat)
            goal = home;
        int dest = pos, rank = 100000;
        chart(pos, [&](int c) {
            int value = dist2(c, goal);
            for (int station : stations)
                if (dist2(c, station) < 4)
                    value += 30;
            if (value < rank) {
                dest = c;
                rank = value;
            }
        });
        stations.push_back(dest);
        if (dest != pos && (ship->moveTo != dest || ship->mode != (retreat ? Move : Sweep)))
            g.command(s, {retreat ? Move : Sweep, ship->id, dest});
        else if (dest == pos && ship->mode != Stop)
            g.command(s, {Stop, ship->id});
    }
}

// Utility purchases answer a specific need and never replace the last
// escort. Use the normal tech, credit, occupancy and visibility checks.
bool recruitAuxiliary(const Entity &factory) {
    if (army.size() < 5 || alarm)
        return false;
    if (factory.kind == Camp && !count[Tech] && valid(softTarget) &&
        now >= b.nextLanding && order(factory, Tech)) {
        b.nextLanding = now + 45 * Hz;
        return true;
    }
    if (factory.kind == Pad && count[Tech] && valid(softTarget) && raid &&
        !copies[146] && !copies[175] && !copies[176])
        return order(factory, p.faction == Azure ? 146 : p.faction == Ember ? 175 : 176);
    if (factory.kind == Mill && (p.faction == Azure || p.faction == Ember)) {
        int key = p.faction == Azure ? 118 : 123;
        int clients = 0;
        for (auto ally : army)
            clients += ally->stats().infantry() == (p.faction == Azure) && ally->kind != Jet;
        if (clients >= 4 && !copies[key])
            return order(factory, key);
    }
    return false;
}

void assignment() {
    const Entity *engineer = nullptr, *transport = nullptr;
    for (auto unit : auxiliaries) {
        if (unit->kind == Tech)
            engineer = unit;
        else if (unit->stats().ability == Freight)
            transport = unit;
        else {
            // Follow the most injured compatible escort, just behind it.
            const Entity *client = nullptr;
            int best = -100000;
            for (auto ally : army) {
                if (ally->kind == Jet || ally->stats().infantry() != (unit->stats().ability == Restore))
                    continue;
                int score = 10 * (ally->stats().hp - ally->hp) - dist2(ally->pos(), unit->pos());
                if (score > best) {
                    best = score;
                    client = ally;
                }
            }
            if (client)
                advance(*unit, toward(home, 1, client->pos()), Move);
        }
    }
    if (transport) {
        if (g.passengers(transport->id)) {
            int goal = valid(softTarget) ? softTarget : home;
            if (dist2(transport->pos(), goal) <= 25 || transport->hp * 2 < transport->stats().hp)
                g.command(s, {Unload, transport->id});
            else
                advance(*transport, goal, Move);
            return;
        }
        auto pad = g.closest(s, Pad, home);
        if (pad && transport->air && transport->mode != ReturnToBase &&
            (transport->mode != Move || !valid(transport->moveTo) ||
             dist2(transport->moveTo, g.find(pad)->pos()) > 16))
            g.command(s, {ReturnToBase, transport->id, 0, pad});
        if (engineer && valid(softTarget) && dist2(engineer->pos(), softTarget) > 64 &&
            dist2(engineer->pos(), home) < 144 && pad) {
            if (!transport->air)
                g.command(s, {Board, engineer->id, 0, transport->id});
            return;
        }
    }
    if (!engineer)
        return;
    if (!transport && raid && valid(softTarget) && dist2(engineer->pos(), home) < 144)
        for (auto building : buildings)
            if (building->kind == Pad && !building->queue.empty() &&
                p.item(building->queue.front()).ability == Freight)
                return;
    for (auto v : enemies)
        if (v->pos() == softTarget && v->ready() && v->building()) {
            g.command(s, {Capture, engineer->id, 0, v->id});
            return;
        }
    if (valid(softTarget) && b.launch)
        advance(*engineer, softTarget, Move);
    else if (!valid(softTarget))
        advance(*engineer, toward(b.objective, 5), Move);
}
