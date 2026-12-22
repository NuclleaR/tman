#pragma once

#include "install/remote_server.hpp"
#include "titles/title_list.hpp"
#include "ui/app.hpp"

namespace tman::ui {

// The Remote Install tab. Its server also works while the other tab is open.
class RemoteScreen : public Screen {
public:
    // The list is loaded again after each installation.
    explicit RemoteScreen(titles::TitleList& list) : list_(list) {}

    void on_show(App& app) override;
    void update(App& app, const Input& input) override;
    void draw_top(Canvas& canvas) override;
    void draw_bottom(Canvas& canvas) override;

private:
    titles::TitleList& list_;
    install::RemoteServer server_;
};

}  // namespace tman::ui
