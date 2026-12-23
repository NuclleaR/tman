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

    void turn_on();
    // Turns wireless off if this object turned it on, and returns whether it did. The destructor does it too,
    // but the system can end the app before that when another title starts.
    bool restore();

private:
    bool turned_on_ = false;
};

}  // namespace tman::sys
