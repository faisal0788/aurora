#pragma once
#include "environment.hpp"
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
constexpr int MissionLimit = 32;
constexpr int SideLimit = 512, MaxPlayers = 8, Draw = MaxPlayers;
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
    Facility,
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
enum Ability {
    Standard,
    Barrage,
    Scatter,
    ArcBolt,
    Jammer,
    Leech,
    Suppress,
    Penetrate,
    SiegeFire,
    Sapper,
    Infiltrate,
    Marksman,
    Restore,
    Mend,
    Ward,
    Cloak,
    Detector,
    Reveal,
    Freight,
    Assay,
    Conscription,
    Fabrication,
    Recycle,
    Ambush,
    Refit,
    Guard,
    HarvestPower,
    Relocate,
    HoldFast,
    Plating,
    Hunter,
    Volley,
    Stasis,
    Salvage,
    Quake,
    StaticField,
    Blight,
    Scramble
};
enum TargetClass {
    Foot = 1,
    Armor = 2,
    Wing = 4,
    Hull = 8,
    Site = 16,
    Surface = Foot | Armor | Hull | Site,
    Any = Surface | Wing,
    Machines = Armor | Hull | Wing
};
constexpr int CardLimit = 377, RelayLab = 371;
struct Spec {
    const char *name;
    int cost, hp, build, watts, speed, damage, range, delay, sight, producer, radius;
    int slot = 0, role = -1, faction = -1, requiresKey = -1;
    Ability ability = Standard;
    int targets = Any, seats = 0;
    bool site() const { return role >= Hub && role < Miner; }
    bool infantry() const { return role == Scout || role == Tech || role == Ranger; }
};
extern const std::array<Spec, CardLimit> spec;
int fleetSlot(int faction, int kind);
const Spec &lookup(int faction, int key);
const char *specialty(const Spec &item);
const std::vector<int> &roster(int faction, bool mobile);

#include "combat.hpp"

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
    ReturnToBase,
    Board,
    Unload,
    Resequence,
    SetStance,
    GuardArea,
    Patrol,
    Escort,
    Occupy,
    Intercept,
    BeachAssault,
    Demolish,
    Veteran,
    AttackLocal
};
enum Formation { AutoFormation, LineFormation, ColumnFormation, WedgeFormation, DefensiveFormation };
enum Stance { Defensive, Aggressive, HoldFire };
// Directions are numbered clockwise from east in world space.
int facing8(int dx, int dy);
// Move and Sweep use bit 0 for append, bits 1..4 for facing+1,
// and Beta bits 5..11 for the surface group's speed cap. Zero = automatic.
constexpr int AppendWaypoint = 1, WaypointLimit = 8, PaceUnit = 32;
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
    {"Azure", "Storm front", "Fast recall  /  Air support", 300, true, 0, 120, 20, Chain, 7, 16, 240, 2},
    {"Ember", "Ashfall", "Heavy armor  /  Larger holds", 450, false, 0, 100, 0, DoubleVolley, 1, 64, 690, 4},
    {"Veil", "Neural lock", "Rapid training  /  Disruption", 300, false, 4, 105, 0, Disrupt, 1, 18, 125, 5}};
