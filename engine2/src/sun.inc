// World-space sunlight. Project parallel rays onto z=0 and keep height as
// the depth coordinate. The map stays north-up as the player orbits.
namespace sun {
constexpr const char *source = R"(
uniform sampler2DShadow sunDepth;
uniform vec3 sunAxis;
uniform vec4 sunBox;     // map centre, inverse span in tiles, inverse resolution
uniform vec2 sunFilter;  // detail tier (zero disables sampling), depth bias
// In orthographic play, screen distance from the focus point matters
// more than eye depth. Two nested square projections share one depth atlas.
uniform vec4 sunCore;    // focus, inverse span, ratio of near/far texel widths
vec3 sunCoord(vec3 p){
    vec2 floorPoint=p.xy-sunAxis.xy*p.z;
    return vec3(.5+(floorPoint-sunBox.xy)*sunBox.z,.5-p.z/32.-sunFilter.y);
}
// Air samples use the wide projection to avoid changing density at the seam.
float sunRay(vec3 p){
    if(sunFilter.x<.5)return 1.;
    vec3 uv=sunCoord(p);
    if(max(abs(uv.x-.5),abs(uv.y-.5))>=.499)return 1.;
    if(sunCore.z>0.)uv.x*=.5;
    return shadow2D(sunDepth,uv).r;
}
float disk(vec3 uv,float footprint){
    // Opposed pairs on two rotated rings avoid the square footprint of a
    // box PCF filter. Match the world-space radius through the blend zone.
    vec3 d=vec3(.5,1.,0.)*footprint;
    // Areas touching the ground remain tight. Estimate blockers above
    // the contact layer by four elevated comparisons. A
    // projected canopy gets a broader penumbra than a wheel or a boot.
    vec3 x=vec3(d.x*1.43,0.,0.), y=vec3(0.,d.y*1.43,0.);
    vec3 p=uv-vec3(0.,0.,.22/32.);
    float open=shadow2D(sunDepth,p+x).r+shadow2D(sunDepth,p-x).r
              +shadow2D(sunDepth,p+y).r+shadow2D(sunDepth,p-y).r;
    d*=mix(2.23,.74,.25*open);
    vec3 a=d*vec3(.42,.12,0.), b=d*vec3(-.12,.42,0.);
    vec3 c=d*vec3(.86,-.32,0.), e=d*vec3(.32,.86,0.);
    vec3 f=d*vec3(.41,-.79,0.), g=d*vec3(.79,.41,0.);
    float atCentre=shadow2D(sunDepth,uv).r;
    float inner=shadow2D(sunDepth,uv+a).r+shadow2D(sunDepth,uv-a).r
               +shadow2D(sunDepth,uv+b).r+shadow2D(sunDepth,uv-b).r;
    float outer=shadow2D(sunDepth,uv+c).r+shadow2D(sunDepth,uv-c).r
               +shadow2D(sunDepth,uv+e).r+shadow2D(sunDepth,uv-e).r
               +shadow2D(sunDepth,uv+f).r+shadow2D(sunDepth,uv-f).r
               +shadow2D(sunDepth,uv+g).r+shadow2D(sunDepth,uv-g).r;
    return .16*atCentre+.11*inner+.05*outer;
}
float sunVisibility(vec3 p){
    if(sunFilter.x<.5)return 1.;
    vec3 uv=sunCoord(p);
    float edge=max(abs(uv.x-.5),abs(uv.y-.5));
    if(edge>=.498)return 1.;
    float lit;
    if(sunFilter.x<1.5){
        lit=shadow2D(sunDepth,uv).r;
    }else if(sunCore.z<=0.){
        vec3 a=vec3(.87,.32,0.)*sunBox.w;
        vec3 b=vec3(-a.y,a.x,0.);
        lit=.25*(shadow2D(sunDepth,uv+a).r+shadow2D(sunDepth,uv-a).r+
                 shadow2D(sunDepth,uv+b).r+shadow2D(sunDepth,uv-b).r);
    }else{
        vec2 nearUV=(p.xy-sunAxis.xy*p.z-sunCore.xy)*sunCore.z;
        float blend=smoothstep(.395,.485,max(abs(nearUV.x),abs(nearUV.y)));
        float radius=clamp(.029*sunBox.z,sunBox.w*1.41,sunBox.w*2.87);
        float fine=1., broad=1.;
        if(blend<1.)fine=disk(vec3(.75+.5*nearUV.x,.5+nearUV.y,uv.z),radius/sunCore.w);
        if(blend>0.)broad=disk(vec3(.5*uv.x,uv.yz),radius);
        lit=mix(fine,broad,blend);
    }
    return mix(lit,1.,smoothstep(.47,.498,edge));
}
)";

