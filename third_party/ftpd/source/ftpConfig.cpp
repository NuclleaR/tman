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

#include "ftpConfig.h"

#include "platform.h"

#include <zlib.h>

#include <cstdint>
#include <mutex>
#include <string>

///////////////////////////////////////////////////////////////////////////
FtpConfig::~FtpConfig () = default;

FtpConfig::FtpConfig (std::uint16_t const port_)
    : m_port (port_), m_deflateLevel (DEFAULT_DEFLATE_LEVEL)
{
}

UniqueFtpConfig FtpConfig::create (std::uint16_t const port_)
{
	return UniqueFtpConfig (new FtpConfig (port_));
}

std::scoped_lock<platform::Mutex> FtpConfig::lockGuard ()
{
	return std::scoped_lock<platform::Mutex> (m_lock);
}

std::string const &FtpConfig::user () const
{
	return m_user;
}

std::string const &FtpConfig::pass () const
{
	return m_pass;
}

std::uint16_t FtpConfig::port () const
{
	return m_port;
}

int FtpConfig::deflateLevel () const
{
	return m_deflateLevel;
}

bool FtpConfig::getMTime () const
{
	return true;
}

bool FtpConfig::setDeflateLevel (int const level_)
{
	if (level_ < Z_NO_COMPRESSION || level_ > Z_BEST_COMPRESSION)
		return false;

	m_deflateLevel = level_;
	return true;
}
