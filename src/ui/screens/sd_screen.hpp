// File details migrated from FBI (source/fbi/task/uitask.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <string>

#include "install/sd_browser.hpp"
#include "titles/title_list.hpp"
#include "ui/app.hpp"
#include "ui/widgets/list.hpp"

namespace tman::ui {

// Finds a CIA on the SD card and installs it.
class SdScreen : public Screen {
public:
    // The list is loaded again after each installation.
    explicit SdScreen(titles::TitleList& list);

    void update(App& app, const Input& input) override;
    void draw_top(Canvas& canvas) override;
    void draw_bottom(Canvas& canvas) override;
    std::string hints() const override;

private:
    void go_back(App& app);
    void install(App& app, const install::SdEntry& entry, const install::CiaInfo& cia);

    titles::TitleList& titles_;
    install::SdBrowser browser_;
    List list_;
    bool back_held_ = false;
    // The user chose the selected CIA before its information was read.
    bool install_wanted_ = false;
};

}  // namespace tman::ui
