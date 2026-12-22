// Status queries migrated from FBI (source/core/ui/ui.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "ui/widgets/status_header.hpp"

#include <algorithm>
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

    u8 charging = 0;
    u8 level = 0;
    if (R_SUCCEEDED(PTMU_GetBatteryChargeState(&charging)) && charging != 0) {
        battery_ = Icon::BatteryCharging;
    } else if (R_SUCCEEDED(PTMU_GetBatteryLevel(&level))) {
        battery_ = offset(Icon::Battery0, std::min<int>(level, kMaxBatteryLevel));
    } else {
        battery_ = Icon::Battery0;
    }

    u8 percent = 0;
    percent_.reset();
    if (*mcuHwcGetSessionHandle() != 0 && R_SUCCEEDED(MCUHWC_GetBatteryLevel(&percent))) {
        percent_ = percent;
    }
}

void StatusHeader::draw(Canvas& canvas) const {
    constexpr float kTextY = 7;
    canvas.text("tman", theme::kMargin, kTextY, theme::kTextBody, theme::kText);

    float x = theme::kTopWidth - theme::kMargin - 20;
    canvas.icon(battery_, x, 9, theme::kSecondary);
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
