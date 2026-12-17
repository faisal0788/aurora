#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <deque>
#include <map>
#include <string>
#include <vector>

namespace tide {
constexpr int Width = 64, Height = 44, Cells = Width * Height, U = 256, Hz = 20;
constexpr int SideLimit = 512;
int cx(int c);
int cy(int c);
int cell(int x, int y);
int dist2(int a, int b);
constexpr bool valid(int i) {
    return i >= 0 && i < Cells;
}
enum Tile { Grass, Water, Sand, Road, Rock, Forest, Ore, TileCount };
enum Kind {
    Hub,
    Reactor,
    Depot,
    Camp,
    Mill,
    Gun,
    Pad,
    Pier,
    Lab,
    Array,
    Miner,
    Scout,
    Tank,
    Jet,
    Boat,
    Rig,
    Ranger,
    Tech,
    Heavy,
    KindCount
};
struct Spec {
    const char *name;
    int cost, hp, build, watts, speed, damage, range, delay, sight, producer, radius;
};
extern const Spec spec[KindCount];
enum Verb {
    Move,
    Attack,
    Sweep,
    Build,
    Train,
    Stop,
    Rally,
    Harvest,
    Repair,
    Salvo,
    Boost,
    Cancel,
    Commission,
    Hold,
    Scrap,
    Deploy,
    Service,
    Sell,
    Capture,
    Ultimate,
    ReturnToBase
};
struct Order {
    int verb = 0, who = 0, at = 0, arg = 0;
    bool sane() const;
};
enum Faction { Azure, Ember, Veil, FactionCount };
enum Payload { Chain, DoubleVolley, Disrupt };
struct Doctrine {
    const char *name, *powerName, *specialty;
    int capacity;
    bool recall;
    int trainingBonusPeriod, armorPercent, airBonus;
    Payload vanguard;
    int strikes, delay, damage, radius;
};
inline constexpr Doctrine doctrines[FactionCount] = {
    {"Azure", "Storm front", "Fast recall  /  Air support", 300, true, 0, 100, 13, Chain, 7, 16, 240, 2},
    {"Ember", "Ashfall", "Heavy armor  /  Larger holds", 450, false, 0, 120, 0, DoubleVolley, 1, 64, 690, 4},
    {"Veil", "Neural lock", "Rapid training  /  Disruption", 300, false, 4, 100, 0, Disrupt, 1, 18, 125, 5}};
struct Placement {
    int slot = 0, side = 0;
};
struct Map {
    std::map<int, Placement> placements;
    int crews[2] = {0, 1}, landing = 0;
    bool canPlace(int c, Placement object) const;
    std::array<int, Cells> tile{}, amount{};
    int home[2] = {0, 0};
    static Map coast();
    bool playable() const;
    std::string encode() const;
    bool decode(const std::string &str);
};
struct Side {
    int faction = 0, plan = -1, progress = 0, held = 0, charge = 0;
    bool finished() const { return plan >= 0 && progress == spec[plan].build; }
    int funded() const { return plan < 0 ? 0 : (spec[plan].cost * progress / spec[plan].build); }
    int money = 3600, power = 0, load = 0, pulse = 0, salvo = 0, boost = 0, rush = 0, count = 0, banked = 0;
    std::array<unsigned char, Cells> sight{};
    bool powered() const { return load <= power; }
};
struct Entity {
    int id = 0, side = 0, kind = 0, hp = 0, x = 0, y = 0, oldX = 0, oldY = 0, dx = U, dy = 0;
    int captureTicks = 0, starter = 0, air = Hz, oldAir = Hz;
    int skin = 0, disabled = 0, repairing = 0, selling = 0, rank = 0, entrenched = 0, pause = 0, created = 0,
        duration = 0;
    int reach() const { return spec[kind].range + entrenched * 2 + (rank >= 3); }
    int paid() const {
        return starter || queue.empty() ? 0 : spec[queue.front()].cost * wait / spec[queue.front()].build;
    }
    int work = 0, wait = 0, moveTo = -1, focus = 0, mine = -1, cargo = 0, rally = -1;
    int shooting = 0, aimX = 0, aimY = 0, blocked = 0, mode = Stop;
    std::deque<int> queue, detour;
    int routeGoal = -1;
    bool building() const { return kind < Miner; }
    int pos() const { return cell(x / U, y / U); }
    bool ready() const { return hp > 0 && work == 0 && !selling; }
};
struct Shot {
    int x, y, tx, ty, life, total, damage, side, target, kind, shooter = 0;
};
struct Effect {
    int x, y, age, type, slot = 0, side = 0, heading = 0;
};
struct Entry {
    int tick, side;
    Order order;
};
class World {
  public:
    Map map, start;
    std::map<int, Entity> units;
    std::vector<Shot> shots;
    std::vector<Effect> effects;
    std::array<int, Cells> walls{}, busy{}, airspace{}, spatial{};
    std::array<Side, 2> players;
    std::vector<Entry> journal;
    int tick = 0, nextId = 1, winner = -1, difficulty = 1;
    explicit World(const Map &scenario = Map::coast(), int bot = 1);
    Entity *find(int id);
    const Entity *find(int id) const;
    int create(int team, int type, int place, bool built = true);
    const char *requirement(int team, int kind) const;
    bool canDeploy(const Entity &e) const;
    int holdSize(int s) const { return map.landing ? doctrines[players[s].faction].capacity : 300; }
    bool canBuild(int team, int type, int place) const;
    bool visible(int team, const Entity &u) const;
    bool pass(int kind, int c) const;
    bool command(int side, Order o);
    void step();
    uint64_t hash() const;
    std::string save() const;
    bool restore(const std::string &text);
    void survey();
    int closest(int team, int kind, int from) const;

  private:
    using Dist = std::array<short, Cells>;
    std::map<int, Dist> flow;
    bool updating = false;
    std::vector<int> next;
    int query(const Entity &u) const;
    void refresh();
    void logistics();
    void damage(Entity &v, int amount, int attacker = 0);
    void takeover(Entity &tech);
    void ai();
    const Dist &distances(int kind, int to, int range);
    void travel(Entity &e, int to, int range = 0);
    void harvest(Entity &e);
    void strike(Entity &e, Entity &enemy);
    void produce(Entity &e);
    void cleanup();
    void impact(const Shot &s);
    void recalc();
    void placeBlock(const Entity &e, int id);
};
const char *terrainName(int t);
} // namespace tide
