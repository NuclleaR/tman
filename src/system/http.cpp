// Migrated from FBI (source/core/http.*), MIT, Copyright (C) 2015-2019 Steveice10.
#include "system/http.hpp"

#include <curl/curl.h>
#include <zlib.h>

#include <algorithm>
#include <array>
#include <cstring>
#include <format>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

#include "system/error.hpp"
#include "system/fs.hpp"
#include "system/handle.hpp"

namespace tman::sys {
namespace {

constexpr const char* kUserAgent =
    "Mozilla/5.0 (Nintendo 3DS; Mobile; rv:10.0) Gecko/20100101 tman/" TMAN_VERSION;
constexpr u32 kMaxRedirects = 50;
constexpr u32 kTimeoutSeconds = 15;
constexpr u64 kTimeoutNs = kTimeoutSeconds * 1'000'000'000ULL;
constexpr Result kTlsVerifyFailed = static_cast<Result>(0xD8A0A03C);

std::string resolve_redirect(const std::string& url, std::string_view target) {
    if (!target.starts_with('/')) {
        return std::string(target);
    }
    // The third slash ends the server part: https://www.example.com/
    const std::size_t scheme = url.find("://");
    const std::size_t path = scheme == std::string::npos ? std::string::npos : url.find('/', scheme + 3);
    return url.substr(0, path).append(target);
}

// One download through the system's http:C service.
class HttpContext {
public:
    HttpContext() = default;
    ~HttpContext() {
        if (compressed_) {
            inflateEnd(&inflate_);
        }
        close();
    }

    HttpContext(const HttpContext&) = delete;
    HttpContext& operator=(const HttpContext&) = delete;

    // Follows redirects.
    Result open(std::string url, HTTPC_RequestMethod method = HTTPC_METHOD_GET) {
        for (u32 redirects = 0; redirects < kMaxRedirects; redirects++) {
            Result result = request(url, method);
            u32 status = 0;
            if (R_FAILED(result) ||
                R_FAILED(result = httpcGetResponseStatusCodeTimeout(&http_, &status, kTimeoutNs))) {
                return result;
            }

            if (status != 301 && status != 302 && status != 303) {
                if (status != 200) {
                    return kHttpErrorBase + static_cast<Result>(status);
                }
                start_inflate();
                address_ = std::move(url);
                return 0;
            }

            std::array<char, kMaxUrlLength + 1> target{};
            if (R_FAILED(result = httpcGetResponseHeader(&http_, "Location", target.data(), target.size()))) {
                return result;
            }
            target.back() = '\0';
            close();
            url = resolve_redirect(url, target.data());
        }
        return kHttpTooManyRedirects;
    }

    // The last address, after the redirects.
    const std::string& address() const { return address_; }
    Result size(u32& bytes) { return httpcGetDownloadSizeState(&http_, nullptr, &bytes); }
    bool compressed() const { return compressed_; }

    // Fills the block. It is shorter only at the end of the data.
    Result read(std::span<u8> block, u32& bytes_read) {
        u32 start = 0;
        Result result = httpcGetDownloadSizeState(&http_, &start, nullptr);
        if (R_FAILED(result)) {
            return result;
        }

        result = compressed_ ? read_compressed(block, start, bytes_read) : read_plain(block, start, bytes_read);
        return result == static_cast<Result>(HTTPC_RESULTCODE_DOWNLOADPENDING) ? 0 : result;
    }

private:
    static bool pending_or_ok(Result result) {
        return R_SUCCEEDED(result) || result == static_cast<Result>(HTTPC_RESULTCODE_DOWNLOADPENDING);
    }

    Result request(const std::string& url, HTTPC_RequestMethod method) {
        Result result = httpcOpenContext(&http_, method, url.c_str(), 1);
        if (R_FAILED(result)) {
            return result;
        }
        open_ = true;

        if (R_SUCCEEDED(result = httpcSetSSLOpt(&http_, SSLCOPT_DisableVerify)) &&
            R_SUCCEEDED(result = httpcAddRequestHeaderField(&http_, "User-Agent", kUserAgent)) &&
            R_SUCCEEDED(result = httpcAddRequestHeaderField(&http_, "Accept-Encoding", "gzip, deflate")) &&
            R_SUCCEEDED(result = httpcSetKeepAlive(&http_, HTTPC_KEEPALIVE_ENABLED))) {
            result = httpcBeginRequest(&http_);
        }
        return result;
    }

