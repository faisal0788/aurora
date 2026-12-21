// Coarse diffuse light transport on the map grid. Bake the static surfaces
// once; stamp only visible moving reflectors, then gather around each tile.
// RGB is incident radiance, A is the fraction of sky blocked by nearby walls.
// Keeping the field in world space lets occluded and off-camera surfaces
// contribute without requiring a second full-resolution G-buffer.
namespace sky {
struct Patch {
    float r, g, b, height;
};
static std::array<Patch, Cells> base{}, lastSurface{};
static bool fieldValid = false;
static GLuint indirect = 0;
static void build(const Map &map) {
    for (int i = 0; i < Cells; ++i) {
        switch (map.tile[i]) {
        case Water:
            base[i] = {.034f, .37f, .59f, 0};
            break;
        case Sand:
            base[i] = {.91f, .675f, .35f, 0};
            break;
        case Forest:
            base[i] = {.13f, .28f, .05f, .72f};
            break;
        case Road:
            base[i] = {.235f, .219f, .21f, 0};
            break;
        case Ore:
            base[i] = {.105f, .438f, .414f, .12f};
            break;
        case Rock:
            base[i] = {.48f, .342f, .204f, .91f};
            break;
        default:
            base[i] = {.292f, .395f, .074f, 0};
            break;
        }
    }
}
static void shutdown() {
    if (indirect)
        glDeleteTextures(1, &indirect);
    indirect = 0;
    fieldValid = false;
}
static void bindField() {
    art::active(GL_TEXTURE7);
    if (!indirect) {
        glGenTextures(1, &indirect);
        glBindTexture(GL_TEXTURE_2D, indirect);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, Width, Height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    } else
        glBindTexture(GL_TEXTURE_2D, indirect);
    art::active(GL_TEXTURE0);
}
static void gather(const Scene &scene, const World &g) {
    if (scene.quality < 2 || scene.exhibit)
        return;
    auto surface = base;
    for (const auto &[id, e] : g.units) {
        if (e.carrier || e.air || (!scene.reveal && !g.visible(scene.me, e)) || !valid(e.pos()))
            continue;
        const float stage = e.work ? 1.f - e.work / float(std::max(1, e.duration)) : 1.f;
        const int radius = e.building() ? e.stats().radius : 0;
        const float weight = stage * (e.building() ? .85f : e.stats().infantry() ? .065f : .32f);
        Color paint(PaintColors[e.side]);
        for (int y = -radius; y <= radius; ++y)
            for (int x = -radius; x <= radius; ++x) {
                int k = cell(cx(e.pos()) + x, cy(e.pos()) + y);
                if (!valid(k))
                    continue;
                auto &tile = surface[k];
                auto reflect = [weight](float &c, float channel) {
                    c += (.27f + channel * .43f - c) * weight;
                };
                reflect(tile.r, paint.r);
                reflect(tile.g, paint.g);
                reflect(tile.b, paint.b);
                tile.height = std::max(tile.height, weight);
            }
    }
    // Movement between simulation steps usually leaves the patch samples
    // unchanged. Reuse probes without assuming equal ticks imply equal fog.
    if (fieldValid && std::memcmp(surface.data(), lastSurface.data(), sizeof(surface)) == 0)
        return;
    lastSurface = surface;
    fieldValid = true;
    std::array<unsigned char, Cells * 4> probes{};
    auto pack = [](float f) { return static_cast<unsigned char>(std::clamp(f * 255.f + .5f, 0.f, 255.f)); };
    for (int i = 0; i < Cells; ++i) {
        float sum = 0;
        Patch incoming{};
        for (int y = -2; y <= 2; ++y)
            for (int x = -2; x <= 2; ++x) {
                if (x * x + y * y > 5)
                    continue;
                int k = cell(cx(i) + x, cy(i) + y);
                if (!valid(k))
                    continue;
                auto &a = surface[k];
                // Bias toward the sun-exposed walls. A blocked sky attenuates
                // reflected light rather than producing self-lit dark corners.
                float weight = 1.f / (.65f + x * x + y * y);
                float solid = weight * a.height;
                float transfer = weight - solid * (.41f + .085f * (x - y));
                incoming.r += a.r * transfer;
                incoming.g += a.g * transfer;
                incoming.b += a.b * transfer;
                incoming.height += solid;
                sum += weight;
            }
        probes[i * 4] = pack(incoming.r / sum);
        probes[i * 4 + 1] = pack(incoming.g / sum);
        probes[i * 4 + 2] = pack(incoming.b / sum);
        probes[i * 4 + 3] = pack(incoming.height / sum);
    }
    bindField();
    art::active(GL_TEXTURE7);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, Width, Height, GL_RGBA, GL_UNSIGNED_BYTE, probes.data());
    art::active(GL_TEXTURE0);
}
static const char *source = R"(
uniform vec3 skyView;
uniform vec4 skyField;
uniform sampler2D bounceGrid;
float daylight(vec3 p){
    if(skyField.w<1.5) return 1.;
    // Broken cloud deck projected along the same ray as the shadow map.
    vec2 sheet=p.xy-vec2(.702,-.892)*p.z-skyField.z*vec2(.19,.12);
    vec2 q=sheet*vec2(.36,.44);
    vec2 ripple=sin(q.yx*2.32+.52*sin(q*3.47));
    vec2 wide=sin(q+vec2(.9,-.3)+.39*ripple);
    float cover=wide.x+wide.y+.21*(ripple.x-ripple.y);
    return (1.024-.285*smoothstep(.38,1.80,cover))*(1.+.033*sin(skyField.z*.084));
}
vec3 diffuseBounce(vec3 c,vec3 p,vec3 normal,float light){
    if(skyField.w<1.5)return c;
    vec4 field=texture2D(bounceGrid,(p.xy+normal.xy*.72)/vec2(64.,44.));
    float reach=1./(1.+.33*max(p.z,0.)*max(p.z,0.));
    float side=1.-.78*clamp(normal.z,0.,1.);
    vec3 irradiance=(field.rgb*vec3(1.19,.99,.83)+vec3(.054,.083,.158))*
                    (.61+.39*light)*(.27+.73*side);
    vec3 energy=max(c,vec3(0.));
    float occlusion=field.a*reach*(.36-.12*light);
    return sqrt(max(vec3(0.),energy*energy*(1.-occlusion)+
                    reach*irradiance*(.013+.265*energy*energy)));
}
vec3 airlight(vec3 c,vec3 p){
    if(skyField.w<1.5)return c;
    float back=dot(skyField.xy-p.xy,skyView.xy);
    float haze=.144*smoothstep(-2.,20.,back)*(1.-.52*smoothstep(0.,3.,p.z));
    vec3 air=mix(vec3(.548,.758,.94),vec3(.985,.84,.64),skyView.z);
    return mix(c,air,haze);
}
)";

static void apply(GLuint program, const Scene &scene, bool portrait = false) {
    use(program);
    sun::apply(program);
    radiance::apply(program);
    bindField();
    art::u1i(location(program, "bounceGrid"), 7);
    auto &cam = scene.cam;
    float s = sinf(cam.turn), c = cosf(cam.turn);
    float towards = std::max(0.f, (-.702f * s + .892f * c) * cosf(cam.tilt));
    art::u3(location(program, "skyView"), s, c, towards);
    // The portrait cache has no map or time of day.
    art::u4(location(program, "skyField"), cam.x, cam.y, scene.reduceMotion ? 0.f : scene.time,
            portrait || scene.exhibit ? 1.f : scene.quality);
}
} // namespace sky

// GLSL requires #version first. Compile a single copy of the light functions
// into each consumer. The model vertex shader supplies posed map coordinates.
static GLuint fieldProgram(const char *vert, std::string frag) {
    frag.insert(frag.find('\n') + 1, std::string(sun::source) + radiance::source + sky::source);
    return shader(vert, frag.c_str());
}
