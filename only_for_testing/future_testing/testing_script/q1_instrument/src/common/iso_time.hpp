#pragma once
#include <chrono>
#include <format>
#include <string>

// UTC only — portable MinGW toolchains ship no tzdb, so never use current_zone().
inline std::string utc_now_iso8601_ms() {
    using namespace std::chrono;
    auto now = floor<milliseconds>(system_clock::now());
    return std::format("{:%FT%T}Z", now);
}

// Filename-safe run stamp: UTC date-time + epoch seconds, e.g.
// "20260809-112217_epoch1786620137". Used to give every run its own
// debug log file (no ':' — not allowed in Windows filenames).
inline std::string utc_run_stamp() {
    using namespace std::chrono;
    auto now = floor<seconds>(system_clock::now());
    auto epoch_s = duration_cast<seconds>(now.time_since_epoch()).count();
    return std::format("{:%Y%m%d-%H%M%S}_epoch{}", now, epoch_s);
}
