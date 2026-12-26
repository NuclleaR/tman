// Migrated from FBI (source/fbi/task/listfiles.*, source/fbi/files.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "files/file_browser.hpp"

#include <strings.h>

#include <algorithm>
#include <iterator>
#include <utility>

#include "system/error.hpp"
#include "system/fs.hpp"
#include "system/handle.hpp"
#include "system/text.hpp"
#include "titles/cia.hpp"
#include "titles/smdh.hpp"

namespace tman::files {
namespace {

constexpr std::size_t kEntriesPerRead = 32;

bool comes_before(const Item& a, const Item& b) {
    if (a.is_folder() != b.is_folder()) {
        return a.is_folder();
    }
    return strcasecmp(a.name.c_str(), b.name.c_str()) < 0;
}

}  // namespace

void FileBrowser::open(std::string folder, std::string select_path) {
    folder_ = std::move(folder);
    select_path_ = std::move(select_path);
    items_.clear();
    selected_ = 0;
    clear_marks();
    icons_.clear();
    cia_path_.clear();
    start_reading();
}

void FileBrowser::reload(std::string select_path) {
    select_path_ = std::move(select_path);
    start_reading();
}

void FileBrowser::show_hidden(bool show) {
    if (std::exchange(show_hidden_, show) != show && opened()) {
        reload();
    }
}

void FileBrowser::start_reading() {
    worker_.cancel();
    job_outdated_ = true;
    state_ = State::Loading;
}

void FileBrowser::update() {
    if (job_ != Job::None) {
        if (worker_.running()) {
            return;
        }
        finish_job();
    }
    if (opened()) {
        start_job();
    }
}

void FileBrowser::select(std::size_t index) {
    if (index < items_.size()) {
        selected_ = index;
    }
}

void FileBrowser::toggle_mark(std::size_t index) {
    if (index < items_.size() && marks_.erase(items_[index].path) == 0) {
        marks_.insert(items_[index].path);
    }
    count_cias();
}

void FileBrowser::mark_all() {
    for (const Item& item : items_) {
        marks_.insert(item.path);
    }
    count_cias();
}

void FileBrowser::clear_marks() {
    marks_.clear();
    count_cias();
}

void FileBrowser::count_cias() {
    cia_count_ = std::ranges::count(items_, Item::Kind::Cia, &Item::kind);
    marked_cia_count_ = std::ranges::count_if(marks_, sys::is_cia_name);
}

std::size_t FileBrowser::target_cia_count() const {
    if (!marks_.empty()) {
        return marked_cia_count_;
    }
    const Item* item = selected();
    return item != nullptr && item->kind == Item::Kind::Cia ? 1 : 0;
}

std::vector<Item> FileBrowser::targets() const {
    std::vector<Item> targets;
    if (marks_.empty()) {
        if (const Item* item = selected()) {
            targets.push_back(*item);
        }
        return targets;
    }
    std::ranges::copy_if(items_, std::back_inserter(targets),
                         [&](const Item& item) { return marks_.contains(item.path); });
    return targets;
}

const CiaInfo* FileBrowser::selected_cia() const {
    const Item* item = selected();
    return item != nullptr && item->path == cia_path_ ? &cia_ : nullptr;
}

void FileBrowser::want_icons(std::size_t first, std::size_t last) {
    first_wanted_ = first;
    last_wanted_ = last;
}

const sys::Texture* FileBrowser::icon(std::size_t index) const {
    const auto found = icons_.find(items_[index].path);
    return found != icons_.end() ? found->second.get() : nullptr;
}

void FileBrowser::finish_job() {
    const Job job = std::exchange(job_, Job::None);
    if (std::exchange(job_outdated_, false)) {
        job_icon_.reset();
        return;
    }
    if (job == Job::ReadFolder) {
        finish_folder();
        return;
    }

    std::shared_ptr<sys::Texture> icon = job_icon_ ? sys::Texture::create(*job_icon_) : nullptr;
    job_icon_.reset();
    icons_[job_path_] = icon;
    // The files around the selected one are read only for their icons.
    if (const Item* item = selected(); item != nullptr && item->path == job_path_) {
        cia_ = std::move(job_cia_);
        cia_.icon = std::move(icon);
        cia_path_ = job_path_;
    }
}

void FileBrowser::finish_folder() {
    const Item* const before = selected();
    const std::string wanted = !select_path_.empty() ? select_path_ : before != nullptr ? before->path : std::string();
    select_path_.clear();

    error_ = worker_.result();
    state_ = R_FAILED(error_) ? State::Failed : State::Ready;
    if (R_FAILED(error_)) {
        job_items_.clear();
    }
    items_ = std::move(job_items_);
    job_items_.clear();
    // The files can be different now.
    cia_path_.clear();
    icons_.clear();

    const auto found = std::ranges::find(items_, wanted, &Item::path);
    if (found != items_.end()) {
        selected_ = found - items_.begin();
    } else {
        selected_ = items_.empty() ? 0 : std::min(selected_, items_.size() - 1);
    }

    std::set<std::string> marks;
    for (const Item& item : items_) {
        if (marks_.contains(item.path)) {
            marks.insert(item.path);
        }
    }
    marks_ = std::move(marks);
    count_cias();
}

const Item* FileBrowser::next_cia() const {
    if (const Item* item = selected();
        item != nullptr && item->kind == Item::Kind::Cia && item->path != cia_path_) {
        return item;
    }
    for (std::size_t i = first_wanted_; i < std::min(last_wanted_, items_.size()); i++) {
        if (items_[i].kind == Item::Kind::Cia && !icons_.contains(items_[i].path)) {
            return &items_[i];
        }
    }
    return nullptr;
}

void FileBrowser::start_job() {
    Result result = 0;
    // From here on, only a later call makes the job outdated.
    job_outdated_ = false;
    if (state_ == State::Loading) {
        job_ = Job::ReadFolder;
        job_path_ = folder_;
        job_hidden_ = show_hidden_;
        result = worker_.start([this](sys::Worker& worker) { return read_folder(worker); }, sys::Worker::kListPriority);
    } else if (const Item* cia = next_cia()) {
        job_ = Job::ReadCia;
        job_path_ = cia->path;
        result = worker_.start([this](sys::Worker&) { return read_cia(); }, sys::Worker::kListPriority);
    }

    if (R_FAILED(result)) {
        // The next update tries a CIA again. A folder shows the error.
        if (std::exchange(job_, Job::None) == Job::ReadFolder) {
            state_ = State::Failed;
            error_ = result;
        }
    }
}

Result FileBrowser::read_folder(const sys::Worker& worker) {
    job_items_.clear();

    sys::Archive sd;
    Result result = sys::open_sd(sd);
    if (R_FAILED(result)) {
        return result;
    }

    const sys::Utf16Path folder(job_path_);
    sys::Directory directory;
    if (R_FAILED(result = FSUSER_OpenDirectory(directory.out(), sd.get(), folder.get()))) {
        return result;
    }

    std::vector<FS_DirectoryEntry> batch(kEntriesPerRead);
    while (true) {
        worker.wait_if_paused();
        if (worker.cancelled()) {
            return sys::kCancelled;
        }

        u32 count = 0;
        if (R_FAILED(result = FSDIR_Read(directory.get(), &count, batch.size(), batch.data()))) {
            return result;
        }
        if (count == 0) {
            break;
        }

        for (std::size_t i = 0; i < count; i++) {
            const FS_DirectoryEntry& found = batch[i];
            const bool is_folder = (found.attributes & FS_ATTRIBUTE_DIRECTORY) != 0;
            std::string name = sys::to_utf8(found.name);
            const bool hidden = (found.attributes & FS_ATTRIBUTE_HIDDEN) != 0;
            if (hidden && !job_hidden_) {
                continue;
            }
            const Item::Kind kind = is_folder                ? Item::Kind::Folder
                                    : sys::is_cia_name(name) ? Item::Kind::Cia
                                                             : Item::Kind::File;
            std::string path = job_path_ + name + (is_folder ? "/" : "");
            job_items_.push_back({.name = std::move(name),
                                  .path = std::move(path),
                                  .kind = kind,
                                  .hidden = hidden,
                                  .size = is_folder ? 0 : found.fileSize});
        }
    }

    std::ranges::sort(job_items_, comes_before);
    return 0;
}

Result FileBrowser::read_cia() {
    job_cia_ = {};
    job_icon_.reset();

    const sys::Utf16Path path(job_path_);
    sys::File file;
    Result result = FSUSER_OpenFileDirectly(file.out(), ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, ""), path.get(),
                                            FS_OPEN_READ, 0);
    if (R_FAILED(result)) {
        return result;
    }

