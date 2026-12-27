#include "sim.hpp"
#include "catalog.hpp"
#include <sstream>
#include <limits>
#include <stdexcept>
#include <utility>
namespace tide {
#include "roster.inc"
int cx(int c) {
    return c % Width;
}
int cy(int c) {
    return c / Width;
}
int cell(int x, int y) {
    return x >= 0 && y >= 0 && x < Width && y < Height ? x + y * Width : -1;
}
int dist2(int a, int b) {
    int x = cx(a) - cx(b), y = cy(a) - cy(b);
    return x * x + y * y;
}
static int wx(int c) {
    return cx(c) * U + U / 2;
}
static int wy(int c) {
    return cy(c) * U + U / 2;
}
static int sq(int x) {
    return x * x;
}
static int gap(int x, int y, int a, int b) {
    return sq(x - a) + sq(y - b);
}
static bool dry(int t) {
    return t != Rock && t != Water && t != Forest;
}
const char *terrainName(int t) {
    static const char *names[] = {"Grass", "Water", "Sand", "Road", "Cliff", "Pines", "Crystal"};
    return names[t];
}
template <class F> static void disk(int c, int r, F fn, bool square = false) {
    for (int y = -r; y <= r; ++y)
        for (int x = -r; x <= r; ++x) {
            int i = cell(cx(c) + x, cy(c) + y);
            if (valid(i) && (square || x * x + y * y <= r * r))
                fn(i);
        }
}
// Resolve tied path and exit choices from the commanding bank's
// perspective. A fixed north-west scan favors one bank at chokepoints.
template <class F> static void orientedDisk(const Map &m, int s, int at, int r, F fn) {
    if (m.beta && m.count == 2 && cx(m.home[s]) > cx(m.home[1 - s])) {
        auto mirror = [](int c) { return cell(Width - 1 - cx(c), cy(c)); };
        disk(mirror(at), r, [&](int c) { fn(mirror(c)); });
    } else if (m.count > 2 && cy(m.home[s]) >= Height / 2)
        disk(Cells - 1 - at, r, [&](int c) { fn(Cells - 1 - c); });
    else
        disk(at, r, fn);
}
Map Map::breakwater() {
    static const char coastData[] =
#include "breakwater.inc"
        ;
    Map m;
    if (!m.decode(coastData))
        throw std::runtime_error("Invalid Breakwater Bay data");
    return m;
}
Map Map::coast() {
    Map m;
    for (int c = 0; c < Cells; c++) {
        int x = std::min(cx(c), Width - 1 - cx(c)), y = cy(c);
        int shore = x < 4 ? 11 - x / 2 : x < 16 ? 8 : x < 20 ? 7 : x < 24 ? 9 : x < 28 ? 10 : 8;
        int t = y < shore ? Water : y <= shore + 1 ? Sand : Grass;
        if (y >= 15 && y <= 16)
            t = Road;
        if ((x == 12 || x == 13) && y > 16 && y < 32)
            t = Road;
        if ((sq(x - 24) + sq(y - 24) < 26) || (x < 6 && y >= 24 && y < 30) || (y > 37 && x > 26))
            t = Rock;
        if ((sq(x - 18) + sq(y - 19) < 6) || (sq(x - 7) + sq(y - 34) < 26) || (sq(x - 30) + sq(y - 12) < 5) ||
            (sq(x - 18) + sq(y - 35) < 8) || (x < 3 && y > 18 && y < 23))
            t = Forest;
        if (sq(x - 4) + sq(y - 18) <= 4 || sq(x - 25) + sq(y - 13) <= 3 || sq(x - 15) + sq(y - 27) <= 5 ||
            sq(x - 31) + sq(y - 32) <= 6)
            t = Ore;
        m.tile[c] = t;
        m.amount[c] = t == Ore ? 3600 : 0;
    }
    m.home[0] = cell(11, 13);
    m.home[1] = cell(52, 13);
    return m;
}
int Map::offset(int c, int x, int y) const {
    return cell(cx(c) + (cx(c) >= Width / 2 ? -x : x), cy(c) + (count > 2 && cy(c) >= Height / 2 ? -y : y));
}
#include "operations.inc"
#include "specialists.inc"
#include "flight.inc"
#include "arena.inc"
#include "streets.inc"
#include "regions.inc"
World::World(const Map &m, int bot, bool adaptive, bool lanes)
    : map(m), start(m), difficulty(bot), streets(lanes && m.region) {
    if (unsigned(m.region) >= RegionCount)
        throw std::invalid_argument("Unknown region");
    if (m.count < 2 || m.count > MaxPlayers)
        throw std::invalid_argument("Player count out of bounds");
    if (!m.environment.valid() || ((m.beta || m.environment.tactical) && !m.advanced))
        throw std::invalid_argument("Invalid weather or rules");
    for (int s = 0; s < m.count; ++s) {
        if (adaptive && m.beta && botLevel(s) > 0 && botLevel(s) < Beginner)
            adaptiveAI = true;
        players[s].faction = m.crews[s];
        auto add = [&](int k, int x, int y) { create(s, k, m.offset(m.home[s], x, y)); };
        if (m.landing) {
            add(Rig, 0, 0);
            add(Scout, 1, 3);
            add(Scout, 0, 4);
            add(Tank, -1, 3);
            players[s].money = 5700;
            continue;
        }
        add(Hub, 0, 0);
        add(Depot, -4, 0);
        add(Camp, 4, 0);
        add(Reactor, 3, 4);
        add(Miner, -4, 3);
        add(Scout, 1, 3);
        add(Scout, 0, 4);
        add(Tank, -1, 3);
    }
    for (auto &[c, object] : m.placements) {
        int type = fieldRole(object.slot);
        if (type < 0)
            walls[c] = -1;
        else
            create(object.side, object.slot, c);
    }
    if (map.advanced)
        crossings();
    if (map.region)
        seedLocals();
    recalc();
    survey();
}
Entity *World::find(int id) {
    auto i = units.find(id);
    return i == units.end() ? nullptr : &i->second;
}
const Entity *World::find(int id) const {
    auto i = units.find(id);
    return i == units.end() ? nullptr : &i->second;
}
void World::placeBlock(const Entity &e, int id) {
    disk(e.pos(), e.stats().radius, [&](int i) { walls[i] = id; }, true);
    flow.clear();
}
int World::create(int s, int key, int p, bool built) {
    if (!active(s))
        return 0;
    const auto &d = players[s].item(key);
    int k = d.role;
    if (!d.slot || !valid(p))
        return 0;
    Entity e;
    e.id = nextId++;
    e.kind = k;
    e.side = s;
    e.skin = d.slot;
    e.x = e.oldX = wx(p);
    e.y = e.oldY = wy(p);
    e.hp = d.hp;
    e.dx = cx(map.home[s]) >= Width / 2 ? -U : U;
    if (map.advanced)
        e.ammo = e.ammoCapacity();
    if (e.fixedWing())
        e.orbit = p;
    e.aimX = e.x + e.dx;
    e.aimY = e.y;
    if (!built) {
        e.duration = e.work = map.landing ? std::clamp(d.build / 4, 15, 50) : d.build;
        e.hp = e.hp / 4;
    }
    if (e.building())
        placeBlock(e, e.id);
    if (k == Miner)
        e.mode = Harvest;
    units.emplace(e.id, e);
    ++players[s].deployed;
    players[s].count++;
    if (metrics)
        ++(*metrics)[e.skin].deployed;
    return e.id;
}
bool World::pass(int k, int c) const {
    if (!valid(c))
        return false;
    if (k == Jet)
        return true;
    if (map.advanced) {
        if (wrecks[c])
            return false;
        if (bridges[c])
            return !walls[c] && ((bridges[c] < 0) == (k == Boat));
    }
    return !walls[c] && (k == Boat ? map.tile[c] == Water : dry(map.tile[c]));
}
bool World::canBuild(int s, int key, int c) const {
    if (eliminated(s))
        return false;
    const auto &d = players[s].item(key);
    if (d.faction != players[s].faction)
        return false;
    int k = d.role;
    if (!valid(c) || k <= Hub || k >= Miner)
        return false;
    int r = d.radius;
    if (cx(c) < r || cy(c) < r || cx(c) >= Width - r || cy(c) >= Height - r)
        return false;
    bool near = false, legal = true, shore = false, extension = false;
    for (auto &p : units) {
        const Entity &e = p.second;
        if (e.side == s && e.building() && e.ready() && e.kind != Gun) {
            int d2 = dist2(c, e.pos());
            near |= d2 <= 81;
            extension |= k == Depot && d2 <= 196;
        }
        if (!e.building() && !e.carrier && (e.kind != Jet || !e.air) && abs(cx(e.pos()) - cx(c)) <= r &&
            abs(cy(e.pos()) - cy(c)) <= r)
            legal = false;
    }
    disk(
        c, r,
        [&](int i) {
            int t = map.tile[i];
            if (!players[s].sight[i] || walls[i] || (map.advanced && (bridges[i] || wrecks[i])) ||
                (k == Pier ? t != Water : !dry(t) || t == Ore))
                legal = false;
            if (k == Pier)
                disk(i, 1, [&](int n) {
                    if (dry(map.tile[n]))
                        shore = true;
                });
        },
        true);
    if (legal && !near && extension)
        disk(c, 6, [&](int i) { near |= players[s].sight[i] && map.amount[i] > 0; });
    return near && legal && (k != Pier || shore);
}
static int weatherRange(int base, int loss) {
    // Round to the nearest cell and keep contact at close quarters.
    return loss && base > 2 ? std::max(2, (base * (100 - loss) + 50) / 100) : base;
}
bool World::visible(int s, const Entity &e) const {
    if (!active(s) || e.carrier)
        return false;
    if (allied(s, e.side))
        return true;
    if (players[s].sight[e.pos()] != 2)
        return false;
    bool submerged = map.advanced && e.submarine();
    if ((!e.hidden && !submerged) || e.marked || e.shooting)
        return true;
    for (auto &[id, observer] : units)
        if (allied(observer.side, s) && observer.ready() && !observer.disabled) {
            auto a = observer.stats().ability;
            bool detects = a == Detector || a == Reveal || (a == Hunter && e.kind == Boat);
            if (submerged && !detects && observer.kind != Boat && observer.kind != Pier)
                continue;
            int r = detects && (!observer.building() || players[observer.side].powered())
                        ? observer.stats().sight
                    : submerged ? (observer.kind == Pier && players[observer.side].powered() ? 6 : 3)
                                : 2;
            r = weatherRange(r, radarPenalty);
            if (dist2(observer.pos(), e.pos()) <= r * r)
                return true;
        }
    return false;
}
bool World::radarVisible(int s, const Entity &e) const {
    return visible(s, e) && (allied(s, e.side) || radar.empty() || radar[s][e.pos()]);
}
void World::recalc() {
    for (auto &p : players)
        p.load = p.power = p.count = 0;
    for (auto &pair : units) {
        auto &e = pair.second;
        auto &p = players[e.side];
        p.count++;
        if (!e.ready())
            continue;
        int n = e.stats().watts;
        if (n > 0)
            p.power += n;
        else
            p.load -= n;
    }
}
void World::survey() {
    sightPenalty = radarPenalty = 0;
    if (map.advanced && map.environment.tactical) {
        static_assert(Hz == envHz);
        const auto sky = conditionsAt(map.environment, tick);
        // Storm rain is already included in rain. Darkness affects optics
        // but not electronics, while electrical storms hit radar hardest.
        sightPenalty = std::min(45, (12 * sky.rain + 10 * sky.storm + 40 * sky.fog +
                                     32 * sky.dust + 10 * sky.dark + 500) / 1000);
        radarPenalty = (16 * sky.rain + 39 * sky.storm + 24 * sky.dust + 500) / 1000;
    }
    // Radar never exposes contacts outside line of sight. Only keep a
    // separate coverage mask when the useful signal range is shorter.
    radar.resize(radarPenalty > sightPenalty ? map.count : 0);
    // Build a union in the first member's buffer. Team membership is
    // fixed at launch, so remembered terrain is shared as well.
    int leader[MaxPlayers]{};
    for (int s = 0; s < map.count; ++s) {
        leader[s] = s;
        for (int k = 0; k < s; ++k)
            if (allied(s, k)) {
                leader[s] = k;
                break;
            }
        if (leader[s] == s) {
            if (!radar.empty())
                radar[s].fill(0);
            for (auto &n : players[s].sight)
                n = std::min<unsigned char>(1, n);
        }
    }
    for (auto &a : units) {
        const auto &u = a.second;
        if (u.carrier)
            continue;
        int team = leader[u.side], range = u.ready() ? u.stats().sight : 3;
        auto reveal = [&](auto &f, int r) {
            for (int y = std::max(0, cy(u.pos()) - r); y <= std::min(Height - 1, cy(u.pos()) + r); ++y) {
                int dx = 0;
                while (sq(dx + 1) + sq(y - cy(u.pos())) <= r * r)
                    dx++;
                int lo = y * Width + std::max(0, cx(u.pos()) - dx),
                    hi = y * Width + std::min(Width - 1, cx(u.pos()) + dx);
                std::fill(f.begin() + lo, f.begin() + hi + 1, 2);
            }
        };
        reveal(players[team].sight, weatherRange(range, sightPenalty));
        if (!radar.empty())
            reveal(radar[team], weatherRange(range, radarPenalty));
    }
    for (int s = 0; s < map.count; ++s)
        if (leader[s] != s) {
            players[s].sight = players[leader[s]].sight;
            if (!radar.empty())
                radar[s] = radar[leader[s]];
        }
}
int World::closest(int s, int k, int p) const {
    int id = 0, best = 99999;
    for (auto &[i, e] : units)
        if (e.kind == k && e.side == s && e.ready() && dist2(p, e.pos()) < best) {
            best = dist2(p, e.pos());
            id = i;
        }
    return id;
}

static void resetRoute(Entity &u) {
    u.pace = u.yieldUntil = 0;
    u.shelter = -1;
    u.blocked = 0;
    u.routeGoal = -1;
    u.bestDistance = Cells;
    u.stalledTicks = 0;
    u.detour.clear();
}
static void beginLeg(Entity &u, Order o) {
    resetRoute(u);
    if (o.verb != Stop)
        u.entrenched = 0;
    if (u.fixedWing()) {
        u.extend = u.strip = 0;
        u.orbit = o.verb == Stop ? -1 : o.at;
    }
    bool march = o.verb == Move || o.verb == Sweep;
    u.facing = march ? ((o.arg % PaceUnit) >> 1) - 1 : -1;
    u.pace = march ? o.arg / PaceUnit : 0;
    u.mode = o.verb;
    u.moveTo = o.verb == Stop ? -1 : o.at;
    u.focus = 0;
}
static void nextLeg(Entity &u) {
    if (!valid(u.moveTo) && !u.waypoints.empty()) {
        beginLeg(u, u.waypoints.front());
        u.waypoints.erase(u.waypoints.begin());
    }
}
#include "warfare.inc"
#include "formation.inc"
bool Order::sane() const {
    if (verb < Move || verb > AttackLocal || who < 0 || who >= 10000000 || !valid(at) || arg < 0 ||
        arg >= 10000000)
        return false;
    if (verb == Move || verb == Sweep)
        return arg <= 17 || (arg % PaceUnit <= 17 && arg / PaceUnit >= 8 && arg / PaceUnit <= 96);
    if (verb == Resequence)
        return at >= 1 && at < 6 && arg >= 1 && arg < 6 && arg != at;
    if (verb == AttackLocal)
        return arg > 0 && arg <= Cells * 2;
    if (verb == SetStance)
        return arg <= HoldFire;
    if (verb == Escort || verb == Occupy)
        return arg != 0 && who != arg;
    return verb < GuardArea || !arg;
}
bool World::command(int s, Order o) {
    if (winner != -1 || eliminated(s) || !o.sane())
        return false;
    auto &p = players[s];
    auto u = find(o.who);
    const Order issued = o;
    auto target = find(o.arg);
    if (o.verb == AttackLocal) {
        target = focusTarget(-o.arg);
        if (!target)
            return false;
        o.verb = Attack;
    }
    if (map.advanced && u && u->ammoCapacity() && !u->ammo &&
        (o.verb == Move || o.verb == Attack || o.verb == Sweep))
        return false;
    if ((o.verb == Move || o.verb == Sweep) &&
        ((!map.advanced && o.arg > AppendWaypoint) || (!map.beta && o.arg > 17)))
        return false;
    if (o.verb >= SetStance) {
        if (!map.advanced || !u || u->side != s || !u->ready() || u->disabled || !assignment(*u, o))
            return false;
        if (!updating)
            journal.push_back({tick, s, issued});
        return true;
    }
    switch (o.verb) {
    case Resequence: {
        if (!u || u->side != s || !u->ready() || !u->building() || o.at >= int(u->queue.size()) ||
            o.arg >= int(u->queue.size()))
            return false;
        int key = u->queue[o.at];
        u->queue.erase(u->queue.begin() + o.at);
        u->queue.insert(u->queue.begin() + o.arg, key);
        break;
    }
    case Commission:
        if (!map.landing || !p.item(o.arg).site() || p.plan != -1 || requirement(s, o.arg))
            return false;
        p.plan = o.arg;
        p.progress = p.held = 0;
        break;
    case Hold:
        if (o.who) {
            if (!u || u->side != s || u->queue.empty())
                return false;
            u->pause ^= 1;
        } else {
            if (p.plan < 0 || p.finished())
                return false;
            p.held ^= 1;
        }
        break;
    case Scrap:
        if (p.plan < 0)
            return false;
        p.money += p.funded();
        p.plan = -1;
        p.progress = p.held = 0;
        break;
    case Build:
        if (p.count >= SideLimit || !canBuild(s, o.arg, o.at) || requirement(s, o.arg))
            return false;
        if (map.landing) {
            if (p.plan != o.arg || !p.finished())
                return false;
            p.plan = -1;
            p.progress = 0;
        } else {
            if (p.money < p.item(o.arg).cost)
                return false;
            p.money -= p.item(o.arg).cost;
        }
        create(s, o.arg, o.at, false);
        break;
    case Deploy:
        if (!u || u->side != s || !u->ready() || u->disabled)
            return false;
        if (u->kind == Rig) {
            if (!canDeploy(*u))
                return false;
            morph(*u, Hub);
            u->created = 1;
            u->duration = u->work = 48;
            u->skin = fleetSlot(p.faction, Hub);
            placeBlock(*u, u->id);
        } else if (u->kind == Hub && map.landing) {
            if (p.plan != -1 || (map.advanced && passengers(u->id)))
                return false;
            placeBlock(*u, 0);
            morph(*u, Rig);
            u->skin = fleetSlot(p.faction, Rig);
        } else if (u->kind == Scout && u->stats().ability == HoldFast) {
            u->entrenched ^= 1;
            u->moveTo = -1;
            u->mode = Stop;
            u->focus = 0;
        } else
            return false;
        recalc();
        break;
    case Service:
    case Sell:
        if (!u || u->side != s || !u->ready() || !u->building())
            return false;
        if (o.verb == Service) {
            if (u->hp >= u->stats().hp)
                return false;
            u->repairing ^= 1;
        } else {
            if (u->kind == Hub || (map.advanced && passengers(u->id)))
                return false;
            if (map.landing)
                p.money += u->paid(p);
            else
                for (auto k : u->queue)
                    p.money += p.item(k).cost;
            u->queue.clear();
            u->selling = 24;
            u->repairing = 0;
            recalc();
        }
        break;
    case Board:
        if (!u || !target || u->side != s || target->side != s || !u->stats().infantry() || !u->ready() ||
            !target->ready() || u == target || target->stats().seats <= passengers(target->id))
            return false;
        u->mode = Board;
        u->moveTo = -1;
        u->focus = target->id;
        u->entrenched = 0;
        break;
    case Unload:
        if (!u || u->side != s || !u->ready() || u->disabled || !unload(*u))
            return false;
        break;
    case ReturnToBase: {
        if (!u || u->side != s || u->kind != Jet || !u->ready() || !target || target->kind != Pad ||
            target->side != s || !target->ready())
            return false;
        if (!u->air && dist2(u->pos(), target->pos()) <= 16) {
            u->mode = Stop;
            u->focus = u->strip = u->extend = 0;
            u->moveTo = -1;
            break;
        }
        int spot = parking(*u, *target);
        if (spot < 0)
            return false;
        u->mode = u->fixedWing() ? ReturnToBase : Move;
        u->strip = u->fixedWing() ? target->id : 0;
        u->extend = u->focus = 0;
        u->moveTo = spot;
        break;
    }
    case Capture:
        if (!u || !target || !u->ready() || u->side != s || u->kind != Tech || allied(target->side, s) ||
            !target->building() || !target->ready() || !visible(s, *target) || p.count >= SideLimit ||
            (map.advanced && passengers(target->id)))
            return false;
        if (u->mode != Capture || u->focus != target->id)
            u->captureTicks = 0;
        u->mode = Capture;
        u->focus = target->id;
        u->moveTo = -1;
        break;
    case Ultimate: {
        int source = closest(s, Array, o.at);
        if (!source || find(source)->disabled || !p.powered() || p.charge < 60 * Hz || p.sight[o.at] != 2)
            return false;
        p.charge = 0;
        auto caster = find(source);
        auto &rules = doctrines[p.faction];
        for (int n = 0; n < rules.strikes; n++) {
            int x = wx(o.at) + (n ? ((n * 5) % 7 - 3) * U : 0),
                y = wy(o.at) + (n ? ((n * 3) % 7 - 3) * U : 0);
            x = std::clamp(x, U / 2, Width * U - U / 2);
            y = std::clamp(y, U / 2, Height * U - U / 2);
            int delay = rules.delay + n * 7;
            shots.push_back({caster->x, caster->y, x, y, delay, delay, rules.damage, s, 0, Array, caster->id,
                             caster->skin});
        }
        break;
    }
    case Salvo:
        if (p.salvo || p.sight[o.at] != 2 || !p.powered() || !closest(s, Pad, o.at))
            return false;
        p.salvo = 42 * Hz;
        for (int n = -1; n <= 1; n++) {
            int c = cell(std::clamp(cx(o.at) + n, 0, Width - 1), cy(o.at));
            shots.push_back({wx(c) - U * 2, wy(c) - U, wx(c), wy(c), 25 + n * 4, 25 + n * 4, 150, s, 0, Pad});
        }
        break;
    case Boost:
        if (p.boost || !p.powered())
            return false;
        p.boost = 32 * Hz;
        p.rush = 8 * Hz;
        break;
    case Repair: {
        if (p.pulse || !p.powered() || p.sight[o.at] != 2 || p.money < 100)
            return false;
        bool hit = false;
        for (auto &[id, v] : units)
            if (allied(v.side, s) && v.ready() && v.hp < v.stats().hp && dist2(o.at, v.pos()) <= 25) {
                v.hp = std::min(v.stats().hp, v.hp + v.stats().hp / 3);
                hit = true;
            }
        if (!hit)
            return false;
        p.pulse = 18 * Hz;
        p.money -= 100;
        effects.push_back({wx(o.at), wy(o.at), 0, 3});
        break;
    }
    default:
        if (!u || u->side != s || !u->ready())
            return false;
        if (o.verb == Train) {
            if (p.item(o.arg).role < Miner || p.item(o.arg).producer != u->kind ||
                (requirement(s, o.arg) != nullptr) || (!map.landing && p.money < p.item(o.arg).cost) ||
                u->queue.size() >= 6 || p.count >= SideLimit)
                return false;
            if (!map.landing)
                p.money -= p.item(o.arg).cost;
            u->queue.push_back(o.arg);
        } else if (o.verb == Cancel) {
            if (u->queue.empty())
                return false;
            auto entry = std::prev(u->queue.end());
            if (o.arg) {
                const auto wanted = p.item(o.arg).slot;
                auto match = std::find_if(u->queue.rbegin(), u->queue.rend(),
                                          [&](int key) { return p.item(key).slot == wanted; });
                if (match == u->queue.rend())
                    return false;
                entry = std::prev(match.base());
            }
            bool active = entry == u->queue.begin();
            p.money += map.landing ? (active ? u->paid(p) : 0) : p.item(*entry).cost;
            u->queue.erase(entry);
            if (active)
                u->starter = u->wait = 0;
            if (u->queue.empty())
                u->starter = u->wait = u->pause = 0;
        } else if (o.verb == Rally) {
            if (!u->building())
                return false;
            u->rally = o.at;
        } else if (o.verb == Attack) {
            if (!target || !canHit(*u, *target) || !visible(s, *target))
                return false;
            if (u->focus != target->id)
                u->extend = 0;
            u->strip = 0;
            u->focus = target->id;
            u->moveTo = -1;
            u->mode = Attack;
        } else if (o.verb == Harvest) {
            if (u->kind != Miner || map.tile[o.at] != Ore || !map.amount[o.at] || !p.sight[o.at])
                return false;
            u->mine = o.at;
            u->mode = Harvest;
            u->focus = 0;
            u->moveTo = -1;
        } else {
            if (u->building())
                return false;
            if (o.verb != Stop &&
                (u->disabled || !pass(u->kind, o.at) || distances(u->kind, o.at, 0)[u->pos()] == 32000))
                return false;
            if (o.verb != Stop && (o.arg & AppendWaypoint) && valid(u->moveTo) &&
                (u->mode == Move || u->mode == Sweep)) {
                if (u->waypoints.size() >= WaypointLimit)
                    return false;
                u->waypoints.push_back(o);
            } else {
                if (map.advanced)
                    dismiss(*u);
                u->waypoints.clear();
                u->moveFailed = -1;
                beginLeg(*u, o);
            }
        }
    }
    if (o.verb == Attack || o.verb == Board || o.verb == Deploy || o.verb == Capture ||
        o.verb == ReturnToBase || o.verb == Harvest) {
        if (map.advanced)
            dismiss(*u);
        u->waypoints.clear();
        u->moveFailed = -1;
        resetRoute(*u);
    }
    if (!updating)
        journal.push_back({tick, s, issued});
    return true;
}

// Reverse breadth-first fields are shared by a formation, keyed by movement
// layer, destination and stopping radius. Buildings invalidate all fields.
const World::Dist &World::distances(int k, int goal, int radius) {
    // A refinery has three usable cells along each side. Keep the
    // docking field separate from a gun's circular firing radius.
    bool docks = k == Miner && radius == 2;
    int layer = k == Boat ? 1 : k == Jet ? 2 : docks ? 3 : 0;
    int key = goal + Cells * (layer + 4 * radius);
    auto it = flow.find(key);
    if (it != flow.end())
        return it->second;
    if (flow.size() >= SideLimit * 2)
        flow.clear();
    auto &d = flow[key];
    d.fill(32000);
    std::array<int, Cells> q{};
    int head = 0, tail = 0;
    disk(goal, docks ? 3 : radius, [&](int c) {
        if (pass(k, c) && (!docks || dist2(goal, c) <= 5)) {
            d[c] = 0;
            q[tail++] = c;
        }
    });
    while (head < tail) {
        int c = q[head++];
        disk(c, 1, [&](int n) {
            if (d[n] == 32000 && pass(k, n)) {
                d[n] = d[c] + 1;
                q[tail++] = n;
            }
        });
    }
    return d;
}
void World::refresh() {
    busy.fill(0);
    airspace.fill(0);
    spatial.fill(-1);
    next.assign(nextId, -1);
    for (auto &[i, e] : units) {
        int c = e.pos();
        if (e.carrier)
            continue;
        next[i] = spatial[c];
        spatial[c] = i;
        if (e.kind == Jet)
            airspace[c] = i;
        if (!e.building() && (e.kind != Jet || !e.air))
            busy[c] = i;
    }
}
void World::travel(Entity &e, int goal, int radius) {
    if (!valid(goal) || e.building())
        return;
    e.shelter = -1;
    int c = e.pos();
    auto &d = distances(e.kind, goal, radius);
    auto failed = [&] {
        if (e.mode == Move || e.mode == Sweep) {
            e.moveFailed = tick;
            e.moveTo = -1;
            e.mode = Stop;
            resetRoute(e);
        }
    };
    if (d[c] == 32000) {
        failed();
        e.moveTo = -1;
        e.focus = 0;
        if (e.mode == Harvest)
            e.mine = -1;
        return;
    }
    int to = c, score = 999999;
    if (e.routeGoal != goal) {
        e.yieldUntil = 0;
        e.detour.clear();
        e.routeGoal = goal;
        e.bestDistance = Cells;
    }
    // Include moving in circles in the watchdog. Do not count combat,
    // boarding, disabled ticks or time spent waiting for a queued leg.
    if (e.mode == Move || e.mode == Sweep) {
        if (d[c] < e.bestDistance) {
            e.bestDistance = d[c];
            e.stalledTicks = 0;
        } else if (++e.stalledTicks >= 45 * Hz) {
            failed();
            return;
        }
    }
    auto &traffic = e.kind == Jet ? airspace : busy;
    auto available = [&](int n) { return pass(e.kind, n) && !traffic[n]; };
    if (!e.detour.empty() && e.detour.front() == c)
        e.detour.pop_front();
    if (!e.detour.empty() && !available(e.detour.front())) {
        e.detour.clear();
        e.yieldUntil = 0;
    }
    if (e.yieldUntil > tick && e.detour.empty())
        return;
    if (!e.detour.empty() && d[c] > 0)
        to = e.detour.front();
    else if (d[c] > 0)
        orientedDisk(map, e.side, c, 1, [&](int n) {
            if (d[n] >= d[c] || !available(n))
                return;
            int v = 100 * d[n] + (abs(wx(n) - e.x) + abs(wy(n) - e.y)) / 16;
            // Favor a clear exit over an equally short branch leading
            // into stopped traffic. No dynamic data enters the shared field.
            if (map.beta && d[n] && e.kind != Jet) {
                int exits = 0;
                disk(n, 1, [&](int j) { exits += d[j] < d[n] && !traffic[j]; });
                v += exits == 0 ? 26 : exits == 1 ? 3 : 0;
            }
            if (v < score) {
                to = n;
                score = v;
            }
        });
    // Shared fields ignore live traffic. A short local search can route around
    // a stationary line of allies without rebuilding the entire flow field.
    if (to == c && d[c] && (d[c] > 1 || (e.kind == Miner && radius == 2)) &&
        (!e.blocked || ((tick + e.id) % 10 == 0))) {
        std::array<int, Cells> parent{}, q{};
        parent[c] = -1;
        q[0] = c;
        int last = 1, best = c;
        bool reroute = (e.mode == Move || e.mode == Sweep) && e.blocked >= Hz;
        int limit = reroute ? Cells : 180;
        for (int n = 0; n < last && n < limit && (reroute ? d[best] > 0 : d[best] >= d[c]); n++) {
            int v = q[n];
            orientedDisk(map, e.side, v, 1, [&](int j) {
                if (parent[j] || !available(j))
                    return;
                parent[j] = v + 1;
                q[last++] = j;
                if (d[j] < d[best])
                    best = j;
            });
        }
        if (best != c) {
            for (int j = best; j != c; j = parent[j] - 1)
                e.detour.push_front(j);
            to = e.detour.front();
        }
    }
    if (to == c && d[c]) {
        ++e.blocked;
        // When no local bypass works, an idle unit may pull into a
        // passing bay. No teleporting, overriding a guard or moving a
        // teammate's units. Never push a unit off the requested endpoint.
        if (map.beta && d[c] > 1 && e.kind != Jet && e.blocked % (Hz / 2) == 0 &&
            (e.mode == Move || e.mode == Sweep || e.mode == Harvest)) {
            bool yielded = false;
            orientedDisk(map, e.side, c, 1, [&](int n) {
                if (yielded || d[n] >= d[c] || !traffic[n])
                    return;
                auto *v = find(traffic[n]);
                if (!v || v->side != e.side || v->kind == Jet || v->kind == Miner || v->kind == Rig ||
                    !v->ready() || v->duty != Stop || v->stance != Defensive || v->focus || v->shooting ||
                    v->suppression || v->disabled || v->entrenched || v->hidden || v->building())
                    return;
                bool idle = v->mode == Stop && v->moveTo < 0 && v->waypoints.empty();
                bool opposed = e.mode == Move && v->mode == Move && v->blocked && v->detour.empty() &&
                               v->yieldUntil <= tick && valid(v->moveTo) && v->routeGoal == v->moveTo &&
                               dist2(c, v->moveTo) < dist2(n, v->moveTo);
                if (!idle && !opposed)
                    return;
                orientedDisk(map, e.side, n, 1, [&](int bay) {
                    if (!yielded && !traffic[bay] && d[bay] >= d[c] && pass(v->kind, bay)) {
                        if (opposed) {
                            // Let the other lane clear, then resume the
                            // original order and its pending waypoints.
                            v->detour.push_front(bay);
                            v->yieldUntil = tick + 2 * Hz;
                        } else
                            beginLeg(*v, {Move, v->id, bay});
                        yielded = true;
                    }
                });
            });
        }
        if ((e.mode == Move || e.mode == Sweep) && e.blocked >= 5 * Hz) {
            // A live queue at a defile is not a dead end. Check its front
            // again in one second. The no-progress watchdog still bounds
            // a deadlock even if the entire queue waits on another unit.
            bool queued = false;
            if (d[c] > 2)
                disk(c, 1, [&](int n) {
                    if (d[n] >= d[c] || !traffic[n])
                        return;
                    auto lead = find(traffic[n]);
                    queued |= lead && allied(e.side, lead->side) && valid(lead->moveTo) && !lead->disabled &&
                              !lead->focus;
                });
            if (queued)
                e.blocked -= Hz;
            else if (dist2(c, goal) <= 4) {
                e.moveTo = -1;
                resetRoute(e);
            } else
                failed();
        }
        return;
    }
    int dx = wx(to) - e.x, dy = wy(to) - e.y, speed = e.stats().speed;
    if (map.beta && e.pace && goal == e.moveTo && d[c] > 2)
        speed = std::min(speed, e.pace);
    if (e.slow)
        speed = std::max(1, speed / 2);
    if (map.advanced && e.suppression)
        speed = std::max(1, speed * 2 / 3);
    if (map.advanced && e.veteranTicks)
        speed += speed / 5;
    if (e.kind == Miner && e.cargo == 0 && benefit(e.side, Relocate))
        speed += speed / 2;
    if (map.landing && e.kind == Miner && e.cargo && e.stats().ability == Salvage)
        speed += speed / 3;
    if (map.tile[c] == Road && e.kind != Jet)
        speed += speed / 5;
    int den = std::max(1, abs(dx) + abs(dy));
    if (den <= speed) {
        e.x = wx(to);
        e.y = wy(to);
        if (!d[to])
            e.moveTo = -1;
    } else {
        e.x += dx * speed / den;
        e.y += dy * speed / den;
    }
    if (dx || dy) {
        e.dx = dx;
        e.dy = dy;
    }
    if (c != e.pos()) {
        traffic[c] = 0;
        traffic[e.pos()] = e.id;
    }
    e.blocked = 0;
}
void World::harvest(Entity &e) {
    int c = e.pos();
    auto &p = players[e.side];
    if (e.cargo < holdSize(e.side) && (!valid(e.mine) || map.amount[e.mine] == 0 || e.blocked > 32)) {
        // Rank reachable seams by outbound distance, the return to a
        // working refinery, and reservations by allied haulers. Never
        // reserve an enemy's claim on their behalf.
        bool stuck = e.blocked > 32;
        int last = e.mine;
        e.mine = -1;
        e.blocked = 0;
        if (tick % Hz == e.id % Hz || stuck || valid(last) || tick == 1) {
            int best = std::numeric_limits<int>::max();
            std::array<unsigned char, Cells> claimed{};
            for (auto &[id, u] : units)
                if (u.kind == Miner && u.mode == Harvest && allied(u.side, e.side) && valid(u.mine))
                    claimed[u.mine] = 1;
            auto &from = distances(Miner, c, 0);
            bool reverse = map.count > 2 && cy(map.home[e.side]) >= Height / 2;
            bool mirror = map.beta && map.count == 2 && cx(map.home[e.side]) > cx(map.home[1 - e.side]);
            for (int n = 0; n < Cells; n++)
                if (int i = mirror ? cell(Width - 1 - cx(n), cy(n)) : reverse ? Cells - 1 - n : n;
                    map.amount[i] > 0 && p.sight[i] && (!busy[i] || busy[i] == e.id) && from[i] < 32000) {
                    int score = from[i] * 8 + claimed[i] * 180 + (stuck && i == last ? 300 : 0);
                    if (score >= best)
                        continue;
                    if (!(map.landing && doctrines[p.faction].recall && p.powered()))
                        if (auto *v = find(closest(e.side, Depot, i)))
                            score += abs(cx(i) - cx(v->pos())) + abs(cy(i) - cy(v->pos()));
                    if (score < best) {
                        best = score;
                        e.mine = i;
                    }
                }
        }
    }
    if (e.cargo >= holdSize(e.side) || (!valid(e.mine) && e.cargo > 0)) {
        // A depot on the wrong side of a cliff may be geometrically
        // closest. Compare the actual approach to all ready docks.
        const Entity *depot = nullptr;
        int best = std::numeric_limits<int>::max();
        bool recall = map.landing && doctrines[p.faction].recall && p.powered();
        for (auto &[id, v] : units) {
            if (v.side != e.side || v.kind != Depot || !v.ready() || v.disabled)
                continue;
            int d = recall ? dist2(c, v.pos()) : distances(Miner, v.pos(), 2)[c];
            if (map.advanced && v.dock) {
                if (v.dock == e.id) {
                    depot = &v;
                    break;
                }
                d += 2 + v.unloadTicks / 4;
            }
            if (d < 32000 && d < best) {
                best = d;
                depot = &v;
            }
        }
        if (!depot)
            return;
        // Azure skips the return trip while the grid is up. A missing or
        // occupied unloading pad leaves the hauler on its normal land route.
        if (recall && dist2(depot->pos(), c) > 5) {
            int pad = -1, steps = 32000;
            const auto &outbound = distances(Miner, valid(e.mine) ? e.mine : c, 0);
            orientedDisk(map, e.side, depot->pos(), 3, [&](int j) {
                if (dist2(depot->pos(), j) <= 5 && !busy[j] && pass(Miner, j) && outbound[j] < steps) {
                    pad = j;
                    steps = outbound[j];
                }
            });
            if (valid(pad)) {
                busy[c] = 0;
                busy[pad] = e.id;
                effects.push_back({e.x, e.y, 0, 3});
                e.oldX = e.x = wx(pad);
                e.oldY = e.y = wy(pad);
                e.recharge =
                    std::clamp(2 * (steps - 2), 0, Hz); // Recharge the recall drive before moving again.
                c = pad;
                e.detour.clear();
            }
        }
        if (dist2(depot->pos(), c) <= 5) {
            if (map.advanced) {
                auto &bay = units.at(depot->id);
                if (bay.dock && bay.dock != e.id)
                    return;
                if (!bay.dock) {
                    bay.dock = e.id;
                    bay.unloadTicks = 4 + (e.cargo + 24) / 25;
                }
                if ((!p.powered() && tick % 2) || --bay.unloadTicks)
                    return;
                bay.dock = 0;
            }
            if (benefit(e.side, Assay))
                e.cargo += e.cargo / 4;
            p.money += e.cargo;
            p.banked += e.cargo;
            e.cargo = e.blocked = 0;
            effects.push_back({e.x, e.y, 0, 2});
        } else
            travel(e, depot->pos(), 2);
    } else if (valid(e.mine)) {
        if (c == e.mine) {
            int cut = std::min({p.powered() ? (e.stats().ability == Salvage ? 6 + map.landing : 5) : 3,
                                holdSize(e.side) - e.cargo, map.amount[c]});
            e.cargo += cut;
            map.amount[c] -= cut;
        } else
            travel(e, e.mine);
    }
}
void World::produce(Entity &e) {
    if (e.queue.empty() || players[e.side].count >= SideLimit)
        return;
    int key = e.queue.front();
    auto &side = players[e.side];
    const auto &d = side.item(key);
    int k = d.role;
    if (e.pause || (!e.starter && requirement(e.side, key)))
        return;
    if (e.wait < d.build && (side.powered() || tick % 3 == 0)) {
        int bonus = doctrines[side.faction].trainingBonusPeriod;
        // In Beta the same powered support sites work for both payment
        // systems. A brownout still permits only baseline emergency work.
        int rate = 1;
        if ((map.beta && side.powered()) || (!map.beta && map.landing)) {
            if (e.kind == Camp && !(tick % 4) && benefit(e.side, Conscription))
                ++rate;
            if (e.kind == Mill && !(tick % (map.beta ? 6 : 4)) && benefit(e.side, Fabrication))
                ++rate;
        }
        if (map.landing)
            pay(side, key, e.wait, rate + (bonus && e.kind == Camp && !(tick % bonus)));
        else
            e.wait = std::min(d.build, e.wait + rate);
    }
    if (e.wait < d.build)
        return;
    int spawn = -1, best = 99999;
    orientedDisk(map, e.side, e.pos(), 4, [&](int c) {
        if (!pass(k, c) || busy[c] || (k == Jet && (airspace[c] || !pass(Tank, c))) || walls[c])
            return;
        // Both banks launch toward the centre. Prefer the field-facing exit
        // instead of imposing a global south-facing spawn direction.
        int facing = map.count > 2 && cy(map.home[e.side]) >= Height / 2 ? -1 : 1;
        int rank = dist2(e.pos(), c) * 10 + ((cy(c) - cy(e.pos())) * facing < 0 ? 2 : 0);
        if (valid(e.rally))
            rank += dist2(c, e.rally) / 4;
        if (rank < best) {
            spawn = c;
            best = rank;
        }
    });
    if (spawn == -1)
        return;
    auto &v = units.at(create(e.side, key, spawn));
    e.release = v.release = {tick, e.pos(), spawn};
    if (benefit(e.side, Refit))
        v.rank = 1;
    if (k == Jet) {
        v.air = v.oldAir = 0;
        airspace[spawn] = busy[spawn] = v.id;
    } else
        busy[spawn] = v.id;
    if (valid(e.rally) && pass(k, e.rally) && k != Miner) {
        v.mode = Sweep;
        v.moveTo = e.rally;
    }
    e.starter = e.wait = 0;
    e.queue.pop_front();
}
#include "combat.inc"
void World::cleanup() {
    int alive = 0;
    for (auto &[id, u] : units)
        if (u.carrier) {
            auto ferry = find(u.carrier);
            if (!ferry || ferry->hp <= 0)
                u.hp = 0;
            else {
                u.x = u.oldX = ferry->x;
                u.y = u.oldY = ferry->y;
            }
        }
    for (auto it = units.begin(); it != units.end();) {
        auto &e = it->second;
        if (e.hp > 0) {
            if (e.kind == Hub || e.kind == Rig || (map.landing && e.building() && e.kind != Gun))
                alive |= 1 << e.side;
            ++it;
            continue;
        }
        if (e.building())
            placeBlock(e, 0);
        if (map.advanced && !e.dismantled && !e.carrier &&
            (e.kind == Tank || e.kind == Heavy || e.kind == Boat || e.kind == Miner || e.kind == Rig) &&
            pass(e.kind, e.pos())) {
            wrecks[e.pos()] = (e.kind == Heavy ? 16 : 10) * Hz;
            flow.clear();
        }
        if (!e.dismantled && !e.carrier && (e.kind != Tech || e.captureTicks < Hz))
            effects.push_back({e.x, e.y, 0, e.building() ? 5 : 1, e.skin, players[e.side].faction, e.dx,
                               e.kind == Jet ? e.air : 0, e.side, e.dy, e.work, e.duration, e.lethalSlot});
        it = units.erase(it);
    }
    int lost = ((1 << map.count) - 1) & ~alive;
    if (lost != defeated) {
        defeated = lost;
        // A knocked-out player can spectate their allies. Retire the
        // remaining forces and their footprints at the same tick.
        for (auto it = units.begin(); it != units.end();) {
            const auto &u = it->second;
            if (!eliminated(u.side)) {
                ++it;
                continue;
            }
            if (u.building())
                placeBlock(u, 0);
            it = units.erase(it);
        }
        int first = Draw;
        for (int s = 0; s < map.count; ++s) {
            if (eliminated(s))
                continue;
            if (first == Draw)
                first = s;
            else if (!allied(first, s))
                return;
        }
        winner = first;
    }
}
#include "ai.inc"
void World::step() {
    if (winner != -1)
        return;
    updating = true;
    ++tick;
    if (mobileLocals)
        moveLocals();
    for (auto &p : players)
        for (int *n : {&p.pulse, &p.salvo, &p.boost, &p.rush})
            if (*n)
                --*n;
    for (auto &f : effects)
        f.age++;
    effects.erase(
        std::remove_if(effects.begin(), effects.end(), [](auto f) { return f.age >= f.lifetime(); }),
        effects.end());
    if (map.advanced) {
        for (int &timer : wrecks)
            if (timer && !--timer)
                flow.clear();
        for (auto &[id, e] : units) {
            if (map.beta && e.reaction && !--e.reaction)
                e.shelter = -1;
            for (int *timer : {&e.suppression, &e.veteranCooldown, &e.veteranTicks})
                if (*timer)
                    --*timer;
            if (e.kind == Depot && e.dock) {
                auto *miner = find(e.dock);
                if (!miner || !miner->ready() || !miner->cargo || miner->side != e.side || miner->disabled ||
                    miner->mode != Harvest || dist2(miner->pos(), e.pos()) > 5 || e.disabled)
                    e.dock = e.unloadTicks = 0;
            }
        }
    }
    logistics();
    for (int s = 0; s < map.count; ++s)
        if (botLevel(s) && !eliminated(s))
            ai(s);
    refresh();
    int limit = nextId;
    for (auto &[id, e] : units) {
        if (id >= limit)
            break;
        e.oldX = e.x;
        e.oldY = e.y;
        e.oldAir = e.air;
        if (e.mode != Capture)
            e.captureTicks = 0;
        if (map.advanced && e.garrisoned() && e.hp > 0)
            defendBuilding(e);
        if (e.selling || e.hp <= 0 || e.carrier)
            continue;
        if (map.advanced && !e.building()) {
            if (e.resupply && e.ammo && e.mode != Stop)
                e.resupply = 0;
            if (e.kind == Jet && sortie(e))
                continue;
            if (serviceDuty(e))
                continue;
        }
        if (e.fixedWing()) {
            fly(e);
            nextLeg(e);
            continue;
        }
        if (e.disabled)
            continue;
        if (e.mode == Board) {
            board(e);
            continue;
        }
        if (e.mode == Capture) {
            takeover(e);
            continue;
        }
        if (e.kind == Jet) {
            int c = e.pos();
            const Entity *pad = (e.moveTo < 0 && !e.focus && e.mode == Stop && (e.duty == Stop || !e.ammo) &&
                                 pass(Tank, c) && (!busy[c] || busy[c] == e.id))
                                    ? find(closest(e.side, Pad, c))
                                    : nullptr;
            if (pad && dist2(c, pad->pos()) <= 16) {
                e.air = std::max(0, e.air - 1);
                if (e.shooting)
                    --e.shooting;
                continue;
            }
            if (e.air < Hz && ++e.air < Hz * 3 / 5)
                continue;
        }
        if (e.work) {
            int old = e.work--;
            if (!e.created) {
                e.hp +=
                    e.stats().hp * 3 * old / (4 * e.duration) - e.stats().hp * 3 * e.work / (4 * e.duration);
                if (!e.work) {
                    e.hp = std::min(e.stats().hp, e.hp + 1);
                    if (map.landing && e.kind == Depot) {
                        e.starter = 1;
                        e.queue.push_front(Miner);
                        e.wait = players[e.side].item(Miner).build;
                    }
                }
            }
            continue;
        }
        if (e.building())
            produce(e);
        if (e.kind == Miner && e.mode == Harvest) {
            if (!e.recharge)
                harvest(e);
            continue;
        }
        if (e.shooting)
            e.shooting = std::max(0, e.shooting - (players[e.side].rush ? 2 : 1));
        if (e.stats().damage && e.mode != Move) {
            auto *target = focusTarget(e.focus);
            if (!target || !canHit(e, *target) || !visible(e.side, *target) || !targetInSector(e, *target)) {
                if (e.mode == Attack)
                    e.mode = Stop;
                e.focus = ((id + tick) % 5 == 0) ? query(e) : 0;
                target = find(e.focus);
            }
            if (target) {
                strike(e, *target);
                continue;
            }
        }
        if (e.moveTo >= 0) {
            travel(e, e.moveTo);
            if (map.advanced && !valid(e.moveTo) && e.facing >= 0) {
                e.dx = U * headingX[e.facing];
                e.dy = U * headingY[e.facing];
                e.aimX = e.x + e.dx;
                e.aimY = e.y + e.dy;
                e.facing = -1;
            }
            nextLeg(e);
        } else if (e.mode == Move || e.mode == Sweep)
            e.mode = Stop;
    }
    for (auto &s : shots)
        if (!--s.life)
            impact(s);
    shots.erase(std::remove_if(shots.begin(), shots.end(), [](auto &s) { return !s.life; }), shots.end());
    cleanup();
    recalc();
    survey();
    updating = false;
}

// Hash integers in a specified order. Never hash native padding, pointers,
// the graphics interpolation state or cached routes.
uint64_t World::hash() const {
    uint64_t h = 14695981039346656037ull;
    auto mix = [&](int v) {
        h ^= uint32_t(v);
        h *= 1099511628211ull;
    };
    for (int x : {tick, difficulty, nextId, winner, map.landing, map.count, defeated})
        mix(x);
    if (map.advanced && map.environment.tactical) {
        const auto &env = map.environment;
        for (int v : {10, env.startHour, env.cycleMinutes, env.pattern, env.intensity,
                      sightPenalty, radarPenalty})
            mix(v);
    } else if (map.advanced)
        mix(9); // WATCH9 rules and state.
    if (map.beta)
        mix(adaptiveAI ? 12 : 11); // WATCH12 revises only solo commander orders.
    if (map.mission)
        mix(map.mission);
    if (map.region) {
        mix(map.region);
        mix(mobileLocals);
        for (const auto &a : locals)
            for (int v : {a.slot, a.hp, a.x, a.y, a.dx, a.dy, a.rest, a.leg})
                mix(v);
        if (streets) {
            mix(15);
            for (int i = 0; i < mobileLocals; ++i)
                for (int v : {locals[i].at, locals[i].in, locals[i].out, locals[i].part, locals[i].speed, locals[i].then})
                    mix(v);
        }
    }
    for (auto &[i, o] : map.placements) {
        mix(i);
        mix(o.slot);
        mix(o.side);
    }
    for (auto &f : effects)
        if (f.type == 7) {
            mix(f.x);
            mix(f.y);
            mix(f.age);
            mix(f.owner);
        }
    for (int s = 0; s < map.count; ++s) {
        const auto &p = players[s];
        uint64_t state = p.brain.hash();
        for (int x :
             {map.home[s], map.teams[s], map.bots[s], map.personalities[s], int(state), int(state >> 32)})
            mix(x);
        for (int x : {p.plan, p.progress, p.held, p.charge, p.faction, p.money, p.load, p.power, p.pulse,
                      p.boost, p.rush, p.salvo, p.count, p.banked})
            mix(x);
        for (int x : p.sight)
            mix(x);
    }
    for (int n = 0; n < Cells; n++) {
        mix(map.tile[n]);
        mix(map.amount[n]);
        if (map.advanced) {
            mix(bridges[n]);
            mix(wrecks[n]);
        }
    }
    for (auto &[i, v] : units) {
        for (int x : {i,          v.side,    v.kind,         v.hp,       v.x,          v.y,
                      v.work,     v.wait,    v.moveTo,       v.focus,    v.mine,       v.cargo,
                      v.air,      v.starter, v.captureTicks, v.skin,     v.burn,       v.slow,
                      v.hidden,   v.shield,  v.marked,       v.carrier,  v.entrenched, v.rank,
                      v.disabled, v.selling, v.repairing,    v.recharge, v.pause,      v.created,
                      v.duration, v.rally,   v.shooting,     v.blocked,  v.mode,       int(v.queue.size())})
            mix(x);
        if (map.advanced)
            for (int x :
                 {v.dx, v.dy, v.stance, v.suppression, v.ammo, v.resupply, v.veteranCooldown, v.veteranTicks,
                  v.station, v.anchor, v.escort, v.duty, v.facing, v.occupation, v.dock, v.unloadTicks})
                mix(x);
        if (map.beta) {
            mix(v.pace);
            mix(v.yieldUntil);
            mix(v.shelter);
            mix(v.reaction);
        }
        if (v.fixedWing()) {
            for (int x : {v.dx, v.dy, v.orbit, v.strip, v.extend})
                mix(x);
        }
        for (int k : v.queue)
            mix(k);
        mix(int(v.waypoints.size()));
        for (auto &o : v.waypoints) {
            mix(o.verb);
            mix(o.at);
            if (map.advanced)
                mix(o.arg);
        }
        mix(v.routeGoal);
        mix(v.bestDistance);
        mix(v.stalledTicks);
        mix(int(v.detour.size()));
        for (int k : v.detour)
            mix(k);
    }
    for (auto &s : shots)
        for (int x : {s.x, s.y, s.tx, s.ty, s.life, s.total, s.damage, s.side, s.target, s.kind, s.shooter,
                      s.sourceSlot, s.launchAir, s.targetAir})
            mix(x);
    return h;
}
static const char *watchVersion(const World &g) {
    if (g.streets)
        return g.adaptiveAI ? "WATCH16" : "WATCH15";
    if (g.map.region)
        return g.adaptiveAI ? "WATCH14" : "WATCH13";
    if (g.map.beta)
        return g.adaptiveAI ? "WATCH12" : "WATCH11";
    return g.map.environment.tactical ? "WATCH10" : g.map.advanced ? "WATCH9" : "WATCH8";
}
std::string World::save() const {
    std::ostringstream out;
    out << watchVersion(*this) << ' ' << tick << " " << difficulty << " " << hash() << " "
        << journal.size() << "\n"
        << start.encode();
    for (auto &e : journal)
        out << e.tick << ' ' << e.side << ' ' << e.order.verb << ' ' << e.order.who << ' ' << e.order.at
            << ' ' << e.order.arg << '\n';
    return out.str();
}
bool World::restore(const std::string &text) {
    if (text.size() > 8000000)
        return false;
    std::istringstream in(text);
    int total, bot, n;
    uint64_t sum;
    std::string version, line;
    if (!(in >> version >> total >> bot >> sum >> n) ||
        total < 0 || total > 360000 || bot < 0 || bot > Beginner || n < 0 || n > 120000)
        return false;
    std::getline(in, line);
    std::string data;
    for (int i = 0; i <= Height; i++) {
        if (!std::getline(in, line))
            return false;
        data += line + '\n';
    }
    Map m;
    if (!m.decode(data))
        return false;
    World w(m, bot, version == "WATCH12" || version == "WATCH14" || version == "WATCH16",
            version == "WATCH15" || version == "WATCH16");
    if (version != watchVersion(w))
        return false;
    for (int j = 0; j < n; j++) {
        int t, s;
        Order o;
        if (!(in >> t >> s >> o.verb >> o.who >> o.at >> o.arg) || t < w.tick || t > total || !o.sane())
            return false;
        while (w.tick < t) {
            if (w.winner >= 0)
                return false;
            w.step();
        }
        if (!w.command(s, o))
            return false;
    }
    if (in >> line)
        return false;
    while (w.tick < total) {
        if (w.winner >= 0)
            return false;
        w.step();
    }
    if (w.hash() != sum)
        return false;
    *this = std::move(w);
    return true;
}
} // namespace tide
