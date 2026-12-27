// Included from view.cpp. All GPU resources live on the client's active graphics device.
// No pointers from the simulation survive a frame.
namespace sky {
static void apply(GLuint, const Scene &, bool);
}
namespace art {
constexpr float infantryScale = .023f;
struct Actor {
    const char *name;
    int role, id, model, mesh;
};
#define _Thread_local thread_local
#include "../../roster.inc"
#undef _Thread_local

static unsigned hull(Actor *a) {
    switch (a->mesh) {
#include "../../studio/fleet_tints.inc"
#include "../../studio/civil_tints.inc"
    default:
        break;
    }
#include "../../studio/soviet-colors.inc"
    if (a->model == 31 || a->model == 34 || a->name[0] == 'N')
        return 0x948066;
    if (a->model == 36 || a->name[0] == 'Y')
        return 0x7e7589;
    return a->model == 30 || a->model == 39 ? 0x7d856e : a->model >= 50 ? 0x98a2a5 : 0x788382;
}
struct Range {
    unsigned first = 0, count = 0;
};
struct ModelInfo {
    int rig = 0;
    Color paint;
    float radius = 0, bottom = 0, top = 0, fieldScale = .024f;
    Range full, medium, distant;
    bool interior = false, gear = false;
    float gauge = 0;
    Point service{}; // Layout and measurements of the service stripes.
    std::array<Point, 4> lamps{}; // Forward or navigation pair, then tail lamps.
};
struct Packed {
    int16_t p[3];
    int8_t normal[3];
    uint8_t mat, edge, part;
    int16_t hinge[3];
    int16_t pad;
};
static_assert(sizeof(Packed) == 20);
struct State {
    int slot = 0, hp = 0, seq = -1;
    float x = 0, y = 0, yaw = 0, aim = 0, travel = 0, clock = 0, entered = 0, gate = 0, hit = -10;
    bool selected = false;
    float attention = -10, load = 0;
    float arc = 0, bumps = 0, incidence = 0, gait = 0, crouch = 0;
    float steer = 0, heave = 0, camber = 0, sidestep = 0;
    // Sparse world samples preserve wing wakes during a camera turn.
    struct Wake {
        Point tip[2];
        float t;
    };
    std::deque<Wake> wake;
    struct Track {
        Point p, side;
        float t;
    };
    std::vector<Track> track;
    AUPoseHistory blend{};
    AURide ride{};
};
struct Instance {
    int slot = 0, side = 0;
    Point pos{};
    float scale = 1, yaw = 0, aim = 0, altitude = 0, seed = 0, integrity = 1, flash = 0;
    float gate = 0, work = 0, unload = 0, blackout = 0, stage = 1, fold = 0, cargo = 0;
    float speed = 0, lean = 0, travel = 0, kick = 0, age = 0;
    float arc = 0, bumps = 0, gear = 0, gait = 0, crouch = 0, reload = 0;
    float sidestep = 0;
    std::array<float, 4> contact{};
    bool animate = true;
    AURide ride{};
    int person = -1, rank = 0;
    Range piece{};
    float feed = 0;
};
static std::vector<Instance> queue;
static std::deque<AUPalette> palettes;
static std::map<int, State> poses;
// Render-only entries follow the immutable fleet.dat slot table.
constexpr int ashfallSlot = AU_SLOT_COUNT;
static ModelInfo models[ashfallSlot + 1];
static GLuint program, distantProgram, groveProgram, casterProgram, vbo, ebo, maps[2];
template <class T> T entry(const char *name) {
    auto fn = reinterpret_cast<T>(SDL_GL_GetProcAddress(name));
    if (!fn)
        throw std::runtime_error(std::string("Missing render command ") + name);
    return fn;
}
#define AU_API(type, name) static PFNGL##type##PROC name
AU_API(UNIFORM1I, u1i);
AU_API(UNIFORM2F, u2);
AU_API(UNIFORM3F, u3);
AU_API(UNIFORM4F, u4);
AU_API(UNIFORM4FV, vectors);
AU_API(DRAWELEMENTSINSTANCED, instanced);
AU_API(UNIFORMMATRIX4FV, matrix);
AU_API(BINDBUFFER, bind);
AU_API(ACTIVETEXTURE, active);
AU_API(VERTEXATTRIBPOINTER, attribute);
AU_API(ENABLEVERTEXATTRIBARRAY, enable);
AU_API(DISABLEVERTEXATTRIBARRAY, disable);
#undef AU_API
struct Uniforms {
    GLint clock, eye, body, team, action, key, origin, pose, ride, drive, unitScale, shadow, variation,
        anchor, flash, aloft, integrity, operation, cargo, person, filter, weights, treeBatch, canopy, patch,
        service;
};
static Uniforms surfaceLoc, distantLoc, groveLoc, casterLoc;

// A coarser index stream retains the original positions, materials and
// pivots. Never weld across an animation boundary, even on a small sprite.
struct Key {
    int x, y, z, part, face;
    int16_t px, py, pz;
    bool operator==(const Key &k) const {
        return x == k.x && y == k.y && z == k.z && part == k.part && face == k.face && px == k.px &&
               py == k.py && pz == k.pz;
    }
};
struct Hash {
    size_t operator()(const Key &k) const {
        return (k.x * 73856093u) ^ (k.y * 19349663u) ^ (k.z * 83492791u) ^ (k.part * 2654435761u) ^
               (k.face * 71u);
    }
};
static Range simplify(Range r, const std::vector<Packed> &points, std::vector<unsigned> &indices, int pitch,
                      bool distant) {
    if (r.count < 600)
        return r;
    unsigned start = indices.size();
    std::unordered_map<Key, unsigned, Hash> unique;
    std::vector<unsigned> mapped;
    auto first = indices.begin() + r.first;
    const auto bounds = std::minmax_element(first, first + r.count);
    unsigned base = *bounds.first;
    if (*bounds.second - base > 300000)
        return r;
    mapped.resize(*bounds.second - base + 1, ~0u);
    for (unsigned i = 0; i < r.count; i += 3) {
        unsigned tri[3];
        for (int j = 0; j < 3; j++) {
            unsigned index = indices[r.first + i + j];
            auto &ref = mapped[index - base];
            if (ref == ~0u) {
                const auto &v = points[index];
                int axis = abs(v.normal[1]) > abs(v.normal[0]);
                if (abs(v.normal[2]) > abs(v.normal[axis]))
                    axis = 2;
                int face = distant ? 0 : 1 + axis * 2 + (v.normal[axis] < 0);
                Key key{(v.p[0] + 32768) / pitch,
                        (v.p[1] + 32768) / pitch,
                        (v.p[2] + 32768) / pitch,
                        int(v.part) * 256 + v.mat,
                        face,
                        v.hinge[0],
                        v.hinge[1],
                        v.hinge[2]};
                ref = unique.emplace(key, index).first->second;
            }
            tri[j] = ref;
        }
        if (tri[0] != tri[1] && tri[1] != tri[2] && tri[2] != tri[0])
            indices.insert(indices.end(), tri, tri + 3);
    }
    return start == indices.size() ? r : Range{start, unsigned(indices.size() - start)};
}
#include "service_paint.inc"
#include "lamps.inc"
#include "moving_parts.inc"
#include "launcher_mesh.inc"
#include "ashfall_mesh.inc"
static void init(const std::string &assets) {
    auto path = std::filesystem::u8path(assets) / "aurora";
    auto read = [&](const char *file) {
        std::ifstream data(path / file);
        if (!data)
            throw std::runtime_error(std::string("Missing art program ") + file);
        return std::string(std::istreambuf_iterator<char>(data), {});
    };
    const auto rig = read("surface.vert");
    auto surface = read("surface.frag");
    const char *insignia =
#include "insignia.inc"
        ;
    surface.insert(surface.find('\n') + 1, insignia);
    program = fieldProgram(rig.c_str(), surface);
    // Compile the identical cutoff path separately. The depth-only draw
    // needs every joint, perforation and damaged silhouette, but none of
    // the normal, material or lighting work after the early return.
    auto end = surface.find("if(shadow>.5){gl_FragColor=");
    if (end == std::string::npos)
        throw std::runtime_error("Missing surface depth pass");
    surface.resize(end);
    surface += "gl_FragColor=vec4(.025,.046,.073,.42);}\n";
    casterProgram = fieldProgram(rig.c_str(), surface);
    // Separate perforated leaves from opaque actors. Cutting the latter
    // with the two hardware clip distances lets the depth buffer reject
    // hidden fragments before evaluating lights and surface materials.
    std::string small =
#include "distant.inc"
        ;
    small.insert(small.find('\n') + 1, insignia);
    auto clipped = rig;
    clipped.insert(clipped.find('\n') + 1, "#define TIDE_CLIP\n");
    distantProgram = fieldProgram(clipped.c_str(), small);
    small.insert(small.find('\n') + 1, "#define TIDE_GROVE\n");
    groveProgram = fieldProgram(rig.c_str(), small);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    const GLdouble construction[]{1., 0., 0., 0.}, feet[]{0., 1., 0., 0.};
    glClipPlane(GL_CLIP_PLANE0, construction);
    glClipPlane(GL_CLIP_PLANE1, feet);
    glPopMatrix();
#define FN(f, name) f = entry<decltype(f)>(name)
    FN(u1i, "glUniform1i");
    FN(u2, "glUniform2f");
    FN(u3, "glUniform3f");
    FN(u4, "glUniform4f");
    FN(vectors, "glUniform4fv");
    instanced = nullptr;
    if (SDL_GL_ExtensionSupported("GL_ARB_draw_instanced")) {
        instanced =
            reinterpret_cast<decltype(instanced)>(SDL_GL_GetProcAddress("glDrawElementsInstancedARB"));
        if (!instanced)
            instanced =
                reinterpret_cast<decltype(instanced)>(SDL_GL_GetProcAddress("glDrawElementsInstanced"));
    }
    FN(matrix, "glUniformMatrix4fv");
    FN(bind, "glBindBuffer");
    FN(active, "glActiveTexture");
    FN(attribute, "glVertexAttribPointer");
    FN(enable, "glEnableVertexAttribArray");
    FN(disable, "glDisableVertexAttribArray");
#undef FN
    PROC(PFNGLGENBUFFERSPROC, glGenBuffers);
    PROC(PFNGLBUFFERDATAPROC, glBufferData);
    auto setup = [](GLuint program, Uniforms &loc) {
        use(program);
#define L(name) location(program, #name)
        loc = {L(clockTime),      L(eye),           L(paint),     L(team),
               L(action),         L(modelKey),      L(origin),    L(pose),
               L(ride),           L(drive),         L(unitScale), L(shadow),
               L(variation),      L(worldAnchor),   L(flash),     L(aloft),
               L(integrity),      L(operation),     L(cargo),     location(program, "auPerson[0]"),
               L(materialFilter), L(detailWeights), L(treeBatch), location(program, "canopy[0]"),
               L(roadPatch),      L(servicePaint)};
        u1i(L(earth), 1);
        u1i(L(facades), 2);
        u1i(L(sunDepth), 3);
    };
    setup(program, surfaceLoc);
    setup(distantProgram, distantLoc);
    setup(groveProgram, groveLoc);
    setup(casterProgram, casterLoc);
#undef L
    glGenTextures(2, maps);
    for (int i = 0; i < 2; i++) {
        auto file = path / (i ? "works.bmp" : "earth.bmp");
        auto *bmp = SDL_LoadBMP(file.u8string().c_str());
        if (!bmp)
            throw std::runtime_error(SDL_GetError());
        auto *surface = convertSurface(bmp, SDL_PIXELFORMAT_RGB24);
        SDL_FreeSurface(bmp);
        if (!surface)
            throw std::runtime_error(SDL_GetError());
        glBindTexture(GL_TEXTURE_2D, maps[i]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        if (SDL_GL_ExtensionSupported("GL_EXT_texture_filter_anisotropic")) {
            float maxAniso = 1;
            glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAniso);
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, std::min(4.f, maxAniso));
        }
        glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, GL_TRUE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, surface->w, surface->h, 0, GL_RGB, GL_UNSIGNED_BYTE,
                     surface->pixels);
        SDL_FreeSurface(surface);
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    use(0);
    std::ifstream stream(path / "fleet.dat", std::ios::binary);
    auto take = [&](void *output, size_t size) {
        if (!stream.read(static_cast<char *>(output), size))
            throw std::runtime_error("Missing or incomplete Aurora model data");
    };
    char magic[8];
    unsigned h[AU_TABLE_WORDS];
    float dim[AU_SLOT_COUNT][3];
    take(magic, 8);
    take(h, sizeof(h));
    take(dim, sizeof(dim));
    if (std::memcmp(magic, "AURORA04", 8) || h[0] > 16000000 || h[1] > 32000000)
        throw std::runtime_error("Unsupported Aurora mesh library");
    std::vector<Packed> points;
    points.reserve(h[0] + 185000);
    points.resize(h[0]);
    std::vector<unsigned> indices(h[1]);
    take(points.data(), points.size() * sizeof(Packed));
    take(indices.data(), indices.size() * 4);
    for (unsigned i : indices)
        if (i >= points.size())
            throw std::runtime_error("Invalid mesh index");
    for (auto &asset : designs) {
        int slot = asset.slot;
        auto &m = models[slot];
        m.full = {h[2 + slot * 2], h[3 + slot * 2]};
        if (!m.full.count || m.full.count % 3 || m.full.first > h[1] || m.full.count > h[1] - m.full.first)
            throw std::runtime_error(std::string("Invalid mesh ") + asset.id);
        int role = slot >= 300 ? 2 : slot >= 200 ? 1 : slot >= 168 ? 3 : 0;
        Actor actor{asset.id, role, slot, 0, 0};
        routeActor(&actor);
        if (actor.mesh != slot)
            throw std::runtime_error("Conflicting art id");
        m.rig = actor.model;
        m.paint = hull(&actor);
        m.radius = dim[slot][0];
        m.bottom = dim[slot][1];
        m.top = dim[slot][2];
        m.gauge = 0;
        m.interior = m.gear = false;
        if (!(m.radius > 0 && m.top > m.bottom && m.radius < 1024))
            throw std::runtime_error("Invalid mesh bounds");
        // Respect the one-cell ground lane. Measure the sprung body and
        // wheels, excluding independent turret overhang. Ships, aircraft
        // and large sites have separate allowances.
        if (slot >= 90 && slot < 200) {
            int role = fieldRole(slot);
            if (role == Jet) {
                for (unsigned i = m.full.first; i < m.full.first + m.full.count; ++i) {
                    if (points[indices[i]].part == 90) {
                        m.gear = true;
                        break;
                    }
                }
            } else if (role >= Miner && role != Boat) {
                float inner = 1000, outer = 0;
                for (unsigned i = m.full.first; i < m.full.first + m.full.count; ++i) {
                    const auto &v = points[indices[i]];
                    if (v.part != 11)
                        continue;
                    float lateral = std::abs(int(v.p[1])) / 128.f;
                    inner = std::min(inner, lateral);
                    outer = std::max(outer, lateral);
                }
                if (outer > 0)
                    m.gauge = (inner + outer) * .5f;
            }
            if (role == Boat || role == Jet || role == Rig)
                m.fieldScale = .026f;
            else if (role >= Miner) {
                float halfWidth = 0;
                for (unsigned i = m.full.first; i < m.full.first + m.full.count; ++i) {
                    const auto &v = points[indices[i]];
                    if (v.part != 1)
                        halfWidth = std::max(halfWidth, std::abs(int(v.p[1])) / 128.f);
                }
                m.fieldScale = std::clamp(.51f / std::max(1.f, halfWidth), .020f, .024f);
            }
        }
        fitInsignia(m, slot, points, indices);
        findLamps(m, slot, points, indices);
        m.medium = m.distant = m.full;
    }
    for (int slot = 80; slot <= 83; slot++) {
        auto &m = models[slot];
        m.full = {h[2 + slot * 2], h[3 + slot * 2]};
        if (!m.full.count || m.full.count % 3 || m.full.first > h[1] || m.full.count > h[1] - m.full.first ||
            !(dim[slot][2] > 0 && dim[slot][2] < 1024))
            throw std::runtime_error("Invalid canopy mesh");
        m.rig = slot;
        m.paint = 0x6b8038;
        m.radius = dim[slot][0];
        m.top = dim[slot][2];
        m.medium = m.distant = m.full;
    }
    fittings::install(points, indices);
    // Only produce extra streams for models actually deployed on the field.
    for (int slot = 80; slot <= 376; slot++)
        if (models[slot].full.count) {
            auto &m = models[slot];
            bool person = slot >= 200 && slot < 300;
            m.medium = simplify(m.full, points, indices, person ? 66 : 96, false);
            m.distant = simplify(m.full, points, indices, person ? 173 : 270, true);
        }
    rigLauncher(points, indices);
    ashfall::install(points, indices);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);
    bind(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, points.size() * sizeof(Packed), points.data(), GL_STATIC_DRAW);
    bind(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned), indices.data(), GL_STATIC_DRAW);
    bind(GL_ARRAY_BUFFER, 0);
    bind(GL_ELEMENT_ARRAY_BUFFER, 0);
    if (glGetError() != GL_NO_ERROR)
        throw std::runtime_error("Aurora art GPU upload failed");
    std::cout << "Aurora Studio | " << DesignCount << " models | " << h[1] / 3 << " triangles | " << AU_CLIPS
              << " gesture curves\n";
}

