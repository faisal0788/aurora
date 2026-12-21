#include "sim.hpp"
#include <iostream>
#include <stdexcept>
using namespace tide;

static void check(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
}

static void catalog(bool beta, bool landing) {
    int count = 0;
    for (int f = Azure; f < FactionCount; ++f) {
        auto m = Map::coast();
        m.advanced = m.beta = beta;
        m.landing = landing;
        m.crews[0] = f;
        World g(m, 0);
        for (bool mobile : {false, true}) {
            auto keys = roster(f, mobile);
            if (!mobile)
                keys.push_back(Hub);
            for (int key : keys) {
                auto &d = g.players[0].item(key);
                auto preview = baseCycle(g, 0, d);
                Entity e;
                e.kind = d.role;
                e.skin = d.slot;
                e.id = 99999;
                auto fresh = weaponCycle(g, e);
                check(preview.hit == fresh.hit && preview.delay == fresh.delay && preview.rounds == fresh.rounds,
                      "Purchase card disagrees with fresh unit");
                ++count;
                if (!d.damage) {
                    check(!preview.hit && !preview.rounds && !preview.delay, "Noncombatant has weapon stats");
                    continue;
                }
                check(preview.rounds == 1 + (d.ability == Volley) && preview.hit > 0 && preview.delay == d.delay,
                      "Invalid fire cycle");
                int targets = 0;
                for (int i = 0; i < int(ArmorClass::Count); i++)
                    targets += effectiveness(d, ArmorClass(i)) > 0;
                check(targets > 0, "No compatible armor class");
                if (mobile)
                    for (int n = 1; n <= 3; n++) {
                        e.rank = n;
                        auto cycle = weaponCycle(g, e);
                        check(cycle.interval(false) == std::max(2, d.delay - 2 * n), "Rank reload");
                        check(cycle.interval(true) == (cycle.delay + 1) / 2, "Overdrive");
                        check(e.reach() == d.range + (n == 3), "Rank range");
                        check(cycle.hit >= preview.hit, "Rank hit");
                    }
            }
        }
    }
    check(count == 165, "Missing design");
}

static void field() {
    auto m = Map::coast();
    m.advanced = m.beta = true;
    m.crews[0] = Azure;
    m.crews[1] = Ember;
    World g(m, 0);
    g.units.clear();
    g.walls.fill(0);
    g.create(0, Hub, cell(4, 20));
    g.create(1, Hub, cell(54, 20));
    auto &a = g.units.at(g.create(0, Tank, cell(25, 20)));
    auto &b = g.units.at(g.create(1, Heavy, cell(28, 20)));
    a.rank = 3;
    auto shot = weaponCycle(g, a);
    check(shot.hit == 78 && shot.delay == 22 && shot.rounds == 1, "Elite Bastion");
    check(effectiveness(a.stats(), ArmorClass::Air) == 0 &&
              effectiveness(a.stats(), ArmorClass::Infantry) == 65, "No shot vs weak shot");
    check(weaponCycle(g, b).hit == 65 && weaponCycle(g, b).rounds == 2, "Juggernaut");
    g.players[0].sight.fill(2);
    g.players[1].sight.fill(2);
    a.focus = b.id;
    b.focus = a.id;
    g.step();
    int first = 0, second = 0;
    for (auto &s : g.shots) {
        if (s.shooter == a.id && s.damage == 78)
            ++first;
        if (s.shooter == b.id && s.damage == 65)
            ++second;
    }
    check(first == 1 && second == 2 && a.shooting == shot.delay, "Launched shots differ from panel");
    a.suppression = Hz;
    check(weaponCycle(g, a).delay == 33, "Suppression");
    a.suppression = 0;
    a.veteranTicks = Hz;
    check(weaponCycle(g, a).delay == 14, "Veteran order");
    auto &rifle = g.units.at(g.create(0, Scout, cell(22, 17)));
    rifle.entrenched = 1;
    check(weaponCycle(g, rifle).hit == rifle.stats().damage * 5 / 4 &&
              rifle.reach() == rifle.stats().range + 2, "Entrenchment");
    auto &ghost = g.units.at(g.create(0, 205, cell(21, 17)));
    ghost.hidden = Hz;
    check(weaponCycle(g, ghost).hit == 75, "Ambush");
    ghost.marked = Hz;
    check(weaponCycle(g, ghost).hit == 50, "Marked attacker");
    auto &carrier = g.units.at(g.create(0, 109, cell(22, 16)));
    ghost.carrier = carrier.id;
    check(weaponCycle(g, carrier).hit == 29, "Occupied vehicle");
    check(baseCycle(g, 0, g.players[0].item(Heavy)).hit == 107, "Sunlance");
    auto &jet = g.units.at(g.create(0, Jet, cell(25, 17)));
    check(armorClass(jet.stats(), true) == ArmorClass::Air &&
              armorClass(jet.stats(), false) == ArmorClass::Light, "Parked airframe");
    g.map.landing = 1;
    check(weaponCycle(g, a).hit == 93, "Expedition modifier");
    check(weaponCycle(g, jet).hit == jet.stats().damage + 20, "Air doctrine");
}

int main() {
    for (bool beta : {false, true})
        for (bool landing : {false, true})
            catalog(beta, landing);
    field();
    std::cout << "PASS combat details for 165 designs, four rule combinations and live shots\n";
}
