// Migrated from FBI (source/fbi/task/listtitles.*), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>

#include <cstddef>
#include <optional>
#include <vector>

#include "system/task.hpp"
#include "system/texture.hpp"
#include "titles/title.hpp"

namespace tman::titles {

// All installed titles. A worker reads them and the main thread adds them to the list.
class TitleList {
public:
    enum class State { Loading, Ready, Failed };

    TitleList();

    // Cancels a running load, clears the list and loads it again. Keeps the selection.
    void refresh();
    // Call once per frame on the main thread.
    void update();

    State state() const { return state_; }
    // The reason, when the state is Failed. Titles that were read before the error stay in the list.
    Result error() const { return worker_.result(); }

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
    };

    struct Key {
        u64 id;
        FS_MediaType media;
        std::size_t index;
    };

    // These run in the worker.
    Result load(sys::Worker& worker);
    Result load_from(sys::Worker& worker, FS_MediaType media, bool dsiware);
    Result add_3ds(FS_MediaType media, u64 id);
    Result add_ds(FS_MediaType media, u64 id);
    void hand_over(LoadedTitle title);

    void insert(LoadedTitle loaded);

    State state_ = State::Ready;
    std::vector<Title> titles_;
    std::size_t selected_ = 0;
    // False until the user moves the selection. Then it follows its title while others are added.
    bool follow_title_ = false;
    // The title to select again after a refresh.
    std::optional<Key> wanted_;

    LightLock lock_;
    std::vector<LoadedTitle> loaded_;

    // Last member: its destructor stops the thread that uses the others.
    sys::Worker worker_;
};

}  // namespace tman::titles
