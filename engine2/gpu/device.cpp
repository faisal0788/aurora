// Tideline's render device. All raster work, including the UI and post passes,
// goes through SDL_GPU. The window and logical device belong to the host.
#include "device.hpp"
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_error.h>
#include <algorithm>
#include <array>
#include <cstring>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

namespace tide::gpu::device {
namespace {
using Pixel = SDL_GPUTextureFormat;
constexpr Pixel rgba8 = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
constexpr Pixel rgba16 = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;
constexpr Pixel d32 = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
constexpr Pixel r32 = SDL_GPU_TEXTUREFORMAT_R32_FLOAT;
constexpr Pixel none = SDL_GPU_TEXTUREFORMAT_INVALID;
constexpr Id probeColor = std::numeric_limits<Id>::max();
constexpr Id probeDepth = probeColor - 1;
// Depth-only variants emitted by native_shaders.py for Metal compatibility.
constexpr uint64_t shadowCasterKey = 5, shadowMaskKey = 6;
constexpr unsigned vertexPage = 2 * 1024 * 1024;
static_assert(sizeof(Vertex) == 40);

template <class T> T require(T object, const char *name) {
    if (!object)
        throw std::runtime_error(std::string("SDL GPU ") + name + ": " + SDL_GetError());
    return object;
}
Uint32 bytes(size_t size) {
    if (!size || size > std::numeric_limits<Uint32>::max())
        throw std::runtime_error("Invalid GPU allocation size");
    return static_cast<Uint32>(size);
}
bool same(Rect a, Rect b) {
    return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h;
}
bool fits(Rect a, int w, int h) {
    return a.x >= 0 && a.y >= 0 && a.w > 0 && a.h > 0 && a.x <= w - a.w && a.y <= h - a.h;
}
struct Image {
    SDL_GPUTexture *texture{};
    Pixel format{};
    int w{}, h{};
    bool mip{};
    Uint64 recorded{};
};
struct Attachments {
    Image *color{}, *depth{};
    int width() const { return (color ? color : depth)->w; }
    int height() const { return (color ? color : depth)->h; }
};
struct Module {
    SDL_GPUShader *vs{}, *fs{};
};
struct State {
    const Program *program = nullptr;
    Pixel color{}, depth{};
    Test test{};
    Blend blend{};
    bool depthWrite{}, colorWrite{}, stencil{};
    float bias{}, slope{};
    auto fields() const {
        return std::tie(program, color, depth, test, blend, depthWrite, colorWrite, stencil, bias, slope);
    }
    bool operator<(const State &s) const { return fields() < s.fields(); }
};
struct Staging {
    SDL_GPUTransferBuffer *transfer{};
    unsigned capacity{};
};
struct Page : Staging {
    SDL_GPUBuffer *gpu{};
    Uint8 *mapped{};
    unsigned used{};
};
struct Bindings {
    SDL_GPUTextureSamplerBinding images[16]{};
    unsigned count{};
};
struct Pass {
    SDL_GPURenderPass *pass{};
    SDL_GPUGraphicsPipeline *pipeline{};
    SDL_GPUBuffer *vertices{}, *indices{};
    State state{};
    Rect viewport{}, scissor{};
    Bindings vert{}, frag{};
    Attachments outputs{};
};
struct Context {
    SDL_GPUDevice *gpu{};
    SDL_Window *window{};
    const Program *shadowCaster{}, *shadowMask{};
    Pixel depthStencil{};
    SDL_GPUCommandBuffer *commands{}, *uploads{};
    Pass current{};
    Uint64 serial = 1;
    Image back{}, depth{}, white{}, lit{};
    unsigned settle = 0;
    std::unordered_map<Id, Image> images;
    std::unordered_map<Id, SDL_GPUBuffer *> buffers;
    std::unordered_map<const Program *, Module> modules;
    std::map<State, SDL_GPUGraphicsPipeline *> pipelines;
    std::array<SDL_GPUSampler *, 32> samplers{};
    std::vector<Page> vertices;
    size_t tail{};
    std::array<Staging, 21> textureUploads{};
    Staging readback{};
};
Context ctx;

void closePass() {
    if (ctx.current.pass) {
        SDL_EndGPURenderPass(ctx.current.pass);
        ctx.current = {};
    }
}
SDL_GPUCommandBuffer *acquire(SDL_GPUCommandBuffer *&cmd) {
    if (!cmd)
        cmd = require(SDL_AcquireGPUCommandBuffer(ctx.gpu), "command buffer");
    return cmd;
}
SDL_GPUCommandBuffer *record() {
    return acquire(ctx.commands);
}
SDL_GPUCommandBuffer *prepare() {
    return acquire(ctx.uploads);
}
void release(Image &img) {
    if (img.texture) {
        if (ctx.current.outputs.color == &img || ctx.current.outputs.depth == &img)
            closePass();
        SDL_ReleaseGPUTexture(ctx.gpu, img.texture);
        ctx.settle = 12;
        img = {};
    }
}
void release(Staging &stage) {
    if (stage.transfer)
        SDL_ReleaseGPUTransferBuffer(ctx.gpu, stage.transfer);
    stage = {};
}
void ensure(Staging &stage, unsigned size, SDL_GPUTransferBufferUsage usage) {
    if (size <= stage.capacity)
        return;
    SDL_GPUTransferBufferCreateInfo info{};
    info.usage = usage;
    info.size = std::max(4096u, size);
    auto *buffer = require(SDL_CreateGPUTransferBuffer(ctx.gpu, &info), "staging buffer");
    release(stage);
    stage = {buffer, info.size};
}
SDL_GPUBuffer *createBuffer(unsigned size, bool index) {
    SDL_GPUBufferCreateInfo info{};
    info.usage = index ? SDL_GPU_BUFFERUSAGE_INDEX : SDL_GPU_BUFFERUSAGE_VERTEX;
    info.size = size;
    return require(SDL_CreateGPUBuffer(ctx.gpu, &info), index ? "index buffer" : "vertex buffer");
}
Image allocate(Pixel fmt, int w, int h, bool mip = false) {
    if (w <= 0 || h <= 0)
        throw std::runtime_error("Empty GPU texture");
    SDL_GPUTextureCreateInfo info{};
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.format = fmt;
    info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER |
                 (fmt == d32 || fmt == ctx.depthStencil ? SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET
                                                        : SDL_GPU_TEXTUREUSAGE_COLOR_TARGET);
    info.width = w;
    info.height = h;
    info.layer_count_or_depth = info.num_levels = 1;
    if (mip)
        for (int i = std::max(w, h); i > 1; i >>= 1)
            ++info.num_levels;
    auto *texture = require(SDL_CreateGPUTexture(ctx.gpu, &info), "render texture");
    return {texture, fmt, w, h, info.num_levels > 1, 0};
}
Attachments resolve(Target target) {
    if (!target.color && !target.depth)
        return {&ctx.back, &ctx.depth};
    return {target.color ? &ctx.images.at(target.color) : nullptr,
            target.depth ? &ctx.images.at(target.depth) : nullptr};
}
void renderTo(Attachments target, bool color = false, bool depth = false, bool stencil = false,
              const float *rgba = nullptr) {
    auto &p = ctx.current;
    if (p.pass && !color && !depth && !stencil && p.outputs.color == target.color &&
        p.outputs.depth == target.depth)
        return;
    closePass();
    SDL_GPUColorTargetInfo ci{};
    SDL_GPUDepthStencilTargetInfo zi{};
    if (target.color) {
        target.color->recorded = ctx.serial;
        ci.texture = target.color->texture;
        if (color && rgba)
            ci.clear_color = {rgba[0], rgba[1], rgba[2], rgba[3]};
        ci.load_op = color ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD;
        ci.store_op = SDL_GPU_STOREOP_STORE;
    }
    if (target.depth) {
        target.depth->recorded = ctx.serial;
        zi.texture = target.depth->texture;
        zi.clear_depth = 1;
        zi.load_op = depth ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD;
        zi.store_op = SDL_GPU_STOREOP_STORE;
        if (target.depth->format == ctx.depthStencil) {
            zi.stencil_load_op = stencil ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD;
            zi.stencil_store_op = SDL_GPU_STOREOP_STORE;
        } else {
            zi.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
            zi.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
        }
    }
    p.outputs = target;
    p.pass = require(SDL_BeginGPURenderPass(record(), target.color ? &ci : nullptr, target.color ? 1 : 0,
                                            target.depth ? &zi : nullptr),
                     "render pass");
    p.viewport = p.scissor = {0, 0, target.width(), target.height()};
}
SDL_GPUShader *makeShader(const Stage &stage, bool vertex) {
    SDL_GPUShaderCreateInfo info{};
    info.code = stage.code;
    info.code_size = stage.length;
    info.entrypoint = stage.entry;
#ifdef __APPLE__
    info.format = SDL_GPU_SHADERFORMAT_MSL;
#elif defined(_WIN32)
    info.format = SDL_GPU_SHADERFORMAT_DXIL;
#else
    info.format = SDL_GPU_SHADERFORMAT_SPIRV;
#endif
    info.stage = vertex ? SDL_GPU_SHADERSTAGE_VERTEX : SDL_GPU_SHADERSTAGE_FRAGMENT;
    info.num_uniform_buffers = stage.uniformBytes ? 1 : 0;
    info.num_samplers = stage.samplerCount;
    return require(SDL_CreateGPUShader(ctx.gpu, &info), vertex ? "vertex shader" : "fragment shader");
}
SDL_GPUColorTargetBlendState blending(Blend mode, bool write) {
    SDL_GPUColorTargetBlendState blend{};
    blend.enable_color_write_mask = !write;
    blend.color_write_mask = 0;
    blend.enable_blend = mode != Blend::Opaque;
    const bool sourceAlpha = mode == Blend::Alpha || mode == Blend::AddAlpha;
    const bool add = mode == Blend::Add || mode == Blend::AddAlpha;
    blend.src_color_blendfactor = blend.src_alpha_blendfactor =
        sourceAlpha ? SDL_GPU_BLENDFACTOR_SRC_ALPHA : SDL_GPU_BLENDFACTOR_ONE;
    blend.dst_color_blendfactor = blend.dst_alpha_blendfactor =
        add ? SDL_GPU_BLENDFACTOR_ONE : SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    blend.color_blend_op = blend.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
    return blend;
}
SDL_GPUGraphicsPipeline *createPipeline(const State &state) {
    const auto &program = *state.program;
    auto &module = ctx.modules[&program];
    if (program.vert.samplerCount > 16 || program.frag.samplerCount > 16)
        throw std::runtime_error("Too many material samplers");
    if (!module.vs)
        module.vs = makeShader(program.vert, true);
    if (!module.fs)
        module.fs = makeShader(program.frag, false);
    SDL_GPUGraphicsPipelineCreateInfo desc{};
    desc.vertex_shader = module.vs;
    desc.fragment_shader = module.fs;
    desc.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    const bool art = program.layout == Layout::Art;
    const SDL_GPUVertexBufferDescription stream{0, art ? 20u : Uint32(sizeof(Vertex)),
                                                SDL_GPU_VERTEXINPUTRATE_VERTEX, 0};
    const SDL_GPUVertexAttribute packed[] = {{0, 0, SDL_GPU_VERTEXELEMENTFORMAT_UINT4, 0},
                                             {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_UINT, 16}};
    const SDL_GPUVertexAttribute mesh[] = {{0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, 0},
                                           {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, 16},
                                           {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, 32}};
    desc.vertex_input_state = {&stream, 1, art ? packed : mesh, art ? 2u : 3u};
    auto &raster = desc.rasterizer_state;
    raster.enable_depth_clip = true;
    raster.enable_depth_bias = state.slope != 0 || state.bias != 0;
    raster.depth_bias_constant_factor = state.bias;
    raster.depth_bias_slope_factor = state.slope;
    SDL_GPUColorTargetDescription color{};
    auto &target = desc.target_info;
    if (state.color != none) {
        color.format = state.color;
        color.blend_state = blending(state.blend, state.colorWrite);
        target.num_color_targets = 1;
        target.color_target_descriptions = &color;
    }
    if (state.depth != none) {
        target.has_depth_stencil_target = true;
        target.depth_stencil_format = state.depth;
        auto &z = desc.depth_stencil_state;
        constexpr SDL_GPUCompareOp tests[] = {SDL_GPU_COMPAREOP_ALWAYS, SDL_GPU_COMPAREOP_LESS,
                                              SDL_GPU_COMPAREOP_LESS_OR_EQUAL, SDL_GPU_COMPAREOP_EQUAL,
                                              SDL_GPU_COMPAREOP_ALWAYS};
        z.enable_depth_test = state.test != Test::Off;
        z.enable_depth_write = z.enable_depth_test && state.depthWrite;
        z.compare_op = tests[unsigned(state.test)];
        z.enable_stencil_test = state.stencil && state.depth == ctx.depthStencil;
        z.compare_mask = z.write_mask = 0xff;
        z.front_stencil_state =
            z.back_stencil_state = {SDL_GPU_STENCILOP_KEEP, SDL_GPU_STENCILOP_INCREMENT_AND_CLAMP,
                                    SDL_GPU_STENCILOP_KEEP, SDL_GPU_COMPAREOP_EQUAL};
    }
    auto *pipe = SDL_CreateGPUGraphicsPipeline(ctx.gpu, &desc);
    if (!pipe)
        throw std::runtime_error(std::string("Pipeline ") + program.name + ": " + SDL_GetError());
    return pipe;
}
void pipeline(const Draw &d) {
    auto &p = ctx.current;
    // Metal requires a fragment function with no color output for the
    // depth-only shadow atlas. Both variants share the originating ABI.
    const Program *program = d.program;
    if (!p.outputs.color) {
        program = program->key == alphaKey ? ctx.shadowMask : ctx.shadowCaster;
        if (!program || program->layout != d.program->layout)
            throw std::runtime_error("Missing depth-only shadow shader");
    }
    State state{program,
                p.outputs.color ? p.outputs.color->format : none,
                p.outputs.depth ? p.outputs.depth->format : none,
                d.depth,
                d.blend,
                d.depthWrite,
                d.colorWrite,
                d.stencil,
                d.bias,
                d.slope};
    if (p.pipeline && p.state.fields() == state.fields())
        return;
    auto &pipe = ctx.pipelines[state];
    if (!pipe)
        pipe = createPipeline(state);
    SDL_BindGPUGraphicsPipeline(p.pass, pipe);
    p.pipeline = pipe;
    p.state = state;
    p.vertices = p.indices = nullptr;
    p.vert.count = p.frag.count = 0;
    if (state.stencil)
        SDL_SetGPUStencilReference(p.pass, 0);
}
SDL_GPUSampler *sampler(Sample s, bool compare) {
    const bool mip = s.filter == Filter::Mip;
    const unsigned key = unsigned(s.filter) | (unsigned(s.repeatS) << 2) | (unsigned(s.repeatT) << 3) |
                         (unsigned(compare) << 4);
    auto &result = ctx.samplers[key];
    if (result)
        return result;
    SDL_GPUSamplerCreateInfo spec{};
    spec.min_filter = spec.mag_filter =
        s.filter == Filter::Nearest ? SDL_GPU_FILTER_NEAREST : SDL_GPU_FILTER_LINEAR;
    spec.mipmap_mode = mip ? SDL_GPU_SAMPLERMIPMAPMODE_LINEAR : SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
    spec.address_mode_u =
        s.repeatS ? SDL_GPU_SAMPLERADDRESSMODE_REPEAT : SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    spec.address_mode_v =
        s.repeatT ? SDL_GPU_SAMPLERADDRESSMODE_REPEAT : SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    spec.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    spec.max_lod = mip ? 32.f : 0.f;
    spec.enable_anisotropy = mip;
    spec.max_anisotropy = mip ? 4.f : 1.f;
    spec.enable_compare = compare;
    spec.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
    result = require(SDL_CreateGPUSampler(ctx.gpu, &spec), "sampler");
    return result;
}
void stage(const Stage &module, const Data &data, bool vertex) {
    auto &p = ctx.current;
    if (module.uniformBytes) {
        if (!data.uniforms)
            throw std::runtime_error("Missing material uniform block");
        if (vertex)
            SDL_PushGPUVertexUniformData(ctx.commands, 0, data.uniforms, module.uniformBytes);
        else
            SDL_PushGPUFragmentUniformData(ctx.commands, 0, data.uniforms, module.uniformBytes);
    }
    if (!module.samplerCount)
        return;
    auto &last = vertex ? p.vert : p.frag;
    bool changed = last.count != module.samplerCount;
    for (unsigned i = 0; i < module.samplerCount; ++i) {
        Sample s = data.samplers[i];
        const char *name = module.samplers[i];
        const bool compare = std::strcmp(name, "sunDepth") == 0;
        const bool depth = compare || !std::strcmp(name, "depthMap") || !std::strcmp(name, "priorDepth");
        auto it = ctx.images.find(s.texture);
        Image *image = s.texture == probeDepth ? &ctx.depth : it != ctx.images.end() ? &it->second : nullptr;
        // Inactive material branches still need a real resource of the right
        // type in every descriptor slot. Never bind an output as an input.
        if (!image || image == p.outputs.color || image == p.outputs.depth ||
            (depth && image->format != d32 && image->format != ctx.depthStencil))
            image = depth ? &ctx.lit : &ctx.white;
        if (depth && !compare)
            s.filter = Filter::Nearest;
        image->recorded = ctx.serial;
        auto *filter = sampler(s, compare);
        auto &bound = last.images[i];
        if (bound.texture != image->texture || bound.sampler != filter) {
            changed = true;
            bound = {image->texture, filter};
        }
    }
    if (changed) {
        last.count = module.samplerCount;
        if (vertex)
            SDL_BindGPUVertexSamplers(p.pass, 0, last.images, last.count);
        else
            SDL_BindGPUFragmentSamplers(p.pass, 0, last.images, last.count);
    }
}

// A draw can stream new geometry in the middle of a render pass. Record the
// uploads separately so we can batch a whole frame of vertices into a handful
// of GPU copies without repeatedly storing and loading the render targets.
SDL_GPUBuffer *stream(const Vertex *v, unsigned count, unsigned &first) {
    unsigned size = bytes(size_t(count) * sizeof(Vertex));
    if (ctx.tail < ctx.vertices.size() && ctx.vertices[ctx.tail].used &&
        size > ctx.vertices[ctx.tail].capacity - ctx.vertices[ctx.tail].used)
        ++ctx.tail;
    if (ctx.tail >= ctx.vertices.size())
        ctx.vertices.emplace_back();
    auto &page = ctx.vertices[ctx.tail];
    if (page.capacity < size) {
        if (page.gpu)
            SDL_ReleaseGPUBuffer(ctx.gpu, page.gpu);
        ctx.settle = 12;
        page.gpu = nullptr;
        ensure(page, std::max(vertexPage, size), SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD);
        page.gpu = createBuffer(page.capacity, false);
    }
    if (!page.mapped) {
        auto *mem = require(SDL_MapGPUTransferBuffer(ctx.gpu, page.transfer, true), "map vertices");
        page.mapped = static_cast<Uint8 *>(mem);
    }
    first = page.used / sizeof(Vertex);
    std::memcpy(page.mapped + page.used, v, size);
    page.used += size;
    return page.gpu;
}
void sendUploads() {
    SDL_GPUCopyPass *copying = nullptr;
    for (auto &page : ctx.vertices) {
        if (!page.mapped)
            continue;
        SDL_UnmapGPUTransferBuffer(ctx.gpu, page.transfer);
        page.mapped = nullptr;
        if (!copying)
            copying = require(SDL_BeginGPUCopyPass(prepare()), "vertex upload");
        SDL_GPUTransferBufferLocation source{page.transfer, 0};
        SDL_GPUBufferRegion target{page.gpu, 0, page.used};
        // The render commands already bind this GPU page. Cycle the staging
        // allocation on map, never the destination after it has been bound.
        SDL_UploadToGPUBuffer(copying, &source, &target, false);
        page.used = 0;
    }
    if (copying)
        SDL_EndGPUCopyPass(copying);
    ctx.tail = 0;
    if (ctx.uploads)
        require(SDL_SubmitGPUCommandBuffer(std::exchange(ctx.uploads, nullptr)), "submit uploads");
    // Without a window, SDL may compact freed memory on any submit. That moves
    // resources the recorded frame still refers to. Let it finish first. With
    // a window it only compacts after presentation, where it is harmless.
    if (!ctx.window && ctx.settle) {
        --ctx.settle;
        SDL_WaitForGPUIdle(ctx.gpu);
    }
}
void submit(bool wait) {
    closePass();
    sendUploads();
    auto *commands = std::exchange(ctx.commands, nullptr);
    if (wait) {
        if (!commands) {
            require(SDL_WaitForGPUIdle(ctx.gpu), "wait for queue");
        } else {
            auto *fence = require(SDL_SubmitGPUCommandBufferAndAcquireFence(commands), "submit frame");
            bool complete = SDL_WaitForGPUFences(ctx.gpu, true, &fence, 1);
            SDL_ReleaseGPUFence(ctx.gpu, fence);
            require(complete, "wait for frame");
        }
    } else if (commands) {
        require(SDL_SubmitGPUCommandBuffer(commands), "submit frame");
    }
    ++ctx.serial;
}
void upload(Image &image, Rect area, const void *rgba) {
    if (!rgba || image.format != rgba8 || !fits(area, image.w, image.h))
        throw std::runtime_error("Invalid texture update");
    // Most uploads are the first use in a frame. Honor a late replacement
    // without changing data already referenced by a recorded draw.
    if (image.recorded == ctx.serial)
        flush();
    const Uint32 row = Uint32(area.w) * 4;
#ifdef __APPLE__
    // SDL 3.4 Metal derives its upload stride from the region width. Padding
    // would shift rows of narrow textures such as glyphs and HUD elements.
    const Uint32 pitch = row;
#else
    const Uint32 pitch = (row + 255u) & ~255u;
#endif
    // SDL rotates staging allocations when a prior upload is in flight.
    // Keep glyphs in small pages even after loading the large material atlases.
    const auto size = bytes(size_t(area.h) * pitch);
    unsigned bin = 0;
    for (auto n = (size - 1) >> 12; n; n >>= 1)
        ++bin;
    auto &transfer = ctx.textureUploads[bin];
    ensure(transfer, size, SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD);
    auto *mapped = static_cast<Uint8 *>(
        require(SDL_MapGPUTransferBuffer(ctx.gpu, transfer.transfer, true), "map texture upload"));
    if (pitch == row)
        std::memcpy(mapped, rgba, size_t(row) * area.h);
    else
        for (int y = 0; y < area.h; ++y)
            std::memcpy(mapped + size_t(y) * pitch, static_cast<const Uint8 *>(rgba) + size_t(y) * row, row);
    SDL_UnmapGPUTransferBuffer(ctx.gpu, transfer.transfer);
    auto *copying = require(SDL_BeginGPUCopyPass(prepare()), "texture copy pass");
    SDL_GPUTextureTransferInfo src{transfer.transfer, 0, pitch / 4, Uint32(area.h)};
    SDL_GPUTextureRegion dst{image.texture,  0, 0, Uint32(area.x), Uint32(area.y), 0, Uint32(area.w),
                             Uint32(area.h), 1};
    SDL_UploadToGPUTexture(copying, &src, &dst, area.w == image.w && area.h == image.h);
    SDL_EndGPUCopyPass(copying);
    if (image.mip)
        SDL_GenerateMipmapsForGPUTexture(ctx.uploads, image.texture);
}
void download(Image &image, Rect area, void *rgba) {
    if (!rgba || !fits(area, image.w, image.h) || (image.format != rgba8 && image.format != r32))
        throw std::runtime_error("Invalid framebuffer read");
    closePass();
    auto &transfer = ctx.readback;
    const Uint32 row = Uint32(area.w) * 4;
    const Uint32 pitch = (row + 255u) & ~255u;
    ensure(transfer, bytes(size_t(area.h) * pitch), SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD);
    auto *copying = require(SDL_BeginGPUCopyPass(record()), "readback pass");
    SDL_GPUTextureRegion src{image.texture,  0, 0, Uint32(area.x), Uint32(area.y), 0, Uint32(area.w),
                             Uint32(area.h), 1};
    SDL_GPUTextureTransferInfo dst{transfer.transfer, 0, pitch / 4, Uint32(area.h)};
    SDL_DownloadFromGPUTexture(copying, &src, &dst);
    SDL_EndGPUCopyPass(copying);
    submit(true);
    auto *mapped = static_cast<const Uint8 *>(
        require(SDL_MapGPUTransferBuffer(ctx.gpu, transfer.transfer, false), "map readback"));
    if (pitch == row)
        std::memcpy(rgba, mapped, size_t(row) * area.h);
    else
        for (int y = 0; y < area.h; ++y)
            std::memcpy(static_cast<Uint8 *>(rgba) + size_t(y) * row, mapped + size_t(y) * pitch, row);
    SDL_UnmapGPUTransferBuffer(ctx.gpu, transfer.transfer);
}
} // namespace

void init(SDL_GPUDevice *gpu, SDL_Window *window, int width, int height) {
    if (!gpu || ctx.gpu)
        throw std::runtime_error("Invalid Tideline GPU device");
    ctx.gpu = gpu;
    ctx.window = window;
    ctx.shadowCaster = lookup(shadowCasterKey);
    ctx.shadowMask = lookup(shadowMaskKey);
    const auto usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    const auto preferred = SDL_GPU_TEXTUREFORMAT_D24_UNORM_S8_UINT;
    ctx.depthStencil = SDL_GPUTextureSupportsFormat(gpu, preferred, SDL_GPU_TEXTURETYPE_2D, usage)
                           ? preferred
                           : SDL_GPU_TEXTUREFORMAT_D32_FLOAT_S8_UINT;
    ctx.white = allocate(rgba8, 1, 1);
    ctx.lit = allocate(d32, 1, 1);
    const Uint8 white[] = {255, 255, 255, 255};
    upload(ctx.white, {0, 0, 1, 1}, white);
    renderTo({nullptr, &ctx.lit}, false, true);
    closePass();
    resize(width, height);
}
void resize(int w, int h) {
    if (w <= 0 || h <= 0 || (ctx.back.w == w && ctx.back.h == h))
        return;
    release(ctx.back);
    release(ctx.depth);
    ctx.back = allocate(rgba8, w, h);
    ctx.depth = allocate(ctx.depthStencil, w, h);
}
void shutdown() {
    if (!ctx.gpu)
        return;
    closePass();
    if (ctx.commands)
        SDL_CancelGPUCommandBuffer(ctx.commands);
    if (ctx.uploads)
        SDL_CancelGPUCommandBuffer(ctx.uploads);
    SDL_WaitForGPUIdle(ctx.gpu);
    for (auto &entry : ctx.pipelines)
        if (entry.second)
            SDL_ReleaseGPUGraphicsPipeline(ctx.gpu, entry.second);
    for (auto &entry : ctx.modules) {
        if (entry.second.vs)
            SDL_ReleaseGPUShader(ctx.gpu, entry.second.vs);
        if (entry.second.fs)
            SDL_ReleaseGPUShader(ctx.gpu, entry.second.fs);
    }
    for (auto *sam : ctx.samplers)
        if (sam)
            SDL_ReleaseGPUSampler(ctx.gpu, sam);
    for (auto &entry : ctx.images)
        release(entry.second);
    for (auto &entry : ctx.buffers)
        if (entry.second)
            SDL_ReleaseGPUBuffer(ctx.gpu, entry.second);
    for (auto &page : ctx.vertices) {
        if (page.mapped)
            SDL_UnmapGPUTransferBuffer(ctx.gpu, page.transfer);
        if (page.gpu)
            SDL_ReleaseGPUBuffer(ctx.gpu, page.gpu);
        release(page);
    }
    release(ctx.back);
    release(ctx.depth);
    release(ctx.white);
    release(ctx.lit);
    for (auto &staging : ctx.textureUploads)
        release(staging);
    release(ctx.readback);
    ctx = {};
}
void present() {
    closePass();
    if (ctx.window) {
        SDL_GPUTexture *swap = nullptr;
        Uint32 w = 0, h = 0;
        require(SDL_WaitAndAcquireGPUSwapchainTexture(record(), ctx.window, &swap, &w, &h), "swapchain");
        if (swap) {
            // Keep all shadow, lighting and post passes in one coordinate
            // convention. Only this final presentation changes row order.
            SDL_GPUBlitInfo output{};
            output.source = {ctx.back.texture, 0, 0, 0, 0, Uint32(ctx.back.w), Uint32(ctx.back.h)};
            output.destination = {swap, 0, 0, 0, 0, w, h};
            output.load_op = SDL_GPU_LOADOP_DONT_CARE;
            output.flip_mode = SDL_FLIP_VERTICAL;
            output.filter = (w == Uint32(ctx.back.w) && h == Uint32(ctx.back.h)) ? SDL_GPU_FILTER_NEAREST
                                                                                 : SDL_GPU_FILTER_LINEAR;
            SDL_BlitGPUTexture(ctx.commands, &output);
        }
    }
    flush();
}
void finish() {
    submit(true);
}
void flush() {
    submit(false);
}

// A map is an ordinary UI texture, rendered in order on the frame's own
// command buffer. Neither the desktop nor the minimap needs a CPU copy.
SDL_GPUCommandBuffer *chartPass(Id id, SDL_GPUTexture *&target) {
    auto &image = ctx.images.at(id);
    if (image.format != rgba8 || !image.texture)
        throw std::runtime_error("Invalid tactical chart target");
    closePass();
    image.recorded = ctx.serial;
    target = image.texture;
    return record();
}

void texture(Id id, Format format, int w, int h, const void *data, bool mips) {
    auto &image = ctx.images[id];
    release(image);
    Pixel f = format == Format::DepthStencil ? ctx.depthStencil
              : format == Format::Depth      ? d32
              : format == Format::HDR        ? rgba16
                                             : rgba8;
    image = allocate(f, w, h, mips);
    if (data) {
        if (format == Format::Depth || format == Format::DepthStencil)
            renderTo({nullptr, &image}, false, true, format == Format::DepthStencil);
        else
            upload(image, {0, 0, w, h}, data);
    }
}
void update(Id id, Rect area, const void *rgba) {
    upload(ctx.images.at(id), area, rgba);
}
void eraseTexture(Id id) {
    auto it = ctx.images.find(id);
    if (it == ctx.images.end())
        return;
    release(it->second);
    ctx.images.erase(it);
}
void buffer(Id id, const void *data, size_t size, bool index) {
    Uint32 length = bytes(size);
    eraseBuffer(id);
    auto *buffer = ctx.buffers[id] = createBuffer(length, index);
    if (!data)
        return;
    // Large mesh archives need a temporary staging allocation at startup,
    // independent of small per-frame texture and vertex transfer buffers.
    Staging temporary{};
    ensure(temporary, length, SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD);
    void *mem = SDL_MapGPUTransferBuffer(ctx.gpu, temporary.transfer, false);
    if (!mem) {
        release(temporary);
        throw std::runtime_error(std::string("Unable to map GPU mesh upload: ") + SDL_GetError());
    }
    std::memcpy(mem, data, length);
    SDL_UnmapGPUTransferBuffer(ctx.gpu, temporary.transfer);
    auto *copying = SDL_BeginGPUCopyPass(prepare());
    if (!copying) {
        release(temporary);
        throw std::runtime_error(std::string("Unable to start GPU mesh upload: ") + SDL_GetError());
    }
    SDL_GPUTransferBufferLocation source{temporary.transfer, 0};
    SDL_GPUBufferRegion target{buffer, 0, length};
    SDL_UploadToGPUBuffer(copying, &source, &target, false);
    SDL_EndGPUCopyPass(copying);
    release(temporary);
}
void eraseBuffer(Id id) {
    auto it = ctx.buffers.find(id);
    if (it == ctx.buffers.end())
        return;
    SDL_ReleaseGPUBuffer(ctx.gpu, it->second);
    ctx.buffers.erase(it);
}
void clear(Target target, bool color, bool depth, bool stencil, const float *rgba) {
    renderTo(resolve(target), color, depth, stencil, rgba);
}
void draw(const Draw &d) {
    if (!d.count || !d.instances || d.viewport.w <= 0 || d.viewport.h <= 0)
        return;
    if (!d.program)
        throw std::runtime_error("Missing GPU program");
    Attachments target = resolve(d.target);
    Rect scissor{0, 0, target.width(), target.height()};
    if (d.scissorOn) {
        int loX = std::max(0, d.scissor.x), loY = std::max(0, d.scissor.y);
        int hiX = std::min(scissor.w, d.scissor.x + d.scissor.w);
        int hiY = std::min(scissor.h, d.scissor.y + d.scissor.h);
        if (hiX <= loX || hiY <= loY)
            return;
        scissor = {loX, loY, hiX - loX, hiY - loY};
    }
    renderTo(target);
    auto &p = ctx.current;
    pipeline(d);
    if (!same(p.viewport, d.viewport)) {
        auto &v = p.viewport = d.viewport;
        const SDL_GPUViewport viewport{float(v.x), float(v.y), float(v.w), float(v.h), 0.f, 1.f};
        SDL_SetGPUViewport(p.pass, &viewport);
    }
    if (!same(p.scissor, scissor)) {
        p.scissor = scissor;
        const SDL_Rect r{scissor.x, scissor.y, scissor.w, scissor.h};
        SDL_SetGPUScissor(p.pass, &r);
    }
    stage(d.program->vert, d.vert, true);
    stage(d.program->frag, d.frag, false);
    unsigned first = d.first;
    if (!d.vbo && !d.vertices)
        throw std::runtime_error("No dynamic vertex data");
    auto *vertices = d.vbo ? ctx.buffers.at(d.vbo) : stream(d.vertices + d.first, d.count, first);
    if (p.vertices != vertices) {
        SDL_GPUBufferBinding binding{vertices, 0};
        SDL_BindGPUVertexBuffers(p.pass, 0, &binding, 1);
        p.vertices = vertices;
    }
    if (d.ibo) {
        auto *indices = ctx.buffers.at(d.ibo);
        if (p.indices != indices) {
            SDL_GPUBufferBinding binding{indices, 0};
            SDL_BindGPUIndexBuffer(p.pass, &binding, SDL_GPU_INDEXELEMENTSIZE_32BIT);
            p.indices = indices;
        }
        SDL_DrawGPUIndexedPrimitives(p.pass, d.count, d.instances, first, 0, 0);
    } else
        SDL_DrawGPUPrimitives(p.pass, d.count, d.instances, first, 0);
}
void copy(Target from, Rect area, Id to) {
    auto *image = resolve(from).color;
    auto &dest = ctx.images.at(to);
    if (!image || !fits(area, image->w, image->h) || area.w != dest.w || area.h != dest.h ||
        image->format != dest.format)
        throw std::runtime_error("Invalid portrait texture copy");
    closePass();
    image->recorded = dest.recorded = ctx.serial;
    auto *copying = require(SDL_BeginGPUCopyPass(record()), "portrait copy");
    SDL_GPUTextureLocation src{image->texture, 0, 0, Uint32(area.x), Uint32(area.y), 0};
    SDL_GPUTextureLocation dst{dest.texture, 0, 0, 0, 0, 0};
    SDL_CopyGPUTextureToTexture(copying, &src, &dst, area.w, area.h, 1, false);
    SDL_EndGPUCopyPass(copying);
    if (dest.mip)
        SDL_GenerateMipmapsForGPUTexture(ctx.commands, dest.texture);
}
void read(Target from, Rect area, void *rgba) {
    auto *source = resolve(from).color;
    if (!source)
        throw std::runtime_error("Color read without an attachment");
    download(*source, area, rgba);
}
void readDepth(Target from, Rect area, float *depth) {
    // SDL_GPU does not support downloading a packed depth/stencil texture.
    // Resolve the actual depth into a single-channel float target for audits.
    auto *source = resolve(from).depth;
    if (!source)
        throw std::runtime_error("Depth read without an attachment");
    auto &color = ctx.images[probeColor];
    if (color.w != source->w || color.h != source->h) {
        release(color);
        color = allocate(r32, source->w, source->h);
    }
    const Vertex fullscreen[] = {{{-1, -1, 0, 1}, {}, {}}, {{3, -1, 0, 1}, {}, {}}, {{-1, 3, 0, 1}, {}, {}}};
    Draw d{};
    d.target.color = probeColor;
    d.program = lookup(depthKey);
    d.viewport = {0, 0, source->w, source->h};
    d.scissorOn = true;
    d.scissor = area;
    d.frag.samplers[0] = {from.depth ? from.depth : probeDepth, Filter::Nearest};
    d.vertices = fullscreen;
    d.count = 3;
    draw(d);
    download(color, area, depth);
}
} // namespace tide::gpu::device
