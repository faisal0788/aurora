#include "view.hpp"
#include "debris.hpp"
#include "catalog.hpp"
#include "campaign.hpp"
#include "../../studio/blend_pose.h"
#include "../../studio/dynamics.h"
#include <fstream>
#include <filesystem>
#include <iostream>
#include <unordered_map>
#include <stdexcept>
#include <cstddef>
#include <cstring>
#include <sstream>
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
#ifdef TIDE_NATIVE
    return ::tide::gpu::createShader(vert, frag);
#else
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
#endif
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
// Downed rotors and fixed-wing aircraft start their fall at different heights.
static float effectHeight(const Effect &f) {
    return f.air * (f.slot && !Entity::fixedWingSlot(f.slot) ? 1.54f : 2.46f) / Hz;
}
#include "aurora.inc"
#include "sun.inc"
#include "motion.inc"
#include "rockets.inc"
#include "radiance.inc"
#include "ashfall_fx.inc"
#include "weather_fx.inc"
#include "night.inc"
#include "atmosphere.inc"
#include "post.inc"
#include "sea.inc"
#include "lighthouse.inc"
#include "profiling.inc"
} // namespace
void Scene::endFrame() {
    gpuProfile.mark(GPUProfile::End);
#ifdef TIDE_NATIVE
    // Gallery, audit and benchmark frames can run with no swapchain.
    if (::tide::gpu::screen.headless)
        ::tide::gpu::device::flush();
#endif
}
void Scene::shutdown() {
    motionfx::reset();
    if (hangar)
        glDeleteTextures(1, &hangar);
    weatherfx::shutdown();
    gpuProfile.shutdown();
    post::shutdown();
    post::releaseCapture();
    night::shutdown();
    sky::shutdown();
    sea::shutdown();
    sun::shutdown();
}
void Scene::clearPoses() {
    post::invalidate();
    motionfx::reset();
    art::poses.clear();
    glides.clear();
    slips.clear();
    followed = -1;
    finishedAt = -1;
    tick = 0;
    afterMatch = 0;
}
unsigned Scene::triangleCount(int slot) const {
    return design(slot) ? art::models[slot].full.count / 3 : 0;
}
void Scene::init(const std::string &assets, bool hidden) {
    use = (PFNGLUSEPROGRAMPROC)SDL_GL_GetProcAddress("glUseProgram");
    location = (PFNGLGETUNIFORMLOCATIONPROC)SDL_GL_GetProcAddress("glGetUniformLocation");
    uniform1 = (PFNGLUNIFORM1FPROC)SDL_GL_GetProcAddress("glUniform1f");
    if (!use || !location || !uniform1)
        throw std::runtime_error("Renderer is missing required shader commands");
    art::init(assets);
    auto *bay = SDL_LoadBMP((assets + "/Hangar.bmp").c_str());
    if (!bay)
        throw std::runtime_error(SDL_GetError());
    auto *pixels = convertSurface(bay, SDL_PIXELFORMAT_RGB24);
    SDL_FreeSurface(bay);
    if (!pixels)
        throw std::runtime_error(SDL_GetError());
    glGenTextures(1, &hangar);
    glBindTexture(GL_TEXTURE_2D, hangar);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, pixels->w, pixels->h, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels->pixels);
    SDL_FreeSurface(pixels);
    glBindTexture(GL_TEXTURE_2D, 0);
    weatherfx::init();
    gpuProfile.init();
#ifdef TIDE_NATIVE
    (void)hidden;
#else
    if (hidden && std::strcmp(SDL_GetCurrentVideoDriver(), "offscreen") != 0) {
        GLint viewport[4];
        glGetIntegerv(GL_VIEWPORT, viewport);
        post::prepareCapture(viewport[2], viewport[3]);
    }
#endif
    const char *vert = R"(#version 120
