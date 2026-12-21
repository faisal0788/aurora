// A small orthographic mirror for the water plane. A reflected point casts
// onto the chart at xy + eyeDir * z * cot(elevation). This leaves the
// reflection fixed to the hull when the camera pans, zooms or orbits.
namespace sea {
struct Mirror {
    GLuint fbo = 0, depth = 0, image = 0, waves = 0, shore = 0;
    int resolution = 0;
    bool enabled = false, failed = false;
    float x = 0, y = 0, span = 1;
    std::vector<art::Instance> subjects;
    Mesh pressure;
};
static Mirror pond;

// The grass, soil and shoreline share one low-frequency noise field. Bake
// it into spare channels once, avoiding four full-screen noise evaluations.
static float soilNoise(float x, float y) {
    int xx = int(floorf(x)), yy = int(floorf(y));
    float u = auSmooth(x - xx), v = auSmooth(y - yy);
    unsigned a = 19471u * xx + 3733u * yy;
    return (1.f - v) * ((1.f - u) * rand01(a) + u * rand01(a + 19471u)) +
           v * ((1.f - u) * rand01(a + 3733u) + u * rand01(a + 23204u));
}

// Bicubic signed distance to the actual playable coast. The dry and wet
// cell centres retain their sign even on one-cell tracing in the editor.
// The zero contour rounds stair steps without moving any terrain tile.
static void build(const Map &map) {
    std::array<float, Cells> distance{};
    for (int tile = 0; tile < Cells; ++tile) {
        const bool sea = map.tile[tile] == Water;
        float nearest = 20.25f;
        for (int y = -4; y <= 4; ++y)
            for (int x = -4; x <= 4; ++x) {
                int other = cell(cx(tile) + x, cy(tile) + y);
                if (!valid(other) || (map.tile[other] == Water) == sea)
                    continue;
                float dx = std::max(0.f, std::abs(x) - .5f);
                float dy = std::max(0.f, std::abs(y) - .5f);
                nearest = std::min(nearest, dx * dx + dy * dy);
            }
        distance[tile] = (sea ? 1 : -1) * sqrtf(nearest);
    }
    // Smoothed Catmull-Rom interpolation, constrained at the control
    // points. A narrow channel must never disappear beneath a sandbar.
    auto sample = [&](int x, int y) {
        return distance[cell(std::clamp(x, 0, Width - 1), std::clamp(y, 0, Height - 1))];
    };
    auto cubic = [](float a, float b, float c, float d, float f) {
        return b + .5f * f * ((c - a) + f * (2 * a - 5 * b + 4 * c - d + f * (3 * (b - c) + d - a)));
    };
    constexpr int rate = 21, width = Width * rate, height = Height * rate;
    std::vector<float> rows(Height * width);
    for (int y = 0; y < Height; ++y) {
        auto value = [&](int x) {
            float d = sample(x, y);
            float m = .25f * (sample(x + 1, y) + sample(x - 1, y) + sample(x, y + 1) + sample(x, y - 1));
            return std::copysign(std::max(.23f, std::abs(d) + (m - d) * std::copysign(.54f, d)), d);
        };
        for (int col = 0; col < width; ++col) {
            float x = (col + .5f) / rate - .5f;
            int j = int(floorf(x));
            rows[y * width + col] = cubic(value(j - 1), value(j), value(j + 1), value(j + 2), x - j);
        }
    }
    static std::vector<unsigned char> data;
    if (data.empty()) {
        data.resize(width * height * 4);
        for (int row = 0; row < height; ++row)
            for (int col = 0; col < width; ++col) {
                float x = (col + .5f) / rate, y = (row + .5f) / rate;
                auto *texel = &data[4 * (row * width + col)];
                float base = .54f * soilNoise(.48f * x, .48f * y) + .27f * soilNoise(2.3f * x, 2.3f * y);
                texel[1] = static_cast<unsigned char>((base + .19f * soilNoise(.13f * x, .18f * y)) * 255);
                texel[2] = static_cast<unsigned char>(soilNoise(1.4f * x, 1.4f * y) * 255);
                texel[3] = static_cast<unsigned char>(soilNoise(1.2f * x + 6, 1.2f * y + 6) * 255);
            }
    }
    for (int row = 0; row < height; ++row) {
        float y = (row + .5f) / rate - .5f;
        int k = int(floorf(y));
        for (int col = 0; col < width; ++col) {
            auto v = [&](int n) { return rows[std::clamp(n, 0, Height - 1) * width + col]; };
            float d = cubic(v(k - 1), v(k), v(k + 1), v(k + 2), y - k);
            data[4 * (row * width + col)] =
                static_cast<unsigned char>(std::clamp(.5f + .1f * d, 0.f, 1.f) * 255.f + .5f);
        }
    }
    art::active(GL_TEXTURE6);
    if (!pond.shore)
        glGenTextures(1, &pond.shore);
    glBindTexture(GL_TEXTURE_2D, pond.shore);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data.data());
    art::active(GL_TEXTURE0);
}

