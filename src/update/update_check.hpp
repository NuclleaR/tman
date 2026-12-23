#pragma once

#include <3ds.h>

#include <optional>
#include <string>

#include "system/task.hpp"
#include "system/version.hpp"

namespace tman::update {

// Address of a file in the release of a version.
std::string release_file(const sys::Version& version, const char* name);

// Looks for a newer release in the background. The addresses are in contracts/release.md.
class UpdateCheck {
public:
    enum class State { NotChecked, Checking, Latest, Available, Failed };

    // Without Wi-Fi, a check at the start of the app waits for it in the state NotChecked, and another check fails.
    // Does nothing during a check.
    void start(bool at_app_start = false);
    // Call once per frame on the main thread.
    void update();

    State state() const { return state_; }
    // The newer version, when the state is Available.
    const sys::Version& version() const { return version_; }
    // The reason, when the state is Failed.
    const std::string& error() const { return error_; }

private:
    void wait_for_wifi();
    void fail(std::string reason);
    void start_worker();
    // Runs in the worker.
    Result find_newest(const sys::Worker& worker);

    State state_ = State::NotChecked;
    sys::Version version_;
    std::string error_;
    bool at_app_start_ = false;
    bool waiting_for_wifi_ = false;

    // Written by the worker, and read when it is not running. Empty when nothing is published.
    std::optional<sys::Version> newest_;

    // Last member: its destructor stops the thread that uses the others.
    sys::Worker worker_;
};

}  // namespace tman::update
