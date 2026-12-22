// Migrated from FBI (source/fbi/task/listfiles.*, source/fbi/files.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "install/sd_browser.hpp"

#include <strings.h>

#include <algorithm>
#include <utility>

#include "system/error.hpp"
#include "system/fs.hpp"
#include "system/handle.hpp"
#include "system/text.hpp"
#include "titles/cia.hpp"
#include "titles/smdh.hpp"

namespace tman::install {
namespace {

constexpr std::size_t kEntriesPerRead = 32;

bool comes_before(const SdEntry& a, const SdEntry& b) {
    if (a.kind != b.kind) {
        return a.kind == SdEntry::Kind::Folder;
    }
    return strcasecmp(a.name.c_str(), b.name.c_str()) < 0;
}

}  // namespace

SdBrowser::SdBrowser() {
    open(kRoot);
}

void SdBrowser::open(std::string folder, std::string select_path) {
    worker_.cancel();
    state_ = State::Loading;
    folder_ = std::move(folder);
    select_path_ = std::move(select_path);
    select_index_ = 0;
    entries_.clear();
    selected_ = 0;
}

void SdBrowser::reload() {
    const SdEntry* entry = selected();
    const std::size_t index = selected_;
    open(folder_, entry != nullptr ? entry->path : std::string());
    select_index_ = index;
}

void SdBrowser::update() {
    if (job_ != Job::None) {
        if (worker_.running()) {
            return;
        }
        finish_job();
    }
    start_job();
}

void SdBrowser::select(std::size_t index) {
    if (index < entries_.size()) {
        selected_ = index;
    }
}

const CiaInfo* SdBrowser::selected_cia() const {
    const SdEntry* entry = selected();
    return entry != nullptr && entry->path == cia_path_ ? &cia_ : nullptr;
}

void SdBrowser::finish_job() {
    const Job job = std::exchange(job_, Job::None);

    if (job == Job::ReadCia) {
        cia_ = std::move(job_cia_);
        cia_.icon = job_icon_ ? sys::Texture::create(*job_icon_) : nullptr;
        cia_path_ = job_path_;
        job_icon_.reset();
        return;
    }

    // Another folder can be open by now, or the same one again after a cancelled job.
    if (state_ != State::Loading || job_path_ != folder_ || worker_.result() == sys::kCancelled) {
        return;
    }
    error_ = worker_.result();
    if (R_FAILED(error_)) {
        state_ = State::Failed;
        return;
    }
    state_ = State::Ready;
    entries_ = std::move(job_entries_);
    // The file can be different when the folder is read again.
    cia_path_.clear();

    const auto wanted = std::ranges::find(entries_, select_path_, &SdEntry::path);
    if (wanted != entries_.end()) {
        selected_ = wanted - entries_.begin();
    } else {
        selected_ = entries_.empty() ? 0 : std::min(select_index_, entries_.size() - 1);
    }
}

void SdBrowser::start_job() {
    Result result = 0;
    if (state_ == State::Loading) {
        job_ = Job::ReadFolder;
        job_path_ = folder_;
        result = worker_.start([this](sys::Worker& worker) { return read_folder(worker); }, sys::Worker::kListPriority);
    } else if (const SdEntry* entry = selected();
               entry != nullptr && entry->kind == SdEntry::Kind::Cia && entry->path != cia_path_) {
        job_ = Job::ReadCia;
        job_path_ = entry->path;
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

Result SdBrowser::read_folder(const sys::Worker& worker) {
    job_entries_.clear();

    sys::Archive sd;
    Result result = sys::open_sd(sd);
    if (R_FAILED(result)) {
        return result;
    }

    const sys::Utf16Path path(job_path_);
    sys::Directory directory;
    if (R_FAILED(result = FSUSER_OpenDirectory(directory.out(), sd.get(), path.get()))) {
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
            if ((found.attributes & FS_ATTRIBUTE_HIDDEN) != 0 || (!is_folder && !sys::is_cia_name(name))) {
                continue;
            }
            std::string entry_path = job_path_ + name + (is_folder ? "/" : "");
            job_entries_.push_back({std::move(name), std::move(entry_path),
                                    is_folder ? SdEntry::Kind::Folder : SdEntry::Kind::Cia});
        }
    }

    std::ranges::sort(job_entries_, comes_before);
    return 0;
}

Result SdBrowser::read_cia() {
    job_cia_ = {};
    job_icon_.reset();

    const sys::Utf16Path path(job_path_);
    sys::File file;
    Result result = FSUSER_OpenFileDirectly(file.out(), ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, ""), path.get(),
                                            FS_OPEN_READ, 0);
    if (R_FAILED(result)) {
        return result;
    }
    FSFILE_GetSize(file.get(), &job_cia_.file_size);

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

}  // namespace tman::install
