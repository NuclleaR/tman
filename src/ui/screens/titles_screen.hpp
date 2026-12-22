// Title details migrated from FBI (source/fbi/task/uitask.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include "titles/title_list.hpp"
#include "ui/app.hpp"
#include "ui/widgets/icon_grid.hpp"

namespace tman::ui {

// The Titles tab: a grid of icons, and details of the selected title.
class TitlesScreen : public Screen {
public:
    explicit TitlesScreen(titles::TitleList& list);

    void update(App& app, const Input& input) override;
    void draw_top(Canvas& canvas) override;
    void draw_bottom(Canvas& canvas) override;

private:
    // Offers the actions of the selected title. Each one needs a confirmation.
    void open_actions(App& app);

    titles::TitleList& list_;
    IconGrid grid_;
};

}  // namespace tman::ui