static float deltaAngle(float from, float to) {
    return std::remainder(to - from, 2 * Pi);
}
#include "field_poses.inc"
static void pose(Instance &a, State &s, int id, int seq, float t, bool snap) {
    if (a.slot < AU_P_E1 || a.slot >= AU_P_END)
        return;
    if (seq != s.seq || snap) {
        s.seq = seq;
        s.entered = t;
    }
    a.person = palettes.size();
    palettes.emplace_back();
    auto &bones = palettes.back();
    float distance = a.travel;
    if (a.animate && footRig(a.slot)) {
        float period = auSquadRig(a.slot) || auFacialRig(a.slot) || auStyle(a.slot) == AU_CASE ||
                               auStyle(a.slot) == AU_WALK
                           ? 18.6f + 2.8f * a.seed
                           : 20.f;
        distance = a.gait * period;
    }
    auPersonPose(&bones, a.slot, seq, std::max(0.f, t - s.entered), t, distance, a.speed, a.seed);
    if (a.animate)
        fieldPose(a, seq, bones);
    if ((seq == 9 || seq == 28) && auBeast(a.slot).hip <= 0) {
        // A quick look up on selection. Rotate both hands with the gun.
        float u = (t - s.attention) - .09f * a.seed;
        float ready = auSmooth(u * 7) * (1 - auSmooth((u - .21f) * 2.8f));
        if (ready > 0) {
            auto torso = auPivot(auIdent(), 0, .105f * ready, 0, 0, 10);
            for (int k = AU_CHEST; k < AU_FRONT; k++)
                bones.joint[k] = auCompose(torso, bones.joint[k]);
            bones.joint[AU_HEAD] = auPivot(bones.joint[AU_HEAD], 1, (a.seed - .5f) * .69f * ready, 0, 0, 19);
        }
    }
    if (a.flash > 0 && auBeast(a.slot).hip <= 0 && seq != 11) {
        float hit[7] = {};
        auGesture(hit, AU_CLIP_RECOIL, 1 - a.flash, 1);
        AUJoint shoulders =
            auPivot(auPivot(auIdent(), 0, hit[0], 0, 0, 10), 1, hit[1] + .32f * a.lean, 0, 0, 10);
        AUJoint head = auPivot(auPivot(auIdent(), 0, hit[3], 0, 0, 19), 1, hit[4], 0, 0, 19);
        for (int k = AU_CHEST; k < AU_FRONT; k++)
            bones.joint[k] = auCompose(shoulders, bones.joint[k]);
        bones.joint[AU_HEAD] = auCompose(bones.joint[AU_HEAD], head);
    }
    auTransition(&s.blend, &bones, unsigned(t * 1000.f), id, a.slot, seq, snap || seq == 11);
}
static void begin(const Scene &scene) {
    queue.clear();
    palettes.clear();
    for (auto p = poses.begin(); p != poses.end();)
        if (scene.time - p->second.clock > 1.5f)
            p = poses.erase(p);
        else
            ++p;
}
static void recoil(Instance &a, int role) {
    if ((role == Tank || role == Heavy || role == Boat) && a.age < .6f) {
        // Resolve the impulse along the gun axis even during a broadside.
        float shock = .08f * a.kick - .027f * auKick(a.age - .14f);
        a.ride.pitch += shock * cosf(a.aim - a.yaw);
        a.ride.bank += shock * sinf(a.aim - a.yaw);
        a.ride.spring -= .33f * a.kick;
    }
}
static void actor(Scene &scene, const World &g, const Entity &e, Point point) {
    auto &player = g.players[e.side];
    int slot = e.skin ? e.skin : fleetSlot(player.faction, e.kind);
    float completion = e.work ? 1 - (e.work - scene.blend) / float(e.duration) : 1.f;
    bool folding = e.created && e.work && completion < .41f;
    if (folding)
        slot = fleetSlot(player.faction, Rig);
    auto &m = models[slot];
    bool site = e.building(), person = slot >= 200 && slot < 265;
    Instance a{};
    a.slot = slot;
    a.side = e.side;
    a.rank = site ? 0 : e.rank;
    a.animate = !scene.reduceMotion;
    a.pos = point;
    a.seed = (e.id * 31 % 71) / 71.f;
    a.scale = site ? (e.stats().radius ? 1.98f : .76f) / m.radius : person ? infantryScale : m.fieldScale;
    if (folding) {
        a.scale = .026f;
        a.fold = completion / .41f;
    }
    a.altitude = e.kind == Jet ? std::max(0.f, a.pos.z - .03f) / a.scale : 0;
    // Construction adds the remaining three quarters of HP as the shell rises.
    int builtHP = e.stats().hp;
    if (e.work && !e.created)
        builtHP = builtHP / 4 + builtHP * 3 / 4 - builtHP * 3 * e.work / (4 * e.duration);
    a.integrity = std::min(1.f, float(e.hp) / std::max(1, builtHP));
    auto &s = poses[e.id];
    float t = scene.time, dt = t - s.clock;
    bool snap = s.slot != slot || dt < 0 || dt > .29f;
    const Glide *drive = site ? nullptr : scene.glide(e);
    bool moving = drive ? drive->moving() : e.x != e.oldX || e.y != e.oldY;
    float exit = scene.exitProgress(e);
    float yaw = site ? Pi / 2 : drive ? drive->yaw(scene.blend) : atan2f(e.dy, e.dx);
    if (exit < 1) {
        Point lane = center(e.release.exit) - center(e.release.factory);
        if (frontExit(e, lane) && a.animate) {
            auto tangent = releaseRamp(lane, exit).tangent;
            float direction = atan2f(tangent.y, tangent.x);
            yaw = direction + (moving ? auSmooth((exit - .38f) / .55f) * deltaAngle(direction, yaw) : 0.f);
        } else if (!moving)
            yaw = atan2f(lane.y, lane.x);
        moving = true;
    } else if (!site && !drive && !snap && !moving && !e.focus && e.release.tick >= 0)
        yaw = s.yaw;
    if (g.winner >= 0)
        moving = false;
    float aim = e.focus ? atan2f(e.aimY - e.y, e.aimX - e.x) : yaw;
    if (!scene.reduceMotion && !moving && !e.focus && !e.shooting && e.ready() && !e.disabled &&
        (e.kind == Tank || e.kind == Heavy || e.kind == Gun || e.kind == Boat)) {
        // Vary the pauses between sweeps across a formation.
        float phase = fmodf(t * (.82f + .31f * a.seed) + 8 * a.seed, 8.f);
        float scan = auSmooth(phase - .5f) - 2 * auSmooth((phase - 3) / 1.7f) + auSmooth(phase - 6.5f);
        aim += scan * (e.kind == Gun ? .75f : .36f);
    }
    if (person && e.focus && !drive)
        yaw = aim;
    if (snap) {
        s = State{};
        s.slot = slot;
        s.clock = t;
        s.x = point.x;
        s.y = point.y;
        s.aim = aim;
        s.yaw = yaw;
        s.hp = e.hp;
        dt = .016f;
    }
    if (s.hp > e.hp)
        s.hit = t;
    s.hp = e.hp;
    a.flash = std::clamp(1 - (t - s.hit) * 4, 0.f, 1.f);
    bool selected = scene.selected.count(e.id);
    if (selected && !s.selected && !snap)
        s.attention = t;
    s.selected = selected;
    float dx = point.x - s.x, dy = point.y - s.y;
    float step = hypotf(dx, dy) / a.scale;
    s.x = point.x;
    s.y = point.y;
    s.clock = t;
    float error = deltaAngle(s.yaw, yaw);
    a.lean = site ? 0.f : std::clamp(error, -.65f, .65f);
    // The glide already swings at the pace of the hull. Only ease over the
    // hand-off from a factory ramp or a jump between playback positions.
    float turn = error * (1 - std::exp((drive ? -24 : -12) * dt));
    bool rolling = m.gauge > 0 && a.animate;
    if (rolling) {
        s.steer += (turn / std::max(dt, .001f) - s.steer) * (1 - expf(-14 * dt));
        a.lean = std::clamp(s.steer * .06f, -.5f, .5f);
    }
    if (step < 40) {
        float mid = s.yaw + .5f * turn;
        // Signed distance keeps both belts reversing during a back-up.
        s.travel += rolling ? (dx * cosf(mid) + dy * sinf(mid)) / a.scale : step;
    }
    a.travel = s.travel;
    s.yaw += turn;
    if (rolling) {
        s.arc += turn * m.gauge;
        a.arc = s.arc;
        int tile = valid(e.pos()) ? g.map.tile[e.pos()] : Grass;
        float weight = tile == Road ? .16f : tile == Sand ? .67f : 1.f;
        s.bumps += ((moving ? weight : 0) - s.bumps) * (1 - expf(-9 * dt));
        a.bumps = s.bumps;
    }
    // Turrets traverse. They no longer flick onto a new target.
    const float traverse = (person ? 14.f : e.kind == Heavy || e.kind == Boat ? 6.5f : 9.f) * dt;
    s.aim += std::clamp(deltaAngle(s.aim, aim) * (1 - std::exp(-14 * dt)), -traverse, traverse);
    a.yaw = s.yaw;
    a.aim = s.aim;
    float grade = 0;
    if (rolling) {
        contactPatch(g.map, m, a);
        float response = snap ? 1.f : 1 - expf(-16 * dt);
        grade = a.contact[1] / .057f - .82f * sinf(Pi * exit);
        s.heave += (a.contact[0] - s.heave) * response;
        s.camber += (a.contact[2] / std::max(1.f, m.gauge) - s.camber) * response;
    }
    float pace = moving ? 1.f : 0.f;
    if (person && footRig(slot) && moving && !scene.reduceMotion) {
        float velocity = drive ? drive->pace() * U : hypotf(float(e.x - e.oldX), float(e.y - e.oldY));
        pace = std::clamp((velocity - 15) / 21.f, .28f, 1.f);
    }
    auRide(&s.ride, m.rig, dt, pace, a.lean, grade, a.altitude, s.travel, t, a.seed * 6.28f);
    a.ride = s.ride;
    if (rolling) {
        a.ride.spring += s.heave;
        a.ride.bank += s.camber;
    }
    if (exit < 1 && m.gauge > 0 && a.animate) {
        // Unload each axle as it leaves the ramp, then settle the chassis
        // on the ground. Keep horizontal motion on Scene::at for picking.
        float lip = sinf(Pi * exit);
        a.ride.pitch -= .063f * lip;
        a.ride.spring -= .45f * lip * cosf(3.5f * Pi * exit);
        a.bumps = std::max(a.bumps, lip);
    }
    if (e.fixedWing()) {
        // Avoid yaw lag around a tight turn. Pitch and bank are independent
        // of aim, so the same pose projects into the ground shadow.
        s.yaw += deltaAngle(s.yaw, yaw) * (1 - std::exp(-16 * dt));
        a.aim = a.yaw = s.yaw;
        float up = std::clamp((e.oldAir + scene.blend * (e.air - e.oldAir)) / float(Hz), 0.f, 1.f);
        flightPose(a, s, up, e.air<e.oldAir, e.air> e.oldAir, dt, snap);
        while (!s.wake.empty() && t - s.wake.front().t > .37f)
            s.wake.pop_front();
        if (scene.detail() && !scene.reduceMotion && moving && up > .74f && !e.stats().seats) {
            float wing = m.radius * a.scale * .66f;
            Point back{-cosf(a.yaw), -sinf(a.yaw), 0}, across{back.y, -back.x, 0};
            Point root = point + back * (.27f * wing) + Point{0, 0, .14f};
            Point span = (across * cosf(a.ride.bank) + Point{0, 0, sinf(a.ride.bank)}) * wing;
            State::Wake now{{root + span, root - span}, t};
            auto prev = now;
            for (auto it = s.wake.rbegin(); it != s.wake.rend(); ++it) {
                float k = 1 - (t - it->t) / .37f;
                float width = .024f + .034f * (1 - k);
                Color col(0xd9eeff, k * k * (.26f + .52f * fabsf(a.ride.bank)));
                for (int side = 0; side < 2; side++) {
                    Point a = prev.tip[side], b = it->tip[side], w = across * width;
                    auto visible = [&](Point p) {
                        int cellId = cell(int(floorf(p.x)), int(floorf(p.y)));
                        return valid(cellId) && (scene.reveal || g.players[scene.me].sight[cellId] == 2);
                    };
                    if (visible(a) && visible(b) && hypotf(b.x - a.x, b.y - a.y) < 1.f)
                        scene.lights.quad(a - w, b - w, b + w, a + w, col);
                }
                prev = *it;
            }
            if (s.wake.empty() || t - s.wake.back().t > .022f)
                s.wake.push_back(now);
        } else
            s.wake.clear();
    }
    a.speed = s.ride.speed;
    int reload = std::max(2, e.stats().delay - e.rank * 2);
    a.age = e.shooting ? (reload - e.shooting + scene.blend + scene.afterMatch) / Hz : 2.f;
    a.kick = auKick(a.age);
    if (person && footRig(slot) && a.animate) {
        float stride = strideLength(auSmooth((a.speed - .32f) / .61f), a.seed);
        // Let the upper body keep the target in its sights while the
        // planted foot pushes sideways into cover. Backpedal on retreat.
        float offset = 0;
        bool retreat = false;
        if (e.focus && moving && (drive || e.oldX != e.x || e.oldY != e.y)) {
            offset = deltaAngle(yaw, drive ? atan2f(drive->to.y - drive->from.y, drive->to.x - drive->from.x)
                                           : atan2f(float(e.y - e.oldY), float(e.x - e.oldX)));
            retreat = fabsf(offset) > 1.75f;
            if (retreat)
                offset -= copysignf(Pi, offset);
        }
        s.sidestep += (std::clamp(offset, -1.2f, 1.2f) - s.sidestep) * (snap ? 1.f : 1 - expf(-19 * dt));
        a.sidestep = s.sidestep;
        if (step < 40)
            s.gait += (retreat ? -step : step) / stride;
        a.gait = s.gait;
        bool gun = auStyle(slot) == AU_CARRY;
        float duck = !moving && (e.entrenched || (e.kind == Tech && e.captureTicks)) ? 1.f
                     : !moving && (e.focus || e.shooting) && gun                     ? .45f + .26f * a.seed
                                                                                     : 0.f;
        duck = std::max(duck, a.flash * (moving ? .24f : .80f));
        // Incoming fire keeps a soldier low. Advanced rules supply the exact
        // suppression timer. Elsewhere, and for a grazing round, use the time
        // since the last hit. A pinned rifleman hides, rises to shoot, then
        // drops again. On the move the whole body stays bent over a short run.
        float pressure = std::max(auUnit(e.suppression / (1.6f * Hz)), auUnit(1.4f - (t - s.hit) * .52f));
        if (pressure > 0) {
            float peek = auSmooth(1.6f * sinf(1.9f * t + 6.28f * a.seed) - .5f);
            bool aiming = a.age < .45f;
            float pinned = aiming ? .58f : .97f - .34f * peek;
            duck = std::max(duck, pressure * (moving ? .52f : pinned));
        }
        s.crouch += (duck - s.crouch) * (snap ? 1.f : 1 - expf(-(s.crouch < duck ? 15 : 7) * dt));
        a.crouch = s.crouch;
        if (gun && e.shooting && reload >= 7) {
            float cycle = auUnit((reload - e.shooting + scene.blend) / reload);
            a.reload = auSmooth((cycle - .24f) / .31f) * auSmooth((.96f - cycle) / .29f) *
                       std::min(1.f, reload / 18.f);
        }
    }
    if (!scene.reduceMotion && e.skin != 99)
        recoil(a, e.kind);
    if (e.kind == Miner) {
        // Only the visible load settles. The delivery and credit event stay atomic.
        float fill = std::clamp(float(e.cargo) / g.holdSize(e.side), 0.f, 1.f);
        s.load += (fill - s.load) * (snap || scene.reduceMotion ? 1.f : 1 - expf(-12 * dt));
        a.cargo = s.load < .003f ? 0 : s.load;
    }
    a.stage = e.selling               ? (e.selling - scene.blend) / 24.f
              : e.created && !folding ? std::max(0.f, (completion - .41f) / .59f)
                                      : completion;
    a.blackout = !player.powered() || e.disabled;
    if (site) {
        bool running = !e.queue.empty() && !e.pause && !e.disabled && !e.selling;
        bool opening = (running && e.wait >= player.item(e.queue.front()).build - 18) ||
                       (e.release.tick >= 0 && g.tick - e.release.tick + scene.afterMatch < 14);
        s.load += (float(running) - s.load) * (snap ? 1.f : 1 - expf(-5 * dt));
        a.work = s.load;
        float rpm = a.blackout || !e.ready() ? 0.f : 2.75f + 3.15f * s.load;
        s.ride.rpm += (rpm - s.ride.rpm) * (1 - expf(-3 * dt));
        s.ride.rotor = fmodf(s.ride.rotor + dt * s.ride.rpm, 2 * Pi);
        a.ride.rotor = s.ride.rotor;
        s.gate = snap ? float(opening) : std::clamp(s.gate + dt * (opening ? 2.5f : -1.14f), 0.f, 1.f);
        a.gate = s.gate;
        // A completed hull travels to the lip before control passes to the
        // new entity. Keep this visual cue private to the producing player.
        if (m.interior && e.side == scene.me && a.animate && a.gate > .1f && running &&
            (e.release.tick < 0 || g.tick - e.release.tick >= 14)) {
            auto &item = player.item(e.queue.front());
            int left = item.build - e.wait;
            if (left <= 14 && item.slot > 0 && item.producer == Mill && !item.infantry()) {
                Instance hull{};
                hull.slot = item.slot;
                hull.side = a.side;
                hull.yaw = hull.aim = a.yaw;
                hull.scale = models[hull.slot].fieldScale;
                float pull = auSmooth((14 - left + scene.blend) / 14.f);
                float travel = .92f * pull;
                hull.pos = point + Point{0, .39f + travel, .14f};
                hull.travel = travel / hull.scale;
                queue.push_back(hull);
            }
        }
        if (e.kind == Depot)
            for (auto &effect : g.effects)
                if (effect.type == 2 && hypotf(float(effect.x - e.x), float(effect.y - e.y)) < U * 3)
                    a.unload = std::min(1.f, (effect.age + scene.blend) / 21.f);
    }
    if (scene.reduceMotion) {
        // Preserve the actual heading, speed, gate and assembly progress.
        a.ride.pitch = a.ride.bank = a.ride.spring = a.ride.rotor = 0;
        a.kick = a.flash = 0;
    }
    int seq = g.won(e.side)                      ? 32
              : e.entrenched                     ? (a.age < .29f ? 29 : 28)
              : e.kind == Tech && e.captureTicks ? -2
              : a.age < .29f                     ? 4
              : moving                           ? 1
                                                 : 9;
    if (e.kind == Scout && !snap && !moving && g.winner < 0) {
        bool lowered = s.seq == 27 || s.seq == 28 || s.seq == 29;
        if (e.entrenched && (!lowered || (s.seq == 27 && t - s.entered < .35f)))
            seq = 27;
        if (!e.entrenched && (lowered || (s.seq == 31 && t - s.entered < .35f)))
            seq = 31;
    }
    pose(a, s, e.id, seq, t, snap);
    queue.push_back(a);
}
static void object(const Scene &scene, int c, Placement item) {
    Instance a{};
    a.slot = item.slot;
    a.side = item.side;
    a.pos = center(c);
    auto &m = models[a.slot];
    int k = fieldRole(a.slot);
    a.pos.z = k == Jet ? 1.47f : .045f;
    a.gear = k == Jet ? 1.f : 0.f;
    a.yaw = a.aim = Pi / 2;
    a.seed = rand01(c);
    a.scale = k < 0           ? std::min(.04f, .81f / m.radius)
              : k < Miner     ? (spec[a.slot].radius ? 1.98f : .76f) / m.radius
              : a.slot >= 200 ? infantryScale
                              : m.fieldScale;
    if (a.slot >= 200 && a.slot < 300) {
        auto &state = poses[-c - 10];
        state.clock = scene.time;
        pose(a, state, -c - 10, 9, scene.time, state.slot != a.slot);
        state.slot = a.slot;
    }
    queue.push_back(a);
}
static void remnant(const Scene &scene, const Effect &f) {
    if (!design(f.slot))
        return;
    Instance a{};
    a.slot = f.slot;
    a.side = f.owner >= 0 ? f.owner : f.side;
    a.pos = {float(f.x) / U, float(f.y) / U, .03f};
    float progress = scene.effectTicks(f) / Hz;
    if (progress >= (f.type == 5 ? 1.9f : 1.1f))
        return;
    a.seed = rand01(f.x * 31 + f.y);
    a.aim = a.yaw = atan2f(f.dy, f.dx);
    a.age = 2;
    if (f.type == 1 && a.slot >= AU_P_E1 && a.slot < AU_P_DLPH) {
        a.pos.z += std::max(0.f, effectHeight(f) - 5.f * progress * progress);
        a.scale = infantryScale;
        a.person = palettes.size();
        palettes.emplace_back();
        auPersonPose(&palettes.back(), a.slot, 11, progress, scene.time, 0, 0, .5f);
        a.pos.z -= std::max(0.f, progress - .6f) * .36f;
    } else if (f.type == 5) {
        auto &m = models[a.slot];
        a.scale = (fieldRole(a.slot) >= 0 && spec[a.slot].radius ? 1.98f : .76f) / m.radius;
        a.stage = f.duration ? 1 - float(f.work) / f.duration : 1;
        // Shear, hinge and floor clipping in both the shadow and color passes.
        a.lean = std::clamp((progress - .055f) / 1.52f, 0.f, 1.f);
        a.integrity = .03f;
        a.yaw = Pi / 2;
        a.aim = a.yaw;
        a.blackout = 1;
    } else if (f.type == 1 && fieldRole(a.slot) >= Miner) {
        bool ship = fieldRole(a.slot) == Boat, plane = fieldRole(a.slot) == Jet;
        float sink = auSmooth((progress - (ship ? .08f : .42f)) / (ship ? .95f : .63f));
        a.scale = models[a.slot].fieldScale;
        a.integrity = .02f;
        a.blackout = 1;
        float sign = a.seed < .5f ? -1.f : 1.f;
        a.ride.bank = sign * (plane ? 2.4f * progress : (ship ? .66f : .19f) * auSmooth(progress * 3.f));
        a.ride.pitch = plane ? -.98f * progress : -.29f * sink;
        float drop = std::max(0.f, effectHeight(f) - 5.f * progress * progress);
        a.pos.z += drop - sink * (models[a.slot].top * a.scale + .43f);
    } else
        return;
    queue.push_back(a);
}
static void exhibit(const Scene &scene) {
    Instance a{};
    a.slot = scene.exhibit;
    a.side = scene.livery;
    auto &model = models[a.slot];
    const float t = scene.time, p = fmodf(scene.examine, 5.f) / 5.f;
    a.scale = std::min(3.47f / model.radius, 5.2f / (model.top - model.bottom));
    a.pos = {scene.cam.x, scene.cam.y + .40f * a.scale * (model.top + model.bottom), .045f};
    auto &s = poses[-1];
    bool snap = s.slot != a.slot;
    if (snap) {
        s = State{};
        s.slot = a.slot;
    }
    bool site = a.slot >= 300;
    a.yaw = site ? Pi / 2 : .48f;
    a.aim = a.yaw + .62f * sinf(t * 1.26f);
    a.speed = (scene.motion == 1 || (scene.motion == 0 && (p < .40f || a.slot < 200))) ? 1.f : 0.f;
    a.travel = t * 28.f * a.speed;
    a.animate = !scene.reduceMotion;
    a.gait = t * 2.81f * a.speed;
    a.arc = a.animate && model.gauge > 0 ? model.gauge * (1 - cosf(t)) * .46f * a.speed : 0;
    a.bumps = a.animate ? a.speed : 0;
    a.seed = .26f;
    a.gate = .5f - .5f * cosf(p * Pi * 2);
    a.work = 1;
    a.unload = p;
    a.cargo = a.gate;
    a.age = fmodf(t, .92f);
    a.kick = auKick(a.age);
    if (scene.motion == 2) {
        // Scenery has no building foundations. Applying construction clipping
        // to elevated bridge spans makes them disappear in Deploy.
        a.stage = site && fieldRole(a.slot) >= 0 ? std::min(1.f, p * 1.4f) : 1.f;
        a.fold = (model.rig >= 4 && model.rig <= 6) ? p : 0;
    }
    if (scene.motion == 3) {
        a.integrity = .27f;
        a.flash = std::max(0.f, 1.f - p * 6);
    }
    if (model.rig >= 20 && model.rig <= 25) {
        a.altitude = a.gate * 22;
        a.gear = auUnit((a.gate - .065f) / .57f);
    }
    if (a.animate && scene.motion == 7) {
        float phase = a.age / .92f;
        a.reload = auSmooth((phase - .24f) / .31f) * auSmooth((.96f - phase) / .29f);
        a.crouch = .42f;
    }
    auRide(&s.ride, model.rig, snap ? .016f : std::clamp(t - s.clock, 0.f, .1f), a.speed, .42f * sinf(t), 0,
           a.altitude, a.travel, t, 0);
    a.ride = s.ride;
    int role = fieldRole(a.slot);
    if (scene.motion == 7 && role >= Miner && a.slot != 99 && spec[a.slot].damage && !scene.reduceMotion)
        recoil(a, role);
    int seq = scene.motion == 0   ? (p < .40f   ? 1
                                     : p < .65f ? 4
                                                : 9)
              : scene.motion == 1 ? 1
              : scene.motion == 2 ? (p < .25f   ? 27
                                     : p < .64f ? 29
                                                : 31)
              : scene.motion == 3 ? (p < .5f ? 11 : 9)
              : scene.motion == 4 ? -2
              : scene.motion == 5 ? 32
              : scene.motion == 6 ? 8
                                  : 4;
    pose(a, s, -1, seq, t, snap);
    s.clock = t;
    queue.push_back(a);
}
// Eight trees fit in the shared rig's 24-vector canopy uniform on
// compatibility GL. Draw the same instance data in color and depth, leaving
// damaged or falling trees on the individual, articulated path.
struct Grove {
    int slot = 0, count = 0;
    Range mesh;
    float records[8][3][4];
    void flush(const Uniforms &loc, bool motion) {
        if (!count)
            return;
        u1i(loc.treeBatch, 1);
        u2(loc.key, slot, slot);
        u4(loc.drive, 0, 0, 0, 1);
        u4(loc.pose, 0, 0, motion, 0);
        u3(loc.action, 0, 0, 0);
        vectors(loc.canopy, 3 * count, &records[0][0][0]);
        instanced(GL_TRIANGLES, mesh.count, GL_UNSIGNED_INT, (void *)(uintptr_t(mesh.first) * 4), count);
        u1i(loc.treeBatch, 0);
        count = 0;
    }
    void append(const Instance &a, Range r, const Uniforms &loc, bool motion) {
        slot = a.slot;
        mesh = r;
        // XY scale, Z scale and yaw are read by the shared studio rig.
        // Pick coordinates carry the local blast impulse in this pass.
        const float tree[][4] = {
            {a.scale, 0, 1, 1}, {a.pos.x, a.pos.y, a.pos.z, a.yaw}, {a.ride.pitch, a.ride.bank, a.seed, 0}};
        std::memcpy(records[count], tree, sizeof tree);
        if (++count == 8)
            flush(loc, motion);
    }
};
// At the strategic camera's lowest detail step, a soldier spans only a
// handful of shadow texels. In Performance mode batch their silhouettes and
// those of ground vehicles into one draw. Flight, ships, structures, debris,
// partial rollouts and closer views always use the animated depth meshes.
static bool compactCaster(const Instance &a) {
    if (a.piece.count || a.stage < .99f || a.slot >= ashfallSlot)
        return false;
    const int role = fieldRole(a.slot);
    return role >= Miner && role != Boat && role != Jet;
}

