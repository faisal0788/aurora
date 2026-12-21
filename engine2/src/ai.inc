// A commander's view lasts a single decision. Observe only public starts,
// explored terrain, our own queues and units visible through normal fog.
// Everything from training to focus fire goes through World::command.
namespace {
constexpr int BeginnerInterval = 12 * Hz;
constexpr int BeginnerGrace = 180 * Hz;
struct AiTurn {
    World &g;
    bool beginner;
    int s, home, level, now;
    bool recruited = false;
    Side &p;
    Brain &b;
    Personality style;
    bool raid, expand, siege;
    std::vector<const Entity *> buildings, army, enemies, ships, auxiliaries;
    std::array<int, KindCount> count{};
    std::array<int, CardLimit> copies{};
    int budget, grid = 0, ore = -1;
    const Entity *alarm = nullptr, *intruder = nullptr;
    int softTarget = -1;
    const Entity *raider = nullptr;
    // Per-decision estimate, derived solely from visible targets and
    // friendly weapons. Never read projectiles or unseen opponents.
    std::map<int, int> committed;

    int supportFire(const Entity &v) const {
        if (level < 2)
            return 0;
        auto i = committed.find(v.id);
        if (i == committed.end())
            return 0;
        return i->second >= v.hp ? -250 : 45;
    }

    void commit(const Entity &unit, const Entity &target) {
        if (level < 2 || unit.disabled || unit.shooting > Hz ||
            dist2(unit.pos(), target.pos()) > sq(unit.reach() + target.stats().radius + 1))
            return;
        const auto &weapon = unit.stats();
        int pct = effectiveness(weapon, armorClass(target.stats(), target.air > 0));
        committed[target.id] += weapon.damage * (weapon.ability == Volley ? 2 : 1) * pct / 100;
    }

    AiTurn(World &world, int side, int difficulty)
        : g(world), beginner(difficulty == Beginner), s(side), home(g.map.home[s]),
          level(beginner ? 1 : difficulty), now(g.tick), p(g.players[s]),
          b(p.brain), style(Personality(g.map.personalities[s])), raid(style == Personality::Raider),
          expand(style == Personality::Builder), siege(style == Personality::Siege), budget(p.money) {}

    int pressure(ArmorClass c) const { return b.threat[int(c)]; }

    // Break ties in a duel from the same bank-relative direction. A fixed
    // west-to-east search otherwise grows one base toward the front and
    // the other toward its own rear, even on a mirrored coastline.
    bool eastBank() const {
        return g.map.advanced && g.map.count == 2 && cx(home) > cx(g.map.home[1 - s]);
    }
    static int mirror(int c) { return cell(Width - 1 - cx(c), cy(c)); }
    template <class F> void scan(int center, int radius, F visit) const {
        if (eastBank())
            disk(mirror(center), radius, [&](int c) { visit(mirror(c)); });
        else
            orientedDisk(g.map, s, center, radius, visit);
    }

    void observe(int cadence) {
        if (p.plan >= 0)
            budget -= p.item(p.plan).cost - p.funded();
        for (auto it = b.contacts.begin(); it != b.contacts.end();) {
            if (p.sight[it->first] == 2 || g.eliminated(it->second.first))
                it = b.contacts.erase(it);
            else
                ++it;
        }
        decltype(b.threat) seen{};
        for (const auto &[id, e] : g.units) {
            if (e.side != s) {
                if (g.allied(s, e.side) || !g.visible(s, e) || e.hp <= 0)
                    continue;
                enemies.push_back(&e);
                if (e.building() || e.kind == Rig)
                    b.contacts[e.pos()] = {e.side, e.kind};
                if (e.kind == Boat && e.stats().damage &&
                    (!intruder || dist2(home, e.pos()) < dist2(home, intruder->pos())))
                    intruder = &e;
                auto armor = armorClass(e.stats(), e.air > 0);
                seen[int(armor)] += e.stats().damage ? 100 : 20;
                if (!e.building() && e.stats().damage && dist2(home, e.pos()) <= 121 &&
                    (!alarm || dist2(home, e.pos()) < dist2(home, alarm->pos())))
                    alarm = &e;
                continue;
            }
            if (e.hp <= 0 || e.selling)
                continue;
            ++count[e.kind];
            ++copies[e.skin];
            if (e.building()) {
                buildings.push_back(&e);
                grid += e.stats().watts;
                if (g.map.landing && !e.ready() && e.kind == Depot)
                    ++count[Miner]; // Included in the refinery order.
                for (int key : e.queue) {
                    auto &d = p.item(key);
                    ++count[d.role];
                    ++copies[d.slot];
                    if (g.map.landing && !e.starter)
                        budget -= d.cost - e.paid(p);
                }
            } else if (e.ready()) {
                if (e.kind == Boat)
                    ships.push_back(&e);
                else if (e.stats().damage)
                    army.push_back(&e);
                else if (e.kind == Tech || e.stats().ability == Freight ||
                         e.stats().ability == Restore || e.stats().ability == Mend)
                    auxiliaries.push_back(&e);
            }
        }
        // Keep nearby reserves between a forward refinery and a visible
        // attacker. Do not pull a deployed column back across the map.
        if (!alarm && level > 1) {
            int nearest = 100000;
            for (auto depot : buildings)
                if (depot->kind == Depot && dist2(depot->pos(), home) > 64)
                    for (auto v : enemies) {
                        int d = dist2(v->pos(), depot->pos());
                        if (d < nearest && d <= sq(v->reach() + 3) && g.canHit(*v, *depot)) {
                            nearest = d;
                            raider = v;
                        }
                    }
        }
        // A disappearing regiment influences the next purchases, then fades.
        for (int i = 0; i < int(seen.size()); ++i)
            b.threat[i] = std::max(seen[i], b.threat[i] * (12 * Hz - cadence) / (12 * Hz));
    }