static void shutdown() {
    if (pond.fbo)
        sun::map.release(1, &pond.fbo);
    for (GLuint t : {pond.depth, pond.image, pond.waves, pond.shore})
        if (t)
            glDeleteTextures(1, &t);
    pond = {};
}

// A bow wave, trough and expanding Kelvin arms live *below* the hull in
// a separate height/foam map. The short pressure wake blends with the
// sampled stern foam, which carries turns much further back in motion.inc.
static void displacement(const art::Instance &a, float radius, float speed) {
    Point along{cosf(a.yaw), sinf(a.yaw)}, side{-along.y, along.x};
    const float width = std::max(.22f, radius * .31f);
    for (float sign : {-1.f, 1.f}) {
        Vertex previous[4]{};
        for (int j = 0; j <= 16; ++j) {
            float u = j / 16.f, t = u * (1.68f + 1.64f * speed);
            Point p = a.pos + along * ((.95f - t) * radius);
            p.z = 0;
            float beam = width * (.19f + .91f * std::min(1.f, sqrtf(t * 1.9f)));
            float reach = beam + t * radius * speed * (.21f + .033f * sign * a.lean);
            float feather = .06f + (.05f + .22f * u) * speed;
            float fade = std::min(1.f, u * 11) * (1.f - auSmooth((u - .33f) * 1.49f));
            float crest = (.26f + .74f * speed) * fade;
            Vertex band[] = {{p, Color(0x000000)},
                             {p + side * (sign * (reach - feather * .53f)), Color(0, crest, 0, 1)},
                             {p + side * (sign * reach), Color(crest, 0, crest * (1.f - u), 1)},
                             {p + side * (sign * (reach + feather)), Color(0x000000)}};
            for (int i = 0; j && i < 3; ++i)
                pond.pressure.v.insert(pond.pressure.v.end(), {previous[i], band[i], band[i + 1], previous[i],
                                                               band[i + 1], previous[i + 1]});
            std::copy_n(band, 4, previous);
        }
    }
}

