// nexa::models — owning the local runtime.
//
// NEXA starts llama-server itself, bound to 127.0.0.1, and stops exactly the process it started - never one by
// name, because a person may have their own running. "Ready" means the health endpoint answers {"status":"ok"}: the
// server answers 503 "Loading model" for the first half minute, and a start that returned as soon as the port was
// open would hand the first request to a model that is not there yet. The server's own output goes to a log on D:
// so a failure can be read rather than guessed at.
//
// Windows only for now. The path to the runtime is the one thing here that is platform-specific and it is
// deliberately not hidden: the day this runs elsewhere, this file is the one to change.
#pragma once

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <thread>

#include "nexa/models/llama_cpp_config.hpp"
#include "nexa/models/model_error.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifndef PSAPI_VERSION
#define PSAPI_VERSION 2   // K32GetProcessMemoryInfo from kernel32: no psapi import library needed (N10)
#endif
#include <psapi.h>
#endif

namespace nexa::models {

// A tiny health probe over a plain socket-free path: WinHTTP GET. Declared here, defined in the client header, so the
// process can ask without owning a client.
bool httpGetIsOk(const std::string& host, int port, const std::string& path, int timeout_ms, std::string* body);

class LlamaCppProcess {
 public:
  explicit LlamaCppProcess(LlamaCppConfig config) : config_(std::move(config)) {}
  ~LlamaCppProcess() { stop(); }
  LlamaCppProcess(const LlamaCppProcess&) = delete;
  LlamaCppProcess& operator=(const LlamaCppProcess&) = delete;

  const LlamaCppConfig& config() const { return config_; }
  bool running() const { return running_; }
  bool ownedByUs() const { return owned_; }
  /** The runtime's working set in MB, for the runtime line (0 when not running or not ours to read). A sleeping
   *  runtime shows it: the weights are gone from memory until the next request wakes it. */
  int memoryMB() const {
#ifdef _WIN32
    if (!running_ || !process_) return 0;
    PROCESS_MEMORY_COUNTERS pmc{}; pmc.cb = sizeof pmc;
    if (!K32GetProcessMemoryInfo(process_, &pmc, sizeof pmc)) return 0;
    return static_cast<int>(pmc.WorkingSetSize / (1024u * 1024u));
#else
    return 0;
#endif
  }
  unsigned long pid() const { return pid_; }

  /** True if a server is already answering on the configured port - someone else's, or a previous NEXA's. */
  bool alreadyServing() const { return httpGetIsOk(config_.host, config_.port, "/health", 1500, nullptr); }

