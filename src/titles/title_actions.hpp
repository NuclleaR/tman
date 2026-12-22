// Migrated from FBI (source/fbi/action/{launchtitle,deletetitle}.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>

namespace tman::titles {

// Main thread only. After success the system closes this app and starts the title.
Result launch_title(FS_MediaType media, u64 id);

Result delete_title(FS_MediaType media, u64 id);
// Deletes all tickets of the title.
Result delete_ticket(u64 id);

}  // namespace tman::titles
