// Included inside AiTurn. Advanced Warfare commanders have exactly the
// player's line of sight, resources, commands and cooldowns.
Operation &op = b.operation;
int fastStrikers = 0;
decltype(b.threat) counters{};
const Entity *priorityTarget = nullptr; // Visible for this decision only

// Scout for expansion sites once the enemy base is known. Prefer a seam
// away from any known pillboxes and unexplored edges in our own half.
int surveyPoint(const Entity &scout) const {
    int choice = -1, best = -100000;
    scan(home, expand ? 21 : 17, [&](int c) {
        if (p.sight[c] || dist2(c, home) > dist2(c, g.map.home[b.opponent]))
            return;
        int score = -dist2(c, scout.pos()) - dist2(c, home) / 2;
        disk(c, 4, [&](int n) {
            if (p.sight[n] && g.map.tile[n] == Ore)
                score += 20;
        });
        for (const auto &[k, known] : b.contacts)
            if ((known.second == Gun || known.second == Hub) && dist2(c, k) <= 121)
                score -= 600;
        if (score > best) {
            choice = c;
            best = score;
        }
    });
    return choice;
}

// Score a dry staging area, looking for defilade and high ground. Cover
// can depend on recent wrecks, so sample it only in full current vision.
int staging(int goal, int radius, int &best) const {
    int at = -1;
    scan(goal, radius, [&](int c) {
        if (!p.sight[c] || !dry(g.map.tile[c]) || (p.sight[c] == 2 && !g.pass(Tank, c)))
            return;
        int score = -4 * dist2(c, goal);
        bool visible = true;
        disk(c, 1, [&](int n) { visible &= p.sight[n] == 2; }, true);
        if (visible)
            score += (expand ? 3 : 2) * g.cover(c, s) + 22 * (g.elevation(c) - 1);
        for (auto v : enemies)
            if (v->stats().damage && dist2(c, v->pos()) <= sq(v->reach() + 1))
                score -= 90;
        if (score > best) {
            at = c;
            best = score;
        }
    });
    return at;
}

// Stage in cover, present a fast target beyond the line, draw the defenders
// back over the line and release a mobile wing around their exposed side.
void planAttack() {
    op.front = b.objective;
    int center = toward(op.front, expand ? 10 : raid ? 16 : 13);
    int best = -100000;
    op.ambush = staging(center, 5, best);
    if (!valid(op.ambush))
        op.ambush = b.rally;
    b.rally = op.ambush;
    int dx = cx(op.front) - cx(home), dy = cy(op.front) - cy(home);
    int span = std::max({1, abs(dx), abs(dy)});
    int axis = toward(op.front, 5, op.ambush);
    int side = ((cx(home) < Width / 2) == (b.waves % 2 == 1)) ? 1 : -1;
    best = -100000;
    op.flank = -1;
    for (int offset : {side * 8, -side * 8}) {
        int goal = cell(cx(axis) - dy * offset / span, cy(axis) + dx * offset / span);
        if (valid(goal)) {
            int point = staging(goal, 4, best);
            if (valid(point))
                op.flank = point;
        }
    }
    std::vector<const Entity *> mobile;
    for (auto e : army)
        if (e->kind != Jet && !e->disabled && e->hp * 2 >= e->stats().hp &&
            !op.recovering.count(e->id))
            mobile.push_back(e);
    std::stable_sort(mobile.begin(), mobile.end(), [](auto a, auto b) {
        return a->stats().speed > b->stats().speed;
    });
    op.bait = mobile.size() >= 4 ? mobile[0]->id : 0;
    op.wing.fill(0);
    int wingSize = std::min(int(mobile.size()) / 3, raid ? 4 : siege ? 1 : 2);
    if (valid(op.flank))
        for (int i = 0; i < wingSize; ++i)
            op.wing[i] = mobile[i + 1]->id;
    op.pullback = now + (raid ? 5 : 7) * Hz;
    if (op.bait)
        b.launch = op.pullback + 3 * Hz;
    op.wingUntil = b.launch + 4 * Hz;
    op.strength = 0;
    // Give the ambush line individual slots just once. Reinforcements
    // can approach it without shuffling units already in position.
    std::vector<int> line;
    for (auto e : mobile)
        if (e->id != op.bait && std::find(op.wing.begin(), op.wing.end(), e->id) == op.wing.end())
            line.push_back(e->id);
    int shape = expand ? DefensiveFormation : raid ? WedgeFormation : LineFormation;
    for (auto order : g.formation(s, line, op.ambush, Move, false, shape, facing8(dx, dy)))
        if (p.sight[order.at] && g.command(s, order))
            stance(*g.find(order.who), HoldFire);
}

