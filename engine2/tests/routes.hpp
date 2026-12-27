#pragma once
#include "campaign.hpp"
#include <iostream>
#include <stdexcept>

namespace tide {
// Shared by the headless and client playthroughs. Call before World::step,
// including tick zero. The commander reads the same goals a player sees and
// uses only ordinary orders. Purchases may be refused for lack of credits.
inline void campaignOrders(World &g, const Campaign &c) {
    if (g.tick % Hz || c.result >= 0)
        return;
    const int s = g.tick / Hz, phase = (g.tick - c.since) / Hz;
    auto owned = [&](int kind) { return g.closest(0, kind, g.map.home[0]); };
    auto order = [&](Order o) {
        if (!g.command(0, o)) {
            std::cerr << c.chapter << " at " << s << "s rejected " << o.verb << " " << o.who << " " << o.at
                      << " " << o.arg << "\n";
            throw std::runtime_error("Commander order rejected");
        }
    };
    auto train = [&](int producer, int type, int n = 1) {
        while (n-- > 0)
            if (int id = owned(producer))
                g.command(0, {Train, id, 0, type});
    };
    auto rally = [&](int producer, int x, int y) {
        if (int id = owned(producer))
            g.command(0, {Rally, id, cell(x, y)});
    };
    auto advance = [&](int x, int y, int verb = Sweep, int layer = Tank, int from = 0, int to = Width) {
        std::vector<int> group;
        for (const auto &[id, e] : g.units) {
            int own = e.kind == Boat || e.kind == Jet ? e.kind : Tank;
            if (e.side == 0 && e.ready() && !e.building() && e.stats().damage && own == layer &&
                cx(e.pos()) >= from && cx(e.pos()) < to)
                group.push_back(id);
        }
        for (auto o : g.formation(0, group, cell(x, y), verb))
            g.command(0, o);
    };
    auto capture = [&](int site) {
        auto e = g.find(site);
        if (e && owned(Tech) && g.visible(0, *e))
            g.command(0, {Capture, owned(Tech), 0, site});
    };
    // Order a structure, then place it as soon as the card fills.
    auto construct = [&](int kind, std::initializer_list<int> places) {
        auto &p = g.players[0];
        if (p.finished()) {
            for (int at : places)
                if (g.command(0, {Build, 0, at, p.plan}))
                    return;
        } else if (p.plan < 0)
            g.command(0, {Commission, 0, 0, kind});
    };
    switch (c.chapter) {
    case Campaign::LowWater:
        if (s == 3)
            advance(27, 18, Move);
        if (c.stage == 1 && phase == 2)
            advance(34, 21);
        if (c.stage == 2 && phase % 15 == 2)
            advance(45, 21);
        if (c.stage == 3 && phase % 8 == 1) {
            if (phase < 6)
                order({Move, owned(Tech), cell(47, 20)});
            capture(c.site(0));
        }
        break;
    case Campaign::Foothold: {
        if (s == 5)
            order({Deploy, owned(Rig)});
        if (c.stage == 1)
            construct(Reactor, {cell(15, 19), cell(16, 26)});
        if (c.stage == 2)
            construct(Depot, {cell(9, 18), cell(8, 27)});
        if (c.stage == 4)
            construct(Camp, {cell(17, 19), cell(17, 27), cell(16, 26)});
        if (c.stage == 5 && phase == 2) {
            rally(Camp, 22, 23);
            train(Camp, 200, 5);
        }
        if (c.stage == 6 && phase == 1)
            advance(22, 23);
        if (c.stage == 7) {
            if (!owned(Mill))
                construct(Mill, {cell(12, 18), cell(12, 28), cell(16, 28)});
            else {
                rally(Mill, 23, 23);
                if (phase % 12 == 0)
                    train(Mill, Tank, 2);
            }
            if (phase % 100 == 95)
                advance(43, 23);
            if (phase % 100 == 40 && phase > 100)
                advance(46, 26);
            if (phase > 150 && phase % 20 == 0)
                for (int n : {0, 1})
                    if (auto e = g.find(c.site(n)); e && g.visible(0, *e)) {
                        for (const auto &[id, u] : g.units)
                            if (!u.side && u.ready() && !u.building() && u.stats().damage)
                                g.command(0, {Attack, id, 0, c.site(n)});
                        break;
                    }
        }
        break;
    }
    case Campaign::HarborWatch:
        if (s == 0) {
            train(Depot, Miner);
            rally(Mill, 14, 15);
            rally(Pier, 20, 5);
            train(Mill, Tank, 2);
            train(Pier, Boat, 3);
        }
        if (s && s % 45 == 0)
            train(Mill, Tank, 2);
        if (s && s % 70 == 0)
            train(Pier, Boat);
        if (s == 20)
            advance(38, 10, Sweep, Tank, 20);
        if (!c.stage && s > 30 && s % 15 == 0) {
            advance(38, 10, Sweep, Tank, 20);
            advance(33, 5, Sweep, Boat);
        }
        if (c.stage == 1 && phase == 3)
            advance(34, 4, Sweep, Boat);
        if (c.stage == 2 && phase == 1) {
            advance(30, 14, Sweep, Tank, 10);
            rally(Mill, 28, 14);
        }
        break;
    case Campaign::CinderPass:
        if (s == 5) {
            train(Depot, Miner);
            rally(Mill, 23, 21);
            train(Mill, Tank, 3);
            train(Mill, 99);
        }
        if (s > 5 && s % 30 == 0) {
            train(Mill, Tank, 2);
            train(Mill, 99);
        }
        if (s == 75 || s == 100)
            advance(35, 10);
        if (c.stage && phase > 130 && phase % 45 == 0)
            advance(35, 33);
        break;
    case Campaign::DeadAir:
        if (s == 5) {
            train(Depot, Miner);
            order({Move, owned(Tech), cell(23, 14)});
            for (const auto &[id, e] : g.units)
                if (!e.side && (e.skin == 262 || e.skin == 263))
                    order({Sweep, id, cell(24, 14)});
        }
        if (!c.stage && s >= 20 && s % 6 == 2)
            capture(c.site(0));
        if (s % 40 == 8) {
            rally(Mill, 32, 21);
            train(Mill, Tank, 2);
            train(Mill, Heavy);
        }
        if (s % 40 == 28)
            advance(33, 18, Sweep, Tank, 14);
        break;
    case Campaign::CommonFrequency:
        if (s == 4) {
            train(Depot, Miner, 2);
            rally(Mill, 20, 31);
            train(Mill, Tank, 4);
            rally(Pad, 42, 29);
            train(Pad, 168, 2);
        }
        if (s > 4 && s % 40 == 0) {
            train(Mill, Tank, 3);
            train(Pad, 168);
        }
        // Pull the reserve back to the station between pushes.
        if (s >= 100 && s % 60 == 40) {
            int x = c.goals(g)[1].done ? 49 : 14;
            advance(x, 17);
            advance(x, 14, Sweep, Jet);
        }
        if (s % 60 == 10 && s > 10)
            advance(31, 28);
        break;
    case Campaign::TheLight:
        if (s == 4) {
            train(Depot, Miner, 2);
            rally(Mill, 18, 33);
            rally(Pier, 25, 19);
            train(Mill, Tank, 3);
            train(Pier, Boat, 2);
        }
        if (s > 4 && s % 40 == 0) {
            train(Mill, Tank, 2);
            train(Mill, Heavy);
            train(Pier, Boat);
        }
        if (s == 45 || s == 110)
            advance(38, 17, Sweep, Boat);
        if (s >= 70 && s % 40 == 30) {
            auto goals = c.goals(g);
            if (!goals[0].done)
                advance(40, 36);
            else if (!goals[1].done || !goals[2].done)
                advance(48, 19);
            else
                advance(52, 18);
        }
        if (c.stage && phase % 10 == 0) {
            if (!owned(Tech))
                train(Camp, 203);
            else if (auto e = g.find(owned(Tech)); cx(e->pos()) < 40)
                g.command(0, {Move, e->id, cell(51, 18)});
            else
                capture(c.site(0));
        }
        break;
    }
}
} // namespace tide
