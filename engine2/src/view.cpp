#include "view.hpp"
#include "catalog.hpp"
#include "../../studio/blend_pose.h"
#include "../../studio/dynamics.h"
#include <fstream>
#include <filesystem>
#include <iostream>
#include <unordered_map>
#include <stdexcept>
#include <cstddef>
namespace tide {
Point Camera::screen(Point p) const {
    float dx = p.x - x, dy = p.y - y, u = cosf(turn) * dx - sinf(turn) * dy,
          v = sinf(turn) * dx + cosf(turn) * dy;
    return {(w - side) * .5f + scale() * u, h * .5f + scale() * (sinf(tilt) * v - cosf(tilt) * p.z),
            cosf(tilt) * v + sinf(tilt) * p.z};
}
Point Camera::ground(float px, float py) const {
    float u = (px - (w - side) * .5f) / scale(), v = (py - h * .5f) / scale() / sinf(tilt);
    return {x + u * cosf(turn) + v * sinf(turn), y - u * sinf(turn) + v * cosf(turn), 0};
}
void Camera::clamp() {
    x = std::clamp(x, .5f, Width - .5f);
    y = std::clamp(y, .5f, Height - .5f);
}
void Camera::pan(float dx, float dy) {
    auto p = ground((w - side) * .5f + dx, h * .5f + dy);
    x = p.x;
    y = p.y;
    clamp();
}
void Mesh::tri(Point a, Point b, Point c, Color col) {
    v.push_back({a, col});
    v.push_back({b, col});
    v.push_back({c, col});
}
void Mesh::quad(Point a, Point b, Point c, Point d, Color col) {
    tri(a, b, c, col);
    tri(c, d, a, col);
}
void Mesh::draw() const {
    if (v.empty())
        return;
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(3, GL_FLOAT, sizeof(Vertex), &v[0].p);
    glColorPointer(4, GL_FLOAT, sizeof(Vertex), &v[0].c);
    glDrawArrays(GL_TRIANGLES, 0, (int)v.size());
    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
}
namespace {
// OpenGL 2.1 compatibility entry points also work with Windows opengl32.
#define PROC(T, F)                                                                                           \
    auto F = (T)SDL_GL_GetProcAddress(#F);                                                                   \
    if (!F)                                                                                                  \
    throw std::runtime_error(#F)
GLuint shader(const char *vert, const char *frag) {
    PROC(PFNGLCREATESHADERPROC, glCreateShader);
    PROC(PFNGLSHADERSOURCEPROC, glShaderSource);
    PROC(PFNGLCOMPILESHADERPROC, glCompileShader);
    PROC(PFNGLGETSHADERIVPROC, glGetShaderiv);
    PROC(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog);
    PROC(PFNGLCREATEPROGRAMPROC, glCreateProgram);
    PROC(PFNGLATTACHSHADERPROC, glAttachShader);
    PROC(PFNGLLINKPROGRAMPROC, glLinkProgram);
    PROC(PFNGLGETPROGRAMIVPROC, glGetProgramiv);
    PROC(PFNGLDELETESHADERPROC, glDeleteShader);
    auto p = glCreateProgram();
    int ok;
    for (int t : {GL_VERTEX_SHADER, GL_FRAGMENT_SHADER}) {
        auto s = glCreateShader(t);
        const char *src = t == GL_VERTEX_SHADER ? vert : frag;
        glShaderSource(s, 1, &src, nullptr);
        glCompileShader(s);
        glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char buf[2048] = {};
            glGetShaderInfoLog(s, 2047, nullptr, buf);
            throw std::runtime_error(buf);
        }
        glAttachShader(p, s);
        glDeleteShader(s);
    }
    PROC(PFNGLBINDATTRIBLOCATIONPROC, glBindAttribLocation);
    glBindAttribLocation(p, 6, "info");
    glBindAttribLocation(p, 7, "axle");
    glLinkProgram(p);
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok)
        throw std::runtime_error("Shader link failure");
    return p;
}
PFNGLUSEPROGRAMPROC use;
PFNGLGETUNIFORMLOCATIONPROC location;
PFNGLUNIFORM1FPROC uniform1;
float rand01(unsigned i) {
    i *= 0x9e3779b9u;
    i ^= i >> 16;
    i *= 0x85ebca6bu;
    i ^= i >> 13;
    return float(i & 65535) / 65535;
}
struct Model {
    Mesh &mesh;
    Point p;
    float c = 1, s = 0;
    Model(Mesh &m, Point p, float a = 0) : mesh(m), p(p), c(cosf(a)), s(sinf(a)) {}
    Point tr(Point a) const { return {p.x + c * a.x - s * a.y, p.y + s * a.x + c * a.y, p.z + a.z}; }
    void box(float x, float y, float z, float w, float d, float h, Color col) {
        float a = x - w / 2, b = x + w / 2, f = y - d / 2, g = y + d / 2;
        Point q[] = {tr({a, f, z}), tr({b, f, z}), tr({b, g, z}), tr({a, g, z})}, up{0, 0, h};
        float l = c * .21f + s * .3f, r = c * .3f - s * .21f;
        float face[] = {.76f + r, .76f - l, .76f - r, .76f + l};
        for (int i = 0; i < 4; i++) {
            int j = (i + 1) % 4;
            mesh.quad(q[i], q[j], q[j] + up, q[i] + up, col.lit(face[i]));
        }
        mesh.quad(q[0] + up, q[1] + up, q[2] + up, q[3] + up, col.lit(1.1f));
    }
    void cone(float x, float y, float z, float r, float top, float h, Color col, int n = 12) {
        Point mid = tr({x, y, z}), up = {0, 0, h};
        Point a = {1, 0, 0};
        for (int i = 1; i <= n; i++) {
            float t = i * 2 * Pi / n;
            Point b = {cosf(t), sinf(t), 0};
            float k = .8f - .095f * (a.x + b.x) - .155f * (a.y + b.y);
            mesh.quad(mid + a * r, mid + b * r, mid + up + b * top, mid + up + a * top, col.lit(k));
            if (top > 0)
                mesh.tri(mid + up, mid + up + a * top, mid + up + b * top, col.lit(1.12f));
            a = b;
        }
    }
    void beam(Point a, Point b, float r, Color col) {
        a = tr(a);
        b = tr(b);
        auto d = b - a;
        float den = std::max(.001f, hypotf(d.x, d.y));
        Point u = {-r * d.y / den, r * d.x / den, 0}, v = {0, 0, r};
        if (den < .002f) {
            u = {0, r, 0};
            v = {r, 0, 0};
        }
        mesh.quad(a - u - v, a + u - v, b + u - v, b - u - v, col.lit(.5f));
        mesh.quad(a - u + v, a + u + v, b + u + v, b - u + v, col);
        mesh.quad(a - u - v, a - u + v, b - u + v, b - u - v, col.lit(.8f));
        mesh.quad(a + u - v, a + u + v, b + u + v, b + u - v, col.lit(.65f));
    }
};
void oval(Mesh &mesh, Point p, float rx, float ry, Color color, int n = 20) {
    Point last = {p.x + rx, p.y, p.z};
    for (int j = 1; j <= n; j++) {
        float t = j * 2 * Pi / n;
        Point b = p + Point{rx * cosf(t), ry * sinf(t), 0};
        mesh.tri(p, last, b, color);
        last = b;
    }
}
void halo(Mesh &mesh, Point p, float r, float thick, Color color, bool dashed = false) {
    Point a{1, 0, 0};
    for (int j = 1; j <= 64; j++) {
        float t = j * Pi / 32;
        Point b{cosf(t), sinf(t), 0};
        if (!dashed || j % 4 != 0)
            mesh.quad(p + a * r, p + b * r, p + b * (r + thick), p + a * (r + thick), color);
        a = b;
    }
}
void shadow(Mesh &m, Point p, float r) {
    // A soft contact at the footprint, also the inexpensive Low fallback.
    // Vertex alpha keeps the outer edge from forming a hard second shadow.
    p.z = .022f;
    Color middle(0x071726, .49f), edge = middle.alpha(0);
    Point last = p + Point{1.37f * r, 0};
    for (int j = 1; j <= 12; ++j) {
        float angle = j * Pi / 6;
        Point next = p + Point{1.37f * r * cosf(angle), 1.17f * r * sinf(angle)};
        m.v.insert(m.v.end(), {{p, middle}, {last, edge}, {next, edge}});
        last = next;
    }
}
#include "outcrops.inc"
#include "effects.inc"
static GLuint fieldProgram(const char *vert, std::string frag);
#include "aurora.inc"
#include "sun.inc"
#include "radiance.inc"
#include "atmosphere.inc"
#include "post.inc"
} // namespace
void Scene::shutdown() {
    post::shutdown();
    post::releaseCapture();
    sun::shutdown();
}
void Scene::clearPoses() {
    art::poses.clear();
}
unsigned Scene::triangleCount(int slot) const {
    return design(slot) ? art::models[slot].full.count / 3 : 0;
}
void Scene::init(const std::string &assets, bool hidden) {
    use = (PFNGLUSEPROGRAMPROC)SDL_GL_GetProcAddress("glUseProgram");
    location = (PFNGLGETUNIFORMLOCATIONPROC)SDL_GL_GetProcAddress("glGetUniformLocation");
    uniform1 = (PFNGLUNIFORM1FPROC)SDL_GL_GetProcAddress("glUniform1f");
    if (!use || !location || !uniform1)
        throw std::runtime_error("OpenGL 2.1 required");
    art::init(assets);
    if (hidden && std::strcmp(SDL_GetCurrentVideoDriver(), "offscreen") != 0) {
        GLint viewport[4];
        glGetIntegerv(GL_VIEWPORT, viewport);
        post::prepareCapture(viewport[2], viewport[3]);
    }
    const char *vert = R"(#version 120
varying vec3 v;
varying vec4 tone;
void main(){v=gl_Vertex.xyz; tone=gl_Color; gl_Position=gl_ModelViewProjectionMatrix*gl_Vertex;}
)";
    effects = fieldProgram(vert, R"(#version 120
varying vec3 v;
varying vec4 tone;
void main(){
    vec3 c=tone.rgb;
    // Distinguish drifting smoke from sparks, projectile cores and flames.
    if(skyField.w>1.5 && max(c.r,max(c.g,c.b))<.55){
        float beam=sunRay(v)*daylight(v);
        c*=mix(vec3(.66,.73,.91),vec3(1.23,1.12,1.),beam);
        c+=vec3(.20,.162,.12)*beam*skyView.z+.47*combatLight(v,vec3(0.,0.,1.));
    }
    // Billboards can cross z=0 near an impact. Fade at the intersection
    // so the surface light, not a clipped orange polygon, meets the ground.
    float fade=smoothstep(0.,.19,v.z);
    gl_FragColor=vec4(c,tone.a*fade);
})");
    terrain = fieldProgram(vert,
#include "terrain.inc"
    );
    use(terrain);
    art::u1i(location(terrain, "atlas"), 1);
    art::u1i(location(terrain, "habitat"), 2);
    use(0);
    for (auto *layer : {&mask, &habitat}) {
        glGenTextures(1, layer);
        glBindTexture(GL_TEXTURE_2D, *layer);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, Width, Height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    }
}
void Scene::build(const Map &map) {
    if (scenery) {
        glDeleteLists(scenery, 1);
        scenery = 0;
    }
    landscape.v.clear();
    props.v.clear();
    // Static depth and ambient masks are independent of the camera. The
    // fourth channel is rebuilt from visible building footprints at draw time.
    ground.fill(0);
    for (int i = 0; i < Cells; ++i) {
        int t = map.tile[i];
        if (t == Water)
            continue;
        int radius = t == Rock || t == Forest || t == Ore ? 2 : 0;
        for (int y = -radius; y <= radius; ++y)
            for (int x = -radius; x <= radius; ++x) {
                int c = cell(cx(i) + x, cy(i) + y);
                if (!valid(c))
                    continue;
                auto &channel = ground[4 * c + (t == Ore ? 2 : 1)];
                int strength = (t == Forest ? 152 : 235) - 53 * (x * x + y * y);
                if (radius && strength > channel)
                    channel = strength;
            }
    }
    for (int i = 0; i < Cells; ++i)
        if (map.tile[i] == Water) {
            int nearest = 36;
            for (int y = -5; y <= 5; ++y)
                for (int x = -5; x <= 5; ++x) {
                    int c = cell(cx(i) + x, cy(i) + y);
                    if (valid(c) && map.tile[c] != Water)
                        nearest = std::min(nearest, x * x + y * y);
                }
            ground[i * 4] = static_cast<unsigned char>((sqrtf(float(nearest)) - .8f) * 49.f);
        }
    landscape.quad({0, 0}, {Width, 0}, {Width, Height}, {0, Height}, 0xffffff);
    for (int i = 0; i < Cells; i++) {
        int t = map.tile[i];
        Point p = center(i);
        float f = rand01(134 + i), g = rand01(i + 881);
        if (t == Forest) {
            shadow(props, p, .29f);
        } else if (t == Rock) {
            Point offset{.14f * (f - .5f), .18f * (g - .5f), 0};
            shadow(props, p, .91f);
            outcrop(props, p + offset, i, .84f, .76f + g * .84f);
            for (int j = 1; j <= 5; j++) {
                float angle = f * 6.28f + j * 2.4f;
                float size = .1f + .33f * rand01(i * 168 + j);
                float radius = .59f + rand01(i * 73 + j) * .21f;
                Point d{cosf(angle) * radius, sinf(angle) * radius, .009f};
                outcrop(props, p + d, i * 33 + j, size, size * (1.1f + rand01(41 * i + j)));
            }
        } else if (t == Grass || t == Sand) {
            for (int j = 0; j < (t == Grass ? 7 : 3); j++) {
                Point a = p + Point{rand01(i * 77 + j) - .5f, rand01(152 + i * 72 + j) - .5f, .006};
                Model m(props, a, g * 6);
                if (g < .068)
                    m.cone(0, 0, 0, .08, .045, .06, 0xa4987a, 5);
                else if (t == Grass)
                    for (int k = -1; k <= 1; k++)
                        props.tri(a + Point{-.017, 0, 0}, a + Point{.017, 0, 0},
                                  a + Point{k * .082f, .022f, .04f + f * .1f}, Color(0x638140, .7));
            }
        }
    }
    // The non-changing terrain decorations are compiled once per map.
    // Display lists keep even the GL 2.1 compatibility path resident on the GPU.
    if (!editing && !props.v.empty()) {
        scenery = glGenLists(1);
        if (scenery) {
            glNewList(scenery, GL_COMPILE);
            props.draw();
            glEndList();
        }
    }
}
Point Scene::at(const Entity &e) const {
    return {(e.oldX + (e.x - e.oldX) * blend) / U, (e.oldY + (e.y - e.oldY) * blend) / U,
            .03f + (e.kind == Jet ? (e.oldAir + blend * (e.air - e.oldAir)) / Hz *
                                        (e.fixedWing() ? 2.46f + .083f * (e.id % 4)
                                                       : 1.54f + .08f * sinf(time * 3 + e.id))
                                  : 0.f)};
}
int Scene::pick(const World &world, float x, float y) const {
    int id = 0;
    float depth = -100;
    for (auto &[key, e] : world.units) {
        if (!world.visible(me, e))
            continue;
        Point v = at(e), q = cam.screen(v);
        float r = e.stats().radius ? 1.41f : e.kind == Scout ? .29f : .55f;
        float h = e.building() ? 1.55f : e.kind == Scout ? .75f : .52f;
        auto foot = cam.ground(x, y + cam.scale() * cosf(cam.tilt) * v.z);
        if ((fabsf(foot.x - v.x) < r && fabsf(foot.y - v.y) < r) ||
            (fabsf(x - q.x) < cam.scale() * r * .88f && y <= q.y &&
             y >= q.y - cam.scale() * h * cosf(cam.tilt))) {
            if (q.z > depth) {
                id = key;
                depth = q.z;
            }
        }
    }
    return id;
}

