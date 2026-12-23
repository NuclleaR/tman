#include "system/wireless.hpp"

#include <3ds.h>

#include <utility>

namespace tman::sys {
namespace {

// The service is open only during the call, because the HOME Menu uses it too.
Result set_wireless(bool enabled) {
    Result result = nwmExtInit();
    if (R_SUCCEEDED(result)) {
        result = NWMEXT_ControlWirelessEnabled(enabled);
        nwmExtExit();
    }
    return result;
}

}  // namespace

Wireless::Wireless() {
    // An Old 3DS has a switch for wireless on its side, and only that switch decides.
    bool is_new_3ds = false;
    u32 status = 0;
    const bool connected = R_SUCCEEDED(ACU_GetWifiStatus(&status)) && status != 0;
    if (R_SUCCEEDED(APT_CheckNew3DS(&is_new_3ds)) && is_new_3ds && !connected) {
        turn_on();
    }
}

Wireless::~Wireless() {
    restore();
}

void Wireless::turn_on() {
    // The system refuses to turn on wireless that is already on, so success means that it was off.
    turned_on_ = R_SUCCEEDED(set_wireless(true));
}

bool Wireless::restore() {
    if (!std::exchange(turned_on_, false)) {
        return false;
    }
    // The HOME Menu can be waiting for the app to end. Do not wait for a service that it may hold:
    // wireless then stays on.
    srvSetBlockingPolicy(true);
    set_wireless(false);
    srvSetBlockingPolicy(false);
    return true;
}

}  // namespace tman::sys
