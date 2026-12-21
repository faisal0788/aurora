// Stock mesh upgrades are assembled before the three LOD streams are built.
// They stay in the model's normal depth, light and picking frame. Edited
// Blender exports are left alone when their topology or joint layout changes.
namespace fittings {
struct Builder {
    std::vector<Packed> &points;
    std::vector<unsigned> &indices;

    // Compare topology, not packed coordinates. The latter can differ
    // by one quantization step across compilers and CPUs.
    bool stock(int slot, unsigned triangles, int part, unsigned partTriangles) const {
        auto r = models[slot].full;
        if (r.count != triangles * 3)
            return false;
        unsigned matched = 0;
        for (unsigned i = 0; i < r.count; ++i)
            matched += points[indices[r.first + i]].part == part;
        return matched == partTriangles * 3;
    }
    unsigned vertex(Packed v) {
        points.push_back(v);
        return unsigned(points.size() - 1);
    }
    void box(float x, float y, float z, float dx, float dy, float dz, int material, int part,
             Point pivot = {}) {
        Packed v{};
        v.part = uint8_t(part);
        v.mat = uint8_t(material);
        v.hinge[0] = int16_t(lroundf(256 * pivot.x));
        v.hinge[1] = int16_t(lroundf(256 * pivot.y));
        v.hinge[2] = int16_t(lroundf(256 * pivot.z));
        float center[] = {x, y, z}, extent[] = {dx / 2, dy / 2, dz / 2};
        for (int n = 0; n < 3; ++n) {
            int u = (n + 1) % 3, w = (n + 2) % 3;
            for (int side : {-1, 1}) {
                unsigned first = unsigned(points.size());
                v.normal[n] = int8_t(127 * side);
                v.p[n] = int16_t(lroundf(128 * (center[n] + side * extent[n])));
                for (int corner : {0, 1, 3, 2}) {
                    v.p[u] = int16_t(lroundf(128 * (center[u] + (corner & 1 ? side : -side) * extent[u])));
                    v.p[w] = int16_t(lroundf(128 * (center[w] + (corner & 2 ? 1 : -1) * extent[w])));
                    vertex(v);
                }
                for (unsigned index : {0, 1, 2, 2, 3, 0})
                    indices.push_back(first + index);
                v.normal[n] = 0;
            }
        }
    }

    // Subtract the rectangular service tunnel from the facade. Each split
    // emits the outside polygon, while the inside continues to the next
    // plane. This cuts the wall itself, including in the shadow pass.
    void cut(std::array<unsigned, 3> triangle, float rear, float y, float half, float sill, float roof) {
        struct Plane {
            int axis, sign;
            float edge;
        };
        std::array<unsigned, 12> active{}, keep{}, outside{};
        std::copy(triangle.begin(), triangle.end(), active.begin());
        int count = 3;
        for (auto plane : {Plane{0, 1, rear}, Plane{1, -1, y + half}, Plane{1, 1, y - half},
                           Plane{2, 1, sill}, Plane{2, -1, roof}}) {
            auto distance = [&](unsigned id) {
                return (points[id].p[plane.axis] - lroundf(128 * plane.edge)) * plane.sign;
            };
            int n = 0, m = 0;
            for (int i = 0; i < count; ++i) {
                auto a = active[i], b = active[(i + 1) % count];
                auto da = distance(a), db = distance(b);
                if (da >= 0)
                    keep[n++] = a;
                if (da <= 0)
                    outside[m++] = a;
                if ((da < 0 && db > 0) || (da > 0 && db < 0)) {
                    float t = float(da) / (da - db);
                    Packed v = points[a];
                    for (int j = 0; j < 3; ++j) {
                        v.p[j] += int16_t(lroundf((points[b].p[j] - v.p[j]) * t));
                        v.normal[j] = int8_t(lroundf(v.normal[j] + (points[b].normal[j] - v.normal[j]) * t));
                    }
                    keep[n++] = outside[m++] = vertex(v);
                }
            }
            for (int i = 2; i < m; ++i)
                indices.insert(indices.end(), {outside[0], outside[i - 1], outside[i]});
            if (n < 3 || (n == count && m == count))
                return;
            active = keep;
            count = n;
        }
    }

