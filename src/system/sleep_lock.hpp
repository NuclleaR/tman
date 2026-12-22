#pragma once

namespace tman::sys {

// The console cannot sleep while at least one lock is held.
// FBI and ftpd both switch sleep on and off directly, so one would undo the other.
class SleepLock {
public:
    SleepLock();
    ~SleepLock();

    SleepLock(const SleepLock&) = delete;
    SleepLock& operator=(const SleepLock&) = delete;
};

}  // namespace tman::sys
