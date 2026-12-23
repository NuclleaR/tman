// Title details migrated from FBI (source/fbi/task/uitask.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <string>

#include "system/settings.hpp"
#include "system/wireless.hpp"
#include "titles/title_list.hpp"
#include "ui/app.hpp"
#include "ui/widgets/icon_grid.hpp"

namespace tman::ui {

// The Titles tab: a grid of icons, and details of the selected title.
class TitlesScreen : public Screen {
public:
    // The settings choose the order and whether hidden titles are shown.
    TitlesScreen(titles::TitleList& list, const sys::SettingsStore& settings, sys::Wireless& wireless);

    void update(App& app, const Input& input) override;
    void draw_top(Canvas& canvas) override;
    void draw_bottom(Canvas& canvas) override;
    std::string hints() const override;

private:
    // Offers the actions of the selected title. Deletion needs a confirmation.
    void open_actions(App& app);
    void apply_settings();

    titles::TitleList& list_;
    const sys::SettingsStore& settings_;
    sys::Wireless& wireless_;
    IconGrid grid_;
};

}  // namespace tman::ui
