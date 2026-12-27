// Harbor Watch has the paired road fingers between these shipyards.
// Bake each pier once into the same static, fog-shaded mesh as the roadside.
void quay(Mesh &mesh, const Map &map, int x, int top = 6) {
    auto marker = [&](int c, int slot, int side) {
        auto i = map.placements.find(c);
        return i != map.placements.end() && i->second.slot == slot && i->second.side == side;
    };
    const bool harbor = map.mission == 3 || (marker(cell(10, 5), 309, 0) && marker(cell(53, 5), 336, 1));
    if (!harbor && top == 6)
        return;
    for (int pier : {27, 34})
        for (int y = 6; harbor && y <= 9; ++y)
            if (map.tile[cell(pier, y)] != (y == 6 ? Sand : Road) ||
                map.tile[cell(pier - 1, y)] != (y == 9 ? Sand : Water) ||
                map.tile[cell(pier + 1, y)] != (y == 9 ? Sand : Water))
                return;

    Model dock(mesh, {x + .5f, float(top)});
    // The walking surface stays below the unit anchor at z=.03. Concrete
    // uses the stone finish. Painted fittings use the smooth prop finish.
    Color steel(0x394650, .98f), tire(0x242c32, .98f), paint(0xe6ad39, .98f), cap(0xc1b9a1, .98f);
    dock.box(0, 1.76f, .003f, 1.01f, 3.52f, .009f, steel);
    for (int i = 0; i < 7; ++i) {
        Color slab = Color(0xa9a69a).lit(.93f + .13f * rand01(x * 35 + i));
        dock.box(0, .25f + .5f * i, .012f, .98f, .488f, .009f, slab);
    }
    for (float side : {-1.f, 1.f}) {
        dock.box(.489f * side, 1.55f, .008f, .052f, 3.1f, .065f, steel);
        dock.box(.489f * side, 1.55f, .073f, .045f, 3.1f, .01f, cap);
        dock.box(.327f * side, 1.83f, .022f, .027f, 3.22f, .003f, paint);
        for (int i = 0; i < 4; ++i) {
            float y = .13f + .91f * i;
            // Timber pile, steel collar and a ribbed rubber fender.
            dock.cone(.52f * side, y, 0, .084f, .078f, .14f, 0x72523d, 8);
            dock.cone(.52f * side, y, .085f, .083f, .083f, .034f, steel, 8);
            dock.box(.587f * side, y, .008f, .061f, .176f, .12f, tire);
            for (float rib : {-.046f, .046f})
                dock.box(.619f * side, y + rib, .016f, .022f, .021f, .107f, steel);
            if (i == 0 || i == 2) {
                float post = .411f * side;
                dock.box(post, y, .023f, .116f, .158f, .037f, tire);
                dock.cone(post, y, .06f, .053f, .043f, .118f, paint, 10);
                dock.cone(post, y, .178f, .071f, .065f, .035f, paint, 10);
            }
        }
    }
    // Ribbed loading lip and alternating diagonal safety stripes.
    dock.box(0, .083f, .022f, .68f, .146f, .016f, tire);
    for (int i = 0; i < 5; ++i) {
        float u = -.325f + i * .13f;
        mesh.quad(dock.tr({u, .018f, .04f}), dock.tr({u + .066f, .018f, .04f}),
                  dock.tr({u + .127f, .148f, .04f}), dock.tr({u + .061f, .148f, .04f}), paint);
    }
    for (int i = 0; i < 6; ++i)
        dock.box(0, .239f + .069f * i, .022f, .56f, .022f, .006f, steel);
}
