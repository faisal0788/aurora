// Terrain and forces are part of the ordinary map. A save therefore restores
// with the same spawn order, footprints and ore as a fresh launch.
namespace canvas {
struct Canvas {
    Map &m;
    void site(int x, int y, int slot, int owner = 0) { m.placements[cell(x, y)] = {slot, owner}; }
    void lay(int x, int y, int tile) {
        if (x >= 0 && y >= 0 && x < Width && y < Height)
            m.tile[cell(x, y)] = tile;
    }
    void patch(int x, int y, int r, int tile) {
        for (int p = 0; p < Cells; ++p)
            if (dist2(p, cell(x, y)) <= r * r)
                m.tile[p] = tile;
    }
    void block(int x, int y, int x2, int y2, int tile) {
        for (int a = x; a <= x2; ++a)
            for (int b = y; b <= y2; ++b)
                lay(a, b, tile);
    }
    void road(int x, int y, int x2, int y2) {
        int d = std::max({1, std::abs(x2 - x), std::abs(y2 - y)});
        for (int j = 0; j <= d; ++j)
            patch(x + (x2 - x) * j / d, y + (y2 - y) * j / d, 1, Road);
    }
    // Scatter woodland with clearings so a ridge reads as trees, not a wall.
    void grove(int x, int y, int r) {
        for (int p = 0; p < Cells; ++p)
            if (dist2(p, cell(x, y)) <= r * r && m.tile[p] == Grass && (cx(p) * 7 + cy(p) * 13) % 11)
                m.tile[p] = Forest;
    }
};
} // namespace canvas

