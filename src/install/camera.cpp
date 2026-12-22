// Migrated from FBI (source/core/task/capturecam.*), MIT, Copyright (C) 2015-2019 Steveice10.
#include "install/camera.hpp"

#include <algorithm>
#include <optional>

#include "system/handle.hpp"

namespace tman::install {
namespace {

constexpr std::size_t kPixels = std::size_t{Camera::kWidth} * Camera::kHeight;
constexpr u32 kBufferSize = kPixels * sizeof(u16);
constexpr s64 kBusyWait = 1'000'000;

}  // namespace

Camera::Camera() : picture_(kPixels) {
    LightLock_Init(&lock_);
}

Result Camera::start(Lens lens) {
    stop();
    fresh_ = false;
    return worker_.start([this, lens](sys::Worker& worker) { return run(worker, lens); },
                         sys::Worker::kCameraPriority, sys::Worker::kAppCore);
}

void Camera::stop() {
    worker_.cancel();
    worker_.join();
}

bool Camera::take_picture(std::vector<u16>& picture) {
    const sys::LockGuard guard(lock_);
    if (!fresh_) {
        return false;
    }
    std::swap(picture, picture_);
    fresh_ = false;
    return true;
}

Result Camera::run(const sys::Worker& worker, Lens lens) {
    std::vector<u16> buffer(kPixels);

    Result result = camInit();
    if (R_FAILED(result)) {
        return result;
    }

    const u32 camera = lens == Lens::Outer ? SELECT_OUT1 : SELECT_IN1;
    if (R_SUCCEEDED(result = CAMU_SetSize(camera, SIZE_CTR_TOP_LCD, CONTEXT_A)) &&
        R_SUCCEEDED(result = CAMU_SetOutputFormat(camera, OUTPUT_RGB_565, CONTEXT_A)) &&
        R_SUCCEEDED(result = CAMU_SetFrameRate(camera, FRAME_RATE_30)) &&
        R_SUCCEEDED(result = CAMU_SetNoiseFilter(camera, true)) &&
        R_SUCCEEDED(result = CAMU_SetAutoExposure(camera, true)) &&
        R_SUCCEEDED(result = CAMU_SetAutoWhiteBalance(camera, true)) &&
        // The inner camera is mirrored by default, and quirc cannot read a mirrored code. FBI does not change this.
        R_SUCCEEDED(result = CAMU_FlipImage(camera, FLIP_NONE, CONTEXT_A)) &&
        R_SUCCEEDED(result = CAMU_Activate(camera))) {
        result = capture(worker, buffer);
        CAMU_Activate(SELECT_NONE);
    }

    camExit();
    return result;
}

Result Camera::capture(const sys::Worker& worker, std::vector<u16>& buffer) {
    sys::KernelHandle buffer_error;
    u32 transfer_unit = 0;

    Result result = 0;
    if (R_FAILED(result = CAMU_GetBufferErrorInterruptEvent(buffer_error.out(), PORT_CAM1)) ||
        R_FAILED(result = CAMU_SetTrimming(PORT_CAM1, true)) ||
        R_FAILED(result = CAMU_SetTrimmingParamsCenter(PORT_CAM1, kWidth, kHeight, kWidth, kHeight)) ||
        R_FAILED(result = CAMU_GetMaxBytes(&transfer_unit, kWidth, kHeight)) ||
        R_FAILED(result = CAMU_SetTransferBytes(PORT_CAM1, transfer_unit, kWidth, kHeight)) ||
        R_FAILED(result = CAMU_ClearBuffer(PORT_CAM1))) {
        return result;
    }

    result = receive(worker, buffer, static_cast<s16>(transfer_unit), buffer_error.get());

    CAMU_StopCapture(PORT_CAM1);
    bool busy = false;
    while (R_SUCCEEDED(CAMU_IsBusy(&busy, PORT_CAM1)) && busy) {
        svcSleepThread(kBusyWait);
    }
    CAMU_ClearBuffer(PORT_CAM1);
    return result;
}

Result Camera::receive(const sys::Worker& worker, std::vector<u16>& buffer, s16 transfer_unit, Handle buffer_error) {
    constexpr std::size_t kReceived = 0;

    sys::KernelHandle received;
    const auto request_picture = [&] {
        return CAMU_SetReceiving(received.out(), buffer.data(), PORT_CAM1, kBufferSize, transfer_unit);
    };

    Result result = request_picture();
    if (R_SUCCEEDED(result)) {
        result = CAMU_StartCapture(PORT_CAM1);
    }

    while (R_SUCCEEDED(result)) {
        worker.wait_if_paused();

        const Handle events[] = {received.get(), buffer_error};
        const std::optional<std::size_t> event = worker.wait_for_any(events);
        if (!event) {
            break;
        }

        if (*event == kReceived) {
            {
                const sys::LockGuard guard(lock_);
                std::ranges::copy(buffer, picture_.begin());
                fresh_ = true;
            }
            result = request_picture();
        } else {
            // The buffer overflowed, for example after a pause. Start again.
            received.reset();
            if (R_SUCCEEDED(result = CAMU_ClearBuffer(PORT_CAM1)) && R_SUCCEEDED(result = request_picture())) {
                result = CAMU_StartCapture(PORT_CAM1);
            }
        }
    }
    return result;
}

}  // namespace tman::install
