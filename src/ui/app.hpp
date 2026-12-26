#pragma once

#include <3ds.h>

#include <atomic>
#include <deque>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "system/handle.hpp"
#include "system/task.hpp"
#include "ui/canvas.hpp"
#include "ui/input.hpp"
#include "ui/widgets/dialog.hpp"
#include "ui/widgets/status_header.hpp"
#include "ui/widgets/toolbar.hpp"

namespace tman::ui {

class App;

// One tab, or a full screen above the tabs. The header and toolbar belong to App.
class Screen {
public:
    virtual ~Screen() = default;

    // Called each time the tab becomes visible.
    virtual void on_show(App&) {}
    // Called every frame, also while the screen is covered or hidden. Then the input is empty.
    virtual void update(App& app, const Input& input) = 0;
    virtual void draw_top(Canvas& canvas) = 0;
    // The content between the toolbar and the hint bar. A screen above the tabs also draws the toolbar's place.
    virtual void draw_bottom(Canvas& canvas) = 0;
    // The buttons that work now, for the bar at the bottom. A is left out when it only selects.
    virtual std::string hints() const { return {}; }
    // Whether START closes the app from this screen above the tabs. It always does from a tab.
    virtual bool start_exits() const { return false; }
};

class App {
public:
    using Answer = std::function<void(int option)>;

    // The screen that SELECT and the gear open.
    struct Settings {
        std::function<std::unique_ptr<Screen>()> make_screen;
        // Called after every frame. Returns whether the gear has a mark.
        std::function<bool()> update_mark;
    };

    App();
    ~App();

    App(const App&) = delete;
    App& operator=(const App&) = delete;

    // Runs until START or until the system closes the app.
    // The tabs are in the order of the toolbar.
    void run(std::vector<std::unique_ptr<Screen>> tabs, const Settings& settings);

    // Main thread only. Opens a screen above the tabs, or closes the newest one after this frame.
    void push(std::unique_ptr<Screen> screen);
    void pop();

    // Main thread only. The dialog appears when earlier dialogs are closed.
    void show(DialogContent content, Answer on_answer = {});

    // For workers. Waits for the answer. Returns Dialog::kCancelled when the job is cancelled.
    int ask(const sys::Worker& worker, DialogContent content);

    // True while a dialog or a screen above the tabs is open. Network requests wait then.
    bool busy() const;
    // True while nothing covers the screen: no dialog and no other screen.
    bool uncovered(const Screen& screen) const;

private:
    struct WorkerQuestion {
        DialogContent content;
        sys::KernelHandle answered;
        int answer = Dialog::kCancelled;
        std::atomic<bool> abandoned = false;
    };

    struct OpenDialog {
        Dialog dialog;
        Answer on_answer;
        // Set when a worker asked.
        std::shared_ptr<WorkerQuestion> question;
    };

    void update(const Input& input, const Settings& settings);
    void draw();
    bool start_exits() const;
    void take_worker_questions();
    Screen& visible_screen() const;

    Canvas canvas_;
    InputReader input_;
    StatusHeader header_;
    // In the order of the tabs in main.cpp.
    Toolbar toolbar_{{"Titles", "Files", "Remote Install"}};
    std::vector<std::unique_ptr<Screen>> tabs_;
    std::vector<std::unique_ptr<Screen>> stack_;
    std::size_t pops_ = 0;
    std::vector<std::unique_ptr<Screen>> pushes_;
    std::deque<OpenDialog> dialogs_;

    LightLock questions_lock_;
    std::vector<std::shared_ptr<WorkerQuestion>> questions_;
};

}  // namespace tman::ui