struct Target {
    PFNGLGENFRAMEBUFFERSPROC gen = nullptr;
    PFNGLBINDFRAMEBUFFERPROC bind = nullptr;
    PFNGLFRAMEBUFFERTEXTURE2DPROC attach = nullptr;
    PFNGLCHECKFRAMEBUFFERSTATUSPROC check = nullptr;
    PFNGLDELETEFRAMEBUFFERSPROC release = nullptr;
    GLuint fbo = 0, depth = 0, fallback = 0;
    int size = 0, limit = 0, tier = 0, layers = 0;
    float x = 0, y = 0, span = 1, coreX = 0, coreY = 0, coreSpan = 1;
    bool ext = false, failed = false;

    bool init() {
        if (failed || fbo)
            return !failed;
        const auto *version = glGetString(GL_VERSION);
        ext = !(version && *version >= '3') && !SDL_GL_ExtensionSupported("GL_ARB_framebuffer_object");
        if (ext && !SDL_GL_ExtensionSupported("GL_EXT_framebuffer_object"))
            return false;
#define SUN_LOAD(fn, proc)                                                                                   \
    fn = reinterpret_cast<decltype(fn)>(SDL_GL_GetProcAddress(ext ? #proc "EXT" : #proc))
        SUN_LOAD(gen, glGenFramebuffers);
        SUN_LOAD(bind, glBindFramebuffer);
        SUN_LOAD(attach, glFramebufferTexture2D);
        SUN_LOAD(check, glCheckFramebufferStatus);
        SUN_LOAD(release, glDeleteFramebuffers);
#undef SUN_LOAD
        if (!gen || !bind || !attach || !check || !release)
            return false;
        GLint dims[2];
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &limit);
        glGetIntegerv(GL_MAX_VIEWPORT_DIMS, dims);
        limit = std::min({limit, dims[0], dims[1]});
        if (limit < 512)
            return false;
        gen(1, &fbo);
        glGenTextures(1, &depth);
        return fbo && depth;
    }

    // Called with our FBO bound. No colour attachment is needed.
    bool resize(int quality) {
        const int projections = quality >= 3 && limit >= 4096 ? 2 : 1;
        const int requested =
            projections == 2 ? std::min(limit / 2, 3072) : std::min(limit, 512 << std::clamp(quality, 1, 3));
        if (size == requested && layers == projections)
            return true;
        art::active(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D, depth);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_R_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, projections * requested, requested, 0,
                     GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
        attach(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
        if (check(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            return false;
        size = requested;
        layers = projections;
        return true;
    }

    void frame(const Camera &cam) {
        // Cover the diagonal, independent of heading. Quantize the span and
        // snap the centre to light texels to keep shadows still while panning.
        const float diagonal = hypotf(cam.w - cam.side, cam.h / sinf(cam.tilt)) / cam.scale();
        span = std::min(std::max(Width, Height) + 12.f, 4.f * ceilf((diagonal + 6.f) * .25f));
        const auto snap = [&](float centre, float extent) {
            float pad = std::min(extent * .5f, span * .5f - 6.f);
            float c = std::clamp(centre, pad, extent - pad);
            return roundf(c * size / span) * (span / size);
        };
        x = snap(cam.x, Width);
        y = snap(cam.y, Height);
        coreSpan = span * .52f;
        coreX = roundf(cam.x * size / coreSpan) * (coreSpan / size);
        coreY = roundf(cam.y * size / coreSpan) * (coreSpan / size);
    }
};
static Target map;

// Horizontal displacement per tile of height. A continuous arc keeps
// the key light, ground projection and shadow sampler in perfect register.
static Point axis{.702f, -.892f, 1};
static float dawn = 0, dusk = 0;
void reset() {
    map.tier = 0;
    axis = {.702f, -.892f, 1};
    dawn = dusk = 0;
}
static void begin(const Scene &scene) {
    reset();
    const auto &a = scene.climate;
    if (!a.enabled)
        return;
    float t = a.hour * Pi / 12.f;
    float low = sinf(t);
    axis = {low * (1.6f + .67f * low * low), -.53f - .57f * a.night - .29f * low * low, 1};
    dawn = auSmooth(1.f - fabsf(a.hour - 6.7f) / 2.9f);
    dusk = auSmooth(1.f - fabsf(a.hour - 17.7f) / 3.1f);
}

// The caster shares the animated vertex shader but not its fragment
// program. Set the same clock and wind on both for matching silhouettes.
static void climateUniforms(GLuint program, const Climate &a, bool fixed) {
    art::u4(location(program, "weather"), a.wet, a.rain, a.wind, a.storm);
    art::u4(location(program, "climateDust"), a.dust, a.fog, a.night, fixed ? 0.f : a.seconds);
    art::u4(location(program, "solar"), dawn, dusk, a.enabled ? 1.f : 0.f, a.flash);
    art::u4(location(program, "climate"), 0.f, a.wet, 0.f, 0.f);
}
void apply(GLuint program) {
    art::active(GL_TEXTURE3);
    // The Mac driver validates depth samplers even when filtering is off.
    // Keep a complete, fully lit texel for portraits and the depth pass,
    // where sampling the active shadow attachment would also be invalid.
    if (!map.tier && !map.fallback) {
        glGenTextures(1, &map.fallback);
        glBindTexture(GL_TEXTURE_2D, map.fallback);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_R_TO_TEXTURE);
        const float lit = 1.f;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT16, 1, 1, 0, GL_DEPTH_COMPONENT, GL_FLOAT, &lit);
    }
    glBindTexture(GL_TEXTURE_2D, map.tier ? map.depth : map.fallback);
    art::active(GL_TEXTURE0);
    art::u1i(location(program, "sunDepth"), 3);
    art::u3(location(program, "sunAxis"), axis.x, axis.y, 1);
    const float texel = 1.f / std::max(1, map.size);
    art::u4(location(program, "sunCore"), map.coreX, map.coreY,
            map.layers == 2 && map.tier ? 1.f / map.coreSpan : 0.f, map.coreSpan / map.span);
    art::u4(location(program, "sunBox"), map.x, map.y, 1.f / map.span, texel);
    art::u2(location(program, "sunFilter"), float(map.tier), (.001f + .13f * texel * map.span) / 32.f);
}

bool render(const Scene &scene) {
    map.tier = 0;
    use(art::casterProgram);
    climateUniforms(art::casterProgram, scene.climate, scene.reduceMotion);
    use(0);
    if (scene.quality <= 0 || map.failed)
        return false;
    if (!map.init()) {
        std::cerr << "Sun shadow target unavailable, using projected shadows.\n";
        map.failed = true;
        return false;
    }
    GLint draw, read = 0, current, active, texture[3];
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &draw);
    if (!map.ext)
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read);
    glGetIntegerv(GL_CURRENT_PROGRAM, &current);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &active);
    for (int i = 0; i < 3; ++i) {
        art::active(GL_TEXTURE1 + i);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, texture + i);
    }
    map.bind(GL_FRAMEBUFFER, map.fbo);
    // Keep the opt-in performance setting on a single shadow projection.
    const int quality = scene.renderScale ? scene.quality : 1;
    if (map.resize(quality)) {
        map.frame(scene.cam);
        // Never sample the depth attachment being written. The shared rig
        // shader still runs its construction, damage and foliage cutouts.
        use(art::program);
        apply(art::program);
        use(0);
        glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_POLYGON_BIT | GL_TRANSFORM_BIT |
                     GL_VIEWPORT_BIT | GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT);
        glDisable(GL_BLEND);
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_STENCIL_TEST);
        glDisable(GL_CULL_FACE);
        glDisable(GL_TEXTURE_2D);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LEQUAL);
        glDepthRange(0, 1);
        glClearDepth(1);
        glClear(GL_DEPTH_BUFFER_BIT);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(scene.quality >= 3 ? 1.85f : 1.35f, 3.f);
        for (int i = 0; i < map.layers; ++i) {
            glViewport(i * map.size, 0, map.size, map.size);
            glMatrixMode(GL_PROJECTION);
            glPushMatrix();
            glLoadIdentity();
            const float x = i ? map.coreX : map.x, y = i ? map.coreY : map.y;
            const float r = (i ? map.coreSpan : map.span) * .5f;
            glOrtho(x - r, x + r, y - r, y + r, -16., 16.);
            glMatrixMode(GL_MODELVIEW);
            glPushMatrix();
            const GLfloat shear[] = {1, 0, 0, 0, 0, 1, 0, 0, -axis.x, -axis.y, 1, 0, 0, 0, 0, 1};
            glLoadMatrixf(shear);
            // The static scenery list also contains translucent contact ovals.
            glEnable(GL_ALPHA_TEST);
            glAlphaFunc(GL_GREATER, .5f);
            if (scene.scenery)
                glCallList(scene.scenery);
            else
                scene.props.draw();
            scene.actors.draw();
            if (art::compactShadows(scene))
                art::drawCompactCasters();
            glDisable(GL_ALPHA_TEST);
            art::render(scene, true, art::compactShadows(scene));
            glPopMatrix();
            glMatrixMode(GL_PROJECTION);
            glPopMatrix();
        }
        glPopAttrib();
        map.tier = quality;
    } else {
        std::cerr << "Incomplete sun framebuffer, using projected shadows.\n";
        map.failed = true;
    }
    map.bind(GL_FRAMEBUFFER, draw);
    if (!map.ext && read != draw)
        map.bind(GL_READ_FRAMEBUFFER, read);
    for (int i = 0; i < 3; ++i) {
        art::active(GL_TEXTURE1 + i);
        glBindTexture(GL_TEXTURE_2D, texture[i]);
    }
    art::active(active);
    use(current);
    return map.tier > 0;
}

void shutdown() {
    if (map.fbo)
        map.release(1, &map.fbo);
    if (map.depth)
        glDeleteTextures(1, &map.depth);
    if (map.fallback)
        glDeleteTextures(1, &map.fallback);
    map = Target{};
}
} // namespace sun
