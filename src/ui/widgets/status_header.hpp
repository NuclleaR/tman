// Status queries migrated from FBI (source/core/ui/ui.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>

#include <optional>
#include <string>

#include "system/version.hpp"
#include "ui/canvas.hpp"

namespace tman::ui {

// App name, version, Wi-Fi and battery at the top of the top screen.
class StatusHeader {
public:
    void update();
    void draw(Canvas& canvas) const;

private:
    const std::string version_ = sys::to_text(sys::app_version());
    u64 next_update_ = 0;
    Icon wifi_ = Icon::WifiOff;
    Icon battery_ = Icon::Battery0;
    bool charging_ = false;
    // Missing when mcu::HWC is not available. Then the icon shows the system's rough level.
    std::optional<u8> percent_;
};

}  // namespace tman::ui
