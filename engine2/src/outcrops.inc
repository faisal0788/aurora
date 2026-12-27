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
    Color top = Color(0x9d9181).lit(.97f + .062f * rand01(tile * 71));
    // Outliers of harder stone break up high plateaus. Loose chips
    // cluster on the exposed side of the bedding plane.
    if (rand01(tile * 82) > .49f) {
        float size = .115f + .34f * rand01(tile * 59);
        Point tip = middle - Point{0, 0, .087f};
        outcrop(mesh, tip, tile * 103, size, size * (.69f + .43f * rand01(tile)));
    }
    for (int k = 0; k < 4; ++k) {
        Point a = vertices[k], b = vertices[(k + 1) % 4];
        constexpr int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
        if (rock(x + dx[k], y + dy[k])) {
            mesh.tri(middle, a, b, top);
            continue;
        }
        unsigned seed = tile * 541 + k * 97;
        Point out{float(dx[k]), float(dy[k]), 0};
        Point cut = (a + b) * .5f + out * (.47f * rand01(seed) - .23f);
        cut.z += .35f * (rand01(seed + 6) - .5f);
        mesh.tri(middle, a, cut, top);
        mesh.tri(middle, cut, b, top.lit(.95f));
        // Match offsets at adjoining endpoints. Let the centre of each
        // exposed face step back at the softer seam between strata.
        auto edge = [&](Point p, int level) {
            constexpr float height[] = {0, .27f, .49f, .54f, .88f, 1};
            float joint = .064f * sinf(p.x * 3.09f + .82f * p.y) + .048f * cosf(.7f * p.x - 1.42f * p.y);
            float ledge = (level == 2 || level == 3)   ? joint
                          : (level == 1 || level == 4) ? .48f * joint
                                                       : 0.f;
            p.z *= height[level] + ledge;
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
            float radius = .073f + .23f * rand01(seed + 65 + i);
            Point rubble = a + (b - a) * rand01(seed + 12 + i) + out * (.14f + .15f * rand01(seed + 27 + i));
            rubble.z = .006f;
            outcrop(mesh, rubble, seed + 13 * i, radius, radius * (.58f + rand01(seed + 44 + i)));
        }
    }
}

// A .463 vertex alpha tags flexible stems for the field shaders. This
// also omits these tiny triangles from the rigid static sun depth pass,
// where the ground under a newly constructed slab is not yet known.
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
            Color base(0x6b6533, .463f), end(k % 3 ? 0xc6b963 : 0xdcc384, .463f);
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
    if (map.mission == 1 && tile == cell(27, 11))
        quay(mesh, map, 27, 10); // Salt Bay's fishing pier.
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

// Faceted quartz. Deep inclusions, blue-green transmission through the
// upper body and a bevel on the sun-facing facet keep small seams legible.
void minerals(Mesh &mesh, Point p, int seed, float remaining, bool compact = false) {
    const float growth = .56f + .44f * remaining;
    const int crystals = 2 + int(remaining * 4);
    const float spin = rand01(seed * 1561) * 2.f * Pi;
    for (int i = 0; i < crystals + (compact ? 0 : 7); ++i) {
        unsigned id = 4927u * seed + 277u * i;
        bool shard = i >= crystals;
        float phase = spin + 2.4f * i + rand01(id + 23) * .41f;
        Point direction{cosf(phase), sinf(phase)};
        float dist = shard ? .25f + .26f * rand01(id + 1) : .168f * sqrtf(float(i));
        float h =
            (shard ? .065f + .14f * rand01(id + 32) : (i ? .27f : .54f) + .235f * rand01(id + 31)) * growth;
        float r =
            (shard ? .031f + .035f * rand01(id + 27) : .068f + .053f * rand01(id + 2)) * (.7f + .3f * growth);
        Point root = p + direction * dist + Point{0, 0, .006f};
        float lean = (shard ? .76f : .13f + dist * .89f) * h;
        Point axis = direction * lean + Point{0, 0, h};
        Point tip = root + axis - Point{direction.y, -direction.x} * (.42f * r);
        int facets = shard ? 3 : compact ? 4 : 5;
        float shoulder = (.58f + .16f * rand01(id + 49));
        auto rim = [&](int k) {
            float a = phase * 1.72f + k * (2.f * Pi / facets);
            return Point{r * cosf(a), r * sinf(a)};
        };
        Point a = rim(0);
        for (int k = 0; k < facets; ++k) {
            Point b = rim(k + 1);
            float sun = (a.x + b.x - a.y - b.y) / (2.84f * r);
            float transmission = .73f + .28f * sun + .28f * rand01(id + 9 * k);
            Color base = Color(0x134356, .965f).lit(.8f + .24f * sun);
            Color mid = Color(k % 2 ? 0x28e6da : 0x61d3ea, .965f).lit(transmission);
            Color cap = Color(k == 2 ? 0xdefff4 : 0x6bffec, .965f).lit(.84f + .30f * sun);
            auto shoulderPoint = [&](Point v) {
                return root + v * .74f + axis * (shoulder + .069f * v.y / r);
            };
            Vertex u{root + a, base}, v{root + b, base.lit(1.36f)};
            Vertex x{shoulderPoint(a), mid}, y{shoulderPoint(b), mid.lit(.89f)};
            if (shard) {
                mesh.v.insert(mesh.v.end(), {u, v, {tip, mid}});
            } else {
                mesh.v.insert(mesh.v.end(),
                              {u, v, x, x, v, y, {x.p, cap}, {y.p, cap.lit(.91f)}, {tip, cap.lit(1.24f)}});
                if (!compact && k == 1)
                    mesh.tri(x.p, x.p + (y.p - x.p) * .18f, tip, Color(0xb3fff8).lit(1.57f));
            }
            a = b;
        }
        if (shard && (i % 2)) {
            Model grit(mesh, p - direction * dist, spin);
            grit.cone(0, 0, .004f, .089f, .057f, .045f, 0x756658, 4);
        }
    }
}