    AM_TitleEntry entry;
    if (R_FAILED(result = AM_GetCiaFileInfo(MEDIATYPE_SD, &entry, file.get()))) {
        return result;
    }
    job_cia_.valid = true;
    job_cia_.title_id = entry.titleID;
    job_cia_.version = entry.version;
    job_cia_.installed_size = entry.size;
    if (sys::title_destination(entry.titleID) != MEDIATYPE_SD &&
        R_SUCCEEDED(AM_GetCiaFileInfo(MEDIATYPE_NAND, &entry, file.get()))) {
        job_cia_.installed_size = entry.size;
    }

    const auto smdh = std::make_unique<titles::Smdh>();
    if (R_SUCCEEDED(titles::read_cia_smdh(file.get(), *smdh)) && titles::is_valid(*smdh)) {
        const titles::SmdhTitle& text = titles::select_title(*smdh);
        job_cia_.name = sys::to_utf8(text.short_description);
        job_cia_.description = sys::to_utf8(text.long_description);
        job_cia_.publisher = sys::to_utf8(text.publisher);
        job_cia_.region = smdh->region;

        job_icon_.emplace(GPU_RGB565, titles::kSmdhIconSize);
        job_icon_->copy_tiled(smdh->large_icon);
    }
    return 0;
}

}  // namespace tman::files
