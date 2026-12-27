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
uniform vec4 air; // marine layer, airborne dust, sun elevation tint, rain
uniform float flow;
float shafts(){
    if(sunFilter.x<1.5)return 0.;
    float z=texture2D(depthMap,uv).r;
    if(z>=.9999)return 0.;
    vec3 surface=origin+uv.x*across+uv.y*up+eye*((.5-z)*320.);
    float lengthToSky=clamp((3.6-surface.z)/max(.2,eye.z),0.,8.);
    if(lengthToSky<=0.)return 0.;
    int count=sunFilter.x>2.5?20:8;
    float stride=lengthToSky/float(count);
    // A fixed interleaved phase, resolved at quarter resolution. World
    // coordinates, not the noise offset, drive cloud breaks and low mist.
    float offset=fract(dot(floor(gl_FragCoord.xy),vec2(.754878,.56984)));
    float scatter=0., optical=0.;
    float matter=clamp(air.x+air.y,0.,1.);
    vec2 direction=sunAxis.xy*inversesqrt(max(.001,dot(sunAxis.xy,sunAxis.xy)));
    vec2 tangent=vec2(-direction.y,direction.x);
    vec2 wind=flow*vec2(.19,.12);
    // Gaps in a moving cloud layer above the battlefield carve wider
    // beams. Each projected slice is parallel to the actual shadow rays.
    for(int i=0;i<20;i++){
        if(i>=count)break;
        vec3 p=surface+eye*((float(i)+offset)*stride);
        float h=max(0.,p.z);
        float column=(1.-smoothstep(.32,3.6,h))/(1.+1.05*h);
        vec2 projected=p.xy-sunAxis.xy*p.z-wind;
        float along=dot(direction,projected), side=dot(tangent,projected);
        float openings=sin(1.84*side+.19*along)+.63*sin(4.55*side-.73*along);
        float transmission=.083+.917*smoothstep(-.19,.68,openings);
        float eddy=.76+.24*sin(dot(p.xy-1.91*wind,vec2(.91,1.78))+3.81*h);
        float density=column*mix(1.,eddy,matter);
        scatter+=sunRay(p)*transmission*density;
        optical+=density;
    }
    float angle=max(0.,dot(eye,normalize(-sunAxis)));
    float phase=.94+1.7*angle*angle;
    float scatterRate=(.049+.144*air.z+.207*matter+.026*air.w)*phase;
    // Integrate in-scattering against accumulated optical depth. Alpha
    // is the fraction of direct light mixed into the scatter color.
    float extinction=1.-exp2(-1.4427*scatterRate*optical*stride);
    return min(.38,extinction*scatter/max(.001,optical));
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
uniform vec3 shaftTint;
uniform sampler2D priorColor,priorDepth;
uniform vec4 toLastX,toLastY,toLastZ;
uniform float history;
// Integrate a shallow layer from the actual first visible surface along the
// orthographic eye ray. Roofs, hills and aircraft break through low banks.
uniform sampler2D fieldSight;
uniform vec4 front; // marine layer, sand, night, elapsed
uniform vec3 origin, across, up, eye;
float vapor(vec2 p){
    vec2 f=fract(p);
    f=f*f*(3.-2.*f);
    vec2 i=floor(p);
    vec4 x=fract((i.x+vec4(0.,1.,0.,1.))*.1031);
    vec4 y=fract((i.y+vec4(0.,0.,1.,1.))*.1030);
    vec4 a=x*(y+33.33)+y*(x+33.33);
    vec4 z=fract((x+y+2.*a)*(x+a));
    return mix(mix(z.x,z.y,f.x),mix(z.z,z.w,f.x),f.y);
}
vec3 banks(vec3 c,float z){
    vec3 p=origin+uv.x*across+uv.y*up+eye*((.5-z)*320.);
    vec2 st=p.xy/vec2(64.,44.);
    float sight=smoothstep(.44,.95,texture2D(fieldSight,st).a);
    // Thin out past the border at the same rate as the ground beneath.
    vec2 beyond=max(vec2(0.),max(-p.xy,p.xy-vec2(64.,44.)));
    sight*=1.-smoothstep(0.,7.,length(beyond));
    if(sight<.001)return c;
    float dust=front.y;
    float high=1.9+.65*dust;
    float room=clamp(high-p.z,0.,high);
    vec3 ray=eye*(room/max(.28,eye.z));
    vec2 air=vec2(.19,.12);
    vec2 q=p.xy+.19*ray.xy-air*(1.+4.2*dust)*front.w;
    vec2 r=p.xy+.64*ray.xy-air*(1.32+5.4*dust)*front.w;
    mat2 frame=mat2(.845,-.535,.535,.845);
    vec2 w=frame*q;
    float rolling=vapor(w*vec2(.19,.31));
    float curl=vapor(w*vec2(.38,1.04)+1.47*rolling);
    float shear=vapor((frame*r)*vec2(.21,.52)+.7*curl);
    float wisps=vapor((frame*r)*vec2(.94,2.81)+1.9*curl);
    float body=.57*rolling+.24*shear+.14*curl+.05*wisps;
    float bank=smoothstep(.20,.77,body);
    float depth=(.26+.74*room/high)*smoothstep(-.1,.68,room);
    float broad=(.18+.45*bank)*depth;
    float ribbon=pow(max(0.,.48*curl+.52*wisps),3.)*(1.-smoothstep(0.,.69,p.z));
    float thickness=min(.68,(front.x+dust)*broad+dust*ribbon*.26);
    vec3 tint=mix(vec3(.68,.798,.846),vec3(.941,.624,.286),min(1.,1.37*dust));
    tint*=.83+.22*shear+.085*wisps;
    tint*=mix(vec3(1.),vec3(.237,.315,.452),front.z);
    float peak=max(c.r,max(c.g,c.b));
    return mix(c,tint,thickness*sight*(1.-.66*smoothstep(.7,1.26,peak)));
}

vec3 stabilize(vec3 current,float z){
    // Reproject the world point with the previous orthographic camera,
    // including the interface offset. A depth test rejects disocclusion.
    if(history<.01)return current;
    vec4 coord=vec4(uv,(.5-z)*320.,1.);
    vec2 last=vec2(dot(toLastX,coord),dot(toLastY,coord));
    if(max(abs(last.x-.5),abs(last.y-.5))>.499)return current;
    float delta=abs(dot(toLastZ,coord)-(.5-texture2D(priorDepth,last).r)*320.);
    float tolerance=clamp(2.8*pitch,.012,.085);
    if(delta>tolerance)return current;
    vec3 past=texture2D(priorColor,last).rgb;
    vec3 error=abs(past-current);
    float contrast=max(error.r,max(error.g,error.b));
    float confidence=1.-smoothstep(.052,.205,contrast);
    // Reject sudden lighting changes, moving silhouettes, fog reveals and
    // muzzle flashes. History is the raw previous MSAA resolve, never an
    // accumulated trail. The HUD is composited after this pass.
    float weight=history*confidence*(1.-smoothstep(.35,1.,delta/tolerance));
    return mix(current,past,weight);
}
// The clarity pass must also run on first frames, camera cuts and audit
// captures. Filter along a slanted edge; never blur across that edge.
// The central range bound prevents light outlines against dark silhouettes.
vec3 resolveDetail(vec3 c){
    float small=smoothstep(.013,.041,pitch);
    if(ultra<.5 && small<=.0)return c;
    vec2 x=vec2(pixel.x,0.), y=vec2(0.,pixel.y);
    if(ultra<.5){
        // The MSAA-resolved 4K image needs only mild texture recovery.
        // Group four diagonal neighbors into two hardware-filtered taps.
        vec2 halfStep=.5*(x+y);
        vec3 around=.5*(texture2D(image,uv+halfStep).rgb+texture2D(image,uv-halfStep).rgb);
        vec3 delta=c-around;
        vec3 limit=max(vec3(0.),vec3(.119)-abs(delta));
        delta=clamp(delta,-limit,limit);
        return max(vec3(0.),c+delta*(.08+.31*small));
    }
    vec3 a=texture2D(image,uv+x).rgb;
    vec3 b=texture2D(image,uv-x).rgb;
    vec3 d=texture2D(image,uv+y).rgb;
    vec3 e=texture2D(image,uv-y).rgb;
    vec3 low=min(c,min(min(a,b),min(d,e)));
    vec3 high=max(c,max(max(a,b),max(d,e)));
    vec3 weights=vec3(.244,.674,.082);
    float range=dot(high-low,weights);
    vec3 residual=c-.25*(a+b+d+e);
    float sharpen=(.24+.26*small)*(1.-smoothstep(.17,.51,range));
    vec3 sharpened=c+sharpen*clamp(residual,vec3(-.105),vec3(.105));
    if(range>.15){
        vec2 gradient=vec2(dot(d-e,weights),dot(b-a,weights));
        float extent=max(abs(gradient.x),abs(gradient.y));
        float slope=min(abs(gradient.x),abs(gradient.y))/max(.001,extent);
        float edge=smoothstep(.16,.51,extent)*smoothstep(.12,.65,slope);
        if(edge>.01){
            vec2 offset=pixel*gradient*(.89/max(.01,extent));
            vec3 line=.5*(texture2D(image,uv+offset).rgb+texture2D(image,uv-offset).rgb);
            sharpened=mix(sharpened,line,edge*(.46-.19*small));
        }
    }
    return clamp(sharpened,low,high);
}
// Evaluate both sides of a horizon so a planar slope cancels. Limit
// the physical reach of each shell independently: a tall aircraft cannot
// darken the ground simply by crossing it on screen.
float pairAO(float z,vec2 delta,float inverseReach){
    vec2 d=sign(delta)*floor(abs(delta)+.5);
    vec2 tap=d*pixel;
    vec2 dz=320.*(z-vec2(texture2D(depthMap,uv+tap).r,texture2D(depthMap,uv-tap).r));
    vec2 d2=dot(d,d)*pitch*pitch+dz*dz;
    vec2 rise=dz*inversesqrt(max(d2,vec2(.000001)))*max(vec2(0.),1.-d2*inverseReach);
    return max(0.,rise.x+rise.y-.07);
}
float contact(float z){
    float radius=clamp(.193/pitch,3.5,mix(18.,28.,ultra));
    float mid=pairAO(z,vec2(.39,.14)*radius,3.4)+pairAO(z,vec2(-.14,.39)*radius,3.4);
    float wide=pairAO(z,vec2(.42,.80)*radius,1.65)+pairAO(z,vec2(.80,-.42)*radius,1.65);
    if(ultra>.5){
        float tight=max(1.,.137*radius);
        float seam=pairAO(z,vec2(tight,0.),17.)+pairAO(z,vec2(0.,tight),17.);
        seam+=pairAO(z,vec2(tight,tight),17.)+pairAO(z,vec2(-tight,tight),17.);
        mid+=pairAO(z,vec2(.44,-.23)*radius,3.4)+pairAO(z,vec2(.23,.44)*radius,3.4);
        wide+=pairAO(z,vec2(.16,1.23)*radius,1.41)+pairAO(z,vec2(-1.23,.16)*radius,1.41);
        return min(.54,.061*seam+.069*mid+.065*wide);
    }
    return min(.47,.156*mid+.154*wide);
}
void main(){
    vec3 c=max(vec3(0.),texture2D(image,uv).rgb);
    float z=texture2D(depthMap,uv).r;
    float peak=max(max(c.r,c.g),c.b);
    // Prevent light or depth detail from appearing in unexplored fog.
    float visible=smoothstep(.08,.20,peak);
    if(z<.9999&&visible>0.){
        c=resolveDetail(stabilize(c,z));
        float occlusion=contact(z)*(1.-smoothstep(.65,1.16,peak));
        vec4 light=texture2D(haze,uv);
        // Short-range diffuse occlusion and a cool sky fill in recesses.
        c*=1.-vec3(1.04,1.,.89)*visible*occlusion;
        c=mix(c,shaftTint,visible*light.a*(1.-.67*smoothstep(.63,1.02,peak)));
        c=sqrt(c*c+bloom*visible*light.rgb);
        // A shallow film curve deepens black metal and opens sunlit faces.
        // Preserve black fog, white peaks and the hue of team markings.
        float luma=dot(c,vec3(.244,.674,.082));
        float mids=smoothstep(.13,.65,luma);
        vec3 stock=mix(vec3(.850,.905,1.02),vec3(1.075,1.050,1.005),mids);
        vec3 graded=max(vec3(0.),mix(vec3(luma),c,1.058)*stock);
        c=mix(c,graded,visible*(1.-smoothstep(.89,1.48,luma)));
    }
    if(z<.9999 && front.x+front.y>.001)
        c=banks(c,z);
    // Soft highlight shoulder. Retain the exact base curve below the knee.
    vec3 over=max(c-.89,vec3(0.));
    gl_FragColor=vec4(min(c,.89)+.11*over/(.11+over),1.);
}
)";

