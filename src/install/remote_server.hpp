// Migrated from FBI (source/fbi/remoteinstall.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>
#include <netinet/in.h>
#include <unistd.h>

#include <array>
#include <optional>
#include <string>

#include "install/install_request.hpp"
#include "system/handle.hpp"
#include "system/network.hpp"
#include "system/server_state.hpp"

namespace tman::install {

// Receives links from FBI's PC tools. The protocol is in contracts/network.md.
// It works in short steps on the main thread, so a silent client does not stop the UI.
class RemoteServer {
public:
    using State = sys::ServerState;

    RemoteServer() = default;
    ~RemoteServer();

    RemoteServer(const RemoteServer&) = delete;
    RemoteServer& operator=(const RemoteServer&) = delete;

    // Does nothing while the server runs.
    void start(u16 port);
    void stop();

    // Call once per frame. Without accept_requests, new clients wait in the system queue.
    void update(bool accept_requests);

    State state() const { return state_; }
    // The reason, when the state is Failed.
    const std::string& error() const { return error_; }
    std::optional<in_addr_t> address() const { return address_; }

    // A complete request. Its client waits until finish_request().
    std::optional<InstallRequest> take_request();
    void finish_request();

    // Why a request was rejected.
    std::optional<std::string> take_rejection();

private:
    struct SocketTraits {
        using Value = int;
        static void close(int socket) { ::close(socket); }
    };
    using Socket = sys::UniqueResource<SocketTraits>;

    void open_listener(in_addr_t address);
    void close_listener();
    void fail(const char* what, int error);

    void accept_client();
    void read_client();
    // Tells the client that its request ended, and disconnects it.
    void release_client();

    State state_ = State::Off;
    std::string error_;
    u16 port_ = 0;
    std::optional<in_addr_t> address_;
    // True when the listener worked at least once after it was opened.
    bool listener_worked_ = false;

    Socket listener_;
    std::optional<sys::NetworkLock> network_lock_;

    Socket client_;
    std::array<u8, 4> length_{};
    std::string payload_;
    // Bytes of the length and the payload.
    std::size_t received_ = 0;

    std::optional<InstallRequest> request_;
    bool request_active_ = false;
    std::optional<std::string> rejection_;
};

}  // namespace tman::install
