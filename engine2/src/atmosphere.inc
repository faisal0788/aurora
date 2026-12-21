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
uniform vec4 weather, climateDust, solar;
uniform sampler2D nightGrid;
uniform float lampPower;
// actor = 1 for models, 0 for visible ground. Negative values attenuate
// local lights at the boundary of the commander's line of sight.
float overcast(){
    return min(1.,weather.y*1.05+climateDust.y*.76+climateDust.x*.53);
}
float nightShift(){
    return smoothstep(.0,.83,climateDust.z);
}
vec3 fieldLight(vec3 c, vec3 p, vec3 n, float lit, float actor) {
    if(solar.z<.5)return c;
    float deck=overcast();
    float golden=(solar.x+solar.y)*(1.-.73*deck);
    float cool=climateDust.z*(1.-.69*golden);
    float light=clamp(lit,0.,1.);
    float directional=smoothstep(-.04,.74,dot(n,normalize(sunAxis)));
    float facing=light*(.53+.47*directional);
    float subject=max(0.,actor);
    float y=dot(c,vec3(.24,.66,.10));
    // Warm direct light, lavender shade and blue fill stay separate.
    vec3 chalk=mix(vec3(.77,.77,.94),vec3(1.44,1.075,.56),facing);
    vec3 blush=mix(vec3(.73,.61,.82),vec3(1.50,.896,.62),facing);
    c*=mix(vec3(1.),mix(chalk,blush,solar.y),golden);
    c+=golden*light*mix(vec3(.060,.029,.004),vec3(.078,.022,.017),solar.y);
    vec3 silver=mix(vec3(.22,.34,.52),vec3(.36,.535,.78),facing);
    silver+=subject*vec3(.14,.13,.065);
    vec3 nautical=mix(c,vec3(y),.42)*silver+vec3(.006,.024,.060);
    c=mix(c,nautical,cool);
    c*=mix(vec3(1.),vec3(.73,.814,.923),deck*(1.-.57*cool));
    if(lampPower>.001 && actor>-.999){
        vec3 lamps=texture2D(nightGrid,p.xy/vec2(64.,44.)).rgb;
        // Model height attenuates low, grazing beams. Luminance and
        // roughness keep the road grain and the shape of a painted hull.
        float low=1.-smoothstep(.08,1.67,p.z);
        float incident=lampPower*min(1.,actor+1.)*low;
        vec3 spill=lamps*(.19+.92*y+.23*min(vec3(.72),c))*(.82+.23*max(0.,n.z));
        c+=spill*incident*(1.+.25*weather.x)*(1.-.25*subject);
    }
    c+=solar.w*vec3(.56,.64,.80)*(.18+.74*max(0.,n.z)+.33*y);
    return c;
}
// Bright fittings are material regions of the moving mesh. Shade each pane
// in bind space so a camera pan cannot switch a room's lights on or off.
vec3 fixture(vec3 c, vec3 local, float m, float seed, bool site, bool marked,
             vec3 stripe, float powered, float facing) {
    if(solar.z<.5)return c;
    float night=nightShift();
    if(marked){
        c=mix(c,stripe*(.62+.28*facing)+.037,.57*night+.16*(solar.x+solar.y));
    }
    if(night<=.001||powered<=.01)return c;
    vec3 glow=vec3(0.);
    if(m==13.)glow=vec3(1.32,1.06,.61);
    else if(m==19.) glow=vec3(.19,.84,1.36);
    else if(site&&(m==12.||m==25.||m==45.)){
        vec3 q=local/vec3(4.6,4.6,4.1);
        vec3 id=floor(q);
        float value=fract(dot(id,vec3(.83,.37,.71))+seed*7.57);
        vec3 warm=mix(vec3(1.31,.692,.241),vec3(1.39,1.03,.57),value);
        glow=value<.12 ? vec3(.023,.097,.19):value>.86 ? vec3(.37,.78,1.04):warm;
        glow*=smoothstep(2.,6.,local.z);
    }else if(site&&(m==122.||m==124.||m==128.))glow=vec3(.51,.185,.04);
    return c+glow*powered*night;
}
uniform vec4 skyField;
uniform sampler2D bounceGrid;
float daylight(vec3 p){
    if(skyField.w<1.5) return 1.;
    // Broken cloud deck projected along the same ray as the shadow map.
    vec2 sheet=p.xy-sunAxis.xy*p.z-skyField.z*vec2(.19,.12);
    vec2 q=sheet*vec2(.36,.44);
    vec2 ripple=sin(q.yx*2.32+.52*sin(q*3.47));
    vec2 wide=sin(q+vec2(.9,-.3)+.39*ripple);
    float cover=wide.x+wide.y+.21*(ripple.x-ripple.y);
    float intensity=(1.024-.285*smoothstep(.38,1.80,cover))*(1.+.033*sin(skyField.z*.084));
    if(solar.z<.5)return intensity;
    return mix(intensity,mix(.89,.78,overcast()),max(climateDust.z,overcast()));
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
    if(solar.z>.5){
        float dusk=solar.x+solar.y;
        air=mix(air,mix(vec3(1.,.79,.49),vec3(1.,.564,.417),solar.y),dusk);
        air=mix(air,vec3(.105,.273,.454),climateDust.z*(1.-.59*dusk));
        haze*=1.+dusk*.88+.43*climateDust.z;
    }
    return mix(c,air,haze);
}
)";

static void apply(GLuint program, const Scene &scene, bool portrait = false) {
    use(program);
    sun::apply(program);
    radiance::apply(program);
    bindField();
    art::u1i(location(program, "bounceGrid"), 7);
    night::apply(program);
    auto &cam = scene.cam;
    float s = sinf(cam.turn), c = cosf(cam.turn);
    auto a = portrait || scene.exhibit ? Climate{} : scene.climate;
    sun::climateUniforms(program,a,scene.reduceMotion);
    float towards = std::max(0.f, (-sun::axis.x * s - sun::axis.y * c) * cosf(cam.tilt));
    if (a.enabled)
        towards = std::min(1.f, towards / std::max(1.f, hypotf(sun::axis.x, sun::axis.y)));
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
