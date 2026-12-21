// Command encoder for the existing scene, rig and UI authoring calls.
// This is deliberately limited to the game's vertex streams, material
// parameters and attachment layouts. It never loads an OpenGL driver.
#define TIDE_COMMAND_IMPLEMENTATION
#include "commands.hpp"
#include "device.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace tide::gpu {
namespace {
using Color = std::array<float, 4>;
using Matrix = std::array<float, 16>;
constexpr Matrix identity{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
constexpr int units = 16;
static_assert(sizeof(Vertex) == 40 && sizeof(GLuint) == sizeof(Id));
void require(bool valid, const char *reason) {
    if (!valid)
        throw std::runtime_error(std::string("Tideline GPU commands: ") + reason);
}

Matrix multiply(const Matrix &a, const Matrix &b) {
    Matrix result;
    for (int c = 0; c < 16; c += 4)
        for (int r = 0; r < 4; ++r)
            result[c + r] = a[r] * b[c] + a[r + 4] * b[c + 1] + a[r + 8] * b[c + 2] + a[r + 12] * b[c + 3];
    return result;
}

struct Transform {
    std::vector<Matrix> stacks[2]{{identity}, {identity}};
    Matrix mvp = identity;
    bool dirty = false;
    uint64_t revision = 1;
    const Matrix &combined() {
        if (dirty) {
            mvp = multiply(stacks[1].back(), stacks[0].back());
            dirty = false;
            ++revision;
        }
        return mvp;
    }
};
struct Raster {
    Rect viewport{}, scissor{};
    Color clear{}, color{1, 1, 1, 1};
    bool projection = false;
    bool depth = false, depthMask = true, colorMask = true, stencil = false;
    bool blending = false, textured = false, alpha = false, scissorOn = false, slopeBias = false;
    Test depthTest = Test::Less;
    Blend blend = Blend::Opaque;
    float alphaRef = 0, slope = 0, bias = 0;
};
struct Image {
    Sample sample{0, Filter::Linear, true, true};
    int width = 0, height = 0;
    bool mips = false;
};
struct List {
    Id buffer = 0;
    unsigned count = 0;
};

// One location can address both stages. Resolve it once during scene
// initialization. Draws then update the byte ranges in each stage directly.
struct Slot {
    // Uniform blocks stay allocated for the lifetime of the material.
    uint8_t *first = nullptr, *second = nullptr;
    unsigned room = 0;
    int bindings[2]{-1, -1};
    unsigned elements = 1;
};
struct Material {
    const Program *source = nullptr;
    std::vector<uint8_t> values[2];
    int samplers[2][units]{};
    std::unordered_map<std::string_view, int> names;
    std::vector<Slot> slots;
    int mvp = -1, alphaRef = -1;
    uint64_t transformRevision = 0;

    Material() = default;
    Material(Material &&) noexcept = default;
    Material &operator=(Material &&) noexcept = default;
    Material(const Material &) = delete;
    Material &operator=(const Material &) = delete;

    int location(std::string_view name) const {
        if (name.size() >= 3 && name.substr(name.size() - 3) == "[0]")
            name.remove_suffix(3);
        auto it = names.find(name);
        return it == names.end() ? -1 : it->second;
    }
    void init(uint64_t key) {
        source = lookup(key);
        require(source != nullptr, "missing precompiled shader");
        auto slot = [&](const char *name) -> Slot & {
            auto item = names.emplace(name, int(slots.size()));
            if (item.second)
                slots.emplace_back();
            return slots[item.first->second];
        };
        for (int j = 0; j < 2; ++j) {
            const Stage &stage = j ? source->frag : source->vert;
            values[j].resize(stage.uniformBytes);
            for (unsigned i = 0; i < stage.uniformCount; ++i) {
                const Uniform &field = stage.uniforms[i];
                auto &s = slot(field.name);
                require(field.offset < stage.uniformBytes, "uniform outside stage block");
                const unsigned available = stage.uniformBytes - field.offset;
                auto *dest = values[j].data() + field.offset;
                if (!s.first) {
                    s.first = dest;
                    s.room = available;
                    s.elements = field.count;
                } else {
                    s.second = dest;
                    s.room = std::min(s.room, available);
                    s.elements = std::min(s.elements, field.count);
                }
            }
            require(stage.samplerCount <= units, "excessive material sampler count");
            for (unsigned i = 0; i < stage.samplerCount; ++i)
                slot(stage.samplers[i]).bindings[j] = int(i);
        }
        mvp = location("_mvp");
        alphaRef = location("_alphaRef");
    }
    const Slot &slot(int index) const {
        require(unsigned(index) < slots.size(), "invalid material parameter");
        return slots[index];
    }
    void write(int index, const void *data, size_t length, unsigned count = 1) {
        if (index < 0 || !length)
            return;
        auto &s = slot(index);
        require(count <= s.elements && length <= s.room, "uniform exceeds packed shader block");
        std::memcpy(s.first, data, length);
        if (s.second)
            std::memcpy(s.second, data, length);
    }
};

struct Commands {
    Raster raster;
    std::vector<Raster> saved;
    Transform transform;
    std::vector<Image> textures{1};
    std::vector<Id> freeTextures;
    std::vector<Target> targets{1};
    Id textureUnits[units]{};
    unsigned unit = 0;
    // Consecutive rig instances share bindings. Only rebuild descriptors on
    // a material switch or when a texture / sampling parameter actually changes.
    Draw packet;
    bool bindingsDirty = true;
    Id drawTarget = 0, readTarget = 0;
    std::vector<Material> materials{1};
    Id program = 0, fixed[3]{};
    std::vector<List> lists{1};
    Id recording = 0, nextBuffer = 1, vertexBuffer = 0, indexBuffer = 0;
    const uint8_t *positions = nullptr, *colors = nullptr;
    int points = 0, positionStride = 0, colorStride = 0;
    bool colored = false;
    GLenum primitive = 0;
    float u = 0, v = 0;
    Vertex quad[6]{};
    unsigned immediateCount = 0;
    std::vector<Vertex> stream;
    std::vector<uint8_t> pixels;
    struct {
        Rect area{};
        std::vector<uint32_t> before, after;
        unsigned changed = 0;
    } audit;

    Matrix &matrix() {
        transform.dirty = true;
        return transform.stacks[raster.projection].back();
    }
    Image &image() {
        Id id = textureUnits[unit];
        require(id != 0 && id < textures.size(), "no bound image");
        return textures[id];
    }
    Id registerShader(uint64_t key) {
        Material p;
        p.init(key);
        materials.emplace_back(std::move(p));
        return Id(materials.size() - 1);
    }
    Material &current() {
        Id p = program;
        if (!p) {
            unsigned key = raster.textured ? texturedKey : raster.alpha ? alphaKey : plainKey;
            auto &id = fixed[key - 1];
            if (!id)
                id = registerShader(key);
            p = id;
        }
        return materials[p];
    }
    void send(unsigned count, const Vertex *dynamic, Id vbo = 0, Id ibo = 0, unsigned first = 0,
              unsigned instances = 1) {
        if (!count || !instances || raster.viewport.w <= 0 || raster.viewport.h <= 0)
            return;
        Material &m = current();
        require((m.source->layout == Layout::Art) == bool(ibo), "mesh and rig shader layout mismatch");
        const auto &matrix = transform.combined();
        if (m.transformRevision != transform.revision) {
            m.write(m.mvp, matrix.data(), sizeof(Matrix));
            m.transformRevision = transform.revision;
        }
        if (m.alphaRef >= 0)
            m.write(m.alphaRef, &raster.alphaRef, sizeof(float));
        auto &d = packet;
        d.target = targets[drawTarget];
        d.viewport = raster.viewport;
        d.scissorOn = raster.scissorOn;
        d.scissor = raster.scissor;
        d.vbo = vbo;
        d.ibo = ibo;
        d.vertices = dynamic;
        d.first = first;
        d.count = count;
        d.instances = instances;
        d.depth = raster.depth ? raster.depthTest : Test::Off;
        d.depthWrite = raster.depth && raster.depthMask;
        d.colorWrite = raster.colorMask;
        d.stencil = raster.stencil;
        d.blend = raster.blending ? raster.blend : Blend::Opaque;
        d.bias = raster.slopeBias ? raster.bias : 0.f;
        d.slope = raster.slopeBias ? raster.slope : 0.f;
        if (bindingsDirty || d.program != m.source) {
            d.program = m.source;
            for (int j = 0; j < 2; ++j) {
                auto &stage = j ? m.source->frag : m.source->vert;
                auto &data = j ? d.frag : d.vert;
                data.uniforms = m.values[j].data();
                for (unsigned i = 0; i < stage.samplerCount; ++i) {
                    const auto id = textureUnits[m.samplers[j][i]];
                    // device::stage substitutes a fallback on attachment alias.
                    data.samplers[i] = id ? textures[id].sample : Sample{};
                }
            }
            bindingsDirty = false;
        }
        device::draw(d);
    }
};
Commands state;
} // namespace
void resetCommands() {
    state = Commands{};
}
void viewportSize(int w, int h) {
    state.raster.viewport = {0, 0, w, h};
}
GLuint createShader(const char *vertex, const char *fragment) {
    return state.registerShader(shaderKey(vertex, fragment));
}
namespace cmd {
#include "commands_impl/state.inc"
#include "commands_impl/resources.inc"
#include "commands_impl/mesh.inc"
#include "commands_impl/bindings.inc"
} // namespace cmd
} // namespace tide::gpu
