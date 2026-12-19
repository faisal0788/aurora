// Pieces of a puff are in camera-facing planes at the explosion's actual
// world depth. Outer vertices fade to zero rather than leaving a polygon edge.
struct Plume {
    Mesh &mesh;
    Point right, up;
    explicit Plume(Mesh &output, const Camera &camera) : mesh(output) {
        float c = cosf(camera.turn), s = sinf(camera.turn), a = sinf(camera.tilt);
        right = {c, -s, 0};
        up = {-s * a, -c * a, cosf(camera.tilt)};
    }
    void puff(Point p, float r, Color col, float aspect = 1) {
        static const Point rim[] = {{1, 0},  {.7071f, .7071f},   {0, 1},  {-.7071f, .7071f},
                                    {-1, 0}, {-.7071f, -.7071f}, {0, -1}, {.7071f, -.7071f},
                                    {1, 0}};
        auto edge = col.alpha(0);
        Point last = p + right * r;
        for (int i = 1; i <= 8; i++) {
            Point next = p + right * (rim[i].x * r) + up * (rim[i].y * aspect * r);
            mesh.v.insert(mesh.v.end(), {{p, col}, {last, edge}, {next, edge}});
            last = next;
        }
    }
    void burning(Point p, float size, float t, int seed) {
        for (int j = 0; j < 9; j++) {
            float f = fmodf(.63f * t + j / 9.f + seed * .085f, 1.f);
            float w = .22f + .44f * f;
            Point q = p + Point{f * .53f + .14f * cosf(j * 21.f + f * 3), f * .24f + .16f * sinf(j * 13.f),
                                1.83f * f} *
                              size;
            puff(q, w * size, Color(j % 2 ? 0x232835 : 0x585753, .63f * (1 - f)), 1.14f);
        }
        puff(p, .42f * size, Color(0xff5419, .83f), 1.4f);
        puff(p, .22f * size, Color(0xffed9c, .94f), 1.3f + .41f * sinf(t * 23 + seed));
    }
    void burst(Point p, float size, float progress, int seed) {
        float u = progress, a = sqrtf(u), fade = 1 - u;
        if (size <= .2f) {
            puff(p, .3f * fade, Color(0xffd173, fade));
            return;
        }
        for (int j = 0; j < (size < .75f ? 4 : 11); j++) {
            float angle = 2.4f * j + seed * .016f;
            float f = rand01(seed * 51 + j);
            Point outward{cosf(angle), sinf(angle), .4f + .8f * f};
            Point smoke =
                p + (outward * (a * (.26f + .29f * f)) + Point{.36f * u, .12f * u, u * .54f}) * size;
            puff(smoke, (.29f + .37f * u) * size, Color(j % 2 ? 0x252835 : 0x686052, .73f * fade));
            if (u < .61f) {
                Point hot = p + outward * (size * a * (.31f + .28f * f));
                puff(hot, size * (.42f - .3f * u), Color(j % 2 ? 0xff500c : 0xff950f, 1 - u * 1.64f));
                Point tip = p + outward * (size * (a + .34f * f)) + Point{0, 0, -size * u * u * 3.6f};
                if (tip.z > 0) {
                    Model tracer(mesh, tip);
                    tracer.beam({}, outward * (-.138f * size), .016f, Color(0xffb337, fade));
                }
            }
        }
        if (u < .39f) {
            puff(p, size * .84f, Color(0xff5c12, 1 - 2.56f * u));
            puff(p, size * (.62f - u), Color(0xffffc6, 1 - 2.56f * u));
        }
    }
};
