// ftpd is a server implementation based on the following:
// - RFC  959 (https://tools.ietf.org/html/rfc959)
// - RFC 3659 (https://tools.ietf.org/html/rfc3659)
// - suggested implementation details from https://cr.yp.to/ftp/filesystem.html
// - Deflate transmission mode for FTP
//   (https://tools.ietf.org/html/draft-preston-ftpext-deflate-04)
//
// Copyright (C) 2024 Michael Theall
//
// Modified for tman on 2026-12-22: only the 3DS code is left. Drawing, menus, log upload, mDNS and
// free space were removed. A status query was added. The port is a parameter.
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include "ftpConfig.h"
#include "ftpSession.h"
#include "platform.h"
#include "socket.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <ctime>
#include <memory>
#include <string>
#include <vector>

class FtpServer;
using UniqueFtpServer = std::unique_ptr<FtpServer>;

/// \brief FTP server
class FtpServer
{
public:
	/// \brief Server status
	struct Status
	{
		/// \brief Whether the server accepts connections
		bool listening = false;

		/// \brief Listen address and port, empty when not listening
		std::string address;

		/// \brief Number of connected clients
		std::size_t sessions = 0;

		/// \brief What failed, or nullptr. The server does not try again after a failure
		char const *failure = nullptr;

		/// \brief errno of the failure
		int failureError = 0;
	};

	~FtpServer ();

	/// \brief Get status
	Status status ();

	/// \brief Create server
	/// \param port_ Listen port
	static UniqueFtpServer create (std::uint16_t port_);

	/// \brief Server start time
	static std::time_t startTime ();

	/// \brief Get timezone offset in seconds (only used on 3DS)
	static int tzOffset ();

private:
	/// \brief Paramterized constructor
	/// \param config_ FTP config
	FtpServer (UniqueFtpConfig config_);

	/// \brief Handle when network is found
	void handleNetworkFound ();

	/// \brief Handle when network is lost
	void handleNetworkLost ();

	/// \brief Remember a failure
	/// \param what_ What failed
	/// \param error_ errno
	void fail (char const *what_, int error_);

	/// \brief Server loop
	void loop ();

	/// \brief Thread entry point
	void threadFunc ();

	/// \brief Thread
	platform::Thread m_thread;

	/// \brief Mutex
	platform::Mutex m_lock;

	/// \brief Config
	UniqueFtpConfig m_config;

	/// \brief Listen socket
	UniqueSocket m_socket;

	/// \brief Listen address and port
	std::string m_name;

	/// \brief What failed
	char const *m_failure = nullptr;

	/// \brief errno of the failure
	int m_failureError = 0;

	/// \brief Sessions
	std::vector<UniqueFtpSession> m_sessions;

	/// \brief Whether thread should quit
	std::atomic_bool m_quit = false;
};
