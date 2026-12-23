// Migrated from ftpd (source/3ds/platform.cpp), GPL-3.0-or-later, Copyright (C) 2026 Michael Theall.
// Changed for tman on 2026-12-22: only the Wi-Fi check, the address and the NDM lock, with counted locks.
#pragma once

#include <netinet/in.h>

#include <optional>
#include <string>

#include "system/sleep_lock.hpp"

namespace tman::sys {

// Connecting: the system did not answer the request for a connection yet.
enum class WifiState { Connecting, Disconnected, Connected };

// The first call asks the system to connect. Safe to call from any thread.
WifiState wifi_state();

// The console's address, or nothing without a Wi-Fi connection. Safe to call from any thread.
std::optional<in_addr_t> network_address();

std::string address_text(in_addr_t address);

// Hold one while a server listens. The console then does not sleep, and system services
// such as StreetPass do not take the Wi-Fi connection.
class NetworkLock {
public:
    NetworkLock();
    ~NetworkLock();

    NetworkLock(const NetworkLock&) = delete;
    NetworkLock& operator=(const NetworkLock&) = delete;

private:
    SleepLock sleep_lock_;
};

}  // namespace tman::sys
