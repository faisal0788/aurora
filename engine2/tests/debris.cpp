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
    auto masonry = debris::at(map, 20.5f, 20.5f, .625f, 3, 0, 2, 2, .49f);
    check(masonry.contacts && masonry.x < launch(2).x, "concrete absorbs the rebound");
    map.tile[cell(22, 20)] = Water;
    auto splash = launch(.63f);
    check(!launch(.499f).gone && splash.gone && splash.x == 22 && splash.material == Water, "shore");
    map.tile[cell(21, 20)] = Rock;
    auto ledge = launch(.29f);
    check(ledge.gone && ledge.material == Rock && ledge.x == 21 && ledge.z > 0, "ledge");
    auto edge = debris::at(map, .5f, .5f, .1f, -5, -5, 2, .3f);
    check(edge.gone && edge.material < 0, "map edge");
    using debris::Print;
    debris::Footfall marks, dense;
    for (int i = 0; i <= 10; ++i) {
        marks.sample(1, i, 2.f + .25f * i, 2.f, .28f, Print::Tread);
        marks.finish(i);
    }
    for (int i = 0; i <= 20; ++i) {
        dense.sample(1, i, 2.f + .125f * i, 2.f, .28f, Print::Tread);
        dense.finish(i);
    }
    check(marks.marks.size() == 11 && marks.marks.size() == dense.marks.size(), "travel controls spacing");
    for (size_t i = 0; i < marks.marks.size(); ++i) {
        auto a = marks.marks[i], b = dense.marks[i];
        check(fabsf(a.x - b.x) < .00001f && a.y == b.y && a.dx == 1 && a.dy == 0, "rate-independent rut");
    }
    auto count = marks.marks.size();
    marks.sample(1, 11, 23.f, 2.f, .28f, Print::Tread);
    marks.finish(11);
    marks.finish(12);
    marks.sample(1, 13, 23.7f, 2.f, .28f, Print::Tread);
    check(marks.marks.size() == count, "no bridge across teleport or hidden interval");
    marks.sample(2, 14, 3.f, 3.f, .04f, Print::Left);
    marks.sample(2, 15, 3.f, 3.5f, .04f, Print::Left);
    check(marks.marks[count].shape == Print::Left && marks.marks[count + 1].shape == Print::Right,
          "opposite feet");
    marks.finish(15 + debris::Footfall::lifetime);
    check(marks.marks.empty(), "expired track history");
    for (int i = 0; i < 2600; ++i) {
        marks.sample(i, 0, 1.f, 1.f, .2f, Print::Tire);
        marks.sample(i, 1, 1.3f, 1.f, .2f, Print::Tire);
    }
    check(marks.marks.size() == debris::Footfall::maxMarks, "finite mass-battle trail budget");
    debris::Scars scars;
    for (int i = 0; i < 400; ++i) {
        scars.remember({0, 4, 5, 301, 0, 5, 0, 1, 0});
        scars.remember({0, 2, 3, 0, 0, 0, 0, 1, 0});
    }
    check(scars.wrecks.size() == 72 && scars.shells.size() == 96, "separate impact budgets");
    scars.age(25 * Hz);
    check(scars.shells.empty() && !scars.wrecks.empty(), "rubble outlasts shell impacts");
    scars.age(90 * Hz);
    check(scars.wrecks.empty(), "old wrecks reclaimed");
    std::cout << "PASS ballistic contact, terrain, traces, visibility breaks and bounded wreck history\n";
}