    void close() {
        if (open_) {
            httpcCloseContext(&http_);
            open_ = false;
        }
    }

    void start_inflate() {
        std::array<char, 32> header{};
        if (R_FAILED(httpcGetResponseHeader(&http_, "Content-Encoding", header.data(), header.size()))) {
            return;
        }
        header.back() = '\0';
        const std::string_view encoding = header.data();
        if (encoding == "gzip") {
            compressed_ = inflateInit2(&inflate_, MAX_WBITS | 16) == Z_OK;
        } else if (encoding == "deflate") {
            compressed_ = inflateInit(&inflate_) == Z_OK;
        }
    }

    Result read_plain(std::span<u8> block, u32 start, u32& bytes_read) {
        Result result = HTTPC_RESULTCODE_DOWNLOADPENDING;
        bytes_read = 0;
        while (result == static_cast<Result>(HTTPC_RESULTCODE_DOWNLOADPENDING) && bytes_read < block.size()) {
            result = httpcReceiveDataTimeout(&http_, &block[bytes_read], block.size() - bytes_read, kTimeoutNs);
            if (pending_or_ok(result)) {
                u32 position = 0;
                const Result position_result = httpcGetDownloadSizeState(&http_, &position, nullptr);
                if (R_FAILED(position_result)) {
                    return position_result;
                }
                bytes_read = position - start;
            }
        }
        return result;
    }

    Result read_compressed(std::span<u8> block, u32 last_position, u32& bytes_read) {
        Result result = HTTPC_RESULTCODE_DOWNLOADPENDING;
        bytes_read = 0;
        while (!inflate_ended_ && bytes_read < block.size()) {
            if (buffered_ == 0) {
                if (result != static_cast<Result>(HTTPC_RESULTCODE_DOWNLOADPENDING)) {
                    break;
                }
                result = httpcReceiveDataTimeout(&http_, buffer_.data(), buffer_.size(), kTimeoutNs);
                if (!pending_or_ok(result)) {
                    break;
                }
                u32 position = 0;
                const Result position_result = httpcGetDownloadSizeState(&http_, &position, nullptr);
                if (R_FAILED(position_result)) {
                    return position_result;
                }
                buffered_ = position - last_position;
                last_position = position;
            }

            inflate_.next_in = buffer_.data();
            inflate_.avail_in = buffered_;
            inflate_.next_out = &block[bytes_read];
            inflate_.avail_out = block.size() - bytes_read;
            const int status = inflate(&inflate_, Z_SYNC_FLUSH);
            if (status != Z_OK && status != Z_STREAM_END && status != Z_BUF_ERROR) {
                return kBadData;
            }
            inflate_ended_ = status == Z_STREAM_END;

            std::memmove(buffer_.data(), buffer_.data() + (buffered_ - inflate_.avail_in), inflate_.avail_in);
            buffered_ = inflate_.avail_in;
            bytes_read = block.size() - inflate_.avail_out;
        }
        return result;
    }

    httpcContext http_{};
    bool open_ = false;
    std::string address_;

