// Rules migrated from FBI (source/fbi/action/{pastecontents,deletecontents}.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "files/file_operation.hpp"

#include <strings.h>

#include <algorithm>
#include <expected>
#include <format>
#include <map>
#include <string_view>
#include <utility>

#include "system/error.hpp"
#include "system/fs.hpp"
#include "system/sleep_lock.hpp"
#include "system/text.hpp"

namespace tman::files {
namespace {

using sys::PathKind;

constexpr u32 kCopyBlockSize = 256 * 1024;
constexpr std::size_t kEntriesPerRead = 32;

Result check_running(const sys::Worker& worker) {
    worker.wait_if_paused();
    return worker.cancelled() ? sys::kCancelled : 0;
}

u64 round_up(u64 size, u32 cluster_size) {
    return cluster_size == 0 ? size : (size + cluster_size - 1) / cluster_size * cluster_size;
}

// Only this attribute is copied. The system sets the others itself.
u32 copied_attributes(u32 attributes) {
    return attributes & FS_ATTRIBUTE_HIDDEN;
}

}  // namespace

FileOperation::FileOperation(Request request, OperationPrompts prompts)
    : request_(std::move(request)),
      prompts_(std::move(prompts)),
      base_length_(sys::parent_path(request_.sources.front()).size()) {
    LightLock_Init(&progress_lock_);
}

Result FileOperation::start() {
    return worker_.start([this](sys::Worker& worker) { return run(worker); }, sys::Worker::kInstallPriority);
}

FileOperation::Progress FileOperation::progress() const {
    const sys::LockGuard guard(progress_lock_);
    return progress_;
}

void FileOperation::show_item(const std::string& path) {
    const sys::LockGuard guard(progress_lock_);
    progress_.path = path;
}

void FileOperation::finish_item() {
    const sys::LockGuard guard(progress_lock_);
    progress_.done++;
}

std::string FileOperation::target_of(const std::string& path) const {
    return request_.destination + path.substr(base_length_);
}

Result FileOperation::fail(const char* action, const std::string& path, Result result) {
    if (result != sys::kCancelled) {
        failure_ = std::format("Failed to {} {}.\n{} (0x{:08X})", action, sys::path_file(path), sys::describe(result),
                               static_cast<u32>(result));
    }
    return result;
}

Result FileOperation::fail_gone(const std::string& path) {
    failure_ = std::format("{} is not on the SD card any more.", sys::path_file(path));
    return sys::kInvalidArgument;
}

Result FileOperation::fail_space(u64 needed, u64 free) {
    failure_ = std::format("There is not enough space on the SD card.\nNeeded: {}\nFree: {}",
                           sys::format_size(needed), sys::format_size(free));
    return sys::kOutOfRange;
}

Result FileOperation::run(const sys::Worker& worker) {
    const sys::SleepLock sleep_lock;

    Result result = sys::open_sd(sd_);
    if (R_FAILED(result)) {
        return fail("open", "/", result);
    }

    if (request_.kind == Kind::Move) {
        {
            const sys::LockGuard guard(progress_lock_);
            progress_.scanning = false;
            progress_.total = request_.sources.size();
        }
        if (R_FAILED(result = move_all(worker))) {
            find_remaining();
        }
        return result;
    }

    if (R_FAILED(result = scan(worker))) {
        return result;
    }
    if (request_.kind == Kind::Delete) {
        if (!prompts_.confirm_delete(worker, totals_)) {
            declined_ = true;
            return sys::kCancelled;
        }
    } else if (R_FAILED(result = check_space())) {
        return result;
    }

    {
        const sys::LockGuard guard(progress_lock_);
        progress_.scanning = false;
        progress_.done = 0;
        progress_.total = entries_.size();
        progress_.bytes_total = request_.kind == Kind::Copy ? totals_.bytes : 0;
    }
    return request_.kind == Kind::Delete ? remove_all(worker) : copy_all(worker);
}

Result FileOperation::scan(const sys::Worker& worker) {
    // The list of their folder tells the attributes of the sources, and which ones are gone.
    const std::string folder(sys::parent_path(request_.sources.front()));
    std::vector<Entry> found;
    Result result = list_folder(worker, folder, found);
    if (R_FAILED(result)) {
        return R_SUMMARY(result) == RS_NOTFOUND ? fail_gone(request_.sources.front()) : fail("read", folder, result);
    }
    std::map<std::string_view, const Entry*> by_path;
    for (const Entry& entry : found) {
        by_path.emplace(entry.path, &entry);
    }
    for (const std::string& source : request_.sources) {
        const auto entry = by_path.find(source);
        if (entry == by_path.end()) {
            return fail_gone(source);
        }
        entries_.push_back(*entry->second);
    }

    const std::expected<sys::FreeSpace, Result> space = sys::sd_free_space();
    const u32 cluster_size = space ? space->cluster_size : 0;

    // The contents of folders are added at the end while this runs.
    for (std::size_t i = 0; i < entries_.size(); i++) {
        if (R_FAILED(result = check_running(worker))) {
            return result;
        }
        const Entry entry = entries_[i];
        show_item(entry.path);
        finish_item();
        (entry.is_folder ? totals_.folders : totals_.files)++;
        totals_.hidden += (entry.attributes & FS_ATTRIBUTE_HIDDEN) != 0;
        totals_.bytes += entry.size;

        if (request_.kind == Kind::Copy) {
            // Nothing can exist in a folder that is new.
            if (!entry.parent || entries_[*entry.parent].target_exists) {
                const std::expected<PathKind, Result> kind = sys::path_kind(sd_.get(), target_of(entry.path));
                if (!kind) {
                    return fail("read", target_of(entry.path), kind.error());
                }
                entries_[i].target_exists = *kind != PathKind::Missing;
            }
            if (!entry.is_folder && !entries_[i].target_exists) {
                needed_space_ += round_up(entry.size, cluster_size);
            }
        }

        if (entry.is_folder) {
            found.clear();
            if (R_FAILED(result = list_folder(worker, entry.path, found))) {
                return fail("read", entry.path, result);
            }
            for (Entry& child : found) {
                child.parent = i;
                entries_.push_back(std::move(child));
            }
        }
    }
    return 0;
}

Result FileOperation::list_folder(const sys::Worker& worker, const std::string& path, std::vector<Entry>& entries) {
    const sys::Utf16Path fs_path(path);
    sys::Directory directory;
    Result result = FSUSER_OpenDirectory(directory.out(), sd_.get(), fs_path.get());
    if (R_FAILED(result)) {
        return result;
    }

    std::vector<FS_DirectoryEntry> batch(kEntriesPerRead);
    while (R_SUCCEEDED(result = check_running(worker))) {
        u32 count = 0;
        if (R_FAILED(result = FSDIR_Read(directory.get(), &count, batch.size(), batch.data())) || count == 0) {
            break;
        }
        for (std::size_t i = 0; i < count; i++) {
            const FS_DirectoryEntry& found = batch[i];
            const bool is_folder = (found.attributes & FS_ATTRIBUTE_DIRECTORY) != 0;
            entries.push_back({.path = path + sys::to_utf8(found.name) + (is_folder ? "/" : ""),
                               .is_folder = is_folder,
                               .attributes = found.attributes,
                               .size = is_folder ? 0 : found.fileSize});
        }
    }
    return result;
}

Result FileOperation::check_space() {
    const std::expected<sys::FreeSpace, Result> space = sys::sd_free_space();
    if (!space) {
        failure_ = sys::error_text("Failed to read the free space.", space.error());
        return space.error();
    }
    return needed_space_ > space->bytes ? fail_space(needed_space_, space->bytes) : 0;
}

Result FileOperation::check_duplicate_space(const Entry& folder) {
    const std::expected<sys::FreeSpace, Result> space = sys::sd_free_space();
    if (!space) {
        failure_ = sys::error_text("Failed to read the free space.", space.error());
        return space.error();
    }
    // The contents come after their folder.
    const std::size_t first = &folder - entries_.data();
    std::vector<bool> inside(entries_.size());
    inside[first] = true;
    u64 needed = 0;
    for (std::size_t i = first + 1; i < entries_.size(); i++) {
        const Entry& entry = entries_[i];
        inside[i] = entry.parent && inside[*entry.parent];
        if (inside[i]) {
            needed += round_up(entry.size, space->cluster_size);
        }
    }
    return needed > space->bytes ? fail_space(needed, space->bytes) : 0;
}

Result FileOperation::remove_all(const sys::Worker& worker) {
    // From the end, because a folder must be empty.
    for (std::size_t i = entries_.size(); i-- > 0;) {
        const Entry& entry = entries_[i];
        Result result = check_running(worker);
        if (R_FAILED(result)) {
            return result;
        }
        show_item(entry.path);
        const sys::Utf16Path path(entry.is_folder ? entry.path.substr(0, entry.path.size() - 1) : entry.path);
        result = entry.is_folder ? FSUSER_DeleteDirectory(sd_.get(), path.get())
                                 : FSUSER_DeleteFile(sd_.get(), path.get());
        if (R_FAILED(result)) {
            return fail("delete", entry.path, result);
        }
        finish_item();
    }
    return 0;
}

Result FileOperation::copy_all(const sys::Worker& worker) {
    block_.resize(kCopyBlockSize);
    for (Entry& entry : entries_) {
        const Result result = copy_entry(worker, entry);
        if (R_FAILED(result)) {
            return result;
        }
        if (!entry.skipped) {
            finish_item();
            continue;
        }
        const sys::LockGuard guard(progress_lock_);
        progress_.total--;
        progress_.bytes_total -= entry.size;
    }
    return 0;
}

Result FileOperation::copy_entry(const sys::Worker& worker, Entry& entry) {
    if (entry.parent && entries_[*entry.parent].skipped) {
        entry.skipped = true;
        return 0;
    }
    Result result = check_running(worker);
    if (R_FAILED(result)) {
        return result;
    }
    show_item(entry.path);

    // The folder can have another name at the destination.
    std::string target = entry.parent ? entries_[*entry.parent].target +
                                            entry.path.substr(entries_[*entry.parent].path.size())
                                      : target_of(entry.path);
    Decision decision = Decision::Write;
    bool exists = false;
    if (R_FAILED(result = resolve(worker, entry.path, target, entry.is_folder, decision, exists))) {
        return result;
    }
    if (decision == Decision::Skip) {
        entry.skipped = true;
        return 0;
    }
    if (!entry.is_folder) {
        return copy_file(worker, entry, target);
    }
    if (decision == Decision::Duplicate && R_FAILED(result = check_duplicate_space(entry))) {
        return result;
    }
    entry.target = target;
    if (exists) {
        return 0;
    }
    const sys::Utf16Path path(target.substr(0, target.size() - 1));
    result = FSUSER_CreateDirectory(sd_.get(), path.get(), copied_attributes(entry.attributes));
    return R_FAILED(result) ? fail("create", target, result) : 0;
}

Result FileOperation::copy_file(const sys::Worker& worker, const Entry& entry, const std::string& target) {
    if (entry.target_exists) {
        // The scan did not count this file.
        const std::expected<sys::FreeSpace, Result> space = sys::sd_free_space();
        if (space && round_up(entry.size, space->cluster_size) > space->bytes) {
            return fail_space(round_up(entry.size, space->cluster_size), space->bytes);
        }
    }

    // An incomplete file never has the final name.
    const std::expected<std::string, Result> temporary = sys::free_path(sd_.get(), target, ".tman-new");
    if (!temporary) {
        return fail("copy", entry.path, temporary.error());
    }
    Result result = copy_data(worker, entry, *temporary);
    if (R_SUCCEEDED(result)) {
        result = sys::replace_file(sd_.get(), *temporary, target);
    }
    if (R_FAILED(result)) {
        const sys::Utf16Path path(*temporary);
        FSUSER_DeleteFile(sd_.get(), path.get());
        return fail("copy", entry.path, result);
    }
    return 0;
}

Result FileOperation::copy_data(const sys::Worker& worker, const Entry& entry, const std::string& target) {
    const sys::Utf16Path source_path(entry.path);
    const sys::Utf16Path target_path(target);
    sys::File source;
    sys::File copy;
    u64 size = 0;
    Result result = FSUSER_OpenFile(source.out(), sd_.get(), source_path.get(), FS_OPEN_READ, 0);
    if (R_FAILED(result) || R_FAILED(result = FSFILE_GetSize(source.get(), &size)) ||
        R_FAILED(result = FSUSER_OpenFile(copy.out(), sd_.get(), target_path.get(), FS_OPEN_WRITE | FS_OPEN_CREATE,
                                          copied_attributes(entry.attributes)))) {
        return result;
    }

    for (u64 done = 0; done < size;) {
        if (R_FAILED(result = check_running(worker))) {
            return result;
        }
        u32 bytes_read = 0;
        if (R_FAILED(result = FSFILE_Read(source.get(), &bytes_read, done, block_.data(), block_.size()))) {
            return result;
        }
        u32 bytes_written = 0;
        if (bytes_read != 0) {
            result = FSFILE_Write(copy.get(), &bytes_written, done, block_.data(), bytes_read, 0);
        }
        if (R_FAILED(result)) {
            return result;
        }
        if (bytes_read == 0 || bytes_written != bytes_read) {
            return sys::kBadData;
        }
        done += bytes_written;
        const sys::LockGuard guard(progress_lock_);
        progress_.bytes_done += bytes_written;
    }

    if (R_FAILED(result = FSFILE_Flush(copy.get()))) {
        return result;
    }
    // The system can report a problem with the card only here.
    return FSFILE_Close(copy.release());
}

Result FileOperation::move_all(const sys::Worker& worker) {
    struct Step {
        std::string path;
        bool is_folder;
        bool is_source;
        // The contents of this folder were moved, so it goes away when nothing was skipped.
        bool merged = false;
    };
    // The next step is the last one.
    std::vector<Step> steps;
    for (std::size_t i = request_.sources.size(); i-- > 0;) {
        const std::string& source = request_.sources[i];
        steps.push_back({.path = source, .is_folder = source.ends_with('/'), .is_source = true});
    }

    while (!steps.empty()) {
        const Step step = std::move(steps.back());
        steps.pop_back();
        Result result = check_running(worker);
        if (R_FAILED(result)) {
            return result;
        }
        show_item(step.path);

        if (step.merged) {
            std::vector<Entry> left;
            result = list_folder(worker, step.path, left);
            if (R_SUCCEEDED(result) && left.empty()) {
                const sys::Utf16Path path(step.path.substr(0, step.path.size() - 1));
                result = FSUSER_DeleteDirectory(sd_.get(), path.get());
            }
            if (R_FAILED(result)) {
                return fail("move", step.path, result);
            }
            if (step.is_source && left.empty()) {
                finish_item();
            }
            continue;
        }

        const std::expected<PathKind, Result> kind = sys::path_kind(sd_.get(), step.path);
        if (!kind) {
            return fail("move", step.path, kind.error());
        }
        if (*kind == PathKind::Missing) {
            return fail_gone(step.path);
        }

        std::string target = target_of(step.path);
        Decision decision = Decision::Write;
        bool exists = false;
        if (R_FAILED(result = resolve(worker, step.path, target, step.is_folder, decision, exists))) {
            return result;
        }
        if (decision == Decision::Skip) {
            continue;
        }
        if (step.is_folder && exists) {
            std::vector<Entry> contents;
            if (R_FAILED(result = list_folder(worker, step.path, contents))) {
                return fail("move", step.path, result);
            }
            steps.push_back({.path = step.path, .is_folder = true, .is_source = step.is_source, .merged = true});
            for (Entry& entry : contents) {
                steps.push_back({.path = std::move(entry.path), .is_folder = entry.is_folder, .is_source = false});
            }
            continue;
        }
        result = step.is_folder ? sys::move_path(sd_.get(), step.path, target, true)
                                : sys::replace_file(sd_.get(), step.path, target);
        if (R_FAILED(result)) {
            return fail("move", step.path, result);
        }
        if (step.is_source) {
            finish_item();
        }
    }
    return 0;
}

void FileOperation::find_remaining() {
    for (const std::string& source : request_.sources) {
        const std::expected<PathKind, Result> kind = sys::path_kind(sd_.get(), source);
        if (!kind || *kind != PathKind::Missing) {
            remaining_.push_back(source);
        }
    }
}

Result FileOperation::resolve(const sys::Worker& worker, const std::string& source, std::string& target,
                              bool is_folder, Decision& decision, bool& exists) {
    const std::expected<PathKind, Result> kind = sys::path_kind(sd_.get(), target);
    if (!kind) {
        return fail("read", target, kind.error());
    }
    exists = *kind != PathKind::Missing;
    if (!exists) {
        decision = Decision::Write;
        return 0;
    }

    const bool same_item = strcasecmp(source.c_str(), target.c_str()) == 0;
    Conflict conflict{.name = std::string(sys::path_file(target)),
                      .source_is_folder = is_folder,
                      .existing_is_folder = *kind == PathKind::Folder,
                      // A folder can have more conflicts inside, but not when it gets another name.
                      .more_items = request_.sources.size() > 1 || (request_.sources.front().ends_with('/') && !same_item),
                      .same_item = same_item};
    std::optional<Decision>& answer_for_all = is_folder ? folder_answer_ : file_answer_;
    if (conflict.same_kind() && answer_for_all) {
        decision = *answer_for_all;
    } else {
        if (conflict.can_proceed() && !is_folder) {
            const std::expected<u64, Result> source_size = sys::file_size(sd_.get(), source);
            const std::expected<u64, Result> existing_size = sys::file_size(sd_.get(), target);
            if (!source_size || !existing_size) {
                return !source_size ? fail("read", source, source_size.error())
                                    : fail("read", target, existing_size.error());
            }
            conflict.source_size = *source_size;
            conflict.existing_size = *existing_size;
        }

        const ConflictAnswer answer = prompts_.resolve(worker, conflict);
        switch (answer) {
            case ConflictAnswer::Cancel:
                return sys::kCancelled;
            case ConflictAnswer::Duplicate:
            case ConflictAnswer::DuplicateAll:
                decision = Decision::Duplicate;
                break;
            case ConflictAnswer::Proceed:
            case ConflictAnswer::ProceedAll:
                decision = conflict.can_proceed() ? Decision::Write : Decision::Skip;
                break;
            case ConflictAnswer::Skip:
            case ConflictAnswer::SkipAll:
                decision = Decision::Skip;
                break;
        }
        if (conflict.same_kind() && (answer == ConflictAnswer::DuplicateAll || answer == ConflictAnswer::ProceedAll ||
                                     answer == ConflictAnswer::SkipAll)) {
            answer_for_all = decision;
        }
    }

    if (decision == Decision::Duplicate) {
        std::expected<std::string, Result> duplicate = sys::duplicate_path(sd_.get(), target, is_folder);
        if (!duplicate) {
            return fail("copy", source, duplicate.error());
        }
        target = std::move(*duplicate) + (is_folder ? "/" : "");
        exists = false;
    }
    return 0;
}

}  // namespace tman::files
