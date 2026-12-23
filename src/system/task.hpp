// Migrated from FBI (source/core/task/task.*), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>

#include <atomic>
#include <cstddef>
#include <functional>
#include <optional>
#include <span>

#include "system/handle.hpp"

namespace tman::sys {

// Tracks HOME Menu suspend and sleep, so that workers can stop at a safe point.
// One instance must live as long as any Worker.
class TaskSystem {
public:
    TaskSystem();
    ~TaskSystem();

    TaskSystem(const TaskSystem&) = delete;
    TaskSystem& operator=(const TaskSystem&) = delete;
};

// One background job. The destructor cancels the job and waits for its end.
class Worker {
public:
    // Priorities and cores used by FBI.
    static constexpr int kInstallPriority = 0x18;
    static constexpr int kListPriority = 0x19;
    static constexpr int kCameraPriority = 0x1A;
    static constexpr int kBackgroundPriority = 0x1A;
    static constexpr int kAppCore = 0;
    static constexpr int kSystemCore = 1;

    // The job gets its own Worker, to call wait_if_paused() and cancelled().
    using Job = std::function<Result(Worker&)>;

    Worker() = default;
    ~Worker();

    Worker(const Worker&) = delete;
    Worker& operator=(const Worker&) = delete;

    // Cancels a running job first.
    Result start(Job job, int priority, int core = kSystemCore);
    void cancel();
    void join();

    bool running() const { return running_.load(std::memory_order_acquire); }
    // Valid when the job is not running.
    Result result() const { return result_; }

    // For the job.
    bool cancelled() const;
    void wait_if_paused() const;
    // Waits for an event. Returns false when the job was cancelled first.
    bool wait_for(Handle event) const;
    // Waits for one of a few events and returns its index. Returns nothing when the job was cancelled first.
    std::optional<std::size_t> wait_for_any(std::span<const Handle> events) const;

private:
    static void entry(void* self);

    Job job_;
    KernelHandle cancel_event_;
    Thread thread_ = nullptr;
    std::atomic<bool> running_ = false;
    Result result_ = 0;
};

}  // namespace tman::sys
