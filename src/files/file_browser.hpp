// Migrated from FBI (source/fbi/task/listfiles.*, source/fbi/files.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>

#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "system/task.hpp"
#include "system/texture.hpp"

namespace tman::files {

struct Item {
    enum class Kind { Folder, Cia, File };

    std::string name;
    // Folders end with a slash.
    std::string path;
    Kind kind;
    bool hidden;
    // 0 for a folder.
    u64 size;

    bool is_folder() const { return kind == Kind::Folder; }
};

struct CiaInfo {
    // False when the system cannot read the file as a CIA. Then the other fields are empty.
    bool valid = false;

    u64 title_id = 0;
    u16 version = 0;
    u64 installed_size = 0;

    // Empty when the CIA has no metadata.
    std::string name;
    std::string description;
    std::string publisher;
    u32 region = 0;
    // Null when the CIA has no icon.
    std::shared_ptr<sys::Texture> icon;
};

// Folders and files on the SD card. A worker reads them, so the main thread never waits for the card.
class FileBrowser {
public:
    enum class State { Loading, Ready, Failed };

    static constexpr const char* kRoot = "/";

    // Shows another folder, without marks. Selects the item with the given path, or the first one.
    void open(std::string folder, std::string select_path = {});
    // Reads the folder again. The old items stay until then. Keeps the marks, and selects the item with the
    // given path, or keeps the selection. When that item is gone, the position stays.
    void reload(std::string select_path = {});
    // Reads the folder again when this changes.
    void show_hidden(bool show);
    // Call once per frame on the main thread.
    void update();

    // False until the first open().
    bool opened() const { return !folder_.empty(); }
    State state() const { return state_; }
    // The reason, when the state is Failed.
    Result error() const { return error_; }

    const std::string& folder() const { return folder_; }
    bool in_root() const { return folder_ == kRoot; }
    const std::vector<Item>& items() const { return items_; }

    std::size_t selected_index() const { return selected_; }
    // Null when the folder is empty or not loaded.
    const Item* selected() const { return selected_ < items_.size() ? &items_[selected_] : nullptr; }
    void select(std::size_t index);

    bool marked(std::size_t index) const { return marks_.contains(items_[index].path); }
    std::size_t mark_count() const { return marks_.size(); }
    void toggle_mark(std::size_t index);
    void mark_all();
    void clear_marks();
    std::size_t cia_count() const { return cia_count_; }
    // What an action works on: the marked items, or the selected one when nothing is marked.
    std::vector<Item> targets() const;
    std::size_t target_cia_count() const;

    // Null when no CIA is selected, and until it is read.
    const CiaInfo* selected_cia() const;

    // Reads the icons of the CIA files from first to last, without last. Call every frame while they are visible.
    void want_icons(std::size_t first, std::size_t last);
    // Null for the placeholder.
    const sys::Texture* icon(std::size_t index) const;

private:
    enum class Job { None, ReadFolder, ReadCia };

    void start_reading();
    void finish_job();
    void finish_folder();
    void count_cias();
    void start_job();
    // The next CIA to read: the selected one, or one of the wanted icons. Null when there is none.
    const Item* next_cia() const;

    // These run in the worker and use only the job_ members.
    Result read_folder(const sys::Worker& worker);
    Result read_cia();

    State state_ = State::Loading;
    Result error_ = 0;
    bool show_hidden_ = false;
    std::string folder_;
    // Selected when the folder is read. Empty keeps the selection.
    std::string select_path_;
    std::vector<Item> items_;
    std::size_t selected_ = 0;
    std::set<std::string> marks_;
    std::size_t cia_count_ = 0;
    std::size_t marked_cia_count_ = 0;

    // The file that cia_ belongs to.
    std::string cia_path_;
    CiaInfo cia_;
    // By path, for this folder. Null for a CIA without an icon.
    std::map<std::string, std::shared_ptr<sys::Texture>> icons_;
    std::size_t first_wanted_ = 0;
    std::size_t last_wanted_ = 0;

    // The main thread touches these only while the worker does not run.
    Job job_ = Job::None;
    std::string job_path_;
    bool job_hidden_ = false;
    std::vector<Item> job_items_;
    CiaInfo job_cia_;
    std::optional<sys::IconImage> job_icon_;
    // The folder was opened or read again after the job started, so its result is too old.
    bool job_outdated_ = false;

    // Last member: its destructor stops the thread that uses the others.
    sys::Worker worker_;
};

}  // namespace tman::files
