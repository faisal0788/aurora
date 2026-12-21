// Terrain and units are part of the original TIDE map. Save restoration
// therefore uses the same spawn order, footprints and ore as a fresh launch.
inline Map Campaign::map(int i) {
    if (i == watch)
        return Harbor::map();

    Map m;
    const auto &b = brief(i);
    m.crews[0] = b.faction;
    m.crews[1] = i == kiln ? Veil : i == echo ? Azure : Ember;
    m.count = i == dawn ? 3 : 2;
    if (i == dawn)
        m.teams[2] = m.teams[1];
    for (int side = 0; side < m.count; ++side)
        m.bots[side] = 0;

    auto site = [&](int x, int y, int slot, int owner = 0) { m.placements[cell(x, y)] = {slot, owner}; };
    auto patch = [&](int x, int y, int r, Tile tile) {
        int at = cell(x, y);
        for (int p = 0; p < Cells; ++p)
            if (dist2(p, at) <= r * r)
                m.tile[p] = tile;
    };
    auto road = [&](int x, int y, int x2, int y2) {
        int d = std::max(std::abs(x2 - x), std::abs(y2 - y));
        for (int j = 0; j <= d; ++j)
            patch(x + (x2 - x) * j / d, y + (y2 - y) * j / d, 1, Road);
    };
    if (i == tutorial) {
        // Salt Bay. A crescent beach above the landing, a wooded saddle
        // below it, and an unbroken supply road straight to the transmitter.
        m.landing = 1;
        m.home[0] = cell(11, 19);
        m.home[1] = cell(52, 20);
        for (int p = 0; p < Cells; ++p) {
            int x = cx(p), y = cy(p);
            int edge = 5 + std::max(0, 9 - std::abs(x - 31) / 2) + (x / 4) % 2;
            if (y <= edge + 1)
                m.tile[p] = y < edge ? Water : Sand;
        }
        for (int x : {4, 10, 23, 39, 53, 58})
            patch(x, 36 - x % 4, x % 3 + 3, Forest);
        patch(31, 33, 5, Rock);
        patch(20, 15, 2, Rock);
        patch(44, 17, 2, Forest);
        road(2, 22, 61, 22);
        road(13, 3, 13, 22);
        road(31, 16, 31, 28);
        patch(6, 14, 2, Ore);
        patch(56, 14, 2, Ore);
        patch(19, 29, 2, Ore);
        site(31, 22, 371, 1);
        site(36, 21, 201, 1);
        site(36, 23, 201, 1);
        site(32, 18, 333, 1);
    } else if (i == kiln) {
        // Twin switchbacks flank a volcanic spine. The short cut is wide
        // enough for a column, but exposed to both hostile staging grounds.
        m.home[0] = cell(10, 20);
        m.home[1] = cell(53, 20);
        for (int p = 0; p < Cells; ++p) {
            int x = cx(p), y = cy(p);
            if (x < 3 || x > 60 || y <= 3 + x % 3 || y >= 39 - x % 3)
                m.tile[p] = Rock;
            if (std::abs(x - 31) < 6 + (y % 4) / 2)
                m.tile[p] = Rock;
        }
        for (int x : {10, 23, 40, 53}) {
            patch(x, 8, 3, Forest);
            patch(x, 34, 3, Forest);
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
    } else if (i == echo) {
        // The old runway lies across a diagonal inlet. The north trail
        // shelters the Artificer from the first attack on the Academy.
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
        patch(26, 23, 4, Forest);
        patch(17, 11, 4, Forest);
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
        site(17, 23, 245);
        site(19, 28, 113);
        site(19, 29, 101);
        site(46, 21, 301, 1);
        site(55, 6, 318, 1);
        site(45, 16, 304, 1);
        site(45, 18, 100, 1);
    } else {
        // Daybreak Delta. Two separate fire-control sites overlook the
        // station. The long inlet splits ground traffic into two fronts.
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
            patch(x, 34, 4, Forest);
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
    }
    for (int p = 0; p < Cells; ++p)
        m.amount[p] = m.tile[p] == Ore ? 3600 : 0;
    return m;
}
