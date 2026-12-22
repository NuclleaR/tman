// ftpd is a server implementation based on the following:
// - RFC  959 (https://tools.ietf.org/html/rfc959)
// - RFC 3659 (https://tools.ietf.org/html/rfc3659)
// - suggested implementation details from https://cr.yp.to/ftp/filesystem.html
// - Deflate transmission mode for FTP
//   (https://tools.ietf.org/html/draft-preston-ftpext-deflate-04)
//
// Copyright (C) 2026 Michael Theall
//
// Modified for tman on 2026-12-22: only the 3DS code is left. The settings are constant except for
// the deflate level; the configuration file and the setters were removed. The port is a parameter.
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

#include "platform.h"

#include <gsl/gsl>

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>

class FtpConfig;
using UniqueFtpConfig = std::unique_ptr<FtpConfig>;

/// \brief FTP config
class FtpConfig
{
public:
	/// \brief Default deflate level
	constexpr static int DEFAULT_DEFLATE_LEVEL = 6;

	~FtpConfig ();

	/// \brief Create config
	/// \param port_ Listen port
	static UniqueFtpConfig create (std::uint16_t port_);

	std::scoped_lock<platform::Mutex> lockGuard ();

	/// \brief Get user
	/// \note Empty: any user is accepted
	std::string const &user () const;

	/// \brief Get password
	/// \note Empty: any password is accepted
	std::string const &pass () const;

	/// \brief Get port
	std::uint16_t port () const;

	/// \brief Get deflate level
	int deflateLevel () const;

	/// \brief Whether to get mtime
	/// \note only effective on 3DS
	bool getMTime () const;

	/// \brief Set deflate level
	/// \param level_ Deflate level
	bool setDeflateLevel (int level_);

private:
	explicit FtpConfig (std::uint16_t port_);

	/// \brief Mutex
	mutable platform::Mutex m_lock;

	/// \brief Listen port
	std::uint16_t m_port;

	/// \brief Username
	std::string m_user;

	/// \brief Password
	std::string m_pass;

	/// \brief Deflate level
	int m_deflateLevel;
};
