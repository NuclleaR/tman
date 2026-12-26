#include "system/settings.hpp"

#include <array>
#include <charconv>
#include <format>
#include <optional>
#include <string>
#include <utility>

#include "system/error.hpp"
#include "system/fs.hpp"
#include "system/handle.hpp"

namespace tman::sys {
namespace {

constexpr const char* kPath = "/3ds/tman/settings.ini";
constexpr const char* kNewPath = "/3ds/tman/settings.ini.new";
constexpr u32 kMaxFileSize = 4096;

template <typename Value, std::size_t kCount>
using Names = std::array<std::pair<std::string_view, Value>, kCount>;

constexpr Names<TitleOrder, 3> kOrders = {{
    {"name", TitleOrder::Name},
    {"size", TitleOrder::Size},
    {"date", TitleOrder::Date},
}};
constexpr Names<FilesLayout, 2> kLayouts = {{{"top", FilesLayout::Top}, {"bottom", FilesLayout::Bottom}}};
constexpr Names<FilesView, 2> kViews = {{{"list", FilesView::List}, {"grid", FilesView::Grid}}};

std::string_view trim(std::string_view text) {
    constexpr std::string_view kSpaces = " \t\r";
    const std::size_t first = text.find_first_not_of(kSpaces);
    return first == std::string_view::npos ? std::string_view()
                                           : text.substr(first, text.find_last_not_of(kSpaces) - first + 1);
}

void read_value(std::string_view text, u16& port) {
    if (const u16 parsed = parse_port(text); parsed != 0) {
        port = parsed;
    }
}

void read_value(std::string_view text, bool& value) {
    if (text == "0" || text == "1") {
        value = text == "1";
    }
}

template <typename Value, std::size_t kCount>
void read_name(std::string_view text, const Names<Value, kCount>& names, Value& value) {
    for (const auto& [name, named] : names) {
        if (text == name) {
            value = named;
        }
    }
}

template <typename Value, std::size_t kCount>
std::string_view name_of(Value value, const Names<Value, kCount>& names) {
    for (const auto& [name, named] : names) {
        if (value == named) {
            return name;
        }
    }
    return {};
}

Settings parse(std::string_view text) {
    Settings settings;
    while (!text.empty()) {
        const std::size_t end = text.find('\n');
        const std::string_view line = text.substr(0, end);
        text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);

        const std::size_t equals = line.find('=');
        if (equals == std::string_view::npos) {
            continue;
        }
        const std::string_view key = trim(line.substr(0, equals));
        const std::string_view value = trim(line.substr(equals + 1));
        if (key == "remote_port") {
            read_value(value, settings.remote_port);
        } else if (key == "ftp_port") {
            read_value(value, settings.ftp_port);
        } else if (key == "ftp_enabled") {
            read_value(value, settings.ftp_enabled);
        } else if (key == "start_servers_with_app") {
            read_value(value, settings.start_servers_with_app);
        } else if (key == "check_updates_at_start") {
            read_value(value, settings.check_updates_at_start);
        } else if (key == "show_hidden_titles") {
            read_value(value, settings.show_hidden_titles);
        } else if (key == "title_order") {
            read_name(value, kOrders, settings.title_order);
        } else if (key == "show_hidden_files") {
            read_value(value, settings.show_hidden_files);
        } else if (key == "files_layout") {
            read_name(value, kLayouts, settings.files_layout);
        } else if (key == "files_view") {
            read_name(value, kViews, settings.files_view);
        }
    }

    if (settings.remote_port == settings.ftp_port) {
        settings.remote_port = Settings().remote_port;
        settings.ftp_port = Settings().ftp_port;
    }
    return settings;
}

std::string to_text(const Settings& settings) {
    return std::format(
        "remote_port={}\n"
        "ftp_port={}\n"
        "ftp_enabled={:d}\n"
        "start_servers_with_app={:d}\n"
        "check_updates_at_start={:d}\n"
        "show_hidden_titles={:d}\n"
        "title_order={}\n"
        "show_hidden_files={:d}\n"
        "files_layout={}\n"
        "files_view={}\n",
        settings.remote_port, settings.ftp_port, settings.ftp_enabled, settings.start_servers_with_app,
        settings.check_updates_at_start, settings.show_hidden_titles, name_of(settings.title_order, kOrders),
        settings.show_hidden_files, name_of(settings.files_layout, kLayouts), name_of(settings.files_view, kViews));
}

std::optional<std::string> read_file(FS_Archive sd, const char* path) {
    const Utf16Path fs_path(path);
    File file;
    if (R_FAILED(FSUSER_OpenFile(file.out(), sd, fs_path.get(), FS_OPEN_READ, 0))) {
        return std::nullopt;
    }
    std::string text(kMaxFileSize, '\0');
    u32 size = 0;
    if (R_FAILED(FSFILE_Read(file.get(), &size, 0, text.data(), text.size()))) {
        return std::nullopt;
    }
    text.resize(size);
    return text;
}

Result write_file(FS_Archive sd, const char* path, const std::string& text) {
    const Utf16Path fs_path(path);
    FSUSER_DeleteFile(sd, fs_path.get());

    File file;
    Result result = FSUSER_OpenFile(file.out(), sd, fs_path.get(), FS_OPEN_WRITE | FS_OPEN_CREATE, 0);
    if (R_FAILED(result)) {
        return result;
    }
    u32 written = 0;
    result = FSFILE_Write(file.get(), &written, 0, text.data(), text.size(), FS_WRITE_FLUSH);
    return R_SUCCEEDED(result) && written != text.size() ? kBadData : result;
}

}  // namespace

u16 parse_port(std::string_view text) {
    u16 port = 0;
    const char* const end = text.data() + text.size();
    const auto [parsed_to, error] = std::from_chars(text.data(), end, port);
    return error == std::errc() && parsed_to == end ? port : 0;
}

SettingsStore::SettingsStore() {
    Archive sd;
    if (R_FAILED(open_sd(sd))) {
        return;
    }
    std::optional<std::string> text = read_file(sd.get(), kPath);
    if (!text) {
        // The app or the console stopped while it replaced the file.
        text = read_file(sd.get(), kNewPath);
    }
    if (text) {
        settings_ = parse(*text);
    }
}

Result SettingsStore::save(const Settings& settings) {
    {
        Archive sd;
        Result result = open_sd(sd);
        if (R_FAILED(result)) {
            return result;
        }
        // These fail when the folders exist. When they are missing, writing the file fails.
        for (const char* folder : {"/3ds", "/3ds/tman"}) {
            FSUSER_CreateDirectory(sd.get(), fsMakePath(PATH_ASCII, folder), 0);
        }
        if (R_FAILED(result = write_file(sd.get(), kNewPath, to_text(settings)))) {
            return result;
        }
    }

    const Result result = replace_sd_file(kNewPath, kPath);
    if (R_SUCCEEDED(result)) {
        settings_ = settings;
    }
    return result;
}

}  // namespace tman::sys
