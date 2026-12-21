// One scene framebuffer per GL context. The HUD and cached portraits keep
// their native colors and sharpness on the window framebuffer.
namespace post {
constexpr auto vertex = R"(#version 120
varying vec2 uv;
void main(){
    gl_Position=gl_Vertex;
    uv=.5+.5*gl_Vertex.xy;
}
)";

// The surface shaders supply display-referred colors, including highlights
// above white. Accumulate scattered light in linear space. Use the spare
// alpha channel for the amount of sunlit air up to the visible surface.
constexpr auto separate = R"(
varying vec2 uv;
uniform sampler2D image, depthMap;
uniform vec2 pixel;
uniform vec3 origin, across, up, eye;
vec3 bright(vec2 p){
    vec3 c=clamp(texture2D(image,p).rgb,0.,3.);
    float peak=max(max(c.r,c.g),c.b);
    float energy=mix(dot(c,vec3(.25,.65,.1)),peak,.72);
    return c*c*smoothstep(.84,1.36,energy);
}
float shafts(){
    if(sunFilter.x<1.5)return 0.;
    // The main projection is orthographic, with a 320-tile depth span.
    float z=texture2D(depthMap,uv).r;
    if(z>=.9999)return 0.;
    vec3 surface=origin+uv.x*across+uv.y*up+eye*((.5-z)*320.);
    float lengthToSky=clamp((3.2-surface.z)/max(.2,eye.z),0.,6.);
    if(lengthToSky<=0.)return 0.;
    int count=sunFilter.x>2.5?16:8;
    float stride=lengthToSky/float(count);
    // Interleave the start across pixels to avoid discrete shadow bands.
    float offset=fract(dot(floor(gl_FragCoord.xy),vec2(.754878,.56984)));
    float scatter=0.;
    for(int i=0;i<16;i++){
        if(i>=count)break;
        vec3 p=surface+eye*((float(i)+offset)*stride);
        scatter+=sunRay(p)*(1.-smoothstep(.25,3.2,p.z));
    }
    float backlight=max(0.,dot(eye,normalize(vec3(-.702,.892,-1.))));
    return scatter*stride*(.012+.021*backlight*backlight);
}
void main(){
    vec2 d=vec2(pixel.x,-pixel.y);
    vec3 energy=bright(uv+pixel)+bright(uv-pixel)+bright(uv+d)+bright(uv-d);
    gl_FragColor=vec4(.25*energy,shafts());
}
)";
// Nine-tap separable Gaussian using linear filtering between taps.
constexpr auto blur = R"(#version 120
varying vec2 uv;
uniform sampler2D image;
uniform vec2 direction;
void main(){
    vec2 a=direction*1.384615,b=direction*3.230769;
    gl_FragColor=.227027*texture2D(image,uv)
        +.316216*(texture2D(image,uv+a)+texture2D(image,uv-a))
        +.070270*(texture2D(image,uv+b)+texture2D(image,uv-b));
}
)";

