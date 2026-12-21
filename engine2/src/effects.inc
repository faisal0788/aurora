// Pieces of a puff are in camera-facing planes at the explosion's actual
// world depth. Outer vertices fade to zero rather than leaving a polygon edge.
struct Plume {
    Mesh &mesh;
    Point right, up;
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
            Point q = p + Point{.37f * u * u, .084f * sinf(seed + i * 13.f) * u, .97f * u} * size;
            float density = amount * (.54f - .45f * u) * sinf(Pi * u);
            puff(q, size * (.11f + .21f * u), Color(0x4d555d, density), 1.46f, true);
        }
    }
    // A common crosswind moves both soot and the tips of the flames. Use
    // different turnover times to prevent a line of vehicles burning in sync.
    void burning(Point p, float size, float t, int seed, float amount = 1) {
        float rate = .42f + .11f * rand01(seed + 171);
        float wind = .84f + .16f * sinf(.83f * t + p.x * .18f + p.y * .13f);
        for (int j = 11; j >= 0; --j) {
            float f = fmodf(rate * t + j / 12.f + rand01(seed), 1.f);
            float w = .18f + .54f * f, spin = seed % 71 + j * 2.4f + f * 4;
            Point q = p + Point{f * f * 1.19f * wind + w * .51f * cosf(spin),
                                f * .42f + w * .55f * sinf(spin), f * (2.26f + .32f * rand01(j + seed))} *
                              size;
            float density = amount * .82f * auSmooth(f * 9) * (1 - auSmooth(f));
            Color soot(j % 2 ? 0x20222a : 0x43464c, density);
            puff(q, w * size, soot, 1.17f, true);
        }
        float flicker = sinf(t * 23 + seed);
        puff(p, .4f * size, Color(1.67f, .41f, .07f, .74f * amount), 1.4f);
        for (int i = 0; i < 6; ++i) {
            float f = fmodf((1.38f + .41f * rand01(seed + i)) * t + i / 6.f + rand01(seed + 9), 1.f);
            Point q =
                p +
                Point{.115f * cosf(seed + i * 4.f) + .25f * f * wind, .11f * sinf(i * 14.f), .81f * f} * size;
            puff(q, (.19f - .14f * f) * size, Color(2.f, 1.06f - f * .74f, .08f, amount * (1 - f)), 1.94f);
        }
        puff(p, .19f * size, Color(2.45f, 1.69f, .64f, .92f * amount), 1.3f + .41f * flicker);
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
            Point smoke =
                p + (outward * (a * (.26f + .29f * f)) + Point{.36f * u, .12f * u, u * .54f}) * size;
            puff(smoke, (.29f + .37f * u) * size, Color(j % 2 ? 0x252835 : 0x686052, .73f * fade), 1.f, true);
            if (u < .50f) {
                Point hot = p + outward * (size * a * (.31f + .28f * f));
                puff(hot, size * (.42f - .3f * u),
                     Color(j % 2 ? 0xff400a : 0xff8211, 1 - u * 2.f).lit(1.53f));
                Point tip = p + outward * (size * (a + .34f * f)) + Point{0, 0, -size * u * u * 3.6f};
                if (tip.z > 0) {
                    Model tracer(mesh, tip);
                    tracer.beam({}, outward * (-.11f * size), .009f, Color(2.f, 1.19f, .21f, fade));
                }
            }
        }
        if (u < .26f) {
            puff(p, size * .84f, Color(1.59f, .47f, .09f, 1 - u / .26f));
            puff(p, size * (.62f - u), Color(2.85f, 2.18f, 1.04f, 1 - u / .26f));
        }
    }
};
