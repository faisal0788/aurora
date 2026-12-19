// Rings follow shared fractures instead of stacking uniform columns.
// All variation is seeded by map coordinates, never by the camera or time.
void outcrop(Mesh &mesh, Point base, unsigned seed, float radius, float height) {
    auto jitter = [&](int n) { return rand01(seed * 3947 + n) - .5f; };
    float spin = jitter(1) * 6.28f;
    Point lean{jitter(2) * radius * .36f, jitter(3) * radius * .35f, 0};
    Color stone = Color(0x978878).lit(1 + jitter(4) * .27f);
    constexpr int sectors = 9;
    Point last[sectors], band[sectors];
    float shape[] = {1.f, .84f, .76f, .79f, .57f, .37f};
    float level[] = {0, .26f, .46f, .52f, .87f, 1.f};
    for (int row = 0; row < 6; row++) {
        for (int i = 0; i < sectors; i++) {
            float a = spin + 2 * Pi * i / sectors + jitter(i + 10) * .38f;
            float r =
                shape[row] * radius * (1 + jitter(i + 22) * .42f + jitter(100 + row * sectors + i) * .19f);
            float z = height * level[row] * (1 + .17f * jitter(i + 36) + .078f * jitter(85 + i + 19 * row));
            band[i] = base + lean * level[row] + Point{r * cosf(a), r * sinf(a), z};
        }
        for (int i = 0; i < sectors; i++) {
            int j = (i + 1) % sectors;
            if (row) {
                Point edge = band[j] - band[i];
                float light =
                    .92f + (.18f * edge.x - .27f * edge.y) / std::max(.001f, hypotf(edge.x, edge.y));
                auto face = stone.lit(light * (row == 3 ? .67f : row >= 4 ? 1.07f : .86f));
                mesh.tri(last[i], last[j], band[i], face);
                mesh.tri(band[i], last[j], band[j], face.lit(.91f + .2f * jitter(i + row * 47)));
            }
            if (row == 5)
                mesh.tri(band[i], band[j], base + lean + Point{0, 0, height * 1.06f}, stone.lit(1.08f));
        }
        std::copy_n(band, sectors, last);
    }
}

void minerals(Mesh &mesh, Point p, int seed, float remaining) {
    int n = 3 + int(remaining * 5);
    for (int i = 0; i < n; i++) {
        float phase = 2.4f * i + seed, dist = .18f * sqrtf(float(i));
        float height = (.26f + .26f * rand01(248 * seed + i)) * (.56f + .44f * remaining);
        float width = .085f + .055f * rand01(10 * seed + i);
        Point root = p + Point{cosf(phase) * dist, sinf(phase) * dist, .018f};
        Point axis = {.27f * cosf(phase) * height, .27f * sinf(phase) * height, height * .73f};
        Point tip = root + axis * 1.42f;
        Color deep(0x138e91), clear(0x43c6b8);
        for (int k = 0; k < 5; k++) {
            float a = phase + 2 * Pi * k / 5, b = a + 2 * Pi / 5;
            Point x{width * cosf(a), width * sinf(a), 0}, y{width * cosf(b), width * sinf(b), 0};
            float light = .86f - .27f * sinf(a) - .17f * cosf(a);
            Point u = root + x, v = root + y;
            Color foot = deep.lit(light * .82f), end = clear.lit(light);
            mesh.v.insert(
                mesh.v.end(),
                {{u, foot}, {v, foot}, {v + axis, end}, {v + axis, end}, {u + axis, end}, {u, foot}});
            mesh.tri(u + axis, v + axis, tip, Color(k == 2 ? 0xb4f6f0 : 0x60dbd0).lit(.81f + .24f * light));
        }
    }
}
