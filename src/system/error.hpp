// Migrated from FBI (source/core/error.*, source/core/ui/error.c), MIT, Copyright (C) 2015-2019 Steveice10.
#pragma once

#include <3ds.h>

#include <string>
#include <string_view>

namespace tman::sys {

inline constexpr Result kInvalidArgument = MAKERESULT(RL_PERMANENT, RS_INVALIDARG, RM_APPLICATION, 1);
inline constexpr Result kCancelled = MAKERESULT(RL_PERMANENT, RS_CANCELED, RM_APPLICATION, 2);
inline constexpr Result kSkipped = MAKERESULT(RL_PERMANENT, RS_NOTSUPPORTED, RM_APPLICATION, 3);
inline constexpr Result kThreadCreateFailed = MAKERESULT(RL_PERMANENT, RS_INTERNAL, RM_APPLICATION, 4);
inline constexpr Result kParseFailed = MAKERESULT(RL_PERMANENT, RS_INTERNAL, RM_APPLICATION, 5);
inline constexpr Result kBadData = MAKERESULT(RL_PERMANENT, RS_INTERNAL, RM_APPLICATION, 6);
inline constexpr Result kHttpTooManyRedirects = MAKERESULT(RL_PERMANENT, RS_INTERNAL, RM_APPLICATION, 7);
inline constexpr Result kHttpErrorBase = MAKERESULT(RL_PERMANENT, RS_INTERNAL, RM_APPLICATION, 8);
inline constexpr Result kHttpErrorEnd = kHttpErrorBase + 600;
inline constexpr Result kCurlInitFailed = kHttpErrorEnd;
inline constexpr Result kCurlErrorBase = kCurlInitFailed + 1;
inline constexpr Result kCurlErrorEnd = kCurlErrorBase + 100;
inline constexpr Result kOutOfMemory = MAKERESULT(RL_FATAL, RS_OUTOFRESOURCE, RM_APPLICATION, RD_OUT_OF_MEMORY);
inline constexpr Result kNameExists = MAKERESULT(RL_PERMANENT, RS_INVALIDARG, RM_APPLICATION, RD_ALREADY_EXISTS);
inline constexpr Result kOutOfRange = MAKERESULT(RL_PERMANENT, RS_INVALIDARG, RM_APPLICATION, RD_OUT_OF_RANGE);

// Short reason, for example "Partition full".
std::string describe(Result result);

// Full text for an error dialog: what failed, the code and its parts.
std::string error_text(std::string_view what, Result result);
std::string errno_text(std::string_view what, int error);

// Shows the text on a plain console, waits for a button and exits. Use only when the UI cannot run.
[[noreturn]] void panic(const std::string& text);

}  // namespace tman::sys
