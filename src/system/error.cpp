// Migrated from FBI (source/core/error.*, source/core/ui/error.c), MIT, Copyright (C) 2015-2019 Steveice10.
#include "system/error.hpp"

#include <curl/curl.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <format>
#include <span>

namespace tman::sys {
namespace {

struct Entry {
    int code;
    const char* text;
};

struct ModuleEntry {
    int module;
    int code;
    const char* text;
};

constexpr Entry kLevels[] = {
    {RL_SUCCESS, "Success"},
    {RL_INFO, "Info"},
    {RL_FATAL, "Fatal"},
    {RL_RESET, "Reset"},
    {RL_REINITIALIZE, "Reinitialize"},
    {RL_USAGE, "Usage"},
    {RL_PERMANENT, "Permanent"},
    {RL_TEMPORARY, "Temporary"},
    {RL_STATUS, "Status"},
};

constexpr Entry kSummaries[] = {
    {RS_SUCCESS, "Success"},
    {RS_NOP, "Nop"},
    {RS_WOULDBLOCK, "Would block"},
    {RS_OUTOFRESOURCE, "Out of resource"},
    {RS_NOTFOUND, "Not found"},
    {RS_INVALIDSTATE, "Invalid state"},
    {RS_NOTSUPPORTED, "Not supported"},
    {RS_INVALIDARG, "Invalid argument"},
    {RS_WRONGARG, "Wrong argument"},
    {RS_CANCELED, "Canceled"},
    {RS_STATUSCHANGED, "Status changed"},
    {RS_INTERNAL, "Internal"},
};

constexpr Entry kModules[] = {
    {RM_COMMON, "Common"},
    {RM_KERNEL, "Kernel"},
    {RM_UTIL, "Util"},
    {RM_FILE_SERVER, "File server"},
    {RM_LOADER_SERVER, "Loader server"},
    {RM_TCB, "TCB"},
    {RM_OS, "OS"},
    {RM_DBG, "DBG"},
    {RM_DMNT, "DMNT"},
    {RM_PDN, "PDN"},
    {RM_GSP, "GSP"},
    {RM_I2C, "I2C"},
    {RM_GPIO, "GPIO"},
    {RM_DD, "DD"},
    {RM_CODEC, "CODEC"},
    {RM_SPI, "SPI"},
    {RM_PXI, "PXI"},
    {RM_FS, "FS"},
    {RM_DI, "DI"},
    {RM_HID, "HID"},
    {RM_CAM, "CAM"},
    {RM_PI, "PI"},
    {RM_PM, "PM"},
    {RM_PM_LOW, "PMLOW"},
    {RM_FSI, "FSI"},
    {RM_SRV, "SRV"},
    {RM_NDM, "NDM"},
    {RM_NWM, "NWM"},
    {RM_SOC, "SOC"},
    {RM_LDR, "LDR"},
    {RM_ACC, "ACC"},
    {RM_ROMFS, "RomFS"},
    {RM_AM, "AM"},
    {RM_HIO, "HIO"},
    {RM_UPDATER, "Updater"},
    {RM_MIC, "MIC"},
    {RM_FND, "FND"},
    {RM_MP, "MP"},
    {RM_MPWL, "MPWL"},
    {RM_AC, "AC"},
    {RM_HTTP, "HTTP"},
    {RM_DSP, "DSP"},
    {RM_SND, "SND"},
    {RM_DLP, "DLP"},
    {RM_HIO_LOW, "HIOLOW"},
    {RM_CSND, "CSND"},
    {RM_SSL, "SSL"},
    {RM_AM_LOW, "AMLOW"},
    {RM_NEX, "NEX"},
    {RM_FRIENDS, "Friends"},
    {RM_RDT, "RDT"},
    {RM_APPLET, "Applet"},
    {RM_NIM, "NIM"},
    {RM_PTM, "PTM"},
    {RM_MIDI, "MIDI"},
    {RM_MC, "MC"},
    {RM_SWC, "SWC"},
    {RM_FATFS, "FatFS"},
    {RM_NGC, "NGC"},
    {RM_CARD, "CARD"},
    {RM_CARDNOR, "CARDNOR"},
    {RM_SDMC, "SDMC"},
    {RM_BOSS, "BOSS"},
    {RM_DBM, "DBM"},
    {RM_CONFIG, "Config"},
    {RM_PS, "PS"},
    {RM_CEC, "CEC"},
    {RM_IR, "IR"},
    {RM_UDS, "UDS"},
    {RM_PL, "PL"},
    {RM_CUP, "CUP"},
    {RM_GYROSCOPE, "Gyroscope"},
    {RM_MCU, "MCU"},
    {RM_NS, "NS"},
    {RM_NEWS, "NEWS"},
    {RM_RO, "RO"},
    {RM_GD, "GD"},
    {RM_CARD_SPI, "CARDSPI"},
    {RM_EC, "EC"},
    {RM_WEB_BROWSER, "Web browser"},
    {RM_TEST, "TEST"},
    {RM_ENC, "ENC"},
    {RM_PIA, "PIA"},
    {RM_ACT, "ACT"},
    {RM_VCTL, "VCTL"},
    {RM_OLV, "OLV"},
    {RM_NEIA, "NEIA"},
    {RM_NPNS, "NPNS"},
    {RM_AVD, "AVD"},
    {RM_L2B, "L2B"},
    {RM_MVD, "MVD"},
    {RM_NFC, "NFC"},
    {RM_UART, "UART"},
    {RM_SPM, "SPM"},
    {RM_QTM, "QTM"},
    {RM_NFP, "NFP"},
    {RM_APPLICATION, "Application"},
};

constexpr ModuleEntry kModuleDescriptions[] = {
    {RM_KERNEL, 2, "Invalid DMA buffer memory permissions"},
    {RM_OS, 1, "Out of synchronization object"},
    {RM_OS, 2, "Out of shared memory objects"},
    {RM_OS, 9, "Out of session objects"},
    {RM_OS, 10, "Not enough memory for allocation"},
    {RM_OS, 20, "Wrong permissions for unprivileged access"},
    {RM_OS, 26, "Session closed by remote process"},
    {RM_OS, 47, "Invalid command header"},
    {RM_OS, 52, "Max port connections exceeded"},
    {RM_FS, 101, "Archive not mounted"},
    {RM_FS, 120, "Doesn't exist / Failed to open"},
    {RM_FS, 141, "Game card not inserted"},
    {RM_FS, 171, "Bus: Busy / Underrun"},
    {RM_FS, 172, "Bus: Illegal function"},
    {RM_FS, 190, "Already exists / Failed to create"},
    {RM_FS, 210, "Partition full"},
    {RM_FS, 230, "Illegal operation / File in use"},
    {RM_FS, 231, "Resource locked"},
    {RM_FS, 250, "FAT operation denied"},
    {RM_FS, 265, "Bus: Timeout"},
    {RM_FS, 331, "Bus error / TWL partition invalid"},
    {RM_FS, 332, "Bus: Stop bit error"},
    {RM_FS, 391, "Hash verification failure"},
    {RM_FS, 392, "RSA/Hash verification failure"},
    {RM_FS, 395, "Invalid RomFS or save data block hash"},
    {RM_FS, 630, "Archive permission denied"},
    {RM_FS, 702, "Invalid path / Inaccessible archive"},
    {RM_FS, 705, "Offset out of bounds"},
    {RM_FS, 721, "Reached file size limit"},
    {RM_FS, 760, "Unsupported operation"},
    {RM_FS, 761, "ExeFS read size mismatch"},
    {RM_SRV, 5, "Invalid service name length"},
    {RM_SRV, 6, "Service access denied"},
    {RM_SRV, 7, "String size mismatch"},
    {RM_AM, 4, "Wrong installation state"},
    {RM_AM, 37, "Invalid NCCH"},
    {RM_AM, 39, "Invalid or outdated title version"},
    {RM_AM, 41, "Error type 1"},
    {RM_AM, 43, "Database does not exist"},
    {RM_AM, 44, "Attempted to delete system title"},
    {RM_AM, 101, "Error type -1"},
    {RM_AM, 102, "Error type -2"},
    {RM_AM, 103, "Error type -3"},
    {RM_AM, 104, "Error type -4"},
    {RM_AM, 105, "Error type -5"},
    {RM_AM, 106, "Cert signature or hash check failed"},
    {RM_AM, 107, "Error type -7"},
    {RM_AM, 108, "Error type -8"},
    {RM_AM, 109, "Error type -9"},
    {RM_AM, 110, "Error type -10"},
    {RM_AM, 111, "Error type -11"},
    {RM_AM, 112, "Error type -12"},
    {RM_AM, 113, "Error type -13"},
    {RM_AM, 114, "Error type -14"},
    {RM_AM, 393, "Invalid database"},
    {RM_HTTP, 60, "Failed to verify TLS certificate"},
    {RM_HTTP, 70, "Network unavailable"},
    {RM_HTTP, 102, "Wrong context handle"},
    {RM_HTTP, 105, "Request timed out"},
    {RM_SSL, 20, "Untrusted RootCA"},
    {RM_SSL, 54, "RootCertChain handle not found"},
    {RM_SDMC, 1, "Bus: Bit23 error"},
    {RM_SDMC, 2, "Bus: RX ready error"},
    {RM_SDMC, 3, "Bus: Bit28 error"},
    {RM_SDMC, 4, "Bus: Bit27 error"},
    {RM_MVD, 271, "Invalid configuration"},
    {RM_NFC, 512, "Invalid NFC state"},
    {RM_QTM, 8, "Camera busy"},
};

constexpr Entry kHttpStatus[] = {
    {100, "Continue"},
    {101, "Switching Protocols"},
    {102, "Processing"},
    {103, "Early Hints"},
    {200, "OK"},
    {201, "Created"},
    {202, "Accepted"},
    {203, "Non-Authoritative Information"},
    {204, "No Content"},
    {205, "Reset Content"},
    {206, "Partial Content"},
    {207, "Multi-Status"},
    {208, "Already Reported"},
    {226, "IM Used"},
    {300, "Multiple Choices"},
    {301, "Moved Permanently"},
    {302, "Found"},
    {303, "See Other"},
    {304, "Not Modified"},
    {305, "Use Proxy"},
    {306, "Switch Proxy"},
    {307, "Temporary Redirect"},
    {308, "Permanent Redirect"},
    {400, "Bad Request"},
    {401, "Unauthorized"},
    {402, "Payment Required"},
    {403, "Forbidden"},
    {404, "Not Found"},
    {405, "Method Not Allowed"},
    {406, "Not Acceptable"},
    {407, "Proxy Authentication Required"},
    {408, "Request Timeout"},
    {409, "Conflict"},
    {410, "Gone"},
    {411, "Length Required"},
    {412, "Precondition Failed"},
    {413, "Payload Too Large"},
    {414, "URI Too Long"},
    {415, "Unsupported Media Type"},
    {416, "Range Not Satisfiable"},
    {417, "Expectation Failed"},
    {418, "I'm a teapot"},
    {421, "Misdirected Request"},
    {422, "Unprocessable Entity"},
    {423, "Locked"},
    {424, "Failed Dependency"},
    {426, "Upgrade Required"},
    {428, "Precondition Required"},
    {429, "Too Many Requests"},
    {431, "Request Header Fields Too Large"},
    {451, "Unavailable For Legal Reasons"},
    {500, "Internal Server Error"},
    {501, "Not Implemented"},
    {502, "Bad Gateway"},
    {503, "Service Unavailable"},
    {504, "Gateway Timeout"},
    {505, "HTTP Version Not Specified"},
    {506, "Variant Also Negotiates"},
    {507, "Insufficient Storage"},
    {508, "Loop Detected"},
    {510, "Not Extended"},
    {511, "Network Authentication Required"},
};

constexpr Entry kCommonDescriptions[] = {
    {RD_SUCCESS, "Success"},
    {RD_TIMEOUT, "Timeout"},
    {RD_OUT_OF_RANGE, "Out of range"},
    {RD_ALREADY_EXISTS, "Already exists"},
    {RD_CANCEL_REQUESTED, "Cancel requested"},
    {RD_NOT_FOUND, "Not found"},
    {RD_ALREADY_INITIALIZED, "Already initialized"},
    {RD_NOT_INITIALIZED, "Not initialized"},
    {RD_INVALID_HANDLE, "Invalid handle"},
    {RD_INVALID_POINTER, "Invalid pointer"},
    {RD_INVALID_ADDRESS, "Invalid address"},
    {RD_NOT_IMPLEMENTED, "Not implemented"},
    {RD_OUT_OF_MEMORY, "Out of memory"},
    {RD_MISALIGNED_SIZE, "Misaligned size"},
    {RD_MISALIGNED_ADDRESS, "Misaligned address"},
    {RD_BUSY, "Busy"},
    {RD_NO_DATA, "No data"},
    {RD_INVALID_COMBINATION, "Invalid combination"},
    {RD_INVALID_ENUM_VALUE, "Invalid enum value"},
    {RD_INVALID_SIZE, "Invalid size"},
    {RD_ALREADY_DONE, "Already done"},
    {RD_NOT_AUTHORIZED, "Not authorized"},
    {RD_TOO_LARGE, "Too large"},
    {RD_INVALID_SELECTION, "Invalid selection"},
};

constexpr const char* kUnknown = "<unknown>";

const char* find(std::span<const Entry> entries, int code) {
    for (const Entry& entry : entries) {
        if (entry.code == code) {
            return entry.text;
        }
    }
    return nullptr;
}

const char* find_or_unknown(std::span<const Entry> entries, int code) {
    const char* text = find(entries, code);
    return text != nullptr ? text : kUnknown;
}

const char* own_result_text(Result result) {
    switch (result) {
        case kInvalidArgument:
            return "Invalid argument";
        case kCancelled:
            return "Operation cancelled";
        case kSkipped:
            return "Operation skipped";
        case kThreadCreateFailed:
            return "Thread creation failed";
        case kParseFailed:
            return "Parse failed";
        case kBadData:
            return "Bad data";
        case kHttpTooManyRedirects:
            return "Too many redirects";
        case kCurlInitFailed:
            return "Failed to start curl";
        default:
            return nullptr;
    }
}

}  // namespace

std::string describe(Result result) {
    const int module = R_MODULE(result);
    const int description = R_DESCRIPTION(result);

    if (module == RM_APPLICATION) {
        if (const char* text = own_result_text(result)) {
            return text;
        }
        if (result >= kHttpErrorBase && result < kHttpErrorEnd) {
            const int status = static_cast<int>(result - kHttpErrorBase);
            const char* text = find(kHttpStatus, status);
            return std::format("HTTP {}: {}", status, text != nullptr ? text : "Unknown Response Code");
        }
        if (result >= kCurlErrorBase && result < kCurlErrorEnd) {
            return curl_easy_strerror(static_cast<CURLcode>(result - kCurlErrorBase));
        }
    }

    for (const ModuleEntry& entry : kModuleDescriptions) {
        if (entry.module == module && entry.code == description) {
            return entry.text;
        }
    }

    return find_or_unknown(kCommonDescriptions, description);
}

std::string error_text(std::string_view what, Result result) {
    const int level = R_LEVEL(result);
    const int summary = R_SUMMARY(result);
    const int module = R_MODULE(result);
    const int description = R_DESCRIPTION(result);

    return std::format(
        "{}\nResult code: 0x{:08X}\nLevel: {} ({})\nSummary: {} ({})\nModule: {} ({})\nDesc: {} ({})", what,
        static_cast<u32>(result), find_or_unknown(kLevels, level), level, find_or_unknown(kSummaries, summary), summary,
        find_or_unknown(kModules, module), module, describe(result), description);
}

std::string errno_text(std::string_view what, int error) {
    const int code = std::abs(error);
    return std::format("{}\nI/O Error: {} ({})", what, std::strerror(code), code);
}

void panic(const std::string& text) {
    gspWaitForVBlank();
    consoleInit(GFX_TOP, nullptr);

    std::printf("\ntman cannot continue.\n\n%s\n\nPress any button to exit.\n", text.c_str());

    gfxFlushBuffers();
    gfxSwapBuffers();
    gspWaitForVBlank();

    while (aptMainLoop()) {
        hidScanInput();
        if ((hidKeysDown() & ~static_cast<u32>(KEY_TOUCH)) != 0) {
            break;
        }
        gspWaitForVBlank();
    }

    gfxExit();
    std::exit(1);
}

}  // namespace tman::sys
