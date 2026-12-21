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
void productionStrip(float l, float top) {
    float a = l + 14;
    if (shownJob < 0) {
        ui.rect(a, top, 236, 1, Edge);
        text(!g.players[me()].powered() ? "LOW POWER" : "PRODUCTION IDLE", a + 2, top + 11, 12,
             !g.players[me()].powered() ? Gold : Dim, true);
        text(tab == 1   ? "Shift-click to queue five"
             : tab == 0 ? "Select a structure to build"
                        : "Select a support ability",
             a + 2, top + 32, 14, Light);
        return;
    }
    auto &p = g.players[me()];
    const auto &job = jobs[shownJob];
    auto state = jobStatus(job);
    float width = jobs.size() > 1 ? 171 : 236;
    bool hot = over(a, top, width, 62);
    ui.rect(a, top, 236, 62, hot ? 0x1d4051 : Deck);
    ui.rect(a, top, 3, 62, state.color);
    buttons.push_back({a, top, width, 62, FocusProduction, job.id});
    string label = state.label;
    if (job.quantity > 1)
        label += "   +" + to_string(job.quantity - 1) + " waiting";
    ui.text(label, a + 10, top + 5, 12, state.color, true, 0, width - 16);
    ui.text(p.item(job.key).name, a + 10, top + 22, 16, Light, true, 0, width - 66);
    text(job.percent(), a + width - 8, top + 23, 14, state.color, true, 2);
    ui.rect(a + 10, top + 48, width - 18, 6, 0x081521);
    ui.rect(a + 10, top + 48, (width - 18) * job.fraction(), 6, state.color);
    if (jobs.size() > 1) {
        int next = (shownJob + 1) % int(jobs.size());
        auto title = to_string(shownJob + 1) + "/" + to_string(jobs.size()) + " ›";
        bool hover = over(a + 173, top, 63, 62);
        ui.rect(a + 173, top, 63, 62, hover ? 0x28516b : 0x173246);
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
        ui.rect(a, 273, width, 32, chosen ? 0x193c48 : hot ? 0x1e3949 : Shade);
        ui.rect(a, 303, width, 2, chosen ? Teal : hot ? Sky : Edge);
        ui.text(label[tab][i], a + width / 2, 280, 13, chosen ? Teal : hot ? Light : Dim, true, 1, width - 6);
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
    float row = std::min(86.f, (h - 166 - 313) / 4);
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
        unsigned accent = queued ? state.color : Teal;
        ui.rect(a, t, cw, ch, hot ? 0x24485e : active ? 0x163b44 : Deck);
        float ph = ch - 22, pw = std::min(cw - 4, ph * 4 / 3);
        if (cols == 2)
            pw = std::min(pw, 62.f);
        ui.portrait(scene.portraits.at(me() * CardLimit + info.slot), a + (cols == 2 ? 2 : (cw - pw) / 2),
                    t + 1, pw, ph, missing && !queued);
        string tag = job ? job->percent() : queued ? "Queued" : to_string(info.cost);
        unsigned ink = queued ? accent : missing ? Dim : p.money >= info.cost ? Gold : Red;
        if (cols == 3) {
            float tw = std::min(43.f, 10.f + tag.size() * 8);
            ui.rect(a + cw - tw - 1, t + 1, tw, 16, Color(Shade, .91f));
            ui.text(tag, a + cw - 5, t + 2, 12, ink, true, 2, tw - 6);
        } else {
            ui.text(tag, a + cw - 6, t + 5, 14, ink, true, 2, 44);
            string sub = job                  ? (job->id == 0 && p.finished() ? "Place" : state.label)
                         : missing && !queued ? "LOCK"
                                              : to_string((info.build + Hz - 1) / Hz) + "s";
            ui.text(sub, a + cw - 6, t + ph - 17, 11, queued ? accent : missing ? Dim : Sky, true, 2, 45);
        }
        if (orders.total) {
            auto amount = "×" + to_string(orders.total);
            float width = std::min(30.f, 6.f + (amount.size() - 1) * 8);
            ui.rect(a + 1, t + 1, width, 17, accent);
            ui.text(amount, a + 1 + width / 2, t + 2, 12, Shade, true, 1, width - 3);
        } else if (cols == 3 && missing && !job) {
            ui.rect(a + 2, t + 2, 17, 16, Shade);
            ui.outline(a + 8, t + 5, 5, 6, Dim);
            ui.rect(a + 6, t + 9, 9, 6, Dim);
        }
        ui.text(info.name, a + cw / 2, t + ch - 21, cols == 3 ? 12 : 13,
                active    ? accent
                : missing ? Dim
                          : Light,
                true, 1, cw - 5);
        if (active || hot)
            ui.outline(a, t, cw, ch, active ? accent : Sky);
        if (job) {
            ui.rect(a + 1, t + ch - 5, cw - 2, 4, 0x07151d);
            ui.rect(a + 1, t + ch - 5, (cw - 2) * job->fraction(), 4, accent);
        }
        if (hot)
            cardDetails(k, l, t, missing);
    }
}
void cardDetails(int k, float l, float t, const char *missing) {
    const auto &p = g.players[me()];
    const auto &info = p.item(k);
    string desc = missing ? (string(missing) == "Limit reached" ? missing : string("Requires ") + missing)
                          : specialty(info);
    bool depot = info.role == Depot;
    float tip = l - 344, ty = std::min(t, h - 305), height = depot ? 203 : info.damage ? 183 : 159;
    ui.rect(tip, ty, 330, height, Color(Shade, .985));
    ui.rect(tip, ty, 3, height, Teal);
    text(info.name, tip + 15, ty + 11, 18, Light, true);
    text(specialty(info), tip + 15, ty + 38, 14, Teal);
    string detail = to_string(info.hp) + " HP";
    if (info.damage)
        detail += "    " + to_string(info.damage) + " hit    " + to_string(info.range) + " range";
    if (info.watts)
        detail += "    " + to_string(info.watts) + " grid";
    if (info.seats)
        detail += "    " + to_string(info.seats) + " seats";
    text(detail, tip + 15, ty + 62, 13, Light);
    text(armament(info), tip + 15, ty + 85, 13, Sky, true);
    if (depot) {
        text("Expand onto scouted ground within 14 cells", tip + 15, ty + 108, 13, Light);
        text("of your base and 6 of a crystal deposit.", tip + 15, ty + 128, 13, Light);
    } else if (info.damage)
        text(counterText(info), tip + 15, ty + 108, 13, Teal, true);
    text(missing       ? desc
         : info.site() ? "Construction"
                       : string("From ") + p.item(info.producer).name,
         tip + 15, ty + height - 50, 13, missing ? Gold : Dim, true);
    const auto &orders = cardOrders[info.slot];
    string last = to_string(info.cost) + " credits    " + to_string((info.build + Hz - 1) / Hz) + "s";
    if (orders.total)
        last += "    " + to_string(orders.total) + " ordered";
    if (orders.job >= 0) {
        auto &job = jobs[orders.job];
        last += "    " + jobStatus(job).label + "  " + job.percent();
    }
    ui.text(last, tip + 15, ty + height - 28, 13, Light, true, 0, 300);
}
