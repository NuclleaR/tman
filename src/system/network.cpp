// Migrated from ftpd (source/3ds/platform.cpp), GPL-3.0-or-later, Copyright (C) 2026 Michael Theall.
// Changed for tman on 2026-12-22: only the Wi-Fi check, the address and the NDM lock, with counted locks.
#include "system/network.hpp"

#include <3ds.h>
#include <arpa/inet.h>
#include <unistd.h>

#include "system/handle.hpp"

namespace tman::sys {
namespace {

struct State {
    LightLock lock;

    bool connect_requested = false;
    // Signalled when the system answered the connection request.
    KernelHandle connected;

    int ndm_holders = 0;
    bool ndm_locked = false;

    State() { LightLock_Init(&lock); }
};

State& state() {
    static State instance;
    return instance;
}

Result request_connection(Handle event) {
    acuConfig config;
    Result result = ACU_CreateDefaultConfig(&config);
    if (R_SUCCEEDED(result) && R_SUCCEEDED(result = ACU_SetNetworkArea(&config, 2)) &&
        R_SUCCEEDED(result = ACU_SetAllowApType(&config, static_cast<u8>(AC_AP_TYPE_ALL))) &&
        R_SUCCEEDED(result = ACU_SetRequestEulaVersion(&config))) {
        result = ACU_ConnectAsync(&config, event);
    }
    return result;
}

WifiState wifi_state(State& shared) {
    if (!shared.connect_requested) {
        shared.connect_requested = true;
        // Without an answer to wait for, the Wi-Fi status alone decides, as in FBI.
        if (R_SUCCEEDED(svcCreateEvent(shared.connected.out(), RESET_STICKY)) &&
            R_FAILED(request_connection(shared.connected.get()))) {
            shared.connected.reset();
        }
    }

    if (shared.connected) {
        if (svcWaitSynchronization(shared.connected.get(), 0) != 0) {
            return WifiState::Connecting;
        }
        shared.connected.reset();
    }

    u32 status = 0;
    return R_SUCCEEDED(ACU_GetWifiStatus(&status)) && status != 0 ? WifiState::Connected : WifiState::Disconnected;
}

bool lock_ndm() {
    if (R_FAILED(ndmuInit())) {
        return false;
    }
    if (R_SUCCEEDED(NDMU_EnterExclusiveState(NDM_EXCLUSIVE_STATE_INFRASTRUCTURE))) {
        if (R_SUCCEEDED(NDMU_LockState())) {
            return true;
        }
        NDMU_LeaveExclusiveState();
    }
    ndmuExit();
    return false;
}

void unlock_ndm() {
    NDMU_UnlockState();
    NDMU_LeaveExclusiveState();
    ndmuExit();
}

}  // namespace

WifiState wifi_state() {
    State& shared = state();
    const LockGuard guard(shared.lock);
    return wifi_state(shared);
}

std::optional<in_addr_t> network_address() {
    State& shared = state();
    const LockGuard guard(shared.lock);
    if (wifi_state(shared) != WifiState::Connected) {
        return std::nullopt;
    }
    const in_addr_t address = static_cast<in_addr_t>(gethostid());
    return address == INADDR_ANY || address == INADDR_BROADCAST ? std::nullopt : std::optional(address);
}

std::string address_text(in_addr_t address) {
    return inet_ntoa(in_addr{address});
}

NetworkLock::NetworkLock() {
    State& shared = state();
    const LockGuard guard(shared.lock);
    if (shared.ndm_holders++ == 0) {
        // The servers also work without it, so a failure is not an error.
        shared.ndm_locked = lock_ndm();
    }
}

NetworkLock::~NetworkLock() {
    State& shared = state();
    const LockGuard guard(shared.lock);
    if (--shared.ndm_holders == 0 && shared.ndm_locked) {
        unlock_ndm();
        shared.ndm_locked = false;
    }
}

}  // namespace tman::sys
