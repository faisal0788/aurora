// Procedural, world-anchored precipitation. Seed and time alone determine
// each trajectory, including on replay seeks. Nothing lives in the world or
// becomes a target. The existing transparent pass supplies depth and sight.
namespace weatherfx {
struct Air {
    Mesh &mesh;
    Point eye;
    float pixel;
    Air(Scene &scene)
        : mesh(scene.lights), eye{sinf(scene.cam.turn) * cosf(scene.cam.tilt),
                                  cosf(scene.cam.turn) * cosf(scene.cam.tilt), sinf(scene.cam.tilt)},
          pixel(1.f / scene.cam.scale()) {}

    // Extrude perpendicular to both the view and the actual path in space.
    // An end-on stroke foreshortens naturally when the camera rotates.
    void strand(Point p, Point q, float radius, Color head, Color tail, float taper = .44f) {
        auto d = q - p;
        Point r{eye.y * d.z - eye.z * d.y, eye.z * d.x - eye.x * d.z, eye.x * d.y - eye.y * d.x};
        r = r * (radius / sqrtf(std::max(.00000001f, r.x * r.x + r.y * r.y + r.z * r.z)));
        auto &v = mesh.v;
        v.push_back({p - r, head});
        v.push_back({p + r, head});
        v.push_back({q + r * taper, tail});
        v.push_back({q + r * taper, tail});
        v.push_back({q - r * taper, tail});
        v.push_back({p - r, head});
    }
};

// A stratified six-strike sequence distributes lightning across the map.
// Seed changes choose the strike within its sector and the branching path.
static Point strikePoint(unsigned index) {
    return {Width * (index % 3 + .12f + .76f * rand01(index * 6 + 2)) / 3.f,
            Height * ((index / 3) % 2 + .12f + .76f * rand01(index * 6 + 3)) * .5f, .075f};
}
static void discharge(const Scene &scene, const World &g, Air &air) {
    auto &a = scene.climate;
    if (scene.reduceFlash || a.flash <= 0 || a.strike < 0)
        return;
    Point hit = strikePoint(a.strike);
    if (!radiance::visible(scene, g, hit))
        return;
    unsigned seed = uint32_t(a.strike) * 917u + 84u;
    float energy = std::min(1.f, 1.7f * a.flash);
    auto beam = [&](Point p, Point q, float width, float strength) {
        auto wire = [&](float size, Color hue, float alpha) {
            auto c = hue.alpha(strength * alpha * energy);
            air.strand(p, q, size, c, c, .91f);
        };
        wire(width * 7, Color(0x6c93ff), .139f);
        wire(width * 2.9f, Color(1.24f, 1.53f, 2.6f, 1.f), .43f);
        wire(width, Color(2.7f, 2.87f, 3.24f, 1.f), .91f);
    };
    float width = std::max(.018f, .81f * air.pixel);
    Point p = hit;
    // Shared junctions keep the forks attached through the return stroke.
    for (int i = 1; i <= 39; ++i) {
        Point q = p + Point{.57f * (rand01(seed + i) - .55f), .49f * (rand01(seed + 57 + i) - .56f),
                            .151f + .247f * rand01(seed + 100 + i)};
        beam(p, q, width * (1.02f - .37f * i / 39.f), 1.f);
        if ((i % 5) == 2) {
            Point fork = q;
            float angle = 2 * Pi * rand01(seed + 522 + i);
            int steps = std::min(11, i - 1);
            for (int j = 0; j < steps; ++j) {
                unsigned id = seed + 788 + i * 17 + j;
                Point branch = fork + Point{.18f * cosf(angle) + .21f * (rand01(id) - .5f),
                                            .19f * sinf(angle) + .24f * (rand01(id + 481) - .5f),
                                            -.088f - .12f * rand01(id + 900)};
                beam(fork, branch, width * .38f, .61f * (1.f - j / float(steps)));
                fork = branch;
            }
        }
        p = q;
    }
    // Spill on the ground, without a crater or a damage event.
    Color glow(1.39f, 1.58f, 2.28f, energy * .86f);
    Point prev = hit + Point{1.39f, 0};
    for (int k = 1; k <= 24; ++k) {
        Point q = hit + Point{1.39f * cosf(k * Pi / 12), 1.39f * sinf(k * Pi / 12)};
        air.mesh.v.insert(air.mesh.v.end(), {{hit, glow}, {prev, glow.alpha(0)}, {q, glow.alpha(0)}});
        prev = q;
    }
}

// One quad per visible tile. The GPU fans it into the active weather
// layers, solves each trajectory, and turns the same quad into a crown
// and an expanding water ring at impact. No particle state to rewind.
static GLuint particles;
static PFNGLDRAWARRAYSINSTANCEDPROC shower;
static void init() {
    shower = nullptr;
    if (art::instanced) {
        shower = reinterpret_cast<decltype(shower)>(SDL_GL_GetProcAddress("glDrawArraysInstancedARB"));
        if (!shower)
            shower = reinterpret_cast<decltype(shower)>(SDL_GL_GetProcAddress("glDrawArraysInstanced"));
    }
    const char *source = R"(
#ifdef LAYERS
#extension GL_ARB_draw_instanced : enable
#else
uniform float layer;
#endif
uniform vec4 camera, air, flux;
varying vec3 world;
varying vec4 tone;
varying vec3 splash;
const vec2 wind=vec2(.845,.535);

vec3 hash3(vec3 seed){
    seed=fract(seed*vec3(.1031,.1030,.0973));
    seed+=dot(seed,seed.yxz+33.33);
    return fract((seed.xxy+seed.yxx)*seed.zyx);
}
void main(){
#ifdef LAYERS
    float layer=float(gl_InstanceIDARB);
#endif
    vec2 root=gl_Vertex.xy;
    bool water=gl_Vertex.z>1.5;
    bool dust=flux.y>.5;
    vec3 seed=vec3(root,layer);
    vec3 phase=hash3(seed);
    float cycle=air.x*(dust?.71:2.01)*(.93+.16*phase.x)+phase.y;
    float u=fract(cycle);
    vec3 samplePoint=hash3(seed+vec3(7.21,16.48,floor(cycle)*.618));
    vec2 contact=floor(root)+samplePoint.xy;
    float size=samplePoint.z;
    bool impact=!dust&&u>=.78;
    if(layer+phase.z>flux.x || (dust&&(water||size<.33)) ||
       (impact&&(flux.z<.5||gl_Vertex.z<.5||size>(water?.81:.39)))){
        gl_Position=vec4(2.,2.,2.,1.);
        return;
    }
    // The fourth coordinate indexes the four corners on each source tile.
    float tail=step(1.5,gl_Vertex.w);
    float side=(gl_Vertex.w==1.||gl_Vertex.w==2.)?1.:-1.;
    vec2 corner=vec2(side,tail*2.-1.);
    float opacity=air.w*(.16+.29*size);
    float radius=max(.0039,.58*camera.w);
    splash=vec3(0.,0.,-1.);
    if(impact){
        float age=(u-.78)/.22;
        float span=water?.174:.104;
        world=vec3(contact+span*corner,.035);
        splash=vec3(corner,age);
        tone=vec4(.694,.898,.98,air.w*.43*(1.-age));
    }else{
        vec3 origin,delta;
        if(dust){
            float flight=sin(3.14159*u);
            origin=vec3(contact+wind*((u-.5)*2.78),.062+size*.61*flight);
            delta=vec3(-wind*(.057+.117*size),0.);
            tone=vec4(.98,.72,.45,opacity*flight*(1.-tail));
        }else{
            float front=sin(2.89*air.x-dot(root,wind)*.82);
            vec3 rise=vec3(-wind*(.12+air.y*(.45+.061*front)),1.);
            float z=4.72*(1.-u/.78);
            origin=vec3(contact,0.)+z*rise;
            delta=rise*(.17+.24*size)*(.91+.32*air.z);
            radius*=.83+.44*size;
            tone=vec4(.694,.859,.961,mix(opacity*smoothstep(0.,.42,4.72-z),.013*air.w,tail));
        }
        vec3 normal=cross(camera.xyz,delta);
        normal*=inversesqrt(max(.00000001,dot(normal,normal)));
        world=origin+delta*tail+normal*(side*radius*(1.-.70*tail));
    }
    gl_Position=gl_ModelViewProjectionMatrix*vec4(world,1.);
})";
    auto vert = std::string("#version 120\n") + (shower ? "#define LAYERS\n" : "") + source;
    particles = shader(vert.c_str(), R"(#version 120
uniform sampler2D sight;
uniform vec4 flux;
varying vec3 world;
varying vec4 tone;
varying vec3 splash;
void main(){
    float alpha=tone.a;
    if(splash.z>=0.){
        float r=length(splash.xy);
        float wave=.82*sqrt(splash.z);
        float edge=max(.035,.78*fwidth(r));
        float ring=1.-smoothstep(edge*.29,edge*1.41,abs(r-wave));
        float crown=1.-smoothstep(.06,.36,r+.61*splash.z);
        alpha*=max(ring,crown);
    }else alpha*=smoothstep(0.,flux.y>.5?.19:.052,world.z);
    float seen=texture2D(sight,world.xy/vec2(64.,44.)).a;
    gl_FragColor=vec4(tone.rgb*flux.w,alpha*smoothstep(.43,.88,seen));
})");
}
static void shutdown() {
    if (particles)
        art::entry<PFNGLDELETEPROGRAMPROC>("glDeleteProgram")(particles);
    particles = 0;
}
static bool active(const Scene &scene) {
    return scene.climate.enabled && !scene.editing && !scene.exhibit && !scene.audit && !scene.reduceMotion;
}
static void emit(Scene &scene, const World &g) {
    if (active(scene) && scene.climate.flash > 0) {
        Air air(scene);
        discharge(scene, g, air);
    }
}
static void draw(Scene &scene, const World &g) {
    auto &a = scene.climate;
    if (!active(scene) || a.rain + a.dust <= .001f)
        return;
    Air air(scene);
    auto &cam = scene.cam;
    float strength = std::max(a.rain, a.dust);
    float density = (scene.quality == 0   ? 3.3f
                     : scene.quality == 1 ? 6.1f
                     : scene.quality == 2 ? 10.7f
                                          : 13.3f) *
                    std::min(1.f, cam.zoom * cam.zoom);
    float tracks = std::max(1.15f, density * (.53f + .47f * strength));
    float fade =
        strength * (1.f - .41f * a.night) * (scene.contrast ? .73f : 1.f) * (scene.reduceFlash ? .65f : 1.f);
    Point wind{.845f, .535f};
    Point slant = Point{0, 0, 1} - wind * (.12f + .45f * a.wind);
    Point slope = cam.screen(slant * 4.72f) - cam.screen({});
    float pad = cam.scale() * 1.55f;
    static std::vector<std::array<float, 4>> tiles;
    tiles.clear();
    for (int i = 0; i < Cells; ++i) {
        if (!scene.reveal && g.players[scene.me].sight[i] != 2)
            continue;
        Point p = center(i), screen = cam.screen(p);
        if (screen.x + std::max(slope.x, 0.f) < -pad ||
            screen.x + std::min(slope.x, 0.f) > cam.w - cam.side + pad ||
            screen.y + std::max(slope.y, 0.f) < -pad || screen.y + std::min(slope.y, 0.f) > cam.h + pad)
            continue;
        float surface = g.map.tile[i] == Water ? 2 : (g.walls[i] || g.map.tile[i] == Rock ? 0 : 1);
        for (int corner : {0, 1, 2, 2, 3, 0})
            tiles.push_back({p.x, p.y, surface, float(corner)});
    }
    if (tiles.empty())
        return;
    glBindTexture(GL_TEXTURE_2D, scene.mask);
    use(particles);
    art::u4(location(particles, "camera"), air.eye.x, air.eye.y, air.eye.z, air.pixel);
    art::u4(location(particles, "air"), a.seconds, a.wind, a.storm, fade);
    art::u4(location(particles, "flux"), tracks, a.dust > a.rain, scene.detail() && cam.scale() > 29,
            scene.reduceFlash ? .8f : 1.f);
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(4, GL_FLOAT, sizeof(tiles.front()), tiles.data());
    if (shower)
        shower(GL_TRIANGLES, 0, int(tiles.size()), int(ceilf(tracks)));
    else {
        auto layer = location(particles, "layer");
        for (int i = 0; i < tracks; ++i) {
            uniform1(layer, i);
            glDrawArrays(GL_TRIANGLES, 0, int(tiles.size()));
        }
    }
    glDisableClientState(GL_VERTEX_ARRAY);
    use(0);
}
} // namespace weatherfx
