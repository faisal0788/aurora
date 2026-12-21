#include "updates.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace tide::updates;
void check(bool result, const char *detail) {
    if (!result)
        throw std::runtime_error(detail);
}
template <class Test> void reject(Test test) {
    try {
        test();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Invalid update accepted");
}
int main(int argc, char **argv) {
    check(parseVersion("2.0.0-alpha.10") > parseVersion("2.0.0-alpha.9"), "Numeric alpha order");
    check(parseVersion("2.0.0") > parseVersion("2.0.0-rc.15"), "Stable order");
    check(parseVersion("2.0.1-beta.1") > parseVersion("2.0.0"), "Patch order");
    check(parseVersion("2.0.0-beta.2") > parseVersion("2.0.0-alpha.32"), "Beta order");
    for (auto bad : {"2", "2.0", "2.0.0-alpha.0", "2.0.0-alpha.02", "2.0.0-alpha.1/../x", "1.0.0",
                     "2.0.0-preview.4", "v2.0.0", "2.0.0.0", "2.0.0-rc.200000000000"})
        reject([&] { parseVersion(bad); });
    Release r{};
    r.bytes = 3;
    r.digest = "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a"
               "2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f";
    auto sample = fs::current_path() / (argc == 1 ? "update-test.tmp" : "signed-channel-test.tmp");
    if (fs::exists(sample))
        throw std::runtime_error("Test path in use");
    std::ofstream(sample, std::ios::binary) << "abc";
    check(verified(sample, r), "Correct package");
    std::ofstream(sample, std::ios::binary) << "xyz";
    check(!verified(sample, r), "Changed package bytes");
    std::ofstream(sample, std::ios::binary) << "ab";
    check(!verified(sample, r), "Truncated package");
    fs::remove(sample);
    check(!verified(sample, r), "Missing package");
    reject([] { parse(string(8000, 'a'), Windows); });
    if (argc >= 2) {
        std::ifstream in(fs::u8path(argv[1]), std::ios::binary);
        string body((std::istreambuf_iterator<char>(in)), {});
        for (int i = 0; i < 4; ++i) {
            auto release = parse(body, Package(i));
            check((argc != 3 || release.number == version) && release.bytes > 0 &&
                      release.digest.size() == 128,
                  "Wrong package");
            if (argc == 3)
                check(verified(fs::u8path(argv[2]) / names[i], release), "Release artifact mismatch");
        }
        auto changed = body;
        changed[0] = changed[0] == '0' ? '1' : '0';
        reject([&] { parse(changed, Mac); });
        changed = body;
        changed[changed.size() - 3] ^= 1;
        reject([&] { parse(changed, Image); });
        reject([&] { parse(body.substr(0, body.size() - 1), Linux); });
    }
    std::cout << "PASS versions, package integrity and release validation\n";
}