void checkAttack() {
    if (!b.launch)
        return;
    // Surviving reinforcements do not mask a routed first echelon.
    int active = 0;
    for (auto e : army)
        if (e->id <= b.column && !op.recovering.count(e->id))
            ++active;
    if ((b.column && op.strength >= 5 && active * 5 <= op.strength * 2) || army.empty()) {
        b.column = b.launch = 0;
        b.regroup = now + (raid ? 5 : 9) * Hz;
        b.rally = toward(b.objective, 6);
        return;
    }
    if (g.map.beta && now >= b.launch && !b.column && now < op.pullback + 7 * Hz && !alarm) {
        // Terrain and suppression can split the line. Give late escorts
        // a little time to join unless the enemy is already closing.
        int line = 0, assembled = 0;
        for (auto e : army)
            if (e->kind != Jet && e->id != op.bait && !op.recovering.count(e->id) &&
                std::find(op.wing.begin(), op.wing.end(), e->id) == op.wing.end()) {
                ++line;
                assembled += dist2(e->pos(), op.ambush) <= 36;
            }
        if (line > 2 && assembled * 3 < line * 2) {
            b.launch = std::min(now + Hz, op.pullback + 7 * Hz);
            op.wingUntil = b.launch + 3 * Hz;
        }
    }
    if (now >= b.launch)
        return;
    auto bait = g.find(op.bait);
    bool sprung = alarm;
    for (auto v : enemies) {
        if (!v->stats().damage || v->building())
            continue;
        if (bait && bait->side == s && g.canHit(*v, *bait) &&
            dist2(v->pos(), bait->pos()) <= sq(v->reach() + 3))
            op.pullback = std::min(op.pullback, now);
        if (dist2(v->pos(), op.ambush) <= sq(siege ? 8 : 6))
            sprung = true;
    }
    if (sprung) {
        b.launch = now;
        op.wingUntil = now + 3 * Hz;
    }
}

// Dispatch the ground column as one coordinated sweep. Give the wing
// its own route, and never interrupt units already trading fire. The
// concrete slots and pace remain active until contact or a new objective.
void releaseColumn(int previous) {
    if (alarm || raider || !valid(b.objective))
        return;
    std::vector<int> wave;
    for (auto e : army)
        if (e->id > previous && e->kind != Jet && !e->disabled && !e->focus && !op.recovering.count(e->id) &&
            std::find(op.wing.begin(), op.wing.end(), e->id) == op.wing.end())
            wave.push_back(e->id);
    if (wave.size() < 2)
        return;
    int shape = raid ? WedgeFormation : siege ? LineFormation : AutoFormation;
    for (auto order : g.formation(s, wave, b.objective, Sweep, false, shape))
        g.command(s, order);
}

// Select one exposed target for the fleet, air support and advancing
// column. Restrict aircraft to units reported by a friendly patrol or a
// known production site. Ground units still respect their pursuit radius.
void jointTarget() {
    int best = -100000;
    for (auto v : enemies) {
        int score = v->stats().damage ? 90 : 10;
        if (v == alarm || v == raider)
            score += 280;
        if (v == intruder && dist2(home, v->pos()) <= 256)
            score += 240;
        if (v->kind == Depot || v->kind == Miner)
            score += raid ? 220 : 45;
        if (v->kind == Gun || v->kind == Hub)
            score += siege ? 210 : 65;
        if (g.map.beta) {
            // Call air and surface fire onto visible bombardment crews
            // and disruptors. Reward targets covered by our ground line.
            auto ability = v->stats().ability;
            if (ability == Barrage || ability == Jammer || ability == Scramble || ability == SiegeFire)
                score += 95;
            int support = 0;
            for (auto ally : army)
                if (!ally->disabled && g.canHit(*ally, *v) &&
                    dist2(ally->pos(), v->pos()) <= sq(ally->reach() + 1) && ++support == 3)
                    break;
            score += support * 32;
        }
        for (auto ship : ships)
            if (g.canHit(*ship, *v) && dist2(ship->pos(), v->pos()) <= sq(ship->reach())) {
                score += 80;
                break;
            }
        score += (v->stats().hp - v->hp) * 80 / v->stats().hp;
        if (score > best) {
            priorityTarget = v;
            best = score;
        }
    }
}