    // Prefer a nearby opposing front. After clearing a drop zone, seek
    // surviving outposts from memory, then sweep the unexplored perimeter.
    void objective() {
        if (g.eliminated(b.opponent)) {
            b.opponent = -1;
            for (int i = 0; i < g.map.count; ++i)
                if (!g.allied(s, i) && !g.eliminated(i) &&
                    (b.opponent < 0 || dist2(home, g.map.home[i]) < dist2(home, g.map.home[b.opponent])))
                    b.opponent = i;
            b.explore = -1;
        }
        if (b.opponent < 0)
            return;
        int drop = g.map.home[b.opponent], priority = -1, bestEconomy = -100000;
        b.objective = drop;
        for (const auto &[c, seen] : b.contacts) {
            auto [side, k] = seen;
            if (side != b.opponent || k == Gun)
                continue;
            if (k == Depot || k == Mill || k == Pad || k == Reactor) {
                int value = (k == Depot ? 1200 : 0) - dist2(home, c);
                for (auto enemy : enemies)
                    if (enemy->stats().damage && dist2(c, enemy->pos()) <= sq(enemy->reach()))
                        value -= 450;
                if (value > bestEconomy) {
                    softTarget = c;
                    bestEconomy = value;
                }
            }
            int rank = k == Hub || k == Rig ? 4 : k == Depot && raid ? 5 : k == Mill || k == Pad ? 3 : 2;
            if (rank > priority || (rank == priority && dist2(c, home) < dist2(b.objective, home))) {
                b.objective = c;
                priority = rank;
            }
        }
        if (priority < 0 && p.sight[drop]) {
            int best = 100000;
            for (int i = 0; i < Cells; ++i) {
                int c = eastBank() ? mirror(i) : i;
                if (!p.sight[c] && dist2(c, drop) < best) {
                    best = dist2(c, drop);
                    b.objective = c;
                }
            }
        }
    }

    int toward(int dst, int steps, int from = -1) const {
        if (!valid(from))
            from = home;
        int dx = cx(dst) - cx(from), dy = cy(dst) - cy(from);
        int span = std::max({abs(dx), abs(dy), steps});
        return cell(cx(from) + dx * steps / span, cy(from) + dy * steps / span);
    }

    // Each order aims at the requested cell or a legal approach nearby.
    // The command validator decides whether a destination is obstructed.
    void advance(const Entity &e, int goal, int verb = Sweep) {
        if (g.map.beta && goal == b.objective && e.mode == Sweep && verb == Sweep &&
            valid(e.moveTo) && dist2(e.moveTo, goal) <= 36)
            return;
        // A feint may turn around while still on the ambush line. Stop
        // the previous leg even if the new destination is already close.
        if (g.map.advanced && dist2(e.pos(), goal) <= 4 && valid(e.moveTo) &&
            dist2(e.moveTo, goal) > 9)
            g.command(s, {Stop, e.id});
        if ((e.mode == verb && valid(e.moveTo) && dist2(e.moveTo, goal) <= 9) ||
            (dist2(e.pos(), goal) <= 4 && e.mode != Attack))
            return;
        if (goal == b.objective && p.sight[goal] != 2 && !b.contacts.empty())
            goal = toward(e.pos(), 4, goal);
        if (g.command(s, {verb, e.id, goal}))
            return;
        if (g.map.advanced) {
            // At short range a five-cell fallback can point straight
            // back at the unit, trapping withdrawals beside a garrison.
            int near = -1, rank = 100000;
            scan(goal, 3, [&](int c) {
                if (p.sight[c] != 2 || !g.pass(e.kind, c))
                    return;
                int value = 12 * dist2(c, goal) + dist2(c, e.pos());
                if (value < rank) {
                    near = c;
                    rank = value;
                }
            });
            if (valid(near) && g.command(s, {verb, e.id, near}))
                return;
        }
        // A building's nearest free cell can be an enclosed courtyard.
        // Approach from our side, far enough out to gain line of sight.
        goal = toward(e.pos(), 5, goal);
        if (g.command(s, {verb, e.id, goal}))
            return;
        for (int radius : {2, 4, 8}) {
            bool sent = false;
            scan(goal, radius, [&](int c) {
                if (!sent)
                    sent = g.command(s, {verb, e.id, c});
            });
            if (sent)
                return;
        }
    }

#include "commanders.inc"

