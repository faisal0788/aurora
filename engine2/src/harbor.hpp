#pragma once
#include "sim.hpp"

namespace tide {
// The mission director issues regular, journaled orders. No extra simulation
// state is needed by the server or by a skirmish replay.
struct Harbor {
    static constexpr int sail = 6 * 60 * Hz, hold = 10 * 60 * Hz;
    static int battery() { return cell(40, 10); }
    static int harbor() { return cell(31, 5); }
    int refinery = 0, gun = 0, boats[2]{}, land = 0, sea = 0;
    bool delivered = false;
    int result = -1;
    bool active() const { return refinery != 0; }
    static Map map() {
        Map m = Map::coast();
        m.bots[0] = m.bots[1] = 0;
        auto lay = [&](int x, int y, int tile) {
            int p = cell(x, y);
            m.tile[p] = tile;
            m.amount[p] = 0;
        };
        // A working quay with a dredged channel, a rocky headland at the
        // eastern mouth, and a two-lane inland route behind the ridgeline.
        for (int x = 26; x <= 37; x++) {
            int edge = x == 27 || x == 34 ? 6 : 9;
            for (int y = 4; y <= 13; y++)
                lay(x, y, y < edge ? Water : y == edge ? Sand : y <= 11 ? Road : Grass);
        }
        for (int y = 10; y <= 31; y++)
            for (int x : {30, 31})
                lay(x, y, Road);
        for (int x = 12; x <= 51; x++)
            for (int y : {30, 31})
                lay(x, y, Road);
        for (int x = 37; x <= 43; x++)
            for (int y = 8; y <= 14; y++)
                lay(x, y, y == 8 ? Sand : y > 11 && x < 41 ? Rock : y == 10 ? Road : Grass);
        for (int x = 41; x <= 42; x++)
            for (int y = 10; y <= 16; y++)
                lay(x, y, Road);
        for (int x = 46; x <= 48; x++)
            for (int y = 19; y <= 21; y++)
                lay(x, y, Grass);
        for (int x = 14; x <= 16; x++)
            for (int y = 20; y <= 22; y++)
                lay(x, y, Grass);
        m.placements[cell(10, 5)] = {309, 0};
        m.placements[cell(4, 4)] = {160, 0};
        m.placements[cell(5, 5)] = {160, 0};
        m.placements[cell(15, 21)] = {301, 0};
        m.placements[cell(47, 20)] = {324, 1};
        m.placements[cell(53, 5)] = {336, 1};
        m.placements[battery()] = {338, 1};
        m.placements[cell(44, 10)] = {338, 1};
        m.placements[cell(43, 17)] = {327, 1};
        m.placements[cell(39, 16)] = {91, 1};
        m.placements[cell(40, 17)] = {201, 1};
        return m;
    }
    void identify(const World &initial) {
        *this = {};
        for (const auto &[id, e] : initial.units) {
            if (e.side == 0 && e.kind == Depot)
                refinery = id;
            if (e.side == 1 && e.pos() == battery())
                gun = id;
            if (e.side == 0 && e.skin == 160)
                boats[e.pos() == cell(4, 4) ? 0 : 1] = id;
            if (e.side == 1 && e.kind == Mill)
                land = id;
            if (e.side == 1 && e.kind == Pier)
                sea = id;
        }
    }

    bool friendly(const World &g, int id) const {
        auto e = g.find(id);
        return e && e->side == 0 && e->hp > 0;
    }

    bool silenced(const World &g) const {
        auto u = g.find(gun);
        return !u || u->side != 1;
    }

    int target(const World &g) const {
        if (!delivered && g.tick >= sail)
            for (int id : boats)
                if (friendly(g, id))
                    return g.find(id)->pos();
        if (!silenced(g) && g.tick >= sail / 2)
            return battery();
        return cell(7, 13);
    }

    void advance(World &g) {
        if (!active() || result >= 0)
            return;
        int t = g.tick;
        bool alive = false;
        for (int id : boats)
            if (friendly(g, id)) {
                alive = true;
                if (dist2(g.find(id)->pos(), harbor()) <= 6)
                    delivered = true;
            }
        if (!friendly(g, refinery) || (!alive && !delivered) || g.eliminated(0)) {
            result = 1;
            return;
        }
        if (g.winner >= 0) {
            result = g.won(0) ? 0 : 1;
            return;
        }
        if (delivered && silenced(g) && t >= hold) {
            result = 0;
            return;
        }
        // Ferry captains start together. Players can take over and reroute
        // them, or make the crossing early under escort.
        if (t == sail && !delivered)
            for (int i = 0; i < 2; ++i)
                if (friendly(g, boats[i]))
                    g.command(0, {Move, boats[i], cell(31, 4 + i)});
        if (t % Hz)
            return;
        int s = t / Hz;
        if (s % 55 == 23) {
            g.command(1, {Rally, land, cell(41, 17)});
            g.command(1, {Train, land, 0, Tank});
            if (s > 105)
                g.command(1, {Train, land, 0, Tank});
            if (s > 275)
                g.command(1, {Train, land, 0, Heavy});
        }
        // Stage a pair of Monitors while the convoy is mustering. They
        // contest the channel itself even if the coastal gun has fallen.
        if (s % 80 == 45 || t == sail - 30 * Hz) {
            g.command(1, {Rally, sea, cell(43, 4)});
            if (t == sail - 30 * Hz) {
                g.command(1, {Train, sea, 0, 153});
                g.command(1, {Train, sea, 0, 153});
            } else
                g.command(1, {Train, sea, 0, Boat});
        }
        bool ground = s % 55 == 46;
        bool intercept = t == sail - 9 * Hz;
        bool patrol = s % 80 == 69;
        if (!ground && !intercept && !patrol)
            return;
        int rank = 0;
        for (const auto &[id, e] : g.units) {
            if (e.side != 1 || e.building() || !e.ready())
                continue;
            if (e.kind == Boat && (patrol || intercept)) {
                int x = intercept ? 26 : s >= 300 && s < sail / Hz ? 29 : 10;
                g.command(1, {Sweep, id, cell(x, 4 + id % 2)});
            }
            if (ground && (e.kind == Tank || e.kind == Heavy || e.kind == Scout))
                g.command(1, {Sweep, id, cell(5 + rank++ % 4, 15)});
        }
    }
};
} // namespace tide
