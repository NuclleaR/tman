// Migrated from FBI (source/fbi/task/listtitles.*), MIT, Copyright (C) 2015-2019 Steveice10.
#include "titles/title_list.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <format>
#include <iterator>
#include <memory>
#include <utility>

#include "system/fs.hpp"
#include "system/handle.hpp"
#include "system/text.hpp"
#include "titles/ds_banner.hpp"
#include "titles/smdh.hpp"

namespace tman::titles {
namespace {

constexpr std::size_t kProductCodeSize = 0x10;
constexpr std::size_t kDsHeaderSize = 0x3B4;

std::string id_text(u64 id) {
    return std::format("{:016X}", id);
}

std::string read_product_code(FS_MediaType media, u64 id) {
    std::array<char, kProductCodeSize + 1> code{};
    AM_GetTitleProductCode(media, id, code.data());
    return code.data();
}

template <typename T>
T read_field(const std::array<u8, kDsHeaderSize>& header, std::size_t offset) {
    T value;
    std::memcpy(&value, &header[offset], sizeof(value));
    return value;
}

}  // namespace

TitleList::TitleList() {
    LightLock_Init(&lock_);
}

void TitleList::set_view(const View& view) {
    if (view == view_) {
        return;
    }
    view_ = view;
    if (view_.order == sys::TitleOrder::Date && !with_dates_ && (state_ == State::Loading || !titles_.empty())) {
        refresh();
        return;
    }

    const Title* title = selected();
    // Without a move by the user, the first title stays selected while titles load.
    const bool keep = title != nullptr && (follow_title_ || state_ != State::Loading);
    const Key key = keep ? Key{title->id, title->media, selected_} : Key{};

    std::ranges::move(left_out_, std::back_inserter(titles_));
    left_out_.clear();
    const auto left_out = std::ranges::stable_partition(titles_, [this](const Title& item) { return in_view(item); });
    std::ranges::move(left_out, std::back_inserter(left_out_));
    titles_.erase(left_out.begin(), left_out.end());
    std::ranges::sort(titles_, [this](const Title& a, const Title& b) { return comes_before(a, b, view_.order); });

    if (!keep) {
        selected_ = 0;
        return;
    }
    const auto found = std::ranges::find_if(
        titles_, [&](const Title& item) { return item.id == key.id && item.media == key.media; });
    if (found != titles_.end()) {
        selected_ = found - titles_.begin();
    } else {
        selected_ = titles_.empty() ? 0 : std::min(key.index, titles_.size() - 1);
    }
}

void TitleList::refresh() {
    // Stop the old load before its results are dropped.
    worker_.cancel();
    worker_.join();
    loaded_.clear();

    // Without a move by the user, the first title stays selected.
    // A wanted title that a cancelled load did not reach yet stays wanted.
    if (const Title* title = selected(); title != nullptr && follow_title_) {
        wanted_ = Key{title->id, title->media, selected_};
    }

    titles_.clear();
    left_out_.clear();
    selected_ = 0;
    follow_title_ = false;
    done_ = 0;
    total_ = 0;
    with_dates_ = view_.order == sys::TitleOrder::Date;

    const Result result =
        worker_.start([this](sys::Worker& worker) { return load(worker); }, sys::Worker::kListPriority);
    state_ = R_SUCCEEDED(result) ? State::Loading : State::Failed;
}

void TitleList::update() {
    // Read this first: titles added before the end are then in this batch.
    const bool finished = state_ == State::Loading && !worker_.running();

    std::vector<LoadedTitle> batch;
    {
        const sys::LockGuard guard(lock_);
        batch.swap(loaded_);
    }
    for (LoadedTitle& loaded : batch) {
        insert(std::move(loaded));
    }

    if (finished) {
        if (wanted_ && !titles_.empty()) {
            // The title is gone: select the nearest position.
            select(std::min(wanted_->index, titles_.size() - 1));
        }
        wanted_.reset();
        state_ = R_SUCCEEDED(worker_.result()) ? State::Ready : State::Failed;
    }
}

void TitleList::select(std::size_t index) {
    if (index < titles_.size()) {
        selected_ = index;
        follow_title_ = true;
        wanted_.reset();
    }
}

void TitleList::insert(LoadedTitle loaded) {
    if (loaded.icon) {
        loaded.title.icon = sys::Texture::create(*loaded.icon);
    }

    if (!in_view(loaded.title)) {
        left_out_.push_back(std::move(loaded.title));
        return;
    }

    const bool is_wanted = wanted_ && wanted_->id == loaded.title.id && wanted_->media == loaded.title.media;
    const auto position = std::ranges::upper_bound(
        titles_, loaded.title, [this](const Title& a, const Title& b) { return comes_before(a, b, view_.order); });
    const std::size_t index = position - titles_.begin();
    titles_.insert(position, std::move(loaded.title));

    if (is_wanted) {
        select(index);
    } else if (follow_title_ && index <= selected_) {
        selected_++;
    }
}

Result TitleList::load(sys::Worker& worker) {
    std::vector<Source> found;
    Result find_result = 0;
    for (const FS_MediaType media : {MEDIATYPE_GAME_CARD, MEDIATYPE_SD, MEDIATYPE_NAND}) {
        if (R_FAILED(find_result = find_titles(media, found))) {
            break;
        }
    }
    total_ = found.size();
    std::optional<InstallDates> dates;
    if (with_dates_) {
        dates.emplace();
    }

    for (const Source& source : found) {
        worker.wait_if_paused();
        if (worker.cancelled()) {
            return 0;
        }

        const Result result = source.is_ds ? add_ds(source.media, source.id) : add_3ds(dates ? &*dates : nullptr, source.media, source.id);
        if (R_FAILED(result)) {
            return result;
        }
        done_++;
    }
    // The titles that were found before the error are in the list now.
    return find_result;
}

Result TitleList::find_titles(FS_MediaType media, std::vector<Source>& found) {
    if (media == MEDIATYPE_GAME_CARD) {
        bool inserted = false;
        FS_CardType type = CARD_CTR;
        if (R_FAILED(FSUSER_CardSlotIsInserted(&inserted)) || !inserted || R_FAILED(FSUSER_GetCardType(&type))) {
            return 0;
        }
        if (type != CARD_CTR) {
            found.push_back({media, 0, true});
            return 0;
        }
    }

    u32 count = 0;
    Result result = AM_GetTitleCount(media, &count);
    if (R_FAILED(result)) {
        return result;
    }

    std::vector<u64> ids(count);
    result = AM_GetTitleList(&count, media, count, ids.data());
    if (R_FAILED(result)) {
        return result;
    }
    ids.resize(std::min<std::size_t>(count, ids.size()));
    std::ranges::sort(ids);

    for (const u64 id : ids) {
        // As in FBI, DSiWare is only looked for in system memory.
        const bool is_dsiware = ((id >> 32) & 0x8000) != 0;
        if (!is_dsiware || media == MEDIATYPE_NAND) {
            found.push_back({media, id, is_dsiware});
        }
    }
    return 0;
}

Result TitleList::add_3ds(const InstallDates* dates, FS_MediaType media, u64 id) {
    AM_TitleEntry entry;
    const Result result = AM_GetTitleInfo(media, 1, &id, &entry);
    if (R_FAILED(result)) {
        return result;
    }

    LoadedTitle loaded;
    Title& title = loaded.title;
    title.id = id;
    title.media = media;
    title.product_code = read_product_code(media, id);
    title.version = entry.version;
    title.size = entry.size;
    if (dates != nullptr) {
        title.installed_at = dates->of(media, id);
    }

    static constexpr u32 kIconPath[5] = {0x00000000, 0x00000000, 0x00000002, 0x6E6F6369, 0x00000000};
    const u32 archive_path[4] = {static_cast<u32>(id), static_cast<u32>(id >> 32), media, 0x00000000};

    sys::File file;
    if (R_SUCCEEDED(FSUSER_OpenFileDirectly(file.out(), ARCHIVE_SAVEDATA_AND_CONTENT,
                                            sys::binary_path(archive_path, sizeof(archive_path)),
                                            sys::binary_path(kIconPath, sizeof(kIconPath)), FS_OPEN_READ, 0))) {
        const auto smdh = std::make_unique<Smdh>();
        u32 bytes_read = 0;
        if (R_SUCCEEDED(FSFILE_Read(file.get(), &bytes_read, 0, smdh.get(), sizeof(Smdh))) &&
            bytes_read == sizeof(Smdh) && is_valid(*smdh)) {
            const SmdhTitle& text = select_title(*smdh);
            title.name = sys::to_utf8(text.short_description);
            title.description = sys::to_utf8(text.long_description);
            title.publisher = sys::to_utf8(text.publisher);
            title.region = smdh->region;

            loaded.icon.emplace(GPU_RGB565, kSmdhIconSize);
            loaded.icon->copy_tiled(smdh->large_icon);
            loaded.icon_is_blank =
                std::ranges::all_of(smdh->large_icon, [&](u16 pixel) { return pixel == smdh->large_icon[0]; });
        }
    }

    title.list_name = sys::is_blank(title.name) ? id_text(id) : title.name;
    hand_over(std::move(loaded));
    return 0;
}

Result TitleList::add_ds(FS_MediaType media, u64 id) {
    std::array<u8, kDsHeaderSize> header{};
    const Result header_result = FSUSER_GetLegacyRomHeader(media, id, header.data());

    LoadedTitle loaded;
    Title& title = loaded.title;
    title.media = media;
    title.is_ds = true;

    AM_TitleEntry entry;
    if (R_SUCCEEDED(AM_GetTitleInfo(media, 1, &id, &entry))) {
        title.id = id;
        title.product_code = read_product_code(media, id);
        title.version = entry.version;
        title.size = entry.size;
    } else if (R_SUCCEEDED(header_result)) {
        title.id = read_field<u64>(header, 0x230);
        const char* code = reinterpret_cast<const char*>(header.data());
        title.product_code.assign(code, strnlen(code, 0xC));
        title.version = header[0x01E];
        title.size = read_field<u32>(header, (header[0x012] & 0x2) != 0 ? 0x210 : 0x080);
    } else {
        return header_result;
    }

    const auto banner = std::make_unique<DsBanner>();
    if (R_SUCCEEDED(FSUSER_GetLegacyBannerData(media, id, banner.get()))) {
        DsText text = read_text(*banner);
        title.list_name = std::move(text.list_name);
        title.name = std::move(text.name);
        title.description = std::move(text.description);
        title.publisher = std::move(text.publisher);
        title.region = R_SUCCEEDED(header_result) ? read_field<u32>(header, 0x1B0) : 0;
        loaded.icon = read_icon(*banner);
    }

    if (sys::is_blank(title.list_name)) {
        title.list_name = id_text(title.id);
    }
    hand_over(std::move(loaded));
    return 0;
}

void TitleList::hand_over(LoadedTitle loaded) {
    // Modules and applets of the firmware. Other titles like these are not hidden, so that the user can delete them.
    const bool has_nothing = !loaded.icon && sys::is_blank(loaded.title.name);
    loaded.title.hidden = is_system_title(loaded.title.id) && (has_nothing || loaded.icon_is_blank);
    const sys::LockGuard guard(lock_);
    loaded_.push_back(std::move(loaded));
}

}  // namespace tman::titles