static bool allocate(int size) {
    auto &gl = sun::map;
    if (size == pond.resolution)
        return true;
    for (auto *tex : {&pond.depth, &pond.image, &pond.waves}) {
        if (!*tex)
            glGenTextures(1, tex);
        glBindTexture(GL_TEXTURE_2D, *tex);
        bool depth = tex == &pond.depth;
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, depth ? GL_NEAREST : GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, depth ? GL_NEAREST : GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, depth ? GL_DEPTH_COMPONENT24 : GL_RGBA8, size, size, 0,
                     depth ? GL_DEPTH_COMPONENT : GL_RGBA, depth ? GL_UNSIGNED_INT : GL_UNSIGNED_BYTE,
                     nullptr);
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    gl.attach(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, pond.depth, 0);
    gl.attach(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, pond.image, 0);
    if (gl.check(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        return false;
    pond.resolution = size;
    return true;
}

static void render(const Scene &scene, const World &g) {
    pond.enabled = false;
    auto &gl = sun::map;
    if (scene.quality < 2 || (scene.strategic() && scene.quality < 3) || !gl.tier || scene.exhibit ||
        pond.failed)
        return;
    auto &cam = scene.cam;
    const float s = sinf(cam.turn), c = cosf(cam.turn), slope = cosf(cam.tilt) / sinf(cam.tilt);
    const float span = hypotf(cam.w - cam.side, cam.h / sinf(cam.tilt)) / cam.scale() + 2.f;
    pond.span = std::min(68.f, span);
    int size = std::min(gl.limit, scene.quality > 2 ? 1024 : 512);
    auto snap = [&](float centre, int extent) {
        float margin = std::min(extent * .5f, pond.span * .5f - 1.f);
        return roundf(std::clamp(centre, margin, extent - margin) * size / pond.span) * pond.span / size;
    };
    pond.x = snap(cam.x, Width);
    pond.y = snap(cam.y, Height);
    pond.subjects.clear();
    pond.pressure.v.clear();
    // The main draw list already handles fog, transports, animation and
    // production. Reject objects too small or too far uphill to be reflected.
    for (const auto &a : art::queue) {
        const auto &m = art::models[a.slot];
        const float r = a.scale * m.radius;
        const bool ship = fieldRole(a.slot) == Boat;
        // An airborne silhouette reflected from beyond the viewport reads as
        // a second target. Restrict reflections to grounded coastal objects.
        if (!ship && (r * cam.scale() < 14.f || a.person >= 0 || a.pos.z > .18f || a.altitude > 0))
            continue;
        const float shift = (a.pos.z + .5f * a.scale * m.top) * slope;
        float x = a.pos.x + shift * s, y = a.pos.y + shift * c;
        int reach = std::clamp(int(ceilf(r + .5f * a.scale * m.top * slope)), 1, 5);
        // Share the planar pass with visible wet road and depot puddles.
        // Terrain still applies the sight mask to both kinds of reflection.
        bool reflectRoad = scene.climate.wet > .15f && (scene.quality >= 3 || !scene.strategic());
        bool coastal = ship || (reflectRoad && m.rig >= 50 && m.rig < 80);
        for (int j = -reach; !coastal && j <= reach; ++j)
            for (int i = -reach; i <= reach; ++i) {
                int tile = cell(int(floorf(x)) + i, int(floorf(y)) + j);
                if (valid(tile) && (g.map.tile[tile] == Water || (reflectRoad && g.map.tile[tile] == Road)) &&
                    (scene.reveal || g.players[scene.me].sight[tile] == 2)) {
                    coastal = true;
                    break;
                }
            }
        if (!coastal)
            continue;
        if (ship)
            displacement(a, r, scene.reduceMotion ? 0.f : std::clamp(a.speed, 0.f, 1.f));
        pond.subjects.push_back(a);
    }
    if (pond.subjects.empty())
        return;
    GLint draw, read = 0, current, active;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &draw);
    if (!gl.ext)
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read);
    glGetIntegerv(GL_CURRENT_PROGRAM, &current);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &active);
    if (!pond.fbo)
        gl.gen(1, &pond.fbo);
    gl.bind(GL_FRAMEBUFFER, pond.fbo);
    art::active(GL_TEXTURE4);
    if (allocate(size)) {
        glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_TRANSFORM_BIT | GL_VIEWPORT_BIT |
                     GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT);
        glDisable(GL_BLEND);
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_ALPHA_TEST);
        glDisable(GL_STENCIL_TEST);
        glDisable(GL_CULL_FACE);
        glDisable(GL_TEXTURE_2D);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glViewport(0, 0, size, size);
        glClearColor(0, 0, 0, 0);
        glMatrixMode(GL_PROJECTION);
        glPushMatrix();
        glLoadIdentity();
        const float half = pond.span * .5f;
        glOrtho(pond.x - half, pond.x + half, pond.y - half, pond.y + half, 0., 16.);
        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        glLoadIdentity();
        use(0);
        glDisable(GL_DEPTH_TEST);
        gl.attach(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, pond.waves, 0);
        glClear(GL_COLOR_BUFFER_BIT);
        if (!pond.pressure.v.empty()) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_ONE, GL_ONE);
            pond.pressure.draw();
            glDisable(GL_BLEND);
        }
        gl.attach(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, pond.image, 0);
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);
        glDepthMask(GL_TRUE);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        const GLfloat mirror[] = {1, 0, 0, 0, 0, 1, 0, 0, s * slope, c * slope, -1, 0, 0, 0, 0, 1};
        glLoadMatrixf(mirror);
        sky::apply(art::program, scene);
        art::queue.swap(pond.subjects);
        art::render(scene, false);
        art::queue.swap(pond.subjects);
        glPopMatrix();
        glMatrixMode(GL_PROJECTION);
        glPopMatrix();
        glPopAttrib();
        pond.enabled = true;
    } else {
        pond.failed = true;
        std::cerr << "Water mirror unavailable. Using sky reflections only.\n";
    }
    gl.bind(GL_FRAMEBUFFER, draw);
    if (!gl.ext && read != draw)
        gl.bind(GL_READ_FRAMEBUFFER, read);
    art::active(active);
    use(current);
}

static void apply(GLuint terrain, const Scene &scene) {
    art::active(GL_TEXTURE6);
    glBindTexture(GL_TEXTURE_2D, pond.shore);
    art::active(GL_TEXTURE0);
    art::u1i(location(terrain, "coastDistance"), 6);
    float detail = scene.quality < 2   ? 0.f
                   : scene.quality > 2 ? 1.f
                                       : auSmooth((scene.cam.zoom - .47f) * 3.7f);
    uniform1(location(terrain, "coastDetail"), detail);
    if (pond.enabled) {
        art::active(GL_TEXTURE4);
        glBindTexture(GL_TEXTURE_2D, pond.image);
        art::active(GL_TEXTURE5);
        glBindTexture(GL_TEXTURE_2D, pond.waves);
        art::active(GL_TEXTURE0);
    }
    art::u1i(location(terrain, "seaMirror"), pond.enabled ? 4 : 0);
    art::u1i(location(terrain, "hullPressure"), pond.enabled ? 5 : 0);
    art::u4(location(terrain, "seaBox"), pond.x, pond.y, pond.enabled ? 1.f / pond.span : 0.f,
            sinf(scene.cam.tilt));
}
} // namespace sea
