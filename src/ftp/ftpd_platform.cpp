// Migrated from ftpd (source/3ds/platform.cpp), GPL-3.0-or-later, Copyright (C) 2026 Michael Theall.
// Changed for tman on 2026-12-22: only the thread, mutex, clock and network functions, which use tman's network module.
#include <platform.h>

#include <algorithm>
#include <utility>

#include "system/network.hpp"

namespace {

constexpr std::size_t kStackSize = 0x8000;

}  // namespace

bool platform::networkVisible() {
    return tman::sys::network_address().has_value();
}

bool platform::networkAddress(SockAddr& addr_) {
    const std::optional<in_addr_t> address = tman::sys::network_address();
    if (!address) {
        return false;
    }
    sockaddr_in socket_address{};
    socket_address.sin_family = AF_INET;
    socket_address.sin_addr.s_addr = *address;
    addr_ = socket_address;
    return true;
}

platform::steady_clock::time_point platform::steady_clock::now() noexcept {
    return time_point(duration(svcGetSystemTick()));
}

class platform::Thread::privateData_t {
public:
    privateData_t() = default;

    explicit privateData_t(std::function<void()>&& entry) : entry_(std::move(entry)) {
        // Next-lower priority than the UI, on the application core.
        s32 priority = 0x30;
        svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
        priority = std::clamp<s32>(priority, 0x18, 0x3F - 1) + 1;
        thread_ = threadCreate([](void* self) { static_cast<privateData_t*>(self)->entry_(); }, this, kStackSize,
                               priority, 0, false);
    }

    ~privateData_t() { join(); }

    privateData_t(const privateData_t&) = delete;
    privateData_t& operator=(const privateData_t&) = delete;

    bool started() const { return thread_ != nullptr; }

    void join() {
        if (thread_ != nullptr) {
            threadJoin(thread_, UINT64_MAX);
            threadFree(thread_);
            thread_ = nullptr;
        }
    }

private:
    std::function<void()> entry_;
    ::Thread thread_ = nullptr;
};

platform::Thread::~Thread() = default;
platform::Thread::Thread() : m_d(new privateData_t()) {}
platform::Thread::Thread(std::function<void()>&& func_) : m_d(new privateData_t(std::move(func_))) {}
platform::Thread::Thread(Thread&& that_) : m_d(new privateData_t()) {
    std::swap(m_d, that_.m_d);
}

platform::Thread& platform::Thread::operator=(Thread&& that_) {
    std::swap(m_d, that_.m_d);
    return *this;
}

bool platform::Thread::joinable() const {
    return m_d->started();
}

void platform::Thread::join() {
    m_d->join();
}

void platform::Thread::sleep(std::chrono::milliseconds timeout_) {
    svcSleepThread(std::chrono::nanoseconds(timeout_).count());
}

class platform::Mutex::privateData_t {
public:
    LightLock lock;
};

platform::Mutex::~Mutex() = default;
platform::Mutex::Mutex() : m_d(new privateData_t()) {
    LightLock_Init(&m_d->lock);
}

void platform::Mutex::lock() {
    LightLock_Lock(&m_d->lock);
}

void platform::Mutex::unlock() {
    LightLock_Unlock(&m_d->lock);
}
