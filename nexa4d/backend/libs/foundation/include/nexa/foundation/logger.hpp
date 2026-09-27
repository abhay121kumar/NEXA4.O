// nexa::foundation — the debug log every NEXA process writes, in one format a person can read.
//
// Owner rule 2026-09-27: a log must read like the company's (TangoEye) logs - every line says WHEN, how serious, WHERE
// in the code (line, file, function) and WHAT happened in plain words; a file has a Created banner at the top and an
// Ended banner at the bottom; every process has its own file, named for the day; a long-running child (there, one
// per camera stream; here, one per understanding run) has its own file too.
//
//   27-09-2026 00:38:20 | Info | 214 | nexa_application.hpp | understand | Pass B1 (systems) begin : max 400 tokens
//   27-09-2026 00:39:07 | Info | 231 | nexa_application.hpp | understand | Pass B1 (systems) end : 47.2 s, 612 tokens, 3 systems
//
// This is the whole logger: levels, a file handler with the banners, an optional console handler (the CLI prints, the
// Studio forwards to Unreal's log), an optional second file for the current run, and the macros that capture the
// call site. Header-only, standard library only, thread-safe (the Studio understands on a worker thread). It never
// throws and never fails a caller: a log that cannot be written is a log that is silently dropped, not a crash.
//
// Message style (see docs/specifications/DEBUG-LOG-FORMAT-v1.md): a sentence a person can follow - what started, what
// came back, what was decided and why, what failed and what happens next. Numbers with their units. No identifiers a
// person outside the code would not know, unless the sentence explains them.
#pragma once

#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace nexa::foundation {

enum class LogLevel { Debug, Info, Warning, Error, Critical };

inline const char* logLevelName(LogLevel l) {
  switch (l) {
    case LogLevel::Debug: return "Debug";
    case LogLevel::Info: return "Info";
    case LogLevel::Warning: return "Warning";
    case LogLevel::Error: return "Error";
    default: return "Critical";
  }
}

namespace log_detail {
inline std::string stamp(const char* format) {
  const std::time_t now = std::time(nullptr);
  char s[40];
  std::strftime(s, sizeof s, format, std::localtime(&now));
  return s;
}
/** "D:/a/b/nexa_cli.cpp" -> "nexa_cli.cpp" (the company formatter keeps the file name without its path). */
inline std::string baseName(const char* file) {
  std::string f = file ? file : "";
  const auto cut = f.find_last_of("/\\");
  return cut == std::string::npos ? f : f.substr(cut + 1);
}
/** "nexa::application::NexaApplication::understand" -> "understand" (the last segment, as the company formatter does). */
inline std::string shortFunction(const char* function) {
  std::string f = function ? function : "";
  const auto cut = f.rfind("::");
  return cut == std::string::npos ? f : f.substr(cut + 2);
}
inline std::string banner(const char* word) {
  return std::string("----------------------------------------------------------------------\n ") + word + ": " + stamp("%Y.%m.%d %H:%M:%S")
       + "\n----------------------------------------------------------------------\n";
}
}  // namespace log_detail

/** One log line, formatted exactly as the company's LogTextFormatter formats it. */
inline std::string formatLogLine(LogLevel level, const char* file, const char* function, int line, const std::string& message) {
  return log_detail::stamp("%d-%m-%Y %H:%M:%S") + " | " + logLevelName(level) + " | " + std::to_string(line) + " | " + log_detail::baseName(file)
       + " | " + log_detail::shortFunction(function) + " | " + message;
}

class Logger {
 public:
  static Logger& instance() { static Logger L; return L; }

  /** The process's own file, named for the day like the company's: <dir>/<prefix><ddMMyyyy>.txt. Opened with the Created banner. */
  std::filesystem::path openDaily(const std::filesystem::path& dir, const std::string& prefix) {
    return open(dir / (prefix + log_detail::stamp("%d%m%Y") + ".txt"));
  }
  /** Open (append) a file as the process log; the previous process log, if any, gets its Ended banner. */
  std::filesystem::path open(const std::filesystem::path& path) {
    std::lock_guard<std::mutex> lock(mutex_);
    closeFile(process_);
    process_ = openFile(path);
    return path;
  }
  /** A second file that receives every line until endRun(): one per understanding run, beside its transcripts. */
  std::filesystem::path beginRun(const std::filesystem::path& path) {
    std::lock_guard<std::mutex> lock(mutex_);
    closeFile(run_);
    run_ = openFile(path);
    return path;
  }
  void endRun() { std::lock_guard<std::mutex> lock(mutex_); closeFile(run_); }
  /** Where lines also go on screen: the CLI's stdout, the Studio's UE_LOG. Empty function = file only. */
  void setConsole(std::function<void(LogLevel, const std::string&)> console) { std::lock_guard<std::mutex> lock(mutex_); console_ = std::move(console); }
  /** Lines below this level are dropped (default: everything is kept, as the company's LEVEL_ALL). */
  void setMinimumLevel(LogLevel l) { std::lock_guard<std::mutex> lock(mutex_); minimum_ = l; }
  /** Ended banners on both files; the process keeps running, nothing more is written until open() again. */
  void close() { std::lock_guard<std::mutex> lock(mutex_); closeFile(run_); closeFile(process_); }

