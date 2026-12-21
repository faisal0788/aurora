#include "update_platform.hpp"
#include <memory>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winhttp.h>
#else
#include <curl/curl.h>
#endif

namespace tide::updates {
namespace {
void ensure(bool ok) {
    if (!ok)
        throw Error("Could not reach GitHub. Check your connection and retry.");
}
} // namespace
#ifdef _WIN32
void fetch(const string &url, const Sink &sink, const std::atomic<bool> &stop, bool small) {
    using Handle = std::unique_ptr<void, decltype(&WinHttpCloseHandle)>;
    // Only the two hardcoded ASCII endpoints and canonical release identifiers enter here.
    ensure(url.find("https://") == 0);
    auto split = url.find('/', 8);
    std::wstring wide(url.begin(), url.end());
    auto host = wide.substr(8, split - 8);
    Handle session(WinHttpOpen(L"Tideline/2", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME,
                               WINHTTP_NO_PROXY_BYPASS, 0),
                   WinHttpCloseHandle);
    ensure(session && WinHttpSetTimeouts(session.get(), 5000, 6000, 8000, small ? 8000 : 15000));
    Handle site(WinHttpConnect(session.get(), host.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0),
                WinHttpCloseHandle);
    ensure(site != nullptr);
    Handle req(WinHttpOpenRequest(site.get(), L"GET", wide.c_str() + split, nullptr, WINHTTP_NO_REFERER,
                                  WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE | WINHTTP_FLAG_REFRESH),
               WinHttpCloseHandle);
    ensure(req != nullptr);
    // The WinHTTP default redirect policy disallows HTTPS to HTTP.
    ensure(
        !stop &&
        WinHttpSendRequest(req.get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
        WinHttpReceiveResponse(req.get(), nullptr));
    DWORD code = 0, size = sizeof(code);
    ensure(WinHttpQueryHeaders(req.get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                               WINHTTP_HEADER_NAME_BY_INDEX, &code, &size, WINHTTP_NO_HEADER_INDEX) &&
           code == 200);
    char buf[65536];
    while (!stop) {
        DWORD n = 0;
        ensure(WinHttpReadData(req.get(), buf, sizeof(buf), &n));
        if (!n)
            break;
        if (!sink(buf, n))
            throw Error("Download stopped. Check free space and try again.");
    }
}
#else
namespace {
struct Transfer {
    const Sink &sink;
    const std::atomic<bool> &stop;
};
size_t receive(char *buf, size_t size, size_t count, void *data) noexcept {
    auto &t = *static_cast<Transfer *>(data);
    try {
        if (!t.stop && t.sink(buf, size * count))
            return size * count;
    } catch (...) {
    }
    return 0;
}
int progress(void *data, curl_off_t, curl_off_t, curl_off_t, curl_off_t) {
    return static_cast<Transfer *>(data)->stop ? 1 : 0;
}
} // namespace
void fetch(const string &url, const Sink &sink, const std::atomic<bool> &stop, bool small) {
    static const auto initialized = curl_global_init(CURL_GLOBAL_DEFAULT);
    ensure(initialized == CURLE_OK);
    std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> handle(curl_easy_init(), curl_easy_cleanup);
    auto h = handle.get();
    ensure(h != nullptr);
    Transfer t{sink, stop};
    curl_easy_setopt(h, CURLOPT_URL, url.c_str());
    curl_easy_setopt(h, CURLOPT_USERAGENT, "Tideline/2");
    curl_easy_setopt(h, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(h, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(h, CURLOPT_MAXREDIRS, 5L);
    // macOS 11 can ship an older libcurl than the build SDK.
#if LIBCURL_VERSION_NUM >= 0x075500 && !defined(__APPLE__)
    ensure(curl_easy_setopt(h, CURLOPT_REDIR_PROTOCOLS_STR, "https") == CURLE_OK);
#else
    ensure(curl_easy_setopt(h, CURLOPT_REDIR_PROTOCOLS, long(CURLPROTO_HTTPS)) == CURLE_OK);
#endif
    curl_easy_setopt(h, CURLOPT_CONNECTTIMEOUT, 6L);
    curl_easy_setopt(h, CURLOPT_TIMEOUT, small ? 12L : 1800L);
    curl_easy_setopt(h, CURLOPT_LOW_SPEED_LIMIT, 128L);
    curl_easy_setopt(h, CURLOPT_LOW_SPEED_TIME, 20L);
    curl_easy_setopt(h, CURLOPT_FAILONERROR, 1L);
    curl_easy_setopt(h, CURLOPT_WRITEFUNCTION, receive);
    curl_easy_setopt(h, CURLOPT_WRITEDATA, &t);
    curl_easy_setopt(h, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(h, CURLOPT_XFERINFOFUNCTION, progress);
    curl_easy_setopt(h, CURLOPT_XFERINFODATA, &t);
    long status = 0;
    auto result = curl_easy_perform(h);
    if (result == CURLE_WRITE_ERROR)
        throw Error("Download stopped. Check free space and try again.");
    ensure(result == CURLE_OK && curl_easy_getinfo(h, CURLINFO_RESPONSE_CODE, &status) == CURLE_OK &&
           status == 200);
}
#endif
} // namespace tide::updates
