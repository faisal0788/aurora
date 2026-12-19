void studioPanel() {
    float l = w - sidebar;
    ui.rect(l, 0, sidebar, h, Color(Panel, .99));
    logo(l + 18, 26, 30);
    text("MODEL LIBRARY", l + 61, 29, 16, Teal, true);
    text(to_string(choice + 1) + "   /   " + to_string(DesignCount), l + 18, 79, 14, Dim, true);
    text(categoryLabel(scene.exhibit), l + 18, 108, 15, Light, true);
    string name = designs[choice].id;
    text(name, l + 16, 140, name.size() > 10 ? 21 : 30, Light, true);
    text(to_string(scene.triangleCount(scene.exhibit)) + " triangles", l + 18, 188, 14, Dim);
    ui.rect(l + 16, 226, 232, 38, Shade);
    text(search.empty() ? "Type a model ID to search" : search + "|", l + 26, 236, 14,
         search.empty() ? Dim : Teal);
    btn(l + 16, 277, 113, 38, "‹  Previous", Browse, -1);
    btn(l + 135, 277, 113, 38, "Next  ›", Browse, 1);
    text("ANIMATION", l + 18, 343, 13, Dim, true);
    const char *names[] = {"Cycle", "Move", "Deploy", "Damage", "Service", "Salute", "Prone", "Attack"};
    for (int j = 0; j < 8; j++)
        btn(l + 16 + 119 * (j % 2), 370 + 43 * (j / 2), 113, 38, names[j], Gesture, j, j == scene.motion);
    text("PLAYER COLOR", l + 18, 559, 13, Dim, true);
    for (int j = 0; j < MaxPlayers; j++) {
        float x = l + 16 + 29 * j;
        btn(x, 585, 27, 36, "", Colorway, j, j == scene.livery);
        ui.rect(x + 3, 588, 21, 30, MarkColors[j]);
        text(to_string(j + 1), x + 13, 595, 13, Shade, true, 1);
    }
    btn(l + 16, 643, 232, 39, spin ? "Pause orbit" : "Resume orbit", AutoRotate);
    btn(l + 16, h - 110, 232, 46, "Place in map editor", BrushModel, 0, true);
    btn(l + 16, h - 55, 232, 36, fromEditor ? "Back to editor" : "Back to menu", Back);
    ui.rect(24, h - 74, 517, 48, Color(Shade, .94));
    text("← →   Browse       Wheel   Zoom       Middle drag   Orbit", 42, h - 59, 14, Light, true);
    ui.rect(24, 24, 263, 48, Color(Shade, .94));
    if (scene.exhibit < CardLimit && spec[scene.exhibit].slot) {
        auto &d = spec[scene.exhibit];
        ui.rect(24, 82, 322, d.damage ? 140 : 116, Color(Shade, .94));
        text(d.name, 42, 92, 18, Light, true);
        text(specialty(d), 42, 119, 14, Teal);
        text(d.faction < 0 ? "Scenario only"
                           : string(doctrines[d.faction].name) + "   /   " +
                                 (d.role == Hub ? "Deploy HQ"
                                  : d.site()    ? "Build"
                                                : lookup(d.faction, d.producer).name),
             42, 143, 13, Dim, true);
        text(armament(d), 42, 168, 13, Sky, true);
        if (d.damage)
            text(counterText(d), 42, 192, 13, Teal, true);
    }
    text("AURORA   /   STUDIO     02", 42, 39, 15, Teal, true);
}