    void scout() {
        const Entity *unit = nullptr;
        for (auto e : army)
            if ((!g.map.advanced || (!op.recovering.count(e->id) && !e->resupply &&
                                     (e->kind != Jet || e->ammo))) &&
                (e->id == b.scout || (!unit && (e->kind == Scout || e->kind == Jet))))
                unit = e;
        if (!unit) {
            if (g.map.advanced)
                b.scout = 0;
            return;
        }
        b.scout = unit->id;
        if (!b.contacts.empty() && p.sight[g.map.home[b.opponent]]) {
            if (g.map.advanced && unit->hp * 2 >= unit->stats().hp) {
                if (!valid(b.explore) || p.sight[b.explore])
                    b.explore = surveyPoint(*unit);
                if (valid(b.explore)) {
                    advance(*unit, b.explore, Move);
                    return;
                }
            }
            // Avoid spending successive scouts on a known stronghold.
            if (dist2(home, unit->pos()) > 81)
                advance(*unit, toward(b.objective, 6), Move);
            return;
        }
        if (!valid(b.explore)) {
            // Cross the gap to a possible contested seam before probing
            // the opposing drop zone. Builders survey the centre first.
            b.explore = toward(expand ? cell(Width / 2, Height / 2) : b.objective, 15);
        }
        if (p.sight[b.explore] || (unit->blocked > Hz && unit->moveTo >= 0))
            b.explore = b.objective;
        advance(*unit, b.explore, Move);
    }

    void deposits() {
        int best = 100000;
        for (int i = 0; i < Cells; ++i) {
            int c = g.map.count > 2 && cy(home) >= Height / 2 ? Cells - 1 - i : i;
            if (eastBank())
                c = mirror(c);
            if (!p.sight[c] || (g.map.advanced && p.sight[c] != 2 ? g.map.tile[c] != Ore : !g.map.amount[c]))
                continue;
            // Establish the first income stream at home. Only later
            // refineries compete for the ore along our line of advance.
            int rank = dist2(home, c);
            if (count[Depot])
                rank = 3 * rank + dist2(c, b.objective);
            if (g.map.beta && count[Depot]) {
                // Pay for a new refinery only at surveyed, defensible
                // patches. Never inspect remaining ore under fog.
                int reserve = 0;
                disk(c, 3, [&](int n) {
                    if (p.sight[n] == 2)
                        reserve += std::min(3600, g.map.amount[n]);
                });
                if (reserve < 3 * p.item(Depot).cost)
                    continue;
                rank -= std::min(400, reserve / 100);
                for (auto [at, seen] : b.contacts)
                    if ((seen.second == Gun || seen.second == Hub) && dist2(at, c) <= 121)
                        rank += 600;
                for (auto v : enemies)
                    if (v->stats().damage && dist2(c, v->pos()) <= sq(v->reach() + 2))
                        rank += 300;
            }
            if (rank >= best)
                continue;
            bool served = false, near = false;
            for (auto e : buildings) {
                served |= e->kind == Depot && dist2(e->pos(), c) <= 81;
                near |= e->kind != Gun && e->ready() && dist2(e->pos(), c) <= 400;
            }
            if (!served && near) {
                best = rank;
                ore = c;
            }
        }
    }

#include "coastal_ai.inc"

