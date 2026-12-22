// ftpd is a server implementation based on the following:
// - RFC  959 (https://tools.ietf.org/html/rfc959)
// - RFC 3659 (https://tools.ietf.org/html/rfc3659)
// - suggested implementation details from https://cr.yp.to/ftp/filesystem.html
// - Deflate transmission mode for FTP
//   (https://tools.ietf.org/html/draft-preston-ftpext-deflate-04)
//
// Copyright (C) 2026 Michael Theall
//
// Modified for tman on 2026-12-22: only the 3DS code is left. Drawing, menus, log upload, mDNS, free
// space and the configuration file were removed. A status query was added. A failure to open the
// port or a lack of memory stops the server instead of being ignored. The port is a parameter.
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

#include "ftpServer.h"

#include "ftpConfig.h"
#include "ftpSession.h"
#include "log.h"
#include "platform.h"
#include "sockAddr.h"
#include "socket.h"

#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <functional>
#include <mutex>
#include <new>
#include <string>
#include <utility>
#include <vector>
using namespace std::chrono_literals;

#define LOCKED(x)                                                                                  \
	do                                                                                             \
	{                                                                                              \
		auto const lock = std::scoped_lock (m_lock);                                               \
		x;                                                                                         \
	} while (0)

namespace
{
/// \brief Application start time
auto const s_startTime = std::time (nullptr);

/// \brief Timezone offset in seconds (only used on 3DS)
int s_tzOffset = 0;
}

///////////////////////////////////////////////////////////////////////////
FtpServer::~FtpServer ()
{
	m_quit = true;

	m_thread.join ();
}

FtpServer::FtpServer (UniqueFtpConfig config_) : m_config (std::move (config_))
{
	s64 tzOffsetMinutes;
	if (R_SUCCEEDED (svcGetSystemInfo (&tzOffsetMinutes, 0x10000, 0x103)))
		s_tzOffset = tzOffsetMinutes * 60;

	m_thread = platform::Thread (std::bind (&FtpServer::threadFunc, this));
	if (!m_thread.joinable ())
		fail ("Failed to start server thread.", ENOMEM);
}

FtpServer::Status FtpServer::status ()
{
	auto const lock = std::scoped_lock (m_lock);

	Status status;
	status.listening    = static_cast<bool> (m_socket);
	status.sessions     = m_sessions.size ();
	status.failure      = m_failure;
	status.failureError = m_failureError;
	if (m_socket)
		status.address = m_name;
	return status;
}

UniqueFtpServer FtpServer::create (std::uint16_t const port_)
{
	return UniqueFtpServer (new FtpServer (FtpConfig::create (port_)));
}

std::time_t FtpServer::startTime ()
{
	return s_startTime;
}

int FtpServer::tzOffset ()
{
	return s_tzOffset;
}

void FtpServer::fail (char const *const what_, int const error_)
{
	auto const lock = std::scoped_lock (m_lock);
	m_failure       = what_;
	m_failureError  = error_;
}

void FtpServer::handleNetworkFound ()
{
	SockAddr addr;
	if (!platform::networkAddress (addr))
		return;

	std::uint16_t port;

	{
		auto const lock = m_config->lockGuard ();
		port            = m_config->port ();
	}

	addr.setPort (port);

	auto socket = Socket::create (Socket::eStream);
	if (!socket)
	{
		fail ("Failed to open server socket.", errno);
		return;
	}

	if (port != 0 && !socket->setReuseAddress (true))
	{
		fail ("Failed to configure server socket.", errno);
		return;
	}

	if (!socket->bind (addr))
	{
		fail ("Failed to bind server socket.", errno);
		return;
	}

	if (!socket->listen (10))
	{
		fail ("Failed to listen on server socket.", errno);
		return;
	}

	auto const &sockName = socket->sockName ();
	auto const name      = sockName.name ();

	std::string fullName;
	fullName.resize (std::strlen (name) + 3 + 5);
	fullName.resize (std::sprintf (fullName.data (), "[%s]:%u", name, sockName.port ()));

	info ("Started server at %s\n", fullName.c_str ());

	auto const lock = std::scoped_lock (m_lock);
	m_name          = std::move (fullName);
	m_socket        = std::move (socket);
}

void FtpServer::handleNetworkLost ()
{
	{
		// destroy sessions
		std::vector<UniqueFtpSession> sessions;
		LOCKED (sessions = std::move (m_sessions));
	}

	{
		UniqueSocket sock;

		// destroy command socket
		LOCKED (sock = std::move (m_socket));
	}

	info ("Stopped server at %s\n", m_name.c_str ());
}

void FtpServer::loop ()
{
	if (!m_socket)
	{
		if (platform::networkVisible ())
			handleNetworkFound ();
	}

	// poll listen socket
	if (m_socket)
	{
		Socket::PollInfo info{*m_socket, POLLIN, 0};
		auto const rc = Socket::poll (&info, 1, 0ms);
		if (rc < 0)
		{
			handleNetworkLost ();
			return;
		}

		if (rc > 0 && (info.revents & POLLIN))
		{
			auto socket = m_socket->accept ();
			if (socket)
			{
				auto session = FtpSession::create (*m_config, std::move (socket));
				LOCKED (m_sessions.emplace_back (std::move (session)));
			}
			else
			{
				handleNetworkLost ();
				return;
			}
		}
	}

	{
		std::vector<UniqueFtpSession> deadSessions;
		{
			// remove dead sessions
			auto const lock = std::scoped_lock (m_lock);
			auto it         = std::begin (m_sessions);
			while (it != std::end (m_sessions))
			{
				auto &session = *it;
				if (session->dead ())
				{
					deadSessions.emplace_back (std::move (session));
					it = m_sessions.erase (it);
				}
				else
					++it;
			}
		}
	}

	// poll sessions
	if (!m_sessions.empty ())
	{
		if (!FtpSession::poll (m_sessions))
			handleNetworkLost ();
	}
	// avoid busy polling in background thread
	else
		platform::Thread::sleep (16ms);
}

void FtpServer::threadFunc ()
{
	try
	{
		// only this thread sets a failure while it runs
		while (!m_quit && !m_failure)
			loop ();
	}
	catch (std::bad_alloc const &)
	{
		handleNetworkLost ();
		fail ("The server stopped.", ENOMEM);
	}
}