varying vec3 v;
varying vec4 tone;
uniform float clock,field;
uniform vec4 weather, climateDust;
void main(){
    v=gl_Vertex.xyz;
    tone=gl_Color;
    if(field<-.5 && abs(tone.a-.463)<.0015 && tone.g>.16 && v.z>.01){
        // Short grass follows the tree canopy gust. Roots stay fixed.
        float gust=sin(clock*1.37+dot(v.xy,vec2(.63,-.56)));
        float flutter=sin(clock*3.52+v.y*7.42+v.x*3.18);
        vec2 sway=vec2(-.91,.42)*(.137*gust+.079*flutter);
        if(weather.z>.2 && climateDust.w>0.){
            vec2 wind=vec2(.845,.535);
            float wave=sin(2.89*climateDust.w-dot(v.xy,wind)*.82);
            sway+=wind*weather.z*weather.z*(.68+.34*wave+.16*flutter);
        }
        v.xy+=sway*v.z;
    }
    gl_Position=gl_ModelViewProjectionMatrix*vec4(v,1.);
}
)";
    effects = fieldProgram(vert, R"(#version 120
varying vec3 v;
varying vec4 tone;
uniform sampler2D sight;
// Advect density in world space. The same plume keeps its texture under
// camera movement. Leave the low tiers on the untextured particle path.
float grain(vec3 p){
    p=fract(p*vec3(.1031,.1030,.0973));
    p+=dot(p,p.yzx+33.33);
    return fract((p.x+p.y)*p.z);
}
float density(vec3 p){
    vec3 i=floor(p),f=fract(p);
    f=f*f*(3.-2.*f);
    vec3 x=vec3(1.,0.,0.),y=x.zxy,z=x.yzx;
    vec2 bottom=vec2(grain(i),grain(i+y)),top=vec2(grain(i+z),grain(i+y+z));
    bottom=mix(bottom,vec2(grain(i+x),grain(i+x+y)),f.x);
    top=mix(top,vec2(grain(i+x+z),grain(i+1.)),f.x);
    vec2 sides=mix(bottom,top,f.z);
    return mix(sides.x,sides.y,f.y);
}
void main(){
    vec3 c=tone.rgb;
    float alpha=tone.a;
    bool smoke=max(c.r,max(c.g,c.b))<.55;
    bool flame=c.r>1.28 && c.r>1.42*c.g && c.b<.59;
    if(skyField.w>1.5 && (smoke||flame)){
        // Advect the coarse plume and shear finer eddies upwards. Short
        // flames stretch vertically, with a hotter core inside each curl.
        vec3 drift=vec3(vec2(.19,.12)*(1.+1.34*weather.z),flame?1.47:.76)*skyField.z;
        vec3 q=(v-drift)*(flame?6.24:3.85);
        q.z*=flame?.59:.87;
        float coarse=density(q);
        q.xy+=vec2(.73,-.58)*(coarse-.5);
        float eddy=density(2.47*q+4.3);
        float detail=density(6.27*q+vec3(0.,0.,skyField.z));
        float grain=.50*coarse+.32*eddy+.18*detail;
        float billow=smoothstep(.26,.74,grain);
        if(smoke){
            float beam=sunRay(v)*daylight(v);
            alpha=clamp(alpha*(.29+1.56*billow),0.,1.);
            c*=mix(vec3(.66,.73,.91),vec3(1.23,1.12,1.),beam)*(.63+.64*billow);
            c+=vec3(.20,.162,.12)*beam*skyView.z+.31*combatLight(v,vec3(0.,0.,1.));
        }else{
            float heat=smoothstep(.27,.87,grain+.16*alpha);
            float core=heat*heat;
            c=mix(c,vec3(1.24+heat,.12+1.03*core,.027+.45*core*core),.79);
            alpha=clamp(alpha*(.16+1.54*billow),0.,1.);
        }
    }
    if(skyField.w>1.5 && v.z<.05 && c.b>.98 && c.g>.95){
        vec3 water=vec3(v.xy*12.,skyField.z*1.26);
        alpha*=smoothstep(.21,.72,.67*density(water)+.33*density(3.43*water));
    }
    // Billboards fade at the intersection with the ground. Low-lying
    // water foam stays visible even when viewed at a grazing angle.
    float fade=smoothstep(0.,c.b>c.r && c.b>.75?.052:.19,v.z);
    float fog=texture2D(sight,v.xy/vec2(64.,44.)).a;
    gl_FragColor=vec4(c,alpha*fade*smoothstep(.43,.88,fog));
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
    post::invalidate();
    sky::build(map);
    sea::build(map);
    motionfx::reset();
    if (scenery) {
        glDeleteLists(scenery, 1);
        scenery = 0;
    }
    landscape.v.clear();
    props.v.clear();
    // Static depth and ambient masks are independent of the camera. The
    // fourth channel is rebuilt from visible building footprints at draw time.
    ground.fill(0);
    // Let the authored terrain drive the palette, including user maps.
    // An exposed volcanic pass and a forested inlet use the same atlas.
    const auto count = [&](Tile tile) { return std::count(map.tile.begin(), map.tile.end(), tile); };
    region = map.region;
    const int story = Campaign::recognize(map);
    lighthouse = story < 0 ? -1 : Campaign::lighthouse(story);
    aridity = std::clamp(.70f + count(Rock) / 800.f - count(Forest) / 255.f, -1.f, 1.f);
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
    constexpr float apron = 26;
    landscape.quad({-apron, -apron}, {Width + apron, -apron}, {Width + apron, Height + apron},
                   {-apron, Height + apron}, 0xffffff);
    for (int i = 0; i < Cells; i++) {
        int t = map.tile[i];
        Point p = center(i);
        if (t == Forest) {
            if (!map.region)
                shadow(props, p, .29f);
        } else if (t == Rock) {
            shadow(props, p, .81f);
            shelf(props, map, i);
        } else if (t == Road) {
            roadside(props, map, i);
        } else if ((t == Grass || t == Sand) && map.region != Frostline &&
                   !(map.region == Saltwind && t == Sand && i % 8))
            groundCover(props, map, i);
    }
    if (valid(lighthouse))
        gannet::tower(props, lighthouse);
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
// Use one visual anchor for the model, shadow, selection and picking. The
// simulation owns the exit tile immediately, even while the unit rolls out.
float Scene::exitProgress(const Entity &e) const {
    auto &r = e.release;
    if (r.tick < 0 || e.building() || e.carrier || e.shooting || tick < r.tick)
        return 1;
    // A released unit alone must not give away an unseen producer. Explored
    // (dim) terrain does not count as current sight, even for the exit lane.
    if (!reveal && e.side != me &&
        (!valid(r.factory) || !valid(r.exit) || rolloutSight[r.factory] != 2 || rolloutSight[r.exit] != 2))
        return 1;
    return std::min(1.f, (tick - r.tick + blend + afterMatch) / (e.stats().infantry() ? 9.f : 13.f));
}
void Scene::separate(const World &g) {
    spacing.clear();
    if (strategic() || reduceMotion)
        return;
    struct Hull {
        int id, next;
        Point p, axis;
        float length;
        bool boat;
    };
    std::vector<Hull> hulls;
    std::array<int, Cells> first;
    first.fill(-1);
    for (auto &[id, e] : g.units) {
        if (e.building() || e.stats().infantry() || e.kind == Jet || !e.ready() || exitProgress(e) < 1 ||
            (!reveal && e.side != me && !g.visible(me, e)))
            continue;
        Point p = at(e);
        int c = cell(int(floorf(p.x)), int(floorf(p.y)));
        if (!valid(c))
            continue;
        float yaw = atan2f(float(e.dy), float(e.dx));
        if (auto pose = art::poses.find(id); pose != art::poses.end())
            yaw = pose->second.yaw;
        int slot = e.skin ? e.skin : fleetSlot(g.players[e.side].faction, e.kind);
        auto &m = art::models[slot];
        hulls.push_back({id, first[c], p, {cosf(yaw), sinf(yaw), 0},
                         std::clamp(m.radius * m.fieldScale * .82f, .40f, .84f), e.kind == Boat});
        first[c] = int(hulls.size()) - 1;
    }
    for (auto &a : hulls) {
        Point push{};
        int x = int(floorf(a.p.x)), y = int(floorf(a.p.y));
        for (int j = -1; j <= 1; ++j)
            for (int i = -1; i <= 1; ++i) {
                int c = cell(x + i, y + j);
                for (int n = valid(c) ? first[c] : -1; n >= 0; n = hulls[n].next) {
                    auto &b = hulls[n];
                    if (b.id == a.id || b.boat != a.boat)
                        continue;
                    Point d = a.p - b.p;
                    float gap = hypotf(d.x, d.y);
                    if (gap < .05f)
                        continue;
                    d = d * (1 / gap);
                    auto reach = [&](const Hull &h) {
                        float along = d.x * h.axis.x + d.y * h.axis.y;
                        return .37f + (h.length - .37f) * along * along;
                    };
                    push = push + d * (.5f * std::max(0.f, reach(a) + reach(b) - gap));
                }
            }
        float size = hypotf(push.x, push.y);
        if (size > .004f) // Saturate well inside the cell so the hull never appears off its lane.
            spacing[a.id] = push * (.23f * tanhf(size / .23f) / size);
    }
}
#include "glide.inc"
Point Scene::at(const Entity &e) const {
    Point p{(e.oldX + (e.x - e.oldX) * blend) / U, (e.oldY + (e.y - e.oldY) * blend) / U,
            .03f + (e.kind == Jet
                        ? (e.oldAir + blend * (e.air - e.oldAir)) / Hz *
                              (e.fixedWing() ? 2.46f + .083f * (e.id % 4)
                                             : 1.54f + (reduceMotion ? 0 : .08f * sinf(time * 3 + e.id)))
                        : 0.f)};
    if (auto *s = glide(e)) {
        p.x = s->from.x + (s->to.x - s->from.x) * blend;
        p.y = s->from.y + (s->to.y - s->from.y) * blend;
    }
    float u = exitProgress(e);
    if (u < 1) {
        Point lane = center(e.release.exit) - center(e.release.factory);
        float length = hypotf(lane.x, lane.y);
        float reach = e.kind == Boat || e.kind == Jet ? .48f : e.stats().infantry() ? .77f : 1.02f;
        float ease = u * u * (3 - 2 * u);
        if (art::frontExit(e, lane) && !reduceMotion) {
            Point offset = art::releaseRamp(lane, u).point - lane;
            Point rally = p - center(e.release.exit);
            rally.z = 0;
            p = p + offset - rally * (1 - ease);
        } else {
            // A blocked front can force a rear service exit. Keep the hull
            // clear of the wall even on the first visible frame.
            if (e.stats().producer == Mill)
                reach = std::max(0.f, length - 1.67f);
            p = p - lane * (std::min(.68f, reach / std::max(.01f, length)) * (1 - ease));
        }
    }
    if (u < 1 && !reveal && e.side != me) {
        int c = cell(int(floorf(p.x)), int(floorf(p.y)));
        if (!valid(c) || rolloutSight[c] != 2)
            return center(e.pos()) + Point{0, 0, p.z};
    }
    if (auto shift = spacing.find(e.id); shift != spacing.end())
        p = p + shift->second;
    return p;
}
#include "region_art.inc"
int Scene::pick(const World &world, float x, float y) const {
    int id = 0;
    float depth = -100;
    for (auto &[key, e] : world.units) {
        if (e.carrier || (!reveal && !world.visible(me, e)))
            continue;
        Point v = at(e), q = cam.screen(v);
        float r = e.stats().radius ? 1.41f : e.stats().infantry() ? .29f : .55f;
        float h = e.building() ? 1.55f : e.stats().infantry() ? .59f : .52f;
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

#include "hangar.inc"

// Draw an isolated mesh. Keeping the background, projection and lighting fixed
// lets the model audit distinguish silhouette motion from animated materials.
static void studioPose(int slot, int side, int width, int height, float t, bool card, int mode = 0,
                       int rank = 0) {
    glViewport(0, 0, width, height);
    glEnable(GL_SCISSOR_TEST);
    glScissor(0, 0, width, height);
    if (card)
        glClearColor(0, 0, 0, 0);
    else
        glClearColor(.09f, .17f, .24f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float scale = card ? 4.05f : 4.7f;
    glOrtho(-scale, scale, .75f * scale, -.75f * scale, -160, 160);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    Scene studio;
    studio.exhibit = slot;
    studio.livery = side;
    studio.time = studio.examine = t;
    studio.motion = mode;
    studio.cam.x = studio.cam.y = 0;
    studio.cam.turn = slot >= 300 ? -.68f : .16f;
    studio.cam.tilt = slot >= 200 && slot < 265 ? .31f : .68f;
    glRotatef(90 - studio.cam.tilt * 180 / Pi, 1, 0, 0);
    glRotatef(studio.cam.turn * 180 / Pi, 0, 0, 1);
    art::queue.clear();
    art::palettes.clear();
    art::exhibit(studio);
    auto &piece = art::queue.back();
    piece.rank = rank;
    piece.pos.y = 0;
    // Fit the height projected by the tilted portrait camera, including the footprint.
    const auto &mesh = art::models[slot];
    const float halfHeight = .5f * (mesh.top - mesh.bottom);
    const float projected = mesh.radius * sinf(studio.cam.tilt) + halfHeight * cosf(studio.cam.tilt);
    piece.scale = std::min(piece.scale, .715f * scale / projected);
    piece.pos.z = -.5f * piece.scale * (mesh.top + mesh.bottom);
    if (card)
        piece.aim = piece.yaw;
    else
        rockets::preview(studio, nullptr);
    sun::reset();
    radiance::reset();
    sky::apply(art::program, studio, true);
    auto key = location(art::program, "studioLight");
    if (card)
        uniform1(key, 2);
    art::render(studio, false);
    if (card) {
        use(art::program);
        uniform1(key, 0);
        use(0);
    }

    glDisable(GL_SCISSOR_TEST);
}

#include "../tests/motion_audit.inc"

// Render one portrait per chassis and paint scheme before the frame.
// Reuse it for every production card without rerunning the rig each frame.
void Scene::preparePortrait(int slot, int side) {
    auto &image = portraits[side * CardLimit + slot];
    if (image)
        return;
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    studioPose(slot, side, 256, 192, 1.84f, true);
    art::poses.erase(-1);
    glGenTextures(1, &image);
    glBindTexture(GL_TEXTURE_2D, image);
    glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, GL_TRUE);
    glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 0, 0, 256, 192, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    // Preserve fine details at small card sizes while still filtering thin mesh edges.
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, -.52f);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
}
void Painter::portrait(unsigned texture, float x, float y, float w, float h, bool locked) {
    flush();
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture);
    // MSAA resolves the isolated model against transparent black.
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    float f = locked ? .66f : 1.f;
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
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}
#include "crossings.inc"
void Scene::render(const World &g) {
    climate = editing || exhibit ? Climate{} : climateAt(g.map.environment, environmentTime >= 0 ? environmentTime : (g.tick + blend) / Hz, reduceFlash);
    tick = g.tick;
    follow(g);
    sun::begin(*this);
    night::begin(*this);
    rolloutSight = g.players[me].sight;
    separate(g);
    barAnchors.clear();
    if (g.winner < 0)
        finishedAt = -1;
    else if (finishedAt < 0)
        finishedAt = time;
    // Let the last blast settle behind the results panel, without stepping the match.
    afterMatch = finishedAt < 0 ? 0.f : std::max(0.f, (time - finishedAt) * Hz - blend);
    shadows.v.clear();
    actors.v.clear();
    markers.v.clear();
    lights.v.clear();
    Plume plume(lights, cam);
    plume.fine = quality >= 2 && !reduceFlash && cam.scale() > 31;
    if (climate.enabled) {
        plume.wind = Point{.845f, .535f} * (.89f + 1.34f * climate.wind);
        auto incidence=[](Point p) {
            const auto d=sun::axis;
            return (d.x*p.x+d.y*p.y+p.z)/sqrtf(d.x*d.x+d.y*d.y+1.f);
        };
        plume.sunX=incidence(plume.right);
        plume.sunY=incidence(plume.up);
    }
    auto onScreen = [&](Point p) {
        auto q = cam.screen(p);
        float r = cam.scale() * (detail() ? 6 : 3);
        return q.x >= -r && q.x <= cam.w + r && q.y >= -r && q.y <= cam.h + r;
    };
    for (int i = 0; i < Cells; i++)
        if (g.map.amount[i] && onScreen(center(i)) && (reveal || g.players[me].sight[i])) {
            auto p = center(i);
            shadow(shadows, p, .63);
            minerals(actors, p, i, std::min(g.map.amount[i] / 3600.f, 1.f), strategic() || quality < 2);
        }
    art::begin(*this);
    motionfx::history(*this, g, plume);
    drawCrossings(*this,g);
    if (exhibit) {
        art::exhibit(*this);
        rockets::preview(*this, &plume);
    } else {
        for (int i = 0; i < Cells; i++)
            if (g.map.tile[i] == Forest && (reveal || g.players[me].sight[i]) && onScreen(center(i))) {
                art::Instance tree{};
                tree.slot = g.map.treeSlot(i);
                if (g.map.region)
                    shadow(shadows, center(i), .29f);
                tree.seed = rand01(i + 323);
                tree.yaw = tree.seed * 6.28f;
                tree.pos = center(i);
                tree.scale = (1.6f + rand01(i + 426) * .7f) / std::max(1.f, art::models[tree.slot].top);
                if (g.map.region == Orchard || g.map.region == Calder)
                    tree.scale *= .74f;
                motionfx::disturb(*this, g, i, tree);
                art::queue.push_back(tree);
            }
        if (!editing)
            for (int i = 0; i < int(g.locals.size()); ++i) {
                const auto &a = g.locals[i];
                if (!a.hp || a.tree() ||
                    (!reveal && g.players[me].sight[a.pos()] < (i < g.mobileLocals ? 2 : 1)))
                    continue;
                Point p = localAt(a, i);
                if (onScreen(p))
                    localModel(*this, a, i, p);
            }
        for (auto &[c, item] : g.map.placements)
            if ((editing || !g.map.region || item.slot < 400) && (editing || fieldRole(item.slot) < 0) &&
                (reveal || g.players[me].sight[c]) && onScreen(center(c)))
                art::object(*this, c, item);
        if (!editing) {
            int budget = reduceMotion ? 0 : quality >= 2 ? 320 : 96;
            for (auto &hit : g.effects) {
                const Effect f = placed(hit);
                Point p{float(f.x) / U, float(f.y) / U};
                if (!f.slot || !onScreen(p) || !radiance::visible(*this, g, p))
                    continue;
                if (!reduceMotion)
                    motionfx::remnant(*this, g, f);
                motionfx::wreck(*this, g, f, plume, budget);
            }
        }
    }
    if (!editing && !exhibit)
        for (auto &[id, e] : g.units) {
            if (e.carrier || (!reveal && !g.visible(me, e)))
                continue;
            Point p = at(e);
            if (!onScreen(p) && !(range && selected.size() == 1 && selected.count(id)))
                continue;
            Point base{p.x, p.y, .054f};
            float r = e.stats().radius ? 1.8f : e.stats().infantry() ? .28f : e.kind == Boat ? 1.f : .71f;
            // Airborne shadows are cast from the animated mesh above Low.
            if (e.kind == Jet && e.air) {
                if (!detail())
                    shadow(shadows, base + Point{-p.z * sun::axis.x, -p.z * sun::axis.y, 0}, .54f);
            } else if (cam.scale() >= 19 || e.building())
                shadow(shadows, base, e.kind == Jet ? .62 : r);
            const bool picked = selected.count(id), inspect = hover == id || (picked && selected.size() == 1);
            if (picked || hover == id) {
                Color col = e.side == me           ? (contrast ? 0xffffff : 0x84ffcf)
                            : g.allied(e.side, me) ? 0x79c8ff
                            : contrast             ? 0xffce38
                                                   : 0xff7657;
                if (inspect || closeView() || (!strategic() && selected.size() <= 8))
                    halo(markers, base, r, std::max(.032f, 1.45f / cam.scale()), col);
                else if (!strategic()) {
                    // Two small corner ticks keep the unit visible in a dense selection.
                    for (float sign : {-1.f, 1.f}) {
                        Point corner = base + Point{sign * r * .72f, sign * r * .72f};
                        markers.tri(corner, corner - Point{sign * .20f, 0}, corner - Point{0, sign * .20f},
                                    col);
                    }
                }
                if (selected.count(id) && e.kind == Rig) {
                    Color area(g.canDeploy(e) ? 0x40f7bd : 0xff6840, .48f);
                    for (int y = -1; y <= 1; y++)
                        for (int x = -1; x <= 1; x++) {
                            Point p = center(e.pos()) + Point{float(x), float(y), .06f};
                            markers.quad(p + Point{-.47, -.47}, p + Point{.47, -.47}, p + Point{.47, .47},
                                         p + Point{-.47, .47}, area);
                        }
                }
                if (e.stats().range &&
                    (hover == id ||
                     (range && picked && (selected.size() == 1 || (hover == 0 && id == *selected.begin())))))
                    halo(markers, base, e.reach(), std::max(.035f, 1.25f / cam.scale()), col.alpha(.62),
                         true);
            }
            art::actor(*this, g, e, p);
            night::illuminate(*this,g,e,art::queue.back());
            bool recentlyFailed = e.side == me && e.moveFailed >= 0 && g.tick - e.moveFailed < 4 * Hz;
            bool producing = e.side == me && !e.queue.empty();
            if (inspect ||
                (!strategic() && (picked || producing || recentlyFailed || e.hp < e.stats().hp || e.work ||
                                  e.disabled || e.burn || e.shield || e.hidden || e.slow))) {
                const auto &a = art::queue.back();
                const auto &bounds = art::models[a.slot];
                auto top = cam.screen(p + Point{0, 0, a.scale * bounds.top * a.stage});
                top.y -= std::min(r, a.scale * bounds.radius) * sinf(cam.tilt) * cam.scale() * .61f;
                barAnchors.emplace(id, top);
            }
            if (detail() && !strategic() && !reduceMotion) {
                auto &a = art::queue.back();
                if (e.building())
                    motionfx::site(*this, e, a, plume);
                else if (!e.stats().infantry() && e.kind != Jet)
                    motionfx::trail(*this, g, e, a, art::poses.at(id), plume);
            }
            if (motionfx::burning(e)) {
                bool site = e.building();
                Point q = p + Point{0, 0, site ? 1.f : e.kind == Jet ? .12f : .38f};
                if (detail() && !reduceMotion)
                    plume.burning(q, site ? 1.f : .44f, time, id);
                else
                    plume.puff(q, .37f, Color(0xeb7736, .88f));
            } else if (detail() && !reduceMotion && !strategic() && e.ready() && !e.stats().infantry()) {
                auto &a = art::queue.back();
                if (a.integrity < .71f) {
                    auto &m = art::models[a.slot];
                    float r = m.radius * a.scale * (e.building() ? .21f : -.33f);
                    Point source = p + Point{r * cosf(a.yaw), r * sinf(a.yaw), m.top * a.scale * .71f};
                    plume.leak(source, e.building() ? 1.2f : .54f, time, id,
                               auSmooth((.71f - a.integrity) / .26f));
                }
            }
            if (e.skin == 99 && art::launcher.ready())
                rockets::mount(*this, e);
        }
    rockets::render(*this, g, plume);
    gannet::beam(*this, plume);
    ashfall::render(*this, g, plume);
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
    sky::gather(*this, g);
    gpuProfile.mark(GPUProfile::Shadows);
    const bool mapped = sun::render(*this);
    night::render(*this);
    sea::render(*this, g);
    gpuProfile.mark(GPUProfile::Terrain);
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
    sea::apply(terrain, *this);
    art::u2(location(terrain, "eyeDir"), sinf(cam.turn), cosf(cam.turn));
    uniform1(location(terrain, "clock"), reduceMotion ? 0.f : time);
    uniform1(location(terrain, "aridity"), region ? 0.f : aridity);
    uniform1(location(terrain, "biome"), float(region));
    uniform1(location(terrain, "quality"), detail() ? 1 : 0);
    uniform1(location(terrain, "field"), 1);
    landscape.draw();
    uniform1(location(terrain, "field"), -1);
    if (scenery)
        glCallList(scenery);
    else
        props.draw();
    uniform1(location(terrain, "field"), 0);
    // Ground marks use depth to stay behind props. Writing their own
    // depth would leave a polygon boundary in AO even where alpha is zero.
    glDepthMask(GL_FALSE);
    shadows.draw();
    glDepthMask(GL_TRUE);
    // Fallback for devices without a shadow target. A stencil
    // keeps overlapping faces from darkening a single shadow repeatedly.
    if (detail() && !mapped) {
        use(0);
        glEnable(GL_STENCIL_TEST);
        glStencilFunc(GL_EQUAL, 0, 255);
        glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);
        glDepthMask(GL_FALSE);
        glPushMatrix();
        GLfloat flatten[] = {1, 0, 0, 0, 0, 1, 0, 0, -sun::axis.x, -sun::axis.y, 0, 0, 0, 0, .041, 1};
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
    gpuProfile.mark(GPUProfile::Models);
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
    gpuProfile.mark(GPUProfile::Effects);
    use(0);
    for (auto &s : g.shots) {
        if (s.kind == Array || g.winner >= 0 || rockets::enabled(s))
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
    // Limit secondary spark and smoke work in mass kills. Every visible
    // hit still gets a cue, and strategic danger rings have no such limit.
    int burstBudget = quality >= 2 ? 96 : 32;
    for (auto &hit : g.effects) {
        Effect f = placed(hit);
        if (!radiance::visible(*this, g, {float(f.x) / U, float(f.y) / U}))
            continue;
        float ticks = effectTicks(f);
        float u = ticks / f.lifetime();
        if (u >= 1)
            continue;
        Point p{float(f.x) / U, float(f.y) / U, .22f};
        if (f.air)
            p.z += effectHeight(f);
        if (f.type >= 6) {
            float fade = 1 - u;
            float age = ticks / Hz;
            if (f.type == 7) {
                if (reduceMotion)
                    halo(lights, p, 4, .095f, Color(0xb6fc3c, fade * .81f));
                else
                    motionfx::fallout(plume, p, age, fade, detail());
            } else {
                Color c(f.type == 6 ? 0x66e9ff : 0xda67ff, fade);
                halo(lights, p, age * 2.65f, .15f, c);
                if (!reduceFlash && !reduceMotion && f.type == 6 && age < .9f) {
                    Model thunder(lights, p);
                    Point last{};
                    for (int i = 1; i <= 14; i++) {
                        Point n{rand01(i + int(ticks) / 2) - .5f, rand01(i * 9 + int(ticks) / 2) - .5f,
                                i * .51f};
                        thunder.beam(last, n, .075f, c.lit(2));
                        last = n;
                    }
                }
            }
            continue;
        }
        if (rockets::enabled(f.exhaust))
            continue;
        float r = f.type == 3 ? 5 : motionfx::radius(f);
        if (f.type == 2 || f.type == 3) {
            halo(lights, p, r * u, .058f, Color(0x72ffbf, 1 - u));
            continue;
        }
        if (!onScreen(p))
            continue;
        if (reduceMotion || burstBudget-- <= 0)
            plume.puff(p, r * .58f, Color(Sun, .73f * (1 - u)));
        else if (f.type == 4) {
            // A light hit leaves a short spark and dust instead of a fireball.
            float age = ticks / Hz;
            if (age < .12f && !reduceFlash)
                plume.puff(p, .12f, Color(0xffcd76, .84f * (1 - age / .12f)));
            if (detail() && !reduceFlash)
                motionfx::sparks(plume, p, f.x + f.y, age, .34f, 3);
            if (age < .39f && !f.air)
                plume.puff(p + Point{.17f, 0, .26f} * age, .06f + .49f * age,
                           Color(0xb9b09e, .55f * (1 - age / .39f)), .82f, true);
        } else if (f.slot && (detail() || motionfx::personnel(f)))
            motionfx::destruction(plume, p, ticks / Hz, f, r);
        else if (detail()) {
            plume.burst(p, r, u, f.x + f.y);
            if (cam.scale() > 35 && ticks < 7 && r > .2f)
                motionfx::sparks(plume, p, f.x + f.y, ticks / Hz, .59f, 5);
        } else
            plume.puff(p, r * (.44f + u), Color(Sun, 1 - u));
    }
    weatherfx::emit(*this, g);
    glDepthMask(GL_FALSE);
    if (!lights.v.empty()) {
        if (reduceFlash)
            for (auto &vertex : lights.v) {
                auto &c = vertex.c;
                float peak = std::max({c.r, c.g, c.b});
                if (peak > .8f)
                    c = c.lit(.8f / peak).alpha(.65f * c.a);
            }
        glBindTexture(GL_TEXTURE_2D, mask);
        sky::apply(effects, *this);
        lights.draw();
        use(0);
    }
    weatherfx::draw(*this, g);
    night::scatter();
    glDepthMask(GL_TRUE);
    glDisable(GL_DEPTH_TEST);
    gpuProfile.mark(GPUProfile::Resolve);
    post::finish(*this);
    gpuProfile.mark(GPUProfile::HUD);
    glBindTexture(GL_TEXTURE_2D, 0);
}
void Painter::clear() {
    for (auto &t : cache)
        glDeleteTextures(1, &t.second.tex);
    cache.clear();
    for (auto &f : fonts)
        TTF_CloseFont(f.second);
    fonts.clear();
    for (auto &f : symbolFonts)
        TTF_CloseFont(f.second);
    symbolFonts.clear();
    paragraphs.clear();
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
TTF_Font *Painter::face(int pt, bool bold) {
    // Barlow has a smaller x-height than the symbol face it falls back to.
    int size = std::max(9, (int)lround(pt * scale * 1.1f)), key = bold ? -size : size;
    auto &font = fonts[key];
    if (!font) {
        auto open = [&](const char *file, int points) {
            auto f = TTF_OpenFont((assets + file).c_str(), points);
            if (!f)
                throw std::runtime_error(SDL_GetError());
            // Without a shaping library SDL_ttf moves a kerned glyph but
            // not its successors, which opened gaps such as "Te ams".
            TTF_SetFontKerning(f, false);
            return f;
        };
        font = open(bold ? "/Heading.ttf" : "/Body.ttf", size);
#ifdef TIDE_NATIVE
        auto &symbols = symbolFonts[key];
        symbols = open(bold ? "/Display.ttf" : "/Interface.ttf", size);
        TTF_AddFallbackFont(font, symbols);
#endif
    }
    return font;
}
const std::vector<std::string> &Painter::wrap(const std::string &str, int pt, bool bold, float width) {
    auto key = std::to_string(bold ? -pt : pt) + "|" + std::to_string(int(width)) + "|" + str;
    auto found = paragraphs.find(key);
    if (found != paragraphs.end())
        return found->second;
    if (paragraphs.size() > 256)
        paragraphs.clear();
    auto font = face(pt, bold);
    auto measure = [&](const std::string &row) {
        int w = 0, h = 0;
#ifdef TIDE_NATIVE
        TTF_GetStringSize(font, row.c_str(), row.size(), &w, &h);
#else
        TTF_SizeUTF8(font, row.c_str(), &w, &h);
#endif
        return w / scale;
    };
    std::vector<std::string> rows;
    std::istringstream words(str);
    std::string word, row;
    while (words >> word) {
        auto next = row.empty() ? word : row + " " + word;
        if (!row.empty() && measure(next) > width) {
            rows.push_back(row);
            row = word;
        } else
            row = next;
    }
    if (!row.empty())
        rows.push_back(row);
    return paragraphs[key] = std::move(rows);
}
float Painter::text(std::string str, float x, float y, int pt, Color c, bool bold, int align, float fit) {
    if (str.empty())
        return 0;
    auto font = face(pt, bold);
    int size = std::max(9, (int)lround(pt * scale * 1.1f)), key = bold ? -size : size;
    auto &t = cache[std::to_string(key) + "|" + str];
    if (!t.tex) {
#ifdef TIDE_NATIVE
        auto b = TTF_RenderText_Blended(font, str.c_str(), str.size(), {255, 255, 255, 255});
#else
        auto b = TTF_RenderUTF8_Blended(font, str.c_str(), {255, 255, 255, 255});
#endif
        if (!b)
            return 0;
        auto f = convertSurface(b, SDL_PIXELFORMAT_RGBA32);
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
    if (fit > 0 && w > fit) {
        h *= fit / w;
        w = fit;
    }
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