    int plot(int key) {
        if (key == Pier)
            return harbor();
        int kind = p.item(key).role;
        bool forward = kind == Depot && valid(ore);
        int aim = forward ? ore : kind == Gun ? toward(b.objective, 7) : home;
        if (g.map.advanced) {
            // Keep production near the axis of advance. Place later guns
            // along the approach to the least protected expanded refinery.
            if (kind == Gun && count[Gun]) {
                int exposed = -1;
                for (auto depot : buildings)
                    if (depot->kind == Depot) {
                        int risk = dist2(home, depot->pos());
                        for (auto gun : buildings)
                            if (gun->kind == Gun && dist2(gun->pos(), depot->pos()) <= 49)
                                risk -= 400;
                        if (risk > exposed) {
                            aim = toward(b.objective, 4, depot->pos());
                            exposed = risk;
                        }
                    }
            } else if (kind == Reactor || kind == Lab || kind == Array) {
                int front = toward(b.objective, 4);
                int back = cell(2 * cx(home) - cx(front), 2 * cy(home) - cy(front));
                if (valid(back))
                    aim = back;
            } else if (kind == Camp || kind == Mill)
                aim = toward(b.objective, 5);
        }
        int best = 100000, site = -1;
        scan(aim, forward && count[Depot] ? 6 : 10, [&](int c) {
            if (!p.sight[c])
                return;
            int rank = dist2(c, aim) * 4;
            if (g.map.advanced) {
                // Never line up vital sites for a single bombardment.
                for (auto e : buildings)
                    if (e->kind == kind && dist2(e->pos(), c) < 25)
                        rank += 42;
                if (kind != Gun && !forward)
                    for (auto v : enemies)
                        if (v->stats().damage && dist2(c, v->pos()) <= sq(v->reach() + 2))
                            rank += 150;
            }
            // Avoid placing the expansion in front of its miners or
            // within the firing arc of an observed weapon.
            if (forward && count[Depot]) {
                rank += dist2(home, c) / 2;
                if (g.map.beta) {
                    // Prefer a working apron with several short routes
                    // from the seam. A refinery has three docks per edge.
                    int docks = 0;
                    disk(c, 3, [&](int n) {
                        int d = dist2(c, n);
                        if ((d == 4 || d == 5) && p.sight[n] == 2 && g.pass(Miner, n) &&
                            dist2(n, ore) < dist2(c, ore))
                            ++docks;
                    });
                    if (!docks)
                        return;
                    rank += (6 - docks) * 7;
                }
                for (auto enemy : enemies)
                    if (enemy->stats().damage && dist2(enemy->pos(), c) <= sq(enemy->reach() + 1))
                        rank += 120;
            }
            if (!forward && dist2(c, home) < 16)
                rank += 70;
            if (rank >= best)
                return;
            // Keep production exits, roads and narrow approaches usable.
            int r = p.item(key).radius;
            disk(
                c, r + 1,
                [&](int n) {
                    if (g.map.advanced && p.sight[n] != 2 &&
                        std::max(abs(cx(n) - cx(c)), abs(cy(n) - cy(c))) <= r)
                        rank = 100000;
                    if (p.sight[n] == 2 && !g.pass(Tank, n))
                        rank += 85;
                    if (p.sight[n] && g.map.tile[n] == Road)
                        rank += 8;
                },
                true);
            if (rank < best && g.canBuild(s, key, c)) {
                best = rank;
                site = c;
            }
        });
        return site;
    }

    bool order(const Entity &producer, int key) {
        const auto &d = p.item(key);
        // One shared slot for the entire base, including shipyards and airstrips.
        // Workers and mobile HQs can always restore the economy.
        const bool military = d.role != Miner && d.role != Rig;
        if (beginner && military && recruited)
            return false;
        if (budget < d.cost || !g.command(s, {Train, producer.id, 0, key}))
            return false;
        budget -= d.cost;
        recruited |= military;
        ++count[d.role];
        ++copies[d.slot];
        return true;
    }

