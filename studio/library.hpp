#pragma once
#include "world.hpp"
#include "soviet.hpp"
#include "aurora_fleet.hpp"
#include "personnel.hpp"
#include "structures.hpp"
#include "faction_vehicles.hpp"
#include "aurora_civil.hpp"
#include "slots.h"
#include "blender/auasset.hpp"
struct Asset { const char *id; unsigned slot; void (*build)(const char *); };
constexpr Asset roster[]={
#define AU_MESH(type,slot,builder) {#type,slot,builder},
#include "catalog.inc"
#undef AU_MESH
};
// Imported edits already contain the details. Apply them once when seeding
// a new Blender scene or compiling directly from the procedural library.
inline void buildAsset(const Asset &a){
    a.build(a.id);
    if(a.slot<200)fleetArt::detail(a.slot);
}
