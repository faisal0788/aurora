// Shared visual vocabulary for the radar, team roster and field labels.
// Shape is relational even when two players use similar paint.
Color contactColor(int side) const {
    if (!scene.contrast)
        return MarkColors[side];
    return side == me() ? 0xffffff : g.allied(side, me()) ? 0x45dfff : 0xffbf22;
}
void contact(float a, float b, float size, int side) {
    auto draw = [&](float r, Color c) {
        if (side == me())
            ui.rect(a - r, b - r, 2 * r, 2 * r, c);
        else if (g.allied(me(), side))
            ui.ink.tri({a, b - r * 1.3f}, {a + r, b + r}, {a - r, b + r}, c);
        else
            ui.ink.quad({a, b - 1.3f * r}, {a + r, b}, {a, b + 1.3f * r}, {a - r, b}, c);
    };
    draw(size + .77f, Shade);
    draw(size, contactColor(side));
}
enum Arm {
    ArmorGroup,
    InfantryGroup,
    AirGroup,
    NavalGroup,
    SupportGroup,
    TransportGroup,
    SiteGroup,
    HQGroup,
    ArmCount
};
Arm arm(const Entity &e) const {
    if (e.kind == Rig || e.kind == Hub)
        return HQGroup;
    if (e.building())
        return SiteGroup;
    if (e.stats().seats)
        return TransportGroup;
    if (e.kind == Tech || e.kind == Miner || !e.stats().damage)
        return SupportGroup;
    return e.kind == Jet          ? AirGroup
           : e.kind == Boat       ? NavalGroup
           : e.stats().infantry() ? InfantryGroup
                                  : ArmorGroup;
}
void symbol(Arm role, float a, float b, Color c) {
    auto stroke = [&](float x1, float y1, float x2, float y2) {
        ui.line(a + x1, b + y1, a + x2, b + y2, 1.8f, c);
    };
    switch (role) {
    case ArmorGroup:
        ui.outline(a - 7, b - 4, 13, 8, c, 1.7f);
        stroke(-1, 0, 8, -6);
        break;
    case InfantryGroup:
        stroke(-5, -5, 5, 5);
        stroke(-5, 5, 5, -5);
        break;
    case AirGroup:
        stroke(-7, 3, 0, -5);
        stroke(0, -5, 7, 3);
        stroke(0, -4, 0, 6);
        break;
    case NavalGroup:
        stroke(-7, 0, 7, 0);
        stroke(-7, 0, -4, 5);
        stroke(7, 0, 4, 5);
        stroke(-4, 5, 4, 5);
        stroke(-1, 0, -1, -6);
        break;
    case SupportGroup:
        stroke(0, -6, 0, 6);
        stroke(-6, 0, 6, 0);
        break;
    case TransportGroup:
        for (float d : {-4.f, 2.f}) {
            stroke(d, -5, d + 4, 0);
            stroke(d, 5, d + 4, 0);
        }
        break;
    case SiteGroup:
    case HQGroup:
        ui.outline(a - 5, b - 2, 10, 8, c, 1.6f);
        stroke(-7, -1, 0, -6);
        stroke(0, -6, 7, -1);
        if (role == HQGroup)
            stroke(0, 0, 0, 5);
        break;
    default:
        break;
    }
}
bool moveFailed(const Entity &e) const {
    return e.side == me() && e.moveFailed >= 0 && g.tick - e.moveFailed < 4 * Hz;
}
bool groupCanOrder(int id, int verb) const {
    if (verb != Deploy && verb != Unload)
        return true;
    auto u = g.find(id);
    if (!u || u->side != me() || !u->ready() || u->disabled)
        return false;
    if (verb == Unload)
        return (u->stats().seats || (g.map.advanced && u->building())) && g.passengers(id);
    return (u->kind == Rig && g.canDeploy(*u)) || (u->kind == Scout && u->stats().ability == HoldFast) ||
           (u->kind == Hub && g.map.landing && g.players[me()].plan < 0);
}
enum Condition { LowHealth = ArmCount, Engaged, Idle, Interrupted, FilterCount };
bool matchesGroup(const Entity &e, int code) const {
    if (e.side != me() || e.carrier || e.hp <= 0)
        return false;
    if (code >= 0 && code < ArmCount)
        return arm(e) == code;
    switch (code) {
    case LowHealth:
        return e.hp * 3 <= e.stats().hp;
    case Engaged:
        return e.ready() && !e.disabled && e.stats().damage && (e.shooting || e.focus);
    case Idle:
        return !e.building() && e.ready() && !e.disabled && !e.focus && !e.shooting && !valid(e.moveTo) &&
               (e.mode == Stop || (e.mode == Harvest && !valid(e.mine) && !e.cargo));
    case Interrupted:
        return e.disabled || moveFailed(e);
    default:
        return false;
    }
}
void filterGroup(int code) {
    std::set<int> picked;
    for (int id : selection())
        if (auto e = g.find(id); e && matchesGroup(*e, code))
            picked.insert(id);
    if (picked.empty()) {
        note("No matching units remain");
        return;
    }
    cancel();
    selection().swap(picked);
}
void groupPanel() {
    int hp = 0, capacity = 0, disabled = 0, move = 0, attack = 0, deploy = 0, unload = 0, capture = 0,
        failed = 0, queued = 0;
    int totals[FilterCount]{}, health[ArmCount]{}, maxHealth[ArmCount]{};
    auto *target = g.find(scene.hover);
    bool enemy = target && g.visible(me(), *target) && !g.allied(me(), target->side);
    for (int id : selection()) {
        auto *u = g.find(id);
        if (!u || u->side != me())
            continue;
        const auto &e = *u;
        const auto &d = e.stats();
        auto role = arm(e);
        ++totals[role];
        for (int i = LowHealth; i < FilterCount; ++i)
            totals[i] += matchesGroup(e, i);
        health[role] += e.hp;
        maxHealth[role] += d.hp;
        hp += e.hp;
        capacity += d.hp;
        disabled += e.disabled != 0;
        failed += moveFailed(e);
        queued += !e.waypoints.empty();
        if (!e.ready() || e.disabled)
            continue;
        move += !e.building();
        attack += enemy ? g.canHit(e, *target) : d.damage > 0;
        capture += e.kind == Tech &&
                   (!enemy || (target->building() && target->ready() && g.players[me()].count < SideLimit));
        deploy += groupCanOrder(id, Deploy);
        unload += groupCanOrder(id, Unload);
    }
    static constexpr const char *names[ArmCount] = {"Armor",   "Infantry", "Air",   "Naval",
                                                    "Support", "Transit",  "Sites", "HQ"};
    int roles = 0;
    for (int i = 0; i < ArmCount; ++i)
        roles += totals[i] > 0;
    float top = h - (roles > 4 ? 171 : 143);
    ui.rect(18, top, 477, h - top - 18, Color(Shade, .96));
    ui.rect(18, top, 3, h - top - 18, Teal);
    text(to_string(selection().size()) + " selected", 33, top + 8, 16, Light, true);
    text(to_string(hp * 100 / std::max(1, capacity)) + "% HP", 172, top + 10, 13, Teal, true);
    text(to_string(disabled) + " disabled", 260, top + 10, 13, disabled ? Gold : Dim, true);
    text(failed   ? to_string(failed) + " failed"
         : queued ? to_string(queued) + " queued"
                  : "Shift to queue",
         480, top + 10, 13, failed ? Red : Dim, true, 2);
    // Derive the click and its count from the same rules. Between a
    // rendered frame and a mouse event a member may have been destroyed.
    int hovered = -1;
    auto filter = [&](int code, float l, float t) {
        bool hot = totals[code] && over(l, t, 109, 25);
        if (totals[code])
            buttons.push_back({l, t, 109, 25, FilterGroup, code});
        if (hot)
            hovered = code;
        ui.rect(l, t, 109, 25, hot ? Color(0x23475a) : Color(Deck, totals[code] ? .85f : .34f));
        if (hot)
            ui.outline(l, t, 109, 25, Sky);
    };
    int index = 0;
    for (int i = 0; i < ArmCount; i++) {
        if (!totals[i])
            continue;
        float a = 34 + (index % 4) * 113, b = top + 42 + (index / 4) * 28;
        float f = float(health[i]) / maxHealth[i];
        filter(i, a - 5, b - 12);
        symbol(Arm(i), a + 6, b, f < .45f ? Gold : Sky);
        text(string(names[i]) + " " + to_string(totals[i]), a + 20, b - 8, 12, Light, true);
        ui.rect(a + 20, b + 9, 78, 2, Edge);
        ui.rect(a + 20, b + 9, 78 * f, 2, f < .45f ? Gold : Teal);
        ++index;
    }
    static constexpr const char *states[] = {"Low HP", "Engaged", "Idle", "Interrupted"};
    static constexpr const char *hints[] = {"Select units at one third health or less",
                                            "Select units firing or tracking a target",
                                            "Select idle troops and unassigned miners",
                                            "Select disabled units and failed moves"};
    for (int code = LowHealth; code < FilterCount; ++code) {
        float a = 29 + (code - LowHealth) * 113;
        filter(code, a, h - 81);
        Color c = !totals[code]        ? Dim
                  : code == LowHealth   ? (scene.contrast ? Gold : Red)
                  : code == Interrupted ? Gold
                                        : Light;
        text(states[code - LowHealth], a + 6, h - 76, 12, c, true);
        text(to_string(totals[code]), a + 103, h - 76, 12, c, true, 2);
    }
    if (hovered >= 0)
        text(hovered < ArmCount ? string("Select only ") + names[hovered] : hints[hovered - LowHealth],
             33, h - 47, 13, Sky, true);
    else {
        text("Move  " + to_string(move), 33, h - 47, 13, Light, true);
        text(string(enemy ? "Can hit target  " : "Armed  ") + to_string(attack), 145, h - 47, 13,
             enemy ? Gold : Light, true);
        text(capture ? "Capture  " + to_string(capture) : "Click a group to filter", 480, h - 47, 13,
             capture ? Light : Dim, true, 2);
    }
    if (deploy)
        btn(18, top - 42, 141, 36, string("Deploy  ") + SDL_GetKeyName(keymap[0]) + "   " + to_string(deploy),
            UnitOrder, Deploy);
    if (unload)
        btn(deploy ? 166 : 18, top - 42, 141, 36,
            string("Unload  ") + SDL_GetKeyName(keymap[1]) + "   " + to_string(unload), UnitOrder, Unload);
}
void hpStrip(float a, float b, float width, float fraction, int side) {
    ui.rect(a - 1, b - 1, width + 2, 5, Shade);
    ui.rect(a, b, width, 3, Edge);
    ui.rect(a, b, width * fraction, 3,
            scene.contrast          ? contactColor(side)
            : !g.allied(side, me()) ? Red
            : fraction < .38f       ? Gold
                                    : Teal);
}
void strategicBadges() {
    struct Sector {
        Point sum{}, threat{};
        int hp = 0, capacity = 0, n = 0, attacks = 0, selected = 0;
        std::array<int, ArmCount> counts{};
    };
    // Bin in world space so camera pans don't reshuffle the displayed groups.
    std::map<std::pair<int, int>, Sector> groups;
    for (auto &[id, e] : g.units) {
        if (e.carrier || (!scene.reveal && !g.visible(me(), e)))
            continue;
        auto p = scene.at(e), q = scene.cam.screen(p);
        if (q.x < 0 || q.x > w - sidebar || q.y < 0 || q.y > h)
            continue;
        auto &t = groups[{e.side, cy(e.pos()) / 6 * Width + cx(e.pos()) / 6}];
        t.sum = t.sum + q;
        t.n++;
        t.hp += e.hp;
        t.capacity += e.stats().hp;
        ++t.counts[arm(e)];
        t.selected += selection().count(id);
        if (!g.allied(me(), e.side) && e.shooting)
            if (auto v = g.find(e.focus); v && g.allied(me(), v->side) && g.visible(me(), *v)) {
                t.threat = t.threat + scene.cam.screen(scene.at(*v));
                ++t.attacks;
            }
    }
    std::vector<Point> placed;
    for (auto &[key, t] : groups) {
        int side = key.first;
        Point p = t.sum * (1.f / t.n);
        float a = std::clamp(p.x, 31.f, w - sidebar - 31), b = std::clamp(p.y - 16, 16.f, h - 16);
        if (t.attacks) {
            Point d = t.threat * (1.f / t.attacks) - p;
            float len = hypotf(d.x, d.y);
            if (len > 8) {
                d = d * (1.f / len);
                Point n{-d.y, d.x}, tip = p + d * std::min(32.f, len);
                ui.ink.tri(tip + d * 2, tip - d * 12 + n * 7, tip - d * 12 - n * 7, Shade);
                ui.ink.tri(tip, tip - d * 10 + n * 5, tip - d * 10 - n * 5, contactColor(side));
            }
        }
        float original = b;
        for (int trial = 1; trial <= 8; trial++) {
            bool overlap = false;
            for (auto q : placed)
                if (fabsf(q.x - a) < 59 && fabsf(q.y - b) < 26) {
                    overlap = true;
                    break;
                }
            if (!overlap && b >= 14 && b <= h - 14)
                break;
            b = original + ((trial % 2) ? -1 : 1) * 27 * ((trial + 1) / 2);
        }
        b = std::clamp(b, 14.f, h - 14);
        placed.push_back({a, b});
        if (fabsf(original - b) > 1)
            ui.line(a, b, p.x, p.y, 1.1f, contactColor(side));
        ui.rect(a - 28, b - 12, 56, 24, Color(Shade, .92));
        if (t.selected)
            ui.outline(a - 28, b - 12, 56, 24, Light);
        contact(a - 21, b - 2, 3, side);
        int i = std::max_element(t.counts.begin(), t.counts.end()) - t.counts.begin();
        symbol(Arm(i), a - 8, b - 2, contactColor(side));
        hpStrip(a - 24, b + 6, 48, float(t.hp) / t.capacity, side);
        text(to_string(t.n), a + 23, b - 10, 12, Light, true, 2);
    }
}

