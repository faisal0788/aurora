// Ashfall is a render-only asset. Its nose is the origin, so the simulated
// impact point and the visible tip coincide at every level of detail.
namespace ashfall {
constexpr float scale = .025f, bell = 89.f, width = .92f;
enum Finish : uint8_t {
    Porcelain = 1,
    Steel = 4,
    Soot = 9,
    Livery = 10,
    Vermilion = 14,
    Nickel = 36,
    Amber = 39,
    Carbon = 42,
    Gunmetal = 43,
    Hazard = 203
};
struct Builder {
    std::vector<Packed> &vertices;
    std::vector<unsigned> &indices;
    int sides;
    static Point radial(float a) { return {cosf(a), sinf(a), 0}; }
    static Point up(float h) { return {0, 0, h}; }
    unsigned put(Point p, Point n, Finish mat) {
        Packed v{};
        n.z *= width; // Inverse transpose for the narrower cross section.
        float k = 127.f / std::max(.0001f, sqrtf(n.x * n.x + n.y * n.y + n.z * n.z));
        v.p[0] = int16_t(lroundf(p.x * width * 128));
        v.p[1] = int16_t(lroundf(p.y * width * 128));
        v.p[2] = int16_t(lroundf(p.z * 128));
        v.normal[0] = int8_t(lroundf(n.x * k));
        v.normal[1] = int8_t(lroundf(n.y * k));
        v.normal[2] = int8_t(lroundf(n.z * k));
        v.mat = mat;
        v.edge = 60;
        vertices.push_back(v);
        return unsigned(vertices.size() - 1);
    }
    void face(Point a, Point b, Point c, Point d, Finish mat) {
        Point u = b - a, v = d - a;
        Point n{u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
        auto i = put(a, n, mat);
        put(b, n, mat);
        put(c, n, mat);
        put(d, n, mat);
        indices.insert(indices.end(), {i, i + 1, i + 2, i, i + 2, i + 3});
    }
    // A turned profile with smooth circumferential normals, hard shoulders
    // and separate paint boundaries. Close the seam with the original pair.
    void band(float z, float r, float end, float outer, Finish mat, bool curved = false) {
        unsigned base = unsigned(vertices.size());
        for (int i = 0; i < sides; ++i) {
            auto axis = radial(2 * Pi * i / sides);
            Point n = axis * (end - z) + up(r - outer);
            auto normal = [&](float t) { return curved ? axis - up(.041f * (23.f - t)) : n; };
            auto a = put(axis * r + up(z), normal(z), mat);
            put(axis * outer + up(end), normal(end), mat);
            unsigned b = i + 1 == sides ? base : a + 2;
            if (r > 0)
                indices.insert(indices.end(), {a, b, b + 1});
            if (outer > 0)
                indices.insert(indices.end(), {a, b + 1, a + 1});
        }
    }
    // Raised, bevelled strips following the fuselage. At a distance these
    // merge into a small number of broad paint panels.
    void rib(float a, float r, float z, float end, float half, float high, Finish mat) {
        auto normal = radial(a), across = radial(a + Pi / 2);
        Point p = normal * r + up(z), q = normal * r + up(end);
        auto step = normal * high, side = across * half, edge = side * .67f;
        float lip = std::min(high, (end - z) * .28f);
        Point l = p + step + up(lip), h = q + step - up(lip);
        face(l - edge, l + edge, h + edge, h - edge, mat);
        face(p - side, p + side, l + edge, l - edge, mat);
        face(h - edge, h + edge, q + side, q - side, mat);
        face(p + side, q + side, h + edge, l + edge, Gunmetal);
        face(q - side, p - side, l - edge, h - edge, Gunmetal);
    }
    // The warning roundel follows the curvature of the casing. All marks
    // are opaque geometry, including the charcoal trefoil and its hub.
    void roundel(float a, int detail) {
        auto patch = [&](float r, float inner, float outer, float start, float arc, int segments,
                         Finish mat) {
            unsigned base = unsigned(vertices.size());
            for (int i = 0; i <= segments; ++i) {
                float t = start + arc * i / segments;
                for (float w : {inner, outer}) {
                    auto n = radial(a + w * cosf(t) / 10.6f);
                    put(n * r + up(42.f + w * sinf(t)), n, mat);
                }
                if (i) {
                    unsigned j = base + 2 * (i - 1);
                    indices.insert(indices.end(), {j, j + 1, j + 3});
                    if (inner)
                        indices.insert(indices.end(), {j, j + 3, j + 2});
                }
            }
        };
        int n = detail == 2 ? 36 : 18;
        // Subdivide radially as well as around the rim to keep long chords
        // inside the insignia from sinking through the cylindrical shell.
        patch(10.85f, 5.78f, 6.46f, 0, 2 * Pi, n, Soot);
        for (int i = 0; i < 3; ++i)
            patch(10.85f, i * 1.93f, (i + 1) * 1.93f, 0, 2 * Pi, n, Hazard);
        patch(11.03f, 0, .95f, 0, 2 * Pi, n / 2, Soot);
        for (int i = 0; i < 3; ++i) {
            patch(11.03f, 1.46f, 3.2f, i * 2 * Pi / 3, Pi / 3, n / 6, Soot);
            patch(11.03f, 3.2f, 4.94f, i * 2 * Pi / 3, Pi / 3, n / 6, Soot);
        }
    }
    // Swept, tapered stabilisers with solid edges and a raised centre ridge.
    void fin(float a, int detail) {
        Point out = radial(a), across = radial(a + Pi / 2);
        auto section = [&](float t) {
            Point root = out * (9.f + 14.4f * t);
            Point fore = root + up(57.f + 19.8f * t), aft = root + up(81.f + 4.f * t);
            Point width = across * (1.45f - t * .88f);
            return std::array<Point, 6>{fore, fore + up(1.75f) + width,       aft - up(1.12f) + width * .57f,
                                        aft,  aft - up(1.12f) - width * .57f, fore + up(1.75f) - width};
        };
        auto strip = [&](float start, float end, Finish mat) {
            auto lo = section(start), hi = section(end);
            for (int i = 0; i < 6; ++i) {
                int j = (i + 1) % 6;
                face(lo[i], hi[i], hi[j], lo[j], i == 0 || i == 5 ? Steel : i == 1 || i == 4 ? mat : Soot);
            }
        };
        if (detail) {
            strip(0, .21f, Gunmetal);
            strip(.21f, .74f, Vermilion);
            strip(.74f, .85f, Porcelain);
            strip(.85f, 1, Vermilion);
        } else
            strip(0, 1, Vermilion);
        auto cap = section(1);
        face(cap[0], cap[1], cap[2], cap[3], Nickel);
        face(cap[0], cap[3], cap[4], cap[5], Nickel);
    }
    Range build(int detail) {
        unsigned first = unsigned(indices.size());
        sides = detail == 2 ? 40 : detail == 1 ? 24 : 12;
        // Dark ceramic tip, red ogive, silver joint and black locking ring.
        float z = 0, radius = 0;
        auto turn = [&](float end, float r, Finish mat) {
            band(z, radius, end, r, mat, z > 0 && end <= 23);
            z = end;
            radius = r;
        };
        turn(1.35f, 1.47f, Carbon);
        if (detail)
            turn(3.2f, 2.93f, Gunmetal);
        for (int i = 1; i <= (detail ? 10 : 4); ++i) {
            float t = i / (detail ? 10.f : 4.f);
            float u = 1.f - t;
            float h = detail ? 3.2f + 19.8f * t : 1.35f + 21.65f * t;
            turn(h, 10.53f - (detail ? 7.6f : 9.06f) * u * u, Vermilion);
        }
        if (detail) {
            turn(23.4f, 10.8f, Nickel);
            turn(24.2f, 10.8f, Steel);
            turn(24.5f, 10.36f, Carbon);
        }
        turn(27.8f, 10.45f, Soot);
        turn(28.3f, 10.74f, Nickel);
        turn(29.6f, 10.74f, Amber);
        turn(30, 10.6f, Gunmetal);
        turn(52, 10.6f, Porcelain);
        if (detail) {
            turn(52.45f, 10.5f, Carbon);
            turn(55.45f, 10.6f, Porcelain);
            turn(56, 10.9f, Nickel);
        }
        turn(60, 10.9f, Soot);
        turn(60.5f, 10.5f, Steel);
        turn(65.5f, 10.5f, Livery);
        turn(66.1f, 10.8f, Nickel);
        turn(76, 10.5f, Gunmetal);
        turn(78, 9.5f, Steel);
        turn(79.5f, 9.5f, Carbon);
        turn(80, 9.5f, Amber);
        turn(81.5f, 8.8f, Nickel);
        turn(82, 6.58f, Soot);
        turn(84, 6.43f, Steel);
        turn(88, 7.96f, Carbon);
        turn(bell, 8.08f, Nickel);
        turn(bell, 6.96f, Soot);
        turn(84, 5.85f, Amber);
        turn(84, 0, Hazard);
        for (int i = 0; i < 4; ++i) {
            float a = i * Pi / 2, spine = a + Pi / 4;
            fin(spine, detail);
            if (!detail)
                continue;
            rib(spine, 10.28f, 55, 58, 1.28f, 1.11f, Steel);
            rib(spine, 10.25f, 55, 78, 2.26f, 2.4f, Gunmetal);
            rib(a, 10.3f, 66, 76, 3.55f, 1.45f, Steel);
            if (detail == 2) {
                for (int k = 0; k < 4; ++k)
                    rib(a, 11.62f, 67.7f + k * 1.84f, 68.86f + k * 1.84f, 2.38f, .38f, Soot);
            }
        }
        if (detail) {
            for (int i = 0; i < 3; ++i) {
                float spine = i * 2 * Pi / 3;
                roundel(spine + Pi / 3, detail);
                rib(spine, 10.28f, 29.9f, 56, 1.33f, 1.11f, Gunmetal);
                if (detail == 2) {
                    rib(spine, 11.25f, 33, 53, .65f, .43f, Nickel);
                    for (int sign : {-1, 1}) {
                        float line = spine + .38f * sign;
                        rib(line, 10.5f, 32, 33, 1.1f, .32f, Carbon);
                        rib(line, 10.5f, 49.6f, 50.4f, 1.65f, .32f, Carbon);
                    }
                }
            }
            band(16.9f, 9.92f, 17.51f, 10.04f, Steel);
            band(17.51f, 10.04f, 17.9f, 10.12f, Nickel);
            for (int i = 0; i < 20; ++i) {
                float a = i * Pi / 10;
                auto p = [](float t, float z) { return radial(t) * 11.08f + up(z); };
                face(p(a, 56.22f), p(a + .148f, 56.22f), p(a + .29f, 59.77f), p(a + .142f, 59.77f), Amber);
                if (detail == 2) {
                    rib(a, 10.36f, 25, 27, .66f, .44f, Steel);
                    rib(a, 7.38f, 86.8f, 88, .38f, .64f, Steel);
                }
            }
        }
        return {first, unsigned(indices.size()) - first};
    }
};
static void install(std::vector<Packed> &points, std::vector<unsigned> &indices) {
    Builder mesh{points, indices, 0};
    auto &m = models[ashfallSlot];
    m.rig = 26; // Rigid airframe without a wheel or turret animation.
    m.paint = Color(0xebe9df);
    m.radius = 23.4f * width;
    m.top = bell;
    m.full = mesh.build(2);
    m.medium = mesh.build(1);
    m.distant = mesh.build(0);
}
} // namespace ashfall