    void foundation() {
        if (g.map.landing && !count[Hub]) {
            if (p.plan >= 0)
                g.command(s, {Scrap});
            if (auto rig = g.find(g.closest(s, Rig, home))) {
                if (!g.command(s, {Deploy, rig->id}) && !valid(rig->moveTo)) {
                    // A nearby unit may block the deployment footprint.
                    disk(rig->pos(), 6, [&](int c) {
                        if (!valid(rig->moveTo) && dist2(c, rig->pos()) > 4 && p.sight[c] == 2 &&
                            g.map.tile[c] != Ore)
                            g.command(s, {Move, rig->id, c});
                    });
                }
            } else if (!count[Rig]) {
                for (auto e : buildings)
                    if (e->kind == Mill && e->queue.empty() && order(*e, Rig))
                        break;
                if (!count[Rig])
                    budget -= p.item(Rig).cost;
            }
            return;
        }
        // Commit to the workers before spending on combat. Rapid pays
        // immediately, Expedition reserves the unpaid part of each order.
        int workers = beginner ? 2 : 1 + level + expand + std::min(count[Depot], 3);
        for (auto e : buildings)
            if (e->kind == Depot && e->ready() && e->queue.empty() && count[Miner] < workers)
                order(*e, Miner);

        // A raid that destroys the last worker must not strand a base
        // with no way to pay for its replacement.
        if ((!count[Miner] || !count[Depot]) && count[Reactor] && p.plan != Depot &&
            p.money < p.item(count[Depot] ? Miner : Depot).cost && now > 30 * Hz) {
            if (p.plan >= 0)
                g.command(s, {Scrap});
            for (auto &[id, e] : g.units)
                if (e.side == s && e.selling)
                    return;
            for (int kind : {Array, Lab, Facility, Pier, Pad, Gun, Mill, Camp})
                if (auto id = g.closest(s, kind, home); id && g.command(s, {Sell, id}))
                    return;
        }
        if (p.plan >= 0) {
            if (g.requirement(s, p.plan))
                g.command(s, {Scrap});
            else if (p.finished()) {
                if (p.item(p.plan).role == Depot)
                    deposits();
                int site = plot(p.plan);
                if (!valid(site) || !g.command(s, {Build, 0, site, p.plan}))
                    g.command(s, {Scrap});
            }
            return;
        }

        // Fund the committed scout before adding a second production line.
        if (count[Pier] && !count[Boat] && !b.nextRaid && !alarm && grid >= 0 &&
            budget < p.item(Boat).cost + p.item(Mill).cost)
            return;
        int key = -1, site = -1;
        bool air = pressure(ArmorClass::Air) > 30;
        int development = p.faction == Azure ? 317 : p.faction == Ember ? 339 : g.map.landing ? 356 : 350;
        bool fundLab = g.map.advanced && p.faction == Veil && count[Lab];
        if (fundLab)
            development = 374; // Fund the Mind lab's specialist line from the Deep well.
        int fort = p.faction == Azure ? 312 : p.faction == Ember ? 359 : 355;
        int maxDepots = 2 + expand + (level == 3);
        if (!count[Reactor] || grid < 0)
            key = Reactor;
        else if (!count[Depot])
            key = Depot;
        else if (!count[Camp])
            key = Camp;
        else if (!count[Pier] && count[Miner] && now >= b.nextRaid &&
                 (pressure(ArmorClass::Naval) || b.opening == SeaOpening::Prefer ||
                  (raid && b.opening == SeaOpening::Doctrine)) &&
                 budget >= p.item(Pier).cost && valid(site = harbor()))
            key = Pier;
        else if (!count[Mill])
            key = Mill;
        else if (air && p.faction == Azure && !copies[308])
            key = 308;
        else if (!count[Gun] && (!raid || (g.map.advanced && !count[Pier])))
            key = Gun;
        else if (g.map.advanced && pressure(ArmorClass::Heavy) >= 100 && !copies[fort] &&
                 !g.requirement(s, fort))
            key = fort;
        else if (count[Depot] < maxDepots && budget >= p.item(Depot).cost &&
                 now >= Hz * (expand ? 14 : 54 - 10 * level)) {
            deposits();
            if (valid(ore) && valid(site = plot(Depot)))
                key = Depot;
        }
        if (key < 0 && (army.size() >= 5 || budget >= 1300)) {
            if (siege && !count[Lab])
                key = Lab;
            else if ((expand || (g.map.advanced && !air && !intruder)) && !copies[development])
                key = development;
            else if (!count[Pad])
                key = Pad;
            else if (!count[Gun])
                key = Gun;
            else if (!copies[development])
                key = development;
            else if (!count[Lab])
                key = Lab;
            else if (!count[Array] && (siege || budget > 2000))
                key = Array;
            else if (count[Mill] < 2 && budget > 1700)
                key = Mill;
            else if (count[Gun] < 2 && (expand || alarm))
                key = Gun;
            else if (!copies[p.item(Facility).slot] && budget > 1400)
                key = Facility;
        }
        if (key < 0 || g.requirement(s, key))
            return;
        if (grid + p.item(key).watts < 0) {
            key = Reactor;
            site = -1;
        }
        int price = p.item(key).cost;
        if (budget < price) {
            // Save for essential infrastructure while continuing to fight
            // if a scouting party has reached our base.
            if (!count[Mill] || !count[Depot] || grid < 0 || (army.size() >= 7 && !alarm))
                budget -= price;
            return;
        }
        if (key == Depot && !count[Depot])
            deposits();
        if (!valid(site))
            site = plot(key);
        if (!valid(site))
            return;
        if (g.command(s, {g.map.landing ? Commission : Build, 0, site, key}))
            budget -= price;
    }