// Each leg is aligned by remaining waypoints so the first unit to arrive
// doesn't pull the preceding leg forward for the entire formation.
struct Destination {
    Point sum{};
    std::vector<int> cells;
    void add(int c) {
        if (valid(c)) {
            sum = sum + center(c);
            cells.push_back(c);
        }
    }
    Point mean() const { return sum * (1.f / cells.size()); }
};
void routeLine(Point from, Point to, Color color) {
    Point a = scene.cam.screen(from), b = scene.cam.screen(to), d = b - a;
    float distance = hypotf(d.x, d.y);
    if (distance > 1) {
        d = d * (1.f / distance);
        for (float i = 0; i < distance; i += std::max(15.f, distance / 120)) {
            auto p = a + d * i, q = a + d * std::min(distance, i + 9);
            ui.line(p.x, p.y, q.x, q.y, 3.6f, Color(Shade, .56f));
            ui.line(p.x, p.y, q.x, q.y, 1.7f, color);
        }
    }
    ui.circle(b.x, b.y, 5, Shade, 10);
    ui.circle(b.x, b.y, 3, color, 10);
}
void footprint(const Destination &goal, Color color) {
    std::array<bool, Cells> slots{};
    std::vector<int> unique;
    for (auto c : goal.cells)
        if (!slots[c]) {
            slots[c] = true;
            unique.push_back(c);
        }
    for (int c : unique) {
        auto p = center(c);
        Point points[4];
        for (int i = 0; i < 4; i++)
            points[i] = scene.cam.screen(p + Point{i == 1 || i == 2 ? .5f : -.5f, i > 1 ? .5f : -.5f});
        ui.ink.quad(points[0], points[1], points[2], points[3], color.alpha(.105f));
        constexpr int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
        for (int i = 0; i < 4; i++) {
            int next = cell(cx(c) + dx[i], cy(c) + dy[i]);
            if (valid(next) && slots[next])
                continue;
            auto a = points[i], b = points[(i + 1) % 4];
            ui.line(a.x, a.y, b.x, b.y, 1.5f, color);
        }
    }
}
void routes() {
    if (selection().empty() && !scene.hover)
        return;
    Destination legs[WaypointLimit + 1];
    Point from{};
    int count = 0;
    Color travel = scene.contrast ? Light : Teal;
    bool preview = (SDL_GetModState() & KMOD_SHIFT) && !scene.hover && valid(scene.target) && !dragging &&
                   scene.ghost < 0 && (mode < 0 || mode == Sweep);
    std::vector<int> movers;
    for (int id : selection()) {
        auto e = g.find(id);
        if (!e || e->side != me() || e->carrier)
            continue;
        if (preview && !e->building() &&
            !(e->kind == Miner && g.map.tile[scene.target] == Ore && g.players[me()].sight[scene.target]))
            movers.push_back(id);
        from = from + scene.at(*e);
        count++;
        int leg = int(e->waypoints.size());
        legs[leg].add(e->building() ? e->rally : e->moveTo);
        for (auto &o : e->waypoints)
            legs[--leg].add(o.at);
    }
    if (count) {
        from = from * (1.f / count);
        for (int i = WaypointLimit; i >= 0; --i) {
            if (legs[i].cells.empty())
                continue;
            auto to = legs[i].mean();
            routeLine(from, to, travel);
            if (i == 0)
                footprint(legs[i], travel);
            from = to;
        }
        if (!movers.empty()) {
            string label = "Uncharted area";
            if (g.players[me()].sight[scene.target]) {
                auto plan =
                    g.formation(me(), movers, scene.target, mode == Sweep ? Sweep : Move, true, shape);
                Destination next;
                for (auto &o : plan)
                    if (g.players[me()].sight[o.at])
                        next.add(o.at);
                if (!next.cells.empty()) {
                    routeLine(from, next.mean(), Gold);
                    footprint(next, Gold);
                }
                label = "Plan   " + to_string(plan.size()) + " / " + to_string(movers.size());
            } else
                routeLine(from, center(scene.target), Gold);
            float l = std::clamp(x + 17, 8.f, w - sidebar - 164), t = std::max(4.f, y - 34);
            ui.rect(l, t, 150, 24, Shade);
            text(label, l + 10, t + 4, 13, Gold, true);
        }
    }
    auto inspect = [&](int id) {
        auto e = g.find(id);
        if (!e || !g.visible(me(), *e))
            return;
        auto p = scene.at(*e);
        // Enemy rally points and future orders remain private.
        if (e->side == me() && id == scene.hover && !(count == 1 && selection().count(id))) {
            int goal = e->building() ? e->rally : e->moveTo;
            if (valid(goal))
                routeLine(p, center(goal), Light);
        }
        if (e->side == me() && e->focus < 0 && e->focus >= -int(g.locals.size())) {
            const auto &a = g.locals[-e->focus - 1];
            if (a.hp && g.players[me()].sight[a.pos()] == 2)
                routeLine(p, {(a.oldX + (a.x - a.oldX) * scene.blend) / U,
                              (a.oldY + (a.y - a.oldY) * scene.blend) / U}, scene.contrast ? Gold : Red);
        }
        if (auto v = g.find(e->focus); v && g.visible(me(), *v) && (e->side == me() || e->shooting))
            routeLine(p, scene.at(*v), g.allied(e->side, v->side) ? Sky : scene.contrast ? Gold : Red);
    };
    if (scene.hover)
        inspect(scene.hover);
    if (selection().size() == 1 && !selection().count(scene.hover))
        inspect(*selection().begin());
}
// Never infer an enemy's route, carried units or harvest order. Match the
// visible hull against the weapons the commander has selected.
string inspectStatus(const Entity &e) {
    auto armor = armorClass(e.stats(), e.air > 0);
    string label = armorName(armor);
    if (!g.allied(me(), e.side)) {
        int best = 0;
        for (int id : selection()) {
            auto u = g.find(id);
            if (u && u->side == me() && !u->disabled && g.canHit(*u, e))
                best = std::max(best, effectiveness(u->stats(), armor));
        }
        if (best)
            return label + "   /   Best hit " + to_string(best) + "%";
        if (!selection().empty())
            return label + "   /   No valid weapon";
    }
    if (e.side == me()) {
        if (moveFailed(e))
            return "Blocked   /   Choose a new route";
        if (e.disabled)
            return "Disabled   /   " + to_string((e.disabled + Hz - 1) / Hz) + " s";
        if (!e.queue.empty()) {
            int item = e.queue.front();
            auto &d = g.players[me()].item(item);
            Job job{e.id, item, e.wait, d.build, int(e.queue.size()), false};
            return string(d.name) + "    " + job.percent() + "    " + jobStatus(job).label;
        }
        if (e.kind == Miner) {
            if (matchesGroup(e, Idle))
                return "Idle   /   Right-click crystals";
            return "Crystals   " + to_string(e.cargo) + " / " + to_string(g.holdSize(e.side));
        }
        if (e.stats().seats)
            return "Aboard   " + to_string(g.passengers(e.id)) + " / " + to_string(e.stats().seats);
    }
    return label + " armor";
}
void individualBadges() {
    struct Badge {
        const Entity *e;
        Point p;
        float priority;
    };
    std::vector<Badge> pending;
    for (auto &[id, p] : scene.barAnchors) {
        auto e = g.find(id);
        if (!e || (!scene.reveal && !g.visible(me(), *e)) || p.x < 0 || p.x > w - sidebar || p.y < 12 || p.y > h)
            continue;
        bool individual = scene.hover == id || (selection().size() == 1 && selection().count(id));
        bool status = e->shield || e->disabled || e->burn || e->slow || e->hidden || moveFailed(*e) ||
                      (e->side == me() && !e->queue.empty());
        if (!individual && !status && !e->work && e->hp == e->stats().hp && !scene.closeView() &&
            selection().size() > 6 && !e->rank)
            continue;
        float rank = scene.hover == id ? -5
                     : individual      ? -4
                     : status          ? -3
                     : e->work         ? -2
                                       : e->hp / float(e->stats().hp);
        pending.push_back({e, p, rank});
    }
    std::sort(pending.begin(), pending.end(), [](auto &a, auto &b) {
        return a.priority == b.priority ? a.e->id < b.e->id : a.priority < b.priority;
    });
    struct Area {
        float l, r, t, b;
    };
    std::vector<Area> placed;
    for (auto [unit, p, priority] : pending) {
        const auto &e = *unit;
        bool inspect = e.id == scene.hover;
        string status;
        if (e.disabled)
            status = "EMP";
        else if (moveFailed(e))
            status = "!";
        else if (e.burn)
            status = "FIRE";
        else if (e.shield)
            status = "+";
        else if (e.hidden)
            status = "H";
        else if (e.slow)
            status = "S";
        bool single = inspect || (selection().size() == 1 && selection().count(e.id));
        float width = e.building() ? 60 : scene.closeView() ? 52 : single ? 44 : 31;
        float scale = scene.closeView() ? 1.f : single ? .88f : .75f;
        float crest = e.rank ? 23 * scale : 0;
        float half = e.rank ? (4 + e.rank * 3) * scale : 0;
        float right = status.empty() ? 3 : 38;
        float a = std::round(std::clamp(p.x - width / 2, crest + 3, w - sidebar - width - right));
        float b = std::round(std::clamp(p.y - 9, std::max(7.f, half), h - std::max(11.f, half + 3)));
        Area area{a - crest - 3, a + width + right, b - std::max(7.f, half), b + std::max(11.f, half + 3)};
        float l = std::clamp(p.x - 111, 4.f, w - sidebar - 226);
        float t = b < 79 ? area.b + 3 : area.t - 60;
        if (inspect) {
            area.l = std::min(area.l, l);
            area.r = std::max(area.r, l + 222);
            area.t = std::min(area.t, t);
            area.b = std::max(area.b, t + 57);
        }
        bool clash = false;
        for (auto o : placed)
            if (o.l < area.r && area.l < o.r && o.t < area.b && area.t < o.b) {
                clash = true;
                break;
            }
        if (clash)
            continue;
        placed.push_back(area);
        if (e.rank) {
            ui.rect(a - crest, b + 1.5f - half, crest, half * 2, 0x031420);
            rankChevrons(a - crest * .5f, b + 1.5f, e.rank, scale);
        }
        hpStrip(a, b, width, float(e.hp) / e.stats().hp, e.side);
        if (e.work)
            ui.rect(a, b + 5, width * (1 - e.work / float(e.duration)), 2, Sky);
        if (e.side == me() && !e.queue.empty()) {
            int item = e.queue.front();
            ui.rect(a, b + 5, width, 3, Shade);
            ui.rect(a, b + 5, width * e.wait / g.players[me()].item(item).build, 3,
                    e.pause || e.disabled ? Gold : Teal);
        }
        if (e.kind == Miner)
            ui.rect(a, b + 5, width * e.cargo / g.holdSize(e.side), 2, Gold);
        if (!status.empty()) {
            ui.rect(a + width + 3, b - 6, 33, 15, Shade);
            text(status, a + width + 19, b - 5, 10, e.shield ? Sky : Gold, true, 1);
        }
        if (inspect) {
            ui.rect(l, t, 222, 57, Color(Shade, .96f));
            contact(l + 12, t + 12, 4, e.side);
            text(e.stats().name, l + 23, t + 3, 13, Light, true);
            text("P" + to_string(e.side + 1), l + 214, t + 3, 12, contactColor(e.side), true, 2);
            text(to_string(e.hp) + " / " + to_string(e.stats().hp) + " HP", l + 9, t + 20, 12, Light, true);
            text(e.stats().damage ? "Range  " + to_string(e.reach()) : "Unarmed",
                 l + 213, t + 20, 12, Sky, true, 2);
            ui.text(inspectStatus(e), l + 9, t + 37, 12, moveFailed(e) ? Gold : Teal, true, 0, 206);
        }
    }
}
