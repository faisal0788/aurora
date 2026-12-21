// A private SDL3 runtime, with one small, versioned C entry point. No SDL
// objects, callbacks, C++ allocations or window events cross into SDL2.
#include "board.hpp"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <cstring>
#include "chart.h"
#ifdef TIDE_NATIVE
#include "window.hpp"
#include "device.hpp"
#endif

namespace tide::board {
namespace {
struct Chart {
    SDL_GPUDevice *device{};
    SDL_GPUTexture *layer{};
    SDL_GPUGraphicsPipeline *terrain{}, *marks{};
    SDL_GPUBuffer *ground{}, *contacts{};
    SDL_GPUTransferBuffer *upload{}, *download{};
    bool initialized = false;
    static constexpr Uint32 groundBytes = cells * sizeof(Tile);
    static constexpr Uint32 contactBytes = capacity * sizeof(Contact);
    static constexpr Uint32 pixelBytes = width * height * 4;
    static constexpr auto format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;

    template <size_t N>
    SDL_GPUShader *shader(const unsigned char (&code)[N], SDL_GPUShaderStage stage, int buffers) {
        SDL_GPUShaderCreateInfo info{};
        info.format = TIDE_CHART_FORMAT;
        info.entrypoint = TIDE_CHART_MAIN;
        info.stage = stage;
        info.code = code;
        info.code_size = N;
        info.num_storage_buffers = buffers;
        return SDL_CreateGPUShader(device, &info);
    }

    SDL_GPUGraphicsPipeline *pipeline(bool actors) {
        auto *vs = actors ? shader(contacts_vert, SDL_GPU_SHADERSTAGE_VERTEX, 1)
                          : shader(chart_vert, SDL_GPU_SHADERSTAGE_VERTEX, 0);
        if (!vs)
            return nullptr;
        auto *fs = actors ? shader(contacts_frag, SDL_GPU_SHADERSTAGE_FRAGMENT, 0)
                          : shader(chart_frag, SDL_GPU_SHADERSTAGE_FRAGMENT, 1);
        SDL_GPUGraphicsPipeline *pipe = nullptr;
        if (fs) {
            SDL_GPUColorTargetDescription target{};
            target.format = format;
            SDL_GPUGraphicsPipelineCreateInfo info{};
            info.vertex_shader = vs;
            info.fragment_shader = fs;
            info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
            info.target_info.color_target_descriptions = &target;
            info.target_info.num_color_targets = 1;
            pipe = SDL_CreateGPUGraphicsPipeline(device, &info);
            SDL_ReleaseGPUShader(device, fs);
        }
        SDL_ReleaseGPUShader(device, vs);
        return pipe;
    }

    bool init() {
#ifdef TIDE_NATIVE
        device = gpu::screen.gpu;
#else
        SDL_SetMainReady();
#ifdef __linux__
        // No second connection to the user's desktop or game window.
        SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "offscreen", SDL_HINT_OVERRIDE);
#endif
        initialized = SDL_Init(SDL_INIT_VIDEO);
        if (!initialized)
            return false;
        device = SDL_CreateGPUDevice(TIDE_CHART_FORMAT, false, nullptr);
#endif
        if (!device)
            return false;
#ifndef TIDE_NATIVE
        SDL_GPUTextureCreateInfo info{};
        info.type = SDL_GPU_TEXTURETYPE_2D;
        info.format = format;
        info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
        info.width = width;
        info.height = height;
        info.num_levels = info.layer_count_or_depth = 1;
        layer = SDL_CreateGPUTexture(device, &info);
#endif
        auto storage = [&](Uint32 bytes) {
            SDL_GPUBufferCreateInfo desc{};
            desc.usage = SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ;
            desc.size = bytes;
            return SDL_CreateGPUBuffer(device, &desc);
        };
        auto transfer = [&](SDL_GPUTransferBufferUsage usage, Uint32 size) {
            SDL_GPUTransferBufferCreateInfo desc{};
            desc.usage = usage;
            desc.size = size;
            return SDL_CreateGPUTransferBuffer(device, &desc);
        };
        ground = storage(groundBytes);
        contacts = storage(contactBytes);
        upload = transfer(SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, groundBytes + contactBytes);
#ifndef TIDE_NATIVE
        download = transfer(SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD, pixelBytes);
        if (!download || !layer)
            return false;
#endif
        terrain = pipeline(false);
        marks = pipeline(true);
        return ground && contacts && upload && terrain && marks;
    }

