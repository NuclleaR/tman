// Migrated from FBI (source/core/data/smdh.*), MIT, Copyright (C) 2015-2019 Steveice10.
#include "titles/smdh.hpp"

#include <iterator>
#include <string_view>

#include "system/text.hpp"

namespace tman::titles {
namespace {

constexpr const char* kRegions[] = {"Japan", "North America", "Europe", "Australia", "China", "Korea", "Taiwan"};
constexpr u32 kAllRegions = 0x7F;

constexpr u8 kRegionLanguages[] = {CFG_LANGUAGE_JP, CFG_LANGUAGE_EN, CFG_LANGUAGE_EN, CFG_LANGUAGE_EN,
                                   CFG_LANGUAGE_ZH, CFG_LANGUAGE_KO, CFG_LANGUAGE_ZH};

}  // namespace

bool is_valid(const Smdh& smdh) {
    return std::string_view(smdh.magic, sizeof(smdh.magic)) == "SMDH";
}

std::string region_text(u32 region) {
    if (region == 0) {
        return "Unknown";
    }
    if ((region & kAllRegions) == kAllRegions) {
        return "Region Free";
    }

    std::string text;
    for (std::size_t i = 0; i < std::size(kRegions); i++) {
        if ((region & (1u << i)) != 0) {
            if (!text.empty()) {
                text += ", ";
            }
            text += kRegions[i];
        }
    }
    return text;
}

u8 pick_language(const std::function<bool(u8 language)>& has_text) {
    u8 language = 0;
    if (R_SUCCEEDED(CFGU_GetSystemLanguage(&language)) && has_text(language)) {
        return language;
    }

    u8 region = 0;
    if (R_SUCCEEDED(CFGU_SecureInfoGetRegion(&region)) && region < std::size(kRegionLanguages)) {
        return kRegionLanguages[region];
    }
    return CFG_LANGUAGE_JP;
}

const SmdhTitle& select_title(const Smdh& smdh) {
    return smdh.titles[pick_language([&](u8 language) {
        return language < std::size(smdh.titles) &&
               !sys::is_blank(sys::to_utf8(smdh.titles[language].short_description));
    })];
}

}  // namespace tman::titles
