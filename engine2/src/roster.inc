static constexpr Spec common[] = {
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
    {"Workshop", 550, 620, 115, -16, 0, 0, 0, 0, 8, -1, 1},
    {"Prospector", 470, 320, 100, 0, 27, 0, 0, 0, 7, Depot, 0},
    {"Scout", 95, 96, 42, 0, 35, 11, 5, 9, 10, Camp, 0},
    {"Bastion", 350, 410, 88, 0, 30, 58, 7, 28, 9, Mill, 0},
    {"Kestrel", 460, 215, 105, 0, 65, 38, 6, 13, 12, Pad, 0},
    {"Corsair", 490, 520, 115, 0, 39, 64, 10, 26, 12, Pier, 0},
    {"Mobile HQ", 1350, 860, 191, 0, 22, 0, 0, 0, 12, Mill, 0},
    {"Hound", 140, 125, 50, 0, 57, 85, 1, 15, 11, Camp, 0},
    {"Engineer", 310, 80, 68, 0, 30, 0, 0, 0, 8, Camp, 0},
    {"Vanguard", 865, 750, 164, 0, 23, 98, 8, 29, 11, Mill, 0}};
static_assert(sizeof(common) / sizeof(Spec) == KindCount);

// Each purchase resolves to a specific studio slot. The short keys keep
// common orders useful to the AI and to scripted matches across all fleets.
int fleetSlot(int faction, int kind) {
    static constexpr int slots[FactionCount][KindCount] = {
        {300, 304, 302, 303, 301, 316, 318, 309, 306, 311, 305, 107, 200, 100, 170, 155, 102, 228, 203, 114},
        {323, 327, 325, 326, 324, 338, 369, 336, 329, 335, 328, 93, 201, 91, 171, 156, 92, 209, 227, 90},
        {341, 345, 343, 344, 342, 349, 360, 354, 347, 358, 346, 105, 247, 101, 151, 162, 103, 263, 245, 113}};
    return unsigned(faction) < FactionCount && unsigned(kind) < KindCount ? slots[faction][kind] : 0;
}
const std::array<Spec, CardLimit> spec = [] {
    std::array<Spec, CardLimit> table{};
    for (int k = 0; k < KindCount; k++) {
        table[k] = common[k];
        table[k].role = k;
        for (int crew = 0; crew < FactionCount; crew++) {
            int slot = fleetSlot(crew, k);
            auto &d = table[slot] = table[k];
            d.slot = slot;
            d.faction = crew;
        }
    }
    auto core = [&](int slot, const char *name, Ability a, int targets = Any) -> Spec & {
        auto &d = table[slot];
        d.name = name;
        d.ability = a;
        d.targets = targets;
        return d;
    };
    auto unit = [&](int crew, int slot, const char *name, int role, int from, int need, Ability a,
                    int targets, int price, int hp, int time, int speed, int damage, int reach, int reload,
                    int sight, int seats = 0) {
        table[slot] = {name, price, hp,   time, 0,    speed, damage, reach,   reload, sight,
                       from, 0,     slot, role, crew, need,  a,      targets, seats};
    };
    auto site = [&](int crew, int slot, const char *name, int role, int need, Ability a, int price, int hp,
                    int time, int grid, int sight, int radius, int targets = 0, int damage = 0, int reach = 0,
                    int reload = 0) {
        table[slot] = {name,  price, hp,     time, grid, 0,    damage, reach, reload,
                       sight, -1,    radius, slot, role, crew, need,   a,     targets};
    };
    // Azure relies on sensors, long range and combined arms.
    core(300, "Command", Standard);
    core(304, "Turbine", Standard);
    core(302, "Refinery", Standard);
    core(303, "Garrison", Standard);
    core(301, "Foundry", Standard);
    core(316, "Pillbox", Suppress, Surface);
    core(318, "Airstrip", Standard);
    core(309, "Shipyard", Standard);
    core(306, "Optics lab", Standard);
    core(311, "Storm array", Standard);
    core(305, "Service bay", Mend);
    core(107, "Skipper", Relocate);
    core(200, "Rifleman", HoldFast);
    core(100, "Bastion", Standard, Surface);
    core(170, "Kestrel", Standard);
    core(155, "Corsair", Hunter);
    core(102, "Mobile HQ", Standard);
    core(228, "Tracker", Detector, Foot);
    core(203, "Engineer", Standard);
    core(114, "Sunlance", ArcBolt);
    site(Azure, 307, "Sea wall", Gun, Reactor, Plating, 65, 420, 23, 0, 3, 0);
    site(Azure, 308, "Skyguard", Gun, Camp, Volley, 430, 430, 95, -16, 11, 0, Wing, 48, 10, 20);
    site(Azure, 310, "Relay", Facility, Lab, Relocate, 1210, 600, 168, -36, 10, 1);
    site(Azure, 312, "Arc tower", Gun, Lab, ArcBolt, 830, 480, 150, -39, 10, 0, Surface, 87, 9, 35);
    site(Azure, 313, "Far lens", Facility, Lab, Reveal, 1100, 500, 175, -32, 18, 1);
    site(Azure, 314, "Haze dome", Facility, Lab, Cloak, 950, 520, 162, -45, 8, 1);
    site(Azure, 315, "Longbow", Gun, 306, SiegeFire, 1150, 660, 191, -42, 13, 1, Surface, 160, 12, 64);
    site(Azure, 317, "Ore sorter", Facility, Depot, Assay, 920, 710, 155, -20, 8, 1);
    site(Azure, 319, "Beacon", Facility, Pad, Detector, 650, 480, 114, -16, 14, 1);
    site(Azure, 320, "Automata", Facility, Mill, Fabrication, 850, 580, 141, -23, 8, 1);
    site(Azure, 321, "Sandbags", Gun, Reactor, Guard, 45, 170, 19, 0, 3, 0);
    site(Azure, 322, "Barricade", Gun, Camp, Plating, 110, 610, 31, 0, 4, 0);
    site(Azure, 348, "Blast wall", Gun, Mill, Guard, 190, 700, 46, -2, 5, 0);

    unit(Azure, 104, "Bulwark", Tank, Mill, 305, Guard, Surface, 910, 770, 167, 24, 33, 6, 19, 9, 5);
    unit(Azure, 109, "Switchback", Tank, Mill, -1, Volley, Any, 455, 275, 88, 46, 24, 7, 15, 10, 1);
    unit(Azure, 116, "Wisp", Tank, Mill, 320, Jammer, Machines, 560, 255, 86, 49, 34, 7, 22, 10);
    unit(Azure, 117, "Pike", Tank, Mill, 305, Penetrate, Armor | Site, 615, 360, 125, 37, 74, 8, 32, 10);
    unit(Azure, 118, "Lifeline", Tank, Mill, Camp, Restore, 0, 340, 210, 75, 42, 0, 0, 0, 9);
    unit(Azure, 129, "Trebuchet", Tank, Mill, Lab, SiegeFire, Surface, 830, 250, 135, 22, 119, 12, 61, 10);
    unit(Azure, 130, "Dazzle", Tank, Mill, 314, Ambush, Surface, 770, 290, 133, 35, 63, 7, 25, 10);
    unit(Azure, 136, "Pathfinder", Tank, Mill, -1, Detector, Foot, 240, 162, 53, 58, 15, 5, 10, 13, 2);
    unit(Azure, 146, "Gull", Jet, Pad, -1, Freight, 0, 520, 305, 106, 59, 0, 0, 0, 11, 6);
    unit(Azure, 152, "Breakwater", Boat, Pier, Pad, Volley, Wing, 665, 530, 135, 36, 42, 11, 20, 13);
    unit(Azure, 158, "Flatdeck", Boat, Pier, Lab, Barrage, Surface, 1280, 920, 234, 26, 106, 13, 52, 11);
    unit(Azure, 160, "Ferry", Boat, Pier, -1, Freight, 0, 380, 465, 86, 48, 0, 0, 0, 9, 8);
    unit(Azure, 168, "Merlin", Jet, Pad, Lab, Scatter, Surface, 690, 275, 135, 53, 42, 7, 21, 11);
    unit(Azure, 169, "Petrel", Jet, Pad, Pier, Hunter, Hull, 490, 230, 94, 79, 76, 8, 22, 14);
    unit(Azure, 172, "Swift", Jet, Pad, 319, Volley, Wing, 390, 170, 81, 87, 22, 9, 15, 13);
    unit(Azure, 174, "Surveyor", Jet, Pad, Lab, Reveal, 0, 580, 155, 110, 86, 0, 0, 0, 17);
    unit(Azure, 204, "Updraft", Jet, Camp, Pad, Suppress, Any, 335, 118, 80, 43, 17, 6, 14, 11);
    unit(Azure, 205, "Ghost", Scout, Camp, Lab, Ambush, Foot | Site, 580, 140, 114, 44, 50, 8, 28, 12);
    unit(Azure, 215, "Phase gun", Scout, Camp, 310, Stasis, Machines | Foot, 640, 128, 121, 34, 31, 8, 30,
         10);
    unit(Azure, 216, "Wiretap", Scout, Camp, Lab, Infiltrate, Site, 440, 103, 93, 51, 16, 2, 39, 13);
    unit(Azure, 217, "Ranger", Scout, Camp, Lab, Penetrate, Surface, 675, 235, 125, 41, 48, 7, 20, 11);
    unit(Azure, 218, "Marine", Scout, Camp, Pad, HoldFast, Surface, 205, 125, 53, 41, 18, 6, 11, 9);
    unit(Azure, 221, "Glass eye", Scout, Camp, 306, Marksman, Foot, 500, 89, 112, 32, 118, 11, 47, 13);
    unit(Azure, 224, "Cutlass", Scout, Camp, Lab, Sapper, Surface, 795, 241, 139, 48, 42, 5, 15, 12);
    unit(Azure, 246, "Lancer", Scout, Camp, Mill, Penetrate, Machines, 260, 147, 68, 30, 34, 7, 24, 10);
    unit(Azure, 265, "Echo", Boat, Pier, Lab, Stasis, Hull, 475, 238, 87, 62, 46, 5, 21, 11);

    // Ember fields durable columns, bombardment vessels and heavy industry.
    core(323, "Citadel", Standard);
    core(327, "Kiln", Standard);
    core(325, "Smelter", Standard);
    core(326, "Drill hall", Standard);
    core(324, "Steelworks", Standard);
    core(338, "Flak nest", Scatter, Any);
    core(369, "Runway", Standard);
    core(336, "Dry dock", Standard);
    core(329, "War lab", Standard);
    core(335, "Ash silo", Standard);
    core(328, "Motor pool", Mend);
    core(93, "Ox", Plating).hp = 412;
    core(201, "Regular", HoldFast).damage = 13;
    core(91, "Anvil", Plating, Surface).speed = 27;
    core(171, "Cinder", Scatter).speed = 55;
    core(156, "Avalanche", SiegeFire, Surface).range = 10;
    core(92, "Mobile HQ", Standard);
    core(209, "Mastiff", Detector, Foot).hp = 154;
    core(227, "Machinist", Standard).speed = 32;
    core(90, "Juggernaut", Volley, Surface).hp = 865;
    site(Ember, 330, "Iron wall", Gun, Reactor, Plating, 85, 570, 25, 0, 3, 0);
    site(Ember, 331, "Torch", Gun, Camp, Suppress, 300, 410, 76, -9, 7, 0, Surface, 28, 6, 12);
    site(Ember, 332, "Aegis vault", Facility, Lab, Ward, 1240, 815, 213, -42, 9, 1);
    site(Ember, 333, "Watch post", Facility, Camp, Detector, 650, 480, 125, -16, 14, 1);
    site(Ember, 334, "Surge coil", Gun, Mill, ArcBolt, 735, 600, 131, -32, 10, 0, Surface, 85, 9, 32);
    site(Ember, 337, "Core plant", Reactor, Lab, HarvestPower, 950, 950, 162, 330, 8, 1);
    site(Ember, 339, "Forge", Facility, Mill, Fabrication, 990, 830, 171, -24, 9, 1);
    site(Ember, 340, "Casemate", Gun, Camp, Guard, 525, 865, 112, -6, 9, 1, Surface, 31, 7, 14);
    site(Ember, 359, "Palisade", Gun, Mill, Penetrate, 620, 730, 135, -18, 10, 1, Armor | Hull, 82, 9, 28);
    unit(Ember, 94, "Packer", Miner, Depot, 328, Refit, 0, 690, 550, 127, 29, 0, 0, 0, 9);
    unit(Ember, 95, "Jackal", Tank, Mill, -1, Scatter, Any, 480, 352, 95, 44, 21, 7, 14, 10, 4);
    unit(Ember, 96, "Dynamo", Tank, Mill, 334, ArcBolt, Surface, 770, 408, 142, 30, 71, 7, 33, 10);
    unit(Ember, 97, "Needle", Tank, Mill, -1, Jammer, Armor | Foot, 345, 121, 65, 67, 42, 1, 13, 8);
    unit(Ember, 98, "Powder keg", Tank, Mill, Lab, Quake, Surface, 660, 210, 128, 37, 335, 1, 60, 8);
    unit(Ember, 99, "Long fuse", Tank, Mill, 339, Barrage, Surface, 790, 227, 146, 26, 154, 13, 74, 11);
    unit(Ember, 110, "Mule", Tank, Mill, -1, Freight, Foot, 435, 482, 88, 43, 14, 5, 14, 9, 7);
    unit(Ember, 123, "Tender", Tank, Mill, 328, Mend, 0, 385, 244, 79, 40, 0, 0, 0, 8);
    unit(Ember, 144, "Hammer", Tank, Mill, Lab, SiegeFire, Surface, 890, 526, 152, 21, 91, 9, 37, 10);
    unit(Ember, 147, "Shrike", Jet, Pad, -1, Suppress, Surface, 540, 280, 106, 59, 22, 6, 13, 11, 3);
    unit(Ember, 148, "Rook", Jet, Pad, 333, Freight, 0, 615, 360, 112, 67, 0, 0, 0, 12, 8);
    unit(Ember, 149, "Firebird", Jet, Pad, Lab, SiegeFire, Surface, 770, 315, 152, 46, 85, 8, 35, 11);
    unit(Ember, 150, "Overcast", Jet, Pad, 339, Barrage, Surface, 1230, 645, 244, 22, 156, 7, 65, 13);
    unit(Ember, 153, "Monitor", Boat, Pier, -1, Volley, Any, 575, 480, 114, 42, 39, 7, 23, 9);
    unit(Ember, 154, "Ironclad", Boat, Pier, Lab, SiegeFire, Surface, 935, 860, 183, 28, 117, 11, 46, 11);
    unit(Ember, 157, "Flagship", Boat, Pier, 339, Ward, Surface, 1350, 1080, 259, 25, 90, 10, 34, 13);
    unit(Ember, 159, "Skate", Boat, Pier, 333, Scatter, Wing | Hull, 420, 285, 81, 62, 30, 9, 17, 11);
    unit(Ember, 164, "Lamprey", Boat, Pier, Lab, Ambush, Hull | Site, 695, 375, 126, 35, 83, 9, 32, 12);
    unit(Ember, 175, "Caravan", Jet, Pad, -1, Freight, 0, 570, 315, 102, 62, 0, 0, 0, 10, 9);
    unit(Ember, 202, "Coil guard", Scout, Camp, Mill, ArcBolt, Surface, 310, 182, 79, 29, 32, 6, 24, 10);
    unit(Ember, 207, "Fuse", Scout, Camp, Mill, Sapper, Surface, 320, 111, 76, 41, 56, 3, 29, 9);
    unit(Ember, 208, "Fallout", Scout, Camp, 337, Blight, Surface, 635, 179, 130, 26, 43, 7, 29, 10);
    unit(Ember, 225, "Gunner", Scout, Camp, -1, Scatter, Foot | Wing, 195, 113, 55, 34, 16, 7, 13, 9);
    unit(Ember, 226, "Breach", Scout, Camp, Mill, Quake, Site | Armor, 235, 82, 64, 55, 224, 1, 48, 7);
    unit(Ember, 248, "Marshal", Scout, Camp, Lab, Guard, Any, 755, 280, 151, 40, 49, 7, 19, 12);
    unit(Ember, 258, "Comet", Jet, Camp, Pad, Penetrate, Machines, 415, 144, 83, 49, 31, 7, 17, 10);

    // Veil trades staying power for scouting, disruption and ambushes.
    core(341, "Sanctum", Standard);
    core(345, "Flux cell", Standard);
    core(343, "Siphon", Standard);
    core(344, "Academy", Standard);
    core(342, "Shaper", Standard);
    core(349, "Watch eye", Jammer);
    core(360, "Sky port", Standard);
    core(354, "Tide pool", Standard);
    core(347, "Mind lab", Standard);
    core(358, "Lock array", Standard);
    core(346, "Splice bay", Mend);
    core(105, "Crawler", Salvage).speed = 26;
    core(247, "Initiate", HoldFast).speed = 39;
    // Fast leech chassis trade initial protection for sustained fighting.
    auto &glider = core(101, "Glider", Leech, Surface);
    glider.speed = 41;
    glider.hp = 315;
    glider.cost = 410;
    glider.damage = 48;
    auto &halo = core(151, "Halo", Leech);
    halo.hp = 198;
    halo.damage = 29;
    halo.cost = 545;
    core(162, "Skimmer", Suppress).speed = 50;
    core(103, "Mobile HQ", Standard);
    core(263, "Seeker", Detector, Foot).speed = 66;
    core(245, "Artificer", Standard).sight = 11;
    core(113, "Mesmer", Jammer).speed = 28;
    table[113].damage = 82;
    site(Veil, 350, "Antenna", Facility, Camp, Detector, 525, 425, 95, -13, 13, 1);
    site(Veil, 351, "Brood tank", Facility, Mill, Conscription, 855, 625, 152, -24, 9, 1);
    site(Veil, 352, "Null spire", Gun, 350, StaticField, 730, 475, 137, -31, 10, 0, Any, 38, 8, 24);
    site(Veil, 353, "Veil field", Facility, Lab, Cloak, 940, 540, 162, -30, 9, 1);
    site(Veil, 355, "Mind lens", Gun, Lab, Stasis, 875, 580, 152, -28, 11, 0, Foot | Armor, 46, 9, 22);
    site(Veil, 356, "Reclaimer", Facility, Depot, Recycle, 675, 571, 133, -14, 8, 1);
    site(Veil, 357, "Mutation vat", Facility, Lab, Refit, 1080, 620, 194, -37, 10, 1);
    site(Veil, 361, "Resonator", Facility, 347, Reveal, 1010, 634, 181, -28, 17, 1);
    site(Veil, 362, "Shard", Gun, Camp, Guard, 95, 315, 31, 0, 4, 0);
    site(Veil, 374, "Deep well", Facility, Lab, Assay, 1030, 785, 198, -24, 11, 1);
    site(Veil, 375, "Nest", Gun, Mill, Leech, 562, 728, 120, -10, 10, 1, Surface, 45, 7, 18);
    site(Veil, 376, "Vault", Facility, Lab, Ward, 1150, 880, 216, -44, 10, 1);
    unit(Veil, 106, "Dredger", Miner, Depot, 356, Refit, 0, 545, 420, 102, 32, 0, 0, 0, 8);
    unit(Veil, 111, "Miasma", Tank, Mill, 350, StaticField, Surface, 665, 287, 116, 39, 30, 7, 23, 10);
    unit(Veil, 112, "Needle ray", Tank, Mill, Lab, Penetrate, Machines | Site, 745, 351, 148, 32, 78, 9, 29,
         11);
    unit(Veil, 115, "Prism", Tank, Mill, 347, Stasis, Surface, 845, 421, 151, 28, 64, 8, 33, 10);
    unit(Veil, 161, "Drifter", Boat, Pier, -1, Mend, 0, 310, 358, 74, 43, 0, 0, 0, 10, 4);
    unit(Veil, 163, "Abyss", Boat, Pier, Lab, Barrage, Surface, 975, 698, 179, 33, 119, 12, 47, 12);
    unit(Veil, 173, "Manta", Jet, Pad, Lab, StaticField, Any, 735, 240, 146, 73, 33, 7, 20, 12);
    unit(Veil, 176, "Night sail", Jet, Pad, -1, Freight, 0, 475, 256, 99, 68, 0, 0, 0, 10, 6);
    unit(Veil, 206, "Conduit", Scout, Camp, 350, Scramble, Foot | Armor, 540, 128, 101, 39, 22, 7, 34, 10);
    unit(Veil, 214, "Spore", Scout, Camp, Mill, Blight, Surface, 345, 118, 81, 36, 20, 6, 18, 9);
    unit(Veil, 219, "Saboteur", Scout, Camp, 353, Infiltrate, Site, 585, 136, 115, 48, 30, 3, 34, 11);
    unit(Veil, 220, "Archon", Scout, Camp, Lab, Scramble, Foot | Machines, 890, 200, 175, 38, 52, 9, 28, 12);
    unit(Veil, 249, "Breaker", Scout, Camp, 351, Plating, Surface, 350, 440, 92, 43, 82, 1, 20, 8);
    unit(Veil, 250, "Thorn", Scout, Camp, Lab, Blight, Foot, 510, 109, 115, 39, 60, 10, 31, 12);
    unit(Veil, 261, "Forager", Miner, Camp, Depot, Salvage, 0, 180, 102, 48, 41, 0, 0, 0, 8);
    unit(Veil, 262, "Nightfang", Ranger, Camp, 357, Ambush, Foot | Armor, 415, 241, 89, 59, 71, 1, 14, 10);
    unit(Veil, 264, "Mirage", Ranger, Camp, 350, Leech, Foot, 250, 154, 60, 56, 51, 1, 12, 11);
    unit(Veil, 266, "Kraken", Boat, Pier, 350, Stasis, Hull, 615, 432, 130, 47, 83, 2, 25, 11);
    unit(Azure, 108, "Wayfarer", Miner, Depot, 317, Refit, 0, 675, 426, 122, 35, 0, 0, 0, 10);

    // Map authors may assign neutral objectives to either player.
    site(-1, 363, "Monument", Gun, -1, ArcBolt, 0, 880, 1, 0, 10, 1, Surface, 64, 9, 33);
    site(-1, 364, "Station", Lab, -1, Standard, 0, 730, 1, -10, 11, 1);
    site(-1, 365, "Clinic", Facility, -1, Restore, 0, 640, 1, 0, 9, 1);
    site(-1, 366, "Machine shop", Facility, -1, Mend, 0, 715, 1, 0, 9, 1);
    site(-1, 367, "Lookout", Gun, -1, Detector, 0, 490, 1, 0, 13, 0, Any, 21, 8, 20);
    site(-1, 368, "Aid post", Facility, -1, Restore, 0, 511, 1, 0, 9, 1);
    site(-1, 370, "Oil well", Facility, -1, HarvestPower, 0, 538, 1, 40, 8, 1);
    site(-1, 371, "Relay lab", Lab, -1, Reveal, 0, 598, 1, 0, 14, 1);
    site(-1, 372, "Shelter", Facility, -1, Ward, 0, 910, 1, 0, 10, 1);
    site(-1, 373, "Generator", Reactor, -1, Standard, 0, 708, 1, 120, 8, 1);
    // Civilians, unarmed transport and wildlife never inherit a combat
    // weapon just because their model uses a vehicle or infantry rig.
    for (const auto &art : designs) {
        int id = art.slot;
        if (table.size() <= unsigned(id) || table[id].slot || id >= 300 || (id >= 165 && id <= 167))
            continue;
        int role = id == 145 ? Jet : id < 200 ? Tank : Scout;
        int seats = id == 119 ? 10 : id == 145 ? 6 : id == 126 || id == 127 ? 4 : 0;
        unit(-1, id, art.id, role, -1, -1, seats ? Freight : Standard, 0, 0, role == Scout ? 68 : 162, 1,
             role == Scout ? 27 : 36, 0, 0, 0, 6, seats);
    }
    for (auto &d : table)
        if (!d.damage)
            d.targets = 0;
    return table;
}();

