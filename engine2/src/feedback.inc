// Client observations only. Signals are local to the player, never serialized as orders.
using S = Sound;
struct Dispatch {
    int at, priority, stamp;
    string label;
    bool success;
};
struct Observed {
    int hp = 0, work = 0, queue = 0, air = 0, extended = 0, kind = -1;
};
struct FieldLog {
    std::vector<Dispatch> feed;
    size_t cursor = 0;
    int scan = -Hz, lastThreat = -20 * Hz;
    std::map<int, Observed> units;
    std::array<int, CardLimit> losses{};
    int hotUntil = 0, lastIncome = -1, incomeGap = -1, banked = 0, previous = 0;
    int firstRaid = -1, lastApproach = -1, lastTarget = -1, lastShotTick = -1, hqKiller = -1,
        lastRadio = -100;
    bool powered = true, readyToPlace = false, rallied = false, hadIncome = false;
    bool constructionPending = false;
    string subtitle;
    int until = 0;
} logbook;
Campaign mission;
bool guidance = true, captions = true;
void dispatch(string title, int at, int urgency, int soundId, int cooldown = 6) {
    if (!valid(at))
        return;
    auto &f = logbook.feed;
    // Follow a damaged squad as it moves, while preserving simultaneous attacks on separate sites.
    auto same = [&](const Dispatch &item) {
        return item.label == title &&
               (item.at == at || (title.find(" taking damage") != string::npos && dist2(at, item.at) <= 16));
    };
    for (auto &item : f)
        if (same(item) && g.tick - item.stamp < cooldown * Hz) {
            item.at = at;
            return;
        }
    f.erase(std::remove_if(f.begin(), f.end(), same), f.end());
    auto it = std::find_if(f.begin(), f.end(), [&](auto &a) { return a.priority <= urgency; });
    f.insert(it, {at, urgency, g.tick, title, soundId == S::Complete});
    logbook.cursor = 0;
    if (f.size() > 5)
        f.pop_back();
    if (soundId >= 0)
        sound.cue(soundId, S::Alerts, urgency >= 2 ? .84f : .46f, 0, .52f);
}
void dismissAlert(const string &label) {
    auto &f = logbook.feed;
    f.erase(std::remove_if(f.begin(), f.end(), [&](auto &a) { return a.label == label; }), f.end());
}
void visitPing(int pos) {
    if (!valid(pos))
        return;
    auto loc = center(pos);
    scene.cam.x = loc.x;
    scene.cam.y = loc.y;
    scene.cam.clamp();
    scene.signal = pos;
    scene.signalTime = scene.time;
    velX = velY = 0;
    standings = false;
}
void radio(int cue) {
    static const char *words[] = {"Blue Two, standing by.", "Crew ready.",
                                  "Rolling out.",           "Taking the flank.",
                                  "Target marked.",         "Gunner, fire!",
                                  "We lost a track!",       "Sector clear.",
                                  "Rifle team, ready.",     "Eyes up.",
                                  "On the move.",           "Crossing now.",
                                  "Taking cover.",          "Contact, left!",
                                  "Pin them down!",         "Area secure.",
                                  "Kestrel, checking in.",  "Cleared for takeoff.",
                                  "Heading east.",          "Above the coast.",
                                  "Target in sight.",       "Starting my run.",
                                  "Breaking away!",         "Returning to base."};
    static constexpr const char *calls[] = {
#include "calls.inc"
    };
    static_assert(std::size(calls) == S::Story - S::FleetCalls);
    if (logbook.constructionPending || cue < S::TankSelect || cue >= S::Story ||
        g.tick < logbook.lastRadio + Hz)
        return;
    if (sound.on && sound.levels[S::Radio] && sound.dev && sound.samples[cue].size() &&
        !sound.cue(cue, S::Radio, .9f, 0, .75f))
        return;
    logbook.lastRadio = g.tick;
    logbook.subtitle = cue < S::FleetCalls ? words[cue - S::TankSelect] : calls[cue - S::FleetCalls];
    logbook.until = g.tick + 2 * Hz;
}
void acknowledge(const Entity &e, int verb, int at) {
    if (e.side != me() || e.building() || !e.ready() || g.tick < logbook.lastRadio + Hz / 2)
        return;
    bool attack = verb == Attack || verb == Sweep, pick = verb == -1;
    bool work = verb == Capture || verb == Harvest || verb == Deploy || verb == Unload;
    if (!pick && !attack && !work && verb != Move && verb != ReturnToBase && verb != Stop && verb != Board)
        return;
    int fleet = g.players[me()].faction;
    if (fleet != Azure || (e.skin != 100 && e.skin != 200 && e.skin != 170)) {
        int role = e.kind == Scout                     ? 0
                   : e.kind == Tank || e.kind == Heavy ? 1
                   : e.kind == Jet                     ? 2
                   : e.kind == Boat                    ? 3
                   : e.kind == Tech                    ? 4
                   : e.kind == Miner                   ? 5
                   : e.kind == Rig                     ? 6
                                                       : 7;
        int verbIndex = pick                                     ? 0
                        : (verb == ReturnToBase || verb == Stop) ? 3
                        : (work || (attack && e.stats().damage)) ? 2
                                                                 : 1;
        if (e.kind == Jet && !e.fixedWing() && verb == Stop)
            verbIndex = 0;
        radio(S::FleetCalls + fleet * 32 + role * 4 + verbIndex);
        return;
    }
    // Keep airborne calls out of ground orders and don't announce a false compass heading.
    if (e.kind == Jet && e.fixedWing()) {
        if (pick && e.skin == 170)
            radio(S::PilotSelect);
        else if (pick)
            sound.cue(S::Fleet0 + g.players[me()].faction, S::Alerts, .38f);
        else if (verb == ReturnToBase || verb == Stop)
            radio(S::PilotReturn);
        else if (attack)
            radio(e.air ? (verb == Attack ? S::PilotTarget : S::PilotAttack) : S::PilotReady);
        else if (!e.air)
            radio(S::PilotReady);
        else if (valid(at) && cx(at) > cx(e.pos()) + std::abs(cy(at) - cy(e.pos())))
            radio(S::PilotEast);
        else if (g.map.tile[e.pos()] == Water || g.map.tile[e.pos()] == Sand)
            radio(S::PilotCoast);
        else
            sound.cue(S::Fleet0 + g.players[me()].faction, S::Alerts, .38f);
    } else if (e.kind == Scout)
        radio(pick ? S::TeamSelect : attack ? S::TeamAttack : verb == Stop ? S::TeamAlert : S::TeamMove);
    else if ((e.kind == Tank || e.kind == Heavy) && e.stats().damage)
        radio(pick           ? (e.skin == 100 ? S::TankSelect : S::TankReady)
              : attack       ? S::TankTarget
              : verb == Stop ? S::TankReady
                             : S::TankMove);
    else
        sound.cue(S::Fleet0 + g.players[me()].faction, S::Alerts, .38f);
}
void beginWatch() {
    logbook = FieldLog{};
    mission = Campaign{};
    sound.reset();
    auto &p = g.players[me()];
    logbook.previous = g.tick;
    logbook.banked = p.banked;
    logbook.readyToPlace = p.finished();
    logbook.powered = p.powered();
    logbook.hadIncome = p.banked > 0;
    if (logbook.hadIncome)
        logbook.lastIncome = g.tick;
    for (auto &[id, e] : g.units)
        if (e.side == me()) {
            logbook.units[id] = {e.hp, e.work, int(e.queue.size()), e.air, e.extend, e.kind};
            if (e.rally >= 0)
                logbook.rallied = true;
        }
}
void watchBattle() {
    auto &l = logbook;
    int delta = g.tick - l.previous;
    if (delta <= 0)
        return;
    movementFeedback(l.previous);
    l.previous = g.tick;
    auto &p = g.players[me()];
    // Warn once per approach. Only current, visible contacts can produce a
    // bearing. Prefer attackers in range of the economy over distant scouts.
    if (page == Game && g.map.advanced && !watching() && g.tick - l.scan >= Hz &&
        g.tick - l.lastThreat >= 12 * Hz) {
        l.scan = g.tick;
        int score = -1, from = -1, at = -1;
        string threat;
        std::vector<const Entity *> critical;
        for (auto &[id, site] : g.units)
            if (site.side == me() && (site.kind == Hub || site.kind == Depot || site.kind == Rig) &&
                !site.carrier)
                critical.push_back(&site);
        for (auto &[id, u] : g.units) {
            if (g.allied(me(), u.side) || u.carrier || u.building() || !u.stats().damage ||
                !g.visible(me(), u))
                continue;
            for (auto site : critical) {
                int d = dist2(site->pos(), u.pos()), range = std::min(16, u.reach() + 5);
                if (d > range * range || !g.canHit(u, *site))
                    continue;
                int risk = (u.focus == site->id ? 500 : 0) + range * range - d;
                if (risk <= score)
                    continue;
                score = risk;
                at = site->pos();
                from = u.pos();
                threat = u.kind == Jet ? "Air raid" : u.kind == Boat ? "Naval threat" : "Raid";
            }
        }
        if (score >= 0) {
            l.lastThreat = g.tick;
            dispatch(threat + "    /    " + incomingFrom(from, at), at, 2, S::Warning, 12);
        }
    }
    auto audible = [&](int x, int y, int cue, float gain, float gap) {
        int pos = cell(x / U, y / U);
        if (!valid(pos) || p.sight[pos] != 2)
            return;
        auto q = scene.cam.screen({float(x) / U, float(y) / U, 0});
        float pan = 2 * q.x / std::max(1.f, w - sidebar) - 1, dy = 2 * q.y / std::max(1.f, h) - 1;
        float d = pan * pan + dy * dy;
        if (d > 5)
            return;
        sound.cue(cue, S::Battle, gain / (1 + .52f * d), pan * .81f, gap, 1 + .021f * ((g.tick % 5) - 2));
    };
    l.feed.erase(std::remove_if(l.feed.begin(), l.feed.end(),
                                [&](auto &a) { return g.tick - a.stamp > Hz * (a.priority >= 2 ? 12 : 6); }),
                 l.feed.end());
    for (auto &s : g.shots)
        if (s.total - s.life <= delta && s.total - s.life > 0) {
            int pos = cell(s.x / U, s.y / U);
            if (!valid(pos) || p.sight[pos] != 2)
                continue;
            std::string_view weapon =
                s.sourceSlot > 0 && s.sourceSlot < CardLimit ? weaponName(spec[s.sourceSlot]) : "";
            int cue =
                weapon == "Melee" || weapon == "Intrusion" ? S::Impact
                : s.missile() || weapon == "Missile" || weapon == "Sea lance" || weapon == "Arc" ||
                        weapon == "Pulse" || s.kind == Array || s.kind == Pad
                    ? S::Rocket
                : weapon == "Rifle" || weapon == "Autocannon" || weapon == "Flak" || weapon == "Precision"
                    ? S::Rifle
                    : S::MainGun;
            auto victim = g.find(s.target);
            if (victim && victim->side == me() && !g.allied(s.side, me())) {
                l.lastApproach = pos;
                l.lastTarget = victim->pos();
                l.lastShotTick = g.tick;
            }
            audible(s.x, s.y, cue, cue == S::MainGun ? .69f : .47f, .102f);
            if (s.side == me() || (victim && victim->side == me()))
                l.hotUntil = g.tick + Hz * 8;
            if (s.side == me() && selection().count(s.shooter) && g.tick - l.lastRadio > Hz * 5) {
                if (s.sourceSlot == 100 && cue == S::MainGun)
                    radio(S::TankFire);
                if (s.sourceSlot == 170)
                    radio(S::PilotAttack);
            }
        }
    for (auto &f : g.effects)
        if (f.age < delta) {
            int at = cell(f.x / U, f.y / U);
            if (!valid(at))
                continue;
            if (f.type == 1 || f.type == 5) {
                audible(f.x, f.y, f.type == 5 ? S::Blast : S::Wreck, .76f, .24f);
                if (f.owner == me() && f.slot > 0 && f.slot < CardLimit) {
                    auto &loss = spec[f.slot];
                    if (loss.role >= 0 && loss.role < KindCount)
                        ++l.losses[f.slot];
                    if (loss.role == Hub)
                        l.hqKiller = f.lethalSlot;
                    if (f.type == 5) {
                        auto &feed = l.feed;
                        feed.erase(
                            std::remove_if(feed.begin(), feed.end(), [&](auto &a) { return a.at == at; }),
                            feed.end());
                        dispatch(string(loss.name) + " lost", at, 3, S::Warning);
                    }
                }
            } else if (f.type >= 6)
                audible(f.x, f.y, S::Blast, 1.f, .35f);
            else if (f.type == 0 || f.type == 4)
                audible(f.x, f.y, S::Impact, .29f, .105f);
        }
    // In Expedition the player needs the call when the plan can be placed.
    // The subsequent placement animation must not repeat the same line.
    if (p.finished() && !l.readyToPlace) {
        dispatch(string(p.item(p.plan).name) + " ready to place", g.map.home[me()], 1, S::Complete);
        l.constructionPending = true;
    }
    if (!p.finished() && l.readyToPlace) {
        auto &feed = l.feed;
        feed.erase(std::remove_if(feed.begin(), feed.end(),
                                  [](auto &a) { return a.label.find(" ready to place") != string::npos; }),
                   feed.end());
    }
    l.readyToPlace = p.finished();
    if (!p.powered() && l.powered)
        dispatch("Low power   /   Build a generator", g.map.home[me()], 2, S::Offline);
    if (p.powered() && !l.powered)
        dismissAlert("Low power   /   Build a generator");
    l.powered = p.powered();
    if (p.banked > l.banked) {
        dismissAlert("Income stalled   /   Check miners");
        l.lastIncome = g.tick;
        l.banked = p.banked;
        l.hadIncome = true;
    }
    if (l.lastIncome >= 0 && g.tick - l.lastIncome > Hz * 45) {
        l.incomeGap = l.lastIncome;
        dispatch("Income stalled   /   Check miners", g.map.home[me()], 1, S::Standby);
        l.lastIncome = -1;
    }
    for (auto &[id, e] : g.units) {
        if (e.side != me())
            continue;
        auto &last = l.units[id];
        if (last.kind == e.kind && last.hp > e.hp && e.hp > 0 && !e.selling) {
            l.hotUntil = g.tick + Hz * 8;
            if (l.firstRaid < 0)
                l.firstRaid = g.tick;
            if (e.building() || e.kind == Miner || e.hp < e.stats().hp / 3)
                dispatch(string(e.stats().name) + (e.building() ? " under attack" : " taking damage"),
                         e.pos(), e.kind == Depot || e.kind == Hub ? 3 : 2, S::Warning, 8);
            if (e.skin == 200 && selection().count(id) && g.tick - l.lastRadio > 5 * Hz)
                radio(S::TeamCover);
        }
        if ((last.work > 0 && !e.work) || (!last.hp && e.release.tick >= 0 && !e.building())) {
            dispatch(string(e.stats().name) + " ready", e.pos(), 1, S::Complete);
            if (e.building() && (!g.map.landing || e.kind == Hub))
                l.constructionPending = true;
            if (e.skin == 100)
                radio(S::TankReady);
            if (e.skin == 170)
                radio(S::PilotSelect);
            if (e.skin == 200)
                radio(S::TeamAlert);
            if (e.kind == Tank || e.kind == Heavy || e.kind == Miner)
                audible(e.x, e.y, S::Gate, .72f, .5f);
        }
        if (last.queue && !e.queue.size() &&
            (e.kind == Mill || e.kind == Camp || e.kind == Pier || e.kind == Pad))
            dispatch(string(e.stats().name) + " idle", e.pos(), 0, S::Standby, 20);
        if (e.kind == Jet && e.fixedWing() && last.hp) {
            if (!last.air && e.air)
                audible(e.x, e.y, S::Flyby, .7f, 1.25f);
            if (last.air > 0 && !e.air)
                dispatch(string(e.stats().name) + " landed", e.pos(), 1, S::Complete);
            if (e.skin == 170 && !last.extended && e.extend && selection().count(id))
                radio(S::PilotBreak);
        }
        last = {e.hp, e.work, int(e.queue.size()), e.air, e.extend, e.kind};
    }
    // Group simultaneous completions. Wait for the current voice to finish
    // without cutting it off or dropping the announcement. Muted players
    // still get a caption if enabled, with no backlog when unmuting.
    if (watching() || page != Game)
        l.constructionPending = false;
    if (l.constructionPending) {
        bool muted = !sound.on || !sound.levels[S::Radio] || !sound.dev ||
                     !sound.samples[S::Construction].size();
        if (muted || sound.cue(S::Construction, S::Radio, .95f)) {
            l.constructionPending = false;
            l.lastRadio = g.tick;
            l.subtitle = "Construction complete.";
            l.until = g.tick + 2 * Hz;
        }
    }
    if (g.tick % Hz == 0)
        for (auto it = l.units.begin(); it != l.units.end();) {
            auto e = g.find(it->first);
            if (!e || e->side != me())
                it = l.units.erase(it);
            else
                ++it;
        }
}
