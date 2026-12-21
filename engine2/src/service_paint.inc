// Size each band from its own component, never from an antenna, wheel,
// rotor or a gun overhanging the hull. All three index streams reference
// the same authored coordinates. Compute these anchors once per asset.
static void fitInsignia(ModelInfo &m, int slot, const std::vector<Packed> &vertices,
                        const std::vector<unsigned> &indices) {
    int role = fieldRole(slot);
    if (role < Miner)
        return;
    float fore = 0, aft = 0, span = 0, tube = 0, shoulder = 0;
    for (unsigned i = m.full.first; i < m.full.first + m.full.count; ++i) {
        auto &v = vertices[indices[i]];
        float x = v.p[0] / 128.f;
        if (!v.part) {
            fore = std::max(fore, x);
            aft = std::max(aft, -x);
            span = std::max(span, std::abs(v.p[1] / 128.f));
        } else if (v.part == 1)
            tube = std::max(tube, x);
        else if (v.part == 49 || v.part == 50)
            shoulder = std::max(shoulder, v.p[2] / 128.f);
    }
    // Keep layout identifiers in sync with the shared serviceBands shader.
    auto fit = [&](int layout, float first, float pitch) {
        m.service = {float(layout), first, 1.f / std::max(.6f, pitch)};
    };
    if (slot >= 200) {
        if (slot >= 265)
            fit(6, slot == 265 ? 3.f : -1.7f, 1.5f); // Echo and Kraken
        else if (auBeast(slot).hip > 0)
            fit(6, 3.6f, 1.02f);
        else
            fit(5, shoulder - .61f, .94f);
    } else if (role == Jet) {
        if (slot == 151)
            fit(4, 22.55f, 1.52f);
        else if ((slot >= 146 && slot <= 150) || slot == 168)
            fit(3, .63f * aft, .094f * aft);
        else
            fit(2, .82f * span, .093f * span);
    } else if (role == Boat)
        fit(slot == 158 ? 8 : 7, .79f * fore, .077f * fore);
    else if (slot == 117 || slot == 129)
        fit(9, .89f * fore, .082f * fore);
    else if (slot != 116 && tube > .92f * fore && tube > 18.f)
        fit(1, .898f * tube, .092f * tube);
    else
        fit(0, .78f * fore, .079f * fore);
}