  ModelError start() {
    namespace fs = std::filesystem;
    if (!fs::exists(config_.server_exe))
      return {"RUNTIME_MISSING", "The local model runtime is not at " + config_.server_exe.string() + " (looked via " + config_.how_resolved + ")."};
    if (!fs::exists(config_.model_gguf))
      return {"MODEL_MISSING", "The model weights are not at " + config_.model_gguf.string() + "."};
    NEXA_LOG_INFO("Starting the model runtime : " + config_.server_exe.filename().string() + " with weights " + config_.model_gguf.filename().string()
                  + " on port " + std::to_string(config_.port) + ", " + std::to_string(config_.threads) + " threads, context " + std::to_string(config_.context_tokens) + " tokens"
                  + (config_.idle_sleep_s > 0 ? ", asleep after " + std::to_string(config_.idle_sleep_s) + " s idle" : ", kept resident"));
    if (alreadyServing()) { NEXA_LOG_INFO("A model runtime is already serving on port " + std::to_string(config_.port) + "; using it, not owning it"); running_ = true; owned_ = false; return ModelError::none(); }

#ifdef _WIN32
    std::string cmd = "\"" + config_.server_exe.string() + "\" -m \"" + config_.model_gguf.string() + "\" --host " + config_.host +
                      " --port " + std::to_string(config_.port) + " -c " + std::to_string(config_.context_tokens) +
                      " -t " + std::to_string(config_.threads) + " --jinja --no-warmup"
                      + (config_.idle_sleep_s > 0 ? " --sleep-idle-seconds " + std::to_string(config_.idle_sleep_s) : std::string());
    fs::create_directories(config_.log_dir);
    const fs::path logPath = config_.log_dir / "nexa-llama-server.log";
    SECURITY_ATTRIBUTES sa{}; sa.nLength = sizeof sa; sa.bInheritHandle = TRUE;
    HANDLE log = CreateFileW(logPath.wstring().c_str(), GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    STARTUPINFOA si{}; si.cb = sizeof si;
    if (log != INVALID_HANDLE_VALUE) { si.dwFlags = STARTF_USESTDHANDLES; si.hStdOutput = log; si.hStdError = log; si.hStdInput = nullptr; }
    PROCESS_INFORMATION pi{};
    std::string mutableCmd = cmd;
    // A job object with kill-on-close: if this process dies for any reason - a crash on another thread included -
    // Windows ends the runtime with it. The alternative was measured: an application crash left a five-gigabyte
    // llama-server generating into the void, with nobody to stop it.
    //
    // The job is made and the runtime is started SUSPENDED, joined to the job, and only then allowed to run. Starting
    // it first and joining a moment later left a window - short, but real - in which a crash orphaned the runtime, and
    // a runtime orphaned that way holds five gigabytes until someone notices it in Task Manager.
    job_ = CreateJobObjectW(nullptr, nullptr);
    if (job_)
    {
      JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
      limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
      SetInformationJobObject(job_, JobObjectExtendedLimitInformation, &limits, sizeof limits);
    }
    const BOOL ok = CreateProcessA(nullptr, mutableCmd.data(), nullptr, nullptr, log != INVALID_HANDLE_VALUE,
                                   CREATE_NO_WINDOW | CREATE_SUSPENDED, nullptr, nullptr, &si, &pi);
    if (log != INVALID_HANDLE_VALUE) CloseHandle(log);
    if (!ok) {
      if (job_) { CloseHandle(job_); job_ = nullptr; }
      return {"START_FAILED", "Windows would not start the model runtime (error " + std::to_string(GetLastError()) + "). Its log is " + logPath.string() + "."};
    }
    process_ = pi.hProcess; pid_ = pi.dwProcessId;
    owned_ = true;
    if (job_ && !AssignProcessToJobObject(job_, process_)) {
      // it could not be tied to this process's life, so it must not be left running at all
      TerminateProcess(process_, 0); CloseHandle(pi.hThread); CloseHandle(process_); process_ = nullptr; owned_ = false;
      CloseHandle(job_); job_ = nullptr;
      return {"START_FAILED", "The model runtime could not be tied to this application's lifetime, so it was stopped rather than left to outlive it (error " + std::to_string(GetLastError()) + ")."};
    }
    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);
    log_path_ = logPath.string();
#else
    return {"START_FAILED", "Starting the local runtime is implemented for Windows only."};
#endif

    // Ready, or not yet: normally within ready_timeout_s; past it the wait goes on while the runtime is still loading
    // - its memory still growing as the weights come in - up to ready_cap_s, and ends once it has not grown for
    // ready_stall_s. A slow load is told from a stuck one by whether it still moves, not by the clock alone.
    const auto tStart = std::chrono::steady_clock::now();
    NEXA_LOG_INFO("Waiting for the model runtime to load: normally within " + std::to_string(config_.ready_timeout_s) + " s, longer while it is still loading, at most "
                  + std::to_string(config_.ready_cap_s) + " s; its own log is " + log_path_);
    auto since = [](std::chrono::steady_clock::time_point from) { return std::chrono::duration<double>(std::chrono::steady_clock::now() - from).count(); };
    std::uint64_t resident = 0;
    auto lastGrowth = tStart, lastReport = tStart;
    bool stalled = false;
    for (;;) {
      std::string body;
      if (httpGetIsOk(config_.host, config_.port, "/health", 2000, &body) && body.find("\"ok\"") != std::string::npos) {
        { char b[32]; std::snprintf(b, sizeof b, "%.1f", since(tStart));
          NEXA_LOG_INFO("The model runtime is ready after " + std::string(b) + " s"); }
        running_ = true; return ModelError::none();
      }
#ifdef _WIN32
      if (process_ && WaitForSingleObject(process_, 0) == WAIT_OBJECT_0) { NEXA_LOG_ERROR("The model runtime exited while loading; see " + log_path_); stop(); return {"START_FAILED", "The model runtime exited while loading. Its log is " + log_path_ + "."}; }
#endif
      const std::uint64_t now_resident = residentBytes();
      if (now_resident > resident + (16ull << 20)) { resident = now_resident; lastGrowth = std::chrono::steady_clock::now(); }
      const double elapsed = since(tStart);
      stalled = since(lastGrowth) >= config_.ready_stall_s;
      if (elapsed >= config_.ready_cap_s || (elapsed >= config_.ready_timeout_s && stalled)) break;
      if (elapsed >= config_.ready_timeout_s && since(lastReport) >= 30.0) {
        lastReport = std::chrono::steady_clock::now();
        char b[200]; std::snprintf(b, sizeof b, "Still loading after %.0f s: %.1f GB of the model in memory and still growing; waiting on, at most %d s",
                                   elapsed, static_cast<double>(resident) / 1073741824.0, config_.ready_cap_s);
        NEXA_LOG_INFO(b);
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(750));
    }
    const std::string waited = std::to_string(static_cast<int>(since(tStart) + 0.5));
    NEXA_LOG_ERROR("The model did not finish loading within " + waited + " s" + (stalled ? ", and it had stopped loading" : "") + "; stopping it");
    stop();
    return {"NOT_READY", "The model did not finish loading within " + waited + " seconds" + (stalled ? ", and it had stopped making progress" : "") + "."};
  }

