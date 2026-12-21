#pragma once
#include <array>
#include <atomic>
#include <filesystem>
#include <future>
#include <string>

namespace tide::updates {
namespace fs = std::filesystem;
using std::string;
inline constexpr char version[] = "2.0.0-alpha.15";
inline constexpr char publicKey[] = "68c060ffd7cff1bd76fe78f0aafffb27c78a627399ec26f4065c6ce6ab7f6cba";
inline constexpr char releases[] = "https://github.com/faisal0788/aurora/releases";
enum Package { Windows, Mac, Linux, Image, Unmanaged };
inline constexpr const char *names[] = {"Tideline-Windows-x64-Setup.exe", "Tideline-macOS-Universal.dmg",
                                        "Tideline-Linux-x86_64.run", "Tideline-x86_64.AppImage"};
struct Target {
    Package kind = Unmanaged;
    fs::path path;
};
struct Release {
    string number;
    std::array<string, 3> notes;
    uint64_t bytes = 0;
    string digest;
};
using Version = std::array<int, 5>;
Version parseVersion(const string &number);
Release parse(const string &manifest, Package kind);
Target locate(const fs::path &base);
bool verified(const fs::path &file, const Release &release);
enum class State { Idle, Checking, Current, Available, Downloading, Ready, Installing, Restart, Failed };
struct Status {
    State state = State::Idle;
    Release release;
    string error;
};

// Only the UI thread accesses status. Workers return a complete result and
// publish byte counts separately, so rendering never waits on a network call.
class Updater {
    Target target;
    Status status;
    std::atomic<bool> stop{false};
    std::atomic<uint64_t> bytes{0};
    fs::path cache;
    std::future<Status> job;
    void discard();

  public:
    ~Updater();
    void init(Target location);
    void check();
    void download();
    void install();
    void cancel();
    void poll();
    const Status &view() const { return status; }
    uint64_t progress() const { return bytes.load(); }
    Package package() const { return target.kind; }
};
} // namespace tide::updates
