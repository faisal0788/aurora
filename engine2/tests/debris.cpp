#include "debris.hpp"
#include <iostream>
#include <stdexcept>

using namespace tide;
static void check(bool ok, const char *reason) {
    if (!ok)
        throw std::runtime_error(reason);
}
int main() {
    Map map;
    auto launch = [&](float age) { return debris::at(map, 20.5f, 20.5f, .625f, 3, 0, 2, age); };
    // h + v*t - g*t*t/2 = 0 at t = 0.5 s.
    for (int t : {Sand, Grass, Road}) {
        map.tile.fill(t);
        auto up = launch(.2f), hit = launch(.5f), settled = launch(2), late = launch(4);
        check(!up.contacts && up.z > .625f && up.y == 20.5f, "launch");
        check(hit.contacts == 1 && hit.material == t && hit.x == 22 && hit.z == 0, "first impact");
        check(settled.z == 0 && settled.x == late.x && settled.spin == late.spin, "settling");
        check(launch(.2f).z == up.z && launch(.2f).x == up.x, "seek");
    }
    map.tile.fill(Sand);
    float sand = launch(2).x;
    map.tile.fill(Grass);
    float grass = launch(2).x;
    map.tile.fill(Road);
    check(sand < grass && grass < launch(2).x, "material friction");
    map.tile[cell(22, 20)] = Water;
    auto splash = launch(.63f);
    check(!launch(.499f).gone && splash.gone && splash.x == 22 && splash.material == Water, "shore");
    map.tile[cell(21, 20)] = Rock;
    auto ledge = launch(.29f);
    check(ledge.gone && ledge.material == Rock && ledge.x == 21 && ledge.z > 0, "ledge");
    auto edge = debris::at(map, .5f, .5f, .1f, -5, -5, 2, .3f);
    check(edge.gone && edge.material < 0, "map edge");
    std::cout << "PASS ballistic contact, map edges, terrain response, settling and seek\n";
}
