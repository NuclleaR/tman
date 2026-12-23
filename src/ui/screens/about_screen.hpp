#pragma once

#include <string>

#include "ui/app.hpp"

namespace tman::ui {

// The version, the address and the credits. They must match THIRD_PARTY.md.
class AboutScreen : public Screen {
public:
    void update(App& app, const Input& input) override;
    void draw_top(Canvas& canvas) override;
    void draw_bottom(Canvas& canvas) override;
    std::string hints() const override;
    bool start_exits() const override { return true; }

private:
    bool back_held_ = false;
};

}  // namespace tman::ui
