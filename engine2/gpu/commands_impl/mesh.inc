// Rigs are uploaded in their original packed 20-byte layout. A single
// integer vertex format decodes all attributes on the GPU.
static void APIENTRY GenBuffers(GLsizei count, GLuint *ids) {
    for (int i = 0; i < count; ++i)
        ids[i] = state.nextBuffer++;
}
static void APIENTRY BindBuffer(GLenum target, GLuint id) {
    require(target == GL_ARRAY_BUFFER || target == GL_ELEMENT_ARRAY_BUFFER, "invalid buffer type");
    (target == GL_ARRAY_BUFFER ? state.vertexBuffer : state.indexBuffer) = id;
}
static void APIENTRY BufferData(GLenum target, GLsizeiptr size, const void *data, GLenum) {
    const bool index = target == GL_ELEMENT_ARRAY_BUFFER;
    Id id = index ? state.indexBuffer : state.vertexBuffer;
    require(id && data && size > 0, "invalid static mesh upload");
    device::buffer(id, data, size_t(size), index);
}
static void APIENTRY VertexAttribPointer(GLuint slot, GLint size, GLenum type, GLboolean normalized,
                                         GLsizei stride, const void *offset) {
    require(size == 3 && !normalized && stride == 20 &&
                ((slot == 6 && type == GL_UNSIGNED_BYTE && uintptr_t(offset) == 9) ||
                 (slot == 7 && type == GL_SHORT && uintptr_t(offset) == 12)),
            "unknown packed rig format");
}
static void APIENTRY VertexAttribArray(GLuint index) {
    require(index == 6 || index == 7, "unknown rig attribute");
}
void NormalPointer(GLenum type, GLsizei stride, const void *offset) {
    require(type == GL_BYTE && stride == 20 && uintptr_t(offset) == 6, "invalid normal packing");
}
void VertexPointer(GLint n, GLenum type, GLsizei stride, const void *p) {
    if (state.vertexBuffer) {
        require(n == 3 && type == GL_SHORT && stride == 20 && !p, "invalid position packing");
        state.positions = nullptr;
        return;
    }
    require(type == GL_FLOAT && (n == 3 || n == 4), "invalid mesh position");
    state.positions = static_cast<const uint8_t *>(p);
    state.positionStride = stride ? stride : 4 * n;
    state.points = n;
}
void ColorPointer(GLint n, GLenum type, GLsizei stride, const void *p) {
    require(type == GL_FLOAT && n == 4, "invalid vertex color");
    state.colors = static_cast<const uint8_t *>(p);
    state.colorStride = stride ? stride : 16;
}
void EnableClientState(GLenum kind) {
    if (kind == GL_COLOR_ARRAY)
        state.colored = true;
}
void DisableClientState(GLenum kind) {
    if (kind == GL_COLOR_ARRAY)
        state.colored = false;
}
static void APIENTRY DrawElementsInstanced(GLenum mode, GLsizei count, GLenum type, const void *offset,
                                           GLsizei instances) {
    require(state.indexBuffer && state.vertexBuffer && mode == GL_TRIANGLES && type == GL_UNSIGNED_INT,
            "invalid rig draw");
    state.send(count, nullptr, state.vertexBuffer, state.indexBuffer, unsigned(uintptr_t(offset) / 4),
               instances);
}
void DrawElements(GLenum mode, GLsizei count, GLenum type, const void *offset) {
    DrawElementsInstanced(mode, count, type, offset, 1);
}

GLuint GenLists(GLsizei count) {
    require(count > 0, "invalid static mesh count");
    auto first = Id(state.lists.size());
    state.lists.resize(state.lists.size() + count);
    return first;
}
void NewList(GLuint list, GLenum mode) {
    require(list && list < state.lists.size() && !state.recording && mode == GL_COMPILE,
            "invalid static mesh recording");
    state.recording = list;
}
void EndList() {
    state.recording = 0;
}
void DeleteLists(GLuint first, GLsizei count) {
    for (int i = 0; i < count && first + i < state.lists.size(); ++i) {
        auto &list = state.lists[first + i];
        if (list.buffer)
            device::eraseBuffer(list.buffer);
        list = {};
    }
}
void CallList(GLuint id) {
    require(id && id < state.lists.size(), "unknown static mesh");
    auto &list = state.lists[id];
    if (list.count)
        state.send(list.count, nullptr, list.buffer);
}

// Pack immediate geometry directly in the pipeline vertex format. Retain
// scratch capacity across batches. The renderer copies data at submission.
static void APIENTRY DrawArraysInstanced(GLenum mode, GLint first, GLsizei count, GLsizei instances) {
    if (!count || !instances)
        return;
    require(mode == GL_TRIANGLES && first >= 0 && count > 0 && state.positions &&
                (!state.colored || state.colors),
            "invalid dynamic mesh");
    if (state.stream.size() < size_t(count))
        state.stream.resize(count);
    auto *dest = state.stream.data();
    auto *src = state.positions + first * state.positionStride;
    if (state.colored && state.points == 3 && state.positionStride == 28 && state.colorStride == 28 &&
        state.colors == state.positions + 12) {
        for (int i = 0; i < count; ++i, src += 28) {
            auto &v = dest[i];
            std::memcpy(v.p, src, 12);
            v.p[3] = 1;
            std::memcpy(v.color, src + 12, 16);
            v.uv[0] = v.uv[1] = 0;
        }
    } else {
        for (int i = 0; i < count; ++i, src += state.positionStride) {
            auto &v = dest[i];
            v.p[3] = 1;
            std::memcpy(v.p, src, 4 * state.points);
            if (state.colored)
                std::memcpy(v.color, state.colors + (first + i) * state.colorStride, 16);
            else
                std::memcpy(v.color, state.raster.color.data(), 16);
            v.uv[0] = v.uv[1] = 0;
        }
    }
    if (state.recording) {
        auto &list = state.lists[state.recording];
        require(instances == 1 && !list.buffer, "a static mesh requires one triangle batch");
        list.buffer = state.nextBuffer++;
        list.count = count;
        device::buffer(list.buffer, dest, sizeof(Vertex) * count, false);
    } else {
        state.send(count, dest, 0, 0, 0, instances);
    }
}
void DrawArrays(GLenum mode, GLint first, GLsizei count) {
    DrawArraysInstanced(mode, first, count, 1);
}
void Begin(GLenum mode) {
    require(!state.primitive && (mode == GL_QUADS || mode == GL_TRIANGLES), "invalid immediate mode");
    state.primitive = mode;
    state.immediateCount = 0;
}
void TexCoord2i(GLint u, GLint v) {
    state.u = float(u);
    state.v = float(v);
}
void Vertex2f(GLfloat x, GLfloat y) {
    require(state.primitive && state.immediateCount < 4, "invalid immediate vertex");
    auto &v = state.quad[state.immediateCount++];
    v = {{x, y, 0, 1}, {}, {state.u, state.v}};
    std::memcpy(v.color, state.raster.color.data(), 16);
}
void Vertex2i(GLint x, GLint y) {
    Vertex2f(float(x), float(y));
}
void End() {
    if (state.primitive == GL_QUADS) {
        require(state.immediateCount == 4, "incomplete quad");
        state.quad[5] = state.quad[0];
        state.quad[4] = state.quad[3];
        state.quad[3] = state.quad[2];
        state.immediateCount = 6;
    } else {
        require(state.immediateCount == 3, "incomplete triangle");
    }
    state.send(state.immediateCount, state.quad);
    state.primitive = 0;
}