constexpr auto composite = R"(#version 120
varying vec2 uv;
uniform sampler2D image, depthMap, haze;
uniform vec2 pixel;
uniform float pitch, ultra, bloom;
// Paired horizon samples cancel on sloping surfaces. World-space falloff
// rejects unrelated surfaces behind aircraft and along building silhouettes.
float pairAO(float z,vec2 delta){
    vec2 d=sign(delta)*floor(abs(delta)+.5);
    vec2 tap=d*pixel;
    vec2 dz=320.*(z-vec2(texture2D(depthMap,uv+tap).r,texture2D(depthMap,uv-tap).r));
    vec2 d2=dot(d,d)*pitch*pitch+dz*dz;
    vec2 rise=dz*inversesqrt(max(d2,vec2(.000001)))*max(vec2(0.),1.-d2*2.7);
    return max(0.,rise.x+rise.y-.065);
}
float contact(float z){
    float radius=clamp(.148/pitch,3.,mix(16.,26.,ultra));
    float a=pairAO(z,vec2(.34,0.)*radius)+pairAO(z,vec2(0.,.34)*radius);
    a+=pairAO(z,vec2(.57,.57)*radius)+pairAO(z,vec2(.57,-.57)*radius);
    if(ultra>.5){
        a+=pairAO(z,vec2(.28,.28)*radius)+pairAO(z,vec2(.28,-.28)*radius);
        a+=pairAO(z,vec2(.93,.22)*radius)+pairAO(z,vec2(-.22,.93)*radius);
        a*=.5;
    }
    return min(.32,.094*a);
}
void main(){
    vec3 c=max(vec3(0.),texture2D(image,uv).rgb);
    float z=texture2D(depthMap,uv).r;
    float peak=max(max(c.r,c.g),c.b);
    // Prevent light or depth detail from appearing in unexplored fog.
    float visible=smoothstep(.08,.20,peak);
    if(z<.9999&&visible>0.){
        float occlusion=contact(z)*(1.-smoothstep(.65,1.16,peak));
        vec4 light=texture2D(haze,uv);
        c*=1.-visible*occlusion;
        c=mix(c,vec3(1.,.925,.79),visible*light.a);
        c=sqrt(c*c+bloom*visible*light.rgb);
    }
    // Soft highlight shoulder. Retain the exact base curve below the knee.
    vec3 over=max(c-.89,vec3(0.));
    gl_FragColor=vec4(min(c,.89)+.11*over/(.11+over),1.);
}
)";

enum { Frame, Glow, Scratch, Multi, Targets };
struct Pipeline {
    PFNGLGENFRAMEBUFFERSPROC gen = nullptr;
    PFNGLBINDFRAMEBUFFERPROC bind = nullptr;
    PFNGLFRAMEBUFFERTEXTURE2DPROC attach = nullptr;
    PFNGLCHECKFRAMEBUFFERSTATUSPROC check = nullptr;
    PFNGLDELETEFRAMEBUFFERSPROC release = nullptr;
    PFNGLGENRENDERBUFFERSPROC genMS = nullptr;
    PFNGLBINDRENDERBUFFERPROC bindMS = nullptr;
    PFNGLRENDERBUFFERSTORAGEMULTISAMPLEPROC storage = nullptr;
    PFNGLFRAMEBUFFERRENDERBUFFERPROC attachMS = nullptr;
    PFNGLDELETERENDERBUFFERSPROC releaseMS = nullptr;
    PFNGLBLITFRAMEBUFFERPROC blit = nullptr;
    PFNGLDELETEPROGRAMPROC discard = nullptr;
    PFNGLCLAMPCOLORPROC clampColor = nullptr;
    GLint vertexClamp = GL_TRUE, fragmentClamp = GL_FIXED_ONLY;
    GLuint filter = 0, gaussian = 0, resolve = 0, upscale = 0;
    GLuint fbo[Targets]{}, color[3]{}, depth = 0, ms[2]{};
    GLint viewport[4]{};
    int w = 0, h = 0, bw = 0, bh = 0, samples = 0, limit = 0, windowSamples = 0;
    bool active = false, failed = false;

