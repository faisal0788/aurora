#include "update_platform.hpp"
#include <cstdlib>
#include <fstream>
#include <vector>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <cstdio>
#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#ifdef __APPLE__
#include <crt_externs.h>
#endif
#endif

namespace tide::updates {
Target locate(const fs::path &base) {
    try {
        auto root = fs::canonical(base);
#ifdef _WIN32
        if (fs::is_regular_file(root / "Uninstall.exe") && fs::is_regular_file(root / "tideline.exe"))
            return {Windows, root};
#elif defined(__APPLE__)
        auto app = root.parent_path().parent_path();
        if ((root.filename() == "Resources" || root.filename() == "MacOS") &&
            root.parent_path().filename() == "Contents" && app.extension() == ".app" &&
            fs::is_regular_file(app / "Contents/MacOS/tideline") && app.string().find("/Volumes/") != 0 &&
            app.string().find("/AppTranslocation/") == string::npos)
            return {Mac, app};
#else
        if (fs::is_regular_file(root / ".tideline-2") && fs::is_regular_file(root / "AppRun") &&
            fs::is_regular_file(root / "tideline") && root != root.root_path())
            return {Linux, root};
        auto image = std::getenv("APPIMAGE"), dir = std::getenv("APPDIR");
        if (image && dir && fs::equivalent(root, dir) && fs::is_regular_file(image)) {
            std::ifstream file(image, std::ios::binary);
            char magic[11];
            if (file.read(magic, sizeof(magic)) && magic[8] == 'A' && magic[9] == 'I' && magic[10] == 2)
                return {Image, fs::canonical(image)};
        }
#endif
    } catch (const fs::filesystem_error &) {
    }
    return {};
}

#ifdef _WIN32
void apply(const Target &target, const fs::path &file) {
    if (target.kind != Windows || locate(target.path).kind != Windows)
        throw Error("Open the installed game to apply this update.");
    // NSIS requires the unquoted /D= argument last, including for paths with spaces.
    std::wstring args = L"\"" + file.wstring() + L"\" /S /TIDEUPDATE=" +
                        std::to_wstring(GetCurrentProcessId()) + L" /D=" + target.path.wstring();
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION proc{};
    if (!CreateProcessW(file.c_str(), args.data(), nullptr, nullptr, FALSE, 0, nullptr,
                        file.parent_path().c_str(), &startup, &proc))
        throw Error("Windows could not open Setup. Try the manual installer.");
    CloseHandle(proc.hThread);
    CloseHandle(proc.hProcess);
}
#else
namespace {
bool run(std::vector<string> args, bool wait = true) {
    std::vector<char *> argv;
    for (auto &s : args)
        argv.push_back(s.data());
    argv.push_back(nullptr);
#ifdef __APPLE__
    char **env = *_NSGetEnviron();
#else
    char **env = environ;
#endif
    std::vector<char *> clean;
    for (; *env; ++env) {
        string item = *env;
        auto name = item.substr(0, item.find('='));
        if (name != "APPDIR" && name != "APPIMAGE" && name != "LD_LIBRARY_PATH" && name != "ARGV0" &&
            name != "OWD" && name != "URUNTIME" && name != "URUNTIME_DIR")
            clean.push_back(*env);
    }
    clean.push_back(nullptr);
    pid_t pid = 0;
    if (posix_spawn(&pid, argv[0], nullptr, nullptr, argv.data(), clean.data()))
        return false;
    if (!wait)
        return true;
    int code = 0;
    while (waitpid(pid, &code, 0) < 0)
        if (errno != EINTR)
            return false;
    return WIFEXITED(code) && WEXITSTATUS(code) == 0;
}
struct Staging {
    fs::path dir;
    explicit Staging(const fs::path &parent) {
        string pattern = (parent / ".tideline-update-XXXXXX").string();
        if (!mkdtemp(pattern.data()))
            throw Error("Install folder is read-only. Use the manual download.");
        dir = pattern;
    }
    ~Staging() {
        if (!dir.empty()) {
            std::error_code ec;
            fs::remove_all(dir, ec);
        }
    }
};
bool exchange(const fs::path &a, const fs::path &b) {
#ifdef __APPLE__
    return renamex_np(a.c_str(), b.c_str(), RENAME_SWAP) == 0;
#else
    return renameat2(AT_FDCWD, a.c_str(), AT_FDCWD, b.c_str(), RENAME_EXCHANGE) == 0;
#endif
}
#ifdef __APPLE__
void stageApp(const fs::path &file, const fs::path &next) {
    // Keep the mount outside the recursively removed staging directory.
    auto mount = file.parent_path() / "volume";
    fs::create_directory(mount);
    if (!run({"/usr/bin/hdiutil", "attach", "-quiet", "-readonly", "-nobrowse", "-mountpoint", mount, file}))
        throw Error("macOS could not mount the disk image.");
    bool copied = run({"/usr/bin/ditto", mount / "Aurora Tideline.app", next});
    if (!run({"/usr/bin/hdiutil", "detach", "-quiet", mount}) || !copied ||
        !run({"/usr/bin/codesign", "--verify", "--deep", "--strict", "--all-architectures", next}))
        throw Error("macOS could not verify the updated app.");
}
#else
// Keep files added by the player. Do not traverse links or write through them.
void preserveExtras(const fs::path &root, const fs::path &next) {
    for (const auto &entry : fs::recursive_directory_iterator(root)) {
        auto dest = next / entry.path().lexically_relative(root);
        if (!fs::exists(fs::symlink_status(dest))) {
            if (entry.is_symlink())
                fs::copy_symlink(entry.path(), dest);
            else if (entry.is_directory())
                fs::create_directory(dest, entry.path());
            else if (entry.is_regular_file())
                fs::create_hard_link(entry.path(), dest);
            else
                throw Error("Special files in game folder. Use the manual installer.");
        } else if (entry.is_symlink() || entry.is_directory() != fs::is_directory(dest))
            throw Error("Custom files conflict with the update. Use the manual installer.");
    }
}
#endif
} // namespace
void apply(const Target &target, const fs::path &file) {
    const auto &old = target.path;
    if (!old.is_absolute() || old == old.root_path() || fs::is_symlink(old))
        throw Error("Could not identify the installation.");
    Staging staging(old.parent_path());
    auto next = staging.dir / old.filename();
    std::vector<string> launch;
#ifdef __APPLE__
    if (target.kind != Mac || locate(old / "Contents/Resources").path != old)
        throw Error("Move the game to Applications before updating.");
    stageApp(file, next);
    launch = {"/usr/bin/open", "-n", old};
#else
    if (target.kind == Image && fs::is_regular_file(old)) {
        fs::copy_file(file, next);
        fs::permissions(next, fs::status(old).permissions() & fs::perms::mask &
                                  ~(fs::perms::set_uid | fs::perms::set_gid | fs::perms::sticky_bit));
        launch = {old};
    } else if (target.kind == Linux && locate(old).kind == Linux) {
        if (!run({"/bin/sh", file, "--stage", "--prefix", next}) || locate(next).kind != Linux)
            throw Error("Could not extract the update. Check free space and permissions.");
        preserveExtras(old, next);
        launch = {old / "AppRun"};
    } else
        throw Error("Open the installed game to apply this update.");
#endif
    // The new copy is complete before changing the old path. Only a single
    // same-volume exchange is allowed. Do not fall back to deleting the game.
    if (!exchange(old, next))
        throw Error("Cannot replace this installation. Use the manual download.");
    if (!run(launch, false)) {
        if (!exchange(old, next))
            staging.dir.clear(); // retain both copies for recovery
        throw Error("Could not restart Tideline. Reopen it manually.");
    }
}
#endif
} // namespace tide::updates
