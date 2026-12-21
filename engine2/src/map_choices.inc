// Reuse the skirmish setup canvas. Previewing a map never changes the roster.
void mapChoicesPanel(float a, float t, float r) {
    text("Choose a map", a + 48, t + 24, 28, Light, true);
    text("SKIRMISH", r + 332, t + 34, 13, Teal, true, 2);
    ui.rect(a, t + 83, 968, 1, Edge);
    static constexpr unsigned land[] = {0x68804f, 0x7b8981, 0x469560, 0x71904c, 0x83ad62, 0xc4d5db, 0x9fa555};
    static constexpr const char *classic[] = {"Open coast", "Rocky inlets", "Variable starts", "Saved map"};
    const int total = LastRegion + int(customValid);
    Battlefield preview = battlefield;
    for (int n = 0; n < total; ++n) {
        Battlefield id = Battlefield((n + FirstRegion) % (LastRegion + 1));
        const Map &m = mapChoices[id];
        float l = a + (n % 2) * 308, b = t + 105 + (n / 2) * 95;
        bool hot = over(l, b, 297, 84), active = id == battlefield;
        if (hot)
            preview = id;
        buttons.push_back({l, b, 297, 84, PickMap, id});
        ui.rect(l, b, 297, 84, hot ? 0x163d57 : active ? 0x183245 : 0x0e2032);
        ui.outline(l, b, 297, 84, hot ? Teal : active ? Gold : Edge, hot || active ? 2 : 1);
        // Sample two-by-two cells, preserving narrow channels and roads.
        for (int j = 0; j < Height; j += 2)
            for (int i = 0; i < Width; i += 2) {
                int c = cell(i, j), k = m.tile[c];
                for (int offset : {1, Width, Width + 1}) {
                    int p = m.tile[c + offset];
                    if (k == Grass || p == Ore || (p == Road && k != Ore))
                        k = p;
                }
                unsigned color = k == Grass ? land[m.region] : k == Water ? 0x155479 :
                                 k == Road ? 0xadb3a7 : k == Sand ? 0xdabb7b : radarColors[k];
                ui.rect(l + 9 + i * 1.5f, b + 9 + j * 1.5f, 3.1f, 3.1f, color);
            }
        for (int i = 0; i < m.count; ++i) {
            Point p = center(m.home[i]);
            ui.circle(l + 9 + p.x * 1.5f, b + 9 + p.y * 1.5f, 4, Shade);
            ui.circle(l + 9 + p.x * 1.5f, b + 9 + p.y * 1.5f, 2.5f, MarkColors[i]);
        }
        text(fieldName(id), l + 118, b + 11, 17, active ? Gold : Light, true);
        text(id < FirstRegion ? classic[id] : regions[m.region].terrain, l + 118, b + 34, 13, Dim);
        text(to_string(m.count) + " PLAYERS", l + 118, b + 56, 12, Teal, true);
        if (active)
            text("SET", l + 282, b + 56, 12, Gold, true, 2);
    }
    const Map &m = mapChoices[preview];
    const float step = 332.f / Width;
    text(fieldName(preview), r, t + 110, 22, Light, true);
    chart(m, r, t + 152, step);
    for (auto &[c, p] : m.placements)
        if (fieldRole(p.slot) < 0)
            ui.rect(r + step * cx(c), t + 152 + step * cy(c), step - .5f, step - .5f, 0xdcd8c0);
    for (int i = 0; i < m.count; ++i) {
        Point p = center(m.home[i]);
        float u = r + p.x * step, v = t + 152 + p.y * step;
        ui.circle(u, v, 13, Shade);
        ui.circle(u, v, 11, MarkColors[i]);
        text(to_string(i + 1), u, v - 8, 13, Shade, true, 1);
    }
    text(to_string(m.count) + " starts", r + 332, t + 118, 14, Teal, true, 2);
    const char *brief = preview == Basin ? "Change player count to redraw the basin."
                        : preview < FirstRegion ? "Choose your starting position in Players & teams."
                                                 : regions[m.region].brief;
    ui.text(brief, r, t + 401, 14, Light, false, 0, 332);
    text("FIELD KEY", r, t + 457, 12, Teal, true);
    ui.rect(r, t + 490, 11, 11, Teal);
    text("Crystal", r + 19, t + 486, 14, Dim);
    ui.rect(r + 151, t + 490, 11, 11, 0xdcd8c0);
    text("Buildings", r + 170, t + 486, 14, Dim);
    ui.circle(r + 6, t + 532, 6, MarkColors[0]);
    text("Player start", r + 19, t + 523, 14, Dim);
    ui.rect(a, t + 588, 968, 1, Edge);
    text("Point at a map to preview it. Click to choose.", a, t + 623, 15, Light);
    btn(r + 166, t + 611, 166, 48, "Back   /   Esc", CloseMaps);
}
