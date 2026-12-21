// Cache the native GPU map until its *visible* inputs change. Hidden contacts
// and live feature state in previously visited cells never reach the module.
struct ChartRenderer {
    fs::path base;
    const board::API *api = nullptr;
#ifndef TIDE_NATIVE
    void *module = nullptr;
#endif
    bool tried = false;
    struct Layer {
        GLuint texture = 0;
        int width = 0, height = 0;
        std::vector<board::Tile> previous;
        std::vector<board::Contact> last;
#ifndef TIDE_NATIVE
        std::vector<unsigned char> pixels;
#endif
    } tactical, radar, preview;

    void release() {
        for (auto *layer : {&tactical, &radar, &preview}) {
            if (layer->texture)
                glDeleteTextures(1, &layer->texture);
            *layer = Layer{};
        }
        if (api)
            api->close();
        api = nullptr;
#ifndef TIDE_NATIVE
#ifndef __APPLE__
        if (module)
            SDL_UnloadObject(module);
#else
        // SDL3 registers Objective-C classes and a process-wide AppKit
        // observer. NSWindow posts notifications even after SDL_Quit,
        // including when SDL2 tears down the main window. Keep its code
        // mapped until process exit. close() already freed the GPU objects.
#endif
        module = nullptr;
#endif
    }

    bool ready() {
        if (tried)
            return api != nullptr;
        tried = true;
#ifdef TIDE_NATIVE
        if (!SDL_getenv("TIDELINE_LEGACY_MAP")) {
            api = tideline_chart_v1();
            if (auto *driver = api->driver()) {
                std::cout << "Tactical GPU | " << driver << std::endl;
                return true;
            }
            std::cerr << "Tactical map using the simple overlay: " << api->error() << "\n";
            release();
        }
#elif defined(TIDE_BOARD_FILENAME)
        if (SDL_getenv("TIDELINE_LEGACY_MAP"))
            return false;
        auto path = base / TIDE_BOARD_FILENAME;
#ifdef __APPLE__
        if (!fs::exists(path) && base.filename().empty())
            path = base.parent_path().parent_path() / "Frameworks" / TIDE_BOARD_FILENAME;
#endif
        module = SDL_LoadObject(path.u8string().c_str());
        if (module) {
            auto load = reinterpret_cast<board::Load>(SDL_LoadFunction(module, "tideline_chart_v1"));
            if (load)
                api = load();
        }
        auto *driver = api ? api->driver() : nullptr;
        if (driver) {
            std::cout << "Tactical GPU | " << driver << std::endl;
            return true;
        }
        std::cerr << "Tactical map using OpenGL fallback: " << (api ? api->error() : SDL_GetError()) << "\n";
        release();
#endif
        return false;
    }

    bool draw(Painter &ui, Layer &cache, float screenScale, const std::vector<board::Tile> &tiles,
              const std::vector<board::Contact> &units, float x, float y, float w, float h) {
        if (!ready() || units.size() > board::capacity || tiles.size() != board::cells)
            return false;
        auto &texture = cache.texture;
        auto &previous = cache.previous;
        auto &last = cache.last;
#ifdef TIDE_NATIVE
        // Size to physical pixels, with a small supersampling margin and
        // quantized steps to avoid reallocating on every window resize.
        const float px = screenScale * std::max(w / board::columns, h / board::rows);
        int density = std::clamp(int(ceilf(px * 1.15f / 4)) * 4, &cache == &tactical ? 24 : 8, 56);
#else
        (void)screenScale;
        int density = board::width / board::columns;
#endif
        bool resize = !texture || cache.width != board::columns * density;
        bool dirty = resize || units.size() != last.size() ||
                     std::memcmp(tiles.data(), previous.data(), tiles.size() * sizeof(board::Tile)) ||
                     (!units.empty() && std::memcmp(units.data(), last.data(), units.size() * sizeof(board::Contact)));
        if (dirty) {
            ui.flush();
            cache.width = board::columns * density;
            cache.height = board::rows * density;
            if (!texture)
                glGenTextures(1, &texture);
            glBindTexture(GL_TEXTURE_2D, texture);
            if (resize) {
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, cache.width, cache.height, 0, GL_RGBA,
                             GL_UNSIGNED_BYTE, nullptr);
            }
#ifdef TIDE_NATIVE
            const auto out = texture;
#else
            cache.pixels.resize(board::width * board::height * 4);
            auto *out = cache.pixels.data();
#endif
            if (!api->render(tiles.data(), units.data(), int(units.size()), out)) {
                std::cerr << "GPU map failed, using simple overlay: " << api->error() << "\n";
                release();
                glBindTexture(GL_TEXTURE_2D, 0);
                return false;
            }
#ifndef TIDE_NATIVE
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, cache.width, cache.height, GL_RGBA, GL_UNSIGNED_BYTE, out);
#endif
            glBindTexture(GL_TEXTURE_2D, 0);
            previous = tiles;
            last = units;
        }
        // The chart starts at the top. The portrait blit inverts V.
        ui.portrait(texture, x, y + h, w, -h, false);
        return true;
    }
};
