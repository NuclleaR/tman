#include <memory>
#include <utility>
#include <vector>

#include "system/services.hpp"
#include "system/settings.hpp"
#include "system/task.hpp"
#include "system/wireless.hpp"
#include "titles/title_list.hpp"
#include "ui/app.hpp"
#include "ui/screens/files_screen.hpp"
#include "ui/screens/remote_screen.hpp"
#include "ui/screens/settings_screen.hpp"
#include "ui/screens/titles_screen.hpp"
#include "update/replace_3dsx.hpp"
#include "update/update_check.hpp"

int main(int argc, char** argv) {
    const tman::sys::Services services;
    // Goes away after everything that uses the network.
    tman::sys::Wireless wireless;
    const tman::sys::TaskSystem tasks;
    tman::sys::SettingsStore settings;
    const tman::update::Package package = tman::update::running_package(argc, argv);
    tman::update::UpdateCheck update_check;
    if (settings.get().check_updates_at_start) {
        update_check.start(true);
    }

    // The list goes away before App, because App stops the graphics that its textures need.
    tman::ui::App app;
    tman::titles::TitleList titles;

    auto remote_tab = std::make_unique<tman::ui::RemoteScreen>(titles, settings);
    // The tab lives as long as the screens that App makes.
    const tman::ui::RemoteScreen& remote = *remote_tab;
    std::vector<std::unique_ptr<tman::ui::Screen>> tabs;
    tabs.push_back(std::make_unique<tman::ui::TitlesScreen>(titles, settings, wireless));
    tabs.push_back(std::make_unique<tman::ui::FilesScreen>(titles, settings));
    // Always the last tab. App has the labels in the same order.
    tabs.push_back(std::move(remote_tab));
    app.run(std::move(tabs),
            {
                .make_screen =
                    [&] {
                        return std::make_unique<tman::ui::SettingsScreen>(
                            settings, [&remote] { return remote.restart_needed(); }, update_check, package, titles);
                    },
                .update_mark =
                    [&] {
                        update_check.update();
                        return update_check.state() == tman::update::UpdateCheck::State::Available;
                    },
            });
    return 0;
}
