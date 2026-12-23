#include "update/update_check.hpp"

#include <format>
#include <string_view>
#include <utility>

#include "system/error.hpp"
#include "system/http.hpp"
#include "system/network.hpp"

namespace tman::update {
namespace {

constexpr const char* kProjectUrl = "https://github.com/NuclleaR/tman";

}  // namespace

std::string release_file(const sys::Version& version, const char* name) {
    return std::format("{}/releases/download/v{}/{}", kProjectUrl, sys::to_text(version), name);
}

void UpdateCheck::start(bool at_app_start) {
    if (state_ != State::Checking) {
        state_ = State::Checking;
        at_app_start_ = at_app_start;
        waiting_for_wifi_ = true;
    }
}

void UpdateCheck::update() {
    if (state_ != State::Checking) {
        return;
    }

    if (waiting_for_wifi_) {
        const sys::WifiState wifi = sys::wifi_state();
        waiting_for_wifi_ = wifi == sys::WifiState::Connecting;
        if (wifi == sys::WifiState::Connected) {
            start_worker();
        } else if (wifi == sys::WifiState::Disconnected) {
            if (at_app_start_) {
                state_ = State::NotChecked;
            } else {
                fail("No Wi-Fi connection.");
            }
        }
        return;
    }

    if (worker_.running()) {
        return;
    }
    if (R_FAILED(worker_.result())) {
        fail(worker_.result() == sys::kParseFailed ? "The newest release has no valid version."
                                                   : sys::describe(worker_.result()));
    } else if (newest_ && *newest_ > sys::app_version()) {
        version_ = *newest_;
        state_ = State::Available;
    } else {
        state_ = State::Latest;
    }
}

void UpdateCheck::fail(std::string reason) {
    error_ = std::move(reason);
    state_ = State::Failed;
}

void UpdateCheck::start_worker() {
    // A failed start leaves its result in the worker, where update() finds it.
    worker_.start([this](sys::Worker& worker) { return find_newest(worker); }, sys::Worker::kBackgroundPriority);
}

Result UpdateCheck::find_newest(const sys::Worker& worker) {
    constexpr std::string_view kReleases = "/releases";
    constexpr std::string_view kTag = "/releases/tag/";

    newest_.reset();
    std::string address;
    const Result result = sys::find_redirect_target(std::format("{}/releases/latest", kProjectUrl), address,
                                                    [&]() -> Result { return worker.cancelled() ? sys::kCancelled : 0; });
    if (R_FAILED(result)) {
        return result;
    }

    // Without a release, the server goes to the list of releases.
    if (address.ends_with(kReleases)) {
        return 0;
    }
    const std::size_t tag = address.rfind(kTag);
    if (tag != std::string::npos) {
        newest_ = sys::parse_tag(std::string_view(address).substr(tag + kTag.size()));
    }
    return newest_ ? 0 : sys::kParseFailed;
}

}  // namespace tman::update
