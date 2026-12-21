static void APIENTRY UseProgram(GLuint program) {
    require(program < state.materials.size(), "unknown pipeline");
    state.bindingsDirty |= state.program != program;
    state.program = program;
}
static void APIENTRY DeleteProgram(GLuint id) {
    state.bindingsDirty = true;
    if (id == state.program)
        state.program = 0;
    if (id && id < state.materials.size())
        state.materials[id] = Material{};
}
static GLint APIENTRY GetUniformLocation(GLuint id, const GLchar *name) {
    require(id && id < state.materials.size(), "invalid material");
    return state.materials[id].location(name);
}
static void APIENTRY Uniform1i(GLint index, GLint value) {
    if (index < 0)
        return;
    auto &m = state.materials[state.program];
    auto &s = m.slot(index);
    for (int j = 0; j < 2; ++j) {
        if (s.bindings[j] >= 0) {
            require(value >= 0 && value < units, "invalid texture index");
            auto &sampler = m.samplers[j][s.bindings[j]];
            state.bindingsDirty |= sampler != value;
            sampler = value;
        }
    }
    if (s.first)
        m.write(index, &value, sizeof(value));
}
static void APIENTRY Uniform1f(GLint index, GLfloat x) {
    state.materials[state.program].write(index, &x, sizeof(x));
}
static void APIENTRY Uniform2f(GLint index, GLfloat x, GLfloat y) {
    const float v[]{x, y};
    state.materials[state.program].write(index, v, sizeof(v));
}
static void APIENTRY Uniform3f(GLint index, GLfloat x, GLfloat y, GLfloat z) {
    const float v[]{x, y, z};
    state.materials[state.program].write(index, v, sizeof(v));
}
static void APIENTRY Uniform4f(GLint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w) {
    const float v[]{x, y, z, w};
    state.materials[state.program].write(index, v, sizeof(v));
}
static void APIENTRY Uniform4fv(GLint index, GLsizei count, const GLfloat *values) {
    state.materials[state.program].write(index, values, sizeof(Color) * count, unsigned(count));
}
static void APIENTRY UniformMatrix4fv(GLint index, GLsizei count, GLboolean transpose,
                                      const GLfloat *values) {
    require(!transpose, "unsupported transposed joint palette");
    state.materials[state.program].write(index, values, sizeof(Matrix) * count, unsigned(count));
}

// SDL3 GPU has no portable occlusion queries. During --audit-models
// measure actual pixels changed by the isolated model pass, including
// clipping and fragment rejection. Normal gameplay never reads this back.
static void APIENTRY GenQueries(GLsizei n, GLuint *ids) {
    require(n == 1, "only the model audit uses visibility queries");
    *ids = 1;
}
static void APIENTRY BeginQuery(GLenum kind, GLuint id) {
    require(kind == GL_SAMPLES_PASSED && id == 1, "unsupported visibility query");
    auto &audit = state.audit;
    audit.area = state.raster.viewport;
    audit.before.resize(size_t(audit.area.w) * audit.area.h);
    device::read(state.targets[state.drawTarget], audit.area, audit.before.data());
}
static void APIENTRY EndQuery(GLenum) {
    auto &audit = state.audit;
    audit.after.resize(audit.before.size());
    device::read(state.targets[state.drawTarget], audit.area, audit.after.data());
    audit.changed = 0;
    for (size_t i = 0; i < audit.before.size(); ++i)
        audit.changed += audit.before[i] != audit.after[i];
}
static void APIENTRY GetQueryObjectuiv(GLuint, GLenum, GLuint *count) {
    *count = state.audit.changed;
}
static void APIENTRY DeleteQueries(GLsizei, const GLuint *) {
    state.audit.changed = 0;
}

Proc getProcAddress(const char *entry) {
    std::string_view name{entry};
    if (name.size() >= 3 && name.substr(name.size() - 3) == "ARB")
        name.remove_suffix(3);
    if (name == "glEnableVertexAttribArray" || name == "glDisableVertexAttribArray")
        return reinterpret_cast<Proc>(VertexAttribArray);
#define TIDE_PROC(F)                                                                                         \
    if (name == "gl" #F)                                                                                     \
    return reinterpret_cast<Proc>(F)
    TIDE_PROC(UseProgram);
    TIDE_PROC(DeleteProgram);
    TIDE_PROC(GetUniformLocation);
    TIDE_PROC(Uniform1i);
    TIDE_PROC(Uniform1f);
    TIDE_PROC(Uniform2f);
    TIDE_PROC(Uniform3f);
    TIDE_PROC(Uniform4f);
    TIDE_PROC(Uniform4fv);
    TIDE_PROC(UniformMatrix4fv);
    TIDE_PROC(ActiveTexture);
    TIDE_PROC(GenBuffers);
    TIDE_PROC(BindBuffer);
    TIDE_PROC(BufferData);
    TIDE_PROC(VertexAttribPointer);
    TIDE_PROC(DrawArraysInstanced);
    TIDE_PROC(DrawElementsInstanced);
    TIDE_PROC(GenFramebuffers);
    TIDE_PROC(BindFramebuffer);
    TIDE_PROC(FramebufferTexture2D);
    TIDE_PROC(CheckFramebufferStatus);
    TIDE_PROC(DeleteFramebuffers);
    TIDE_PROC(GenQueries);
    TIDE_PROC(BeginQuery);
    TIDE_PROC(EndQuery);
    TIDE_PROC(GetQueryObjectuiv);
    TIDE_PROC(DeleteQueries);
#undef TIDE_PROC
    return nullptr;
}
