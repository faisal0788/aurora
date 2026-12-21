void GenTextures(GLsizei n, GLuint *ids) {
    for (int i = 0; i < n; ++i) {
        // Text labels are evicted in batches. Reuse their metadata across
        // cache resets so memory tracks peak live labels, not match length.
        if (state.freeTextures.empty()) {
            ids[i] = Id(state.textures.size());
            state.textures.emplace_back();
        } else {
            ids[i] = state.freeTextures.back();
            state.freeTextures.pop_back();
        }
        state.textures[ids[i]].sample.texture = ids[i];
    }
}
void DeleteTextures(GLsizei n, const GLuint *ids) {
    for (int i = 0; i < n; ++i) {
        Id id = ids[i];
        if (!id || id >= state.textures.size() || !state.textures[id].sample.texture)
            continue;
        for (auto &bound : state.textureUnits)
            if (bound == id)
                bound = 0;
        for (auto &target : state.targets) {
            if (target.color == id)
                target.color = 0;
            if (target.depth == id)
                target.depth = 0;
        }
        if (state.textures[id].width)
            device::eraseTexture(id);
        state.textures[id] = Image{};
        state.freeTextures.push_back(id);
        state.bindingsDirty = true;
    }
}
static void APIENTRY ActiveTexture(GLenum unit) {
    require(unit - GL_TEXTURE0 < units, "unsupported texture slot");
    state.unit = unit - GL_TEXTURE0;
}
void BindTexture(GLenum target, GLuint id) {
    require(target == GL_TEXTURE_2D && id < state.textures.size() &&
                (!id || state.textures[id].sample.texture == id),
            "invalid texture reference");
    state.bindingsDirty |= state.textureUnits[state.unit] != id;
    state.textureUnits[state.unit] = id;
}
void TexParameteri(GLenum, GLenum key, GLint v) {
    auto &image = state.image();
    state.bindingsDirty = true;
    switch (key) {
    case GL_TEXTURE_MIN_FILTER:
        image.sample.filter = v == GL_LINEAR_MIPMAP_LINEAR ? Filter::Mip
                              : v == GL_NEAREST            ? Filter::Nearest
                                                           : Filter::Linear;
        break;
    case GL_TEXTURE_WRAP_S:
        image.sample.repeatS = v == GL_REPEAT;
        break;
    case GL_TEXTURE_WRAP_T:
        image.sample.repeatT = v == GL_REPEAT;
        break;
    case GL_GENERATE_MIPMAP:
        image.mips = v;
        break;
    case GL_TEXTURE_COMPARE_MODE:
        require(v == GL_COMPARE_R_TO_TEXTURE, "unsupported texture comparison");
        image.sample.filter = Filter::Linear;
        break;
    case GL_TEXTURE_COMPARE_FUNC:
        require(v == GL_LEQUAL, "unsupported shadow comparison");
        break;
    case GL_TEXTURE_MAG_FILTER:
        break; // Same magnification and minification in every material.
    default:
        require(false, "unsupported texture parameter");
    }
}
void TexParameterf(GLenum, GLenum key, GLfloat) {
    // Sampler bias is advisory in the authoring API. Mips are generated on
    // the GPU for both portrait cards and repeating surface textures.
    require(key == GL_TEXTURE_LOD_BIAS || key == GL_TEXTURE_MAX_ANISOTROPY_EXT, "invalid filter hint");
}

