// Pieces of a puff are in camera-facing planes at the explosion's actual
// world depth. Outer vertices fade to zero rather than leaving a polygon edge.
struct Plume {
    Mesh &mesh;
    Point right, up;
    Point wind{.86f, .42f, 0};
    bool fine = false;
    float sunX, sunY;
    explicit Plume(Mesh &output, const Camera &camera) : mesh(output) {
        float c = cosf(camera.turn), s = sinf(camera.turn), a = sinf(camera.tilt);
        right = {c, -s, 0};
        up = {-s * a, -c * a, cosf(camera.tilt)};
        // Project the field's sunlight into the billboards' local planes.
        auto sun = [](Point p) { return (.702f * p.x - .892f * p.y + p.z) * .661f; };
        sunX = sun(right);
        sunY = sun(up);
    }
    void puff(Point p, float r, Color col, float aspect = 1, bool smoke = false) {
        static const Point rim[] = {{1, 0},  {.7071f, .7071f},   {0, 1},  {-.7071f, .7071f},
                                    {-1, 0}, {-.7071f, -.7071f}, {0, -1}, {.7071f, -.7071f},
                                    {1, 0}};
        auto edge = [&](Point offset) {
            if (!smoke)
                return col.alpha(0);
            // Keep the warm rim and cooler underside in the smoke shader's
            // non-emissive range across the whole interpolated triangle.
            float k = std::max(0.f, offset.x * sunX + offset.y * sunY);
            return Color(.11f + .42f * k, .14f + .37f * k, .2f + .28f * k, 0);
        };
        Point last = p + right * r;
        Color previous = edge(rim[0]);
        for (int i = 1; i <= 8; i++) {
            Point next = p + right * (rim[i].x * r) + up * (rim[i].y * aspect * r);
            auto current = edge(rim[i]);
            mesh.v.insert(mesh.v.end(), {{p, col}, {last, previous}, {next, current}});
            last = next;
            previous = current;
        }
    }
    // A grey leak precedes open fire. Drift from a fixed seam on the
    // engine or roof. Limit the column to four soft billboards per actor.
    void leak(Point p, float size, float t, int seed, float amount) {
        for (int i = 0; i < 4; ++i) {
            float u = fmodf(.67f * t + .25f * i + rand01(seed), 1.f);
            Point q =
                p + (wind * (.43f * u * u) + Point{0, .084f * sinf(seed + i * 13.f) * u, .97f * u}) * size;
            float density = amount * (.54f - .45f * u) * sinf(Pi * u);
            puff(q, size * (.11f + .21f * u), Color(0x4d555d, density), 1.46f, true);
        }
    }
    // A sub-frame streak follows the true trajectory, with a hot tip and
    // a tapered, cooling tail. Its width is perpendicular to the view.
    void ember(Point tip, Point tail, float radius, float energy) {
        Point d = tip - tail;
        float x = d.x * right.x + d.y * right.y;
        float y = d.x * up.x + d.y * up.y + d.z * up.z;
        Point edge = (right * y - up * x) * (radius / std::max(.0001f, hypotf(x, y)));
        Color white(2.24f, 1.67f, .69f, .86f * energy);
        Color amber(1.48f, .54f, .052f, .03f * energy);
        Point end = edge * .28f;
        mesh.v.insert(mesh.v.end(), {{tip - edge, white},
                                     {tip + edge, white},
                                     {tail + end, amber},
                                     {tail + end, amber},
                                     {tail - end, amber},
                                     {tip - edge, white}});
    }
    // A shaft of light, bright along its spine and clear at both edges.
    void shaft(Point from, Point to, float r0, float r1, Color col) {
        Point d = to - from;
        float x = d.x * right.x + d.y * right.y;
        float y = d.x * up.x + d.y * up.y + d.z * up.z;
        float length = std::max(.0001f, hypotf(x, y));
        Point edge = (right * y - up * x) * (1.f / length);
        for (int i = 0; i < 6; ++i) {
            float u = i / 6.f, v = (i + 1) / 6.f;
            Point a = from + d * u, b = from + d * v;
            Color p = col.alpha(col.a * (1 - u) * (1 - u)), q = col.alpha(col.a * (1 - v) * (1 - v));
            for (float s : {-1.f, 1.f}) {
                Vertex e{a + edge * (s * (r0 + (r1 - r0) * u)), p.alpha(0)},
                    f{b + edge * (s * (r0 + (r1 - r0) * v)), q.alpha(0)};
                mesh.v.insert(mesh.v.end(), {{a, p}, {b, q}, f, {a, p}, f, e});
            }
        }
    }
    // A gas jet. The hot spine fades to nothing at both edges and the tip,
    // with its broadest section a third of the way out from the barrel.
    void jet(Point from, Point to, float radius, float energy) {
        Point d = to - from;
        float x = d.x * right.x + d.y * right.y;
        float y = d.x * up.x + d.y * up.y + d.z * up.z;
        Point edge = (right * y - up * x) * (radius / std::max(.0001f, hypotf(x, y)));
        static constexpr float along[] = {0, .14f, .34f, .66f, 1}, wide[] = {.30f, .82f, 1, .62f, .06f},
                               heat[] = {1, .95f, .66f, .28f, 0};
        for (int i = 0; i < 4; ++i) {
            Point a = from + d * along[i], b = from + d * along[i + 1];
            Color p(1.1f + 1.5f * heat[i], .42f + 1.6f * heat[i], .06f + .95f * heat[i], energy * heat[i]);
            Color q(1.1f + 1.5f * heat[i + 1], .42f + 1.6f * heat[i + 1], .06f + .95f * heat[i + 1],
                    energy * heat[i + 1]);
            for (float s : {-1.f, 1.f}) {
                Vertex u{a + edge * (s * wide[i]), p.alpha(0)}, v{b + edge * (s * wide[i + 1]), q.alpha(0)};
                mesh.v.insert(mesh.v.end(), {{a, p}, {b, q}, v, {a, p}, v, u});
            }
        }
    }
    // Use the wind field from the weather pass for smoke, licks of flame,
    // and lofted embers. Each vent has its own pulse and turnover time.
    void burning(Point p, float size, float t, int seed, float amount = 1) {
        float rate = .38f + .11f * rand01(seed + 171);
        float flicker = sinf(17.4f * t + seed) + .49f * sinf(25.3f * t + seed * .19f);
        auto drift = wind * (.82f + .18f * sinf(.83f * t + p.x * .18f + p.y * .13f));
        float phase = rand01(seed);
        for (int j = 11; j >= 0; --j) {
            float f = fmodf(rate * t + j / 12.f + phase, 1.f);
            float w = .23f + .66f * f, spin = seed % 71 + j * 2.4f + f * 4;
            Point q = p + (drift * (f * f * 1.26f) + Point{w * .42f * cosf(spin), w * .50f * sinf(spin),
                                                           f * (2.63f + .42f * rand01(j + seed))}) *
                              size;
            float density = amount * .96f * auSmooth(f * 7) * (1 - auSmooth(f));
            Color soot(j % 2 ? 0x22222a : 0x37363d, density);
            puff(q, w * size, soot, 1.19f, true);
        }
        puff(p, .36f * size, Color(1.68f, .47f, .07f, .69f * amount), 1.41f);
        int tongues = fine ? 12 : 6;
        for (int i = 0; i < tongues; ++i) {
            float angle = i * 2.4f + seed;
            float f = fmodf((1.25f + .38f * rand01(seed + i)) * t + float(i) / tongues + phase, 1.f);
            float curl = angle + 2.4f * f + .56f * flicker * f;
            Point root{cosf(angle), sinf(angle), 0};
            Point q = p + (root * (.185f * (1 - f)) + drift * (.28f * f * f) +
                           Point{cosf(curl) * .094f, sinf(curl) * .084f,
                                 f * (.55f + .49f * rand01(seed + 17 * i))}) *
                              size;
            float weight = amount * (1.f - f * f) * auSmooth(8 * f);
            puff(q, (.164f - .13f * f) * size, Color(1.94f, 1.08f - f * .74f, .08f, weight),
                 2.08f + .26f * flicker);
        }
        puff(p, .168f * size, Color(2.35f, 1.49f, .52f, .88f * amount), 1.29f + .31f * flicker);
        if (!fine)
            return;
        for (int i = 0; i < 13; ++i) {
            float u = fmodf(t * (.66f + .51f * rand01(seed + i)) + rand01(seed + 37 * i), 1.f);
            float theta = float(seed % 71) + 2.4f * i;
            float swirl = theta + u * 3.17f;
            Point axis{cosf(swirl), sinf(swirl), 0};
            Point rise = drift * (.71f * u * u) + Point{0, 0, 1.76f * u};
            Point tip = p + (axis * (.152f + .32f * u) + rise) * size;
            Point flow = drift * u + Point{-.55f * axis.y, .55f * axis.x, 1.38f};
            ember(tip, tip - flow * (.043f * size), .009f * size, amount * (1 - u));
        }
    }
    void burst(Point p, float size, float progress, int seed) {
        float u = progress, a = sqrtf(u), fade = 1 - u;
        if (size <= .2f) {
            puff(p, .3f * fade, Color(1.82f, 1.12f, .4f, fade));
            return;
        }
        for (int j = 0; j < (size < .75f ? 4 : 11); j++) {
            float angle = 2.4f * j + seed * .016f;
            float f = rand01(seed * 51 + j);
            Point outward{cosf(angle), sinf(angle), .4f + .8f * f};
            // A rolling cap curls back toward the axis as the pressure
            // front decelerates. Soot rises above the shorter-lived flame.
            float roll = u * 5.7f + f * 2.5f;
            Point smoke = p + (outward * (a * (.42f + .29f * f + .10f * cosf(roll))) + wind * (.54f * u * u) +
                               Point{0, 0, u * (.88f + .18f * sinf(roll))}) *
                                  size;
            puff(smoke, (.26f + .42f * u) * size, Color(j % 2 ? 0x282933 : 0x594c42, .77f * fade), 1.13f,
                 true);
            if (u < .50f) {
                Point hot = p + outward * (size * a * (.31f + .28f * f));
                puff(hot, size * (.42f - .3f * u),
                     Color(j % 2 ? 0xff400a : 0xff8211, 1 - u * 2.f).lit(1.53f));
                Point tip = p + outward * (size * (a + .34f * f)) + Point{0, 0, -size * u * u * 3.6f};
                if (tip.z > 0) {
                    Point trail = (outward - Point{0, 0, 14.4f * a * u}) * (.137f * size);
                    ember(tip, tip - trail, .007f * size, fade);
                }
            }
        }
        if (u < .26f) {
            puff(p, size * .84f, Color(1.59f, .47f, .09f, 1 - u / .26f));
            puff(p, size * (.62f - u), Color(2.85f, 2.18f, 1.04f, 1 - u / .26f));
        }
    }
};
