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

// Adjacent rock cells share the same displaced cap vertices. Only the
// exposed edges receive cut faces and loose scree, leaving a single ridge.
void shelf(Mesh &mesh, const Map &map, int tile) {
    int x = cx(tile), y = cy(tile);
    auto rock = [&](int x, int y) {
        int i = cell(x, y);
        return valid(i) && map.tile[i] == Rock;
    };
    auto cap = [&](int u, int v) {
        int seed = (Width + 1) * v + u;
        int depth = rock(u - 1, v - 1) + rock(u, v - 1) + rock(u, v) + rock(u - 1, v);
        float crest = .30f * sinf(u * .83f + v * .41f) + .21f * cosf(v * .77f - u * .53f);
        return Point{u + .32f * (rand01(seed * 31) - .5f), v + .32f * (rand01(seed * 37) - .5f),
                     .46f + .29f * depth + crest + .29f * rand01(seed * 83)};
    };
    Point vertices[4] = {cap(x, y), cap(x + 1, y), cap(x + 1, y + 1), cap(x, y + 1)};
    Point middle = (vertices[0] + vertices[1] + vertices[2] + vertices[3]) * .25f;
    middle.z += .24f * (rand01(tile) - .35f);
    Color top = Color(0x998d79).lit(.95f + .12f * rand01(tile * 71));
    for (int k = 0; k < 4; ++k) {
        Point a = vertices[k], b = vertices[(k + 1) % 4];
        constexpr int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
        if (rock(x + dx[k], y + dy[k])) {
            mesh.tri(middle, a, b, top);
            continue;
        }
        unsigned seed = tile * 541 + k * 97;
        Point out{float(dx[k]), float(dy[k]), 0};
        Point cut = (a + b) * .5f + out * (.36f * rand01(seed) - .19f);
        cut.z += .35f * (rand01(seed + 6) - .5f);
        mesh.tri(middle, a, cut, top);
        mesh.tri(middle, cut, b, top.lit(.95f));
        // Match offsets at adjoining endpoints. Let the centre of each
        // exposed face step back at the softer seam between strata.
        auto edge = [&](Point p, int level) {
            constexpr float height[] = {0, .27f, .49f, .54f, .88f, 1};
            p.z *= height[level];
            return p;
        };
        Point prev[3]{};
        for (int level = 0; level <= 5; level++) {
            constexpr float lip[] = {.28f, .11f, -.11f, .085f, .045f, 0.f};
            Point next[3] = {edge(a, level), edge(cut, level) + out * lip[level], edge(b, level)};
            if (level) {
                float light = .93f + .16f * out.x - .19f * out.y;
                Color stone = Color(level == 3 ? 0x564e49 : level < 3 ? 0x7d7267 : 0x948272).lit(light);
                for (int j = 0; j < 2; j++)
                    mesh.quad(prev[j], prev[j + 1], next[j + 1], next[j],
                              stone.lit(.87f + .21f * rand01(seed + level * 8 + j)));
            }
            std::copy_n(next, 3, prev);
        }
        if (rand01(seed + 72) > .9f)
            continue;
        for (int i = 0; i < 3; i++) {
            float radius = .07f + .24f * rand01(seed + 65 + i);
            Point rubble = a + (b - a) * rand01(seed + 12 + i) + out * (.14f + .15f * rand01(seed + 27 + i));
            rubble.z = .006f;
            outcrop(mesh, rubble, seed + 13 * i, radius, radius * (.58f + rand01(seed + 44 + i)));
        }
    }
}

// Wind-bent blades grow in short clumps on the dry side of the beach.
// Stay below the infantry silhouette and clear of road and pier approaches.
void duneGrass(Mesh &mesh, const Map &map, int tile) {
    if (rand01(tile * 37) < .26f)
        return;
    Point inland;
    for (Point d : {Point{0, 1}, Point{1, 0}, Point{0, -1}, Point{-1, 0}}) {
        int c = cell(cx(tile) + int(d.x), cy(tile) + int(d.y));
        if (valid(c) && map.tile[c] == Road)
            return;
        if (valid(c) && map.tile[c] == Grass)
            inland = d;
    }
    if (!inland.x && !inland.y)
        return;
    for (int j = 0; j < 3; ++j) {
        unsigned seed = tile * 281 + j * 47;
        Point root = center(tile) + inland * (.17f + .23f * rand01(seed)) +
                     Point{inland.y, -inland.x} * (.85f * rand01(seed + 1) - .425f);
        float height = .08f + .13f * rand01(seed + 2);
        for (int k = 0; k < 9; ++k) {
            float a = k * 2.4f, h = height * (.53f + .57f * rand01(seed + k + 3));
            Point direction{cosf(a), sinf(a)};
            Point foot = root + direction * .029f + Point{0, 0, .006f};
            Point halfWidth = Point{-direction.y, direction.x} * .014f;
            Point tip = foot + direction * (.61f * h) + Point{-.46f * h, .16f * h, h};
            Color base(0x6b6533, .98f), end(k % 3 ? 0xc6b963 : 0xdcc384, .98f);
            mesh.v.insert(mesh.v.end(), {{foot - halfWidth, base}, {foot + halfWidth, base}, {tip, end}});
        }
    }
}

#include "quay.inc"

// Ground-level iron drains along paved verges. Keep these flush so they
// never imply an obstacle on an otherwise traversable tile.
void roadside(Mesh &mesh, const Map &map, int tile) {
    if (tile == cell(27, 7) || tile == cell(34, 7))
        quay(mesh, map, cx(tile));
    for (int k = 0; k < 4; ++k) {
        constexpr int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
        int next = cell(cx(tile) + dx[k], cy(tile) + dy[k]);
        if (!valid(next) || map.tile[next] != Grass || rand01(tile * 73 + k) > .18f)
            continue;
        Point normal{float(dx[k]), float(dy[k]), 0};
        Model drain(mesh, center(tile) + normal * .415f, k * Pi * .5f);
        drain.box(0, 0, .004f, .38f, .16f, .008f, 0x686560);
        drain.box(0, 0, .012f, .335f, .13f, .003f, 0x292d32);
        for (int i = -3; i <= 3; i++)
            drain.box(.046f * i, 0, .015f, .016f, .128f, .006f, 0x867e70);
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