    // Evaluate the actual fleet cards against the recent armor mix. Include
    // some structure damage even before finding a base. Duplicate weapons
    // become less attractive to avoid an army of single-purpose counters.
    int fit(const Spec &d) const {
        int weight = siege ? 180 : 70;
        // A charge may destroy a structure in one hit, but getting
        // through a defensive line is harder than firing over it.
        auto value = [&](ArmorClass armor) {
            int pct = effectiveness(d, armor);
            return d.ability == Sapper ? std::min(135, pct) : pct;
        };
        int sum = weight * value(ArmorClass::Fortified);
        for (int i = 0; i < int(b.threat.size()); ++i) {
            int amount = b.threat[i];
            sum += amount * value(ArmorClass(i));
            weight += amount;
        }
        int rate = d.damage * (d.ability == Volley ? 2 : 1) * Hz / d.delay;
        int score = (level + 1) * std::min(220, sum / weight) + 2 * rate + d.hp / 6 +
                    d.range * (siege ? 15 : 7) - d.cost / 5;
        if (raid) {
            // After two fast strikers, buy an armored core that can
            // hold the retreat route while the wing raids the miners.
            if (!g.map.advanced || fastStrikers < 2)
                score += d.speed * 2 + (g.map.advanced && d.speed >= 40 && (d.targets & Site) ? 45 : 0);
            else
                score += 2 * std::min(d.hp / 7, 85) - (d.speed >= 40 && !(d.targets & Site) ? 45 : 0);
        }
        // Reward sustainable fire per credit as well as raw damage.
        score += std::min(80, rate * 350 / d.cost);
        if (d.range < 4)
            score -= 120;
        if (d.targets & Site)
            score += 45;
        if (g.map.advanced) {
            // Long-range disruption protects Veil's fragile light hulls.
            if (d.range >= 8 && (d.ability == Jammer || d.ability == Scramble))
                score += 50;
            if (d.role == Heavy && !count[Heavy] && count[Lab])
                score += 180;
            if (siege && (d.ability == SiegeFire || d.ability == Barrage))
                score += 180;
            if (expand && (d.ability == HoldFast || d.ability == Guard))
                score += 80;
            // Buy the first missing counter promptly, then leave room
            // for generalists when the observed threat has faded.
            for (auto type : {ArmorClass::Air, ArmorClass::Heavy, ArmorClass::Naval}) {
                if (pressure(type) < 70 || effectiveness(d, type) < 100)
                    continue;
                if (counters[int(type)] < 1 + pressure(type) / 200)
                    score += 105;
            }
        }
        return score - 34 * copies[d.slot];
    }

    void train() {
        if (p.count >= 62 || !count[Depot] || !count[Miner])
            return;
        if (beginner) {
            if (army.size() + ships.size() + auxiliaries.size() >= 16)
                return;
            // Share sparse orders between factories instead of always feeding the oldest one.
            if (!buildings.empty())
                std::rotate(buildings.begin(), buildings.begin() + (now / BeginnerInterval) % buildings.size(),
                            buildings.end());
        }
        auto specialist = [](const Spec &d) { return d.damage && (d.range < 4 || d.ability == Sapper); };
        int escort = 0, close = 0;
        for (auto unit : army) {
            if (g.map.advanced) {
                fastStrikers += unit->kind != Jet && unit->stats().speed >= 40;
                for (auto type : {ArmorClass::Air, ArmorClass::Heavy, ArmorClass::Naval})
                    counters[int(type)] += effectiveness(unit->stats(), type) >= 100;
            }
            if (specialist(unit->stats()))
                ++close;
            else
                ++escort;
        }
        for (auto e : buildings)
            for (int key : e->queue)
                close += specialist(p.item(key));
        for (auto e : buildings)
            if (e->kind == Pier && e->ready() && e->queue.empty())
                commissionShip(*e);
        if (count[Pier] && !count[Boat] && !b.nextRaid && !alarm)
            return;
        for (auto e : buildings) {
            if (!e->ready() || !e->queue.empty() ||
                (e->kind != Mill && e->kind != Camp && e->kind != Pad))
                continue;
            if (g.map.advanced && count[Lab] && !count[Heavy] &&
                !alarm && !intruder && count[Mill] && army.size() >= 4 &&
                budget < p.item(Heavy).cost + (e->kind == Mill ? 0 : p.item(Scout).cost))
                continue; // Reserve the first heavy unit before filling additional production lines.
            if (recruitAuxiliary(*e)) {
                ++b.built;
                continue;
            }
            if (g.map.advanced && e->kind == Pad && !intruder &&
                count[Jet] >= std::max(1, int(army.size()) / 6))
                continue;
            int key = -1, best = -100000;
            for (int k : roster(p.faction, true)) {
                const auto &d = p.item(k);
                if (d.producer != e->kind || d.cost > budget || !d.damage)
                    continue;
                // Only attach a demolition specialist to a full escort.
                if (specialist(d) && (escort < (close + 1) * 7 || alarm))
                    continue;
                int score = fit(d);
                if (g.adaptiveAI && !beginner) {
                    // Support an established column with one long-range
                    // piercer. A queued gun also counts toward the limit.
                    if (d.role == Tank && d.ability == Penetrate && d.range >= 8 && !copies[d.slot] &&
                        army.size() >= 4)
                        score += 190;
                    // A recent sighting can outlast a single decision.
                    // Prioritise aircraft that can hit the raider at sea.
                    if (d.role == Jet && (d.targets & Hull) && pressure(ArmorClass::Naval) > 25)
                        score += 125;
                }
                // Avoid starving the armor line with premium infantry.
                // A cheap piercer can screen a foundry against heavy armor.
                if (g.map.beta && d.role == Scout && count[Mill] &&
                    d.cost > p.item(Tank).cost && budget < d.cost + p.item(Heavy).cost)
                    score -= 220;
                if (g.map.beta && d.ability == Penetrate && pressure(ArmorClass::Heavy) > 60 &&
                    d.cost <= p.item(Tank).cost)
                    score += 150;
                if (intruder && d.range >= 6 && (d.targets & Hull)) {
                    score += effectiveness(d, ArmorClass::Naval) + d.range * 10;
                    if (g.map.advanced && d.range >= intruder->reach())
                        score += 140;
                }
                if (score > best && !g.requirement(s, k)) {
                    key = k;
                    best = score;
                }
            }
            if (key >= 0 && order(*e, key)) {
                ++b.built;
                close += specialist(p.item(key));
            }
        }
    }