const Spec &lookup(int faction, int key) {
    if (unsigned(key) < KindCount)
        key = fleetSlot(faction, key);
    static const Spec missing{};
    return unsigned(key) < spec.size() && spec[key].slot ? spec[key] : missing;
}
const std::vector<int> &roster(int faction, bool mobile) {
    static const auto decks = []() {
        std::array<std::vector<int>, 2 * FactionCount> d;
        for (int crew = 0; crew < FactionCount; crew++) {
            for (int k = 1; k < KindCount; k++)
                d[2 * crew + (k >= Miner)].push_back(k);
            for (const auto &x : spec)
                if (x.faction == crew && x.slot && x.slot != fleetSlot(crew, x.role))
                    d[2 * crew + !x.site()].push_back(x.slot);
        }
        return d;
    }();
    return decks[2 * faction + mobile];
}

const char *specialty(const Spec &d) {
    switch (d.ability) {
    case Barrage:
        return "Blast radius 2";
    case Scatter:
        return "Splash radius 1";
    case ArcBolt:
        return "Arcs to 2 more enemies";
    case Jammer:
        return "Jams machines for 0.8s";
    case Leech:
        return "Steals 1/3 of damage";
    case Suppress:
        return "Halves speed for 2s";
    case Penetrate:
        return "Armor piercing";
    case SiegeFire:
        return "Demolishes structures";
    case Sapper:
        return "Demolition charges";
    case Infiltrate:
        return "Steals 120 and disables";
    case Marksman:
        return "Tags targets for 4s";
    case Restore:
        return "Heals and cleanses troops";
    case Mend:
        return "Repairs and cleanses craft";
    case Ward:
        return "Shields nearby allies";
    case Cloak:
        return "Conceals nearby allies";
    case Detector:
        return "Reveals hidden enemies";
    case Reveal:
        return "Long-range scouting";
    case Freight:
        return "Troop transport";
    case Salvage:
        return "Faster mining";
    case Assay:
        return "Boosts refinery yield";
    case Conscription:
        return "Accelerates recruitment";
    case Fabrication:
        return "Faster vehicle builds";
    case Recycle:
        return "Kill bounties";
    case Ambush:
        return "Waits hidden for orders";
    case Refit:
        return d.site() ? "Trains veterans" : "Self repair";
    case Guard:
        return "Shields nearby troops";
    case HarvestPower:
        return "Power and credits";
    case Relocate:
        return d.site() ? "Faster empty haulers" : "Powered recall";
    case HoldFast:
        return "D to entrench";
    case Plating:
        return "Takes 20% less damage";
    case Hunter:
        return "Sonar and hull tracking";
    case Volley:
        return "Twin salvo";
    case Stasis:
        return "Freezes mobile units for 1s";
    case StaticField:
        return "Area stun for 0.5s";
    case Blight:
        return "Burns for 5s";
    case Scramble:
        return "Cancels orders and stuns";
    case Quake:
        return "One-way blast radius 3";
    default:
        switch (d.role) {
        case Hub:
            return "Base construction";
        case Rig:
            return "Deploy HQ with D";
        case Tech:
            return "Captures structures";
        case Lab:
            return "Unlocks advanced gear";
        case Array:
            return "Charges fleet power";
        case Depot:
            return "Refines crystals";
        case Camp:
            return "Trains troops";
        case Mill:
            return "Builds vehicles";
        case Pad:
            return "Launches aircraft";
        case Pier:
            return "Builds ships";
        case Reactor:
            return "Supplies power";
        default:
            return d.damage ? "Direct fire" : "Noncombatant";
        }
    }
}

