// Migrated from FBI (source/core/task/task.*), MIT, Copyright (C) 2015-2019 Steveice10.
#include "system/task.hpp"

#include <format>
#include <new>
#include <utility>
#include <vector>

#include "system/error.hpp"

namespace tman::sys {
namespace {

constexpr std::size_t kStackSize = 0x10000;

// Signalled while workers may run.
KernelHandle run_event;
aptHookCookie apt_cookie;

void on_apt_event(APT_HookType hook, void*) {
    switch (hook) {
        case APTHOOK_ONRESTORE:
        case APTHOOK_ONWAKEUP:
            svcSignalEvent(run_event.get());
            break;
        case APTHOOK_ONSUSPEND:
        case APTHOOK_ONSLEEP:
            svcClearEvent(run_event.get());
            break;
        default:
            break;
    }
}

}  // namespace

TaskSystem::TaskSystem() {
    const Result result = svcCreateEvent(run_event.out(), RESET_STICKY);
    if (R_FAILED(result)) {
        panic(std::format("Failed to create task event: 0x{:08X}", static_cast<u32>(result)));
    }
    svcSignalEvent(run_event.get());
    aptHook(&apt_cookie, on_apt_event, nullptr);
}

TaskSystem::~TaskSystem() {
    aptUnhook(&apt_cookie);
    run_event.reset();
}

Worker::~Worker() {
    cancel();
    join();
}

Result Worker::start(Job job, int priority, int core) {
    cancel();
    join();

    result_ = svcCreateEvent(cancel_event_.out(), RESET_STICKY);
    if (R_FAILED(result_)) {
        return result_;
    }

    job_ = std::move(job);
    running_.store(true, std::memory_order_release);

    thread_ = threadCreate(entry, this, kStackSize, priority, core, false);
    if (thread_ == nullptr) {
        running_.store(false, std::memory_order_release);
        result_ = kThreadCreateFailed;
    }
    return result_;
}

void Worker::cancel() {
    if (cancel_event_) {
        svcSignalEvent(cancel_event_.get());
    }
}

void Worker::join() {
    if (thread_ != nullptr) {
        threadJoin(thread_, U64_MAX);
        threadFree(thread_);
        thread_ = nullptr;
    }
}

bool Worker::cancelled() const {
    return svcWaitSynchronization(cancel_event_.get(), 0) == 0;
}

void Worker::wait_if_paused() const {
    // Cancel also ends the wait. Otherwise closing the app from HOME Menu would never finish.
    wait_for(run_event.get());
}

bool Worker::wait_for(Handle event) const {
    return wait_for_any({&event, 1}).has_value();
}

std::optional<std::size_t> Worker::wait_for_any(std::span<const Handle> events) const {
    std::vector<Handle> handles = {cancel_event_.get()};
    handles.insert(handles.end(), events.begin(), events.end());

    s32 index = 0;
    const Result result = svcWaitSynchronizationN(&index, handles.data(), handles.size(), false, U64_MAX);
    if (R_FAILED(result) || index < 1) {
        return std::nullopt;
    }
    return index - 1;
}

void Worker::entry(void* self) {
    Worker& worker = *static_cast<Worker*>(self);
    try {
        worker.result_ = worker.job_(worker);
    } catch (const std::bad_alloc&) {
        worker.result_ = kOutOfMemory;
    }
    worker.running_.store(false, std::memory_order_release);
}

}  // namespace tman::sys
