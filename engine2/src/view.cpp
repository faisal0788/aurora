#include "view.hpp"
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
    for (int j = 0; j < 2; j++)
        oval(m, {p.x + r * .16f, p.y + r * .19f, .022f}, r * (.94f + j * .21f), r * (.72f + j * .24f),
             Color(0x091819, .21f), 12);
}
Color team(int side) {
    return side ? 0xee4d32 : 0x2388ef;
}
} // namespace
void Scene::init() {
    use = (PFNGLUSEPROGRAMPROC)SDL_GL_GetProcAddress("glUseProgram");
    location = (PFNGLGETUNIFORMLOCATIONPROC)SDL_GL_GetProcAddress("glGetUniformLocation");
    uniform1 = (PFNGLUNIFORM1FPROC)SDL_GL_GetProcAddress("glUniform1f");
    if (!use || !location || !uniform1)
        throw std::runtime_error("OpenGL 2.1 required");
    const char *vert = R"(#version 120
varying vec3 v;
varying vec4 tone;
void main(){v=gl_Vertex.xyz; tone=gl_Color; gl_Position=gl_ModelViewProjectionMatrix*gl_Vertex;}
)";
    terrain = shader(vert, R"(#version 120
uniform float clock,field,quality;
uniform sampler2D chart;
varying vec3 v;
varying vec4 tone;
float hash(vec2 p){
 vec3 a=fract(vec3(p.xyx)*vec3(.1031,.1030,.0973));
 a+=dot(a,a.yzx+33.33);
 return fract((a.x+a.y)*a.z);
}
float noise(vec2 p){
 vec2 f=fract(p),i=floor(p); f=f*f*(3.-2.*f);
 return mix(mix(hash(i),hash(i+vec2(1.,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
vec3 earth(vec2 p){
 float n=noise(.59*p)*.38+noise(2.7*p)*.33+noise(8.*p)*.18+noise(33.*p)*.11;
 float rough=(noise(54.*p)-.5)*quality;
 vec2 uv=(p+vec2(noise(p*1.3),noise(p*1.2+6.))*.25-.125)/vec2(64.,44.);
 vec3 a=texture2D(chart,uv).rgb;
 vec3 grass=mix(vec3(.19,.31,.16),vec3(.64,.69,.34),smoothstep(.23,.76,n));
 grass+=.073*rough+.028*sin(p.x*182.+n*39.)*quality;
 vec3 sand=vec3(.8,.69,.48)*(.86+.27*n+.08*rough);
 vec3 ground=mix(grass,sand,smoothstep(.04,.71,a.g+a.b));
 ground=mix(ground,vec3(.25,.28,.28)*(.84+.29*n+.15*rough),smoothstep(.4,.62,a.r));
 if(a.r>.7){
  float center=min(abs(p.y-16.),abs(p.x-13.));
  if(center<.034&&fract((p.x+p.y)*.86)<.53)ground+=vec3(.43,.32,.13);
  if(abs(center-.78)<.019)ground+=.25;
 }
 float sea=a.b+sin(clock*1.5+p.x*2.3+n*4.)*.046;
 if(sea>.25) {
  float wave=noise(vec2(p.x*4.,p.y*21.+clock*1.6)+n*3.);
  float fine=noise(p*vec2(12.,34.)+vec2(clock,-clock));
  float depth=clamp((9.4-p.y)/6.+n*.37,0.,1.);
  vec3 water=mix(vec3(.13,.69,.64),vec3(.027,.21,.29),depth);
  water+=vec3(.07,.18,.17)*(wave-.39)+pow(wave*fine,4.)*.94;
  float foam=smoothstep(.24,.36,sea)*(1.-smoothstep(.4,.64,sea))*(.25+wave*.9);
  water=mix(water,vec3(.88,.99,.94),foam);
  ground=mix(ground,water,smoothstep(.25,.43,sea));
 }
 return ground;
}
void main(){
 vec3 c=tone.rgb;
 if(field>.5)c=earth(v.xy);else c*=.97+.06*noise(v.xy*36.+v.z*43.)*quality;
 float fog=texture2D(chart,v.xy/vec2(64.,44.)).a;
 vec3 dark=vec3(.021,.044,.069);
 vec3 shaded=mix(dark,c*vec3(.46,.56,.66),smoothstep(.02,.42,fog));
 gl_FragColor=vec4(mix(shaded,c,smoothstep(.43,.99,fog)),tone.a);
})");
    glGenTextures(1, &mask);
    glBindTexture(GL_TEXTURE_2D, mask);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, Width, Height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
}
void Scene::build(const Map &map) {
    if (scenery) {
        glDeleteLists(scenery, 1);
        scenery = 0;
    }
    landscape.v.clear();
    props.v.clear();
    landscape.quad({0, 0}, {Width, 0}, {Width, Height}, {0, Height}, 0xffffff);
    for (int i = 0; i < Cells; i++) {
        int t = map.tile[i];
        Point p = center(i);
        float f = rand01(134 + i), g = rand01(i + 881);
        if (t == Forest) {
            for (int j = 0; j < 3; j++) {
                Point a = p + Point{.38f * cosf(j * 2 + f), .37f * sinf(j * 2 + f), 0};
                Model m(props, a);
                float h = 1.12f + rand01(i + j + 7) * .9f;
                shadow(props, a, .61f);
                m.cone(0, 0, 0, .067, .05, h * .68f, 0x6f4932, 6);
                for (int z = 0; z < 4; z++)
                    m.cone(0, 0, h * (.23f + .15f * z), (.33f - z * .046f) * h * .85f, .01f, .41f * h,
                           Color(j == 1 ? 0x477743 : 0x296043).lit(.76f + .13f * z), 8);
            }
        } else if (t == Rock) {
            Point offset{.14f * (f - .5f), .18f * (g - .5f), 0};
            Model m(props, p + offset, f);
            shadow(props, p, .94f);
            m.cone(0, 0, .015, .91, .64, .5f + g * .61f, 0x675952, 7);
            m.cone(0, 0, .5f + g * .61f, .68, .55, .26f + f * .27f, 0x988979, 7);
            m.cone(0, 0, .74f + g * .61f + f * .27f, .56, .55, .04, Color(0x838952).lit(.84f + .34f * f), 7);
            for (int k = 0; k < 5; k++) {
                float r = rand01(i + 23 * k), a = rand01(5 * i + k) * 6.28f;
                m.cone(.43f * cosf(a), .43f * sinf(a), .04, .18f + r * .31f, .19f + r * .15f,
                       .53f + g * .54f + .37f * r, Color(0x8e7d64).lit(.72f + .41f * r), 6);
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
            e.kind == Jet ? 1.47f + .08f * sinf(time * 3 + e.id) : .03f};
}
int Scene::pick(const World &world, float x, float y) const {
    int id = 0;
    float depth = -100;
    for (auto &[key, e] : world.units) {
        if (!world.visible(me, e))
            continue;
        Point v = at(e), q = cam.screen(v);
        float r = spec[e.kind].radius ? 1.41f : e.kind == Scout ? .29f : .55f;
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
constexpr unsigned Steel = 0x72818b, White = 0xd8dfda, Base = 0x293542, Dark = 0x142532, Glass = 0x183e50,
                   Sun = 0xffb437, Ice = 0x71fbef;
void drawModel(Scene &scene, const Entity &e, Point p) {
    auto &a = scene.actors;
    Color paint = team(e.side), armor = e.side ? 0x7d4743 : 0x5b7891;
    bool small = scene.cam.scale() < 28 || !scene.detail;
    bool distant = scene.cam.scale() < 19;
    float yaw = atan2f(e.dy, e.dx), t = scene.time;
    bool moving = e.x != e.oldX || e.y != e.oldY;
    float kick = float(e.shooting) / std::max(1, spec[e.kind].delay);
    float aim = e.focus ? atan2f(e.aimY - e.y, e.aimX - e.x) : yaw;
    if (e.building()) {
        float w = spec[e.kind].radius ? 2.76f : .93f;
        Model pad(a, p);
        pad.box(0, 0, 0, w, w, .095, Base);
        pad.box(0, 0, .095, w - .09, w - .09, .04, Steel);
        if (e.work) {
            float h = 1.32f * (1 - float(e.work) / spec[e.kind].build);
            pad.box(0, 0, .12, w * .9, w * .9, h, armor);
            for (int u : {-1, 1})
                for (int v : {-1, 1}) {
                    pad.box(u * w * .42, v * w * .42, .1, .08, .08, h + .6, Sun);
                    pad.box(0, v * w * .42, h + .61, w * .9, .065, .055, Sun);
                    pad.box(u * w * .42, 0, h + .61, .065, w * .9, .055, Sun);
                }
            pad.box(0, cosf(t * 4) * w * .4, h + .65, w, .05, .03, Ice);
            return;
        }
        p.z += .135;
        Model m(a, p);
        auto panel = [&](float x, float y, float z, float size) {
            m.box(x, y, z, size, .4, .035, Base);
            for (int i = 0; i < 6; i++)
                m.box(x + (i - 2.5) * size / 7, y, z + .04, .045, .36, .02, Steel);
        };
        if (e.kind == Hub) {
            m.cone(0, 0, 0, 1.44, 1.18, .39, Dark, 8);
            m.cone(0, 0, .4, 1.22, 1.11, .16, paint, 8);
            m.cone(0, 0, .54, 1.03, .98, .47, Glass, 8);
            m.cone(0, 0, 1, 1.22, 1.06, .19, White, 8);
            for (int i = 0; i < 8; i++) {
                Model strut(a, p, (i + .5f) * Pi / 4);
                strut.box(.973, 0, .43, .16, .086, .63, Steel);
                strut.box(1.11, 0, .51, .055, .32, .04, Ice);
                if (i % 2)
                    strut.box(.83, 0, 1.19, .32, .29, .045, paint);
            }
            m.cone(0, 0, 1.2, .65, .48, .29, paint, 8);
            m.cone(0, 0, 1.49, .37, .3, .16, Dark);
            m.cone(0, 0, 1.64, .064, .032, .93, Steel);
            Model dish(a, p, t * .72f);
            dish.box(0, 0, 1.87, 1.08, .11, .32, White);
            dish.box(0, 0, 2.03, 1.1, .14, .045, paint);
            for (int i = -2; i <= 2; i++)
                dish.box(i * .2f, .062, 1.89, .025, .022, .21, Base);
            if (sinf(t * 5) > 0)
                m.cone(0, 0, 2.57, .066, .052, .068, 0xff6432, 6);
            m.box(0, 1.05, .12, .71, .53, .37, armor);
            for (int j = 0; j < 4; j++)
                m.box(0, 1.21 + j * .09, .04, .59, .11, .31 - .077 * j, Steel);
        } else if (e.kind == Reactor) {
            m.cone(0, 0, 0, .44, .32, .27, paint, 8);
            m.cone(0, 0, .27, .12, .055, 1.57, White, 10);
            m.box(0, 0, 1.78, .24, .4, .19, paint);
            for (int j = 0; j < 3; j++) {
                float v = t * 2.15f + 2 * Pi * j / 3;
                Point d{cosf(v), 0, sinf(v)}, base{0, .26, 1.88};
                m.beam(base, base + d * .82, .055, White);
                m.beam(base + d * .82, base + d * .99, .045, Sun);
            }
            m.box(0, .29, 1.8, .18, .16, .18, Steel);
        } else if (e.kind == Gun) {
            m.cone(0, 0, 0, .42, .31, .46, armor, 8);
            m.cone(0, 0, .46, .34, .33, .12, paint, 8);
            Model g(a, p, aim);
            g.box(0, 0, .59, .54, .58, .36, Base);
            g.box(-.05, 0, .93, .34, .45, .078, paint);
            for (int j : {-1, 1})
                g.box(.4f - .11f * kick, j * .18, .73, .78, .102, .114, White);
        } else if (e.kind == Pad) {
            m.box(0, 0, 0, 2.53, 2.12, .04, Base);
            halo(a, p + Point{0, 0, .055}, .78, .062, White, true);
            for (int i : {-1, 1})
                m.box(.23 * i, 0, .054, .096, .84, .012, Sun);
            m.box(0, 0, .054, .43, .11, .012, Sun);
            m.box(0, -1.11, 0, 2.6, .32, .39, paint);
            m.box(-.93, -1, .1, .47, .47, 1, Steel);
            m.box(-.93, -1, 1.1, .6, .6, .25, Glass);
            m.box(-.93, -1, 1.34, .62, .62, .08, White);
            for (int i = -2; i <= 2; i++)
                m.box(i * .46, 1.12, .02, .16, .055, .05, Ice);
        } else if (e.kind == Pier) {
            for (int j : {-1, 1}) {
                m.box(j * 1.1, 0, 0, .49, 2.8, .21, paint);
                for (int i = -1; i <= 1; i++)
                    m.cone(j * 1.1, i, 0, .12, .117, .36, Sun);
            }
            m.box(0, 0, 0, 1.64, 2.66, .035, Glass);
            m.box(-.85, .29, 0, .33, .42, 1.63, Steel);
            m.beam({-.85, .29, .74}, {.61, .29, 1.69}, .065, Sun);
            m.box(0, .29, 1.63, 2.34, .3, .18, Sun);
            m.box(.7, .29, .93, .046, .045, .77, Dark);
        } else if (e.kind == Depot) {
            m.box(-.52, -.28, .01, 1.44, 1.81, .81, armor);
            m.box(-.52, -.31, .8, 1.54, 1.93, .14, White);
            m.box(-.52, .63, .02, 1.26, .11, .69, Dark);
            for (int i = 0; i < 7; i++)
                m.box(-.52, .68 + i * .093, .018, 1.12, .043, .04, Sun);
            for (int j : {-1, 1}) {
                float y = j * .53;
                m.cone(.71, y, 0, .469, .43, 1.19, Steel);
                for (int i = 0; i < 3; i++)
                    m.cone(.71, y, .18f + .36f * i, .452, .452, .092, i == 1 ? paint : Color(Base));
                m.cone(.71, y, 1.2, .47, .21, .18, Sun);
                m.cone(.71, y, 1.37, .19, .19, .16, Dark);
                m.beam({.71f, y, 1.51}, {-.13f, y, 1.15}, .049, Sun);
            }
            m.cone(-.74, -.69, .91, .25, .2, .95, Base);
            m.cone(-.74, -.69, 1.56, .225, .218, .24, paint);
            panel(-.46, .24, .95, .93);
        } else {
            bool heavy = e.kind == Mill;
            float h = heavy ? 1.09f : .67f;
            m.box(0, -.14, 0, 2.45, 1.98, h, armor);
            m.box(0, -.16, h, 2.55, 2.04, .125, paint);
            for (int j : {-1, 1}) {
                m.box(j * .93f, 0, .01, .41, 2.35, h + .12, White);
                for (int i = -2; i <= 2; i++)
                    m.box(j * 1.17, i * .43, .1, .18, .086, h - .05, Base);
                m.box(j * .94, 1.19, .14, .35, .048, h * .58, paint);
                m.box(j * .99, .22, h + .14, .081, 1.3, .05, Steel);
            }
            m.box(0, .88, 0, 1.42, .07, h, Dark);
            float open = e.queue.empty() ? 0 : .64f * (.5f + .5f * cosf(t * 2));
            for (int i = 0; i < 6; i++)
                m.box(0, .937, (open + (1 - open) * i / 6) * h, 1.24, .08, .135 * h * (1 - open), Steel);
            m.box(0, .945, h - .06, 1.19, .066, .054, Ice);
            panel(-.26, -.57, h + .14, .78);
            for (int i = 0; i < 5; i++)
                m.box(0, .99 + i * .094, 0, 1.31, .056, .023, Sun);
            if (heavy) {
                m.box(.55, -.61, h, .4, .41, .85, Base);
                m.box(0, -.6, h + .77, 2.26, .32, .18, Sun);
                m.box(-.36 + .35 * sinf(t), -.61, h + .28, .075, .075, .54, White);
            } else {
                m.box(.33, .22, h + .14, .66, .72, .09, White);
                m.box(.33, .22, h + .24, .45, .125, .016, paint);
                m.box(.33, .22, h + .24, .122, .46, .016, paint);
            }
        }
        return;
    }
    Model m(a, p, yaw);
    if (distant && e.kind == Scout) {
        m.box(0, 0, .04, .19, .23, .29, Base);
        m.box(0, 0, .31, .32, .38, .294, paint);
        m.box(0, 0, .621, .248, .23, .166, paint.lit(1.17f));
        m.box(.27, .022, .474, .48, .084, .09, Dark);
        return;
    }
    if (distant && e.kind == Tank) {
        m.box(0, 0, .015, 1.18, .94, .252, Base);
        m.box(0, 0, .26, 1.14, .88, .15, White);
        m.cone(0, 0, .414, .427, .352, .294, paint, 6);
        Model barrel(a, p, aim);
        barrel.box(.52 - .12 * kick, 0, .56, 1.06, .14, .131, Dark);
        return;
    }
    if (e.kind == Scout) {
        float stride = moving ? sinf(t * 15 + e.id) * .119f : .023f;
        for (int j : {-1, 1}) {
            float y = j * .079;
            m.beam({0, y, .315}, {stride * j, y, .08}, .056, 0x434f49);
            m.box(stride * j + .04, y, 0, .187, .12, .102, Dark);
        }
        m.box(0, 0, .285, .24, .27, .29, paint);
        m.box(-.138, 0, .36, .112, .245, .245, Base);
        m.box(.121, 0, .345, .036, .264, .112, armor);
        m.cone(0, 0, .55, .12, .107, .18, 0xc99570, 8);
        m.box(.1, 0, .636, .07, .2, .064, Dark);
        m.cone(0, 0, .682, .154, .104, .115, paint, 8);
        Model gun(a, p, e.focus ? aim : yaw);
        for (int j : {-1, 1})
            gun.beam({0, j * .162f, .52}, {j > 0 ? .28f : .19f, .05, .493}, .058, armor);
        gun.box(.245 - .05 * kick, .05, .496, .61, .075, .079, Dark);
        if (kick > .8f)
            gun.box(.577, .05, .5, .124, .082, .09, Sun);
    } else if (e.kind == Jet) {
        auto tri = [&](Point u, Point v, Point w, Color c) { a.tri(m.tr(u), m.tr(v), m.tr(w), c); };
        for (int j : {-1, 1}) {
            float y = j * .79f;
            tri({.48, 0, .1}, {-.53f, y, .04}, {-.4, 0, .16}, White);
            tri({.085, 0, .11}, {-.54f, y, .049}, {-.46f, y * .52f, .144}, paint);
            m.box(-.33, y * .28, .055, .7, .158, .145, Base);
            m.box(-.712, y * .28, .076, .096, .113, .11, Ice);
            tri({-.59f, y * .28f, .17}, {-.25f, y * .28f, .17}, {-.68f, y * .41f, .54}, paint);
        }
        m.box(-.06, 0, .02, 1.06, .29, .21, paint);
        m.beam({.4f, 0, .11}, {.88f, 0, .077}, .103, White);
        m.box(.27, 0, .221, .38, .22, .123, Glass);
    } else if (e.kind == Boat) {
        m.box(-.16, 0, 0, 1.38, .72, .165, Base);
        for (int j : {-1, 1})
            a.tri(m.tr({.53f, .36f * j, .16}), m.tr({1.04f, 0, .166f}), m.tr({.53f, 0, .167f}), Steel);
        m.box(-.13, 0, .155, 1.39, .65, .113, paint);
        m.box(-.22, 0, .23, .66, .51, .35, White);
        m.box(-.21, 0, .539, .7, .53, .105, Glass);
        m.box(-.22, 0, .64, .72, .54, .05, Steel);
        m.cone(-.29, 0, .69, .036, .018, .55, Base);
        Model g(a, m.tr({.43, 0, .26}), aim);
        g.cone(0, 0, 0, .22, .17, .24, Steel);
        g.box(.29, 0, .145, .61, .085, .094, Dark);
        if (moving)
            for (int j : {-1, 1})
                m.beam({.6f, j * .27f, 0}, {-1.62f, j * .68f, -.013}, .034, Color(0xddffff, .58));
    } else {
        bool truck = e.kind == Miner;
        m.box(0, 0, .106, 1.13, .72, .224, armor);
        for (int j : {-1, 1}) {
            m.box(0, .38 * j, .008, 1.17, .195, .24, Dark);
            m.box(0, .38 * j, .24, 1.18, .206, .076, paint);
            if (!small)
                for (int i = 0; i < 7; i++)
                    m.box(-.49f + i * .156f + (moving ? fmodf(t * .95f, .145f) : 0), .471f * j, .035, .059,
                          .045, .164, Steel);
            m.box(.567, j * .252, .308, .061, .123, .05, 0xffeca6);
        }
        m.box(0, 0, .32, 1, .663, .084, White);
        if (truck) {
            m.box(.33, 0, .341, .469, .68, .42, Sun);
            m.box(.389, 0, .552, .392, .695, .138, Glass);
            m.box(.36, 0, .76, .54, .694, .062, paint);
            m.box(-.24, 0, .396, .718, .59, .072, Base);
            for (int j : {-1, 1})
                m.box(-.24, .32 * j, .4, .75, .064, .253, Sun);
            for (int j = 0; j < e.cargo / 20; j++)
                m.cone(-.53f + j % 5 * .14f, -.17f + j / 5 * .17f, .445, .127, .043, .195 + e.cargo * .00066,
                       Ice, 5);
        } else {
            m.cone(0, 0, .4, .33, .34, .083, Base, 10);
            Model g(a, p, aim);
            g.cone(0, 0, .483, .372, .321, .245, paint, 8);
            g.box(-.08, 0, .72, .33, .37, .046, Steel);
            g.cone(-.085, 0, .77, .119, .115, .043, Base, 10);
            g.box(.41f - .16f * kick, 0, .57, 1.13, .113, .119, Dark);
            g.box(.855f - .16f * kick, 0, .555, .193, .16, .152, Steel);
            g.box(.282, 0, .53, .27, .234, .197, armor);
            for (int j : {-1, 1})
                g.box(-.04, j * .294, .579, .269, .081, .131, White);
            if (kick > .9)
                g.box(1.05f - .14f * kick, 0, .549, .24, .157, .169, Sun);
        }
    }
}
} // namespace

void Scene::render(const World &g) {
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
    glBindTexture(GL_TEXTURE_2D, mask);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, Width, Height, GL_RGBA, GL_UNSIGNED_BYTE, tex.data());
    use(terrain);
    uniform1(location(terrain, "clock"), time);
    uniform1(location(terrain, "quality"), detail ? 1 : 0);
    uniform1(location(terrain, "field"), 1);
    landscape.draw();
    uniform1(location(terrain, "field"), 0);
    if (scenery)
        glCallList(scenery);
    else
        props.draw();
    shadows.v.clear();
    actors.v.clear();
    markers.v.clear();
    lights.v.clear();
    auto onScreen = [&](Point p) {
        auto q = cam.screen(p);
        float r = cam.scale() * 3;
        return q.x >= -r && q.x <= cam.w + r && q.y >= -r && q.y <= cam.h + r;
    };
    for (int i = 0; i < Cells; i++)
        if (g.map.amount[i] && onScreen(center(i))) {
            auto p = center(i);
            shadow(shadows, p, .63);
            Model m(actors, p);
            for (int j = 0; j < 7; j++) {
                float v = rand01(i * j + 4);
                m.cone(rand01(i + j * 51) - .5f, rand01(i * 211 + j * 3) - .5f, .01, .138f, .041f,
                       .106f + v * .35f, j % 3 ? 0x32bda6 : 0x83ffe4, 5);
            }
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
    if (!editing)
        for (auto &[id, e] : g.units) {
            if (!reveal && !g.visible(me, e))
                continue;
            Point p = at(e);
            if (!onScreen(p) && !selected.count(id))
                continue;
            Point base{p.x, p.y, .054f};
            float r = spec[e.kind].radius ? 1.8f : e.kind == Scout ? .28f : e.kind == Boat ? 1.f : .71f;
            if (cam.scale() >= 19 || e.building())
                shadow(shadows, base, e.kind == Jet ? .62 : r);
            if (selected.count(id) || hover == id) {
                Color col = e.side == me ? 0x84ffcf : 0xff7657;
                halo(markers, base, r, .045, col);
                if (selected.count(id)) {
                    if (range && spec[e.kind].range)
                        halo(markers, base, spec[e.kind].range, .047, col.alpha(.68), true);
                    int dst = e.building() ? e.rally : e.moveTo;
                    if (valid(dst))
                        line(base, center(dst) + Point{0, 0, .05}, col);
                    if (auto t = g.find(e.focus); t && g.visible(me, *t))
                        line(base, at(*t), 0xff6842);
                }
            }
            drawModel(*this, e, p);
            if (e.hp < spec[e.kind].hp * .45f && e.ready()) {
                for (int j = 0; j < 3; j++) {
                    float f = fmodf(.7f * time + j * .333f, 1.f);
                    Model smoke(lights, p + Point{.29f * f, 0, (e.building() ? 1.f : .51f) + 1.13f * f});
                    smoke.cone(0, 0, 0, .13 + .21 * f, .15 + .19 * f, .19,
                               Color(j ? 0x303133 : 0xff7c20, (1 - f) * .83), 7);
                }
            }
        }
    if (valid(target) && ghost >= 0) {
        int r = spec[ghost].radius;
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
    shadows.draw();
    // Flatten the visible geometry along the sunlight vector. A stencil
    // keeps overlapping faces from darkening a single shadow repeatedly.
    if (detail) {
        use(0);
        glEnable(GL_STENCIL_TEST);
        glStencilFunc(GL_EQUAL, 0, 255);
        glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);
        glDepthMask(GL_FALSE);
        glPushMatrix();
        GLfloat flatten[] = {1, 0, 0, 0, 0, 1, 0, 0, .52, .58, 0, 0, 0, 0, .041, 1};
        glMultMatrixf(flatten);
        glColor4f(.024, .058, .092, .36);
        glEnableClientState(GL_VERTEX_ARRAY);
        for (auto *m : {&actors, &props})
            if (!m->v.empty() && (m != &props || cam.scale() > 19)) {
                glVertexPointer(3, GL_FLOAT, sizeof(Vertex), &m->v[0].p);
                glDrawArrays(GL_TRIANGLES, 0, int(m->v.size()));
            }
        glDisableClientState(GL_VERTEX_ARRAY);
        glPopMatrix();
        glDepthMask(GL_TRUE);
        glDisable(GL_STENCIL_TEST);
        use(terrain);
    }
    markers.draw();
    actors.draw();
    use(0);
    for (auto &s : g.shots) {
        float f = 1 - (s.life + 1 - blend) / s.total;
        Point p{(s.x + (s.tx - s.x) * f) / U, (s.y + (s.ty - s.y) * f) / U, .53f + 4 * f * (1 - f)};
        if (s.kind == Pad)
            p.z += 6 * (1 - f);
        if (s.kind == Jet)
            p.z += 1.03f * (1 - f);
        int cellId = cell(int(p.x), int(p.y));
        if (!valid(cellId) || (!reveal && g.players[me].sight[cellId] != 2))
            continue;
        Model m(lights, p);
        m.beam({0, 0, 0}, {(s.x - s.tx) * .00029f, (s.y - s.ty) * .00029f, s.kind == Pad ? .72f : 0}, .038,
               0xffe172);
        m.cone(0, 0, 0, .085, .079, .1, 0xfffcba, 6);
    }
    for (auto f : g.effects) {
        int c = cell(f.x / U, f.y / U);
        if (!reveal && g.players[me].sight[c] != 2)
            continue;
        float u = (f.age + blend) / (f.type == 5 ? 71.f : 22.f);
        Point p{float(f.x) / U, float(f.y) / U, .22f};
        float r = f.type == 5 ? 2.6f : f.type == 1 ? 1 : f.type == 3 ? 5 : f.type == 4 ? .15f : .54f;
        Color col = f.type == 2 || f.type == 3 ? 0x72ffbf : Sun;
        halo(lights, p, r * u, .074f, col.alpha(1 - u));
        if (f.type == 2 || f.type == 3)
            continue;
        for (int j = 0; j < 10; j++) {
            Model m(lights,
                    p + Point{cosf(3.8f * j) * r * u, sinf(3.8f * j) * r * u, r * u * (1 - u) * (j % 3 + 1)});
            m.cone(0, 0, 0, .07f + .245f * r * (1 - u), .12f * r, .37f * r,
                   Color(u > .48f ? 0x373739
                         : j % 2  ? 0xffec87
                                  : 0xff6922,
                         1 - u),
                   6);
        }
    }
    lights.draw();
    glDisable(GL_DEPTH_TEST);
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