// Drought-tolerant grass grows in irregular stands, leaving open ground
// between them. The top and base use distinct pigment and vertex weights.
static void tuft(Mesh &mesh, Point root, unsigned seed, float height, bool dry, int count) {
    Color deep(dry ? 0x63521f : 0x354811);
    Color tip(dry ? (seed % 3 ? 0xcabd63 : 0xe7c479) : (seed % 4 ? 0x9cab40 : 0xc7b951));
    const float angle = rand01(seed + 144) * 6.28f;
    for (int k = 0; k < count; ++k) {
        float a = angle + 2.4f * k;
        Point ray{cosf(a), sinf(a)};
        float h = height * (.44f + .61f * rand01(seed + k * 31));
        Point foot = root + ray * (.14f * height) + Point{0, 0, .006f};
        Point half = Point{-ray.y, ray.x} * (.021f + .079f * h);
        Point leaf = foot + ray * (.68f * h) + Point{-.28f * h, .09f * h, h};
        auto lit = tip.lit(.76f + .26f * rand01(seed + k + 9));
        mesh.v.insert(
            mesh.v.end(),
            {{foot - half, deep.alpha(.463f)}, {foot + half, deep.alpha(.463f)}, {leaf, lit.alpha(.463f)}});
    }
}

void groundCover(Mesh &mesh, const Map &map, int tile) {
    const bool shore = map.tile[tile] == Sand;
    if (shore)
        duneGrass(mesh, map, tile);
    unsigned seed = tile * 3719u;
    Point base = center(tile);
    bool edge = false;
    Point water;
    for (Point d : {Point{0, 1}, Point{1, 0}, Point{0, -1}, Point{-1, 0}}) {
        int n = cell(cx(tile) + int(d.x), cy(tile) + int(d.y));
        if (!valid(n))
            continue;
        if (map.tile[n] == Water)
            water = d;
        if (map.tile[n] == Forest || map.tile[n] == Rock || map.tile[n] == Sand)
            edge = true;
    }
    bool swash = shore && (water.x || water.y);
    // Fine shell banks at the high-tide line. Clusters vary in grain,
    // colour and scale. Keep the open centre of the beach navigable.
    if (rand01(seed + 91) < (swash ? .43f : edge ? .14f : .042f)) {
        float angle = rand01(seed + 79) * 6.28f;
        Point axis{cosf(angle), sinf(angle)};
        Point normal{axis.y, -axis.x};
        Point origin = base + water * .16f + normal * (.56f * rand01(seed + 48) - .28f);
        for (int i = 0; i < 6; ++i) {
            unsigned id = seed + 58 * i;
            float spread = .023f + i * .053f;
            Point p = origin + (axis * sinf(float(i) * 2.4f) + normal * cosf(float(i) * 2.4f)) *
                                   (spread * (.43f + .71f * rand01(id + 32)));
            int at = cell(int(floorf(p.x)), int(floorf(p.y)));
            if (!valid(at) || (map.tile[at] != Grass && map.tile[at] != Sand))
                continue;
            float size = (.024f + .079f * rand01(id + 4)) * (i ? .64f : 1.21f);
            p.z = .004f;
            Model rock(mesh, p, 6.28f * rand01(id + 5));
            // .451 marks rigid grit rather than wind-responsive foliage.
            Color tint(swash ? (i % 2 ? 0x988466 : 0xd0ba8e) : 0x827554, .451f);
            rock.cone(0, 0, 0, size, .43f * size, (.39f + .46f * rand01(id + 1)) * size, tint, 5);
        }
    }
    float meadow = sinf(.73f * base.x + .17f * base.y) + cosf(.44f * base.x - .87f * base.y);
    if (swash || rand01(seed + 74) > (shore ? .23f : edge ? .92f : .59f + .17f * meadow))
        return;
    Point patch = base + Point{.56f * rand01(seed + 16) - .28f, .56f * rand01(seed + 17) - .28f};
    int count = edge ? 5 : 3;
    for (int k = 0; k < count; ++k) {
        unsigned id = seed + 57 * k;
        Point p = patch + Point{.55f * rand01(id + 2) - .275f, .48f * rand01(id + 3) - .24f};
        int at = cell(int(floorf(p.x)), int(floorf(p.y)));
        if (!valid(at) || (map.tile[at] != Grass && map.tile[at] != Sand))
            continue;
        float h = (.079f + .119f * rand01(id + 11)) * (edge ? 1.19f : .86f);
        tuft(mesh, p, id, h, shore || meadow > 1.28f, k == 0 ? 9 : 6);
    }
}
