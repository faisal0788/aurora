// The hangar and the field console share raised keys, edge lights and inset panels.
// Geometry uses the same virtual pixels as the pointer and keyboard targets.
static unsigned fleetLight(int faction) {
    return faction == Ember ? 0xff6135 : faction == Veil ? 0xbb68ff : 0x19bcff;
}
void shadeQuad(Point a, Point b, Point c, Point d, Color top, Color bottom, bool across = false) {
    auto right = across ? bottom : top, left = across ? top : bottom;
    ui.ink.v.insert(ui.ink.v.end(), {{a, top}, {b, right}, {c, bottom}, {c, bottom}, {d, left}, {a, top}});
}
void ramp(float l, float t, float width, float height, Color top, Color bottom, bool across = false) {
    shadeQuad({l, t}, {l + width, t}, {l + width, t + height}, {l, t + height}, top, bottom, across);
}
void glow(float cx, float cy, float rx, float ry, Color color) {
    auto edge = color.alpha(0);
    Point last{cx + rx, cy};
    for (int i = 1; i <= 32; i++) {
        float angle = Pi * i / 16;
        Point next{cx + rx * cosf(angle), cy + ry * sinf(angle)};
        ui.ink.v.insert(ui.ink.v.end(), {{{cx, cy}, color}, {last, edge}, {next, edge}});
        last = next;
    }
}
void bevel(float l, float t, float width, float height, float cut, Color top, Color bottom) {
    auto mix = [&](float u) {
        return Color(top.r + (bottom.r - top.r) * u, top.g + (bottom.g - top.g) * u,
                     top.b + (bottom.b - top.b) * u, top.a + (bottom.a - top.a) * u);
    };
    auto upper = mix(cut / height), lower = mix(1 - cut / height);
    float r = l + width, b = t + height;
    shadeQuad({l + cut, t}, {r, t}, {r, t + cut}, {l, t + cut}, top, upper);
    ramp(l, t + cut, width, height - 2 * cut, upper, lower);
    shadeQuad({l, b - cut}, {r, b - cut}, {r - cut, b}, {l, b}, lower, bottom);
}
enum KeyFinish { SteelKey, BlueKey, GoldKey };
void keyFace(float l, float t, float width, float height, bool hot, KeyFinish finish = SteelKey) {
    bool gold = finish == GoldKey, blue = finish == BlueKey;
    Color edge = gold ? 0xffec86 : blue ? 0x69ecff : hot ? 0x87f9ff : 0x6283a4;
    Color top = gold ? 0xffdf61 : blue ? 0x149ff8 : hot ? 0x216599 : 0x254263;
    Color base = gold ? 0xff8517 : blue ? 0x0543b0 : hot ? 0x0c335e : 0x0b192d;
    float cut = height > 46 ? 9 : 5, depth = height > 46 ? 4 : 2;
    bevel(l - 1, t + 2, width + 2, height, cut, 0x010912, 0x02060e);
    bevel(l, t, width, height, cut, edge, gold ? 0x9d3906 : blue ? 0x022169 : 0x051022);
    bevel(l + 1, t + 1, width - 2, height - depth - 1, cut - 1, top.lit(hot ? 1.24f : 1),
          base.lit(hot ? 1.32f : 1));
    ramp(l + cut, t + 1, width - cut - 1, 2, Color(0xffffff, gold ? .78f : .21f), Color(0xffffff, 0));
    ui.rect(l + 1, t + height - depth - 1, width - cut - 2, 1, edge.alpha(hot ? .97f : .44f));
    if (hot || scene.contrast)
        ui.rect(l + 1, t + cut, 2, height - cut - depth - 1, edge);
}
void arrowMark(float l, float t, float size, Color c) {
    ui.line(l, t - size, l + size, t, 2, c);
    ui.line(l + size, t, l, t + size, 2, c);
}
void commandKey(float l, float t, float width, float height, const string &label, int code, int arg = 0,
                KeyFinish finish = SteelKey) {
    bool hot = over(l, t, width, height);
    buttons.push_back({l, t, width, height, code, arg});
    keyFace(l, t, width, height, hot, finish);
    float b = t + (height - 20) / 2;
    ui.text(label, l + width / 2, b + 1, 14, finish == GoldKey ? 0xffdfa0 : 0x030e25, true, 1, width - 6);
    ui.text(label, l + width / 2, b, 14, finish == GoldKey ? 0x291508 : 0xffffff, true, 1, width - 6);
}
void commandPanel(float l, float t, float width, float height) {
    bevel(l - 3, t + 5, width + 6, height + 3, 12, Color(Shade, .72f), Color(Shade, .40f));
    bevel(l - 1, t - 1, width + 2, height + 2, 12, 0x6092c2, 0x13294b);
    bevel(l, t, width, height, 12, 0x122d4a, 0x040e1e);
    ramp(l + 13, t, width - 14, 3, 0x61f5ff, 0x0250dc, true);
}