inline Map Campaign::map(int i) {
    Map m;
    canvas::Canvas c{m};
    const auto &b = brief(i);
    auto patch = [&](int x, int y, int r, int tile) { c.patch(x, y, r, tile); };
    auto road = [&](int x, int y, int x2, int y2) { c.road(x, y, x2, y2); };
    auto site = [&](int x, int y, int slot, int owner = 0) { c.site(x, y, slot, owner); };
    if (i == HarborWatch)
        m = Map::coast();
    m.mission = i + 1;
    m.crews[0] = b.faction;
    m.crews[1] = i == CinderPass || i == TheLight ? Veil : i == DeadAir ? Azure : Ember;
    m.count = i == CommonFrequency ? 3 : 2;
    if (m.count == 3)
        m.teams[2] = m.teams[1];
    for (int side = 0; side < m.count; ++side)
        m.bots[side] = 0;
    // Hour, minutes per day, weather, strength. Presentation only.
    constexpr Environment skies[count] = {{6, 90, 4, 1}, {10, 0, 0, 2},  {16, 0, 2, 1}, {18, 0, 5, 1},
                                          {22, 0, 4, 1}, {5, 120, 0, 2}, {2, 0, 3, 2}};
    m.environment = skies[i];

    switch (i) {
    case LowWater: {
        // Salt Bay. One main street runs from the landing beach, past the
        // pier and the empty houses, to the relay on the eastern rise.
        m.region = Orchard;
        m.landing = 1;
        m.home[0] = cell(9, 21);
        m.home[1] = cell(53, 35);
        for (int p = 0; p < Cells; ++p) {
            int x = cx(p), y = cy(p);
            int edge = 9 + (x / 5) % 2 + std::max(0, 4 - std::abs(x - 27) / 2) - std::max(0, x - 44) / 4;
            int west = 3 + (y / 3) % 2;
            if (y <= edge || (x <= west && y < 34))
                m.tile[p] = y == edge || x == west ? Sand : Water;
            if (y > 28 + (x / 3) % 2 && x > 3 && x < 46)
                m.tile[p] = Forest;
        }
        for (int x : {17, 24, 35, 43})
            c.grove(x, 27, 2);
        c.grove(46, 14, 3);
        c.grove(58, 14, 3);
        c.block(4, 18, 15, 26, Sand);
        c.block(8, 18, 15, 25, Grass);
        c.block(25, 9, 29, 13, Water);
        c.block(24, 14, 30, 14, Sand);
        for (int y = 10; y <= 14; ++y)
            c.lay(27, y, Road);
        road(8, 21, 59, 21);
        road(27, 15, 27, 21);
        road(53, 21, 53, 33);
        patch(9, 29, 2, Ore);
        patch(59, 30, 2, Ore);
        for (int n = 0; n < 7; ++n)
            site(19 + n % 4 * 5 - (n > 3), n < 4 ? 17 : 24, 685 + n);
        site(36, 17, 700);
        site(38, 24, 681);
        site(24, 17, 439);
        for (auto [x, y] : {std::pair{16, 20}, {16, 22}, {17, 21}})
            site(x, y, 200);
        site(15, 23, 203);
        site(36, 20, 201, 1);
        site(37, 22, 201, 1);
        site(44, 20, 95, 1);
        site(45, 22, 201, 1);
        site(46, 20, 201, 1);
        site(51, 18, 371, 1);
        break;
    }
    case Foothold:
        // Cedar valley. Cliffs protect the flanks. One road leads east.
        m.region = Cedar;
        m.landing = 1;
        m.home[0] = cell(12, 23);
        m.home[1] = cell(54, 21);
        for (int p = 0; p < Cells; ++p) {
            int x = cx(p), y = cy(p);
            if (y < 5 + (x / 4) % 3 || y > 38 - (x / 5) % 3 || x < 2 || x > 61)
                m.tile[p] = Rock;
            else if (y < 9 + (x / 3) % 2 || y > 34 - (x / 4) % 2)
                m.tile[p] = (x * 5 + y * 3) % 7 ? Forest : Grass;
        }
        patch(32, 12, 4, Rock);
        patch(33, 32, 4, Rock);
        c.grove(31, 16, 4);
        c.grove(32, 28, 4);
        c.grove(5, 32, 3);
        c.block(6, 18, 19, 29, Grass);
        road(12, 23, 59, 23);
        road(20, 15, 20, 23);
        patch(6, 16, 2, Ore);
        patch(7, 31, 2, Ore);
        patch(58, 30, 2, Ore);
        for (int n = 0; n < 5; ++n)
            site(15 + n * 3 - (n > 1), n % 2 ? 13 : 12, 685 + n);
        site(18, 16, 401);
        site(44, 16, 326, 1);
        site(46, 29, 324, 1);
        site(50, 13, 327, 1);
        site(53, 13, 327, 1);
        site(42, 20, 201, 1);
        site(42, 26, 201, 1);
        site(43, 24, 331, 1);
        break;
    case HarborWatch: {
        // A working quay with a dredged channel, a rocky headland at the
        // eastern mouth, and a two-lane inland route behind the ridge.
        for (int x = 26; x <= 37; x++) {
            int edge = x == 27 || x == 34 ? 6 : 9;
            for (int y = 4; y <= 13; y++)
                c.lay(x, y, y < edge ? Water : y == edge ? Sand : y <= 11 ? Road : Grass);
        }
        c.block(30, 10, 31, 31, Road);
        c.block(12, 30, 51, 31, Road);
        for (int x = 37; x <= 43; x++)
            for (int y = 8; y <= 14; y++)
                c.lay(x, y, y == 8 ? Sand : y > 11 && x < 41 ? Rock : y == 10 ? Road : Grass);
        c.block(41, 10, 42, 16, Road);
        c.block(46, 19, 48, 21, Grass);
        c.block(14, 20, 16, 22, Grass);
        site(10, 5, 309);
        site(4, 4, 160);
        site(5, 5, 160);
        site(15, 21, 301);
        for (auto [x, y] : {std::pair{23, 14}, {24, 15}, {23, 16}, {25, 15}})
            site(x, y, 200);
        site(22, 15, 203);
        site(25, 16, 100);
        site(47, 20, 324, 1);
        site(53, 5, 336, 1);
        site(40, 10, 338, 1);
        site(44, 10, 338, 1);
        site(43, 17, 327, 1);
        site(39, 16, 91, 1);
        site(40, 17, 201, 1);
        break;
    }
    case CinderPass:
        // Twin switchbacks flank a volcanic spine. The short cut is wide
        // enough for a column, but exposed to both hostile staging grounds.
        m.home[0] = cell(10, 20);
        m.home[1] = cell(53, 20);
        for (int p = 0; p < Cells; ++p) {
            int x = cx(p), y = cy(p);
            if (x < 3 || x > 60 || y <= 3 + x % 3 || y >= 39 - x % 3 || std::abs(x - 31) < 6 + (y % 4) / 2)
                m.tile[p] = Rock;
        }
        for (int x : {10, 23, 40, 53}) {
            c.grove(x, 9, 3);
            c.grove(x, 34, 3);
        }
        for (int y : {10, 33}) {
            road(17, 21, 25, y);
            road(25, y, 41, y);
            road(41, y, 49, 21);
            patch(40, y, 2, Sand);
        }
        road(4, 21, 58, 21);
        patch(6, 27, 2, Ore);
        patch(57, 27, 2, Ore);
        patch(20, 30, 2, Ore);
        patch(43, 14, 2, Ore);
        site(21, 21, 365);
        site(11, 14, 324);
        site(16, 16, 339);
        site(17, 23, 91);
        site(18, 22, 91);
        site(17, 20, 99);
        site(17, 19, 123);
        site(40, 10, 350, 1);
        site(40, 33, 350, 1);
        site(42, 19, 342, 1);
        site(42, 24, 345, 1);
        site(37, 10, 349, 1);
        site(37, 33, 349, 1);
        site(38, 20, 101, 1);
        site(38, 22, 247, 1);
        break;
    case DeadAir:
        // An old runway beside a diagonal inlet. The north trail through
        // the trees reaches the lab without crossing a gun.
        m.home[0] = cell(10, 28);
        m.home[1] = cell(52, 11);
        for (int p = 0; p < Cells; ++p) {
            int x = cx(p), y = cy(p);
            int edge = std::min(36, 54 - x / 2 + x % 3);
            if (y >= edge)
                m.tile[p] = y == edge ? Sand : Water;
            if (x + y < 17 || y < 2)
                m.tile[p] = Forest;
        }
        patch(35, 10, 5, Rock);
        patch(40, 10, 3, Rock);
        c.grove(26, 23, 4);
        c.grove(17, 11, 4);
        c.grove(20, 19, 3);
        road(11, 31, 23, 13);
        road(23, 13, 31, 13);
        road(29, 13, 31, 18);
        road(30, 18, 46, 18);
        road(46, 18, 52, 11);
        road(18, 29, 36, 29);
        road(36, 29, 41, 18);
        patch(6, 22, 2, Ore);
        patch(56, 18, 2, Ore);
        patch(23, 8, 2, Ore);
        site(27, 13, 371, 1);
        site(31, 18, 344);
        site(11, 21, 342);
        site(16, 21, 245);
        site(17, 22, 262);
        site(16, 23, 262);
        site(17, 24, 263);
        site(19, 28, 113);
        site(19, 29, 101);
        site(24, 11, 200, 1);
        site(28, 10, 200, 1);
        site(46, 21, 301, 1);
        site(55, 6, 318, 1);
        site(45, 16, 304, 1);
        site(45, 18, 100, 1);
        break;
    case CommonFrequency:
        // Two batteries overlook the ferry station. The long inlet splits
        // the ground war into a west road and an east road.
        m.home[0] = cell(31, 37);
        m.home[1] = cell(10, 7);
        m.home[2] = cell(53, 7);
        for (int p = 0; p < Cells; ++p) {
            int x = cx(p), y = cy(p);
            int edge = y <= 16 ? 10 + y / 5 : 13 - (y - 16) / 2;
            int d = std::min(std::abs(x - 31), std::abs(x - 32));
            if (y < 28 && d <= edge + 1)
                m.tile[p] = d <= edge ? Water : Sand;
            if (x <= 3 || x >= 60)
                m.tile[p] = Rock;
        }
        for (int x : {8, 55}) {
            patch(x, 22, 4, Rock);
            c.grove(x, 34, 4);
        }
        road(31, 37, 31, 30);
        road(14, 30, 49, 30);
        road(14, 30, 14, 8);
        road(49, 30, 49, 8);
        patch(24, 40, 2, Ore);
        patch(40, 36, 2, Ore);
        patch(6, 15, 2, Ore);
        patch(57, 15, 2, Ore);
        site(31, 30, 364);
        site(21, 33, 301);
        site(40, 31, 318);
        site(31, 26, 309);
        site(27, 31, 304);
        site(19, 30, 90);
        site(20, 30, 91);
        site(21, 30, 123);
        site(42, 29, 151);
        site(41, 29, 168);
        site(37, 25, 155);
        site(14, 13, 335, 1);
        site(49, 13, 358, 2);
        site(10, 17, 324, 1);
        site(13, 16, 338, 1);
        site(16, 15, 334, 1);
        site(12, 12, 338, 1);
        site(15, 16, 91, 1);
        site(17, 10, 327, 1);
        site(18, 12, 327, 1);
        site(53, 17, 342, 2);
        site(50, 16, 349, 2);
        site(47, 15, 352, 2);
        site(51, 12, 349, 2);
        site(48, 16, 101, 2);
        site(46, 10, 345, 2);
        site(45, 12, 345, 2);
        site(42, 10, 354, 2);
        break;
    case TheLight:
        // Gannet Point. A wide channel, a southern causeway, and the light
        // on its own rock at the head of the eastern shore.
        m.home[0] = cell(10, 27);
        m.home[1] = cell(54, 32);
        for (int p = 0; p < Cells; ++p) {
            int x = cx(p), y = cy(p);
            int west = 20 + (y / 3) % 3 - std::max(0, 10 - y) / 2;
            int east = 41 - (y / 4) % 2 + std::max(0, 7 - y);
            int south = 33 + (x / 4) % 2;
            if (x > west && x < east && y < south)
                m.tile[p] = Water;
            else if (x >= west && x <= east && y <= south)
                m.tile[p] = Sand;
            // A reef closes the cove under the light. Ships cannot get behind it.
            if (y < 4 || (x > 57 && y < 14))
                m.tile[p] = y == 4 || y == 5 ? Rock : Water;
            if (x < 2 || y > 41)
                m.tile[p] = Rock;
        }
        patch(56, 10, 1, Rock);
        // The machine's core stands on an islet behind the reef. Losing the
        // mainland base does not switch off the light.
        c.block(59, 8, 61, 10, Sand);
        site(60, 9, 341, 1);
        for (int x : {5, 15})
            c.grove(x, 9, 4);
        c.grove(16, 38, 3);
        c.grove(47, 38, 2);
        patch(60, 20, 2, Rock);
        patch(44, 26, 1, Rock);
        road(10, 27, 18, 36);
        road(18, 36, 48, 36);
        road(48, 36, 48, 12);
        road(48, 18, 54, 18);
        patch(5, 21, 2, Ore);
        patch(5, 34, 2, Ore);
        patch(60, 28, 2, Ore);
        patch(14, 16, 2, Ore);
        site(11, 19, 301);
        site(24, 17, 309);
        site(18, 29, 318);
        site(6, 17, 304);
        site(9, 16, 304);
        site(17, 34, 90);
        site(18, 34, 91);
        site(19, 35, 91);
        site(17, 36, 123);
        site(16, 34, 101);
        site(14, 33, 203);
        site(24, 20, 155);
        site(25, 22, 155);
        site(24, 24, 152);
        site(53, 15, 371, 1);
        site(43, 33, 373, 1);
        site(44, 17, 373, 1);
        site(56, 24, 373, 1);
        site(41, 35, 349, 1);
        site(43, 21, 352, 1);
        site(52, 21, 349, 1);
        site(50, 12, 352, 1);
        site(56, 15, 355, 1);
        site(51, 27, 342, 1);
        site(36, 12, 354, 1);
        site(46, 30, 101, 1);
        site(46, 33, 101, 1);
        site(47, 20, 111, 1);
        site(48, 15, 113, 1);
        site(49, 24, 101, 1);
        site(46, 24, 101, 1);
        break;
    }
    for (int p = 0; p < Cells; ++p)
        m.amount[p] = m.tile[p] == Ore ? 3600 : 0;
    return m;
}
inline int Campaign::recognize(const Map &m) {
    return m.mission > count ? -1 : m.mission - 1;
}
