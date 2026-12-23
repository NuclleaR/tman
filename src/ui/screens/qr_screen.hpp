// Migrated from FBI (QR part of source/fbi/remoteinstall.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

extern "C" {
#include <quirc.h>
}

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "install/camera.hpp"
#include "system/texture.hpp"
#include "titles/title_list.hpp"
#include "ui/app.hpp"
#include "ui/widgets/button.hpp"

namespace tman::ui {

// Shows the camera picture, and installs from the links in a QR code.
// Scanning continues after the installation, as in FBI.
class QrScreen : public Screen {
public:
    // The list is loaded again after each installation.
    explicit QrScreen(titles::TitleList& list);

    void update(App& app, const Input& input) override;
    void draw_top(Canvas& canvas) override;
    void draw_bottom(Canvas& canvas) override;
    std::string hints() const override;

private:
    struct QuircDeleter {
        void operator()(quirc* context) const { quirc_destroy(context); }
    };

    // Too large for the stack.
    struct Code {
        quirc_code cells;
        quirc_data data;
    };

    void close(App& app, std::string error);
    std::optional<std::string> decode();

    titles::TitleList& titles_;

    install::Camera camera_;
    install::Camera::Lens lens_ = install::Camera::Lens::Outer;
    bool capturing_ = false;

    std::vector<u16> picture_;
    // The texture does not have the newest picture yet.
    bool picture_changed_ = false;
    std::unique_ptr<sys::Texture> texture_;

    std::unique_ptr<quirc, QuircDeleter> quirc_;
    std::unique_ptr<Code> code_;

    Button switch_;
    Button close_;
    bool switch_held_ = false;
    bool close_held_ = false;
};

}  // namespace tman::ui
