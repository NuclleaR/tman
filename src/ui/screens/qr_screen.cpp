// Migrated from FBI (QR part of source/fbi/remoteinstall.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "ui/screens/qr_screen.hpp"

#include <algorithm>
#include <utility>

#include "system/error.hpp"
#include "ui/screens/install_screen.hpp"

namespace tman::ui {
namespace {

using install::Camera;

Rect button_area(float y) {
    return {theme::kMargin, y, theme::kBottomWidth - 2 * theme::kMargin, 36};
}

// The average of the three colours.
uint8_t to_gray(u16 pixel) {
    const int red = ((pixel >> 11) & 0x1F) << 3;
    const int green = ((pixel >> 5) & 0x3F) << 2;
    const int blue = (pixel & 0x1F) << 3;
    return (red + green + blue) / 3;
}

}  // namespace

QrScreen::QrScreen(titles::TitleList& list)
    : titles_(list),
      picture_(std::size_t{Camera::kWidth} * Camera::kHeight),
      texture_(sys::Texture::create(Camera::kWidth, Camera::kHeight)),
      quirc_(quirc_new()),
      code_(std::make_unique<Code>()),
      switch_{button_area(128), "Switch camera"},
      close_{button_area(172), "Close"} {
    if (quirc_ && quirc_resize(quirc_.get(), Camera::kWidth, Camera::kHeight) != 0) {
        quirc_.reset();
    }
}

void QrScreen::update(App& app, const Input& input) {
    // A question or an installation covers the scanner.
    if (!app.uncovered(*this)) {
        return;
    }
    if (!quirc_ || !texture_) {
        close(app, sys::error_text("Failed to open the QR scanner.", sys::kOutOfMemory));
        return;
    }

    switch_held_ = input.held(switch_.area);
    close_held_ = input.held(close_.area);
    if (input.button(KEY_B) || close_.activated(input, false)) {
        app.pop();
        return;
    }
    if (input.button(KEY_X) || switch_.activated(input, false)) {
        camera_.stop();
        capturing_ = false;
        lens_ = lens_ == Camera::Lens::Outer ? Camera::Lens::Inner : Camera::Lens::Outer;
    }

    if (!capturing_) {
        const Result result = camera_.start(lens_);
        if (R_FAILED(result)) {
            close(app, sys::error_text("Failed to start camera capture.", result));
            return;
        }
        capturing_ = true;
    } else if (!camera_.running()) {
        close(app, sys::error_text("Error while capturing camera frames.", camera_.result()));
        return;
    }

    if (!camera_.take_picture(picture_)) {
        return;
    }
    picture_changed_ = true;

    const std::optional<std::string> text = decode();
    if (!text) {
        return;
    }
    std::vector<std::string> links = install::split_links(*text);
    if (links.empty()) {
        return;
    }

    camera_.stop();
    capturing_ = false;
    confirm_install(app, {install::RequestSource::QrCode, std::move(links)}, "Install from the scanned QR code?",
                    [this](bool installed) {
                        if (installed) {
                            titles_.refresh();
                        }
                    });
}

void QrScreen::close(App& app, std::string error) {
    app.pop();
    app.show(DialogContent::message("Error", std::move(error)));
}

std::optional<std::string> QrScreen::decode() {
    std::ranges::transform(picture_, quirc_begin(quirc_.get(), nullptr, nullptr), to_gray);
    quirc_end(quirc_.get());

    const int count = quirc_count(quirc_.get());
    for (int i = 0; i < count; i++) {
        quirc_extract(quirc_.get(), i, &code_->cells);
        if (quirc_decode(&code_->cells, &code_->data) == QUIRC_SUCCESS) {
            return std::string(reinterpret_cast<const char*>(code_->data.payload), code_->data.payload_len);
        }
    }
    return std::nullopt;
}

void QrScreen::draw_top(Canvas& canvas) {
    if (!texture_) {
        return;
    }
    if (picture_changed_) {
        texture_->update(picture_.data());
        picture_changed_ = false;
    }
    canvas.image(*texture_, 0, 0);
    // Keeps the header readable.
    canvas.rect({0, 0, theme::kTopWidth, theme::kHeaderHeight}, theme::kBackground);
}

void QrScreen::draw_bottom(Canvas& canvas) {
    constexpr float kCenter = theme::kBottomWidth / 2;

    canvas.text("Scan QR code", kCenter, 48, theme::kTextTitle, theme::kText, Align::Center);
    canvas.text("Point the camera at a QR code with a link.", kCenter, 78, theme::kTextBody, theme::kSecondary,
                Align::Center);
    switch_.draw(canvas, false, switch_held_);
    close_.draw(canvas, false, close_held_);
}

std::string QrScreen::hints() const {
    return "X: Switch camera, B: Close";
}

}  // namespace tman::ui
