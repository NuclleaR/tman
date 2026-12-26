#pragma once

#include <3ds.h>

#include <string_view>

namespace tman::sys {

enum class TitleOrder { Name, Size, Date };
// The screen that shows the files.
enum class FilesLayout { Top, Bottom };
enum class FilesView { List, Grid };

// The user's choices. The initial values are the standard ones.
struct Settings {
    u16 remote_port = 5000;
    u16 ftp_port = 5021;
    bool ftp_enabled = true;
    bool start_servers_with_app = false;
    bool check_updates_at_start = true;
    bool show_hidden_titles = false;
    TitleOrder title_order = TitleOrder::Name;
    bool show_hidden_files = false;
    FilesLayout files_layout = FilesLayout::Top;
    FilesView files_view = FilesView::List;

    bool operator==(const Settings&) const = default;
};

// Returns 0, which is not a port, when the text is not a number from 1 to 65535.
u16 parse_port(std::string_view text);

// Keeps the settings in a file on the SD card. The format is in contracts/settings-file.md.
class SettingsStore {
public:
    // Reads the file. Values that are missing or wrong stay standard.
    SettingsStore();

    const Settings& get() const { return settings_; }
    // The old values stay when the file cannot be written.
    Result save(const Settings& settings);

private:
    Settings settings_;
};

}  // namespace tman::sys