// One field pulse can heal several units. Choose the largest effective
// recovery, including damaged escorts, before spending on a single site.
void triage() {
    for (auto i = op.recovering.begin(); i != op.recovering.end();) {
        auto e = g.find(i->first);
        if (!e || e->side != s || now >= i->second || e->hp * 4 >= e->stats().hp * 3)
            i = op.recovering.erase(i);
        else
            ++i;
    }
    if (p.pulse || budget < 100 || !p.powered())
        return;
    std::vector<const Entity *> hurt;
    for (auto e : army)
        if (e->hp < e->stats().hp)
            hurt.push_back(e);
    for (auto e : ships)
        if (e->hp < e->stats().hp)
            hurt.push_back(e);
    for (auto e : buildings)
        if (e->ready() && e->hp < e->stats().hp)
            hurt.push_back(e);
    int best = 74, at = -1;
    for (auto e : hurt) {
        int score = 0;
        for (auto ally : hurt)
            if (dist2(e->pos(), ally->pos()) <= 25)
                score += std::min(ally->stats().hp / 3, ally->stats().hp - ally->hp);
        if (score > best) {
            at = e->pos();
            best = score;
        }
    }
    if (valid(at) && g.command(s, {Repair, 0, at}))
        budget -= 100;
}

void stance(const Entity &e, int value) {
    if (e.stance != value)
        g.command(s, {SetStance, e.id, 0, value});
}

bool maneuvers(const Entity &e, bool marching, bool defend) {
    if (e.disabled || e.garrisoned())
        return true;
    if (e.kind == Jet && (e.resupply || !e.ammo || e.mode == ReturnToBase))
        return true;
    if (e.hp * 100 < e.stats().hp * (expand ? 40 : raid ? 25 : 32) &&
        dist2(home, e.pos()) > 100 && !defend && !op.recovering.count(e.id))
        op.recovering.emplace(e.id, now + 12 * Hz);
    if (op.recovering.count(e.id)) {
        stance(e, Defensive);
        if (e.kind == Jet) {
            int pad = g.closest(s, Pad, home);
            if (pad && g.command(s, {ReturnToBase, e.id, 0, pad}))
                return true;
        }
        int goal = toward(b.objective, 5), best = dist2(e.pos(), goal);
        for (auto ally : auxiliaries) {
            Ability aid = e.stats().infantry() ? Restore : Mend;
            if (ally->stats().ability == aid && dist2(home, ally->pos()) < dist2(home, e.pos()) &&
                dist2(e.pos(), ally->pos()) < best) {
                goal = ally->pos();
                best = dist2(e.pos(), goal);
            }
        }
        advance(e, goal, Move);
        return true;
    }
    if (!defend && !alarm && b.launch && e.kind != Jet) {
        if (e.id == op.bait && now < b.launch) {
            advance(e, now < op.pullback ? toward(op.front, 8, op.ambush) : op.ambush, Move);
            return true;
        }
        bool wing = std::find(op.wing.begin(), op.wing.end(), e.id) != op.wing.end();
        if (wing && now < op.wingUntil && dist2(e.pos(), op.flank) > 9) {
            advance(e, op.flank, Sweep);
            return true;
        }
        if (now < b.launch) {
            if (e.stance != HoldFire) {
                stance(e, HoldFire);
                advance(e, op.ambush, Move);
            }
            return true;
        }
    }
    stance(e, marching && !defend && !siege ? Aggressive : Defensive);
    if (e.kind == Jet && !marching && !defend && !alarm && !intruder &&
        pressure(ArmorClass::Air) && (e.stats().targets & Wing)) {
        if (e.duty != Intercept)
            g.command(s, {Intercept, e.id, toward(b.objective, 6)});
        return true;
    }
    return false;
}
