// Migrated from FBI (source/fbi/task/listfiles.*, source/fbi/files.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "system/task.hpp"
#include "system/texture.hpp"

namespace tman::install {

struct SdEntry {
    enum class Kind { Folder, Cia };

    std::string name;
    // Folders end with a slash.
    std::string path;
    Kind kind;
};

struct CiaInfo {
    // False when the system cannot read the file as a CIA. Then only file_size is set.
    bool valid = false;
    u64 file_size = 0;

    u64 title_id = 0;
    u16 version = 0;
    u64 installed_size = 0;

    // Empty when the CIA has no metadata.
    std::string name;
    std::string description;
    std::string publisher;
    u32 region = 0;
    // Null when the CIA has no icon.
    std::unique_ptr<sys::Texture> icon;
};

// Folders and CIA files on the SD card. A worker reads them, so the main thread never waits for the card.
class SdBrowser {
public:
    enum class State { Loading, Ready, Failed };

    static constexpr const char* kRoot = "/";

    SdBrowser();

    // Shows another folder. Selects the entry with the given path, or the first one.
    void open(std::string folder, std::string select_path = {});
    // Reads the folder again. Keeps the selection, or its position when the entry is gone.
    void reload();
    // Call once per frame on the main thread.
    void update();

    State state() const { return state_; }
    // The reason, when the state is Failed.
    Result error() const { return error_; }

    const std::string& folder() const { return folder_; }
    const std::vector<SdEntry>& entries() const { return entries_; }

    std::size_t selected_index() const { return selected_; }
    // Null when the folder is empty or not loaded.
    const SdEntry* selected() const { return selected_ < entries_.size() ? &entries_[selected_] : nullptr; }
    void select(std::size_t index);

    // Null for a folder, and until the selected file is read.
    const CiaInfo* selected_cia() const;

private:
    enum class Job { None, ReadFolder, ReadCia };

    void finish_job();
    void start_job();

    // These run in the worker and use only the job_ members.
    Result read_folder(const sys::Worker& worker);
    Result read_cia();

    State state_ = State::Loading;
    Result error_ = 0;
    std::string folder_;
    std::string select_path_;
    // Used when select_path_ is not in the folder.
    std::size_t select_index_ = 0;
    std::vector<SdEntry> entries_;
    std::size_t selected_ = 0;

    // The file that cia_ belongs to.
    std::string cia_path_;
    CiaInfo cia_;

    // The main thread touches these only while the worker does not run.
    Job job_ = Job::None;
    std::string job_path_;
    std::vector<SdEntry> job_entries_;
    CiaInfo job_cia_;
    std::optional<sys::IconImage> job_icon_;

    // Last member: its destructor stops the thread that uses the others.
    sys::Worker worker_;
};

}  // namespace tman::install
