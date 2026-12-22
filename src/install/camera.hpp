// Migrated from FBI (source/core/task/capturecam.*), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>

#include <vector>

#include "system/task.hpp"

namespace tman::install {

// Captures pictures from one of the cameras on a worker.
class Camera {
public:
    static constexpr u16 kWidth = 400;
    static constexpr u16 kHeight = 240;

    enum class Lens { Outer, Inner };

    Camera();

    // Stops a running capture first.
    Result start(Lens lens);
    void stop();

    bool running() const { return worker_.running(); }
    // Why the capture ended. Valid when it is not running.
    Result result() const { return worker_.result(); }

    // Swaps in the newest picture: RGB565, row by row, kWidth x kHeight.
    // Returns false when there is no new picture. The given picture must have the same size.
    bool take_picture(std::vector<u16>& picture);

private:
    Result run(const sys::Worker& worker, Lens lens);
    Result capture(const sys::Worker& worker, std::vector<u16>& buffer);
    Result receive(const sys::Worker& worker, std::vector<u16>& buffer, s16 transfer_unit, Handle buffer_error);

    LightLock lock_;
    std::vector<u16> picture_;
    bool fresh_ = false;

    // Last, so that it stops before the other members go away.
    sys::Worker worker_;
};

}  // namespace tman::install
