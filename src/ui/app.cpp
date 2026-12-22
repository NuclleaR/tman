#include "ui/app.hpp"

#include <utility>

#include "ui/widgets/hint_bar.hpp"

namespace tman::ui {

App::App() {
    LightLock_Init(&questions_lock_);
}

App::~App() = default;

void App::run(std::unique_ptr<Screen> left_tab, std::unique_ptr<Screen> right_tab,
              const ScreenFactory& make_settings) {
    tabs_ = {std::move(left_tab), std::move(right_tab)};
    tabs_[toolbar_.active()]->on_show(*this);

    while (aptMainLoop()) {
        const Input input = input_.read();
        if (!busy() && input.button(KEY_START)) {
            break;
        }
        update(input, make_settings);
        draw();
    }

    // Screens own the workers. Their destructors cancel and join them while App still exists.
    pushes_.clear();
    stack_.clear();
    tabs_ = {};
}

void App::push(std::unique_ptr<Screen> screen) {
    pushes_.push_back(std::move(screen));
}

void App::pop() {
    pops_++;
}

void App::show(DialogContent content, Answer on_answer) {
    dialogs_.push_back({Dialog(std::move(content)), std::move(on_answer), nullptr});
}

int App::ask(const sys::Worker& worker, DialogContent content) {
    const auto question = std::make_shared<WorkerQuestion>();
    question->content = std::move(content);
    if (R_FAILED(svcCreateEvent(question->answered.out(), RESET_STICKY))) {
        return Dialog::kCancelled;
    }

    {
        const sys::LockGuard guard(questions_lock_);
        questions_.push_back(question);
    }

    if (!worker.wait_for(question->answered.get())) {
        question->abandoned = true;
        return Dialog::kCancelled;
    }
    return question->answer;
}

bool App::busy() const {
    return !dialogs_.empty() || !stack_.empty() || !pushes_.empty();
}

bool App::uncovered(const Screen& screen) const {
    return dialogs_.empty() && pushes_.empty() && &visible_screen() == &screen;
}

Screen& App::visible_screen() const {
    return stack_.empty() ? *tabs_[toolbar_.active()] : *stack_.back();
}

void App::take_worker_questions() {
    const sys::LockGuard guard(questions_lock_);
    for (const auto& question : questions_) {
        dialogs_.push_back({Dialog(question->content), {}, question});
    }
    questions_.clear();
}

void App::update(const Input& input, const ScreenFactory& make_settings) {
    header_.update();
    take_worker_questions();
    std::erase_if(dialogs_, [](const OpenDialog& open) { return open.question && open.question->abandoned; });

    const Input none;
    const Input* screen_input = &input;

    if (!dialogs_.empty()) {
        screen_input = &none;
        if (const std::optional<int> answer = dialogs_.front().dialog.update(input)) {
            // The answer can open another dialog, so remove this one first.
            const OpenDialog closed = std::move(dialogs_.front());
            dialogs_.pop_front();
            if (closed.question) {
                closed.question->answer = *answer;
                svcSignalEvent(closed.question->answered.get());
            }
            if (closed.on_answer) {
                closed.on_answer(*answer);
            }
        }
    } else if (stack_.empty()) {
        const std::size_t before = toolbar_.active();
        toolbar_.update(input);
        if (toolbar_.active() != before) {
            tabs_[toolbar_.active()]->on_show(*this);
            screen_input = &none;
        }
        if (toolbar_.settings_chosen()) {
            push(make_settings());
            screen_input = &none;
        }
    }

    const Screen* focused = &visible_screen();
    for (const auto& tab : tabs_) {
        tab->update(*this, tab.get() == focused ? *screen_input : none);
    }
    for (const auto& screen : stack_) {
        screen->update(*this, screen.get() == focused ? *screen_input : none);
    }

    for (; pops_ > 0 && !stack_.empty(); pops_--) {
        stack_.pop_back();
    }
    pops_ = 0;
    for (auto& screen : pushes_) {
        stack_.push_back(std::move(screen));
        stack_.back()->on_show(*this);
    }
    pushes_.clear();
}

void App::draw() {
    canvas_.begin_frame();

    canvas_.begin(Display::Top);
    visible_screen().draw_top(canvas_);
    header_.draw(canvas_);

    canvas_.begin(Display::Bottom);
    visible_screen().draw_bottom(canvas_);
    if (stack_.empty()) {
        toolbar_.draw(canvas_);
    }
    draw_hint_bar(canvas_, visible_screen().hints());
    if (!dialogs_.empty()) {
        dialogs_.front().dialog.draw(canvas_);
    }

    canvas_.end_frame();
}

}  // namespace tman::ui
