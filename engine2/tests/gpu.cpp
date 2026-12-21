// Optional hardware test for the whole scene command path, including the
// native shaders. No game data, display surface, or GL library is needed.
#ifndef SDL_MAIN_HANDLED
#define SDL_MAIN_HANDLED
#endif
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "../gpu/commands.hpp"
#include "../gpu/device.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
using namespace tide::gpu;
void check(bool ok, const char *what) {
    if (!ok)
        throw std::runtime_error(what);
}

void pixel(int x, int y, unsigned rgb) {
    Uint8 value[4];
    cmd::ReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, value);
    if ((unsigned(value[0]) << 16 | unsigned(value[1]) << 8 | value[2]) != rgb || value[3] != 255) {
        std::cerr << "Unexpected RGBA at " << x << ", " << y << " = " << int(value[0]) << ", "
                  << int(value[1]) << ", " << int(value[2]) << ", " << int(value[3]) << '\n';
        throw std::runtime_error("Pixel comparison failed");
    }
}
void quad(int x, int y, int w, int h) {
    cmd::Begin(GL_QUADS);
    cmd::TexCoord2i(0, 0);
    cmd::Vertex2f(x, y);
    cmd::TexCoord2i(1, 0);
    cmd::Vertex2f(x + w, y);
    cmd::TexCoord2i(1, 1);
    cmd::Vertex2f(x + w, y + h);
    cmd::TexCoord2i(0, 1);
    cmd::Vertex2f(x, y + h);
    cmd::End();
}

void verify() {
    viewportSize(256, 128);
    cmd::MatrixMode(GL_PROJECTION);
    cmd::Ortho(0, 256, 0, 128, -1, 1);
    cmd::MatrixMode(GL_MODELVIEW);
    cmd::ClearColor(0, 0, 0, 1);
    cmd::Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    cmd::Color4f(1, 1, 0, 1);
    cmd::PushMatrix();
    cmd::Translatef(50, 50, 0);
    cmd::Scalef(2, 2, 1);
    quad(0, 0, 30, 20);
    cmd::PopMatrix();
    pixel(69, 55, 0xffff00);
    pixel(69, 45, 0);
    pixel(112, 54, 0);

    // Distinguish a stale sampler, channel swizzle and inverted UVs.
    cmd::Enable(GL_TEXTURE_2D);
    GLuint textures[2];
    cmd::GenTextures(2, textures);
    Uint8 rgba[]{255, 0, 0, 255, 0, 255, 0, 255, 0, 0, 255, 255, 255, 255, 255, 255};
    for (auto id : textures) {
        cmd::BindTexture(GL_TEXTURE_2D, id);
        cmd::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        cmd::TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 2, 2, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
        rgba[1] = 255;
    }
    cmd::Color4f(1, 1, 1, 1);
    quad(50, 40, 100, 70);
    cmd::BindTexture(GL_TEXTURE_2D, textures[0]);
    quad(160, 40, 80, 70);
    pixel(51, 41, 0xffff00);
    pixel(161, 41, 0xff0000);
    pixel(161, 108, 0x0000ff);
    pixel(237, 108, 0xffffff);
    cmd::Disable(GL_TEXTURE_2D);

    GLuint list = cmd::GenLists(2);
    float v[][7]{{0, 0, .5f, 1, 0, 1, 1}, {24, 0, .5f, 1, 0, 1, 1}, {0, 24, .5f, 1, 0, 1, 1}};
    cmd::EnableClientState(GL_VERTEX_ARRAY);
    cmd::EnableClientState(GL_COLOR_ARRAY);
    cmd::VertexPointer(3, GL_FLOAT, sizeof(v[0]), v);
    cmd::ColorPointer(4, GL_FLOAT, sizeof(v[0]), v[0] + 3);
    cmd::NewList(list + 1, GL_COMPILE);
    cmd::DrawArrays(GL_TRIANGLES, 0, 3);
    cmd::EndList();
    cmd::Enable(GL_DEPTH_TEST);
    cmd::DepthFunc(GL_LEQUAL);
    cmd::CallList(list + 1);
    float z;
    cmd::ReadPixels(1, 1, 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &z);
    check(std::abs(z - .25f) < 1.e-6f, "Orthographic depth mismatch");
    pixel(1, 1, 0xff00ff);
    pixel(51, 41, 0xffff00);
    cmd::DeleteLists(list, 2);
    cmd::DeleteTextures(2, textures);
    GLint binding;
    cmd::GetIntegerv(GL_TEXTURE_BINDING_2D, &binding);
    check(binding == 0, "Deleted texture remains bound");
    GLuint recycled;
    cmd::GenTextures(1, &recycled);
    check(recycled == textures[0] || recycled == textures[1], "Retired texture slot was not reused");
    cmd::BindTexture(GL_TEXTURE_2D, recycled);
    cmd::TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba + 4);
    cmd::Enable(GL_TEXTURE_2D);
    quad(160, 40, 80, 70);
    pixel(161, 41, 0x00ff00);
    cmd::DeleteTextures(1, &recycled);
    device::finish();
}
} // namespace

int main() {
    SDL_SetMainReady();
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << SDL_GetError() << '\n';
        return 1;
    }
#ifdef __APPLE__
    constexpr auto format = SDL_GPU_SHADERFORMAT_MSL;
#elif defined(_WIN32)
    constexpr auto format = SDL_GPU_SHADERFORMAT_DXIL;
#else
    constexpr auto format = SDL_GPU_SHADERFORMAT_SPIRV;
#endif
    SDL_GPUDevice *gpu = SDL_CreateGPUDevice(format, SDL_getenv("TIDELINE_GPU_DEBUG") != nullptr, nullptr);
    if (!gpu) {
        std::cerr << SDL_GetError() << '\n';
        SDL_Quit();
        return 1;
    }
    int result = 0;
    bool started = false;
    try {
        tide::gpu::device::init(gpu, nullptr, 256, 128);
        started = true;
        verify();
        std::cout << "PASS projection, sampler rebinding, texture orientation, terrain and depth on "
                  << SDL_GetGPUDeviceDriver(gpu) << '\n';
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        result = 1;
    }
    if (started) {
        tide::gpu::resetCommands();
        tide::gpu::device::shutdown();
    }
    SDL_DestroyGPUDevice(gpu);
    SDL_Quit();
    return result;
}
