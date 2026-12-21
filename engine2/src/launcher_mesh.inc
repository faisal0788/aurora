// The stock studio export combines these rigid parts in a single draw range.
// Each range below is a half-open interval of triangles in that specific
// topology. Leave unrecognized replacements and portrait cards intact.
struct LauncherMesh {
    Range body[3], rail[3], round[3], feet[3];
    bool ready() const { return round[0].count != 0; }
};
static LauncherMesh launcher;
static void rigLauncher(const std::vector<Packed> &points, std::vector<unsigned> &indices) {
    launcher = {};
    Range source = models[99].full;
    if (source.count != 29635 * 3)
        return;
    uint32_t layout = 2166136261u;
    for (unsigned j = 0; j < source.count; j++)
        for (auto axis : points[indices[source.first + j]].p)
            layout = (layout ^ uint16_t(axis)) * 16777619u;
    if (layout != 0x35b67fe1u)
        return;
    enum Piece { Body, Rail, Round, Jack, ReplaceRam };
    auto piece = [](unsigned i) {
        if (i >= 4892 && i < 6718)
            return Round; // airframe, bands, motor and four fins
        if ((i >= 2840 && i < 4784) || (i >= 25339 && i < 28579))
            return Rail;
        if ((i >= 24385 && i < 24663) || (i >= 24953 && i < 25231))
            return ReplaceRam;
        if ((i >= 16787 && i < 16925) || (i >= 17063 && i < 17345) || (i >= 17483 && i < 17633) ||
            (i >= 20072 && i < 20210) || (i >= 20348 && i < 20630) || (i >= 20768 && i < 20918))
            return Jack;
        return Body;
    };
    Range *groups[] = {launcher.body, launcher.rail, launcher.round, launcher.feet};
    for (int i = 0; i < ReplaceRam; i++) {
        auto *lod = groups[i];
        lod[0].first = unsigned(indices.size());
        for (unsigned j = 0; j < source.count; j += 3)
            if (piece(j / 3) == i)
                for (unsigned k = 0; k < 3; k++) {
                    unsigned ref = indices[source.first + j + k];
                    indices.push_back(ref);
                }
        lod[0].count = unsigned(indices.size()) - lod[0].first;
        lod[1] = simplify(lod[0], points, indices, 77, false);
        lod[2] = simplify(lod[0], points, indices, 153, true);
    }
}
