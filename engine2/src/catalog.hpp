#pragma once
#include "sim.hpp"
#include "../../studio/slots.h"
#include <cstring>

namespace tide {
struct Design {
    const char *id;
    int slot;
};
inline constexpr Design designs[] = {
#define AU_MESH(id, slot, builder) {#id, slot},
#include "../../studio/catalog.inc"
#undef AU_MESH
};
inline constexpr int DesignCount = sizeof(designs) / sizeof(Design);
static_assert(DesignCount == 532);
inline const Design *design(int slot) {
    static const auto bySlot = []() {
        std::array<const Design *, AU_SLOT_COUNT> slots{};
        for (const auto &entry : designs)
            slots[entry.slot] = &entry;
        return slots;
    }();
    return unsigned(slot) < bySlot.size() ? bySlot[slot] : nullptr;
}
inline int studioIndex(const std::string &id) {
#define AU_ALIAS(alias, base)                                                                                \
    if (id == #alias)                                                                                        \
        return studioIndex(#base);
#include "../../studio/civil_aliases.inc"
#undef AU_ALIAS
    for (int i = 0; i < DesignCount; i++)
        if (designs[i].id == id)
            return i;
    return -1;
}
inline const char *categoryLabel(int slot) {
    return slot >= 400   ? "Civic architecture"
           : slot >= 300 ? "Base structures"
           : slot >= 200 ? "Personnel & wildlife"
           : slot >= 165 ? "Air wing"
           : slot >= 152 ? "Navy"
           : slot >= 145 ? "Air wing"
                         : "Vehicles";
}
inline int fieldRole(int slot) {
    if (slot == 369)
        return Pad;
    if (slot >= 363)
        return -1;
    if (slot >= 300) {
        switch (slot) {
        case 300:
        case 323:
        case 341:
            return Hub;
        case 301:
        case 324:
        case 342:
            return Mill;
        case 302:
        case 325:
        case 343:
            return Depot;
        case 303:
        case 326:
        case 344:
            return Camp;
        case 304:
        case 327:
        case 337:
        case 345:
            return Reactor;
        case 309:
        case 336:
        case 354:
            return Pier;
        case 311:
        case 335:
        case 358:
            return Array;
        case 318:
        case 319:
        case 360:
            return Pad;
        case 308:
        case 312:
        case 315:
        case 316:
        case 331:
        case 334:
        case 338:
        case 349:
        case 355:
            return Gun;
        default:
            return Lab;
        }
    }
    if (slot == 265 || slot == 266 || (slot >= 152 && slot <= 164))
        return Boat;
    if (slot == 204 || slot == 258 || (slot >= 145 && slot <= 151) || (slot >= 165 && slot <= 176))
        return Jet;
    if (slot == 209 || slot == 228 || slot == 263 || slot == 264)
        return Ranger;
    if (slot == 203 || slot == 227 || slot == 245)
        return Tech;
    if (slot >= 200)
        return Scout;
    if (slot == 92 || slot == 102 || slot == 103)
        return Rig;
    if (slot == 93 || slot == 94 || (slot >= 105 && slot <= 108))
        return Miner;
    if (slot == 90 || slot == 113 || slot == 114)
        return Heavy;
    return Tank;
}
inline int fleetSlot(int faction, int kind) {
    // Indices are stable artist-defined slots in the shared Studio catalog.
    constexpr int sets[][KindCount] = {
        {300, 304, 302, 303, 301, 316, 318, 309, 306, 311, 107, 200, 100, 170, 155, 102, 228, 203, 114},
        {323, 327, 325, 326, 324, 338, 369, 336, 329, 335, 93, 201, 91, 171, 156, 92, 209, 227, 90},
        {341, 345, 343, 344, 342, 349, 360, 354, 347, 358, 105, 247, 101, 151, 162, 103, 263, 245, 113}};
    return sets[faction][kind];
}
} // namespace tide
