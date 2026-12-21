// Plan once on the issuing client. Only concrete orders go into the server
// frame and replay. Both the Shift preview and the click use this function.
std::vector<Order> World::formation(int side, const std::vector<int> &ids, int goal, int verb, bool append,
                                    int shape, int facing) const {
    std::vector<Order> orders;
    if (winner != -1 || eliminated(side) || !valid(goal) || (verb != Move && verb != Sweep))
        return orders;
    if (shape < AutoFormation || shape > DefensiveFormation || facing < -1 || facing > 7 ||
        (!map.advanced && (shape != AutoFormation || facing >= 0)))
        return orders;
    auto layer = [](int kind) { return kind == Jet ? Jet : kind == Boat ? Boat : Tank; };
    std::map<int, int> starts;
    for (int id : ids) {
        auto e = find(id);
        if (!e || e->side != side || !e->ready() || e->building() || e->disabled ||
            (map.advanced && e->ammoCapacity() && !e->ammo) ||
            (append && e->waypoints.size() >= WaypointLimit))
            continue;
        int start = e->pos();
        if (append && valid(e->moveTo))
            start = e->waypoints.empty() ? e->moveTo : e->waypoints.back().at;
        starts.emplace(id, start);
    }
    if (starts.empty())
        return orders;
    // Only the simulation may consult the live wall grid. Reconstruct the
    // obstacles the commander knows, including the complete footprint of
    // each visible site. Remembered terrain does not reveal new buildings.
    std::array<bool, Cells> blocked{};
    for (auto &[c, item] : map.placements)
        if (players[side].sight[c] && fieldRole(item.slot) < 0)
            blocked[c] = true;
    for (auto &[id, e] : units)
        if (e.building() && visible(side, e))
            disk(e.pos(), e.stats().radius, [&](int c) { blocked[c] = true; }, true);
    if (map.advanced)
        for (int c = 0; c < Cells; ++c)
            if (players[side].sight[c] == 2 && wrecks[c])
                blocked[c] = true;
    auto clear = [&](int kind, int c) {
        if (map.advanced && bridges[c] && kind != Jet) {
            // Trust the original deck until the commander can see the break.
            bool broken = players[side].sight[c] == 2 && bridges[c] < 0;
            return !blocked[c] && (broken == (kind == Boat));
        }
        return kind == Jet || (!blocked[c] && (kind == Boat ? map.tile[c] == Water : dry(map.tile[c])));
    };
    // Keep surface and air traffic independent. Don't reveal unseen units
    // by cutting holes in the preview or reserve enemy destinations.
    bool convoy = std::any_of(starts.begin(), starts.end(),
                              [&](const auto &item) { return find(item.first)->kind == Boat; });
    for (int kind : {Tank, Boat, Jet}) {
        std::vector<int> group;
        for (auto &entry : starts)
            if (layer(find(entry.first)->kind) == kind)
                group.push_back(entry.first);
        if (group.empty())
            continue;
        std::array<bool, Cells> reserved{};
        for (auto &[id, e] : units) {
            if (e.carrier || starts.count(id) || !visible(side, e))
                continue;
            if (layer(e.kind) == kind || (kind == Tank && e.kind == Jet && !e.air))
                reserved[e.pos()] = true;
            if (layer(e.kind) == kind && allied(e.side, side) && valid(e.moveTo)) {
                reserved[e.moveTo] = true;
                for (auto &o : e.waypoints)
                    reserved[o.at] = true;
            }
        }

        // Use exactly the same four-neighbour network as travel. A blocked
        // click may slide to a nearby edge, but a legal goal on another
        // island must never turn into a successful order on this bank.
        Dist depth;
        std::array<bool, Cells> visited{};
        std::array<int, Cells> q;
        for (int id : group) {
            int start = starts.at(id);
            if (visited[start] || !clear(kind, start))
                continue;
            depth.fill(-1);
            int last = 1;
            q[0] = start;
            depth[start] = 0;
            visited[start] = true;
            for (int i = 0; i < last; ++i)
                disk(q[i], 1, [&](int n) {
                    if (!visited[n] && clear(kind, n)) {
                        visited[n] = true;
                        depth[n] = depth[q[i]] + 1;
                        q[last++] = n;
                    }
                });
            if (clear(kind, goal) && depth[goal] < 0)
                continue;
            std::vector<std::pair<int, int>> members;
            std::vector<int> slots;
            for (int other : group)
                if (depth[starts.at(other)] >= 0)
                    members.emplace_back(other, starts.at(other));
            int span = 1;
            while (span * span < int(members.size()))
                ++span;
            // Encode a pace into each concrete leg, including queued ones.
            // A player can still sprint by giving a single-unit order.
            int pace = 0;
            if (map.beta && kind != Jet && members.size() > 1) {
                int slow = 96, fast = 0;
                for (auto [member, at] : members) {
                    int speed = find(member)->stats().speed;
                    slow = std::min(slow, speed);
                    fast = std::max(fast, speed);
                }
                if (fast > slow && slow >= 8)
                    pace = slow * PaceUnit;
            }
            // When a mixed group clicks just across the shoreline, allow
            // the other layer's ranks to extend back from the waterline.
            // A distant inland click must still decline the naval order.
            bool spread = kind == Boat || (kind == Tank && convoy);
            if (spread && !clear(kind, goal) && std::none_of(q.begin(), q.begin() + last, [&](int c) {
                    return dist2(goal, c) <= sq(span + 3);
                }))
                continue;
            int radius = (kind == Boat ? 3 : spread ? 2 : 1) * span + 3;
            int direction = facing;
            if (map.advanced && shape != AutoFormation) {
                // Form ranks in selection space, avoiding collisions and unreachable
                // cells. A long line folds into successive ranks at twelve abreast.
                if (direction < 0) {
                    int dx = 0, dy = 0;
                    for (auto &p : members) {
                        dx += cx(goal) - cx(p.second);
                        dy += cy(goal) - cy(p.second);
                    }
                    direction = facing8(dx, dy);
                    if (direction < 0)
                        direction = cx(map.home[side]) < Width / 2 ? 0 : 4;
                }
                int foreX = headingX[direction], foreY = headingY[direction];
                int count = int(members.size());
                int space = kind == Boat || (count > 12 && shape != LineFormation) ? 2 : 1;
                // Leave a lane between columns in large formations so inner
                // members can reach the center even after the perimeter fills.
                for (int n = 0; n < count; ++n) {
                    int across = 0, back = 0;
                    int index = n % 12;
                    int offset = (index + 1) / 2 * (index % 2 ? 1 : -1);
                    if (shape == ColumnFormation) {
                        back = index;
                        across = (n / 12 + 1) / 2 * ((n / 12) % 2 ? 1 : -1);
                    } else if (shape == WedgeFormation) {
                        across = offset;
                        back = abs(across) + n / 12 * 2;
                    } else if (shape == DefensiveFormation) {
                        // Circular perimeter, each vehicle facing outward.
                        int r = 1, i = n;
                        while (i >= r * 8) {
                            i -= r * 8;
                            ++r;
                        }
                        static constexpr int arc[]{0, 4, 2, 6, 1, 5, 3, 7};
                        int d = arc[i % 8];
                        int j = i / 8;
                        across = headingY[d] * r + (headingY[(d + 1) % 8] - headingY[d]) * j;
                        back = -headingX[d] * r - (headingX[(d + 1) % 8] - headingX[d]) * j;
                    } else {
                        across = offset;
                        back = n / 12 * 2;
                    }
                    int x = cx(goal) + space * (-foreY * across - foreX * back);
                    int y = cy(goal) + space * (foreX * across - foreY * back);
                    int reach = sq(std::max(radius, 15 * space));
                    int exact = cell(x, y);
                    if (valid(exact) && depth[exact] >= 0 && !reserved[exact] &&
                        dist2(goal, exact) <= reach) {
                        slots.push_back(exact);
                        reserved[exact] = true;
                        continue;
                    }
                    int score = std::numeric_limits<int>::max(), best = -1;
                    for (int j = 0; j < last; ++j) {
                        int c = q[j];
                        if (reserved[c] || dist2(goal, c) > reach)
                            continue;
                        int cost = sq(cx(c) - x) + sq(cy(c) - y);
                        if (cost < score) {
                            score = cost;
                            best = c;
                        }
                    }
                    if (!valid(best))
                        break;
                    reserved[best] = true;
                    slots.push_back(best);
                }
            } else {
                for (int i = 0; i < last; ++i) {
                    int c = q[i];
                    if (!reserved[c] && dist2(goal, c) <= sq(radius))
                        slots.push_back(c);
                }
                // Leave an aisle between each pair of ranks and along obstacles.
                // Prefer not to send the outer ranks farther into a hostile
                // starting area than the click. Spawn points are public map data.
                Dist rank{};
                for (int c : slots) {
                    bool aisle =
                        kind != Boat && ((cx(c) - cx(goal) + 1) % 3 == 0 || (cy(c) - cy(goal) + 1) % 3 == 0);
                    // Leave single-file jetties and mountain gaps open for
                    // through traffic unless the player picked one explicitly.
                    int exits = -1;
                    disk(c, 1, [&](int n) { exits += clear(kind, n); });
                    aisle |= exits < 4;
                    bool exposed = false;
                    for (int team = 0; team < map.count; ++team)
                        if (!allied(side, team) && !eliminated(team)) {
                            int base = map.home[team];
                            exposed |= dist2(c, base) < std::min(dist2(goal, base), sq(12));
                        }
                    rank[c] = dist2(goal, c) + (aisle && c != goal ? 2 * span * span : 0);
                    if (exposed)
                        rank[c] += (spread ? 10 : 2) * span * span;
                    if (exits < 3 && c != goal)
                        rank[c] += (spread ? 16 : 4) * span * span;
                }
                auto nearest = [&](int a, int b) { return rank[a] == rank[b] ? a < b : rank[a] < rank[b]; };
                if (spread) {
                    // Reserve a ring of open water around each hull, including
                    // visible traffic and the previous group's assigned berths.
                    // A cramped inlet falls back to the nearest empty cells.
                    std::array<bool, Cells> wake{};
                    auto space = [&](int c) { disk(c, 1, [&](int n) { wake[n] = true; }, true); };
                    for (int c = 0; c < Cells; ++c)
                        if (reserved[c])
                            space(c);
                    std::sort(slots.begin(), slots.end(), nearest);
                    std::vector<int> berths, tight;
                    for (int c : slots) {
                        if (wake[c])
                            tight.push_back(c);
                        else {
                            berths.push_back(c);
                            space(c);
                            if (berths.size() == members.size())
                                break;
                        }
                    }
                    for (int c : tight)
                        if (berths.size() < members.size())
                            berths.push_back(c);
                    slots.swap(berths);
                    // Give the quay itself to transports ahead of escorts.
                    for (auto it = members.begin(); it != members.end() && !slots.empty();) {
                        if (kind != Boat || find(it->first)->stats().ability != Freight) {
                            ++it;
                            continue;
                        }
                        orders.push_back({verb, it->first, slots.front(), pace + (facing + 1) * 2 + int(append)});
                        slots.erase(slots.begin());
                        it = members.erase(it);
                    }
                } else if (slots.size() > members.size()) {
                    std::nth_element(slots.begin(), slots.begin() + members.size(), slots.end(), nearest);
                    slots.resize(members.size());
                }
            }
            // Send the front ranks to the back of the footprint first. An
            // early arrival at the entrance would seal a narrow pass.
            std::sort(slots.begin(), slots.end(),
                      [&](int a, int b) { return depth[a] == depth[b] ? a < b : depth[a] > depth[b]; });
            // Fit the translated footprint. A straight eastbound advance
            // should not send the front-left squad through the right flank.
            int offsetX = 0, offsetY = 0;
            if (map.beta && kind != Jet && !slots.empty() && slots.size() == members.size()) {
                for (size_t j = 0; j < slots.size(); ++j) {
                    offsetX += cx(slots[j]) - cx(members[j].second);
                    offsetY += cy(slots[j]) - cy(members[j].second);
                }
                offsetX /= int(slots.size());
                offsetY /= int(slots.size());
            }
            for (int c : slots) {
                auto cost = [&](int from) {
                    return sq(cx(from) + offsetX - cx(c)) + sq(cy(from) + offsetY - cy(c));
                };
                auto best = std::min_element(members.begin(), members.end(), [&](auto a, auto b) {
                    return cost(a.second) < cost(b.second);
                });
                int face = direction;
                if (shape == DefensiveFormation && c != goal)
                    face = facing8(cx(c) - cx(goal), cy(c) - cy(goal));
                orders.push_back({verb, best->first, c, pace + (face + 1) * 2 + int(append)});
                members.erase(best);
            }
        }
    }
    return orders;
}
