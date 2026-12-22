// Migrated from FBI (source/fbi/remoteinstall.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "install/remote_server.hpp"

#include <arpa/inet.h>
#include <fcntl.h>
#include <sys/socket.h>

#include <cerrno>
#include <cstring>
#include <utility>

#include "system/error.hpp"

namespace tman::install {
namespace {

constexpr int kBacklog = 5;
constexpr std::size_t kMaxPayload = 128 * 1024;

bool set_non_blocking(int socket) {
    return fcntl(socket, F_SETFL, fcntl(socket, F_GETFL, 0) | O_NONBLOCK) >= 0;
}

bool would_block(int error) {
    return error == EAGAIN || error == EWOULDBLOCK;
}

}  // namespace

RemoteServer::~RemoteServer() {
    release_client();
}

void RemoteServer::start(u16 port) {
    if (state_ != State::WaitingForWifi && state_ != State::Listening) {
        port_ = port;
        error_.clear();
        state_ = State::WaitingForWifi;
    }
}

void RemoteServer::stop() {
    close_listener();
    if (!request_active_) {
        release_client();
    }
    address_.reset();
    state_ = State::Stopped;
}

void RemoteServer::update(bool accept_requests) {
    if (state_ != State::WaitingForWifi && state_ != State::Listening) {
        return;
    }

    const std::optional<in_addr_t> address = sys::network_address();
    if (address != address_) {
        // Wi-Fi was lost, came back, or gave another address.
        close_listener();
        if (!request_active_) {
            release_client();
        }
        address_ = address;
        state_ = State::WaitingForWifi;
    }
    if (!address_) {
        return;
    }
    if (state_ == State::WaitingForWifi) {
        open_listener(*address_);
    }

    if (state_ == State::Listening && accept_requests && !request_active_) {
        read_client();
        if (!request_active_ && !rejection_) {
            accept_client();
        }
    }
}

void RemoteServer::open_listener(in_addr_t address) {
    Socket listener(socket(AF_INET, SOCK_STREAM, IPPROTO_IP));
    if (listener.get() < 0) {
        const int error = errno;
        listener.release();
        fail("Failed to open server socket.", error);
        return;
    }

    // Lets Start work right after Stop. The server also works without it.
    const int reuse = 1;
    setsockopt(listener.get(), SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(port_);
    server.sin_addr.s_addr = address;
    if (bind(listener.get(), reinterpret_cast<sockaddr*>(&server), sizeof(server)) < 0) {
        fail("Failed to bind server socket.", errno);
        return;
    }
    if (!set_non_blocking(listener.get()) || listen(listener.get(), kBacklog) < 0) {
        fail("Failed to listen on server socket.", errno);
        return;
    }

    listener_ = std::move(listener);
    listener_worked_ = false;
    network_lock_.emplace();
    state_ = State::Listening;
}

void RemoteServer::close_listener() {
    listener_.reset();
    network_lock_.reset();
}

void RemoteServer::fail(const char* what, int error) {
    close_listener();
    error_ = sys::errno_text(what, error);
    state_ = State::Failed;
}

void RemoteServer::accept_client() {
    sockaddr_in address{};
    socklen_t length = sizeof(address);
    const int accepted = accept(listener_.get(), reinterpret_cast<sockaddr*>(&address), &length);
    if (accepted < 0) {
        const int error = errno;
        if (would_block(error)) {
            listener_worked_ = true;
        } else if (listener_worked_) {
            // Sleep and HOME Menu can close sockets. Open the listener again in the next frame.
            close_listener();
            state_ = State::WaitingForWifi;
        } else {
            fail("Failed to accept a connection.", error);
        }
        return;
    }
    listener_worked_ = true;

    // A new client replaces one that did not finish its request. Otherwise a silent client would block the server.
    release_client();
    client_ = Socket(accepted);
    if (!set_non_blocking(accepted)) {
        client_.reset();
        return;
    }
    read_client();
}

void RemoteServer::read_client() {
    while (client_) {
        const bool reading_length = received_ < length_.size();
        const std::size_t position = reading_length ? received_ : received_ - length_.size();
        void* const target = reading_length ? static_cast<void*>(&length_[position]) : &payload_[position];
        const std::size_t wanted = (reading_length ? length_.size() : payload_.size()) - position;

        if (wanted > 0) {
            const ssize_t count = recv(client_.get(), target, wanted, 0);
            if (count < 0 && would_block(errno)) {
                return;
            }
            if (count <= 0) {
                // The client left before the request was complete.
                client_.reset();
                received_ = 0;
                return;
            }
            received_ += static_cast<std::size_t>(count);
        }

        if (reading_length && received_ == length_.size()) {
            u32 size = 0;
            std::memcpy(&size, length_.data(), sizeof(size));
            size = ntohl(size);
            if (size >= kMaxPayload) {
                rejection_ = "Payload too large.";
                release_client();
                return;
            }
            payload_.assign(size, '\0');
        }

        if (received_ >= length_.size() && received_ == length_.size() + payload_.size()) {
            std::vector<std::string> links = split_links(std::exchange(payload_, {}));
            received_ = 0;
            if (links.empty()) {
                rejection_ = "The request has no links.";
                release_client();
                return;
            }
            request_ = InstallRequest{RequestSource::Network, std::move(links)};
            request_active_ = true;
            return;
        }
    }
}

void RemoteServer::release_client() {
    if (client_) {
        const u8 finished = 0;
        send(client_.get(), &finished, sizeof(finished), 0);
        client_.reset();
    }
    received_ = 0;
    payload_.clear();
}

std::optional<InstallRequest> RemoteServer::take_request() {
    return std::exchange(request_, std::nullopt);
}

void RemoteServer::finish_request() {
    request_active_ = false;
    release_client();
}

std::optional<std::string> RemoteServer::take_rejection() {
    return std::exchange(rejection_, std::nullopt);
}

}  // namespace tman::install