// Chassis protection follows the design, even after capture. Both armored
// and unarmored troops remain personnel for boarding, healing and targeting.
ArmorClass armorClass(const Spec &d, bool airborne) {
    using A = ArmorClass;
    if (d.site())
        return d.role == Gun || d.role == Hub ? A::Fortified : A::Structure;
    if (d.role == Jet)
        return airborne ? A::Air : A::Light;
    if (d.role == Boat)
        return A::Naval;
    if (d.infantry()) {
        switch (d.slot) {
        case 202: // Coil guard
        case 208: // Fallout
        case 217: // Ranger
        case 220: // Archon
        case 224: // Cutlass
        case 248: // Marshal
        case 249: // Breaker
        case 262: // Nightfang
            return A::Suit;
        default:
            return A::Infantry;
        }
    }
    if (d.role == Rig || d.role == Heavy || d.ability == Plating || d.slot == 94)
        return A::Heavy;
    if (d.role == Tank) {
        switch (d.slot) {
        case 95:  // Jackal
        case 97:  // Needle
        case 98:  // Powder keg
        case 99:  // Long fuse
        case 109: // Switchback
        case 111: // Miasma
        case 116: // Wisp
        case 118: // Lifeline
        case 123: // Tender
        case 129: // Trebuchet
        case 130: // Dazzle
        case 136: // Pathfinder
            return A::Light;
        default:
            return d.faction < 0 && d.slot ? A::Light : A::Heavy;
        }
    }
    return A::Light;
}

