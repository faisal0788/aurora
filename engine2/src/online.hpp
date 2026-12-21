#pragma once

#include <sstream>
#include <SDL3/SDL.h>
#include "net.hpp"
#include <filesystem>
#include <stdexcept>

// The transport runs as an internal game component. Private anonymous pipes
// keep seat credentials off command lines, environment variables and ports.
namespace tide {
struct OnlinePipe : ClientStream {
    SDL_Process *child = nullptr;
    SDL_IOStream *input = nullptr, *output = nullptr;
    OnlinePipe(const std::filesystem::path &base, const std::string &room) {
        namespace fs = std::filesystem;
#ifdef _WIN32
        auto path = base / "tideline-network.exe";
#else
        auto path = base / "tideline-network";
#ifdef __APPLE__
        if (!fs::is_regular_file(path))
            path = base / ".." / "MacOS" / "tideline-network";
#endif
#endif
        if (!fs::is_regular_file(path))
            throw std::runtime_error("Online play needs the complete Tideline installer.");
        auto exe = path.u8string();
        const char *args[] = {exe.c_str(), nullptr};
        child = SDL_CreateProcess(args, true);
        if (!child)
            throw std::runtime_error("Could not start online play.");
        input = SDL_GetProcessInput(child);
        output = SDL_GetProcessOutput(child);
        if (!input || !output || !write(room + "\n")) {
            close();
            throw std::runtime_error("Could not connect to the online service.");
        }
    }
    void close() {
        if (!child)
            return;
        if (input)
            SDL_CloseIO(input);
        if (!SDL_WaitProcess(child, false, nullptr))
            SDL_KillProcess(child, true);
        SDL_DestroyProcess(child);
        child = nullptr;
    }
    ~OnlinePipe() override { close(); }
    int read(char *data, int size) override {
        size_t n = SDL_ReadIO(output, data, size);
        if (n)
            return static_cast<int>(n);
        return SDL_GetIOStatus(output) == SDL_IO_STATUS_NOT_READY ? 0 : -1;
    }
    bool write(const std::string &text) override {
        return SDL_WriteIO(input, text.data(), text.size()) == text.size();
    }
};

struct RoomBrowser {
    std::unique_ptr<OnlinePipe> request;
    int players[3]{}, busy[3]{}, latency = -1;
    float next = 0, started = 0;
    std::string buffer;
    void poll(const std::filesystem::path &base, float now) {
        if (!request) {
            if (now < next)
                return;
            started = now;
            buffer.clear();
            try {
                request = std::make_unique<OnlinePipe>(base, "list");
            } catch (const std::runtime_error &) {
                latency = -2;
                next = now + 10;
                return;
            }
        }
        char data[128];
        int n = request->read(data, sizeof data);
        if (n > 0)
            buffer.append(data, n);
        if (n >= 0 && buffer.size() < 128 && buffer.find('\n') == std::string::npos && now - started < 7)
            return;
        std::istringstream in(buffer);
        std::string status;
        int delay;
        latency = -2;
        if (in >> status >> delay >> players[0] >> busy[0] >> players[1] >> busy[1] >> players[2] >>
                busy[2] &&
            status == "ROOMS")
            latency = delay;
        request.reset();
        next = now + 5;
    }
};
} // namespace tide
