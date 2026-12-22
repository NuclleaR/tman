// Status queries migrated from FBI (source/core/ui/ui.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "ui/widgets/status_header.hpp"

#include <algorithm>
#include <cmath>
#include <format>

namespace tman::ui {
namespace {

constexpr u64 kUpdateIntervalMs = 1000;
constexpr int kMaxWifiStrength = 3;
constexpr int kMaxBatteryLevel = 5;

Icon offset(Icon first, int index) {
    return static_cast<Icon>(static_cast<int>(first) + index);
}

}  // namespace

void StatusHeader::update() {
    const u64 now = osGetTime();
    if (now < next_update_) {
        return;
    }
    next_update_ = now + kUpdateIntervalMs;

    u32 wifi_status = 0;
    const bool connected = R_SUCCEEDED(ACU_GetWifiStatus(&wifi_status)) && wifi_status != 0;
    wifi_ = connected ? offset(Icon::Wifi0, std::min<int>(osGetWifiStrength(), kMaxWifiStrength)) : Icon::WifiOff;

    u8 percent = 0;
    percent_.reset();
    if (*mcuHwcGetSessionHandle() != 0 && R_SUCCEEDED(MCUHWC_GetBatteryLevel(&percent))) {
        percent_ = std::min<u8>(percent, 100);
    }

    u8 charging = 0;
    u8 level = 0;
    charging_ = R_SUCCEEDED(PTMU_GetBatteryChargeState(&charging)) && charging != 0;
    if (charging_) {
        battery_ = Icon::BatteryCharging;
    } else if (!percent_ && R_SUCCEEDED(PTMU_GetBatteryLevel(&level))) {
        battery_ = offset(Icon::Battery0, std::min<int>(level, kMaxBatteryLevel));
    } else {
        battery_ = Icon::Battery0;
    }
}

void StatusHeader::draw(Canvas& canvas) const {
    constexpr float kTextY = 7;
    constexpr float kBatteryY = 9;
    // The part of gfx/battery_0.png that the charge fills.
    constexpr Rect kBatteryInside = {2, 3, 14, 6};
    canvas.text("tman", theme::kMargin, kTextY, theme::kTextBody, theme::kText);
    canvas.text(version_, theme::kMargin + canvas.text_width("tman", theme::kTextBody) + 8, kTextY + 1,
                theme::kTextSmall, theme::kSecondary);

    float x = theme::kTopWidth - theme::kMargin - 20;
    canvas.icon(battery_, x, kBatteryY, theme::kSecondary);
    if (percent_ && !charging_) {
        const float width = std::round(kBatteryInside.w * *percent_ / 100);
        canvas.rect({x + kBatteryInside.x, kBatteryY + kBatteryInside.y, width, kBatteryInside.h}, theme::kSecondary);
    }
    if (percent_) {
        x -= 5;
        const std::string text = std::format("{}%", *percent_);
        canvas.text(text, x, kTextY, theme::kTextSmall, theme::kSecondary, Align::Right);
        x -= canvas.text_width(text, theme::kTextSmall);
    }
    x -= 10 + 16;
    canvas.icon(wifi_, x, 6, theme::kSecondary);
}

}  // namespace tman::ui
