#include "ftp/ftp_server.hpp"

#include <ftpServer.h>

#include "system/error.hpp"

namespace tman::ftp {

Server::Server() = default;
Server::~Server() = default;

void Server::start(u16 port) {
    if (server_ == nullptr) {
        error_.clear();
        server_ = ::FtpServer::create(port);
        state_ = State::WaitingForWifi;
    }
}

void Server::stop() {
    server_.reset();
    network_lock_.reset();
    state_ = State::Stopped;
}

void Server::disable() {
    stop();
    state_ = State::Disabled;
}

void Server::update() {
    if (server_ == nullptr) {
        return;
    }

    const ::FtpServer::Status status = server_->status();
    if (status.failure != nullptr) {
        error_ = sys::errno_text(status.failure, status.failureError);
        stop();
        state_ = State::Failed;
        return;
    }

    if (!status.listening) {
        network_lock_.reset();
    } else if (!network_lock_) {
        network_lock_.emplace();
    }
    state_ = status.listening ? State::Listening : State::WaitingForWifi;
}

bool Server::block_transfers() {
    return ::FtpSession::blockTransfers();
}

void Server::unblock_transfers() {
    ::FtpSession::unblockTransfers();
}

}  // namespace tman::ftp
