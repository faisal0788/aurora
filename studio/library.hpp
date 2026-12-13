#pragma once
#include "world.hpp"
#include "soviet.hpp"
#include "aurora_fleet.hpp"
#include "personnel.hpp"
#include "structures.hpp"
#include "aurora_civil.hpp"
#include "slots.h"
#include "blender/auasset.hpp"
struct Asset { const char *id; unsigned slot; void (*build)(const char *); };
constexpr Asset roster[]={
#define AU_MESH(type,slot,builder) {#type,slot,builder},
#include "catalog.inc"
#undef AU_MESH
};