    bool draw(const Tile *map, const Contact *actors, int n, Output out) {
        if (!map || !out || n < 0 || n > capacity || (n && !actors))
            return SDL_SetError("Invalid chart input");
        auto *data = static_cast<Uint8 *>(SDL_MapGPUTransferBuffer(device, upload, true));
        if (!data)
            return false;
        std::memcpy(data, map, groundBytes);
        const auto bytes = Uint32(n * sizeof(Contact));
        if (n)
            std::memcpy(data + groundBytes, actors, bytes);
        SDL_UnmapGPUTransferBuffer(device, upload);
#ifdef TIDE_NATIVE
        SDL_GPUTexture *outputTexture = nullptr;
        auto *cmd = gpu::device::chartPass(out, outputTexture);
#else
        SDL_GPUTexture *outputTexture = layer;
        auto *cmd = SDL_AcquireGPUCommandBuffer(device);
#endif
        if (!cmd)
            return false;
        auto *cp = SDL_BeginGPUCopyPass(cmd);
        SDL_GPUTransferBufferLocation source{upload, 0};
        SDL_GPUBufferRegion dest{ground, 0, groundBytes};
        SDL_UploadToGPUBuffer(cp, &source, &dest, true);
        if (n) {
            source.offset = groundBytes;
            dest = {contacts, 0, bytes};
            SDL_UploadToGPUBuffer(cp, &source, &dest, true);
        }
        SDL_EndGPUCopyPass(cp);
        SDL_GPUColorTargetInfo target{};
        target.texture = outputTexture;
        target.cycle = true;
        target.load_op = SDL_GPU_LOADOP_DONT_CARE;
        target.store_op = SDL_GPU_STOREOP_STORE;
        auto *pass = SDL_BeginGPURenderPass(cmd, &target, 1, nullptr);
        SDL_BindGPUGraphicsPipeline(pass, terrain);
        SDL_BindGPUFragmentStorageBuffers(pass, 0, &ground, 1);
        SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
        if (n) {
            SDL_BindGPUGraphicsPipeline(pass, marks);
            SDL_BindGPUVertexStorageBuffers(pass, 0, &contacts, 1);
            SDL_DrawGPUPrimitives(pass, 6, n, 0, 0);
        }
        SDL_EndGPURenderPass(pass);
#ifndef TIDE_NATIVE
        cp = SDL_BeginGPUCopyPass(cmd);
        SDL_GPUTextureRegion region{layer, 0, 0, 0, 0, 0, width, height, 1};
        SDL_GPUTextureTransferInfo output{download, 0, width, height};
        SDL_DownloadFromGPUTexture(cp, &region, &output);
        SDL_EndGPUCopyPass(cp);
        // The map is refreshed only on a changed sight/contact snapshot.
        // Wait for this pass alone before handing the result to the compositor.
        auto *fence = SDL_SubmitGPUCommandBufferAndAcquireFence(cmd);
        if (!fence)
            return false;
        bool ok = SDL_WaitForGPUFences(device, true, &fence, 1);
        SDL_ReleaseGPUFence(device, fence);
        if (!ok)
            return false;
        auto *result = SDL_MapGPUTransferBuffer(device, download, false);
        if (!result)
            return false;
        std::memcpy(out, result, pixelBytes);
        SDL_UnmapGPUTransferBuffer(device, download);
#endif
        return true;
    }

    void close() {
        if (device) {
            if (terrain)
                SDL_ReleaseGPUGraphicsPipeline(device, terrain);
            if (marks)
                SDL_ReleaseGPUGraphicsPipeline(device, marks);
            if (layer)
                SDL_ReleaseGPUTexture(device, layer);
            if (contacts)
                SDL_ReleaseGPUBuffer(device, contacts);
            if (ground)
                SDL_ReleaseGPUBuffer(device, ground);
            if (upload)
                SDL_ReleaseGPUTransferBuffer(device, upload);
            if (download)
                SDL_ReleaseGPUTransferBuffer(device, download);
#ifndef TIDE_NATIVE
            SDL_DestroyGPUDevice(device);
#endif
        }
        if (initialized)
            SDL_Quit();
        *this = Chart{};
    }
};
Chart chart;
const API api = {[]() -> const char * {
                     if (!chart.device && !chart.init())
                         return nullptr;
                     return SDL_GetGPUDeviceDriver(chart.device);
                 },
                 [](const Tile *tiles, const Contact *actors, int n, Output out) {
                     return chart.device && chart.draw(tiles, actors, n, out);
                 },
                 []() { return SDL_GetError(); }, []() { chart.close(); }};
} // namespace
} // namespace tide::board

#ifdef _WIN32
#define TIDE_API __declspec(dllexport)
#else
#define TIDE_API __attribute__((visibility("default")))
#endif
extern "C" TIDE_API const tide::board::API *tideline_chart_v1() {
    return &tide::board::api;
}
