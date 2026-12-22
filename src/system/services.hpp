// Migrated from FBI (source/fbi/main.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>

#include <cstdlib>
#include <memory>
#include <vector>

namespace tman::sys {

// Starts graphics and all system services. Stops them in reverse order on destruction.
class Services {
public:
    Services();
    ~Services();

    Services(const Services&) = delete;
    Services& operator=(const Services&) = delete;

private:
    struct Free {
        void operator()(void* memory) const { std::free(memory); }
    };

    Result start_services();
    void stop_services();

    std::unique_ptr<u32, Free> soc_buffer_;
    std::vector<void (*)()> exits_;
    u32 old_cpu_limit_ = UINT32_MAX;
};

}  // namespace tman::sys
