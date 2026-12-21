// Input is translated into the same orders for local, network and recorded games.
bool watching() const {
    return link && link->spectator;
}
bool mapOpen = false, ordersOpen = false, facingDrag = false, wallDrag = false;
int shape = AutoFormation, faceStart = -1, lineStart = -1;
float zoomTail = 0, zoomX = 0, zoomY = 0;
int followUnit = 0;
std::array<Camera, 10> views{};
std::array<bool, 10> pinned{};
static constexpr const char *patterns[] = {"Auto", "Line", "Column", "Wedge", "Defend"};
static constexpr const char *policies[] = {"Defensive", "Aggressive", "Hold fire"};
static constexpr const char *tasks[] = {"Guard",     "Patrol",  "Escort",   "Occupy",
                                        "Intercept", "Landing", "Demolish", "Veteran"};
static bool isTask(int v) {
    return v >= GuardArea && v <= Veteran;
}
void toggleMap() {
    bool open = !mapOpen;
    cancel();
    standings = false;
    mapOpen = open;
    buttons.clear();
}
void zoomAt(float factor) {
    auto &cam = scene.cam;
    auto focus = cam.ground(zoomX, zoomY);
    cam.zoom = std::clamp(cam.zoom * expf(factor), .22f, 3.2f);
    auto after = cam.ground(zoomX, zoomY);
    cam.x += focus.x - after.x;
    cam.y += focus.y - after.y;
    cam.clamp();
}
void updateCamera(float dt) {
    if (page != Game && page != Replay)
        return;
    if (zoomTail) {
        float part =
            scene.reduceMotion || fabsf(zoomTail) < .001f ? zoomTail : zoomTail * (1.f - expf(-24 * dt));
        zoomTail -= part;
        zoomAt(part);
    }
    if (!followUnit)
        return;
    auto u = g.find(followUnit);
    if (!u || u->carrier || (!showAll && !g.visible(me(), *u))) {
        followUnit = 0;
        return;
    }
    auto p = scene.at(*u);
    auto &cam = scene.cam;
    float ease = scene.reduceMotion ? 1 : 1.f - expf(-12 * dt);
    cam.x += (p.x - cam.x) * ease;
    cam.y += (p.y - cam.y) * ease;
    cam.clamp();
}
void followPicked() {
    int id = scene.pick(g, x, y);
    auto u = g.find(id);
    followUnit = u && !u->carrier && (showAll || g.visible(me(), *u)) ? id : 0;
    velX = velY = 0;
}
void toggleFollow() {
    if (followUnit)
        followUnit = 0;
    else
        note("Click a unit to follow it");
}
void observerSeat(int side) {
    if ((page != Replay && !watching()) || !g.active(side))
        return;
    scene.me = side;
    showAll = false;
    followUnit = 0;
    beginWatch();
    scene.clearPoses();
    home();
}
void bookmarkView(int i, bool save) {
    auto &cam = scene.cam;
    if (save) {
        views[i] = cam;
        pinned[i] = true;
        note("Camera " + to_string(i) + " saved");
    } else if (pinned[i]) {
        auto &p = views[i];
        cam.x = p.x;
        cam.y = p.y;
        cam.turn = p.turn;
        cam.tilt = p.tilt;
        cam.zoom = p.zoom;
        cam.clamp();
        followUnit = 0;
        velX = velY = zoomTail = 0;
    } else
        note("Save with Ctrl + Alt + " + to_string(i));
}
void issueStance(int stance) {
    int sent = 0;
    for (int id : selection())
        if (send({SetStance, id, 0, stance}))
            ++sent;
    note(sent ? string(policies[stance]) + "   /   " + to_string(sent) + " units" : "Select mobile units");
}
void issueTask(int at, int who) {
    int verb = mode, sent = 0;
    const bool target = verb == Escort || verb == Occupy;
    mode = -1;
    for (int id : selection())
        if (send({verb, id, target ? 0 : at, target ? who : 0}))
            ++sent;
    if (sent) {
        scene.signal = at;
        scene.signalTime = scene.time;
        note(string(tasks[verb - GuardArea]) + "   /   " + to_string(sent) + " orders");
    } else
        note(verb == Veteran ? "Select a veteran with a ready ability" : "No eligible units or target");
}
void aimTask(int verb) {
    if (!g.map.advanced || !isTask(verb))
        return;
    if (selection().empty()) {
        note("Select units first");
        return;
    }
    cancel();
    mode = verb;
    static constexpr const char *tips[] = {
        "Choose an area to guard",          "Pick the far end of the patrol",
        "Choose a friendly unit to escort", "Choose a friendly building for infantry",
        "Choose an air patrol area",        "Choose a beach for the loaded transport",
        "Target a bridge or blocking wreck"};
    if (verb == Veteran)
        issueTask(0, 0);
    else
        note(tips[verb - GuardArea]);
}
bool commandKeyDown(SDL_Keycode k, SDL_Keymod mods) {
    if (k == SDLK_t) {
        toggleMap();
        return true;
    }
    if (k >= SDLK_1 && k <= SDLK_9 && (mods & KMOD_ALT)) {
        bookmarkView(k - SDLK_0, mods & KMOD_CTRL);
        return true;
    }
    if (watching()) {
        if (k == SDLK_TAB)
            observerSeat((me() + 1) % g.map.count);
        if (k == SDLK_SPACE)
            action(ObserverFog);
        return k == SDLK_TAB || k == SDLK_SPACE;
    }
    if (k == SDLK_j) {
        if (!logbook.feed.empty()) {
            auto &f = logbook.feed;
            auto &i = logbook.cursor;
            i = (mods & KMOD_SHIFT) ? (i + 1) % f.size() : 0;
            visitPing(f[i].at);
            mapOpen = false;
        }
        return true;
    }
    if (k == SDLK_o) {
        action(OpenOrders);
        return true;
    }
    if (k == SDLK_c) {
        std::set<int> types;
        for (int id : selection())
            if (auto e = g.find(id))
                types.insert(e->stats().slot);
        for (auto &[id, e] : g.units)
            if (e.side == me() && !e.carrier && types.count(e.stats().slot)) {
                auto p = scene.cam.screen(scene.at(e));
                if ((mods & KMOD_CTRL) || (p.x >= 0 && p.x < w - sidebar && p.y >= 0 && p.y < h))
                    selection().insert(id);
            }
        return true;
    }
    if (!g.map.advanced)
        return false;
    if (k == SDLK_v) {
        shape = (shape + 1) % 5;
        note(string(patterns[shape]) + " formation");
    } else if (k == SDLK_g)
        aimTask(GuardArea);
    else if (k == SDLK_y)
        aimTask(Patrol);
    else if (k == SDLK_m)
        aimTask(Escort);
    else if (k == SDLK_h) {
        int policy = Defensive;
        for (int id : selection())
            if (auto u = g.find(id); u && !u->building()) {
                policy = u->stance;
                break;
            }
        issueStance((policy + 1) % 3);
    } else
        return false;
    return true;
}
std::vector<int> fieldUnits() {
    std::vector<int> ids;
    for (int id : selection())
        if (auto e = g.find(id); e && e->side == me() && e->ready() && !e->building())
            ids.push_back(id);
    return ids;
}
bool beginFacing() {
    if ((mode == Sweep || (SDL_GetModState() & KMOD_CTRL)) && scene.pickLocal(g, x, y))
        return false;
    if (!g.map.advanced || !valid(pointerCell()) || scene.pick(g, x, y) || fieldUnits().empty())
        return false;
    downX = x;
    downY = y;
    faceStart = pointerCell();
    facingDrag = true;
    return true;
}
int faceAngle() const {
    if (hypotf(downX - x, downY - y) < 10)
        return -1;
    Point d = scene.cam.ground(x, y) - scene.cam.ground(downX, downY);
    return facing8(int(d.x * 1000), int(d.y * 1000));
}
auto faceOrders() {
    return g.formation(me(), fieldUnits(), faceStart, mode == Sweep ? Sweep : Move,
                       SDL_GetModState() & KMOD_SHIFT, shape, faceAngle());
}
void issueFormation(const std::vector<Order> &plan, int goal) {
    int count = 0;
    for (auto o : plan)
        count += send(o);
    if (!count) {
        note("No route to this position");
        return;
    }
    scene.signal = goal;
    scene.signalTime = scene.time;
    note(to_string(count) + " moving   /   " + patterns[shape]);
}
void finishFacing() {
    facingDrag = false;
    if (faceAngle() < 0) {
        order(mode == Sweep);
        return;
    }
    if (valid(pointerCell()))
        issueFormation(faceOrders(), faceStart);
    mode = -1;
}

