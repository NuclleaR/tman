#include <memory>
#include <utility>

#include "system/services.hpp"
#include "system/settings.hpp"
#include "system/task.hpp"
#include "titles/title_list.hpp"
#include "ui/app.hpp"
#include "ui/screens/remote_screen.hpp"
#include "ui/screens/settings_screen.hpp"
#include "ui/screens/titles_screen.hpp"

int main() {
    const tman::sys::Services services;
    const tman::sys::TaskSystem tasks;
    tman::sys::SettingsStore settings;

    // The list goes away before App, because App stops the graphics that its textures need.
    tman::ui::App app;
    tman::titles::TitleList titles;

    auto titles_tab = std::make_unique<tman::ui::TitlesScreen>(titles);
    auto remote_tab = std::make_unique<tman::ui::RemoteScreen>(titles, settings);
    // The tab lives as long as the screens that App makes.
    const tman::ui::RemoteScreen& remote = *remote_tab;
    app.run(std::move(titles_tab), std::move(remote_tab), [&] {
        return std::make_unique<tman::ui::SettingsScreen>(settings, [&remote] { return remote.restart_needed(); });
    });
    return 0;
}
