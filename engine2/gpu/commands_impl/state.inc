// Preserve matrix order, including the original camera's orthographic
// projection. The shared vertex shader handles the 0..1 clip convention.
void MatrixMode(GLenum mode) {
    require(mode == GL_PROJECTION || mode == GL_MODELVIEW, "unsupported matrix stack");
    state.raster.projection = mode == GL_PROJECTION;
}
void PushMatrix() {
    auto &stack = state.transform.stacks[state.raster.projection];
    stack.push_back(stack.back());
}
void PopMatrix() {
    auto &stack = state.transform.stacks[state.raster.projection];
    require(stack.size() > 1, "matrix stack underflow");
    stack.pop_back();
    state.transform.dirty = true;
}
void LoadIdentity() {
    state.matrix() = identity;
}
void LoadMatrixf(const GLfloat *data) {
    std::copy_n(data, 16, state.matrix().begin());
}
void MultMatrixf(const GLfloat *data) {
    Matrix m;
    std::copy_n(data, 16, m.begin());
    auto &current = state.matrix();
    current = multiply(current, m);
}
void Ortho(GLdouble l, GLdouble r, GLdouble b, GLdouble t, GLdouble n, GLdouble f) {
    require(l != r && b != t && n != f, "invalid projection");
    Matrix m = identity;
    m[0] = float(2 / (r - l));
    m[5] = float(2 / (t - b));
    m[10] = float(-2 / (f - n));
    m[12] = float(-(r + l) / (r - l));
    m[13] = float(-(t + b) / (t - b));
    m[14] = float(-(f + n) / (f - n));
    MultMatrixf(m.data());
}
void Translatef(GLfloat x, GLfloat y, GLfloat z) {
    auto &m = state.matrix();
    for (unsigned i = 0; i < 4; ++i)
        m[i + 12] += x * m[i] + y * m[i + 4] + z * m[i + 8];
}
void Scalef(GLfloat x, GLfloat y, GLfloat z) {
    auto &m = state.matrix();
    for (unsigned i = 0; i < 4; ++i) {
        m[i] *= x;
        m[i + 4] *= y;
        m[i + 8] *= z;
    }
}
void Rotatef(GLfloat degrees, GLfloat x, GLfloat y, GLfloat z) {
    float norm = std::sqrt(x * x + y * y + z * z);
    require(norm > 0, "zero rotation axis");
    x /= norm;
    y /= norm;
    z /= norm;
    const float angle = degrees * (3.14159265358979323846f / 180.f);
    const float c = std::cos(angle), s = std::sin(angle), d = 1.f - c;
    Matrix m = {x * x * d + c,
                y * x * d + z * s,
                z * x * d - y * s,
                0,
                x * y * d - z * s,
                y * y * d + c,
                z * y * d + x * s,
                0,
                x * z * d + y * s,
                y * z * d - x * s,
                z * z * d + c,
                0,
                0,
                0,
                0,
                1};
    MultMatrixf(m.data());
}
void PushAttrib(GLbitfield) {
    state.saved.push_back(state.raster);
}
void PopAttrib() {
    require(!state.saved.empty(), "raster stack underflow");
    state.raster = state.saved.back();
    state.saved.pop_back();
}
void Viewport(GLint x, GLint y, GLsizei w, GLsizei h) {
    state.raster.viewport = {x, y, w, h};
}
void Scissor(GLint x, GLint y, GLsizei w, GLsizei h) {
    state.raster.scissor = {x, y, w, h};
}
void Color4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a) {
    state.raster.color = {r, g, b, a};
}
void ClearColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a) {
    state.raster.clear = {r, g, b, a};
}
void ClearDepth(GLclampd z) {
    require(z == 1, "depth clear must be 1");
}
void Clear(GLbitfield mask) {
    device::clear(state.targets[state.drawTarget], mask & GL_COLOR_BUFFER_BIT,
                  (mask & GL_DEPTH_BUFFER_BIT) && state.raster.depthMask, mask & GL_STENCIL_BUFFER_BIT,
                  state.raster.clear.data());
}
void Finish() {
    device::finish();
}
void BlendFunc(GLenum src, GLenum dst) {
    require((src == GL_ONE || src == GL_SRC_ALPHA) && (dst == GL_ONE_MINUS_SRC_ALPHA || dst == GL_ONE),
            "unsupported blend mode");
    if (dst == GL_ONE)
        state.raster.blend = src == GL_ONE ? Blend::Add : Blend::AddAlpha;
    else
        state.raster.blend = src == GL_ONE ? Blend::Premultiplied : Blend::Alpha;
}
void DepthFunc(GLenum v) {
    require(v == GL_LESS || v == GL_LEQUAL, "unsupported depth operator");
    state.raster.depthTest = v == GL_LEQUAL ? Test::LessEqual : Test::Less;
}
void DepthMask(GLboolean b) {
    state.raster.depthMask = b;
}
void DepthRange(GLdouble n, GLdouble f) {
    require(n == 0 && f == 1, "unsupported depth range");
}
void PolygonOffset(GLfloat factor, GLfloat units) {
    state.raster.slope = factor;
    state.raster.bias = units;
}
void AlphaFunc(GLenum func, GLclampf ref) {
    require(func == GL_GREATER, "unsupported alpha test");
    state.raster.alphaRef = ref;
}
void ColorMask(GLboolean r, GLboolean g, GLboolean b, GLboolean a) {
    require(r == g && g == b && b == a, "unsupported channel mask");
    state.raster.colorMask = r;
}
// The hangar stencil counts the first hit only. This state is baked into
// the matching SDL3 pipeline. GL_ALWAYS and GL_KEEP are post-pass resets.
void StencilFunc(GLenum func, GLint ref, GLuint mask) {
    require((func == GL_EQUAL || func == GL_ALWAYS) && ref == 0 && mask == 255, "unsupported stencil test");
}
void StencilOp(GLenum fail, GLenum hidden, GLenum pass) {
    require(fail == GL_KEEP && hidden == GL_KEEP && (pass == GL_INCR || pass == GL_KEEP),
            "unsupported stencil operation");
}
void ClipPlane(GLenum plane, const GLdouble *equation) {
    // Construction and foot clipping live in the distant material.
    require((plane == GL_CLIP_PLANE0 || plane == GL_CLIP_PLANE1) && equation[plane - GL_CLIP_PLANE0] == 1,
            "unsupported model clipping");
}
static void toggle(GLenum cap, bool on) {
    switch (cap) {
    case GL_DEPTH_TEST:
        state.raster.depth = on;
        break;
    case GL_STENCIL_TEST:
        state.raster.stencil = on;
        break;
    case GL_BLEND:
        state.raster.blending = on;
        break;
    case GL_TEXTURE_2D:
        state.raster.textured = on;
        break;
    case GL_SCISSOR_TEST:
        state.raster.scissorOn = on;
        break;
    case GL_ALPHA_TEST:
        state.raster.alpha = on;
        break;
    case GL_POLYGON_OFFSET_FILL:
        state.raster.slopeBias = on;
        break;
    case GL_CULL_FACE:
        require(!on, "unexpected backface culling");
        break;
    case GL_CLIP_PLANE0:
    case GL_CLIP_PLANE1:
        break; // See ClipPlane().
    default:
        require(false, "unsupported raster state");
    }
}
void Enable(GLenum cap) {
    toggle(cap, true);
}
void Disable(GLenum cap) {
    toggle(cap, false);
}

