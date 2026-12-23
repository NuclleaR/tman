#pragma once

namespace tman::sys {

// Turns wireless communication on if it is off, and off again on destruction.
// Wireless that was already on stays on. Does nothing on an Old 3DS. Create it after Services.
class Wireless {
public:
    Wireless();
    ~Wireless();

    Wireless(const Wireless&) = delete;
    Wireless& operator=(const Wireless&) = delete;

private:
    bool turned_on_ = false;
};

}  // namespace tman::sys
