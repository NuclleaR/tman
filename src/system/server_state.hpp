#pragma once

namespace tman::sys {

// State of the Remote Install server and of the FTP server.
// Disabled means that the user turned the server off in the settings.
enum class ServerState { Off, WaitingForWifi, Listening, Stopped, Failed, Disabled };

}  // namespace tman::sys
