// Included inside namespace tide. Only information collected by the commander
// survives a decision. All fields are deterministic replay state.
enum class Personality { Balanced, Raider, Builder, Siege };
inline constexpr const char *personalityNames[] = {"Balanced", "Raider", "Builder", "Siege"};
inline constexpr const char *difficultyNames[] = {"Human", "Regular", "Veteran", "Expert"};

// Headless experiments can isolate the initial investment while leaving
// reactive defense intact. Live games and replays always start on Doctrine.
enum class SeaOpening { Doctrine, Never, Prefer };

struct Brain {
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
        return h;
    }
};