static bool compactShadows(const Scene &scene) {
    return !scene.renderScale && !scene.exhibit && scene.strategic();
}

static void drawCompactCasters() {
    static Mesh shapes;
    shapes.v.clear();
    for (const auto &a : queue) {
        if (!compactCaster(a))
            continue;
        const auto &m = models[a.slot];
        const float height = std::max(.04f, m.top * a.scale);
        Model caster(shapes, a.pos, a.yaw);
        if (a.person >= 0) {
            caster.box(0, 0, .02f, .18f, .20f, height * .76f, 0xffffff);
        } else {
            const float span = std::clamp(m.radius * a.scale, .28f, 1.05f);
            caster.box(0, 0, .02f, span * 1.46f, span * 1.07f, height * .49f, 0xffffff);
            caster.box(0, 0, height * .46f, span * .77f, span * .64f, height * .26f, 0xffffff);
        }
    }
    if (!shapes.v.empty())
        shapes.draw();
}

static void render(const Scene &scene, bool shadow, bool compactDepth = false) {
    use(shadow ? casterProgram : program);
    for (int i = 0; i < 2; i++) {
        active(GL_TEXTURE1 + i);
        glBindTexture(GL_TEXTURE_2D, maps[i]);
    }
    active(GL_TEXTURE0);
    bind(GL_ARRAY_BUFFER, vbo);
    bind(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glVertexPointer(3, GL_SHORT, 20, nullptr);
    glNormalPointer(GL_BYTE, 20, (void *)6);
    enable(6);
    enable(7);
    attribute(6, 3, GL_UNSIGNED_BYTE, GL_FALSE, 20, (void *)9);
    attribute(7, 3, GL_SHORT, GL_FALSE, 20, (void *)12);
    // Submit separate opaque batches. Both use the same geometry LOD,
    // motion uniforms, shadow map and light list. Portraits stay on surface.
    bool hasSmall = false, hasGrove = false;
    auto batch = [&](const Uniforms &loc, int group) {
        float turn = scene.cam.turn, tilt = scene.cam.tilt;
        u3(loc.eye, sinf(turn) * cosf(tilt), cosf(turn) * cosf(tilt), sinf(tilt));
        uniform1(loc.clock, scene.reduceMotion && !scene.exhibit ? 0.f : scene.time);
        uniform1(loc.shadow, shadow);
        Grove grove[4][3];
        const bool canBatch =
            instanced && loc.canopy >= 0 && loc.treeBatch >= 0 && !scene.exhibit && (shadow || group == 2);
        for (auto &a : queue) {
            if (compactDepth && compactCaster(a))
                continue;
            auto &m = models[a.slot];
            float pixels = a.scale * scene.cam.scale();
            bool compact = !shadow && !scene.exhibit &&
                           ((m.rig < 43 && pixels < 1.35f) || (m.rig >= 80 && (pixels < 3.f || scene.region)));
            int target = compact ? (m.rig >= 80 ? 2 : 1) : 0;
            if (target != group) {
                hasSmall |= target == 1;
                hasGrove |= target == 2;
                continue;
            }
            bool site = m.rig >= 50;
            float ratio =
                scene.exhibit ? 3 : pixels * (scene.detail() ? (queue.size() < 160 ? 1.23f : 1.f) : .64f);
            int level = ratio < .86f ? 0 : ratio < 1.7f ? 1 : 2;
            Range r = level == 0 ? m.distant : level == 1 ? m.medium : m.full;
            if (a.piece.count)
                r = a.piece;
            if (canBatch && a.slot >= 80 && a.slot <= 83 && !a.piece.count && !a.work && !a.lean) {
                grove[a.slot - 80][level].append(a, r, loc, !scene.reduceMotion);
                continue;
            }
            float distant = std::clamp((1.1f - ratio) * 1.7f, 0.f, 1.f);
            u2(loc.weights, distant, std::clamp((ratio - 1.25f) * 1.1f, 0.f, 1.f));
            if (loc.filter >= 0)
                u2(loc.filter, std::max(1.f, 1.4f / ratio), distant);
            u2(loc.key, m.rig, a.slot);
            u4(loc.origin, a.pos.x * 35, a.pos.y * 35, 1, 1);
            u3(loc.anchor, a.pos.x, a.pos.y, a.pos.z);
            uniform1(loc.unitScale, a.scale);
            uniform1(loc.variation, a.seed);
            uniform1(loc.integrity, a.integrity);
            uniform1(loc.flash, scene.reduceFlash ? 0.f : a.flash * (site ? .11f : .47f));
            float channel = m.rig >= 80                  ? float(!scene.reduceMotion)
                            : m.rig >= 20 && m.rig <= 25 ? a.gear
                                                         : a.arc;
            u4(loc.pose, a.yaw, a.aim, channel, a.bumps);
            u4(loc.drive, site ? a.gate : a.travel, site ? a.work : a.speed, a.lean, a.stage);
            u4(loc.ride, a.ride.pitch, a.ride.bank, a.ride.spring, a.ride.rotor);
            vectors(loc.patch, 1, a.contact.data());
            u2(loc.cargo, a.cargo, 0);
            u2(loc.operation, a.unload, a.blackout);
            // Positive values of aloft.y are reserved for the iron finish.
            u2(loc.aloft, a.altitude, -a.feed);
            u3(loc.action, a.kick, a.age, a.fold);
            if (a.person >= 0)
                matrix(loc.person, AU_BONES, GL_FALSE, palettes[a.person].joint[0].m);
            if (!shadow) {
                if (loc.service >= 0)
                    u4(loc.service, a.rank, m.service.x, m.service.y, m.service.z);
                Color color = PaintColors[a.side];
                u3(loc.team, color.r, color.g, color.b);
                u3(loc.body, m.paint.r, m.paint.g, m.paint.b);
            }
            glDrawElements(GL_TRIANGLES, r.count, GL_UNSIGNED_INT, (void *)(uintptr_t(r.first) * 4));
        }
        if (canBatch)
            for (auto &tree : grove)
                for (auto &level : tree)
                    level.flush(loc, !scene.reduceMotion);
    };
    batch(shadow ? casterLoc : surfaceLoc, 0);
    if (hasSmall) {
        sky::apply(distantProgram, scene, false);
        glEnable(GL_CLIP_PLANE0);
        glEnable(GL_CLIP_PLANE1);
        batch(distantLoc, 1);
        glDisable(GL_CLIP_PLANE0);
        glDisable(GL_CLIP_PLANE1);
    }
    if (hasGrove) {
        sky::apply(groveProgram, scene, false);
        uniform1(location(groveProgram, "biome"), float(scene.region));
        batch(groveLoc, 2);
    }
    disable(6);
    disable(7);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
    bind(GL_ARRAY_BUFFER, 0);
    bind(GL_ELEMENT_ARRAY_BUFFER, 0);
    use(0);
}
} // namespace art