static const void *expand(const void *data, int w, int h, GLenum format) {
    if (!data || format == GL_RGBA)
        return data;
    require(format == GL_RGB, "expected RGB or RGBA upload");
    const int pitch = (3 * w + 3) & ~3;
    state.pixels.resize(size_t(w) * h * 4);
    uint8_t *dst = state.pixels.data();
    for (int y = 0; y < h; ++y) {
        const auto *src = static_cast<const uint8_t *>(data) + size_t(y) * pitch;
        for (int x = 0; x < w; ++x) {
            *dst++ = *src++;
            *dst++ = *src++;
            *dst++ = *src++;
            *dst++ = 255;
        }
    }
    return state.pixels.data();
}
void TexImage2D(GLenum, GLint level, GLint storage, GLsizei w, GLsizei h, GLint border, GLenum format,
                GLenum type, const void *data) {
    auto &image = state.image();
    require(!level && !border && w > 0 && h > 0, "invalid texture dimensions");
    Format kind = Format::RGBA;
    switch (storage) {
    case GL_RGBA16F:
        kind = Format::HDR;
        break;
    case GL_DEPTH_COMPONENT16:
    case GL_DEPTH_COMPONENT24:
        kind = Format::Depth;
        break;
    case GL_DEPTH24_STENCIL8:
        kind = Format::DepthStencil;
        break;
    case GL_RGB:
    case GL_RGBA:
    case GL_RGBA8:
        break;
    default:
        require(false, "unsupported image format");
    }
    if (data && kind != Format::Depth) {
        require(type == GL_UNSIGNED_BYTE && kind == Format::RGBA, "unsupported image data");
        data = expand(data, w, h, format);
    }
    image.width = w;
    image.height = h;
    device::texture(image.sample.texture, kind, w, h, data, image.mips);
}
void TexSubImage2D(GLenum, GLint level, GLint x, GLint y, GLsizei w, GLsizei h, GLenum format, GLenum type,
                   const void *data) {
    auto &image = state.image();
    require(!level && type == GL_UNSIGNED_BYTE && x >= 0 && y >= 0 && w > 0 && h > 0 &&
                x + w <= image.width && y + h <= image.height && data,
            "invalid texture update");
    device::update(image.sample.texture, {x, y, w, h}, expand(data, w, h, format));
}
void CopyTexImage2D(GLenum target, GLint level, GLenum storage, GLint x, GLint y, GLsizei w, GLsizei h,
                    GLint border) {
    TexImage2D(target, level, storage, w, h, border, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    device::copy(state.targets[state.readTarget], {x, y, w, h}, state.image().sample.texture);
}

static void APIENTRY GenFramebuffers(GLsizei n, GLuint *ids) {
    for (int i = 0; i < n; ++i) {
        ids[i] = Id(state.targets.size());
        state.targets.emplace_back();
    }
}
static void APIENTRY DeleteFramebuffers(GLsizei n, const GLuint *ids) {
    for (int i = 0; i < n; ++i) {
        Id id = ids[i];
        if (id == state.drawTarget)
            state.drawTarget = 0;
        if (id == state.readTarget)
            state.readTarget = 0;
        if (id && id < state.targets.size())
            state.targets[id] = {};
    }
}
static void APIENTRY BindFramebuffer(GLenum target, GLuint id) {
    require(id < state.targets.size(), "invalid render target");
    if (target == GL_FRAMEBUFFER || target == GL_DRAW_FRAMEBUFFER)
        state.drawTarget = id;
    if (target == GL_FRAMEBUFFER || target == GL_READ_FRAMEBUFFER)
        state.readTarget = id;
}
static void APIENTRY FramebufferTexture2D(GLenum, GLenum slot, GLenum, GLuint texture, GLint level) {
    require(state.drawTarget && texture < state.textures.size() && !level, "invalid render attachment");
    auto &target = state.targets[state.drawTarget];
    switch (slot) {
    case GL_COLOR_ATTACHMENT0:
        target.color = texture;
        break;
    case GL_DEPTH_ATTACHMENT:
    case GL_DEPTH_STENCIL_ATTACHMENT:
        target.depth = texture;
        break;
    default:
        require(false, "unsupported attachment point");
    }
}
static GLenum APIENTRY CheckFramebufferStatus(GLenum) {
    const auto &target = state.targets[state.drawTarget];
    const auto &color = state.textures[target.color];
    const auto &depth = state.textures[target.depth];
    if (state.drawTarget &&
        ((!color.width && !depth.width) ||
         (target.depth && target.color && (color.width != depth.width || color.height != depth.height))))
        return GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT;
    return GL_FRAMEBUFFER_COMPLETE;
}
void DrawBuffer(GLenum v) {
    require(v == GL_NONE || v == GL_COLOR_ATTACHMENT0, "unsupported draw attachment");
}
void ReadBuffer(GLenum v) {
    require(v == GL_NONE || v == GL_COLOR_ATTACHMENT0, "unsupported read attachment");
}
void ReadPixels(GLint x, GLint y, GLsizei w, GLsizei h, GLenum format, GLenum type, void *dst) {
    require(w > 0 && h > 0 && dst, "invalid screenshot area");
    auto from = state.targets[state.readTarget];
    Rect rect{x, y, w, h};
    if (format == GL_DEPTH_COMPONENT && type == GL_FLOAT) {
        device::readDepth(from, rect, static_cast<float *>(dst));
        return;
    }
    require(type == GL_UNSIGNED_BYTE && (format == GL_RGBA || format == GL_RGB), "unsupported readback");
    if (format == GL_RGBA) {
        device::read(from, rect, dst);
        return;
    }
    state.pixels.resize(size_t(w) * h * 4);
    device::read(from, rect, state.pixels.data());
    const int pitch = (3 * w + 3) & ~3;
    auto *src = state.pixels.data();
    for (int row = 0; row < h; ++row) {
        auto *out = static_cast<uint8_t *>(dst) + size_t(row) * pitch;
        for (int col = 0; col < w; ++col) {
            std::memcpy(out, src, 3);
            out += 3;
            src += 4;
        }
    }
}
