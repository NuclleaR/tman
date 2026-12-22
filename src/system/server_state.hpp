#pragma once

namespace tman::sys {

// State of the Remote Install server and of the FTP server.
enum class ServerState { Off, WaitingForWifi, Listening, Stopped, Failed };

}  // namespace tman::sys