    void init() {
        auto version = glGetString(GL_VERSION);
        if ((!version || *version < '3') && (!SDL_GL_ExtensionSupported("GL_ARB_framebuffer_object") ||
                                             !SDL_GL_ExtensionSupported("GL_ARB_texture_float")))
            throw std::runtime_error("Floating point framebuffer unavailable");
#define POST_LOAD(fn, name) fn = art::entry<decltype(fn)>(#name)
        POST_LOAD(gen, glGenFramebuffers);
        POST_LOAD(bind, glBindFramebuffer);
        POST_LOAD(attach, glFramebufferTexture2D);
        POST_LOAD(check, glCheckFramebufferStatus);
        POST_LOAD(release, glDeleteFramebuffers);
        POST_LOAD(genMS, glGenRenderbuffers);
        POST_LOAD(bindMS, glBindRenderbuffer);
        POST_LOAD(storage, glRenderbufferStorageMultisample);
        POST_LOAD(attachMS, glFramebufferRenderbuffer);
        POST_LOAD(releaseMS, glDeleteRenderbuffers);
        POST_LOAD(blit, glBlitFramebuffer);
        POST_LOAD(discard, glDeleteProgram);
#undef POST_LOAD
        if (version && *version >= '3')
            clampColor = art::entry<decltype(clampColor)>("glClampColor");
        else if (SDL_GL_ExtensionSupported("GL_ARB_color_buffer_float"))
            clampColor = art::entry<decltype(clampColor)>("glClampColorARB");
        GLint maxTexture, maxBuffer, maxSamples;
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTexture);
        glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &maxBuffer);
        glGetIntegerv(GL_MAX_SAMPLES, &maxSamples);
        glGetIntegerv(GL_SAMPLES, &windowSamples);
        limit = std::min(maxTexture, maxBuffer);
        windowSamples = std::min({4, windowSamples, maxSamples});
        filter = shader(vertex, (std::string("#version 120\n") + sun::source + separate).c_str());
        gaussian = shader(vertex, blur);
        resolve = shader(vertex, composite);
        upscale = shader(vertex, R"(#version 120
varying vec2 uv;
uniform sampler2D image;
void main(){gl_FragColor=texture2D(image,uv);}
)");
        for (auto p : {filter, resolve}) {
            use(p);
            art::u1i(location(p, "depthMap"), 1);
        }
        art::u1i(location(resolve, "haze"), 2);
        use(0);
    }
    void clearTargets() {
        if (!w)
            return;
        release(Targets, fbo);
        glDeleteTextures(3, color);
        glDeleteTextures(1, &depth);
        if (samples)
            releaseMS(2, ms);
        w = h = samples = 0;
    }
    void texture(GLuint id, int x, int y, bool z, bool hdr = true) {
        glBindTexture(GL_TEXTURE_2D, id);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, z ? GL_NEAREST : GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, z ? GL_NEAREST : GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0,
                     z     ? GL_DEPTH24_STENCIL8
                     : hdr ? GL_RGBA16F
                           : GL_RGBA8,
                     x, y, 0, z ? GL_DEPTH_STENCIL : GL_RGBA,
                     z     ? GL_UNSIGNED_INT_24_8
                     : hdr ? GL_HALF_FLOAT
                           : GL_UNSIGNED_BYTE,
                     nullptr);
        attach(GL_FRAMEBUFFER, z ? GL_DEPTH_STENCIL_ATTACHMENT : GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, id, 0);
    }
    bool allocate(int width, int height, int aa) {
        clearTargets();
        w = width;
        h = height;
        bw = (w + 3) / 4;
        bh = (h + 3) / 4;
        gen(Targets, fbo);
        glGenTextures(3, color);
        glGenTextures(1, &depth);
        for (int i : {Frame, Glow, Scratch}) {
            bind(GL_FRAMEBUFFER, fbo[i]);
            texture(color[i], i == Frame ? w : bw, i == Frame ? h : bh, false);
            if (i == Frame)
                texture(depth, w, h, true);
            if (check(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                return false;
        }
        if (aa > 1) {
            samples = aa;
            genMS(2, ms);
            bind(GL_FRAMEBUFFER, fbo[Multi]);
            for (int i : {0, 1}) {
                bindMS(GL_RENDERBUFFER, ms[i]);
                storage(GL_RENDERBUFFER, aa, i ? GL_DEPTH24_STENCIL8 : GL_RGBA16F, w, h);
                attachMS(GL_FRAMEBUFFER, i ? GL_DEPTH_STENCIL_ATTACHMENT : GL_COLOR_ATTACHMENT0,
                         GL_RENDERBUFFER, ms[i]);
            }
            bindMS(GL_RENDERBUFFER, 0);
            if (check(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                return false;
        }
        return true;
    }
};
static Pipeline pipe;

// Unmapped windows can have no readable back buffer on GLX and WGL.
// Give fixed-size, hidden test runs their own final target, including the
// HUD. Visible windows and SDL's native offscreen driver stay on buffer 0.
static struct {
    GLuint target = 0, textures[2]{};
    GLint samples = 0;
    PFNGLDELETEFRAMEBUFFERSPROC release = nullptr;
} capture;
void prepareCapture(int w, int h) {
    const auto *version = glGetString(GL_VERSION);
    if ((!version || *version < '3') && !SDL_GL_ExtensionSupported("GL_ARB_framebuffer_object"))
        return;
    Pipeline p;
    p.gen = art::entry<decltype(p.gen)>("glGenFramebuffers");
    p.bind = art::entry<decltype(p.bind)>("glBindFramebuffer");
    p.check = art::entry<decltype(p.check)>("glCheckFramebufferStatus");
    p.attach = art::entry<decltype(p.attach)>("glFramebufferTexture2D");
    capture.release = art::entry<decltype(capture.release)>("glDeleteFramebuffers");
    glGetIntegerv(GL_SAMPLES, &capture.samples);
    p.gen(1, &capture.target);
    glGenTextures(2, capture.textures);
    p.bind(GL_FRAMEBUFFER, capture.target);
    p.texture(capture.textures[0], w, h, false, false);
    p.texture(capture.textures[1], w, h, true);
    glBindTexture(GL_TEXTURE_2D, 0);
    if (p.check(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error("Could not allocate capture target");
}
void releaseCapture() {
    if (capture.target) {
        capture.release(1, &capture.target);
        glDeleteTextures(2, capture.textures);
        capture = {};
    }
}

void shutdown() {
    pipe.clearTargets();
    for (auto program : {pipe.filter, pipe.gaussian, pipe.resolve, pipe.upscale})
        if (program)
            pipe.discard(program);
    pipe = {};
}

bool begin(const Scene &scene) {
    auto &p = pipe;
    p.active = false;
    if (scene.quality < 2 && scene.renderScale >= 100) {
        p.clearTargets();
        return false;
    }
    if (p.failed || scene.audit)
        return false;
    if (!p.resolve) {
        try {
            p.init();
            if (capture.target)
                p.windowSamples = std::min(4, capture.samples);
        } catch (const std::exception &e) {
            std::cerr << "Post-processing disabled: " << e.what() << '\n';
            shutdown();
            pipe.failed = true;
            return false;
        }
    }
    glGetIntegerv(GL_VIEWPORT, p.viewport);
    const int percent = std::clamp(scene.renderScale, 50, 100);
    int w = p.viewport[2] * percent / 100, h = p.viewport[3] * percent / 100;
    if (w < 1 || h < 1 || w > p.limit || h > p.limit)
        return false;
    // At reduced scale use a single sample, then upscale before drawing the HUD.
    int samples = percent < 100 ? 0 : w * h > 3840 * 2160 ? std::min(2, p.windowSamples) : p.windowSamples;
    if (w != p.w || h != p.h || (samples > 1 ? samples : 0) != p.samples) {
        GLint previous;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);
        bool ready = p.allocate(w, h, samples);
        glBindTexture(GL_TEXTURE_2D, previous);
        if (!ready) {
            p.bind(GL_FRAMEBUFFER, capture.target);
            shutdown();
            pipe.failed = true;
            std::cerr << "Post-processing disabled: incomplete framebuffer\n";
            return false;
        }
    }
    p.bind(GL_FRAMEBUFFER, p.fbo[p.samples ? Multi : Frame]);
    // Compatibility vertex colors normally clamp even on floating point
    // targets. Keep the full energy of the fixed-function plume meshes.
    if (p.clampColor) {
        glGetIntegerv(GL_CLAMP_VERTEX_COLOR, &p.vertexClamp);
        glGetIntegerv(GL_CLAMP_FRAGMENT_COLOR, &p.fragmentClamp);
        p.clampColor(GL_CLAMP_VERTEX_COLOR, GL_FALSE);
        p.clampColor(GL_CLAMP_FRAGMENT_COLOR, GL_FALSE);
    }
    glViewport(0, 0, p.w, p.h);
    p.active = true;
    return true;
}

void fullScreenTriangle() {
    glBegin(GL_TRIANGLES);
    glVertex2i(-1, -1);
    glVertex2i(3, -1);
    glVertex2i(-1, 3);
    glEnd();
}

void finish(const Scene &scene) {
    auto &p = pipe;
    if (!p.active)
        return;
    p.active = false;
    glViewport(p.viewport[0], p.viewport[1], p.viewport[2], p.viewport[3]);
    glPushAttrib(GL_ENABLE_BIT | GL_VIEWPORT_BIT);
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_SCISSOR_TEST);
    if (p.samples) {
        p.bind(GL_DRAW_FRAMEBUFFER, p.fbo[Frame]);
        p.blit(0, 0, p.w, p.h, 0, 0, p.w, p.h, GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT, GL_NEAREST);
    }
    GLint previous[4];
    for (int i = 0; i < 4; ++i) {
        art::active(GL_TEXTURE0 + i);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, previous + i);
    }
    art::active(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, p.depth);
    art::active(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, p.color[Frame]);
    if (scene.quality >= 2) {
        p.bind(GL_FRAMEBUFFER, p.fbo[Glow]);
        glViewport(0, 0, p.bw, p.bh);
        use(p.filter);
        sun::apply(p.filter);
        art::u2(location(p.filter, "pixel"), 1.f / p.w, 1.f / p.h);
        const auto &cam = scene.cam;
        float ct = cosf(cam.turn), st = sinf(cam.turn), pitch = cam.h / cam.scale() / p.h;
        Point right{ct, -st, 0}, up{-st * sinf(cam.tilt), -ct * sinf(cam.tilt), cosf(cam.tilt)};
        auto origin = Point{cam.x, cam.y, 0} + right * ((cam.side - cam.w) * .5f / cam.scale()) -
                      up * (.5f * cam.h / cam.scale());
        auto vec = [&](const char *name, Point v) { art::u3(location(p.filter, name), v.x, v.y, v.z); };
        vec("origin", origin);
        vec("across", right * (cam.w / cam.scale()));
        vec("up", up * (cam.h / cam.scale()));
        vec("eye", {st * cosf(cam.tilt), ct * cosf(cam.tilt), sinf(cam.tilt)});
        fullScreenTriangle();
        use(p.gaussian);
        float radius = std::clamp(p.h / 1080.f, .82f, 2.f);
        for (int i : {0, 1}) {
            p.bind(GL_FRAMEBUFFER, p.fbo[i ? Glow : Scratch]);
            glBindTexture(GL_TEXTURE_2D, p.color[i ? Scratch : Glow]);
            art::u2(location(p.gaussian, "direction"), i ? 0 : radius / p.bw, i ? radius / p.bh : 0);
            fullScreenTriangle();
        }
        p.bind(GL_FRAMEBUFFER, capture.target);
        glViewport(p.viewport[0], p.viewport[1], p.viewport[2], p.viewport[3]);
        glBindTexture(GL_TEXTURE_2D, p.color[Frame]);
        art::active(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, p.color[Glow]);
        use(p.resolve);
        art::u2(location(p.resolve, "pixel"), 1.f / p.w, 1.f / p.h);
        uniform1(location(p.resolve, "pitch"), pitch);
        uniform1(location(p.resolve, "ultra"), scene.quality >= 3);
        uniform1(location(p.resolve, "bloom"), scene.reduceFlash ? 0.f : .083f);
        fullScreenTriangle();
    } else {
        // A textured pass also works with a multisampled window framebuffer.
        p.bind(GL_FRAMEBUFFER, capture.target);
        use(p.upscale);
        fullScreenTriangle();
    }
    use(0);
    for (int i = 3; i >= 0; --i) {
        art::active(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, previous[i]);
    }
    glPopAttrib();
    if (p.clampColor) {
        p.clampColor(GL_CLAMP_VERTEX_COLOR, p.vertexClamp);
        p.clampColor(GL_CLAMP_FRAGMENT_COLOR, p.fragmentClamp);
    }
}
} // namespace post
