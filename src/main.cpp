#include <memory>

#include "system/services.hpp"
#include "system/task.hpp"
#include "titles/title_list.hpp"
#include "ui/app.hpp"
#include "ui/screens/remote_screen.hpp"
#include "ui/screens/titles_screen.hpp"

int main() {
    const tman::sys::Services services;
    const tman::sys::TaskSystem tasks;

    // The list goes away before App, because App stops the graphics that its textures need.
    tman::ui::App app;
    tman::titles::TitleList titles;

    app.run(std::make_unique<tman::ui::TitlesScreen>(titles), std::make_unique<tman::ui::RemoteScreen>(titles));
    return 0;
}