enum { Frame, Glow, Scratch, Prior, Scaled, Multi, Targets };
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
    GLuint fbo[Targets]{}, color[5]{}, depth = 0, lastDepth = 0, ms[2]{};
    Camera lastCamera;
    int lastTick = 0, lastSide = 0, lastQuality = -1;
    bool historyValid = false, revealed = false;
    GLint viewport[4]{};
    int w = 0, h = 0, bw = 0, bh = 0, samples = 0, limit = 0, windowSamples = 0;
    bool active = false, failed = false, scaled = false;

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
#ifndef TIDE_NATIVE
        // The SDL3 path resolves edges in the shared post pass. There are
        // no separately allocated multi-sample renderbuffers to blit.
        POST_LOAD(genMS, glGenRenderbuffers);
        POST_LOAD(bindMS, glBindRenderbuffer);
        POST_LOAD(storage, glRenderbufferStorageMultisample);
        POST_LOAD(attachMS, glFramebufferRenderbuffer);
        POST_LOAD(releaseMS, glDeleteRenderbuffers);
        POST_LOAD(blit, glBlitFramebuffer);
#endif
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
uniform vec2 sourceSize;
void main(){
    // Gently tighten the bilinear footprint along each axis. Unlike an
    // unsharp mask this single fetch cannot overshoot a dark silhouette.
    vec2 q=uv*sourceSize-.5;
    vec2 f=fract(q);
    vec2 at=(floor(q)+.5+mix(f,f*f*(3.-2.*f),.40))/sourceSize;
    gl_FragColor=texture2D(image,at);
}
)");
        for (auto p : {filter, resolve}) {
            use(p);
            art::u1i(location(p, "depthMap"), 1);
        }
        art::u1i(location(resolve, "haze"), 2);
        art::u1i(location(resolve, "priorColor"), 3);
        art::u1i(location(resolve, "priorDepth"), 4);
        art::u1i(location(resolve, "fieldSight"), 5);
        use(0);
    }
    void clearTargets() {
        if (!w)
            return;
        release(Targets, fbo);
        historyValid = false;
        glDeleteTextures(5, color);
        glDeleteTextures(1, &lastDepth);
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
        glGenTextures(5, color);
        glGenTextures(1, &lastDepth);
        glGenTextures(1, &depth);
        for (int i : {Frame, Glow, Scratch, Prior}) {
            bind(GL_FRAMEBUFFER, fbo[i]);
            bool full = i == Frame || i == Prior;
            texture(color[i], full ? w : bw, full ? h : bh, false);
            if (full)
                texture(i == Frame ? depth : lastDepth, w, h, true);
            if (check(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                return false;
        }
        if (w < viewport[2] || h < viewport[3]) {
            bind(GL_FRAMEBUFFER, fbo[Scaled]);
            texture(color[Scaled], w, h, false, false);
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
#ifndef TIDE_NATIVE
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
#endif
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
    // Zero is the opt-in performance preset. Keep UI, portraits and maps at
    // display density. Never upscale a window already smaller than the cap.
    const int percent = std::clamp(scene.renderScale, 50, 100);
    int h = scene.renderScale ? p.viewport[3] * percent / 100 : std::min(p.viewport[3], 1080);
    int w = scene.renderScale ? p.viewport[2] * percent / 100
                              : p.viewport[2] * h / std::max(1, p.viewport[3]);
    if (w < 1 || h < 1 || w > p.limit || h > p.limit)
        return false;
    // At reduced scale use a single sample, then upscale before drawing the HUD.
    int samples = percent < 100 ? 0 : w * h > 3840 * 2160 ? std::min(2, p.windowSamples) : p.windowSamples;
    bool scaled = w < p.viewport[2] || h < p.viewport[3];
    if (w != p.w || h != p.h || scaled != p.scaled || (samples > 1 ? samples : 0) != p.samples) {
        p.scaled = scaled;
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

static void invalidate() {
    pipe.historyValid = false;
}

// Express both camera bases in tile units. Project the current frame's
// reconstructed world position directly into the previous image and depth.
static void temporal(const Scene &scene, Point origin, Point across, Point up, Point eye) {
    auto &p = pipe;
    const Camera &old = p.lastCamera;
    int dt = scene.tick - p.lastTick;
    bool continuous =
        p.historyValid && !scene.editing && !scene.exhibit && !scene.audit &&
        p.lastQuality == scene.quality && p.revealed == scene.reveal && p.lastSide == scene.me && dt >= 0 &&
        dt <= 3 && std::abs(scene.cam.turn - old.turn) < .16f && std::abs(scene.cam.tilt - old.tilt) < .12f &&
        std::abs(scene.cam.zoom / old.zoom - 1.f) < .20f &&
        std::abs(scene.cam.x - old.x) + std::abs(scene.cam.y - old.y) < 3.f;
    uniform1(location(p.resolve, "history"), continuous ? (scene.strategic() ? .24f : .34f) : 0.f);
    if (continuous) {
        float s = sinf(old.turn), c = cosf(old.turn);
        float u = sinf(old.tilt), v = cosf(old.tilt);
        auto row = [&](const char *name, Point axis, float bias) {
            auto dot = [&](Point a) { return a.x * axis.x + a.y * axis.y + a.z * axis.z; };
            art::u4(location(p.resolve, name), dot(across), dot(up), dot(eye),
                    bias + dot(origin - Point{old.x, old.y, 0}));
        };
        row("toLastX", Point{c, -s, 0} * (old.scale() / old.w), .5f * (1.f - old.side / old.w));
        row("toLastY", Point{-s * u, -c * u, v} * (old.scale() / old.h), .5f);
        row("toLastZ", {s * v, c * v, u}, 0);
    }
    p.historyValid = !scene.editing && !scene.exhibit && !scene.audit;
    p.lastCamera = scene.cam;
    p.lastTick = scene.tick;
    p.revealed = scene.reveal;
    p.lastQuality = scene.quality;
    p.lastSide = scene.me;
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
    GLint previous[5];
    for (int i = 0; i < 5; ++i) {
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
        Point across = right * (cam.w / cam.scale()), vertical = up * (cam.h / cam.scale());
        Point eye{st * cosf(cam.tilt), ct * cosf(cam.tilt), sinf(cam.tilt)};
        auto project = [&](GLuint program) {
            auto vec = [&](const char *name, Point v) { art::u3(location(program, name), v.x, v.y, v.z); };
            vec("origin", origin);
            vec("across", across);
            vec("up", vertical);
            vec("eye", eye);
        };
        const auto a = scene.exhibit || scene.editing ? Climate{} : scene.climate;
        const float amber = sun::dawn + sun::dusk;
        art::u4(location(p.filter, "air"), a.fog, a.dust, amber, a.rain);
        uniform1(location(p.filter, "flow"), scene.reduceMotion ? 0.f : scene.time);
        project(p.filter);
        fullScreenTriangle();
        use(p.gaussian);
        float radius = std::clamp(p.h / 1080.f, .82f, 2.f);
        for (int i : {0, 1}) {
            p.bind(GL_FRAMEBUFFER, p.fbo[i ? Glow : Scratch]);
            glBindTexture(GL_TEXTURE_2D, p.color[i ? Scratch : Glow]);
            art::u2(location(p.gaussian, "direction"), i ? 0 : radius / p.bw, i ? radius / p.bh : 0);
            fullScreenTriangle();
        }
        // Perform AO, history, fog and tone mapping once per source pixel
        // rather than at presentation resolution when upscaling a battlefield.
        if (p.scaled) {
            p.bind(GL_FRAMEBUFFER, p.fbo[Scaled]);
            glViewport(0, 0, p.w, p.h);
        } else {
            p.bind(GL_FRAMEBUFFER, capture.target);
            glViewport(p.viewport[0], p.viewport[1], p.viewport[2], p.viewport[3]);
        }
        glBindTexture(GL_TEXTURE_2D, p.color[Frame]);
        art::active(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, p.color[Glow]);
        art::active(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D, p.color[Prior]);
        art::active(GL_TEXTURE4);
        glBindTexture(GL_TEXTURE_2D, p.lastDepth);
        use(p.resolve);
        const float moon = a.night * (1.f - .73f * amber);
        art::u3(location(p.resolve, "shaftTint"),
                1.023f + .22f * amber + .21f * a.dust - .28f * a.rain - .88f * moon,
                .974f - .16f * amber - .083f * a.dust - .14f * a.rain - .64f * moon,
                .89f - .42f * amber - .42f * a.dust + .046f * a.rain - .30f * moon);
        const bool banks = a.enabled && !scene.exhibit && !scene.editing && (a.fog + a.dust) > .001f;
        GLint priorSight = 0;
        art::u4(location(p.resolve, "front"), banks ? a.fog : 0, banks ? a.dust : 0, a.night,
                scene.reduceMotion ? 0.f : a.seconds);
        if (banks) {
            art::active(GL_TEXTURE5);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &priorSight);
            glBindTexture(GL_TEXTURE_2D, scene.mask);
            project(p.resolve);
        }
        temporal(scene, origin, across, vertical, eye);
        art::u2(location(p.resolve, "pixel"), 1.f / p.w, 1.f / p.h);
        uniform1(location(p.resolve, "pitch"), pitch);
        uniform1(location(p.resolve, "ultra"), scene.quality >= 3);
        uniform1(location(p.resolve, "bloom"), scene.reduceFlash ? 0.f : .083f);
        fullScreenTriangle();
        if (banks)
            glBindTexture(GL_TEXTURE_2D, priorSight);
        std::swap(p.fbo[Frame], p.fbo[Prior]);
        std::swap(p.color[Frame], p.color[Prior]);
        std::swap(p.depth, p.lastDepth);
    } else {
        invalidate();
    }
    if (p.scaled || scene.quality < 2) {
        p.bind(GL_FRAMEBUFFER, capture.target);
        glViewport(p.viewport[0], p.viewport[1], p.viewport[2], p.viewport[3]);
        art::active(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, p.color[scene.quality >= 2 ? Scaled : Frame]);
        use(p.upscale);
        art::u2(location(p.upscale, "sourceSize"), p.w, p.h);
        fullScreenTriangle();
    }
    use(0);
    for (int i = 4; i >= 0; --i) {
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