  /** Stops only what we started. A server that was already there when we arrived is left exactly as it was. */
  void stop() {
    running_ = false;
    if (!owned_) return;
    NEXA_LOG_INFO("Stopping the model runtime this process started");
#ifdef _WIN32
    if (process_) { TerminateProcess(process_, 0); WaitForSingleObject(process_, 5000); CloseHandle(process_); process_ = nullptr; }
    if (job_) { CloseHandle(job_); job_ = nullptr; }
#endif
    owned_ = false;
  }

  const std::string& logPath() const { return log_path_; }

 private:
  // How much of the runtime is in memory now. It grows while the weights load, which tells a slow load from a stuck
  // one. Read through kernel32's K32GetProcessMemoryInfo, looked up at run time so neither toolchain needs psapi; 0 when
  // it cannot be read, and the wait then ends at ready_timeout_s, as it always did.
  std::uint64_t residentBytes() const {
#ifdef _WIN32
    struct Counters { DWORD cb; DWORD PageFaultCount; SIZE_T PeakWorkingSetSize; SIZE_T WorkingSetSize; SIZE_T QuotaPeakPagedPoolUsage; SIZE_T QuotaPagedPoolUsage;
                      SIZE_T QuotaPeakNonPagedPoolUsage; SIZE_T QuotaNonPagedPoolUsage; SIZE_T PagefileUsage; SIZE_T PeakPagefileUsage; };
    using Query = BOOL(WINAPI*)(HANDLE, Counters*, DWORD);
    static const Query query = reinterpret_cast<Query>(reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "K32GetProcessMemoryInfo")));
    Counters c{}; c.cb = sizeof c;
    if (process_ && query && query(process_, &c, sizeof c)) return static_cast<std::uint64_t>(c.WorkingSetSize);
#endif
    return 0;
  }

  LlamaCppConfig config_;
  bool running_ = false, owned_ = false;
  std::string log_path_;
#ifdef _WIN32
  HANDLE process_ = nullptr;
  HANDLE job_ = nullptr;
  DWORD pid_ = 0;
#endif
};

}  // namespace nexa::models