struct Placement {
    int slot = 0, side = 0;
};
enum Region { StandardMap, Calder, Ibis, Cedar, Saltwind, Frostline, Orchard, RegionCount };
struct RegionInfo {
    const char *name, *terrain, *brief;
    int seats;
};
inline constexpr RegionInfo regions[] = {
    {"", "", "", 0},
    {"Port Calder", "Metro harbor", "Take the river crossings between the high-rises.", 2},
    {"Ibis Delta", "Mangrove islands", "Control the causeways or outflank by sea.", 4},
    {"Cedar Pass", "Highland forest", "Guard the passes through the wooded ridge.", 2},
    {"Saltwind", "Desert oasis", "Hold the wells and the caravan roads.", 4},
    {"Frostline", "Arctic fjord", "Break through the narrow strip between fjords.", 2},
    {"Orchard Run", "Farmland", "Race down the lanes around the central lake.", 4},
};
static_assert(std::size(regions) == RegionCount);
struct Map {
    int region = StandardMap;
    // One-based story mission, or zero. Solo only. It changes a single rule:
    // the player's troops never open fire on a relay lab without an order.
    int mission = 0;
    static Map regional(int region);
    int treeSlot(int c) const {
        switch (region) {
        case Calder: case Orchard: return 81;
        case Cedar: return c % 4 ? 80 : 81;
        case Frostline: return 80;
        case Saltwind: case Ibis: return 82 + c % 2;
        default: return 80 + c % 4;
        }
    }
    std::map<int, Placement> placements;
    int count = 2, landing = 0;
    bool advanced = false;
    bool beta = false;
    Environment environment{};
    int crews[MaxPlayers] = {0, 1, 2, 0, 1, 2, 0, 1};
    int teams[MaxPlayers] = {0, 1, 2, 3, 4, 5, 6, 7};
    // -1 inherits the solo setting. Servers resolve it to a human seat.
    int bots[MaxPlayers] = {-1, -1, -1, -1, -1, -1, -1, -1};
    int personalities[MaxPlayers]{};
    bool canPlace(int c, Placement object) const;
    std::array<int, Cells> tile{}, amount{};
    int home[MaxPlayers]{};
    int offset(int center, int x, int y) const;
    static Map arena(int count, int seed = 0);
    static Map coast();
    static Map breakwater();
    bool playable() const;
    std::string encode() const;
    bool decode(const std::string &str);
};
#include "brain.hpp"
struct Side {
    Brain brain{};
    int kills = 0, deployed = 0; // Debrief counters, never consulted by gameplay.
    int faction = 0, plan = -1, progress = 0, held = 0, charge = 0;
    const Spec &item(int key) const { return lookup(faction, key); }
    bool finished() const { return plan >= 0 && progress == item(plan).build; }
    int funded() const { return plan < 0 ? 0 : (item(plan).cost * progress / item(plan).build); }
    int money = 3600, power = 0, load = 0, pulse = 0, salvo = 0, boost = 0, rush = 0, count = 0, banked = 0;
    std::array<unsigned char, Cells> sight{};
    bool powered() const { return load <= power; }
};
struct Entity {
    int id = 0, side = 0, kind = 0, hp = 0, x = 0, y = 0, oldX = 0, oldY = 0, dx = U, dy = 0;
    // World-space holding point and return reservation, in map cells.
    int orbit = -1, strip = 0, extend = 0;
    static bool fixedWingSlot(int slot) { return slot == 145 || (slot >= 169 && slot <= 176); }
    bool fixedWing() const { return kind == Jet && fixedWingSlot(skin); }
    // Advanced warfare. A station survives a sortie to refuel. Orders such
    // as move, stop and explicit attack dismiss it. Facing applies on arrival.
    int stance = Defensive, suppression = 0, ammo = 0, resupply = 0, veteranCooldown = 0, veteranTicks = 0;
    int station = -1, anchor = -1, escort = 0, duty = Stop, facing = -1, occupation = 0;
    int dock = 0, unloadTicks = 0;
    int ammoCapacity() const { return kind == Jet && stats().damage ? (fixedWing() ? 4 : 6) : 0; }
    bool submarine() const { return kind == Boat && (skin == 164 || skin == 163); }
    bool garrisoned() const { return occupation != 0; }
    int captureTicks = 0, starter = 0, air = Hz, oldAir = Hz;
    int skin = 0, disabled = 0, repairing = 0, selling = 0, rank = 0, entrenched = 0, pause = 0, created = 0,
        duration = 0;
    int recharge = 0, carrier = 0, shield = 0, marked = 0, slow = 0, burn = 0, hidden = 0;
    const Spec &stats() const { return skin ? spec[skin] : spec[kind]; }
    int reach() const { return stats().range + entrenched * 2 + (rank >= 3) + 2 * garrisoned(); }
    int paid(const Side &owner) const {
        return starter || queue.empty()
                   ? 0
                   : owner.item(queue.front()).cost * wait / owner.item(queue.front()).build;
    }
    int work = 0, wait = 0, moveTo = -1, focus = 0, mine = -1, cargo = 0, rally = -1;
    int shooting = 0, aimX = 0, aimY = 0, blocked = 0, mode = Stop;
    std::deque<int> queue, detour;
    int routeGoal = -1, bestDistance = Cells, stalledTicks = 0;
    int pace = 0, yieldUntil = 0, shelter = -1, reaction = 0;
    std::vector<Order> waypoints;
    int moveFailed = -1; // Feedback only. Time of last unreachable or stalled move.
    // Presentation events. Excluded from orders, occupancy and lockstep hashes.
    struct Release {
        int tick = -1, factory = -1, exit = -1;
    } release;
    int launchTick = -1; // Visual travel of the hydraulic cradle, also during overdrive.
    int lethalSlot = 0;  // Debrief only, never read by the simulation.
    bool dismantled = false;
    bool building() const { return kind < Miner; }
    int pos() const { return cell(x / U, y / U); }
    bool ready() const { return hp > 0 && work == 0 && !selling && !carrier; }
};
struct Shot {
    int x, y, tx, ty, life, total, damage, side, target, kind, shooter = 0;
    int sourceSlot = 0, launchAir = 0, targetAir = 0;
    // Presentation snapshot, independent of future steering or death of the launcher.
    int launchX = 0, launchY = 0, port = 0, impactSlot = 0;
    bool missile() const {
        switch (sourceSlot) {
        case 99:
        case 109:
        case 153:
        case 168:
        case 170:
        case 171:
            return true;
        default:
            return false;
        }
    }
};
struct Effect {
    int x, y, age, type, slot = 0, side = 0, dx = U, air = 0, owner = -1;
    int dy = 0, work = 0, duration = 0;
    int lethalSlot = 0;
    // Replay the fading exhaust at the impact location without a render-frame cache.
    Shot exhaust{};
    int lifetime() const { return type == 7 ? 301 : type == 6 || type == 8 ? 47 : type == 5 ? 71 : 22; }
};
struct Entry {
    int tick, side;
    Order order;
};
// Optional observer for headless balance runs. Never read by game rules.
// Damage credit is capped at remaining HP and excludes friendly fire.
struct DesignStats {
    int deployed = 0, kills = 0, damage = 0, value = 0;
};
using BattleStats = std::array<DesignStats, CardLimit>;
// Neutral targets never join a player's army or the automatic targeting index.
// Their stable, one-based map indices are negative only in focus and projectile IDs.
struct Local {
    int slot, hp, x, y, oldX, oldY;
    int dx = 0, dy = 0, rest = 0, leg = 0;
    // Streets rules: the cell being crossed, its entry and exit headings, the
    // start of the curve and how far along it the car has come.
    int at = 0, in = 0, out = 0, part = 0, speed = 0, fromX = 0, fromY = 0;
    int then = -1; // Exit reserved in the next cell, once too close to stop.
    int pos() const { return cell(x / U, y / U); }
    bool tree() const { return slot >= 80 && slot <= 83; }
    bool animal() const { return slot >= 200 && slot < 300; }
    bool vehicle() const { return slot >= 118 && slot <= 144; }
    int maxHP() const { return tree() ? 48 : animal() ? 28 : vehicle() ? 85 : 360; }
    const char *label() const;
};
class World {
  public:
    BattleStats *metrics = nullptr;
    Map map, start;
    std::map<int, Entity> units;
    std::vector<Shot> shots;
    std::vector<Local> locals;
    int mobileLocals = 0;
    std::vector<Effect> effects;
    std::array<int, Cells> walls{}, busy{}, airspace{}, spatial{};
    static constexpr int BridgeHP = 360;
    std::array<int, Cells> bridges{}, wrecks{}; // 0 ordinary, positive HP/ticks, -1 collapsed deck.
    int cover(int c, int viewer = -1) const;
    int elevation(int c) const;
    std::array<Side, MaxPlayers> players;
    std::vector<Entry> journal;
    int tick = 0, nextId = 1, winner = -1, difficulty = 1;
    // First enabled in WATCH12 solo skirmishes. Network hosts, campaigns
    // and older recordings retain their original commander decisions.
    bool adaptiveAI = false;
    // First enabled in WATCH15. Cars keep to lanes and round their corners.
    // Hosts and older recordings retain the original cell-by-cell traffic.
    bool streets = false;
    explicit World(const Map &scenario = Map::coast(), int bot = 1, bool adaptive = false, bool lanes = false);
    bool active(int s) const { return unsigned(s) < MaxPlayers && s < map.count; }
    bool allied(int a, int b) const { return active(a) && active(b) && map.teams[a] == map.teams[b]; }
    bool won(int s) const { return allied(s, winner); }
    bool eliminated(int s) const { return !active(s) || (defeated & (1 << s)) != 0; }
    int botLevel(int s) const {
        if (!active(s))
            return 0;
        return map.bots[s] < 0 ? (s ? difficulty : 0) : map.bots[s];
    }
    Entity *find(int id);
    const Entity *find(int id) const;
    int create(int team, int type, int place, bool built = true);
    const char *requirement(int team, int kind) const;
    bool canDeploy(const Entity &e) const;
    int holdSize(int s) const {
        return map.landing ? doctrines[players[s].faction].capacity
                           : (players[s].faction == Ember ? 345 : 300);
    }
    bool canBuild(int team, int type, int place) const;
    bool visible(int team, const Entity &u) const;
    bool radarVisible(int team, const Entity &u) const;
    int sightLoss() const { return sightPenalty; }
    int radarLoss() const { return radarPenalty; }
    bool pass(int kind, int c) const;
    int passengers(int id) const;
    bool canHit(const Entity &actor, const Entity &enemy) const;
    std::vector<Order> formation(int side, const std::vector<int> &ids, int goal, int verb = Move,
                                 bool append = false, int shape = AutoFormation, int facing = -1) const;
    bool command(int side, Order o);
    void step();
    uint64_t hash() const;
    std::string save() const;
    bool restore(const std::string &text);
    void survey();
    int closest(int team, int kind, int from) const;

