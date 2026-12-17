#include "sim.hpp"
#include "catalog.hpp"
#include <sstream>
#include <limits>
#include <utility>
namespace tide {
const Spec spec[] = {
    // cost, integrity, build ticks, grid, speed, damage, reach, reload, vision, producer, footprint radius
    {"Command", 0, 2100, 1, 40, 0, 18, 6, 20, 12, -1, 1},
    {"Turbine", 280, 380, 85, 90, 0, 0, 0, 0, 7, -1, 0},
    {"Refinery", 700, 910, 145, -15, 0, 0, 0, 0, 9, -1, 1},
    {"Garrison", 400, 640, 100, -10, 0, 0, 0, 0, 8, -1, 1},
    {"Foundry", 800, 980, 165, -35, 0, 0, 0, 0, 9, -1, 1},
    {"Sentry", 380, 490, 95, -15, 0, 39, 8, 19, 10, -1, 0},
    {"Airstrip", 830, 650, 160, -25, 0, 0, 0, 0, 10, -1, 1},
    {"Shipyard", 660, 820, 145, -20, 0, 0, 0, 0, 10, -1, 1},
    {"Lab", 930, 760, 164, -38, 0, 0, 0, 0, 11, -1, 1},
    {"Array", 1600, 940, 280, -75, 0, 0, 0, 0, 13, -1, 1},
    {"Prospector", 470, 320, 100, 0, 27, 0, 0, 0, 7, Depot, 0},
    {"Scout", 95, 96, 42, 0, 35, 11, 5, 9, 10, Camp, 0},
    {"Bastion", 350, 410, 88, 0, 30, 58, 7, 28, 9, Mill, 0},
    {"Kestrel", 460, 215, 105, 0, 65, 38, 6, 13, 12, Pad, 0},
    {"Corsair", 490, 520, 115, 0, 39, 64, 10, 26, 12, Pier, 0},
    {"Mobile HQ", 1350, 860, 191, 0, 22, 0, 0, 0, 12, Mill, 0},
    {"Hound", 140, 125, 50, 0, 57, 85, 1, 15, 11, Camp, 0},
    {"Engineer", 310, 80, 68, 0, 30, 0, 0, 0, 8, Camp, 0},
    {"Vanguard", 865, 750, 164, 0, 23, 98, 8, 29, 11, Mill, 0}};
static_assert(sizeof(spec) / sizeof(Spec) == KindCount);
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
static int offset(int c, int s, int x, int y) {
    return cell(cx(c) + (s ? -x : x), cy(c) + y);
}
#include "operations.inc"
bool Map::playable() const {
    if (crews[0] == crews[1] || unsigned(crews[0]) >= FactionCount || unsigned(crews[1]) >= FactionCount ||
        unsigned(landing) > 1 || placements.size() > 256)
        return false;
    if (!valid(home[0]) || !valid(home[1]) || dist2(home[0], home[1]) < 400)
        return false;
    for (auto &[i, object] : placements)
        if (!canPlace(i, object))
            return false;
    for (int t : tile)
        if (t < 0 || t >= TileCount)
            return false;
    for (int s : {0, 1}) {
        int h = home[s];
        for (int x = -5; x <= 5; x++)
            for (int y = -2; y <= 4; y++) {
                int k = offset(h, s, x, y);
                if (!valid(k) || !dry(tile[k]) || tile[k] == Ore)
                    return false;
            }
    }
    std::array<bool, Cells> seen{};
    std::deque<int> q;
    q.push_back(home[0]);
    seen[home[0]] = true;
    bool ore[2] = {};
    while (!q.empty()) {
        int c = q.front();
        q.pop_front();
        if (tile[c] == Ore)
            for (int s : {0, 1})
                if (dist2(c, home[s]) <= 144)
                    ore[s] = true;
        disk(c, 1, [&](int n) {
            if (!seen[n] && dry(tile[n])) {
                seen[n] = true;
                q.push_back(n);
            }
        });
    }
    return seen[home[1]] && ore[0] && ore[1];
}
std::string Map::encode() const {
    std::ostringstream out;
    out << "TIDE2 " << home[0] << ' ' << home[1] << ' ' << crews[0] << ' ' << crews[1] << ' ' << landing
        << ' ' << placements.size();
    for (auto &[i, p] : placements)
        out << ' ' << i << ' ' << p.slot << ' ' << p.side;
    out << '\n';
    for (int c = 0; c < Cells; c++) {
        out << char('0' + tile[c]);
        if (cx(c) == Width - 1)
            out << '\n';
    }
    return out.str();
}
bool Map::decode(const std::string &str) {
    std::istringstream in(str);
    std::string magic;
    Map m;
    if (!(in >> magic >> m.home[0] >> m.home[1]) || (magic != "TIDE1" && magic != "TIDE2"))
        return false;
    if (magic == "TIDE2") {
        int n;
        if (!(in >> m.crews[0] >> m.crews[1] >> m.landing >> n) || n < 0 || n > 256)
            return false;
        for (int i = 0; i < n; i++) {
            int c;
            Placement p;
            if (!(in >> c >> p.slot >> p.side) || !valid(c) || !design(p.slot) || unsigned(p.side) > 1 ||
                !m.placements.emplace(c, p).second)
                return false;
        }
    }
    for (int i = 0; i < Cells; i++) {
        char v;
        if (!(in >> v) || v < '0' || v >= '0' + TileCount)
            return false;
        m.tile[i] = v - '0';
        m.amount[i] = m.tile[i] == Ore ? 3600 : 0;
    }
    if (in >> magic || !m.playable())
        return false;
    *this = m;
    return true;
}
World::World(const Map &m, int bot) : map(m), start(m), difficulty(bot) {
    for (int s : {0, 1}) {
        players[s].faction = m.crews[s];
        auto add = [&](int k, int x, int y) { create(s, k, offset(m.home[s], s, x, y)); };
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
            units.at(create(object.side, type, c)).skin = object.slot;
    }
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
    disk(e.pos(), spec[e.kind].radius, [&](int i) { walls[i] = id; }, true);
    flow.clear();
}
int World::create(int s, int k, int p, bool built) {
    Entity e;
    e.id = nextId++;
    e.kind = k;
    e.side = s;
    e.skin = fleetSlot(players[s].faction, k);
    e.x = e.oldX = wx(p);
    e.y = e.oldY = wy(p);
    e.hp = spec[k].hp;
    e.dx = s ? -U : U;
    e.aimX = e.x + e.dx;
    e.aimY = e.y;
    if (!built) {
        e.duration = e.work = map.landing ? std::clamp(spec[k].build / 4, 15, 50) : spec[k].build;
        e.hp = e.hp / 4;
    }
    if (e.building())
        placeBlock(e, e.id);
    if (k == Miner)
        e.mode = Harvest;
    units.emplace(e.id, e);
    players[s].count++;
    return e.id;
}
bool World::pass(int k, int c) const {
    if (!valid(c))
        return false;
    if (k == Jet)
        return true;
    return !walls[c] && (k == Boat ? map.tile[c] == Water : dry(map.tile[c]));
}
bool World::canBuild(int s, int k, int c) const {
    if (!valid(c) || s < 0 || s > 1 || k <= Hub || k >= Miner)
        return false;
    int r = spec[k].radius;
    if (cx(c) < r || cy(c) < r || cx(c) >= Width - r || cy(c) >= Height - r)
        return false;
    bool near = false, legal = true, shore = false;
    for (auto &p : units) {
        const Entity &e = p.second;
        if (e.side == s && e.building() && e.ready() && e.kind != Gun && dist2(c, e.pos()) <= 81)
            near = true;
        if (!e.building() && (e.kind != Jet || !e.air) && abs(cx(e.pos()) - cx(c)) <= r &&
            abs(cy(e.pos()) - cy(c)) <= r)
            legal = false;
    }
    disk(
        c, r,
        [&](int i) {
            int t = map.tile[i];
            if (!players[s].sight[i] || walls[i] || (k == Pier ? t != Water : !dry(t) || t == Ore))
                legal = false;
            if (k == Pier)
                disk(i, 1, [&](int n) {
                    if (dry(map.tile[n]))
                        shore = true;
                });
        },
        true);
    return near && legal && (k != Pier || shore);
}
bool World::visible(int s, const Entity &e) const {
    return e.side == s || players[s].sight[e.pos()] == 2;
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
        int n = spec[e.kind].watts;
        if (n > 0)
            p.power += n;
        else
            p.load -= n;
    }
}
void World::survey() {
    for (auto &p : players)
        for (auto &n : p.sight)
            if (n == 2)
                n = 1;
    for (auto &a : units) {
        const auto &u = a.second;
        int r = u.ready() ? spec[u.kind].sight : 3;
        auto &f = players[u.side].sight;
        for (int y = std::max(0, cy(u.pos()) - r); y <= std::min(Height - 1, cy(u.pos()) + r); ++y) {
            int dx = 0;
            while (sq(dx + 1) + sq(y - cy(u.pos())) <= r * r)
                dx++;
            int lo = y * Width + std::max(0, cx(u.pos()) - dx),
                hi = y * Width + std::min(Width - 1, cx(u.pos()) + dx);
            std::fill(f.begin() + lo, f.begin() + hi + 1, 2);
        }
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
bool Order::sane() const {
    return verb >= Move && verb <= ReturnToBase && who >= 0 && who < 10000000 && valid(at) && arg >= 0 &&
           arg < 10000000;
}
bool World::command(int s, Order o) {
    if (winner != -1 || s < 0 || s > 1 || !o.sane())
        return false;
    auto &p = players[s];
    auto u = find(o.who);
    auto target = find(o.arg);
    switch (o.verb) {
    case Commission:
        if (!map.landing || o.arg <= Hub || o.arg >= Miner || p.plan != -1 || requirement(s, o.arg))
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
            if (p.money < spec[o.arg].cost)
                return false;
            p.money -= spec[o.arg].cost;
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
            if (p.plan != -1)
                return false;
            placeBlock(*u, 0);
            morph(*u, Rig);
            u->skin = fleetSlot(p.faction, Rig);
        } else if (u->kind == Scout) {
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
            if (u->hp >= spec[u->kind].hp)
                return false;
            u->repairing ^= 1;
        } else {
            if (u->kind == Hub)
                return false;
            if (map.landing)
                p.money += u->paid();
            else
                for (auto k : u->queue)
                    p.money += spec[k].cost;
            u->queue.clear();
            u->selling = 24;
            u->repairing = 0;
            recalc();
        }
        break;
    case ReturnToBase: {
        if (!u || u->side != s || u->kind != Jet || !u->ready() || !target || target->kind != Pad ||
            target->side != s || !target->ready())
            return false;
        int spot = -1, best = 99999;
        disk(target->pos(), 4, [&](int c) {
            int distance = dist2(target->pos(), c);
            if (distance >= best || !pass(Tank, c))
                return;
            for (auto &[id, e] : units)
                if (id != o.who && (e.pos() == c || (e.kind == Jet && e.moveTo == c)))
                    return;
            best = distance;
            spot = c;
        });
        if (spot < 0)
            return false;
        u->mode = Move;
        u->focus = 0;
        u->moveTo = spot;
        break;
    }
    case Capture:
        if (!u || !target || !u->ready() || u->side != s || u->kind != Tech || target->side == s ||
            !target->building() || !target->ready() || !visible(s, *target) || p.count >= SideLimit)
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
            shots.push_back(
                {caster->x, caster->y, x, y, delay, delay, rules.damage, s, 0, Array, caster->id});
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
            if (v.side == s && v.ready() && v.hp < spec[v.kind].hp && dist2(o.at, v.pos()) <= 25) {
                v.hp = std::min(spec[v.kind].hp, v.hp + spec[v.kind].hp / 3);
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
            if (o.arg < Miner || o.arg >= KindCount || spec[o.arg].producer != u->kind ||
                (requirement(s, o.arg) != nullptr) || (!map.landing && p.money < spec[o.arg].cost) ||
                u->queue.size() >= 6 || p.count >= SideLimit)
                return false;
            if (!map.landing)
                p.money -= spec[o.arg].cost;
            u->queue.push_back(o.arg);
        } else if (o.verb == Cancel) {
            if (u->queue.empty())
                return false;
            p.money += map.landing ? (u->queue.size() == 1 ? u->paid() : 0) : spec[u->queue.back()].cost;
            u->queue.pop_back();
            if (u->queue.empty())
                u->starter = u->wait = u->pause = 0;
        } else if (o.verb == Rally) {
            if (!u->building())
                return false;
            u->rally = o.at;
        } else if (o.verb == Attack) {
            if (!target ||
                (u->kind == Ranger && target->kind != Scout && target->kind != Tech &&
                 target->kind != Ranger) ||
                !spec[u->kind].damage || target->side == s || !visible(s, *target))
                return false;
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
            if (u->building() || (o.verb != Stop && !pass(u->kind, o.at)))
                return false;
            if (o.verb != Stop)
                u->entrenched = 0;
            u->mode = o.verb;
            u->moveTo = o.verb == Stop ? -1 : o.at;
            u->focus = 0;
        }
    }
    if (!updating)
        journal.push_back({tick, s, o});
    return true;
}

// Reverse breadth-first fields are shared by a formation, keyed by movement
// layer, destination and stopping radius. Buildings invalidate all fields.
const World::Dist &World::distances(int k, int goal, int radius) {
    int layer = k == Boat ? 1 : k == Jet ? 2 : 0;
    int key = goal + Cells * (layer + 3 * radius);
    auto it = flow.find(key);
    if (it != flow.end())
        return it->second;
    if (flow.size() >= 128)
        flow.clear();
    auto &d = flow[key];
    d.fill(32000);
    std::array<int, Cells> q{};
    int head = 0, tail = 0;
    disk(goal, radius, [&](int c) {
        if (pass(k, c)) {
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
        next[i] = spatial[c];
        spatial[c] = i;
        if (e.kind == Jet)
            airspace[c] = i;
        else if (!e.building())
            busy[c] = i;
    }
}
void World::travel(Entity &e, int goal, int radius) {
    if (!valid(goal) || e.building())
        return;
    int c = e.pos();
    auto &d = distances(e.kind, goal, radius);
    if (d[c] == 32000) {
        e.moveTo = -1;
        e.focus = 0;
        if (e.mode == Harvest)
            e.mine = -1;
        return;
    }
    int to = c, score = 999999;
    if (e.routeGoal != goal) {
        e.detour.clear();
        e.routeGoal = goal;
    }
    auto &traffic = e.kind == Jet ? airspace : busy;
    auto available = [&](int n) { return pass(e.kind, n) && !traffic[n]; };
    if (!e.detour.empty() && e.detour.front() == c)
        e.detour.pop_front();
    if (!e.detour.empty() && !available(e.detour.front()))
        e.detour.clear();
    if (!e.detour.empty() && d[c] > 0)
        to = e.detour.front();
    else if (d[c] > 0)
        disk(c, 1, [&](int n) {
            if (d[n] >= d[c] || !available(n))
                return;
            int v = 100 * d[n] + (abs(wx(n) - e.x) + abs(wy(n) - e.y)) / 16;
            if (v < score) {
                to = n;
                score = v;
            }
        });
    // Shared fields ignore live traffic. A short local search can route around
    // a stationary line of allies without rebuilding the entire flow field.
    if (to == c && d[c] && d[c] > 1 && (!e.blocked || ((tick + e.id) % 10 == 0))) {
        std::array<int, Cells> parent{}, q{};
        parent[c] = -1;
        q[0] = c;
        int last = 1, best = c;
        for (int n = 0; n < last && n < 180 && d[best] >= d[c]; n++) {
            int v = q[n];
            disk(v, 1, [&](int j) {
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
        if (e.blocked > 22 && e.mode != Harvest && d[c] <= 3) {
            e.moveTo = -1;
            e.blocked = 0;
        }
        return;
    }
    int dx = wx(to) - e.x, dy = wy(to) - e.y, speed = spec[e.kind].speed;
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
    if (!valid(e.mine) || map.amount[e.mine] == 0 || e.blocked > 32) {
        int best = 999999;
        e.mine = -1;
        for (int i = 0; i < Cells; i++)
            if (map.amount[i] > 0 && p.sight[i] && (!busy[i] || busy[i] == e.id)) {
                int v = dist2(i, c);
                if (v < best && distances(e.kind, i, 0)[c] < 32000) {
                    best = v;
                    e.mine = i;
                }
            }
        e.blocked = 0;
    }
    if (e.cargo >= holdSize(e.side) || (!valid(e.mine) && e.cargo > 0)) {
        auto depot = find(closest(e.side, Depot, c));
        if (!depot)
            return;
        // Azure skips the return trip while the grid is up. A missing or
        // occupied unloading pad leaves the hauler on its normal land route.
        if (map.landing && doctrines[p.faction].recall && p.powered() && dist2(depot->pos(), c) > 4) {
            int pad = -1;
            disk(depot->pos(), 2, [&](int j) {
                if (pad < 0 && !busy[j] && pass(Miner, j))
                    pad = j;
            });
            if (valid(pad)) {
                busy[c] = 0;
                busy[pad] = e.id;
                effects.push_back({e.x, e.y, 0, 3});
                e.oldX = e.x = wx(pad);
                e.oldY = e.y = wy(pad);
                c = pad;
                e.detour.clear();
            }
        }
        if (dist2(depot->pos(), c) <= 4) {
            p.money += e.cargo;
            p.banked += e.cargo;
            e.cargo = 0;
            effects.push_back({e.x, e.y, 0, 2});
        } else
            travel(e, depot->pos(), 2);
    } else if (valid(e.mine)) {
        if (c == e.mine) {
            int cut = std::min({p.powered() ? 5 : 3, holdSize(e.side) - e.cargo, map.amount[c]});
            e.cargo += cut;
            map.amount[c] -= cut;
        } else
            travel(e, e.mine);
    }
}
void World::produce(Entity &e) {
    if (e.queue.empty() || players[e.side].count >= SideLimit)
        return;
    int k = e.queue.front();
    auto &side = players[e.side];
    if (e.pause)
        return;
    if (e.wait < spec[k].build && (side.powered() || tick % 3 == 0)) {
        int bonus = doctrines[side.faction].trainingBonusPeriod;
        if (map.landing)
            pay(side, k, e.wait, (bonus && e.kind == Camp && !(tick % bonus)) ? 2 : 1);
        else
            ++e.wait;
    }
    if (e.wait < spec[k].build)
        return;
    int spawn = -1, best = 99999;
    disk(e.pos(), 4, [&](int c) {
        if (!pass(k, c) || busy[c] || (k == Jet && (airspace[c] || !pass(Tank, c))) || walls[c])
            return;
        int rank = dist2(e.pos(), c) * 10 + (cy(c) < cy(e.pos()) ? 2 : 0);
        if (valid(e.rally))
            rank += dist2(c, e.rally) / 4;
        if (rank < best) {
            spawn = c;
            best = rank;
        }
    });
    if (spawn == -1)
        return;
    auto &v = units.at(create(e.side, k, spawn));
    if (k == Jet) {
        v.air = v.oldAir = 0;
        airspace[spawn] = v.id;
    } else
        busy[spawn] = v.id;
    if (valid(e.rally) && pass(k, e.rally) && k != Miner) {
        v.mode = Sweep;
        v.moveTo = e.rally;
    }
    e.starter = e.wait = 0;
    e.queue.pop_front();
}
int World::query(const Entity &e) const {
    int score = 999999, id = 0, r = e.reach();
    disk(e.pos(), r + 1, [&](int c) {
        for (int n = spatial[c]; n != -1; n = next[n]) {
            auto v = find(n);
            if (!v || v->side == e.side || v->hp <= 0 || !visible(e.side, *v))
                continue;
            if (e.kind == Ranger && v->kind != Scout && v->kind != Ranger && v->kind != Tech)
                continue;
            int d = gap(v->x, v->y, e.x, e.y);
            if (d <= sq(r * U) && d < score) {
                id = n;
                score = d;
            }
        }
    });
    return id;
}
void World::strike(Entity &e, Entity &v) {
    const auto &k = spec[e.kind];
    e.aimX = v.x;
    e.aimY = v.y;
    if (gap(e.x, e.y, v.x, v.y) > sq(e.reach() * U)) {
        if (e.mode == Attack && !e.building() && !e.entrenched)
            travel(e, v.pos(), std::max(1, e.reach() - 1));
        else
            e.focus = 0;
        return;
    }
    if (e.shooting || ((e.kind == Gun || e.kind == Hub) && !players[e.side].powered()))
        return;
    int t = e.kind == Scout ? 2 : 4 + (abs(e.x - v.x) + abs(e.y - v.y)) / 400;
    int hit = k.damage * (100 + e.rank * 12 + e.entrenched * 25) / 100;
    const auto &rules = doctrines[players[e.side].faction];
    if (map.landing) {
        if (e.kind == Scout && (v.building() || v.kind == Tank || v.kind == Heavy))
            hit = std::max(1, hit / 2);
        if (e.kind == Tank && v.kind == Scout)
            hit = hit * 2 / 3;
        if (e.kind == Tank)
            hit = hit * rules.armorPercent / 100;
        if (e.kind == Jet)
            hit += rules.airBonus;
    }
    if (e.kind == Heavy && rules.vanguard == DoubleVolley)
        hit = hit * 3 / 4;
    shots.push_back({e.x, e.y, v.x, v.y, t, t, hit, e.side, v.id, e.kind, e.id});
    if (e.kind == Heavy && rules.vanguard == DoubleVolley)
        shots.push_back({e.x, e.y, v.x, v.y, t + 3, t + 3, hit, e.side, v.id, e.kind, e.id});
    e.shooting = std::max(2, k.delay - e.rank * 2);
}
void World::impact(const Shot &s) {
    effects.push_back({s.tx, s.ty, 0, s.kind == Scout ? 4 : 0});
    if (s.kind == Array) {
        int f = players[s.side].faction;
        effects.push_back({s.tx, s.ty, 0, 6 + f, 0, s.side});
        for (auto &[id, v] : units) {
            int d = gap(v.x, v.y, s.tx, s.ty);
            if (d > sq(doctrines[f].radius * U))
                continue;
            if (f == Veil && v.side == s.side)
                continue;
            if (f == Veil)
                v.disabled = 9 * Hz;
            damage(v, d < sq(2 * U) ? s.damage : s.damage / 2, s.shooter);
        }
    } else if (s.kind == Pad) {
        for (auto &[id, e] : units)
            if (e.side != s.side && gap(e.x, e.y, s.tx, s.ty) <= sq(2 * U))
                damage(e, s.damage);
    } else if (auto *v = find(s.target); v && v->side != s.side && gap(v->x, v->y, s.tx, s.ty) < sq(U * 2)) {
        damage(*v, s.damage, s.shooter);
        if (s.kind == Heavy && doctrines[players[s.side].faction].vanguard == Disrupt && !v->building())
            v->disabled = 16;
        if (s.kind == Heavy && doctrines[players[s.side].faction].vanguard == Chain)
            for (auto &[id, other] : units)
                if (id != v->id && other.side != s.side && dist2(v->pos(), other.pos()) <= 4)
                    damage(other, s.damage / 3, s.shooter);
    }
}
void World::cleanup() {
    int alive = 0;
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
        if (e.kind != Tech || e.captureTicks < Hz)
            effects.push_back(
                {e.x, e.y, 0, e.building() ? 5 : 1, e.skin, players[e.side].faction, e.dx < 0 ? 1 : 0});
        it = units.erase(it);
    }
    if (alive != 3)
        winner = alive == 1 ? 0 : alive == 2 ? 1 : 2;
}
void World::ai() {
    auto &p = players[1];
    int home = map.home[1];
    auto has = [&](int k) {
        for (auto &[id, e] : units)
            if (e.side == 1 && e.kind == k)
                return true;
        return false;
    };
    auto build = [&](int k) {
        int site = -1, best = 10000;
        disk(home, 9, [&](int c) {
            if (dist2(c, home) < best && canBuild(1, k, c)) {
                best = dist2(c, home);
                site = c;
            }
        });
        return valid(site) && command(1, {Build, 0, site, k});
    };
    if (map.landing) {
        if (int rig = closest(1, Rig, home); rig && !has(Hub)) {
            auto &unit = *find(rig);
            if (!command(1, {Deploy, rig}) && unit.moveTo < 0) {
                int c = unit.pos(), goal = -1;
                disk(c, 6, [&](int j) {
                    if (goal < 0 && pass(Rig, j) && !busy[j])
                        goal = j;
                });
                if (valid(goal))
                    command(1, {Move, rig, goal});
            }
        }
        if (p.finished())
            build(p.plan);
        else if (p.plan < 0) {
            for (int k : {Reactor, Depot, Camp, Mill, Gun, Pad, Lab, Array}) {
                if (has(k) && !(k == Reactor && p.power - p.load < 64))
                    continue;
                if (!requirement(1, k) && command(1, {Commission, 0, 0, k}))
                    break;
            }
        }
        if (p.charge == 60 * Hz && p.sight[map.home[0]] == 2)
            command(1, {Ultimate, 0, map.home[0]});
    } else if (!p.powered())
        build(Reactor);
    else if (!has(Depot))
        build(Depot);
    else if (!has(Mill))
        build(Mill);
    else if (!has(Gun))
        build(Gun);
    else if (!has(Camp))
        build(Camp);
    else if (p.money > 1200 && !has(Pad))
        build(Pad);
    int count = 0;
    for (auto &[id, e] : units)
        if (e.side == 1 && e.ready()) {
            if (e.kind > Miner && spec[e.kind].damage)
                count++;
            if (!e.queue.empty())
                continue;
            int k = e.kind == Depot && !has(Miner) ? Miner
                    : e.kind == Camp               ? Scout
                    : e.kind == Mill               ? Tank
                    : e.kind == Pad                ? Jet
                                                   : -1;
            if (map.landing) {
                if (k == Tank && has(Lab) && p.money > 1500 && count % 3 == 1)
                    k = Heavy;
                if (!has(Hub) && e.kind == Mill && !has(Rig))
                    k = Rig;
                if (k == Scout && count % 6 == 1)
                    k = Ranger;
                if (p.money < 1000 && !has(Mill) && k != Miner && k != Rig)
                    continue;
            }
            if (k >= 0 && (p.money > (map.landing ? 650 : 400) || k == Miner) && p.count < 64)
                command(1, {Train, id, 0, k});
        }
    if (count >= (difficulty == 2 ? 6 : 9) && tick > Hz * (difficulty == 2 ? 55 : 110)) {
        int target = map.home[0];
        for (auto &[id, e] : units)
            if (e.side == 1 && e.kind > Miner && spec[e.kind].damage && e.mode != Attack && e.moveTo < 0) {
                if (auto *hub = find(closest(0, Hub, target)); hub && visible(1, *hub) && e.kind != Ranger)
                    command(1, {Attack, id, 0, hub->id});
                else {
                    // Scout the known opposing drop zone before acquiring specific targets.
                    int best = 10000, dest = -1;
                    disk(target, 5, [&](int i) {
                        int v = dist2(i, target) * 10 + (i + id) % 7;
                        if (pass(e.kind, i) && v < best) {
                            dest = i;
                            best = v;
                        }
                    });
                    if (valid(dest))
                        command(1, {Sweep, id, dest, 0});
                }
            }
        if (!p.boost && p.sight[target] == 2)
            command(1, {Boost});
        if (p.sight[target] == 2)
            command(1, {Salvo, 0, target});
    }
}
void World::step() {
    if (winner != -1)
        return;
    updating = true;
    ++tick;
    for (auto &p : players)
        for (int *n : {&p.pulse, &p.salvo, &p.boost, &p.rush})
            if (*n)
                --*n;
    for (auto &f : effects)
        f.age++;
    effects.erase(
        std::remove_if(
            effects.begin(), effects.end(),
            [](auto f) {
                return f.age > (f.type == 7 ? 300 : f.type == 6 || f.type == 8 ? 46 : f.type == 5 ? 70 : 21);
            }),
        effects.end());
    logistics();
    if (difficulty && tick % (difficulty == 2 ? 20 : 40) == 0)
        ai();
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
        if (e.selling || e.disabled || e.hp <= 0)
            continue;
        if (e.mode == Capture) {
            takeover(e);
            continue;
        }
        if (e.kind == Jet) {
            int c = e.pos();
            const Entity *pad = (e.moveTo < 0 && !e.focus && e.mode == Stop && pass(Tank, c) && !busy[c])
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
                e.hp += spec[e.kind].hp * 3 * old / (4 * e.duration) -
                        spec[e.kind].hp * 3 * e.work / (4 * e.duration);
                if (!e.work) {
                    e.hp = std::min(spec[e.kind].hp, e.hp + 1);
                    if (map.landing && e.kind == Depot) {
                        e.starter = 1;
                        e.queue.push_front(Miner);
                        e.wait = spec[Miner].build;
                    }
                }
            }
            continue;
        }
        if (e.building())
            produce(e);
        if (e.kind == Miner && e.mode == Harvest) {
            harvest(e);
            continue;
        }
        if (e.shooting)
            e.shooting = std::max(0, e.shooting - (players[e.side].rush ? 2 : 1));
        if (spec[e.kind].damage && e.mode != Move) {
            auto *target = find(e.focus);
            if (!target || target->side == e.side || !visible(e.side, *target)) {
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
        if (e.moveTo >= 0)
            travel(e, e.moveTo);
        else if (e.mode == Move || e.mode == Sweep)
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
    for (int x : {tick, difficulty, nextId, winner, map.landing, map.home[0], map.home[1]})
        mix(x);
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
        }
    for (auto &p : players) {
        for (int x : {p.plan, p.progress, p.held, p.charge, p.faction, p.money, p.load, p.power, p.pulse,
                      p.boost, p.rush, p.salvo, p.count, p.banked})
            mix(x);
        for (int x : p.sight)
            mix(x);
    }
    for (int n = 0; n < Cells; n++) {
        mix(map.tile[n]);
        mix(map.amount[n]);
    }
    for (auto &[i, v] : units) {
        for (int x : {i,
                      v.side,
                      v.kind,
                      v.hp,
                      v.x,
                      v.y,
                      v.work,
                      v.wait,
                      v.moveTo,
                      v.focus,
                      v.mine,
                      v.cargo,
                      v.air,
                      v.starter,
                      v.captureTicks,
                      v.skin,
                      v.entrenched,
                      v.rank,
                      v.disabled,
                      v.selling,
                      v.repairing,
                      v.pause,
                      v.created,
                      v.duration,
                      v.rally,
                      v.shooting,
                      v.blocked,
                      v.mode,
                      int(v.queue.size())})
            mix(x);
        for (int k : v.queue)
            mix(k);
        mix(v.routeGoal);
        mix(int(v.detour.size()));
        for (int k : v.detour)
            mix(k);
    }
    for (auto &s : shots)
        for (int x : {s.x, s.y, s.tx, s.ty, s.life, s.total, s.damage, s.side, s.target, s.kind, s.shooter})
            mix(x);
    return h;
}
std::string World::save() const {
    std::ostringstream out;
    out << "WATCH3 " << tick << " " << difficulty << " " << hash() << " " << journal.size() << "\n"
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
    if (!(in >> version >> total >> bot >> sum >> n) || version != "WATCH3" || total < 0 || total > 360000 ||
        bot < 0 || bot > 2 || n < 0 || n > 120000)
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
    World w(m, bot);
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
