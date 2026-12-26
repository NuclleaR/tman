#pragma once

#include <array>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>

#include "system/settings.hpp"
#include "titles/title_list.hpp"
#include "ui/app.hpp"
#include "ui/widgets/list.hpp"
#include "update/replace_3dsx.hpp"
#include "update/update_check.hpp"

namespace tman::ui {

// The settings, above the tabs. Each change is saved at once.
class SettingsScreen : public Screen {
public:
    // restart_needed tells whether the servers run with other values than the saved ones.
    // The list is loaded again after an update of the installed title.
    SettingsScreen(sys::SettingsStore& store, std::function<bool()> restart_needed, update::UpdateCheck& check,
                   const update::Package& package, titles::TitleList& list);

    void update(App& app, const Input& input) override;
    void draw_top(Canvas& canvas) override;
    void draw_bottom(Canvas& canvas) override;
    std::string hints() const override;
    bool start_exits() const override { return true; }

private:
    // In the order of the list.
    enum Row {
        kRemotePort,
        kFtpEnabled,
        kFtpPort,
        kStartServers,
        kShowHidden,
        kTitleOrder,
        kShowHiddenFiles,
        kFilesLayout,
        kFilesView,
        kCheckAtStart,
        kUpdate,
        kAbout,
        kRowCount
    };

    void change(App& app, Row row);
    // Asks for a port and saves it. The other server's port is not allowed.
    void change_port(App& app, u16 sys::Settings::* port, u16 other_port, const char* hint);
    // Asks for one of the names, which are in the order of the values, and saves the answer.
    template <typename Value, std::size_t kCount>
    void choose(App& app, const char* title, const std::array<const char*, kCount>& names,
                Value sys::Settings::* setting);
    void save(App& app, const sys::Settings& settings);
    // Checks for a newer version, or offers the one that was found.
    void update_app(App& app);
    void close(App& app);
    // The value of a row with a switch. Empty for other rows.
    std::optional<bool> switch_value(Row row) const;
    std::string value_text(Row row) const;

    sys::SettingsStore& store_;
    std::function<bool()> restart_needed_;
    update::UpdateCheck& check_;
    const update::Package& package_;
    titles::TitleList& list_of_titles_;
    // The values when the screen opened.
    const sys::Settings before_;

    List list_;
    std::size_t selected_ = 0;
    bool back_held_ = false;
};

}  // namespace tman::ui