// Query only the capabilities consumed by the common authoring path.
// There is no GL version or timestamp-query implementation on this device.
bool extensionSupported(const char *name) {
    std::string_view ext{name};
    return ext == "GL_ARB_draw_instanced" || ext == "GL_ARB_framebuffer_object" ||
           ext == "GL_ARB_texture_float";
}
const GLubyte *GetString(GLenum name) {
    if (name == GL_RENDERER)
        return reinterpret_cast<const GLubyte *>("SDL3 GPU");
    return nullptr;
}
void GetIntegerv(GLenum what, GLint *value) {
    switch (what) {
    case GL_VIEWPORT: {
        const auto &v = state.raster.viewport;
        value[0] = v.x;
        value[1] = v.y;
        value[2] = v.w;
        value[3] = v.h;
        break;
    }
    case GL_MAX_TEXTURE_SIZE:
    case GL_MAX_RENDERBUFFER_SIZE:
        *value = 8192;
        break;
    case GL_MAX_VIEWPORT_DIMS:
        value[0] = value[1] = 8192;
        break;
    case GL_MAX_TEXTURE_IMAGE_UNITS:
        *value = units;
        break;
    case GL_SAMPLES:
    case GL_MAX_SAMPLES:
        *value = 0;
        break;
    case GL_FRAMEBUFFER_BINDING:
        *value = state.drawTarget;
        break;
    case GL_READ_FRAMEBUFFER_BINDING:
        *value = state.readTarget;
        break;
    case GL_ACTIVE_TEXTURE:
        *value = GL_TEXTURE0 + state.unit;
        break;
    case GL_TEXTURE_BINDING_2D:
        *value = state.textureUnits[state.unit];
        break;
    case GL_CURRENT_PROGRAM:
        *value = state.program;
        break;
    default:
        require(false, "unsupported state query");
    }
}
void GetFloatv(GLenum name, GLfloat *value) {
    require(name == GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, "unsupported floating-point query");
    *value = 1.f;
}
GLenum GetError() {
    // Invalid commands throw at their origin. Device submission and readback
    // report errors synchronously through the native backend.
    return GL_NO_ERROR;
}
