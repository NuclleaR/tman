#include "system/wireless.hpp"

#include <3ds.h>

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
    if (R_FAILED(APT_CheckNew3DS(&is_new_3ds)) || !is_new_3ds) {
        return;
    }

    u32 status = 0;
    const bool connected = R_SUCCEEDED(ACU_GetWifiStatus(&status)) && status != 0;
    // The system refuses to turn on wireless that is already on, so success means that it was off.
    turned_on_ = !connected && R_SUCCEEDED(set_wireless(true));
}

Wireless::~Wireless() {
    if (turned_on_) {
        // The HOME Menu can be waiting for the app to end. Do not wait for a service that it may hold:
        // wireless then stays on.
        srvSetBlockingPolicy(true);
        set_wireless(false);
        srvSetBlockingPolicy(false);
    }
}

}  // namespace tman::sys
