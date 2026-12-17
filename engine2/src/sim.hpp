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
enum Kind { Hub, Reactor, Depot, Camp, Mill, Gun, Pad, Pier, Miner, Scout, Tank, Jet, Boat, KindCount };
struct Spec {
    const char *name;
    int cost, hp, build, watts, speed, damage, range, delay, sight, producer, radius;
};
extern const Spec spec[KindCount];
enum Verb { Move, Attack, Sweep, Build, Train, Stop, Rally, Harvest, Repair, Salvo, Boost, Cancel };
struct Order {
    int verb = 0, who = 0, at = 0, arg = 0;
    bool sane() const;
};
struct Map {
    std::array<int, Cells> tile{}, amount{};
    int home[2] = {0, 0};
    static Map coast();
    bool playable() const;
    std::string encode() const;
    bool decode(const std::string &str);
};
struct Side {
    int money = 3600, power = 0, load = 0, pulse = 0, salvo = 0, boost = 0, rush = 0, count = 0, banked = 0;
    std::array<unsigned char, Cells> sight{};
    bool powered() const { return load <= power; }
};
struct Entity {
    int id = 0, side = 0, kind = 0, hp = 0, x = 0, y = 0, oldX = 0, oldY = 0, dx = U, dy = 0;
    int work = 0, wait = 0, moveTo = -1, focus = 0, mine = -1, cargo = 0, rally = -1;
    int shooting = 0, aimX = 0, aimY = 0, blocked = 0, mode = Stop;
    std::deque<int> queue, detour;
    int routeGoal = -1;
    bool building() const { return kind < Miner; }
    int pos() const { return cell(x / U, y / U); }
    bool ready() const { return hp > 0 && work == 0; }
};
struct Shot {
    int x, y, tx, ty, life, total, damage, side, target, kind;
};
struct Effect {
    int x, y, age, type;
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