    // The source model includes the shutter, but directly behind it was a
    // solid wall. Fit the rails, recessed bay and loading gear to its joints.
    void hardware(int slot, float x, float y, float z, float width, float height) {
        auto &model = models[slot];
        auto r = model.full;
        unsigned first = unsigned(indices.size());
        float half = width * .5f - .18f;
        float back = x - 13.6f, floor = z + .13f, top = z + height - .12f;
        std::unordered_map<unsigned, unsigned> local;
        for (unsigned i = 0; i < r.count; i += 3) {
            std::array<unsigned, 3> tri{};
            bool wall = true;
            for (int j = 0; j < 3; ++j) {
                auto id = indices[r.first + i + j];
                auto entry = local.emplace(id, 0);
                if (entry.second)
                    entry.first->second = vertex(points[id]);
                tri[j] = entry.first->second;
                wall &= points[id].part == 62;
            }
            if (wall)
                cut(tri, back, y, half, floor, top);
            else
                indices.insert(indices.end(), tri.begin(), tri.end());
        }
        box(back, y, (floor + top) * .5f, .5f, width, height, 49, 62);
        box(x - 6.82f, y, floor, 13.85f, width, .23f, 46, 62);
        box(x - 6.9f, y, top, 13.38f, width, .32f, 49, 62);
        for (int side : {-1, 1}) {
            float edge = y + half * side;
            box(x - 7, edge, (floor + top) * .5f, 13.72f, .34f, height, 49, 62);
            box(x - 6.72f, y + side * 6.1f, floor + .19f, 13.34f, 2.82f, .26f, 49, 62);
            for (int i = 0; i < 7; ++i)
                box(x - 1.22f - i * 1.65f, y + side * 6.1f, floor + .38f, .72f, 2.44f, .17f, 44, 97);
            for (int i = 0; i < 3; ++i) {
                float xx = x - 1.18f - i * 4.64f;
                box(xx, edge - side * .26f, (floor + top) * .5f, .92f, .86f, height, 42, 62);
                box(xx, edge - side * .73f, floor + 3.12f, .5f, .34f, 4.42f, 15, 98);
                if (side > 0) {
                    box(xx, y, top - .42f, .92f, width, .94f, 44, 63);
                    box(xx, y, top - .98f, .58f, 8.4f, .27f, 13, 98);
                }
            }
            // Jaws retreat to the side wall before the shutter lifts.
            Point pivot{x, float(side), floor};
            box(x - 7.7f, edge - 1.24f * side, floor + 4.34f, 3.48f, 1.77f, 6.55f, 42, 99, pivot);
            box(x - 7.7f, edge - 2.27f * side, floor + 4.34f, 3.74f, .57f, 5.44f, 10, 99, pivot);
            box(x - 5.83f, edge - 1.75f * side, floor + 5.9f, .26f, 1.44f, .54f, 15, 99, pivot);
            box(x + 1.81f, y + side * 9.79f, floor + .72f, 3.24f, .7f, .68f, 42, 62);
            box(x + 1.81f, y + side * 9.79f, floor + 1.13f, 2.77f, .53f, .21f, 15, 98);
        }
        model.full = {first, unsigned(indices.size()) - first};
        model.interior = true;
    }

    // These airframes use the same oleo and wheel assembly. Move each
    // entire bogie to its own mounting point without stretching the wheels.
    void landingGear(int slot, float main, float span, float nose) {
        auto &model = models[slot];
        auto r = model.full, source = models[170].full;
        unsigned first = unsigned(indices.size());
        std::unordered_map<unsigned, unsigned> local;
        for (auto group : {r, source}) {
            bool gear = group.first == source.first;
            for (unsigned i = 0; i < group.count; ++i) {
                auto id = indices[group.first + i];
                auto v = points[id];
                if (gear && v.part != 90 && v.part != 96)
                    continue;
                auto entry = local.emplace(id, 0);
                if (entry.second) {
                    if (gear) {
                        float x = v.hinge[0] > 0 ? nose : main;
                        float y = v.hinge[1] == 0 ? 0 : std::copysign(span, float(v.hinge[1]));
                        v.p[0] += int16_t(lroundf(x * 128 - v.hinge[0] * .5f));
                        v.p[1] += int16_t(lroundf(y * 128 - v.hinge[1] * .5f));
                        v.hinge[0] = int16_t(lroundf(x * 256));
                        v.hinge[1] = int16_t(lroundf(y * 256));
                    }
                    entry.first->second = vertex(v);
                }
                indices.push_back(entry.first->second);
            }
        }
        model.full = {first, unsigned(indices.size()) - first};
        model.gear = true;
    }
};
static void install(std::vector<Packed> &points, std::vector<unsigned> &indices) {
    Builder b{points, indices};
    if (b.stock(301, 30674, 74, 1092))
        b.hardware(301, 25.64f, -.75f, 3.75f, 20.66f, 10.28f);
    if (b.stock(324, 24404, 74, 1092))
        b.hardware(324, 20.93f, 0, 3.82f, 20.14f, 11.7f);
    if (b.stock(342, 18602, 74, 1092))
        b.hardware(342, 19.77f, 0, 3.55f, 18.97f, 10.87f);
    if (!b.stock(170, 5804, 96, 324))
        return;
    if (b.stock(169, 5074, 0, 4514))
        b.landingGear(169, -5, 3.3f, 11.6f);
    if (b.stock(174, 7286, 0, 5038))
        b.landingGear(174, -6.2f, 3.82f, 13);
    if (b.stock(175, 6148, 0, 6148))
        b.landingGear(175, -8.6f, 4.58f, 18.5f);
    if (b.stock(176, 8524, 0, 7180))
        b.landingGear(176, -8.4f, 4.41f, 17);
}
} // namespace fittings