  bool isOpen() const { std::lock_guard<std::mutex> lock(mutex_); return process_ && process_->stream.is_open(); }
  std::filesystem::path processFile() const { std::lock_guard<std::mutex> lock(mutex_); return process_ ? process_->path : std::filesystem::path{}; }
  std::filesystem::path runFile() const { std::lock_guard<std::mutex> lock(mutex_); return run_ ? run_->path : std::filesystem::path{}; }

  void log(LogLevel level, const char* file, const char* function, int line, const std::string& message) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (static_cast<int>(level) < static_cast<int>(minimum_)) return;
    const std::string text = formatLogLine(level, file, function, line, message);
    write(process_, text);
    write(run_, text);
    if (console_) { try { console_(level, text); } catch (...) {} }
  }

  ~Logger() { close(); }

 private:
  struct File { std::filesystem::path path; std::ofstream stream; };
  Logger() = default;
  Logger(const Logger&) = delete;
  Logger& operator=(const Logger&) = delete;

  static std::unique_ptr<File> openFile(const std::filesystem::path& path) {
    auto f = std::make_unique<File>();
    f->path = path;
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);
    f->stream.open(path, std::ios::app | std::ios::binary);
    if (f->stream.is_open()) { f->stream << log_detail::banner("Created"); f->stream.flush(); }
    return f;
  }
  static void closeFile(std::unique_ptr<File>& f) {
    if (f && f->stream.is_open()) { f->stream << log_detail::banner("Ended"); f->stream.flush(); f->stream.close(); }
    f.reset();
  }
  static void write(std::unique_ptr<File>& f, const std::string& text) {
    if (f && f->stream.is_open()) { f->stream << text << "\r\n"; f->stream.flush(); }
  }

  mutable std::mutex mutex_;
  std::unique_ptr<File> process_, run_;
  std::function<void(LogLevel, const std::string&)> console_;
  LogLevel minimum_ = LogLevel::Debug;
};

/**
 * "X begin" when constructed, "X end : N.N s" when it goes out of scope, so every stage of a run has a matching pair
 * a person can find. `note(...)` adds words to the end line ("47.2 s, 612 tokens, 3 systems").
 */
class LogScope {
 public:
  LogScope(const char* file, const char* function, int line, std::string what, LogLevel level = LogLevel::Info)
      : file_(file), function_(function), line_(line), what_(std::move(what)), level_(level), t0_(std::chrono::steady_clock::now()) {
    Logger::instance().log(level_, file_, function_, line_, what_ + " begin");
  }
  void note(const std::string& words) { note_ = words; }
  double seconds() const { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0_).count(); }
  ~LogScope() {
    char s[32]; std::snprintf(s, sizeof s, "%.1f s", seconds());
    Logger::instance().log(level_, file_, function_, line_, what_ + " end : " + s + (note_.empty() ? "" : ", " + note_));
  }
 private:
  const char* file_; const char* function_; int line_;
  std::string what_, note_;
  LogLevel level_;
  std::chrono::steady_clock::time_point t0_;
};

}  // namespace nexa::foundation

// The call site is captured here, as the company's LOG_INFO does: line, file, function.
#define NEXA_LOG_DEBUG(message)    ::nexa::foundation::Logger::instance().log(::nexa::foundation::LogLevel::Debug,    __FILE__, __func__, __LINE__, (message))
#define NEXA_LOG_INFO(message)     ::nexa::foundation::Logger::instance().log(::nexa::foundation::LogLevel::Info,     __FILE__, __func__, __LINE__, (message))
#define NEXA_LOG_WARNING(message)  ::nexa::foundation::Logger::instance().log(::nexa::foundation::LogLevel::Warning,  __FILE__, __func__, __LINE__, (message))
#define NEXA_LOG_ERROR(message)    ::nexa::foundation::Logger::instance().log(::nexa::foundation::LogLevel::Error,    __FILE__, __func__, __LINE__, (message))
#define NEXA_LOG_CRITICAL(message) ::nexa::foundation::Logger::instance().log(::nexa::foundation::LogLevel::Critical, __FILE__, __func__, __LINE__, (message))
/** A begin/end pair around a block: NEXA_LOG_SCOPE(scope, "Pass B1 (systems)"); ... scope.note("612 tokens"); */
#define NEXA_LOG_SCOPE(name, what) ::nexa::foundation::LogScope name(__FILE__, __func__, __LINE__, (what))