    void support() {
        if (g.map.advanced) {
            triage();
            jointTarget();
        }
        int damage = 0;
        const Entity *hurt = nullptr;
        for (auto e : buildings) {
            if (!e->ready() || e->hp == e->stats().hp)
                continue;
            if (!e->repairing && budget >= 150)
                g.command(s, {Service, e->id});
            if (e->stats().hp - e->hp > damage) {
                hurt = e;
                damage = e->stats().hp - e->hp;
            }
        }
        if (hurt && damage > 120 && budget > 100 && !p.pulse && g.command(s, {Repair, 0, hurt->pos()}))
            budget -= 100;
        if (enemies.empty())
            return;
        const Entity *target = nullptr;
        int best = 0;
        for (auto e : enemies) {
            int score = e->kind == Hub || e->kind == Rig ? 6 : e->kind == Gun ? 4 : e->stats().damage ? 2 : 1;
            if (score > best) {
                best = score;
                target = e;
            }
        }
        if (target && (best >= 4 || enemies.size() >= 3)) {
            if (g.map.advanced && priorityTarget && b.launch)
                target = priorityTarget;
            if (!p.salvo && count[Pad])
                g.command(s, {Salvo, 0, target->pos()});
            if (p.charge >= 60 * Hz)
                g.command(s, {Ultimate, 0, target->pos()});
        }
    }

