#pragma once
#include <cstddef>
#include <cstdint>
struct SDL_GPUDevice;
struct SDL_GPUCommandBuffer;
struct SDL_GPUTexture;
struct SDL_Window;
namespace tide::gpu {
using Id = uint32_t;
enum class Layout : uint8_t { Mesh, Art };
struct Uniform {
    const char *name;
    unsigned offset; // bytes, std140
    unsigned count; // array elements, 1 for scalar
};
struct Stage {
    const unsigned char *code;
    size_t length;
    const char *entry;
    unsigned uniformBytes;
    const Uniform *uniforms;
    unsigned uniformCount;
    const char *const *samplers; // names, in binding order
    unsigned samplerCount;
};
struct Program {
    uint64_t key;
    const char *name;
    Layout layout;
    Stage vert, frag;
};
constexpr uint64_t plainKey = 1, texturedKey = 2, alphaKey = 3, depthKey = 4;
inline uint64_t shaderKey(const char *v, const char *f) {
    uint64_t h = 14695981039346656037ull;
    const char *pair[2]{v,f};
    for(auto s:pair) for(;*s;++s) if (*s!='\r') h=(h^uint8_t(*s))*1099511628211ull;
    return h;
}
// Implemented in shaders.cpp by including the generated header.
const Program *lookup(uint64_t key);
enum class Format : uint8_t { RGBA, HDR, Depth, DepthStencil };
enum class Blend : uint8_t { Opaque, Alpha, Add, AddAlpha, Premultiplied };
enum class Test : uint8_t { Off, Less, LessEqual, Equal, Always };
enum class Filter : uint8_t { Nearest, Linear, Mip };
struct Sample {
    Id texture = 0;
    Filter filter = Filter::Linear;
    bool repeatS = false, repeatT = false;
};
struct Vertex { float p[4], color[4], uv[2]; };
struct Rect { int x=0,y=0,w=0,h=0; };
struct Target {
    Id color=0, depth=0; // 0: none, both zero: default surface
};
struct Data {
    const void *uniforms=nullptr;
    Sample samplers[16]{};
};
struct Draw {
    Target target;
    Rect viewport, scissor;
    const Program *program=nullptr;
    Data vert, frag;
    Id vbo=0, ibo=0;
    const Vertex *vertices=nullptr; // when vbo == 0
    unsigned first=0, count=0, instances=1;
    Test depth=Test::Off;
    bool depthWrite=false, colorWrite=true, stencil=false; // stencil EQUAL 0, INCR on pass
    Blend blend=Blend::Opaque;
    float bias=0, slope=0;
    bool scissorOn=false;
};
namespace device {
void init(SDL_GPUDevice *, SDL_Window *, int width,int height);
void resize(int width,int height);
void shutdown();
void present();
void finish(); // submit and wait
void flush(); // submit only
SDL_GPUCommandBuffer *chartPass(Id id, SDL_GPUTexture *&target);
// data is tightly packed RGBA8 or null. Depth initial value 1 if non-null.
void texture(Id id, Format format,int w,int h,const void *data,bool mips);
void update(Id id, Rect area,const void *rgba);
void eraseTexture(Id id);
void buffer(Id id,const void *data,size_t bytes,bool index);
void eraseBuffer(Id id);
void clear(Target target,bool color,bool depth,bool stencil,const float *rgba);
void draw(const Draw &);
void copy(Target from,Rect area,Id to); // existing RGBA texture
void read(Target from,Rect area,void *rgba); // RGBA8
void readDepth(Target from,Rect area,float *depth);
}
} // namespace tide::gpu
