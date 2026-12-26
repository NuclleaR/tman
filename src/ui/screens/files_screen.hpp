// File details migrated from FBI (source/fbi/task/uitask.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <array>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "files/file_browser.hpp"
#include "files/file_operation.hpp"
#include "system/settings.hpp"
#include "titles/title_list.hpp"
#include "ui/app.hpp"
#include "ui/widgets/action_grid.hpp"
#include "ui/widgets/icon_grid.hpp"
#include "ui/widgets/list.hpp"

namespace tman::ui {

// The Files tab. The layout chooses the screen that shows the files, and the view draws them as a list or a grid.
// Everything else is the same for all of them.
class FilesScreen : public Screen {
public:
    // The list of titles is loaded again after each installation.
    FilesScreen(titles::TitleList& titles, sys::SettingsStore& settings);

    void on_show(App& app) override;
    void update(App& app, const Input& input) override;
    void draw_top(Canvas& canvas) override;
    void draw_bottom(Canvas& canvas) override;
    std::string hints() const override;

private:
    // In the order of the buttons.
    enum Action {
        kInstall,
        kInstallAll,
        kPaste,
        kCopy,
        kMove,
        kDelete,
        kRename,
        kNewFolder,
        kMarkAll,
        kClearWaiting,
        kRefresh,
        kActionCount
    };
    using Actions = std::array<ActionGrid::Action, kActionCount>;

    // Chosen with Copy or Move, until the user pastes them.
    struct WaitingItems {
        std::vector<std::string> paths;
        bool move = false;
    };

    bool files_at_top() const { return layout_ == sys::FilesLayout::Top; }
    Actions actions() const;

    void apply_settings();
    void make_views();
    void choose_view(App& app, sys::FilesView view);
    void update_files(App& app, const Input& input);
    void go_back();
    void open_actions(App& app);

    void run(App& app, Action action);
    void install(App& app, std::vector<std::string> paths);
    // Installs the selected CIA when its information is read.
    void install_wanted(App& app);
    void set_waiting(App& app, bool move);
    void paste(App& app);
    void rename(App& app);
    void enter_new_name(App& app, const files::Item& item);
    void make_folder(App& app);
    void start(App& app, files::FileOperation::Request request);
    // Asks first when one of the items is protected.
    void confirm_change(App& app, const std::vector<std::string>& paths, std::function<void()> on_yes);

    void draw_path_bar(Canvas& canvas) const;
    void draw_files(Canvas& canvas) const;
    // On the top screen.
    void draw_details(Canvas& canvas) const;
    // Above the action buttons.
    void draw_short_details(Canvas& canvas) const;
    std::string waiting_text() const;

    titles::TitleList& titles_;
    sys::SettingsStore& settings_;
    files::FileBrowser browser_;
    WaitingItems waiting_;

    sys::FilesLayout layout_;
    sys::FilesView view_;
    // The saved view when it was applied. A view that could not be saved stays until this one changes.
    sys::FilesView saved_view_;
    List list_;
    IconGrid grid_;
    ActionGrid action_grid_;
    // Only with the files at the top.
    bool actions_focused_ = false;
    bool path_held_ = false;
    bool menu_held_ = false;
    // The CIA that the user chose to install before its information was read.
    std::string install_wanted_;
};

}  // namespace tman::ui
