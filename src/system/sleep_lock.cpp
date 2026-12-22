#include "system/sleep_lock.hpp"

#include <3ds.h>

#include "system/handle.hpp"

namespace tman::sys {
namespace {

struct State {
    LightLock lock;
    int holders = 0;

    State() { LightLock_Init(&lock); }
};

State& state() {
    static State instance;
    return instance;
}

}  // namespace

SleepLock::SleepLock() {
    State& shared = state();
    const LockGuard guard(shared.lock);
    if (shared.holders++ == 0) {
        aptSetSleepAllowed(false);
    }
}

SleepLock::~SleepLock() {
    State& shared = state();
    const LockGuard guard(shared.lock);
    if (--shared.holders == 0) {
        aptSetSleepAllowed(true);
    }
}

}  // namespace tman::sys
