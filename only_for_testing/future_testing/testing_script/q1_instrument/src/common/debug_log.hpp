#pragma once
// ---------------------------------------------------------------------------
// DebugLog — human-readable diagnostic trace for every run of the program.
//
// PURPOSE: whenever a run fails (window won't open, file missing, screenshot
// not saved, crash mid-session), this file is the first place to look.
// It is completely SEPARATE from the experiment JSONL log: the JSONL stays
// analysis-pure (only pre-registered event types), the debug log holds
// everything about how the program itself behaved.
//
// BEHAVIOR:
//   - ONE FILE PER RUN: the caller passes a filename containing the UTC
//     date-time + epoch seconds (see utc_run_stamp()), so every run is a
//     separate, self-identifying file. Each file opens with a "RUN START"
//     banner naming the app version and mode.
//   - Every line goes BOTH to the console (std::cout) and to the file.
//   - Format: [UTC timestamp] [LEVEL] message
//   - Flushed after every line, so a crash loses at most one message.
// ---------------------------------------------------------------------------

#include <fstream>
#include <iostream>
#include <string>

#include "common/iso_time.hpp"

class DebugLog {
public:
    // open() — call once at program start, after the log directory exists.
    // Returns false if the file could not be opened (messages then still go
    // to the console, so the program keeps working without the file).
    static bool open(const std::string& path, const std::string& run_banner) {
        file().open(path, std::ios::app);
        write("INFO", "================ RUN START: " + run_banner + " ================");
        return file().is_open();
    }

    // write() — core sink: one line to console + file, timestamped, flushed.
    static void write(const std::string& level, const std::string& msg) {
        const std::string line = "[" + utc_now_iso8601_ms() + "] [" + level + "] " + msg;
        std::cout << line << std::endl;
        if (file().is_open()) {
            file() << line << '\n';
            file().flush();
        }
    }

    // Convenience levels: use info() for normal progress, warn() for
    // recoverable oddities, error() for failures worth investigating.
    static void info(const std::string& m) { write("INFO", m); }
    static void warn(const std::string& m) { write("WARN", m); }
    static void error(const std::string& m) { write("ERROR", m); }

private:
    // Single shared file stream for the whole process.
    static std::ofstream& file() {
        static std::ofstream f;
        return f;
    }
};
