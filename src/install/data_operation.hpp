// Migrated from FBI (source/core/task/dataop.*), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>

#include <functional>
#include <span>
#include <string>
#include <vector>

#include "system/task.hpp"

namespace tman::install {

// Questions from the worker to the user. Both wait for the answer.
struct Prompts {
    std::function<void(const sys::Worker& worker, std::string text)> show_error;
    std::function<bool(const sys::Worker& worker, std::string text)> confirm;
    // After a failure while items are left. When it is missing, the two others are used.
    enum class Failure { Continue, Retry, Cancel };
    std::function<Failure(const sys::Worker& worker, std::string text)> after_failure = {};
};

// Receives the data of each item. Runs in the worker.
class Destination {
public:
    virtual ~Destination() = default;

    // The first block tells what the data is. Can wait for an answer from the user.
    virtual Result open(const sys::Worker& worker, std::size_t index, std::span<const u8> first_block,
                        Handle& handle) = 0;
    virtual Result write(Handle handle, u64 offset, std::span<const u8> data, u32& bytes_written) = 0;
    // Called for each opened handle. When the item failed, it removes the incomplete data.
    virtual Result close(std::size_t index, bool succeeded, Handle handle) = 0;
    // Text for the error dialog.
    virtual std::string failure_text(std::size_t index) const = 0;
};

enum class Transfer {
    Download,
    // The items are paths on the SD card.
    CopyFile,
    // The same, and deletes each file after its installation.
    MoveFile,
};

struct Progress {
    std::size_t index = 0;
    std::size_t count = 0;
    u64 done = 0;
    // 0 while it is not known.
    u64 total = 0;
    u32 bytes_per_second = 0;
    u32 remaining_seconds = 0;
};

// Moves items to a destination in the background. After an error it asks whether to retry.
class DataOperation {
public:
    // The destination must outlive the operation.
    DataOperation(Transfer transfer, std::vector<std::string> items, Destination& destination, Prompts prompts);

    Result start();
    void cancel() { worker_.cancel(); }

    bool running() const { return worker_.running(); }
    // Result of the last item, or kCancelled. Valid when the operation is not running.
    Result result() const { return worker_.result(); }

    const std::vector<std::string>& items() const { return items_; }
    // Valid when the operation is not running.
    std::size_t installed_count() const { return installed_count_; }
    // The first error of a deletion after an installation.
    Result delete_result() const { return delete_result_; }
    Progress progress() const;

private:
    // Speed and remaining time, updated each second.
    struct Meter {
        u64 started = 0;
        u64 updated = 0;
        u64 bytes_since_update = 0;
    };

    // These run in the worker.
    Result run(const sys::Worker& worker);
    Result run_item(const sys::Worker& worker, std::size_t index);
    Result download_item(const sys::Worker& worker, std::size_t index);
    Result copy_item(const sys::Worker& worker, std::size_t index);
    Result finish_item(std::size_t index, Handle handle, Result result);
    void begin_progress(std::size_t index);
    void update_progress(u64 total, u64 done);

    Transfer transfer_;
    std::vector<std::string> items_;
    Destination& destination_;
    Prompts prompts_;
    std::size_t installed_count_ = 0;
    Result delete_result_ = 0;

    mutable LightLock progress_lock_;
    Progress progress_;
    Meter meter_;

    // Last member: its destructor stops the thread that uses the others.
    sys::Worker worker_;
};

}  // namespace tman::install
