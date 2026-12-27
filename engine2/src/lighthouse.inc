// Gannet Light. The tower stands on its own rock, so the terrain already
// keeps units off it. It is baked into the static scenery. The turning beam
// is drawn with the other lights and goes dark with the lamp.
namespace gannet {
constexpr float lampHeight = 4.35f;
inline void tower(Mesh &mesh, int at) {
    Model m(mesh, center(at));
    Color white(0xe9e4d8, .98f), red(0xb8392c, .98f), stone(0x8d877b), steel(0x2f3a42, .98f),
        glass(0xffe7ad, .98f), door(0x37505f, .98f);
    m.cone(0, 0, 0, 1.02f, .86f, .52f, stone, 12);
    m.cone(0, 0, .52f, .84f, .80f, .09f, stone.lit(1.14f), 24);
    // Five courses, slightly curved in toward the gallery.
    constexpr float radius[] = {.60f, .515f, .445f, .39f, .35f, .325f};
    for (int i = 0; i < 5; ++i)
        m.cone(0, 0, .61f + i * .66f, radius[i], radius[i + 1], .66f, i % 2 ? red : white, 28);
    m.box(.02f, .57f, .61f, .22f, .09f, .40f, door);
    for (int i = 0; i < 3; ++i)
        m.box(.02f, radius[i + 1] + .012f, 1.42f + i * .74f, .095f, .05f, .17f, steel);
    const float deck = .61f + 5 * .66f;
    m.cone(0, 0, deck - .08f, .33f, .50f, .10f, steel, 24);
    m.cone(0, 0, deck + .02f, .50f, .50f, .035f, white.lit(.9f), 24);
    for (int i = 0; i < 12; ++i) {
        float a = i * Pi / 6;
        m.box(.465f * cosf(a), .465f * sinf(a), deck + .05f, .018f, .018f, .19f, steel);
    }
    for (int i = 0; i < 24; ++i) {
        float a = i * Pi / 12, b = a + Pi / 12;
        m.beam({.465f * cosf(a), .465f * sinf(a), deck + .23f}, {.465f * cosf(b), .465f * sinf(b), deck + .23f},
               .011f, steel);
    }
    m.cone(0, 0, deck + .05f, .235f, .235f, .10f, white, 18);
    m.cone(0, 0, deck + .15f, .205f, .205f, .34f, glass, 18);
    for (int i = 0; i < 6; ++i) {
        float a = i * Pi / 3;
        m.box(.215f * cosf(a), .215f * sinf(a), deck + .15f, .022f, .022f, .34f, steel);
    }
    m.cone(0, 0, deck + .49f, .30f, .06f, .25f, red, 20);
    m.cone(0, 0, deck + .74f, .035f, .012f, .26f, steel, 8);
    shadow(mesh, center(at) + Point{.35f, .3f, 0}, 1.25f);
}
// Two beams, half a turn apart, one full turn in fourteen seconds. A ship
// on station sees a flash every seven, in time with the call.
inline void beam(Scene &scene, Plume &plume) {
    if (scene.lighthouse < 0 || !scene.lampLit || scene.exhibit)
        return;
    const float dark = std::clamp(std::max(scene.climate.night, scene.climate.storm * .6f), 0.f, 1.f);
    Point lamp = center(scene.lighthouse) + Point{0, 0, lampHeight};
    float angle = scene.reduceMotion ? .7f : scene.time * 2 * Pi / 14;
    float power = .12f + .88f * dark;
    plume.puff(lamp, .62f + .5f * dark, Color(1.9f, 1.45f, .72f, .55f * power));
    plume.puff(lamp, .20f, Color(3.4f, 3.f, 2.1f, .95f * power));
    if (dark < .08f)
        return;
    for (float half : {0.f, Pi}) {
        Point way{cosf(angle + half), sinf(angle + half), -.055f};
        plume.shaft(lamp + way * .25f, lamp + way * 17.f, .11f, 1.9f, Color(1.35f, 1.12f, .72f, .30f * dark));
        plume.shaft(lamp + way * .25f, lamp + way * 11.f, .05f, .62f, Color(1.9f, 1.65f, 1.15f, .34f * dark));
    }
}
} // namespace gannet