  private:
    using Dist = std::array<short, Cells>;
    // Derived from map conditions and the normal shared survey every tick.
    int sightPenalty = 0, radarPenalty = 0;
    std::vector<std::array<unsigned char, Cells>> radar;
    std::map<int, Dist> flow;
    bool updating = false;
    std::vector<int> next;
    int query(const Entity &u) const;
    void refresh();
    void seedLocals();
    void moveLocals();
    bool street(int c) const;
    int chooseExit(const Local &a, int index, int c, int heading) const;
    void moveTraffic();
    void hitLocals(const Shot &s, int x, int y, int radius);
    Entity localTarget;
    Entity *focusTarget(int id);
    void logistics();
    void board(Entity &e);
    bool unload(Entity &transport);
    void pulse(Entity &e);
    void payload(const Shot &s, Entity &victim);
    bool benefit(int side, Ability a) const;

    void damage(Entity &v, int amount, int attacker = 0, int sourceSlot = 0);
    void takeover(Entity &tech);
    int defeated = 0;
    void ai(int s);
    const Dist &distances(int kind, int to, int range);
    int parking(const Entity &plane, const Entity &pad) const;
    void fly(Entity &plane);
    void travel(Entity &e, int to, int range = 0);
    void reposition(Entity &e, const Entity &enemy);
    void harvest(Entity &e);
    void strike(Entity &e, Entity &enemy);
    void produce(Entity &e);
    void cleanup();
    void impact(const Shot &s);
    void recalc();
    void crossings();
    bool assignment(Entity &e, Order o);
    bool serviceDuty(Entity &e);
    bool sortie(Entity &e);
    int adjustedHit(const Shot &s, Entity &v, int hit);
    void terrainHit(int c, int damage);
    bool targetInSector(const Entity &e, const Entity &v) const;
    void defendBuilding(Entity &e);
    void placeBlock(const Entity &e, int id);
};
const char *terrainName(int t);
} // namespace tide