const char *armorName(ArmorClass armor) {
    static constexpr const char *names[] = {"Infantry", "Suit",  "Light",     "Heavy",
                                            "Air",      "Naval", "Structure", "Fortified"};
    static_assert(sizeof(names) / sizeof(*names) == int(ArmorClass::Count));
    return unsigned(armor) < unsigned(ArmorClass::Count) ? names[int(armor)] : "Unknown";
}

// The same table drives simulation, automatic fire, AI purchases, tooltips
// and the exported field guide. The target mask still determines legality.
struct WeaponProfile {
    const char *name;
    int percent[int(ArmorClass::Count)];
};
static const WeaponProfile &profile(const Spec &d) {
    //                                      Inf Suit Light Heavy Air Naval Site Fort
    static constexpr WeaponProfile none = {"Unarmed", {}};
    static constexpr WeaponProfile rifle = {"Rifle", {130, 85, 70, 40, 60, 40, 55, 35}};
    static constexpr WeaponProfile close = {"Melee", {145, 110, 90, 55, 0, 40, 65, 45}};
    static constexpr WeaponProfile cannon = {"Cannon", {65, 95, 125, 105, 55, 85, 110, 95}};
    static constexpr WeaponProfile burst = {"Autocannon", {135, 115, 110, 65, 85, 70, 65, 45}};
    static constexpr WeaponProfile rocket = {"Missile", {85, 100, 125, 110, 105, 115, 100, 90}};
    static constexpr WeaponProfile flak = {"Flak", {115, 95, 90, 50, 150, 80, 45, 35}};
    static constexpr WeaponProfile piercer = {"Piercer", {50, 135, 115, 165, 100, 140, 110, 125}};
    static constexpr WeaponProfile siege = {"Siege shell", {50, 80, 90, 110, 0, 95, 185, 210}};
    static constexpr WeaponProfile naval = {"Sea lance", {55, 75, 105, 100, 65, 165, 105, 100}};
    static constexpr WeaponProfile blast = {"High explosive", {105, 110, 130, 85, 0, 100, 150, 130}};
    static constexpr WeaponProfile arc = {"Arc", {90, 125, 125, 110, 80, 130, 90, 85}};
    static constexpr WeaponProfile pulse = {"Pulse", {75, 110, 135, 115, 120, 115, 90, 75}};
    static constexpr WeaponProfile sniper = {"Precision", {155, 125, 65, 0, 0, 0, 85, 65}};
    static constexpr WeaponProfile sapper = {"Charge", {70, 90, 110, 120, 0, 105, 325, 400}};
    static constexpr WeaponProfile quake = {"Seismic", {80, 105, 110, 125, 0, 80, 140, 155}};
    static constexpr WeaponProfile toxin = {"Blight", {145, 120, 85, 45, 0, 55, 50, 35}};
    static constexpr WeaponProfile hack = {"Intrusion", {0, 0, 0, 0, 0, 0, 120, 65}};
    if (!d.damage)
        return none;
    if (d.role == Ranger || (d.infantry() && d.range == 1 && d.ability != Quake))
        return close;
    switch (d.ability) {
    case Volley:
        return d.targets == Wing ? flak : d.role == Heavy ? cannon : rocket;
    case Scatter:
        return (d.targets & Wing) && d.role != Jet ? flak : d.role == Jet ? rocket : burst;
    case Penetrate:
        return piercer;
    case SiegeFire:
        return siege;
    case Hunter:
        return naval;
    case Barrage:
        return blast;
    case ArcBolt:
        return arc;
    case StaticField:
    case Jammer:
    case Stasis:
    case Scramble:
        return pulse;
    case Marksman:
        return sniper;
    case Sapper:
        return sapper;
    case Infiltrate:
        return hack;
    case Quake:
        return quake;
    case Blight:
        return toxin;
    case Ambush:
        return d.role == Boat ? naval : d.infantry() ? sniper : cannon;
    case Suppress:
    case Guard:
    case Freight:
    case Detector:
        return burst;
    default:
        return d.infantry()                                          ? rifle
               : d.role == Jet                                       ? rocket
               : d.role == Tank || d.role == Boat || d.role == Heavy ? cannon
                                                                     : burst;
    }
}

const char *weaponName(const Spec &d) {
    return profile(d).name;
}
int effectiveness(const Spec &weapon, ArmorClass armor) {
    static constexpr int layer[] = {Foot, Foot, Armor, Armor, Wing, Hull, Site, Site};
    static_assert(sizeof(layer) / sizeof(*layer) == int(ArmorClass::Count));
    if (unsigned(armor) >= unsigned(ArmorClass::Count) || !(weapon.targets & layer[int(armor)]))
        return 0;
    return profile(weapon).percent[int(armor)];
}
std::string counterText(const Spec &weapon) {
    std::string result;
    ArmorClass exclude = ArmorClass::Count;
    for (int n = 0; n < 2; ++n) {
        int best = 100;
        ArmorClass target = ArmorClass::Count;
        for (int i = 0; i < int(ArmorClass::Count); ++i) {
            auto armor = ArmorClass(i);
            int percent = effectiveness(weapon, armor);
            if (armor != exclude && percent > best) {
                best = percent;
                target = armor;
            }
        }
        if (target == ArmorClass::Count)
            break;
        if (!result.empty())
            result += " / ";
        result += armorName(target);
        result += " " + std::to_string(best) + "%";
        exclude = target;
    }
    return result;
}
