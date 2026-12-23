// Migrated from FBI (source/fbi/task/listtitles.*), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>

#include <atomic>
#include <cstddef>
#include <optional>
#include <vector>

#include "system/settings.hpp"
#include "system/task.hpp"
#include "system/texture.hpp"
#include "titles/install_dates.hpp"
#include "titles/title.hpp"

namespace tman::titles {

// Installed titles. The parts of the firmware that have nothing to show are left out, unless the view shows them.
// A worker reads them and the main thread adds them to the list.
class TitleList {
public:
    enum class State { Loading, Ready, Failed };

    struct Progress {
        std::size_t done;
        // Zero until the titles are counted.
        std::size_t total;
    };

    // What the list contains, and its order.
    struct View {
        bool show_hidden = false;
        sys::TitleOrder order = sys::TitleOrder::Name;

        bool operator==(const View&) const = default;
    };

    TitleList();

    // Keeps the selected title. When it is hidden now, the nearest position is selected.
    // Loads the list again when the new order needs dates that were not read.
    void set_view(const View& view);

    // Cancels a running load, clears the list and loads it again. Keeps the selection.
    void refresh();
    // Call once per frame on the main thread.
    void update();

    State state() const { return state_; }
    // How many titles were read, also those that the list leaves out.
    Progress progress() const { return {done_, total_}; }
    // The reason, when the state is Failed. Titles that were read before the error stay in the list.
    Result error() const { return worker_.result(); }

    // Not complete while the state is Loading.
    const std::vector<Title>& titles() const { return titles_; }

    std::size_t selected_index() const { return selected_; }
    // Null when the list is empty.
    const Title* selected() const { return selected_ < titles_.size() ? &titles_[selected_] : nullptr; }
    void select(std::size_t index);

private:
    struct LoadedTitle {
        Title title;
        // The main thread makes the texture from it.
        std::optional<sys::IconImage> icon;
        // The icon has only one colour, so it shows nothing.
        bool icon_is_blank = false;
    };

    struct Key {
        u64 id;
        FS_MediaType media;
        std::size_t index;
    };

    struct Source {
        FS_MediaType media;
        u64 id;
        bool is_ds;
    };

    // These run in the worker.
    Result load(sys::Worker& worker);
    Result add_3ds(const InstallDates* dates, FS_MediaType media, u64 id);
    Result add_ds(FS_MediaType media, u64 id);
    void hand_over(LoadedTitle loaded);

    static Result find_titles(FS_MediaType media, std::vector<Source>& found);

    bool in_view(const Title& title) const { return view_.show_hidden || !title.hidden; }
    void insert(LoadedTitle loaded);

    State state_ = State::Ready;
    View view_;
    std::vector<Title> titles_;
    // Not in the view.
    std::vector<Title> left_out_;
    std::size_t selected_ = 0;
    // False until the user moves the selection. Then it follows its title while others are added.
    bool follow_title_ = false;
    // Dates make loading slower. The worker reads this, so it changes only between loads.
    bool with_dates_ = false;
    // The title to select again after a refresh.
    std::optional<Key> wanted_;

    std::atomic<std::size_t> done_ = 0;
    std::atomic<std::size_t> total_ = 0;

    LightLock lock_;
    std::vector<LoadedTitle> loaded_;

    // Last member: its destructor stops the thread that uses the others.
    sys::Worker worker_;
};

}  // namespace tman::titles
