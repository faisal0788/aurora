// Each road tile has an independent life. Keep terrain and water below the span
// so a destroyed section opens the channel without rebuilding the terrain mesh.
static void drawCrossings(Scene &scene, const World &g) {
    if (!g.map.advanced || scene.editing || scene.exhibit)
        return;
    for (int c = 0; c < Cells; ++c) {
        bool seen = scene.reveal || g.players[scene.me].sight[c] == 2;
        if (!seen || (!g.bridges[c] && !g.wrecks[c]))
            continue;
        Point at = center(c), projected = scene.cam.screen(at);
        float margin = 2 * scene.cam.scale();
        if (projected.x < -margin || projected.x > scene.cam.w + margin || projected.y < -margin ||
            projected.y > scene.cam.h + margin)
            continue;
        Model m(scene.actors, at);
        if (g.bridges[c]) {
            bool intact = g.bridges[c] > 0;
            float health = std::clamp(g.bridges[c] / float(World::BridgeHP), 0.f, 1.f);
            Color steel = Color(0x586c78).lit(.65f + .35f * health);
            for (int edge : {-1, 1}) {
                float y = edge * .462f;
                if (intact)
                    m.box(0, y, -.12f, 1, .085f, .188f, steel);
                for (int i : {-1, 1}) {
                    m.box(i * .41f, y, -.23f, .133f, .157f, .27f, 0x6d7677);
                    m.box(i * .41f, y, .04f, .062f, .07f, intact ? .138f : .045f, steel);
                    m.box(i * .41f, y, intact ? .178f : .085f, .066f, .074f, .027f,
                          intact ? 0xffbd4e : 0x4b4741);
                }
                if (intact) {
                    m.box(0, y, .127f, 1, .035f, .029f, 0x9facb1);
                    m.box(0, y, .069f, 1, .038f, .023f, steel);
                }
            }
            // Taper the wider asphalt shoulder into the steel deck.
            float sign = cx(c) < Width / 2 ? -1.f : 1.f;
            auto corner = [&](float u, float v) { return m.tr({u * sign, v * sign, .038f}); };
            scene.actors.quad(corner(.47f, -.49f), corner(1.04f, -.78f), corner(1.04f, .78f),
                              corner(.47f, .49f), 0x53545b);
            m.box(.78f * sign, 0, .039f, .28f, .022f, .007f, 0xe4c590);
            for (int j : {-1, 1}) {
                Model curb(scene.actors, m.tr({.75f * sign, j * .60f, .039f}), j * sign * .45f);
                curb.box(0, 0, 0, .66f, .066f, .08f, 0x878a88);
                curb.box(.18f * sign, 0, .08f, .09f, .084f, .16f, 0x343943);
                curb.box(.18f * sign, 0, .24f, .09f, .084f, .05f, 0xffc545);
            }
            if (intact) {
                m.box(0, 0, -.165f, 1, .88f, .18f, 0x353d46);
                for (int j = 0; j < 8; ++j) {
                    float x = -.4375f + j * .125f;
                    m.box(x, 0, .015f, .121f, .865f, .018f,
                          Color(j % 2 ? 0x777b77 : 0x777b80).lit(.46f + .54f * health));
                    for (float y : {-.4f, .4f})
                        m.box(x, y, .033f, .12f, .04f, .008f, j % 2 ? 0xdca134 : 0x242a31);
                    if (j % 4 < 2)
                        m.box(x, 0, .033f, .119f, .018f, .005f, 0xe9d29b);
                }
                if (health < .82f)
                    oval(scene.shadows, at + Point{.08f, .06f, .04f}, .24f, .18f, Color(0x120d07, .7f));
            }
        }
        // A small physical obstruction remains legible after the transient explosion
        // or when a player loads a save with an already-blocked cell.
        if (g.wrecks[c] > 0) {
            for (int j = 0; j < 6; j++) {
                float u = rand01(c * 19 + j);
                Model piece(scene.actors, at, 6.28f * u);
                piece.box(.12f, .13f, .012f, .26f, .12f, .08f + .09f * u, j % 2 ? 0x372c26 : 0x544c45);
            }
            if (!scene.strategic())
                halo(scene.markers, at + Point{0, 0, .065f}, .46f, .027f, Color(0xff9a44, .78f), true);
        }
    }
}
