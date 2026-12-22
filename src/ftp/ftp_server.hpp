#pragma once

#include <3ds.h>

#include <memory>
#include <optional>
#include <string>

#include "system/network.hpp"
#include "system/server_state.hpp"

// From ftpd.
class FtpServer;

namespace tman::ftp {

// Starts and stops ftpd, which serves the SD card in its own thread.
class Server {
public:
    using State = sys::ServerState;

    Server();
    ~Server();

    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;

    // Does nothing while the server runs.
    void start(u16 port);
    // Ends all transfers.
    void stop();
    // Like stop(), for a server that the user turned off in the settings.
    void disable();

    // Call once per frame.
    void update();

    // Refuses new file transfers until unblock_transfers(). Returns false when a transfer is running.
    static bool block_transfers();
    static void unblock_transfers();

    State state() const { return state_; }
    // The reason, when the state is Failed.
    const std::string& error() const { return error_; }

private:
    State state_ = State::Off;
    std::string error_;
    std::unique_ptr<::FtpServer> server_;
    std::optional<sys::NetworkLock> network_lock_;
};

}  // namespace tman::ftp
