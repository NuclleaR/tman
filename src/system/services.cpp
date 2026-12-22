// Migrated from FBI (source/fbi/main.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "system/services.hpp"

#include <malloc.h>

#include <format>

#include "system/error.hpp"
#include "system/handle.hpp"

namespace tman::sys {
namespace {

constexpr u32 kSocBufferAlign = 0x1000;
constexpr u32 kSocBufferSize = 0x100000;
constexpr u32 kSystemCoreLimitPercent = 30;

// Fallback for a .3dsx without access to am:net: the process ID becomes 0 while the
// service manager registers the app again, which removes the service access limits.
constexpr u32 kProcessPointer = 0xFFFF9004;
constexpr u32 kPidOffsetOld = 0xB4;
constexpr u32 kPidOffsetNew = 0xBC;

bool backdoor_ran = false;
bool is_new_3ds = false;
u32 old_pid = 0;

u32* pid_pointer() {
    const u32 process = *reinterpret_cast<volatile u32*>(kProcessPointer);
    return reinterpret_cast<u32*>(process + (is_new_3ds ? kPidOffsetNew : kPidOffsetOld));
}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
__attribute__((naked)) Result global_backdoor([[maybe_unused]] s32 (*callback)()) {
    asm volatile(
        "svc 0x30\n"
        "bx lr");
}
#pragma GCC diagnostic pop

s32 patch_pid() {
    u32* pid = pid_pointer();
    old_pid = *pid;
    *pid = 0;
    backdoor_ran = true;
    return 0;
}

s32 restore_pid() {
    *pid_pointer() = old_pid;
    backdoor_ran = true;
    return 0;
}

bool attempt_patch_pid() {
    backdoor_ran = false;
    APT_CheckNew3DS(&is_new_3ds);

    global_backdoor(patch_pid);
    srvExit();
    srvInit();
    global_backdoor(restore_pid);

    return backdoor_ran;
}

void exit_soc() {
    socExit();
}

}  // namespace

Services::Services() {
    gfxInitDefault();

    if (R_FAILED(start_services())) {
        if (!attempt_patch_pid()) {
            panic("Kernel backdoor not installed.\nPlease run a kernel exploit and try again.");
        }

        const Result result = start_services();
        if (R_FAILED(result)) {
            panic(std::format("Failed to initialize services: 0x{:08X}", static_cast<u32>(result)));
        }
    }

    // Optional: only the exact battery percentage needs it.
    if (R_SUCCEEDED(mcuHwcInit())) {
        exits_.push_back(mcuHwcExit);
    }

    osSetSpeedupEnable(true);

    APT_GetAppCpuTimeLimit(&old_cpu_limit_);
    const Result cpu_result = APT_SetAppCpuTimeLimit(kSystemCoreLimitPercent);
    if (R_FAILED(cpu_result)) {
        panic(std::format("Failed to set syscore CPU time limit: 0x{:08X}", static_cast<u32>(cpu_result)));
    }

    AM_InitializeExternalTitleDatabase(false);
}

Services::~Services() {
    if (old_cpu_limit_ != UINT32_MAX) {
        APT_SetAppCpuTimeLimit(old_cpu_limit_);
    }

    osSetSpeedupEnable(false);
    stop_services();
    gfxExit();
}

Result Services::start_services() {
    soc_buffer_.reset(static_cast<u32*>(memalign(kSocBufferAlign, kSocBufferSize)));
    if (soc_buffer_ == nullptr) {
        return kOutOfMemory;
    }

    KernelHandle am_access;
    Result result = srvGetServiceHandle(am_access.out(), "am:net");
    am_access.reset();

    const auto start = [&](Result (*init)(), void (*exit)()) {
        if (R_SUCCEEDED(result) && R_SUCCEEDED(result = init())) {
            exits_.push_back(exit);
        }
    };

    start(amInit, amExit);
    start(cfguInit, cfguExit);
    start(acInit, acExit);
    start(ptmuInit, ptmuExit);
    start(pxiDevInit, pxiDevExit);
    start([] { return httpcInit(0); }, httpcExit);

    if (R_SUCCEEDED(result) && R_SUCCEEDED(result = socInit(soc_buffer_.get(), kSocBufferSize))) {
        exits_.push_back(exit_soc);
    }

    if (R_FAILED(result)) {
        stop_services();
    }
    return result;
}

void Services::stop_services() {
    while (!exits_.empty()) {
        exits_.back()();
        exits_.pop_back();
    }
    soc_buffer_.reset();
}

}  // namespace tman::sys
