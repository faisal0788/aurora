#pragma once
#include "catalog.hpp"
#include "sim.hpp"

namespace tide {
namespace script {
// The people on the radio. Ada is heard once, in her own recording. Every
// other time it is the machine at Gannet Light speaking with her voice.
enum Speaker { Light, Mara, Ilo, Orrin, Sen, Ada, SpeakerCount };
struct Role {
    const char *name, *post;
    unsigned color;
};
inline constexpr Role cast[SpeakerCount] = {{"The Light", "Gannet Light", 0xffd98a},
                                            {"Mara", "Captain, Azure", 0x6fc7ff},
                                            {"Ilo", "Rifleman, Azure", 0x8fe0ff},
                                            {"Orrin", "Engineer, Ember", 0xff8a5c},
                                            {"Sen", "Engineer, Veil", 0xc59bff},
                                            {"Ada", "Gannet Light", 0xffe9b8}};
struct Words {
    int who;
    const char *text;
};
enum Name {
#define LINE(name, who, text) name,
#include "campaign_script.inc"
#undef LINE
    Count,
    None = -1
};
inline constexpr Words lines[] = {
#define LINE(name, who, text) {who, text},
#include "campaign_script.inc"
#undef LINE
};
static_assert(std::size(lines) == Count);
} // namespace script

struct Goal {
    std::string label;
    int at = -1;
    bool done = false;
};
// A camera move over a staged copy of the battlefield. Positions are cells.
struct CameraMove {
    int line;
    float hold, x0, y0, x1, y1, zoom0, zoom1, turn0, turn1, tilt0, tilt1;
};
struct Brief {
    const char *title, *place, *type, *story, *lesson;
    int faction;
    std::vector<CameraMove> opening, ending, alternate;
};

// The director lives outside the simulation. It only issues ordinary orders,
// so the journal still replays by itself. The five integers below are the
// whole external state. Everything else is rebuilt from the initial map.
struct Campaign {
    enum Mission { LowWater, Foothold, HarborWatch, CinderPass, DeadAir, CommonFrequency, TheLight };
    static constexpr int count = 7;
    int chapter = -1;
    int stage = 0, since = 0, flags = 0, relaxed = 0;
    int result = -1;
    std::vector<int> radio; // Spoken lines waiting for the client. Not saved.

    static Map map(int i);
    static Map stageMap(int i, bool ending);
    static void perform(World &g, int i, bool ending, int variant);
    static const Brief &brief(int i);
    // The chapter whose terrain this is, or -1. Used for authored scenery.
    static int recognize(const Map &m);
    static int lighthouse(int i) { return i == TheLight ? cell(56, 10) : -1; }

    bool active() const { return chapter >= 0; }
    void identify(const World &initial, int i, int ease = 0);
    void advance(World &g);
    std::vector<Goal> goals(const World &g) const;
    std::string hint(const World &g) const;
    std::string outcome(const World &g) const;
    int target(const World &g) const;
    // Seconds left on a visible clock, or -1 when the mission is untimed.
    int clock(const World &g) const;
    int limit() const { return (relaxed ? 780 : 540) * Hz; }
    bool lampSaved() const { return flags & LampSaved; }
    bool friendly(const World &g, int id) const {
        auto e = g.find(id);
        return e && e->side == 0 && e->hp > 0;
    }
    int site(int n) const { return sites[n]; }
    static constexpr int WatchHold = 75 * Hz, LabHold = 150 * Hz;

  private:
    enum Flag { LampSaved = 1 << 20, FerryIn = 1 << 21 };
    std::array<int, 8> sites{};
    std::vector<int> squad; // Named opponents placed on the map.
    bool offline(const World &g, int n) const { return !g.find(sites[n]) || friendly(g, sites[n]); }
    bool say(int bit, int line);
    void enter(const World &g, int next, int line = script::None);
    int fallen(const World &g) const;
    bool routed(const World &g, int first, int n) const;
    void muster(World &g, int side, int producer, int slot, int n = 1) const;
    void assault(World &g, int side, int dest, int most, int via = -1, bool naval = false) const;
    bool wave(const World &g, int first, int period) const;
    int strength(const World &g, int first, int each) const;
    void lowWater(World &g);
    void foothold(World &g);
    void harborWatch(World &g);
    void cinderPass(World &g);
    void deadAir(World &g);
    void commonFrequency(World &g);
    void theLight(World &g);
};
#include "campaign_story.inc"
#include "campaign_maps.inc"
#include "campaign_stage.inc"
#include "campaign_director.inc"
} // namespace tide