    bool compressed_ = false;
    bool inflate_ended_ = false;
    z_stream inflate_{};
    std::array<u8, 32 * 1024> buffer_;
    u32 buffered_ = 0;
};

Result check(const DownloadCallbacks& callbacks) {
    return callbacks.check_running ? callbacks.check_running() : 0;
}

void report(const DownloadCallbacks& callbacks, u64 total, u64 done) {
    if (callbacks.on_progress) {
        callbacks.on_progress(total, done);
    }
}

Result download_system(HttpContext& http, std::span<u8> block, const DownloadCallbacks& callbacks) {
    u32 size = 0;
    Result result = http.size(size);
    if (R_FAILED(result)) {
        return result;
    }
    report(callbacks, size, 0);

    // For compressed data, the size is the compressed one. The end is then a block that is not full.
    u64 done = 0;
    bool more = http.compressed() || size > 0;
    while (more) {
        u32 bytes_read = 0;
        if (R_FAILED(result = check(callbacks)) || R_FAILED(result = http.read(block, bytes_read))) {
            return result;
        }
        if (bytes_read == 0 && !http.compressed()) {
            // The data ended before its size.
            return kBadData;
        }
        if (bytes_read > 0 && R_FAILED(result = callbacks.on_data(block.first(bytes_read)))) {
            return result;
        }
        done += bytes_read;
        report(callbacks, http.compressed() ? 0 : size, done);
        more = http.compressed() ? bytes_read == block.size() : done < size;
    }
    return 0;
}

struct CurlTransfer {
    std::span<u8> block;
    const DownloadCallbacks& callbacks;
    std::size_t filled = 0;
    Result result = 0;
};

std::size_t on_curl_data(char* data, std::size_t size, std::size_t count, void* user) {
    CurlTransfer& transfer = *static_cast<CurlTransfer*>(user);

    std::size_t position = 0;
    const std::size_t available = size * count;
    while (R_SUCCEEDED(transfer.result) && position < available) {
        const std::size_t length = std::min(available - position, transfer.block.size() - transfer.filled);
        std::memcpy(&transfer.block[transfer.filled], data + position, length);
        transfer.filled += length;
        position += length;

        if (transfer.filled == transfer.block.size()) {
            transfer.result = transfer.callbacks.on_data(transfer.block);
            transfer.filled = 0;
        }
    }
    return R_SUCCEEDED(transfer.result) ? available : 0;
}

int on_curl_progress(void* user, curl_off_t total, curl_off_t done, curl_off_t, curl_off_t) {
    CurlTransfer& transfer = *static_cast<CurlTransfer*>(user);
    if (R_SUCCEEDED(transfer.result)) {
        transfer.result = check(transfer.callbacks);
    }
    if (R_FAILED(transfer.result)) {
        return 1;
    }
    report(transfer.callbacks, static_cast<u64>(total), static_cast<u64>(done));
    return 0;
}

using Curl = std::unique_ptr<CURL, decltype(&curl_easy_cleanup)>;

// With the options that all requests need. Can be null.
Curl make_curl(const std::string& url) {
    // Not safe in two threads at the same time, unlike the initialization of a static variable.
    static const CURLcode initialized = curl_global_init(CURL_GLOBAL_DEFAULT);

    Curl curl(initialized == CURLE_OK ? curl_easy_init() : nullptr, curl_easy_cleanup);
    if (curl != nullptr) {
        curl_easy_setopt(curl.get(), CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl.get(), CURLOPT_USERAGENT, kUserAgent);
        curl_easy_setopt(curl.get(), CURLOPT_CONNECTTIMEOUT, static_cast<long>(kTimeoutSeconds));
        curl_easy_setopt(curl.get(), CURLOPT_MAXREDIRS, static_cast<long>(kMaxRedirects));
        curl_easy_setopt(curl.get(), CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(curl.get(), CURLOPT_FAILONERROR, 1L);
        curl_easy_setopt(curl.get(), CURLOPT_SSL_VERIFYPEER, 0L);
        curl_easy_setopt(curl.get(), CURLOPT_HTTP_VERSION, static_cast<long>(CURL_HTTP_VERSION_2TLS));
        curl_easy_setopt(curl.get(), CURLOPT_NOPROGRESS, 0L);
        curl_easy_setopt(curl.get(), CURLOPT_XFERINFOFUNCTION, on_curl_progress);
    }
    return curl;
}

Result curl_result(CURL* curl, CURLcode code) {
    if (code == CURLE_OK) {
        return 0;
    }
    if (code == CURLE_HTTP_RETURNED_ERROR) {
        long status = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
        return kHttpErrorBase + static_cast<Result>(status);
    }
    return kCurlErrorBase + static_cast<Result>(code);
}

// For servers whose TLS version the system does not support.
Result download_curl(const std::string& url, std::span<u8> block, const DownloadCallbacks& callbacks) {
    const Curl curl = make_curl(url);
    if (curl == nullptr) {
        return kCurlInitFailed;
    }

    CurlTransfer transfer{block, callbacks};
    curl_easy_setopt(curl.get(), CURLOPT_BUFFERSIZE, static_cast<long>(block.size()));
    curl_easy_setopt(curl.get(), CURLOPT_ACCEPT_ENCODING, "");
    curl_easy_setopt(curl.get(), CURLOPT_WRITEFUNCTION, on_curl_data);
    curl_easy_setopt(curl.get(), CURLOPT_WRITEDATA, &transfer);
    curl_easy_setopt(curl.get(), CURLOPT_XFERINFODATA, &transfer);

    const CURLcode code = curl_easy_perform(curl.get());
    if (code == CURLE_OK && transfer.filled != 0) {
        transfer.result = callbacks.on_data(block.first(transfer.filled));
    }
    return R_FAILED(transfer.result) ? transfer.result : curl_result(curl.get(), code);
}

Result find_target_curl(const std::string& url, std::string& target, const DownloadCallbacks& callbacks) {
    const Curl curl = make_curl(url);
    if (curl == nullptr) {
        return kCurlInitFailed;
    }

    CurlTransfer transfer{{}, callbacks};
    curl_easy_setopt(curl.get(), CURLOPT_NOBODY, 1L);
    curl_easy_setopt(curl.get(), CURLOPT_XFERINFODATA, &transfer);

    const CURLcode code = curl_easy_perform(curl.get());
    if (R_FAILED(transfer.result) || code != CURLE_OK) {
        return R_FAILED(transfer.result) ? transfer.result : curl_result(curl.get(), code);
    }
    const char* address = nullptr;
    curl_easy_getinfo(curl.get(), CURLINFO_EFFECTIVE_URL, &address);
    target = address != nullptr ? address : "";
    return 0;
}

using Seed = std::array<u8, 16>;

Result read_seed_file(u64 title_id, Seed& seed) {
    const Utf16Path path(std::format("/fbi/seed/{:016X}.dat", title_id));
    File file;
    const Result result = FSUSER_OpenFileDirectly(file.out(), ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, ""), path.get(),
                                                  FS_OPEN_READ, 0);
    if (R_FAILED(result)) {
        return result;
    }
    u32 bytes_read = 0;
    return FSFILE_Read(file.get(), &bytes_read, 0, seed.data(), seed.size());
}

Result download_seed(u64 title_id, Seed& seed) {
    static constexpr std::array<const char*, 7> kCountries = {"JP", "US", "GB", "GB", "HK", "KR", "TW"};

    u8 region = CFG_REGION_USA;
    CFGU_SecureInfoGetRegion(&region);
    if (region >= kCountries.size()) {
        return kOutOfRange;
    }

    std::size_t filled = 0;
    DownloadCallbacks callbacks;
    callbacks.on_data = [&](std::span<const u8> block) -> Result {
        const std::size_t length = std::min(block.size(), seed.size() - filled);
        std::copy_n(block.begin(), length, seed.begin() + filled);
        filled += length;
        return 0;
    };

    const std::string url = std::format("https://kagiya-ctr.cdn.nintendo.net/title/0x{:016X}/ext_key?country={}",
                                        title_id, kCountries[region]);
    const Result result = download(url, seed.size(), callbacks);
    return R_SUCCEEDED(result) && filled != seed.size() ? kBadData : result;
}

// Not in libctru.
Result add_seed(u64 title_id, const Seed& seed) {
    u32* command = getThreadCommandBuffer();
    command[0] = 0x087A0180;
    command[1] = static_cast<u32>(title_id);
    command[2] = static_cast<u32>(title_id >> 32);
    std::memcpy(&command[3], seed.data(), seed.size());

    const Result result = svcSendSyncRequest(*fsGetSessionHandle());
    return R_FAILED(result) ? result : static_cast<Result>(command[1]);
}

}  // namespace

Result download(const std::string& url, u32 block_size, const DownloadCallbacks& callbacks) {
    std::vector<u8> block(block_size);
    {
        const auto http = std::make_unique<HttpContext>();
        const Result result = http->open(url);
        if (R_SUCCEEDED(result)) {
            return download_system(*http, block, callbacks);
        }
        if (result != kTlsVerifyFailed) {
            return result;
        }
    }
    return download_curl(url, block, callbacks);
}

Result find_redirect_target(const std::string& url, std::string& target, const std::function<Result()>& check_running) {
    {
        const auto http = std::make_unique<HttpContext>();
        const Result result = http->open(url, HTTPC_METHOD_HEAD);
        if (R_SUCCEEDED(result)) {
            target = http->address();
        }
        if (result != kTlsVerifyFailed) {
            return result;
        }
    }
    return find_target_curl(url, target, {.on_data = {}, .check_running = check_running, .on_progress = {}});
}

Result install_seed(u64 title_id) {
    Seed seed{};
    Result result = read_seed_file(title_id, seed);
    if (R_FAILED(result)) {
        result = download_seed(title_id, seed);
    }
    return R_SUCCEEDED(result) ? add_seed(title_id, seed) : result;
}

}  // namespace tman::sys
