#pragma once
#include "harbor.hpp"

namespace tide {
struct Goal {
    std::string label;
    int at;
    bool done;
};
struct Task {
    const char *text, *help;
    int at;
};
struct CampaignScene {
    int from, to;
    const char *speaker, *line;
};
struct Brief {
    const char *title, *type, *story, *ending;
    int faction, seconds;
    std::array<Task, 3> tasks;
    std::array<CampaignScene, 3> scenes;
};

// A director lives outside the simulation. Only accepted orders enter the
// journal. Rebind objective IDs to the initial map when loading a checkpoint.
struct Campaign : Harbor {
    static constexpr int count = 5, tutorial = 0, watch = 1, kiln = 2, echo = 3, dawn = 4;
    int chapter = -1;
    static Map map(int i);
    static const Brief &brief(int i);
    void identify(const World &initial, int i = watch);
    bool active() const { return chapter >= 0; }
    void advance(World &g);
    std::array<Goal, 3> goals(const World &g) const;
    std::string hint(const World &g) const;
    std::string outcome(const World &g) const;
    int target(const World &g) const;

  private:
    std::array<int, 3> sites{};
    static constexpr int passRaid = 57, passPeriod = 45, labRaid = 63, labPeriod = 52;
    static bool due(int second, int first, int period) {
        return second >= first && (second - first) % period == 0;
    }
    std::array<bool, 3> completed(const World &g) const;
    void orders(World &g) const;
};

inline const Brief &Campaign::brief(int i) {
    static const std::array<Brief, count> chapters{{
        {"First Landing",
         "Field training",
         "A distress call pulls Captain Mara off the ferry route and into Salt Bay.",
         "The transmitter falls silent. Across the bay, the ferries sound off.",
         Azure,
         480,
         {{{"Deploy the mobile HQ on open ground.", "Select it, then click Deploy.", cell(11, 19)},
           {"Bank your first load of crystals.", "Place a turbine, then a refinery near ore.", cell(6, 14)},
           {"Silence the relay before 08:00.", "Attack-move your squad east down the road.", cell(31, 22)}}},
         {{{cell(3, 5), cell(11, 19), "Mara",
            "Salt Bay, this is Mara. I can see your pier. Where is everybody?"},
           {cell(13, 20), cell(6, 14), "Mara",
            "No answer. Get the refinery running. We may be here a while."},
           {cell(19, 22), cell(31, 22), "Mara", "That call repeats every seven seconds. Cut the relay."}}}},
        {"Harbor Watch",
         "Defend and escort",
         "Ember guns have closed the channel. The last ferries are still at sea.",
         "The quay is clear. An Ember medic asks who ordered us into the channel.",
         Azure,
         600,
         {{{"Defend the western refinery until 10:00.", "Expect armor on the inland road.", cell(7, 13)},
           {"Escort a ferry to the central quay.", "The convoy sails automatically at 06:00.",
            Harbor::harbor()},
           {"Destroy or capture the eastern battery.", "Approach by water or take the ridge road.",
            Harbor::battery()}}},
         {{{cell(4, 4), cell(10, 5), "Mara", "Two ferries left. I know every kid on the first one."},
           {cell(20, 5), cell(31, 5), "Mara", "The pilots can make that turn if we hold the quay."},
           {cell(46, 16), cell(40, 10), "Mara", "Take out the headland gun before the convoy sails."}}}},
        {"Cinder Pass",
         "Break the siege",
         "Across the ridge, Ember foreman Orrin hears a second evacuation order.",
         "The clinic is safe. Both transmitters carried the same Veil signature.",
         Ember,
         360,
         {{{"Keep the pass clinic standing.", "Stage armor at the fork. Repair the clinic.", cell(21, 21)},
           {"Silence the north antenna by 06:00.", "Use Long fuses behind a screen of Anvils.", cell(40, 10)},
           {"Silence the south antenna by 06:00.", "Take the lower road or cut through the pass.",
            cell(40, 33)}}},
         {{{cell(10, 20), cell(21, 21), "Orrin",
            "The clinic got orders to move the wounded onto a firing range."},
           {cell(26, 17), cell(40, 10), "Orrin", "My sister signed those orders. She died last winter."},
           {cell(43, 26), cell(40, 33), "Orrin", "Two antennas, one voice. Bring them both down."}}}},
        {"Borrowed Voice",
         "Capture and hold",
         "Veil officer Sen traces the forged orders to an occupied relay lab.",
         "I found the firing orders. Every gun in the delta is aimed at the quay.",
         Veil,
         300,
         {{{"Capture the relay lab intact.", "Send an Artificer alone. Right-click the lab.", cell(27, 13)},
           {"Bank 4,500 credits in crystals.", "Train more Crawlers at your Siphon.", cell(6, 28)},
           {"Keep your Academy intact until 05:00.", "Hold the rise after the lab changes hands.",
            cell(31, 18)}}},
         {{{cell(6, 28), cell(16, 21), "Sen", "Orrin sent me the recording. I taught that machine to speak."},
           {cell(22, 8), cell(27, 13), "Sen",
            "Get me inside the lab. One shell through the racks ends the trail."},
           {cell(45, 20), cell(34, 17), "Sen",
            "Keep their patrols off the rise while I read the archive."}}}},
        {"Daybreak",
         "Two fronts",
         "Mara takes command of a mixed fleet to stop the automated barrage.",
         "All channels open. For the first time in days, I can hear the gulls.",
         Azure,
         480,
         {{{"Defend the ferry station.", "Keep a reserve on the south bank.", cell(31, 30)},
           {"Disable the west silo before 08:00.", "Break through with Orrin's armored column.",
            cell(14, 13)},
           {"Disable the east array before 08:00.", "Strike across the inlet with gunships.", cell(49, 13)}}},
         {{{cell(9, 8), cell(14, 13), "Orrin",
            "My crews are with you, Captain. The west silo is still counting."},
           {cell(55, 8), cell(49, 13), "Sen",
            "The east array has locked me out. You'll have to cut it by hand."},
           {cell(31, 21), cell(31, 30), "Mara", "All crews, on my signal. Give those ferries a sunrise."}}}},
    }};
    return chapters.at(i);
}
#include "campaign_maps.inc"
#include "campaign_director.inc"
} // namespace tide
