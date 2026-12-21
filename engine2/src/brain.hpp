// Included inside namespace tide. Only information collected by the commander
// survives a decision. All fields are deterministic replay state.
enum class Personality { Balanced, Raider, Builder, Siege };
inline constexpr const char *personalityNames[] = {"Balanced", "Raider", "Builder", "Siege"};
inline constexpr const char *commanderPlans[] = {
    "Combined arms and coordinated air strikes",
    "Early feints and flanking raids on income",
    "Fortified expansions and covered ambushes",
    "Artillery with escorts and concentrated fire"};
// This ID is serialized in maps, saves and replays. Keep existing IDs stable.
// It is a pacing preset, not a skill level above Expert.
inline constexpr int Beginner = 4;
inline constexpr const char *difficultyNames[] = {"Human", "Regular", "Veteran", "Expert", "Beginner"};
constexpr int nextDifficulty(int level) {
    return level <= 0 ? Beginner : level == Beginner ? 1 : level == 3 ? 0 : level + 1;
}

// Headless experiments can isolate the initial investment while leaving
// reactive defense intact. Live games and replays always start on Doctrine.
enum class SeaOpening { Doctrine, Never, Prefer };

// Persistent decisions for one Advanced Warfare operation. Keep actual
// members, so losses never transfer a flanking order to the next unit.
struct Operation {
    int front = -1, ambush = -1, flank = -1, bait = 0, pullback = 0;
    int strength = 0, wingUntil = 0;
    std::array<int, 4> wing{};
    std::map<int, int> recovering; // Friendly unit id -> field repair deadline
};

struct Brain {
    Operation operation;
    SeaOpening opening = SeaOpening::Doctrine;
    int nextLanding = 0, nextRaid = 0;
    int scout = 0, explore = -1, opponent = -1, objective = -1;
    int rally = -1, launch = 0, column = 0, waves = 0, regroup = 0, built = 0;
    std::array<int, static_cast<int>(ArmorClass::Count)> threat{};
    // Position -> last observed owner and kind. No live enemy references.
    std::map<int, std::pair<int, int>> contacts;
    uint64_t hash() const {
        uint64_t h = 14695981039346656037ull;
        auto mix = [&](int v) { h = (h ^ uint32_t(v)) * 1099511628211ull; };
        for (int v : {scout, explore, opponent, objective, rally, launch, column, waves, regroup, built})
            mix(v);
        mix(int(opening));
        mix(nextLanding);
        mix(nextRaid);
        for (int v : threat)
            mix(v);
        mix(int(contacts.size()));
        for (const auto &[pos, seen] : contacts) {
            mix(pos);
            mix(seen.first);
            mix(seen.second);
        }
        // The empty operation contributes no bytes to Classic hashes.
        const auto &op = operation;
        if (op.front != -1 || !op.recovering.empty()) {
            for (int v : {op.front, op.ambush, op.flank, op.bait, op.pullback,
                          op.strength, op.wingUntil})
                mix(v);
            for (int id : op.wing)
                mix(id);
            mix(int(op.recovering.size()));
            for (const auto &[id, until] : op.recovering) {
                mix(id);
                mix(until);
            }
        }
        return h;
    }
};
