// Migrated from FBI (source/core/task/dataop.*), MIT, Copyright (C) 2015-2019 Steveice10.
#include "install/data_operation.hpp"

#include <format>
#include <new>
#include <utility>

#include "system/error.hpp"
#include "system/fs.hpp"
#include "system/handle.hpp"
#include "system/http.hpp"
#include "system/sleep_lock.hpp"
#include "system/text.hpp"

namespace tman::install {
namespace {

constexpr u32 kDownloadBlockSize = 128 * 1024;
constexpr u32 kCopyBlockSize = 256 * 1024;
constexpr u64 kMeterIntervalMs = 1000;

Result check_running(const sys::Worker& worker) {
    if (worker.cancelled()) {
        return sys::kCancelled;
    }
    worker.wait_if_paused();
    return 0;
}

}  // namespace

DataOperation::DataOperation(Transfer transfer, std::vector<std::string> items, Destination& destination,
                             Prompts prompts)
    : transfer_(transfer), items_(std::move(items)), destination_(destination), prompts_(std::move(prompts)) {
    LightLock_Init(&progress_lock_);
    progress_.count = items_.size();
}

Result DataOperation::start() {
    return worker_.start([this](sys::Worker& worker) { return run(worker); }, sys::Worker::kInstallPriority);
}

Progress DataOperation::progress() const {
    const sys::LockGuard guard(progress_lock_);
    return progress_;
}

Result DataOperation::run(const sys::Worker& worker) {
    const sys::SleepLock sleep_lock;

    Result result = 0;
    for (std::size_t index = 0; index < items_.size();) {
        begin_progress(index);
        if (R_SUCCEEDED(result = check_running(worker))) {
            result = run_item(worker, index);
        }
        if (R_SUCCEEDED(result)) {
            installed_count_++;
            const Result deleted = transfer_ == Transfer::MoveFile ? sys::delete_sd_file(items_[index]) : 0;
            if (R_SUCCEEDED(delete_result_)) {
                delete_result_ = deleted;
            }
        }

        if (result == sys::kCancelled) {
            break;
        }
        const bool failed = R_FAILED(result) && result != sys::kSkipped;
        if (failed && prompts_.after_failure && index + 1 < items_.size()) {
            const std::string text = std::format("{}\n{} (0x{:08X})", sys::path_file(items_[index]),
                                                 sys::describe(result), static_cast<u32>(result));
            const Prompts::Failure answer = prompts_.after_failure(worker, text);
            if (answer == Prompts::Failure::Cancel) {
                result = sys::kCancelled;
                break;
            }
            if (answer == Prompts::Failure::Retry) {
                continue;
            }
        } else if (failed) {
            prompts_.show_error(worker, sys::error_text(destination_.failure_text(index), result));
            if (prompts_.confirm(worker, "Retry?")) {
                continue;
            }
        }
        index++;
    }
    return result;
}

Result DataOperation::run_item(const sys::Worker& worker, std::size_t index) {
    try {
        return transfer_ == Transfer::Download ? download_item(worker, index) : copy_item(worker, index);
    } catch (const std::bad_alloc&) {
        return sys::kOutOfMemory;
    }
}

Result DataOperation::download_item(const sys::Worker& worker, std::size_t index) {
    Handle handle = 0;
    bool first_block = true;
    u64 offset = 0;

    sys::DownloadCallbacks callbacks;
    callbacks.on_data = [&](std::span<const u8> block) -> Result {
        // An exception must not pass through curl.
        try {
            if (std::exchange(first_block, false)) {
                const Result result = destination_.open(worker, index, block, handle);
                if (R_FAILED(result)) {
                    return result;
                }
            }
            u32 bytes_written = 0;
            const Result result = destination_.write(handle, offset, block, bytes_written);
            offset += bytes_written;
            return result;
        } catch (const std::bad_alloc&) {
            return sys::kOutOfMemory;
        }
    };
    callbacks.check_running = [&] { return check_running(worker); };
    callbacks.on_progress = [this](u64 total, u64 done) { update_progress(total, done); };

    Result result = sys::download(items_[index], kDownloadBlockSize, callbacks);
    if (R_SUCCEEDED(result) && first_block) {
        // The server sent no data, or did not send its size.
        result = sys::kBadData;
    }
    return finish_item(index, handle, result);
}

Result DataOperation::copy_item(const sys::Worker& worker, std::size_t index) {
    const sys::Utf16Path path(items_[index]);
    sys::File source;
    Result result = FSUSER_OpenFileDirectly(source.out(), ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, ""), path.get(),
                                            FS_OPEN_READ, 0);
    u64 total = 0;
    if (R_FAILED(result) || R_FAILED(result = FSFILE_GetSize(source.get(), &total))) {
        return result;
    }
    if (total == 0) {
        return sys::kBadData;
    }

    std::vector<u8> block(kCopyBlockSize);
    Handle handle = 0;
    u64 done = 0;
    while (done < total && R_SUCCEEDED(result = check_running(worker))) {
        u32 bytes_read = 0;
        if (R_FAILED(result = FSFILE_Read(source.get(), &bytes_read, done, block.data(), block.size()))) {
            break;
        }
        if (bytes_read == 0) {
            result = sys::kBadData;
            break;
        }
        const std::span<const u8> data(block.data(), bytes_read);
        if (done == 0 && handle == 0 && R_FAILED(result = destination_.open(worker, index, data, handle))) {
            break;
        }
        u32 bytes_written = 0;
        if (R_FAILED(result = destination_.write(handle, done, data, bytes_written))) {
            break;
        }
        done += bytes_written;
        update_progress(total, done);
    }
    return finish_item(index, handle, result);
}

Result DataOperation::finish_item(std::size_t index, Handle handle, Result result) {
    if (handle == 0) {
        return result;
    }
    const Result close_result = destination_.close(index, R_SUCCEEDED(result), handle);
    return R_FAILED(result) ? result : close_result;
}

void DataOperation::begin_progress(std::size_t index) {
    const sys::LockGuard guard(progress_lock_);
    progress_ = {.index = index, .count = items_.size()};
    meter_ = {.updated = osGetTime()};
}

void DataOperation::update_progress(u64 total, u64 done) {
    const sys::LockGuard guard(progress_lock_);
    meter_.bytes_since_update += done - progress_.done;
    progress_.total = total;
    progress_.done = done;

    const u64 now = osGetTime();
    const u64 elapsed = now - meter_.updated;
    if (elapsed < kMeterIntervalMs) {
        return;
    }

    progress_.bytes_per_second = static_cast<u32>(meter_.bytes_since_update * 1000 / elapsed);
    progress_.remaining_seconds = 0;
    if (meter_.started != 0 && done > 0 && total > done) {
        progress_.remaining_seconds =
            static_cast<u32>(static_cast<double>(total - done) * (now - meter_.started) / 1000 / done);
    }
    if (meter_.started == 0 && done > 0) {
        meter_.started = now;
    }
    meter_.bytes_since_update = 0;
    meter_.updated = now;
}

}  // namespace tman::install
