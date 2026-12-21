// Shared by terrain, animated geometry and particles. Keep sky and cloud
// coordinates in tiles, independent of camera scale, orbit and screen size.
namespace sky {
static const char *source = R"(
uniform vec3 skyView;    // horizontal camera direction, slant
uniform vec4 skyField;   // centre in tiles, seconds, graphics tier
float daylight(vec3 p){
    if(skyField.w<1.5) return 1.;
    vec2 q=(p.xy-vec2(.702,-.892)*p.z)*vec2(.37,.51)+skyField.z*vec2(.056,-.032);
    float sheet=sin(q.x+.52*sin(q.y))+cos(q.y-.39*cos(q.x));
    return 1.-.21*smoothstep(.18,1.67,sheet+.29*sin(2.7*q.x-2.3*q.y));
}
vec3 airlight(vec3 c,vec3 p){
    if(skyField.w<1.5)return c;
    float back=dot(skyField.xy-p.xy,skyView.xy);
    // Distant ground catches more of the low marine layer. Avoid a
    // uniform veil over foreground silhouettes and low-contrast units.
    float haze=.102*smoothstep(-2.,22.,back)*(1.-.55*smoothstep(0.,3.,p.z));
    vec3 air=mix(vec3(.60,.762,.89),vec3(1.,.873,.675),skyView.z);
    return mix(c,air,haze);
}
)";

static void apply(GLuint program, const Scene &scene, bool portrait = false) {
    use(program);
    sun::apply(program);
    radiance::apply(program);
    auto &cam = scene.cam;
    float s = sinf(cam.turn), c = cosf(cam.turn);
    float towards = std::max(0.f, (-.702f * s + .892f * c) * cosf(cam.tilt));
    art::u3(location(program, "skyView"), s, c, towards);
    // The portrait cache has no map or time of day.
    art::u4(location(program, "skyField"), cam.x, cam.y, scene.reduceMotion ? 0.f : scene.time,
            portrait ? 1.f : scene.quality);
}
} // namespace sky

// GLSL requires #version first. Compile a single copy of the light functions
// into each consumer. The model vertex shader supplies posed map coordinates.
static GLuint fieldProgram(const char *vert, std::string frag) {
    frag.insert(frag.find('\n') + 1, std::string(sun::source) + radiance::source + sky::source);
    return shader(vert, frag.c_str());
}