namespace {
constexpr unsigned Sun = 0xffb437, Ice = 0x71fbef;
} // namespace

// Render one portrait per chassis and paint scheme before the frame.
// Reuse it for every production card without rerunning the rig each frame.
void Scene::preparePortrait(int slot, int side) {
    auto &image = portraits[side * CardLimit + slot];
    if (image)
        return;
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    glViewport(0, 0, 192, 144);
    glEnable(GL_SCISSOR_TEST);
    glScissor(0, 0, 192, 144);
    glClearColor(.09f, .17f, .24f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-4.7, 4.7, 3.525, -3.525, -160, 160);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    Scene studio;
    studio.exhibit = slot;
    studio.livery = side;
    studio.time = 1.84f;
    studio.cam.x = studio.cam.y = 0;
    studio.cam.turn = slot >= 300 ? -.68f : .16f;
    studio.cam.tilt = slot >= 200 && slot < 265 ? .31f : .68f;
    glRotatef(90 - studio.cam.tilt * 180 / Pi, 1, 0, 0);
    glRotatef(studio.cam.turn * 180 / Pi, 0, 0, 1);
    art::queue.clear();
    art::palettes.clear();
    art::exhibit(studio);
    auto &piece = art::queue.back();
    piece.pos.y = 0;
    piece.pos.z = -.5f * piece.scale * (art::models[slot].top + art::models[slot].bottom);
    piece.aim = piece.yaw;
    sun::reset();
    radiance::reset();
    sky::apply(art::program, studio, true);
    art::render(studio, false);
    art::poses.erase(-1);
    glGenTextures(1, &image);
    glBindTexture(GL_TEXTURE_2D, image);
    glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 0, 0, 192, 144, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glDisable(GL_SCISSOR_TEST);
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
}
void Painter::portrait(unsigned texture, float x, float y, float w, float h, bool locked) {
    flush();
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture);
    float f = locked ? .59f : 1.f;
    glColor4f(f, f, f, 1);
    glBegin(GL_QUADS);
    glTexCoord2i(0, 1);
    glVertex2f(x, y);
    glTexCoord2i(1, 1);
    glVertex2f(x + w, y);
    glTexCoord2i(1, 0);
    glVertex2f(x + w, y + h);
    glTexCoord2i(0, 0);
    glVertex2f(x, y + h);
    glEnd();
    glDisable(GL_TEXTURE_2D);
}
void Scene::render(const World &g) {
    shadows.v.clear();
    actors.v.clear();
    markers.v.clear();
    lights.v.clear();
    Plume plume(lights, cam);
    auto onScreen = [&](Point p) {
        auto q = cam.screen(p);
        float r = cam.scale() * (detail() ? 6 : 3);
        return q.x >= -r && q.x <= cam.w + r && q.y >= -r && q.y <= cam.h + r;
    };
    for (int i = 0; i < Cells; i++)
        if (g.map.amount[i] && onScreen(center(i)) && (reveal || g.players[me].sight[i])) {
            auto p = center(i);
            shadow(shadows, p, .63);
            minerals(actors, p, i, std::min(g.map.amount[i] / 3600.f, 1.f));
        }
    auto line = [&](Point a, Point b, Color col) {
        Point d = b - a;
        float len = hypotf(d.x, d.y);
        if (len < .04)
            return;
        Point n = {-.027f * d.y / len, .027f * d.x / len, 0};
        for (float f = 0; f < len; f += .39f) {
            Point u = a + d * (f / len), v = a + d * std::min(1.f, (f + .24f) / len);
            markers.quad(u + n, u - n, v - n, v + n, col);
        }
    };
    art::begin(*this);
    if (exhibit)
        art::exhibit(*this);
    else {
        for (int i = 0; i < Cells; i++)
            if (g.map.tile[i] == Forest && (reveal || g.players[me].sight[i]) && onScreen(center(i))) {
                art::Instance tree{};
                tree.slot = 80 + i % 4;
                tree.seed = rand01(i + 323);
                tree.yaw = tree.seed * 6.28f;
                tree.pos = center(i);
                tree.scale = (1.6f + rand01(i + 426) * .7f) / std::max(1.f, art::models[tree.slot].top);
                art::queue.push_back(tree);
            }
        for (auto &[c, item] : g.map.placements)
            if ((editing || fieldRole(item.slot) < 0) && (reveal || g.players[me].sight[c]) &&
                onScreen(center(c)))
                art::object(*this, c, item);
        if (!editing) {
            for (auto &f : g.effects)
                if (f.slot && radiance::visible(*this, g, {float(f.x) / U, float(f.y) / U}))
                    art::remnant(*this, f);
            for (auto &s : g.shots)
                if (s.kind == Array && g.players[s.side].faction == Ember) {
                    float u = 1 - (s.life + 1 - blend) / s.total;
                    Point tip{float(s.tx) / U, float(s.ty) / U, 9 * (1 - u)};
                    if (!radiance::visible(*this, g, tip))
                        continue;
                    Model trail(lights, tip);
                    trail.cone(0, 0, 0, 0, .16, .34, 0xe44328, 10);
                    trail.cone(0, 0, .34, .16, .16, .78, 0xddddcf, 10);
                    trail.cone(0, 0, 1.12, .18, .03, .58, Color(0xffae48).lit(2), 9);
                    trail.cone(0, 0, 1.7, .08, .43, 1.22, Color(0xccccbb, .47), 10);
                }
        }
    }
    if (!editing && !exhibit)
        for (auto &[id, e] : g.units) {
            if (e.carrier || (!reveal && !g.visible(me, e)))
                continue;
            Point p = at(e);
            if (!onScreen(p) && !selected.count(id))
                continue;
            Point base{p.x, p.y, .054f};
            float r = e.stats().radius ? 1.8f : e.kind == Scout ? .28f : e.kind == Boat ? 1.f : .71f;
            // Airborne shadows are cast from the animated mesh above Low.
            if (e.kind == Jet && e.air) {
                if (!detail())
                    shadow(shadows, base + Point{p.z * -.702f, p.z * .892f, 0}, .54f);
            } else if (cam.scale() >= 19 || e.building())
                shadow(shadows, base, e.kind == Jet ? .62 : r);
            if (selected.count(id) || hover == id) {
                Color col = e.side == me ? 0x84ffcf : g.allied(e.side, me) ? 0x79c8ff : 0xff7657;
                halo(markers, base, r, .045, col);
                if (selected.count(id) && e.kind == Rig) {
                    Color area(g.canDeploy(e) ? 0x40f7bd : 0xff6840, .48f);
                    for (int y = -1; y <= 1; y++)
                        for (int x = -1; x <= 1; x++) {
                            Point p = center(e.pos()) + Point{float(x), float(y), .06f};
                            markers.quad(p + Point{-.47, -.47}, p + Point{.47, -.47}, p + Point{.47, .47},
                                         p + Point{-.47, .47}, area);
                        }
                }
                if (selected.count(id)) {
                    if (range && e.stats().range)
                        halo(markers, base, e.reach(), .047, col.alpha(.68), true);
                    int dst = e.building() ? e.rally : e.moveTo;
                    if (valid(dst))
                        line(base, center(dst) + Point{0, 0, .05}, col);
                    if (auto t = g.find(e.focus); t && g.visible(me, *t))
                        line(base, at(*t), 0xff6842);
                }
            }
            if (e.shield || e.disabled || e.burn || e.hidden) {
                Color tone(e.disabled ? 0xc282fe : e.burn ? 0xff783d : e.shield ? 0x75dffe : 0xbfc6d7, .54f);
                halo(markers, base, e.stats().radius ? 1.71f : .63f, .046f, tone, true);
            }
            art::actor(*this, g, e, p);
            if ((e.burn || e.hp < e.stats().hp * .45f) && e.ready()) {
                bool site = e.building();
                Point q = p + Point{0, 0, site ? 1.f : e.kind == Jet ? .12f : .38f};
                if (detail())
                    plume.burning(q, site ? 1.f : .44f, time, id);
                else
                    plume.puff(q, .37f, Color(0xeb7736, .88f));
            }
        }
    if (valid(target) && ghost >= 0) {
        int r = g.players[me].item(ghost).radius;
        bool ok = g.canBuild(me, ghost, target);
        Color col(ok ? 0x50ffab : 0xff5f43, .53);
        for (int y = -r; y <= r; y++)
            for (int x = -r; x <= r; x++) {
                Point p = center(target) + Point{float(x), float(y), .14};
                markers.quad(p + Point{-.48, -.48}, p + Point{.48, -.48}, p + Point{.48, .48},
                             p + Point{-.48, .48}, col);
            }
    }
    if (valid(signal) && time - signalTime < .7f)
        halo(markers, center(signal) + Point{0, 0, .05}, .25f + (time - signalTime) * .96f, .06,
             Color(Ice, 1 - (time - signalTime) / .7f));
    // Render the posed geometry twice. Both passes must use the same
    // interpolation sample, visibility set and articulated transforms.
    radiance::prepare(*this, g);
    const bool mapped = sun::render(*this);
    post::begin(*this);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glClearColor(.018, .038, .062, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, cam.w, cam.h, 0, -160, 160);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef((cam.w - cam.side) / 2, cam.h / 2, 0);
    glScalef(cam.scale(), cam.scale(), 1);
    glRotatef(90 - cam.tilt * 180 / Pi, 1, 0, 0);
    glRotatef(cam.turn * 180 / Pi, 0, 0, 1);
    glTranslatef(-cam.x, -cam.y, 0);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    std::array<unsigned char, Cells * 4> tex{};
    for (int i = 0; i < Cells; i++) {
        auto *q = tex.data() + 4 * i;
        int t = g.map.tile[i];
        q[0] = 255 * (t == Road);
        q[1] = 255 * (t == Sand);
        q[2] = 255 * (t == Water);
        auto fog = g.players[me].sight[i];
        q[3] = reveal || fog == 2 ? 255 : fog ? 103 : 0;
    }
    auto layer = ground;
    if (!editing && !exhibit)
        for (auto &[id, e] : g.units) {
            if (!e.building() || e.kind == Pier || (!reveal && !g.visible(me, e)))
                continue;
            int size = e.stats().radius ? 2 : 1;
            for (int y = -size; y <= size; ++y)
                for (int x = -size; x <= size; ++x) {
                    int i = cell(cx(e.pos()) + x, cy(e.pos()) + y);
                    if (!valid(i) || g.map.tile[i] == Water)
                        continue;
                    int strength = 255;
                    if (abs(x) == size || abs(y) == size)
                        strength = (abs(x) + abs(y) == 2 * size) ? 44 : 139;
                    if (e.work)
                        strength = strength * (e.duration - e.work) / e.duration;
                    auto &p = layer[i * 4 + 3];
                    p = std::max<int>(p, strength);
                }
        }
    art::active(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, habitat);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, Width, Height, GL_RGBA, GL_UNSIGNED_BYTE, layer.data());
    art::active(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, art::maps[0]);
    art::active(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mask);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, Width, Height, GL_RGBA, GL_UNSIGNED_BYTE, tex.data());
    sky::apply(terrain, *this);
    art::u2(location(terrain, "eyeDir"), sinf(cam.turn), cosf(cam.turn));
    uniform1(location(terrain, "clock"), time);
    uniform1(location(terrain, "quality"), detail() ? 1 : 0);
    uniform1(location(terrain, "field"), 1);
    landscape.draw();
    uniform1(location(terrain, "field"), -1);
    if (scenery)
        glCallList(scenery);
    else
        props.draw();
    uniform1(location(terrain, "field"), 0);
    shadows.draw();
    // Fallback for devices without a shadow target. A stencil
    // keeps overlapping faces from darkening a single shadow repeatedly.
    if (detail() && !mapped) {
        use(0);
        glEnable(GL_STENCIL_TEST);
        glStencilFunc(GL_EQUAL, 0, 255);
        glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);
        glDepthMask(GL_FALSE);
        glPushMatrix();
        GLfloat flatten[] = {1, 0, 0, 0, 0, 1, 0, 0, -.702, .892, 0, 0, 0, 0, .041, 1};
        glMultMatrixf(flatten);
        glColor4f(.024, .058, .092, .36);
        glEnableClientState(GL_VERTEX_ARRAY);
        for (auto *m : {&actors, &props})
            if (!m->v.empty() && (m != &props || cam.scale() > 19)) {
                glVertexPointer(3, GL_FLOAT, sizeof(Vertex), &m->v[0].p);
                glDrawArrays(GL_TRIANGLES, 0, int(m->v.size()));
            }
        glDisableClientState(GL_VERTEX_ARRAY);
        art::render(*this, true);
        glPopMatrix();
        glDepthMask(GL_TRUE);
        glDisable(GL_STENCIL_TEST);
        use(terrain);
    }
    markers.draw();
    actors.draw();
    sky::apply(art::program, *this);
    if (audit) {
        PROC(PFNGLGENQUERIESPROC, glGenQueries);
        PROC(PFNGLBEGINQUERYPROC, glBeginQuery);
        PROC(PFNGLENDQUERYPROC, glEndQuery);
        PROC(PFNGLGETQUERYOBJECTUIVPROC, glGetQueryObjectuiv);
        PROC(PFNGLDELETEQUERIESPROC, glDeleteQueries);
        GLuint id = 0;
        glGenQueries(1, &id);
        glBeginQuery(GL_SAMPLES_PASSED, id);
        art::render(*this, false);
        glEndQuery(GL_SAMPLES_PASSED);
        glGetQueryObjectuiv(id, GL_QUERY_RESULT, &drawn);
        glDeleteQueries(1, &id);
    } else
        art::render(*this, false);
    use(0);
    for (auto &s : g.shots) {
        if (s.kind == Array)
            continue;
        auto [p, tail, color] = radiance::tracer(*this, g, s);
        radiance::flare(plume, *this, g, s, color);
        if (!radiance::visible(*this, g, p))
            continue;
        Model m(lights, p);
        m.beam({}, tail, .027f, color);
        m.beam({}, tail * .48f, .016f, Color(0xfff7d9).lit(1.7f));
        if (detail())
            plume.puff(p, .151f, Color(color, .68f));
    }
    for (auto f : g.effects) {
        if (!radiance::visible(*this, g, {float(f.x) / U, float(f.y) / U}))
            continue;
        float u = (f.age + blend) / (f.type == 5 ? 71.f : 22.f);
        Point p{float(f.x) / U, float(f.y) / U, .22f};
        if (f.air)
            p.z += f.air * 2.4f / Hz;
        if (f.type >= 6) {
            float fade = 1 - (f.age + blend) / (f.type == 7 ? 301 : 47);
            float age = (f.age + blend) / Hz;
            if (f.type == 7) {
                halo(lights, p, 4, .15, Color(0xb6fc3c, fade * .8f));
                for (int j = 0; j < 38; j++) {
                    Point q = p + Point{cosf(4 * j) * 3.6f * rand01(j), sinf(4 * j) * 3.6f * rand01(j),
                                        .1f * fmodf(age + j * .4f, 3)};
                    Model vapour(lights, q);
                    vapour.cone(0, 0, 0, .46f, .15f, .64f, Color(0xa1ec3b, fade * .27f), 7);
                }
                if (age < 2.8f) {
                    float high = std::min(1.f, age * 1.4f);
                    Model cloud(lights, p);
                    cloud.cone(0, 0, 0, 1.55f, .43f, 3.2f * high, Color(0xe97025, 1 - age * .32f), 14);
                    for (int j = 0; j < 18; j++) {
                        float a = j * Pi / 9;
                        cloud.cone(cosf(a) * 1.36f * high, sinf(a) * 1.36f * high, 2.55f * high, .93f, .46f,
                                   1.11f, Color(j % 2 ? 0xfba22a : 0xab572a, 1 - age * .32f), 9);
                    }
                }
            } else {
                Color c(f.type == 6 ? 0x66e9ff : 0xda67ff, fade);
                halo(lights, p, age * 2.65f, .15f, c);
                if (f.type == 6 && age < .9f) {
                    Model thunder(lights, p);
                    Point last{};
                    for (int i = 1; i <= 14; i++) {
                        Point n{rand01(i + f.age / 2) - .5f, rand01(i * 9 + f.age / 2) - .5f, i * .51f};
                        thunder.beam(last, n, .075f, c.lit(2));
                        last = n;
                    }
                }
            }
            continue;
        }
        float r = f.type == 5 ? 2.6f : f.type == 1 ? 1 : f.type == 3 ? 5 : f.type == 4 ? .15f : .54f;
        if (f.type == 2 || f.type == 3) {
            halo(lights, p, r * u, .058f, Color(0x72ffbf, 1 - u));
            continue;
        }
        if (detail() && onScreen(p))
            plume.burst(p, r, u, f.x + f.y);
        else if (onScreen(p))
            plume.puff(p, r * (.44f + u), Color(Sun, 1 - u));
    }
    glDepthMask(GL_FALSE);
    if (!lights.v.empty()) {
        sky::apply(effects, *this);
        lights.draw();
        use(0);
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_DEPTH_TEST);
    post::finish(*this);
    glBindTexture(GL_TEXTURE_2D, 0);
}
void Painter::clear() {
    for (auto &t : cache)
        glDeleteTextures(1, &t.second.tex);
    cache.clear();
    for (auto &f : fonts)
        TTF_CloseFont(f.second);
    fonts.clear();
}
void Painter::begin(int w, int h, float s) {
    if (s != scale || cache.size() > 660)
        clear();
    scale = s;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, w / s, h / s, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}
