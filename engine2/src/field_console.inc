// The map stays north-up. Pointer handling and rendering share one transform.
struct ChartArea {
    float left, top, step;
};
ChartArea chartArea() const {
    float s = std::min({(w - 120) / Width, (h - 196) / Height, 17.f});
    return {(w - Width * s) / 2, (h - Height * s) / 2, s};
}
int mapCell() const {
    auto a = chartArea();
    return cell(int(floorf((x - a.left) / a.step)), int(floorf((y - a.top) / a.step)));
}
void clickMap(int button) {
    int c = mapCell();
    if (valid(c) && button == SDL_BUTTON_LEFT) {
        visitPing(c);
        followUnit = 0;
        mapOpen = false;
    } else if (valid(c) && button == SDL_BUTTON_RIGHT && !watching()) {
        auto ids = fieldUnits();
        int rallies = 0;
        for (int id : selection())
            if (auto e = g.find(id); e && e->building())
                rallies += send({Rally, id, c});
        if (!ids.empty())
            issueFormation(g.formation(me(), ids, c, Move, SDL_GetModState() & KMOD_SHIFT, shape), c);
        else if (rallies)
            note("Rally point set");
        else
            note("Select units or factories before opening the map");
    } else
        mapOpen = false;
}
// Share the fog-filtered tile snapshot. Buildings, mobile contacts and
// live wrecks outside the viewer's intel must never become chart inputs.
std::vector<board::Tile> fieldTiles(bool reveal, bool relief) const {
    std::vector<board::Tile> tiles(Cells);
    const auto &sight = g.players[me()].sight;
    for (int c = 0; c < Cells; ++c) {
        int seen = reveal ? 2 : sight[c];
        if (!seen)
            continue;
        float feature = seen != 2 ? 0.f : g.wrecks[c] || g.bridges[c] < 0 ? 2.f
                                               : g.bridges[c] > 0 ? 1.f : 0.f;
        tiles[c] = {float(g.map.tile[c]), float(seen), relief ? float(g.elevation(c)) : 0.f,
                    board::feature(g.map.region, feature)};
    }
    return tiles;
}
void strategicMap() {
    buttons.clear();
    ui.rect(0, 0, w, h, Color(Shade, .76f));
    const auto area = chartArea();
    const float l = area.left, t = area.top, s = area.step;
    float width = Width * s, height = Height * s;
    commandPanel(l - 22, t - 75, width + 44, height + 149);
    text("Tactical map", l, t - 59, 25, Light, true);
    text(g.map.advanced ? "ADVANCED WARFARE" : "CLASSIC", l + 198, t - 49, 12, Teal, true);
    btn(l + width - 115, t - 60, 115, 37, "Close", OpenMap);
    int hover = mapCell();
    auto &viewer = g.players[me()];
    auto pos = [&](Point p) { return Point{l + s * p.x, t + s * p.y}; };
    static_assert(board::rows == Height && board::columns == Width);
    bool modern = false;
    if (chartRenderer.ready()) {
        auto tiles = fieldTiles(scene.reveal, true);
        std::vector<board::Contact> marks;
        marks.reserve(g.units.size());
        for (auto &[id, u] : g.units) {
            if (u.carrier || (!scene.reveal && !g.radarVisible(me(), u)))
                continue;
            auto p = scene.at(u);
            auto color = contactColor(u.side);
            float relation = u.side == me() ? 0.f : g.allied(me(),u.side) ? 1.f : 2.f;
            marks.push_back({p.x,p.y,u.building() ? .50f : .34f,relation,color.r,color.g,color.b,
                             selection().count(id) ? 1.f : 0.f});
        }
        modern = chartRenderer.draw(ui, chartRenderer.tactical, ux, tiles, marks, l, t, width, height);
    }
    if (!modern) {
        for (int c = 0; c < Cells; c++) {
            int seen = scene.reveal ? 2 : viewer.sight[c];
            Color color = seen ? Color(radarColors[g.map.tile[c]]).lit(seen == 1 ? .49f : .86f) : Color(0x07101e);
            if (seen == 2 && g.bridges[c] > 0)
                color = 0xe2b469;
            if (seen == 2 && g.wrecks[c])
                color = 0xa46f50;
            auto p = pos(center(c));
            ui.rect(p.x - s * .5f, p.y - s * .5f, s + .15f, s + .15f, color);
        }
    }
    for (int i = 0; i <= Width; i += 8)
        ui.rect(l + i * s, t, 1, height, Color(Light, .11f));
    for (int i = 0; i <= Height; i += 8)
        ui.rect(l, t + i * s, width, 1, Color(Light, .11f));
    for (auto &[id, u] : g.units) {
        if (u.carrier || (!scene.reveal && !g.radarVisible(me(), u)))
            continue;
        auto p = pos(scene.at(u));
        if (selection().count(id)) {
            if (!modern)
                ui.circle(p.x, p.y, s * .67f, Light);
            auto goal = u.building() ? u.rally : u.moveTo;
            if (valid(goal)) {
                auto q = pos(center(goal));
                ui.line(p.x, p.y, q.x, q.y, 1.55f, Teal);
                ui.circle(q.x, q.y, 3, Teal);
            }
        }
        if (!modern)
            contact(p.x, p.y, u.building() ? s * .5f : s * .34f, u.side);
    }
    for (auto &e : logbook.feed)
        if (valid(e.at)) {
            auto p = pos(center(e.at));
            ui.outline(p.x - s, p.y - s, s * 2, s * 2, e.priority >= 2 ? Red : Gold, 2);
        }
    Point last;
    for (int i = 0; i <= 4; i++) {
        auto p =
            pos(scene.cam.ground((i == 1 || i == 2) ? w - scene.cam.side : 0, (i == 2 || i == 3) ? h : 0));
        p.x = std::clamp(p.x, l, l + width);
        p.y = std::clamp(p.y, t, t + height);
        if (i)
            ui.line(last.x, last.y, p.x, p.y, 1.5f, Light);
        last = p;
    }
    ui.outline(l, t, width, height, Edge);
    string label = "Move the pointer to inspect terrain";
    if (valid(hover)) {
        auto p = pos(center(hover));
        ui.outline(p.x - s / 2, p.y - s / 2, s, s, Gold, 2);
        label = "Unexplored";
        if (scene.reveal || viewer.sight[hover]) {
            label = terrainName(g.map.tile[hover]);
            if (g.map.advanced) {
                label += "    /    Cover " + to_string(g.cover(hover, scene.reveal ? -1 : me())) +
                         "%    /    Height " + to_string(g.elevation(hover));
                if (scene.reveal || viewer.sight[hover] == 2) {
                    if (g.bridges[hover])
                        label += g.bridges[hover] < 0
                                     ? "    /    Broken bridge"
                                     : "    /    Bridge " + to_string(g.bridges[hover]) + " HP";
                    if (g.wrecks[hover])
                        label += "    /    Blocked";
                }
            }
        }
    }
    text(label, l, t + height + 11, 14, Light, true);
    text(watching() ? "Click to move the camera"
                    : "Click to visit    /    Right-click to move or set rally    /    Shift adds a waypoint",
         l, t + height + 36, 14, Dim);
}
float commandTop() const {
    return std::max(86.f, h * .5f - 180);
}
bool orderPanelHit() const {
    return over(18, commandTop(), 456, g.map.advanced ? 362 : 172);
}
void fieldPanel() {
    auto &side = g.players[me()];
    float t = commandTop(), a = 34;
    commandPanel(18, t, 456, g.map.advanced ? 362 : 172);
    text(g.map.advanced ? "Field orders" : "Production", a, t + 13, 21, Light, true);
    btn(423, t + 9, 38, 31, "×", OpenOrders);
    float y = t + 50;
    if (g.map.advanced) {
        text("FORMATION", a, y, 12, Teal, true);
        text("Right-drag to set facing", a + 420, y, 13, Dim, false, 2);
        for (int i = 0; i < 5; i++)
            btn(a + i * 85, y + 21, 82, 31, patterns[i], SelectShape, i, shape == i);
        int stance = -1;
        for (int id : selection())
            if (auto e = g.find(id); e && !e->building()) {
                if (stance == -1)
                    stance = e->stance;
                else if (e->stance != stance)
                    stance = -2;
            }
        for (int i = 0; i < 3; i++)
            btn(a + i * 142, y + 60, 138, 31, policies[i], SetPolicy, i, stance == i);
        for (int i = 0; i < 8; i++)
            btn(a + (i % 4) * 106, y + 101 + (i / 4) * 36, 103, 32, tasks[i], AssignTask, GuardArea + i);
        y += 190;
    }
    auto e = g.find(queueOwner());
    auto single = selection().size() == 1 ? g.find(*selection().begin()) : nullptr;
    if (!e && g.map.advanced && single && !single->building() && single->stats().damage) {
        text("VETERAN ABILITY", a, y, 13, Teal, true);
        text(abilityState(*single), a + 420, y, 13, Gold, true, 2);
        text("Clears suppression and slows. Grants a 2 s shield.", a, y + 26, 14, Light);
        text("Faster movement and fire for 4–6 s. Cooldown 35 s.", a, y + 55, 14, Light);
    } else if (!e) {
        text("PRODUCTION QUEUE", a, y, 12, Dim, true);
        text("Select a factory and add units to manage its queue.", a, y + 27, 14, Light);
        text("Shift trains five. Ctrl spreads orders across factories.", a, y + 62, 13, Dim);
    } else {
        text(string(e->stats().name) + "   /   " + to_string(e->queue.size()) + " of 6", a, y, 14, Teal,
             true);
        text("Select a waiting unit to move it up", a + 420, y, 12, Dim, false, 2);
        for (int i = 0; i < 6; ++i) {
            float left = a + 71 * i;
            ui.rect(left, y + 24, 66, 42, Shade);
            if (i >= int(e->queue.size())) {
                text("–", left + 33, y + 36, 13, Dim, false, 1);
                continue;
            }
            auto &d = side.item(e->queue[i]);
            if (i > 1)
                buttons.push_back({left, y + 24, 66, 42, QueueMove, i});
            if (i > 1 && over(left, y + 24, 66, 42))
                ui.rect(left, y + 24, 66, 42, Edge);
            ui.text(d.name, left + 33, y + 35, 13, i == 0 ? Gold : i == 1 ? Teal : Light, true, 1, 62);
            ui.rect(left, y + 64, 66, 2, i == 0 ? Gold : i == 1 ? Teal : Edge);
        }
        text(e->pause ? "Paused" : "Active", a, y + 75, 12, Gold, true);
        text("Next", a + 71, y + 75, 12, Teal, true);
        text("Right-click terrain for a rally point", a + 420, y + 75, 13, Dim, false, 2);
    }
}
void fieldPreview() {
    if (ordersOpen || mapOpen || standings)
        return;
    auto &p = g.players[me()];
    if (facingDrag) {
        Destination d;
        for (auto &o : faceOrders())
            d.add(o.at);
        footprint(d, Teal);
        if (faceAngle() >= 0) {
            auto start = scene.cam.screen(center(faceStart));
            float a = atan2f(y - start.y, x - start.x);
            ui.line(start.x, start.y, x, y, 2.8f, Teal);
            for (int sign : {-1, 1})
                ui.line(x, y, x - 14 * cosf(a + sign * .52f), y - 14 * sinf(a + sign * .52f), 3, Teal);
        }
    } else if (wallDrag && scene.ghost >= 0) {
        auto &d = p.item(scene.ghost);
        Destination good, bad;
        int cost = 0;
        bool blocked = false;
        for (int c : lineCells(lineStart, pointerCell(), d.radius)) {
            cost += d.cost;
            blocked |= !g.canBuild(me(), scene.ghost, c) || (!g.map.landing && cost > p.money);
            (blocked ? bad : good).add(c);
        }
        footprint(good, Teal);
        footprint(bad, Red);
        float tx = std::clamp(x, 122.f, w - sidebar - 122), ty = std::max(72.f, y - 44);
        ui.rect(tx - 117, ty - 6, 234, 31, Color(Shade, .95f));
        text(to_string(good.cells.size()) + " sites    /    " + to_string(good.cells.size() * d.cost) +
                 " credits",
             tx, ty, 14, Gold, true, 1);
    } else if (!linePlan.cells.empty()) {
        Destination plan;
        for (int c : linePlan.cells)
            plan.add(c);
        footprint(plan, Gold);
    } else if (valid(scene.target) && mode < 0 && scene.ghost < 0 && selection().size() == 1) {
        auto e = g.find(*selection().begin());
        if (e && e->building() && e->ready() &&
            std::find(std::begin(producers), std::end(producers), e->kind) != std::end(producers) &&
            !scene.hover && y > 115 && !(x < 492 && y > h - 178))
            routeLine(scene.at(*e), center(scene.target), Color(Teal, .77f));
    }
}
void observerBar(bool live) {
    float left = w * .5f - 352;
    ui.rect(left - 14, 14, 732, 56, Color(Shade, .94));
    text(live ? "LIVE" : "REPLAY", left, 31, 17, Teal, true);
    btn(left + 85, 24, 108, 35, "Player " + to_string(me() + 1), ObserverSeat, (me() + 1) % g.map.count);
    btn(left + 200, 24, 128, 35, showAll ? "All vision" : "Team vision", ObserverFog, 0, showAll);
    btn(left + 335, 24, 129, 35, followUnit ? "Stop follow" : "Follow unit", TrackCamera, 0, followUnit);
    if (live) {
        btn(left + 471, 24, 113, 35, "Map", OpenMap);
        btn(left + 591, 24, 113, 35, "Leave", QuitMatch);
        ui.rect(w * .5f - 100, 76, 200, 32, Color(Shade, .84f));
        text(timeLabel(g.tick) + "    /    " + to_string(link->spectators) + " watching", w * .5f, 83, 15,
             Light, true, 1);
    } else {
        btn(left + 471, 24, 113, 35, "Mark    B", MarkReplay);
        btn(left + 591, 24, 113, 35, "Next mark", SeekMark, 1);
    }
}
void fieldBar() {
    btn(486, 24, 123, 34, string("Map   ") + SDL_GetKeyName(keymap[8]), OpenMap);
    btn(615, 24, 129, 34, string("Orders   ") + SDL_GetKeyName(keymap[9]), OpenOrders, 0, ordersOpen);
    if (!link && !watching() && w - sidebar > 1140) {
        static constexpr const char *rate[] = {"0.6x", "1x", "1.5x", "2x"};
        btn(750, 24, 98, 34, held ? "Resume   Z" : "Hold   Z", HoldGame, 0, held);
        btn(854, 24, 62, 34, rate[tempo], GameSpeed, 0, tempo != 1);
    }
    if (held) {
        const float mid = (w - sidebar) / 2;
        ui.outline(0, 0, w - sidebar, h, Color(Sky, .55f), 4);
        ramp(mid - 260, h - 120, 260, 58, Color(0x04101f, 0), Color(0x04101f, .88f), true);
        ramp(mid, h - 120, 260, 58, Color(0x04101f, .88f), Color(0x04101f, 0), true);
        text("TIME IS HELD", mid, h - 114, 18, Sky, true, 1);
        text("Give your orders, then press Z", mid, h - 89, 15, Light, false, 1);
    }
    if (!linePlan.cells.empty())
        btn(486, 67, 258, 33, "Cancel line   /   " + to_string(linePlan.cells.size()) + " left", CancelLine);
    else if (g.map.advanced && !selection().empty() && !standings) {
        string info = string(patterns[shape]) + "   /   Right-drag to face";
        if (auto u = g.find(*selection().begin()); u && selection().size() == 1) {
            if (u->kind == Depot)
                info = u->dock ? "Unloading crystals" : "Dock clear";
            else if (u->building())
                info = u->stats().radius ? "Garrison   /   " + to_string(g.passengers(u->id)) + " inside"
                                         : "Defense emplacement";
            else {
                info = policies[u->stance];
                if (u->ammoCapacity())
                    info += "   /   Ammo " + to_string(u->ammo) + " of " + to_string(u->ammoCapacity());
                else if (u->suppression)
                    info += "   /   Suppressed";
                else if (isTask(u->duty))
                    info += "   /   " + string(tasks[u->duty - GuardArea]);
            }
        }
        ui.rect(486, 67, 258, 31, Color(Shade, .92f));
        ui.text(info, 615, 74, 13, Teal, true, 1, 244);
    }
    if (ordersOpen) {
        // Do not let an obscured mission / unit button consume a panel click.
        if (orderPanelHit())
            buttons.erase(
                std::remove_if(buttons.begin(), buttons.end(), [&](auto &b) { return b.contains(x, y); }),
                buttons.end());
        fieldPanel();
    }
}
