#include "monocypher-ed25519.h"
#include "update_platform.hpp"
#include <algorithm>
#include <charconv>
#include <chrono>
#include <fstream>
#include <random>
#include <sstream>

namespace tide::updates {
namespace {
constexpr char feed[] =
    "https://raw.githubusercontent.com/faisal0788/aurora/main/engine2/updates/channel-v1.txt";
constexpr size_t maxManifest = 4096;
constexpr uint64_t maxPackage = 2ull * 1024 * 1024 * 1024;
constexpr char hex[] = "0123456789abcdef";
void require(bool condition) {
    if (!condition)
        throw Error("The release information could not be verified.");
}
template <size_t N> std::array<uint8_t, N> decode(const string &s) {
    require(s.size() == 2 * N);
    std::array<uint8_t, N> data{};
    for (size_t i = 0; i < 2 * N; ++i) {
        auto p = std::find(hex, hex + 16, s[i]);
        require(p != hex + 16);
        data[i / 2] = uint8_t(data[i / 2] * 16 + (p - hex));
    }
    return data;
}
uint64_t decimal(const string &s, uint64_t limit) {
    uint64_t n = 0;
    auto result = std::from_chars(s.data(), s.data() + s.size(), n);
    require(result.ec == std::errc{} && result.ptr == s.data() + s.size() && n <= limit &&
            s == std::to_string(n));
    return n;
}
fs::path privateDir() {
    std::random_device random;
    for (int i = 0; i < 8; ++i) {
        auto p = fs::temp_directory_path() /
                 ("tideline-" + std::to_string(random()) + "-" + std::to_string(random()));
        if (fs::create_directory(p)) {
#ifndef _WIN32
            fs::permissions(p, fs::perms::owner_all);
#endif
            return p;
        }
    }
    throw Error("Could not create an update folder.");
}
} // namespace

// Only canonical Tideline versions can be interpolated into a download URL.
// Compare numeric components, including the prerelease counter (10 > 9).
Version parseVersion(const string &number) {
    Version result{};
    auto dash = number.find('-');
    string core = number.substr(0, dash);
    for (int i = 0; i < 3; ++i) {
        auto dot = core.find('.');
        require((dot == string::npos) == (i == 2));
        result[i] = int(decimal(core.substr(0, dot), 999999));
        if (i != 2)
            core.erase(0, dot + 1);
    }
    if (dash == string::npos)
        result[3] = 3;
    else {
        string suffix = number.substr(dash + 1);
        const string stages[] = {"alpha.", "beta.", "rc."};
        for (int i = 0; i < 3; ++i)
            if (suffix.find(stages[i]) == 0) {
                result[3] = i;
                result[4] = int(decimal(suffix.substr(stages[i].size()), 999999));
            }
        require(result[4] > 0);
    }
    require(result[0] >= 2);
    return result;
}

Release parse(const string &manifest, Package kind) {
    require(manifest.size() > 129 && manifest.size() <= maxManifest && manifest[128] == '\n' &&
            manifest.back() == '\n');
    const auto signature = decode<64>(manifest.substr(0, 128));
    const auto key = decode<32>(publicKey);
    const string body = manifest.substr(129);
    require(crypto_ed25519_check(signature.data(), key.data(), reinterpret_cast<const uint8_t *>(body.data()),
                                 body.size()) == 0);
    std::istringstream input(body);
    string line;
    require(std::getline(input, line) && line == "tideline-v1");
    Release r;
    require(bool(std::getline(input, r.number)));
    parseVersion(r.number);
    for (auto &note : r.notes) {
        require(std::getline(input, note) && !note.empty() && note.size() <= 72);
        for (unsigned char c : note)
            require(c >= 32 && c <= 126);
    }
    for (int i = 0; i < 4; ++i) {
        require(bool(std::getline(input, line)));
        std::istringstream row(line);
        string name, size, digest, extra;
        require((row >> name >> size >> digest) && name == names[i] && !(row >> extra));
        auto bytes = decimal(size, maxPackage);
        require(bytes > 0);
        decode<64>(digest);
        if (kind == i) {
            r.bytes = bytes;
            r.digest = digest;
        }
    }
    require(!std::getline(input, line));
    return r;
}
bool verified(const fs::path &file, const Release &r) {
    if (!fs::is_regular_file(fs::symlink_status(file)) || !r.bytes || fs::file_size(file) != r.bytes)
        return false;
    std::ifstream input(file, std::ios::binary);
    std::array<uint8_t, 65536> buffer;
    crypto_sha512_ctx context;
    crypto_sha512_init(&context);
    while (input.read(reinterpret_cast<char *>(buffer.data()), buffer.size()) || input.gcount())
        crypto_sha512_update(&context, buffer.data(), size_t(input.gcount()));
    std::array<uint8_t, 64> hash;
    crypto_sha512_final(&context, hash.data());
    return input.eof() && !input.bad() && hash == decode<64>(r.digest);
}

Updater::~Updater() {
    stop = true;
    if (job.valid())
        job.wait();
    discard();
}
void Updater::discard() {
    if (!cache.empty()) {
        std::error_code ec;
        fs::remove_all(cache, ec);
        cache.clear();
    }
}
void Updater::init(Target location) { target = std::move(location); }
void Updater::check() {
    if (job.valid() || status.state == State::Ready || status.state == State::Restart)
        return;
    stop = false;
    status = {State::Checking, {}, {}};
    job = std::async(std::launch::async, [this] {
        string data;
        fetch(
            feed,
            [&](const char *p, size_t n) {
                if (n > maxManifest - data.size())
                    return false;
                data.append(p, n);
                return true;
            },
            stop, true);
        auto r = parse(data, target.kind);
        auto state = parseVersion(r.number) > parseVersion(version) ? State::Available : State::Current;
        return Status{state, r, {}};
    });
}
void Updater::download() {
    if (job.valid() || status.state != State::Available || target.kind == Unmanaged)
        return;
    stop = false;
    bytes = 0;
    status.state = State::Downloading;
    job = std::async(std::launch::async, [this, r = status.release] {
        cache = privateDir();
        auto file = cache / names[target.kind];
        std::ofstream out(file, std::ios::binary);
        if (!out)
            throw Error("Cannot save the package. Check disk space and permissions.");
        const string url = string(releases) + "/download/v" + r.number + "/" + names[target.kind];
        fetch(
            url,
            [&](const char *p, size_t n) {
                if (n > r.bytes - bytes.load() || !out.write(p, n))
                    return false;
                bytes += n;
                return true;
            },
            stop, false);
        out.close();
        if (!out || !verified(file, r))
            throw Error("Package verification failed. Your game is unchanged.");
        return Status{State::Ready, r, {}};
    });
}
void Updater::install() {
    if (job.valid() || status.state != State::Ready || target.kind == Unmanaged)
        return;
    status.state = State::Installing;
    job = std::async(std::launch::async, [this, r = status.release] {
        auto file = cache / names[target.kind];
        if (!verified(file, r))
            throw Error("Package verification failed. Your game is unchanged.");
        apply(target, file);
#ifdef _WIN32
        // Setup must remain available after the game exits.
        cache.clear();
#endif
        return Status{State::Restart, r, {}};
    });
}
void Updater::cancel() {
    if (status.state == State::Checking || status.state == State::Downloading)
        stop = true;
}
void Updater::poll() {
    if (!job.valid() || job.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
        return;
    try {
        auto next = job.get();
        if (!stop)
            status = std::move(next);
    } catch (const Error &e) {
        if (!stop)
            status = {State::Failed, {}, e.what()};
    } catch (const std::exception &) {
        if (!stop)
            status = {State::Failed, {}, "Cannot finish the update. Check disk space and permissions."};
    }
    if (stop)
        status.state = status.state == State::Downloading ? State::Available : State::Idle;
    if (status.state != State::Ready)
        discard();
}
} // namespace tide::updates