    void combat() {
        int size = int(army.size());
        int threshold = (raid ? 8 : siege ? 13 : 11) - level;
        int opening = (level == 1 ? 77 : level == 2 ? 46 : 32) + (raid ? -14 : siege || expand ? 11 : 0);
        if (g.map.advanced && raid && ships.empty()) {
            // Do not commit unsupported light infantry to a hidden gun
            // line. Wait for armor if there is no offshore fire support.
            threshold += 2;
            opening += 7;
        }
        // Commit the column while the fleet can cover its approach.
        if (raid)
            for (auto ship : ships)
                if (ship->stats().damage && dist2(ship->pos(), g.map.home[b.opponent]) <= 196)
                    opening = std::min(opening, 45);
        if (g.map.advanced && !beginner)
            checkAttack();
        if (b.launch && (size == 0 || (size < 3 && now < Hz * 160))) {
            b.launch = b.column = 0;
            b.regroup = now + 8 * Hz;
        }
        if (!b.launch && now >= b.regroup && now >= opening * Hz &&
            (size >= threshold || (size >= 3 && now > 120 * Hz) || (size && now >= 160 * Hz))) {
            b.rally = toward(b.objective, 7);
            b.launch = now + (raid ? 3 : 6) * Hz;
            ++b.waves;
            if (g.map.advanced && !beginner)
                planAttack();
        }
        bool attack = b.launch && now >= b.launch;
        bool scouting = !attack && !alarm && (!g.map.advanced || !b.launch);
        if (scouting)
            scout();
        if (attack) {
            // Keep reinforcements in reserve until a group can leave
            // together. Use the last friendly member, never World::nextId.
            int ready = 0;
            for (auto e : army)
                ready += e->id > b.column;
            if (!b.column || (!beginner && ready >= 5) || (ready && now >= b.regroup)) {
                if (b.column)
                    ++b.waves;
                if (g.map.beta)
                    releaseColumn(b.column);
                if (beginner) {
                    int released = 0;
                    for (auto e : army)
                        if (e->id > b.column && ++released <= 4)
                            b.column = e->id;
                } else
                    b.column = army.back()->id;
                b.regroup = now + Hz * (beginner ? 45 : 16);
                if (g.map.advanced && !beginner)
                    op.strength = size;
            }
        }
        int fighting = 0;
        for (auto e : army) {
            if (scouting && e->id == b.scout)
                continue;
            bool marching = attack && e->id <= b.column;
            bool intercept = intruder && dist2(home, intruder->pos()) <= 256 &&
                             g.canHit(*e, *intruder) && (e->kind == Jet || dist2(home, e->pos()) < 144);
            auto threat = alarm ? alarm : raider;
            bool defend = threat && g.canHit(*e, *threat) &&
                          (!marching || dist2(home, e->pos()) < 144);
            if (g.map.advanced && !beginner && maneuvers(*e, marching, defend || intercept))
                continue;
            const Entity *target = nullptr;
            int best = -100000;
            for (auto v : enemies) {
                int d = dist2(e->pos(), v->pos());
                bool sortie = v == priorityTarget && e->kind == Jet &&
                              (marching || (b.launch && now >= b.launch - 2 * Hz));
                if ((!sortie && d > sq(e->reach() + (marching || defend ? 4 : 0))) || !g.canHit(*e, *v))
                    continue;
                int score = effectiveness(e->stats(), armorClass(v->stats(), v->air > 0)) - d;
                if (v == priorityTarget)
                    score += sortie ? d + 150 : 90;
                score += supportFire(*v);
                if (v->stats().damage)
                    score += 80;
                if (v->kind == Hub || v->kind == Rig)
                    score += 100;
                if (intercept && v == intruder)
                    score += 240;
                if (raid && (v->kind == Miner || v->kind == Depot) &&
                    (!g.map.advanced || e->kind == Jet ||
                     std::find(op.wing.begin(), op.wing.end(), e->id) != op.wing.end()))
                    score += 170;
                if (level > 1)
                    score += (v->stats().hp - v->hp) * 100 / v->stats().hp;
                if (score > best) {
                    target = v;
                    best = score;
                }
            }
            if (target) {
                ++fighting;
                commit(*e, *target);
                if (g.map.advanced && e->rank && !e->veteranCooldown &&
                    dist2(e->pos(), target->pos()) <= sq(e->reach() + 1))
                    g.command(s, {Veteran, e->id});
                if (e->mode != Attack || e->focus != target->id)
                    g.command(s, {Attack, e->id, 0, target->id});
            } else if (intercept)
                g.command(s, {Attack, e->id, 0, intruder->id});
            else if (defend)
                advance(*e, threat->pos());
            else if (marching)
                advance(*e, b.objective);
            else if (!beginner && (b.launch || (g.map.advanced && b.regroup > now)))
                advance(*e, b.rally);
        }
        if (fighting >= 3 && !p.boost)
            g.command(s, {Boost});
    }
};
} // namespace

void World::ai(int s) {
    int level = botLevel(s);
    if (!level)
        return;
    int cadence = level == Beginner ? 3 * Hz : level == 1 ? 32 : level == 2 ? 18 : 10;
    // Opposing banks start together. Keep the old seven-tick head start
    // for Classic duel playback only. Large teams still stagger lanes.
    int lane = map.count > 2 ? s % ((map.count + 1) / 2) : map.advanced ? 0 : s;
    if ((tick + lane * 7) % cadence)
        return;
    AiTurn turn(*this, s, level);
    turn.observe(cadence);
    turn.objective();
    if (turn.b.opponent < 0)
        return;
    turn.foundation();
    // Stagger seats as usual. Deriving the slot from simulation ticks also
    // preserves the schedule after loading a save or joining via replay.
    bool defendOnly = turn.beginner && tick < BeginnerGrace;
    if (!defendOnly)
        turn.support();
    if (!turn.beginner || (tick >= 30 * Hz && (tick + lane * 7) % BeginnerInterval == 0))
        turn.train();
    if (defendOnly)
        return;
    turn.combat();
    turn.navy();
    turn.assignment();
}
