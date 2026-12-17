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
    return unsigned(slot) < spec.size() ? spec[slot].role : -1;
}
} // namespace tide
