#pragma once
#include "updates.hpp"
#include <functional>
#include <stdexcept>

namespace tide::updates {
struct Error : std::runtime_error {
    using std::runtime_error::runtime_error;
};
using Sink = std::function<bool(const char *, size_t)>;
void fetch(const string &url, const Sink &sink, const std::atomic<bool> &stop, bool small);
void apply(const Target &target, const fs::path &file);
} // namespace tide::updates
