// Rules migrated from FBI (source/fbi/action/{pastecontents,deletecontents}.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "system/handle.hpp"
#include "system/task.hpp"

namespace tman::files {

struct Totals {
    u32 files = 0;
    u32 folders = 0;
    // Part of the files and folders.
    u32 hidden = 0;
    u64 bytes = 0;
};

// Something at the destination has the name of an item.
struct Conflict {
    std::string name;
    bool source_is_folder;
    bool existing_is_folder;
    // For two files.
    u64 source_size = 0;
    u64 existing_size = 0;
    // False when the operation has no other items.
    bool more_items = true;
    // The item is pasted into its own folder, so it is in conflict with itself.
    bool same_item = false;

    bool same_kind() const { return source_is_folder == existing_is_folder; }
    // A file and a folder cannot replace each other, and an item cannot replace itself.
    bool can_proceed() const { return same_kind() && !same_item; }
};

// Proceed replaces a file and merges a folder. Duplicate gives the new item another name.
// "All" is for the rest of the files, or of the folders.
enum class ConflictAnswer { Duplicate, DuplicateAll, Proceed, ProceedAll, Skip, SkipAll, Cancel };

// Questions from the worker to the user. Both wait for the answer.
struct OperationPrompts {
    std::function<bool(const sys::Worker& worker, const Totals& totals)> confirm_delete;
    std::function<ConflictAnswer(const sys::Worker& worker, const Conflict& conflict)> resolve;
};

// Copies, moves or deletes files and folders with their contents, in the background.
class FileOperation {
public:
    enum class Kind { Copy, Move, Delete };

    struct Request {
        Kind kind;
        // Paths from one folder. Folders end with a slash.
        std::vector<std::string> sources;
        // A folder, with a slash at the end. Not for Delete. For Copy it can be the folder of the sources.
        std::string destination = {};
    };

    struct Progress {
        // Counting the items comes first. Move does not need it.
        bool scanning = true;
        std::string path;
        u32 done = 0;
        // 0 while it is not known.
        u32 total = 0;
        // Only for Copy.
        u64 bytes_done = 0;
        u64 bytes_total = 0;
    };

    FileOperation(Request request, OperationPrompts prompts);

    Result start();
    void cancel() { worker_.cancel(); }

    const Request& request() const { return request_; }
    bool running() const { return worker_.running(); }
    Progress progress() const;

    // These are valid when the operation is not running.
    // kCancelled when the user stopped it.
    Result result() const { return worker_.result(); }
    // The user did not confirm the deletion.
    bool declined() const { return declined_; }
    // The item and the reason, after an error.
    const std::string& failure() const { return failure_; }
    // The sources that Move left in their old place. Only after an error or Cancel.
    const std::vector<std::string>& remaining() const { return remaining_; }

private:
    struct Entry {
        std::string path;
        bool is_folder;
        u32 attributes = 0;
        u64 size = 0;
        // Index of the folder that holds it. Empty for a source.
        std::optional<std::size_t> parent = {};
        // Only for Copy: something has this name at the destination.
        bool target_exists = false;
        // Only for a folder that is copied: its path at the destination.
        std::string target = {};
        bool skipped = false;
    };

    enum class Decision { Write, Duplicate, Skip };

    // These run in the worker.
    Result run(const sys::Worker& worker);
    Result scan(const sys::Worker& worker);
    Result list_folder(const sys::Worker& worker, const std::string& path, std::vector<Entry>& entries);
    Result check_space();
    // For a folder that gets another name. The scan did not count what has an equal name at the destination.
    Result check_duplicate_space(const Entry& folder);
    Result remove_all(const sys::Worker& worker);
    Result copy_all(const sys::Worker& worker);
    Result copy_entry(const sys::Worker& worker, Entry& entry);
    Result copy_file(const sys::Worker& worker, const Entry& entry, const std::string& target);
    Result copy_data(const sys::Worker& worker, const Entry& entry, const std::string& target);
    Result move_all(const sys::Worker& worker);
    void find_remaining();
    // Asks the user when the target exists. Returns kCancelled for Cancel.
    // For Duplicate, the target changes to a path that nothing uses.
    Result resolve(const sys::Worker& worker, const std::string& source, std::string& target, bool is_folder,
                   Decision& decision, bool& exists);
    std::string target_of(const std::string& path) const;
    // Keeps the reason and returns the result.
    Result fail(const char* action, const std::string& path, Result result);
    Result fail_gone(const std::string& path);
    Result fail_space(u64 needed, u64 free);
    void show_item(const std::string& path);
    void finish_item();

    const Request request_;
    const OperationPrompts prompts_;
    // Length of the folder that holds the sources.
    std::size_t base_length_ = 0;

    sys::Archive sd_;
    // A folder always comes before its contents.
    std::vector<Entry> entries_;
    Totals totals_;
    // The space that files with new names need.
    u64 needed_space_ = 0;
    std::vector<u8> block_;
    std::optional<Decision> file_answer_;
    std::optional<Decision> folder_answer_;
    bool declined_ = false;
    std::string failure_;
    std::vector<std::string> remaining_;

    mutable LightLock progress_lock_;
    Progress progress_;

    // Last member: its destructor stops the thread that uses the others.
    sys::Worker worker_;
};

}  // namespace tman::files