void Painter::flush() {
    ink.draw();
    ink.v.clear();
}
void Painter::rect(float x, float y, float w, float h, Color c) {
    ink.quad({x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}, c);
}
void Painter::line(float x, float y, float u, float v, float size, Color c) {
    float d = .5f * size / std::max(.001f, hypotf(u - x, v - y));
    Point n{(v - y) * d, (x - u) * d}, a{x, y}, b{u, v};
    ink.quad(a + n, a - n, b - n, b + n, c);
}
void Painter::outline(float x, float y, float w, float h, Color c, float size) {
    rect(x, y, w, size, c);
    rect(x, y, size, h, c);
    rect(x + w - size, y, size, h, c);
    rect(x, y + h - size, w, size, c);
}
void Painter::circle(float x, float y, float r, Color c, int n) {
    oval(ink, {x, y}, r, r, c, n);
}
float Painter::text(std::string str, float x, float y, int pt, Color c, bool bold, int align) {
    if (str.empty())
        return 0;
    int size = std::max(8, (int)lround(pt * scale)), key = bold ? -size : size;
    auto &font = fonts[key];
    if (!font) {
        font = TTF_OpenFont((assets + (bold ? "/Display.ttf" : "/Interface.ttf")).c_str(), size);
        if (!font)
            throw std::runtime_error(TTF_GetError());
    }
    auto &t = cache[std::to_string(key) + "|" + str];
    if (!t.tex) {
        auto b = TTF_RenderUTF8_Blended(font, str.c_str(), {255, 255, 255, 255});
        if (!b)
            return 0;
        auto f = SDL_ConvertSurfaceFormat(b, SDL_PIXELFORMAT_RGBA32, 0);
        SDL_FreeSurface(b);
        if (!f)
            return 0;
        glGenTextures(1, &t.tex);
        glBindTexture(GL_TEXTURE_2D, t.tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        t.w = f->w;
        t.h = f->h;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, t.w, t.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, f->pixels);
        SDL_FreeSurface(f);
    }
    flush();
    float w = t.w / scale, h = t.h / scale;
    x = roundf((x - align * w / 2) * scale) / scale;
    y = roundf(y * scale) / scale;
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, t.tex);
    glColor4f(c.r, c.g, c.b, c.a);
    glBegin(GL_QUADS);
    glTexCoord2i(0, 0);
    glVertex2f(x, y);
    glTexCoord2i(1, 0);
    glVertex2f(x + w, y);
    glTexCoord2i(1, 1);
    glVertex2f(x + w, y + h);
    glTexCoord2i(0, 1);
    glVertex2f(x, y + h);
    glEnd();
    glDisable(GL_TEXTURE_2D);
    return w;
}
} // namespace tide
