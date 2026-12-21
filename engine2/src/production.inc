// The menu uses the same order keys as the simulation. Core units have a
// short key while mission scripts may refer to the same design by slot.
static constexpr int producers[] = {Camp, Mill, Pad, Pier, Depot};
static int groupCount(int section) {
    return section == 0 ? 3 : int(std::size(producers));
}
static int groupFor(const Spec &item) {
    if (item.site())
        return item.role == Gun ? 1 : item.role == Lab || item.role == Array || item.role == Facility ? 2 : 0;
    for (int i = 0; i < groupCount(1); ++i)
        if (item.producer == producers[i])
            return i;
    return 0;
}
const std::vector<int> &currentCards() const {
    static const auto groups = [] {
        std::array<std::array<std::array<std::vector<int>, 5>, 2>, FactionCount> all;
        for (int team = 0; team < FactionCount; ++team)
            for (int section = 0; section < 2; ++section)
                for (int key : roster(team, section))
                    all[team][section][groupFor(lookup(team, key))].push_back(key);
        return all;
    }();
    return groups[g.players[me()].faction][tab][category[tab]];
}
void showProducer(const Entity &e) {
    if (e.work) {
        tab = 0;
        category[0] = groupFor(e.stats());
        productionFocus = e.id;
    } else if (e.kind == Hub) {
        tab = 0;
        auto &p = g.players[me()];
        category[0] = p.plan < 0 ? 0 : groupFor(p.item(p.plan));
        if (p.plan >= 0)
            productionFocus = 0;
    } else {
        for (int i = 0; i < groupCount(1); i++)
            if (e.kind == producers[i]) {
                tab = 1;
                category[1] = i;
                productionFocus = e.id;
                break;
            }
    }
}
void focusJob(int id) {
    auto &p = g.players[me()];
    if (!id) {
        if (p.plan < 0)
            return;
        cancel();
        productionFocus = 0;
        tab = 0;
        category[0] = groupFor(p.item(p.plan));
        if (p.finished())
            buy(p.plan);
        return;
    }
    auto *e = g.find(id);
    if (!e || e->side != me() || !e->building())
        return;
    cancel();
    selection() = {id};
    productionFocus = id;
    showProducer(*e);
}
// Rebuild each frame from the authoritative queue. No optimistic local clock,
// so pause, a cancelled item, network play and a loaded save all agree.
struct Job {
    int id, key, done, total, quantity;
    bool assembly;
    float fraction() const { return std::clamp(float(done) / total, 0.f, 1.f); }
    string percent() const { return to_string(done * 100 / total) + "%"; }
};
struct CardOrders {
    int total = 0, job = -1;
};
std::vector<Job> jobs;
std::array<CardOrders, CardLimit> cardOrders{};
int shownJob = -1;
void readProduction() {
    jobs.clear();
    cardOrders.fill({});
    shownJob = -1;
    auto &p = g.players[me()];
    auto add = [&](int id, int key, int done, int total, int count, bool assembly) {
        if (total <= 0)
            return;
        int j = int(jobs.size());
        auto &card = cardOrders[p.item(key).slot];
        if (card.job < 0 || id == productionFocus)
            card.job = j;
        if (shownJob < 0 || id == productionFocus)
            shownJob = j;
        jobs.push_back({id, key, done, total, count, assembly});
    };
    if (p.plan >= 0)
        add(0, p.plan, p.progress, p.item(p.plan).build, 1, false);
    for (auto &[id, e] : g.units) {
        if (e.side != me() || !e.building() || e.hp <= 0 || e.selling)
            continue;
        if (e.work) {
            add(id, e.skin, e.duration - e.work, e.duration, 1, true);
        } else if (!e.queue.empty()) {
            for (int key : e.queue)
                ++cardOrders[p.item(key).slot].total;
            int k = e.queue.front();
            add(id, k, e.wait, p.item(k).build, int(e.queue.size()), false);
        }
    }
}
struct Status {
    string label;
    unsigned color;
};
Status jobStatus(const Job &job) const {
    auto &p = g.players[me()];
    const auto &d = p.item(job.key);
    auto *e = job.id ? g.find(job.id) : nullptr;
    if (e && e->disabled)
        return {"Disabled", Gold};
    if (job.assembly)
        return {"Constructing", Teal};
    if (!job.id && p.finished())
        return {"Place now", Sky};
    if (e ? e->pause : p.held)
        return {"Paused", Gold};
    if (e && p.count >= SideLimit)
        return {"Unit limit", Gold};
    if (!e || !e->starter)
        if (auto r = g.requirement(me(), job.key))
            return {string("Needs ") + r, Gold};
    if (!job.id && std::none_of(g.units.begin(), g.units.end(), [&](const auto &entry) {
            const auto &yard = entry.second;
            return yard.side == me() && yard.kind == Hub && yard.ready() && !yard.disabled;
        }))
        return {"HQ disabled", Gold};
    if (job.done >= job.total)
        return {e && e->starter ? "Awaiting exit" : "Clear exit", Gold};
    if (g.map.landing) {
        int due = (job.done + 1) * d.cost / d.build - job.done * d.cost / d.build;
        if (p.money < due)
            return {"Need credits", Gold};
    }
    if (!p.powered())
        return {"Low power", Gold};
    return {d.site() ? "Building" : d.infantry() ? "Training" : "Producing", Teal};
}
// The radar and the tabs keep their original input coordinates at every scale.
void productionConsole(float l) {
    const auto &p = g.players[me()];
    Color light(fleetLight(p.faction));
    ramp(l - 12, 0, 12, h, Color(Shade, 0), Color(0x00030b, .61), true);
    ramp(l, 0, sidebar, h, 0x193653, 0x050e20);
    ramp(l, 0, 6, h, 0x7192b1, 0x12213c, true);
    ui.rect(l + 6, 0, 2, h, 0x020919);
    ui.rect(l + 1, 0, 1, h, 0xbedaee);
    for (float t : {11.f, 233.f, h - 164}) {
        ui.rect(l + 1, t, 3, 43, light);
        glow(l + 2, t + 21, 8, 45, light.alpha(.46f));
    }
    ramp(l + 9, 0, sidebar - 9, 57, 0x224b77, 0x071225);
    ui.rect(l + 9, 0, sidebar - 9, 2, light);
    // Faceted ore icon and a segmented grid load gauge.
    float a = l + 31;
    glow(a, 29, 29, 28, Color(0x00f8d5, .47f));
    ui.ink.tri({a - 14, 25}, {a, 13}, {a - 5, 25}, 0x8fffff);
    ui.ink.tri({a, 13}, {a + 5, 25}, {a - 5, 25}, 0xf1ffff);
    ui.ink.tri({a, 13}, {a + 14, 25}, {a + 5, 25}, 0x47ffdf);
    ui.ink.tri({a - 14, 25}, {a - 5, 25}, {a, 44}, 0x08b8b5);
    ui.ink.tri({a - 5, 25}, {a + 5, 25}, {a, 44}, 0x69ffdf);
    ui.ink.tri({a + 5, 25}, {a + 14, 25}, {a, 44}, 0x098dd3);
    ui.text(to_string(p.money), l + 52, 15, 23, 0x492000, true, 0, 93);
    ui.text(to_string(p.money), l + 52, 13, 23, 0xffdf61, true, 0, 93);
    Color charge = p.powered() ? 0x60ffd6 : 0xff7841;
    ui.text(p.rush        ? "BOOST " + to_string((p.rush + Hz - 1) / Hz) + "s"
            : p.powered() ? "POWER"
                          : "LOW POWER",
            w - 16, 5, 10, p.powered() ? 0xb9e5ff : Gold, true, 2, 87);
    ui.text(to_string(p.load) + " / " + to_string(p.power), w - 16, 18, 15, charge, true, 2, 89);
    for (int j = 0; j < 12; j++) {
        bool filled = p.load > 0 && (12 * p.load > j * p.power);
        ui.rect(w - 99 + j * 7, 41, 6, 5, 0x060e20);
        ui.rect(w - 99 + j * 7, 41, 6, 4, filled ? charge : Color(0x345572));
    }
    float x = l + 14, y = 64, width = sidebar - 28;
    bevel(x - 4, y - 5, width + 8, 168, 4, 0x041020, 0x53678a);
    radar(l);
    for (int i = 1; i < 6; i++) {
        ui.rect(x + width * i / 6, y, 1, 158, Color(0x7fdcff, .072f));
        ui.rect(x, y + 158.f * i / 6, width, 1, Color(0x7fdcff, .072f));
    }
    for (int i : {0, 1})
        for (int j : {0, 1}) {
            ui.rect(x + i * (width - 14), y + j * 156, 14, 2, light);
            ui.rect(x + i * (width - 2), y + j * 144, 2, 14, light);
        }
    ui.rect(l + 10, 309, sidebar - 20, h - 166 - 309, 0x040e20);
}
void meter(float l, float t, float width, float height, float progress, Color ink) {
    ui.rect(l, t, width, height, 0x010611);
    float amount = width * std::clamp(progress, 0.f, 1.f);
    if (amount > 0) {
        ramp(l, t, amount, height, ink, ink.lit(.56f));
        ui.rect(l, t, amount, 1, ink.lit(1.75f));
        ui.rect(l + std::max(0.f, amount - 2), t, std::min(2.f, amount), height, 0xe8ffff);
    }
}
void productionStrip(float l, float top) {
    float a = l + 14;
    if (shownJob < 0) {
        bevel(a, top, 236, 62, 6, 0x153356, 0x081527);
        ui.rect(a, top + 6, 3, 50, fleetLight(g.players[me()].faction));
        text(!g.players[me()].powered() ? "LOW POWER" : "PRODUCTION IDLE", a + 11, top + 11, 12,
             !g.players[me()].powered() ? Gold : Dim, true);
        text(tab == 1   ? "Shift-click to queue five"
             : tab == 0 ? "Select a structure to build"
                        : "Select a support ability",
             a + 11, top + 32, 14, Light);
        return;
    }
    auto &p = g.players[me()];
    const auto &job = jobs[shownJob];
    auto state = jobStatus(job);
    float width = jobs.size() > 1 ? 171 : 236;
    bool hot = over(a, top, width, 62);
    bevel(a, top, 236, 62, 5, hot ? 0x1b547c : 0x163352, 0x08172b);
    ramp(a, top, width, 1, state.color, Color(state.color, 0), true);
    ui.rect(a, top, 3, 62, state.color);
    buttons.push_back({a, top, width, 62, FocusProduction, job.id});
    string label = state.label;
    if (job.quantity > 1)
        label += "   +" + to_string(job.quantity - 1) + " waiting";
    ui.text(label, a + 10, top + 5, 12, state.color, true, 0, width - 16);
    ui.text(p.item(job.key).name, a + 10, top + 22, 16, Light, true, 0, width - 66);
    text(job.percent(), a + width - 8, top + 23, 14, state.color, true, 2);
    meter(a + 10, top + 46, width - 18, 8, job.fraction(), state.color);
    if (jobs.size() > 1) {
        int next = (shownJob + 1) % int(jobs.size());
        auto title = to_string(shownJob + 1) + "/" + to_string(jobs.size()) + " ›";
        bool hover = over(a + 173, top, 63, 62);
        keyFace(a + 173, top, 63, 62, hover);
        text("NEXT", a + 204, top + 11, 10, Dim, true, 1);
        ui.text(title, a + 204, top + 28, 14, Light, true, 1, 57);
        buttons.push_back({a + 173, top, 63, 62, CycleProduction, jobs[next].id});
    }
    if (hot)
        ui.outline(a, top, width, 62, state.color);
}
void groupBar(float l) {
    static constexpr const char *label[][5] = {{"Base", "Defense", "Tech"},
                                               {"Troops", "Armor", "Air", "Navy", "Ore"}};
    static constexpr int edges[][6] = {{0, 79, 158, 236}, {0, 57, 110, 149, 196, 236}};
    for (int i = 0; i < groupCount(tab); ++i) {
        float a = l + 14 + edges[tab][i], width = edges[tab][i + 1] - edges[tab][i] - 1;
        bool chosen = category[tab] == i, hot = over(a, 273, width, 32);
        buttons.push_back({a, 273, width, 32, SelectCategory, i});
        Color tint(fleetLight(g.players[me()].faction));
        ramp(a, 273, width, 32, chosen ? tint.lit(.53f) : hot ? Color(0x275680) : Color(0x152a45), 0x081426);
        ui.rect(a, 302, width, 3, chosen ? tint : hot ? Color(Sky) : Color(0x304564));
        ui.text(label[tab][i], a + width / 2, 280, 13, chosen || hot || scene.contrast ? 0xffffff : 0xb3d0ed,
                true, 1, width - 6);
    }
}
void productionCards(float l) {
    groupBar(l);
    const auto &cards = currentCards();
    const auto &p = g.players[me()];
    // Two roomy columns for smaller groups. Larger groups fit on one screen
    // even at 960x640 and maximum interface scale.
    const int cols = cards.size() <= 8 ? 2 : 3;
    float stride = 240.f / cols, cw = stride - 4;
    int rows = std::max(1, (int(cards.size()) + cols - 1) / cols);
    float row = std::min(cols == 2 ? 116.f : 91.f, (h - 166 - 313) / rows);
    float ch = row - 5;
    for (int j = 0; j < int(cards.size()); ++j) {
        int k = cards[j];
        const auto &info = p.item(k);
        const auto missing = g.requirement(me(), k);
        auto &orders = cardOrders[info.slot];
        const Job *job = orders.job < 0 ? nullptr : &jobs[orders.job];
        const bool queued = orders.total || job;
        auto state = job ? jobStatus(*job) : Status{"Queued", Sky};
        float a = l + 14 + (j % cols) * stride, t = 313 + (j / cols) * row;
        bool hot = over(a, t, cw, ch), active = scene.ghost == k || queued;
        buttons.push_back({a, t, cw, ch, Buy, k});
        bool locked = missing && !queued;
        Color tint(fleetLight(p.faction));
        Color accent = queued             ? Color(state.color)
                       : scene.ghost == k ? Color(0xffcb38)
                       : hot              ? Color(0x97f6ff)
                                          : tint;
        // A lit display well and a solid nameplate. The mesh is rendered into a
        // transparent texture once per paint scheme for the grid.
        float cx = a + cw / 2, base = t + ch - 22;
        float lift = hot && !scene.reduceMotion ? 2.f : 0.f;
        float f = locked ? .48f : hot ? 1.f : .83f;
        ui.rect(a, t + 2, cw, ch, 0x01040b);
        ramp(a, t, cw, ch,
             active || hot ? accent
             : locked      ? Color(0x47637e)
                           : tint.lit(.86f),
             active || hot ? accent : Color(0x334963));
        ramp(a + 1, t + 1, cw - 2, ch - 2, 0x07152e, tint.lit(.61f * f));
        glow(cx, base - (ch - 22) * .41f, cw * .48f, (ch - 22) * .47f, tint.alpha(.92f * f));
        float ph = std::min((ch - 22) * (info.site() ? .93f : .975f), cw * .72f) * (1.f + lift * .024f);
        // Leave the upper-right price corner clear of helmets.
        float modelX = cx;
        if (cols == 3 && info.infantry()) {
            modelX -= 7;
            ph *= .93f;
        }
        float pw = ph * 4 / 3;
        glow(modelX, base - 6, pw * .42f, 6, Color(0x010415, .95f));
        ui.portrait(scene.portraits.at(me() * CardLimit + info.slot), modelX - pw / 2,
                    t + (info.site() ? 1 : 3) + (ch - 22 - ph) / 2 - lift, pw, ph, locked && !scene.contrast);
        ramp(a + 1, base, cw - 2, 21,
             active ? Color(0x174353)
             : hot  ? Color(0x104a7e)
                    : Color(0x142b46),
             0x040d1e);
        ui.rect(a + 1, base, cw - 2, 1, accent.alpha(.59f));
        string tag = job ? job->percent() : queued ? "Wait" : to_string(info.cost);
        if (job && !job->id && p.finished())
            tag = "Place";
        else if (job && state.label == "Paused")
            tag = "Paused";
        Color ink = queued                 ? accent
                    : locked               ? Color(0xbcd2e4)
                    : p.money >= info.cost ? Color(0xffdd4a)
                                           : Color(0xff8065);
        float tw = std::min(cw - 25, 7.f + float(tag.size()) * (cols == 2 ? 9.f : 8.f));
        ui.rect(a + cw - 1 - tw, t + 1, tw, 15, Color(0x020b1c, .91f));
        ui.text(tag, a + cw - 4, t + 1, cols == 2 ? 13 : 12, ink, true, 2, tw - 4);
        if (orders.total) {
            string amount = "×" + to_string(orders.total);
            float width = std::min(cw - tw - 2, 6.f + (amount.size() - 1) * 8.f);
            ui.rect(a + 1, t + 1, width, 17, accent);
            ui.text(amount, a + 1 + width / 2, t + 2, 12, Shade, true, 1, width - 3);
        } else if (locked) {
            ui.rect(a + 1, t + 1, 18, 17, Color(Shade, .95f));
            ui.outline(a + 7, t + 4, 6, 7, 0xd5e5f5);
            ui.rect(a + 5, t + 9, 10, 6, 0xd5e5f5);
            ui.rect(a + 9, t + 10, 2, 3, Shade);
        } else if (cols == 2 && !job) {
            auto duration = to_string((info.build + Hz - 1) / Hz) + "s";
            ui.rect(a + 1, t + 1, 27, 16, Color(Shade, .85f));
            ui.text(duration, a + 14, t + 2, 11, 0xaff7ff, true, 1, 23);
        }
        ui.text(info.name, cx, base + (job ? 0 : 2), cols == 3 ? 12 : 13,
                active                      ? accent
                : locked && !scene.contrast ? Color(0xbed3e8)
                                            : Color(0xffffff),
                true, 1, cw - 5);
        if (active || hot) {
            ui.outline(a, t, cw, ch, accent);
            ui.rect(a, t, 13, 2, accent);
            ui.rect(a + cw - 13, t + ch - 2, 13, 2, accent);
        }
        if (job)
            meter(a + 1, t + ch - 5, cw - 2, 4, job->fraction(), accent);
    }
}
void purchasePreview() {
    if (tab > 1 || mapOpen || x < w - sidebar)
        return;
    // Draw above the selection panel at small sizes. Keep the caption area clear.
    for (const auto &button : buttons)
        if (button.action == Buy && button.contains(x, y)) {
            cardDetails(button.param, w - sidebar, button.y, g.requirement(me(), button.param));
            return;
        }
}
void cardDetails(int k, float l, float t, const char *missing) {
    const auto &p = g.players[me()];
    const auto &info = p.item(k);
    string desc = missing ? (string(missing) == "Limit reached" ? missing : string("Requires ") + missing)
                          : specialty(info);
    bool depot = info.role == Depot;
    float height = depot ? 203 : info.damage ? 312 : 159;
    float tip = l - 402, bottom = h - (tip < 458 ? 207 : 21);
    if (clock < messageEnd && !message.empty())
        bottom = std::min(bottom, captionTop() - 52);
    else if (captions && logbook.until > g.tick)
        bottom = std::min(bottom, captionTop() - 8);
    float ty = std::min(t, bottom - height);
    Color tint(fleetLight(p.faction));
    bevel(tip - 2, ty + 3, 392, height + 2, 9, Color(Shade, .68f), Color(Shade, .26f));
    bevel(tip - 1, ty - 1, 390, height + 2, 8, tint, 0x1d4266);
    bevel(tip, ty, 388, height, 8, 0x123256, 0x030f22);
    // Only the inspected design needs a live draw. Keep the whole card grid cached.
    float centerX = tip + 309, centerY = ty + 56;
    glow(centerX, centerY, 78, 53, tint.alpha(.58f));
    glow(centerX, ty + 101, 66, 9, Color(0x01071a, .85f));
    ui.flush();
    scene.showcase(info.slot, me(), centerX, centerY, 62, false);
    ui.text(info.name, tip + 15, ty + 11, 18, Light, true, 0, 222);
    bool refit = info.site() && info.ability == Refit;
    ui.text(refit ? "Refit trains units at rank 1" : specialty(info), tip + 15, ty + 38, 14,
            0x83e7ff, false, 0, 222);
    string detail = to_string(info.hp) + " HP";
    if (info.watts)
        detail += "    " + to_string(info.watts) + " grid";
    if (info.seats)
        detail += "    " + to_string(info.seats) + " seats";
    ui.text(detail, tip + 15, ty + 62, 13, Light, false, 0, 225);
    ui.text(armament(info) + (info.damage ? "" : "   /   Unarmed"), tip + 15, ty + 85, 13, Sky, true, 0, 224);
    if (depot) {
        text("Expand onto scouted ground within 14 cells", tip + 15, ty + 108, 13, Light);
        text("of your base and 6 of a crystal deposit.", tip + 15, ty + 128, 13, Light);
    } else if (info.damage) {
        weaponStrip(tip + 11, ty + 109, 366, info, baseCycle(g, me(), info), info.range, false);
        damageTable(info, tip + 15, ty + 149, 358);
    }
    ui.text(missing       ? desc
            : info.site() ? "Construction"
                          : string("From ") + p.item(info.producer).name,
            tip + 15, ty + height - 50, 13, missing ? Gold : Dim, true, 0, 356);
    const auto &orders = cardOrders[info.slot];
    string last = to_string(info.cost) + " credits    " + to_string((info.build + Hz - 1) / Hz) + "s";
    if (orders.total)
        last += "    " + to_string(orders.total) + " ordered";
    if (orders.job >= 0) {
        auto &job = jobs[orders.job];
        last += "    " + jobStatus(job).label + "  " + job.percent();
    }
    ui.text(last, tip + 15, ty + height - 28, 13, Light, true, 0, 356);
}