// The local client spends nothing speculatively. Expedition waits for each
// funded segment. A network client waits for the authoritative echo.
struct BuildLine {
    int key = -1, pending = -1, sent = 0;
    size_t journal = 0;
    std::deque<int> cells;
} linePlan;
void stopLine() {
    linePlan = BuildLine{};
}
std::vector<int> lineCells(int a, int b, int radius) const {
    std::vector<int> cells;
    if (!valid(a) || !valid(b))
        return cells;
    const int dx = cx(b) - cx(a), dy = cy(b) - cy(a);
    int steps = std::max(abs(dx), abs(dy));
    for (int n = 0; n <= steps && cells.size() < 32; n += 2 * radius + 1)
        cells.push_back(cell(cx(a) + int(lroundf(float(n * dx) / std::max(1, steps))),
                             cy(a) + int(lroundf(float(n * dy) / std::max(1, steps)))));
    return cells;
}
void pumpLine() {
    auto &line = linePlan;
    if (line.key < 0 || line.cells.empty())
        return;
    auto &side = g.players[me()];
    if (line.pending >= 0) {
        bool accepted = false;
        for (size_t i = line.journal; i < g.journal.size(); ++i) {
            auto &e = g.journal[i];
            if (e.side == me() && e.order.verb == line.pending && e.order.arg == line.key &&
                (line.pending != Build || e.order.at == line.cells.front())) {
                accepted = true;
                break;
            }
        }
        if (!accepted) {
            if (g.tick - line.sent > Hz * 5) {
                stopLine();
                note("Construction line interrupted");
            }
            return;
        }
        if (line.pending == Build)
            line.cells.pop_front();
        line.pending = -1;
    }
    while (!line.cells.empty()) {
        int at = line.cells.front();
        if (!g.canBuild(me(), line.key, at) || g.requirement(me(), line.key)) {
            stopLine();
            note("Line stopped at blocked site");
            return;
        }
        if (g.map.landing && side.plan != -1 && side.plan != line.key) {
            stopLine();
            return;
        }
        if (g.map.landing && side.plan != -1 && !side.finished())
            return;
        int verb = g.map.landing && side.plan < 0 ? Commission : Build;
        line.journal = g.journal.size();
        if (!send({verb, 0, verb == Build ? at : 0, line.key})) {
            stopLine();
            note("Line stopped   /   Check credits and space");
            return;
        }
        if (link) {
            line.pending = verb;
            line.sent = g.tick;
            return;
        }
        if (verb == Commission)
            return;
        line.cells.pop_front();
    }
    stopLine();
}
void finishLine() {
    wallDrag = false;
    if (!valid(pointerCell()) || scene.ghost < 0)
        return;
    if (lineStart == pointerCell()) {
        order(true);
        return;
    }
    auto cells = lineCells(lineStart, pointerCell(), g.players[me()].item(scene.ghost).radius);
    stopLine();
    linePlan.key = scene.ghost;
    linePlan.cells.assign(cells.begin(), cells.end());
    scene.ghost = -1;
    pumpLine();
}
int queueOwner() {
    auto eligible = [&](int id) {
        auto e = g.find(id);
        return e && e->side == me() && e->building() && !e->queue.empty();
    };
    if (selection().size() == 1 && eligible(*selection().begin()))
        return *selection().begin();
    if (eligible(productionFocus))
        return productionFocus;
    for (auto &[id, e] : g.units)
        if (eligible(id))
            return id;
    return 0;
}
void promote(int slot) {
    int id = queueOwner();
    if (!id || !send({Resequence, id, slot, 1}))
        note("Queue changed   /   Select a waiting unit");
    else
        productionFocus = id;
}
