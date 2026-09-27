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

  /** True if a server is already answering on the configured port - someone else's, or a previous NEXA's. */
  bool alreadyServing() const { return httpGetIsOk(config_.host, config_.port, "/health", 1500, nullptr); }

  ModelError start() {
    namespace fs = std::filesystem;
    if (!fs::exists(config_.server_exe))
      return {"RUNTIME_MISSING", "The local model runtime is not at " + config_.server_exe.string() + " (looked via " + config_.how_resolved + ")."};
    if (!fs::exists(config_.model_gguf))
      return {"MODEL_MISSING", "The model weights are not at " + config_.model_gguf.string() + "."};
    NEXA_LOG_INFO("Starting the model runtime : " + config_.server_exe.filename().string() + " with weights " + config_.model_gguf.filename().string()
                  + " on port " + std::to_string(config_.port) + ", " + std::to_string(config_.threads) + " threads, context " + std::to_string(config_.context_tokens) + " tokens");
    if (alreadyServing()) { NEXA_LOG_INFO("A model runtime is already serving on port " + std::to_string(config_.port) + "; using it, not owning it"); running_ = true; owned_ = false; return ModelError::none(); }

#ifdef _WIN32
    std::string cmd = "\"" + config_.server_exe.string() + "\" -m \"" + config_.model_gguf.string() + "\" --host " + config_.host +
                      " --port " + std::to_string(config_.port) + " -c " + std::to_string(config_.context_tokens) +
                      " -t " + std::to_string(config_.threads) + " --jinja --no-warmup";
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

    const auto tStart = std::chrono::steady_clock::now();
    NEXA_LOG_INFO("Waiting up to " + std::to_string(config_.ready_timeout_s) + " s for the model runtime to load; its own log is " + log_path_);
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(config_.ready_timeout_s);
    while (std::chrono::steady_clock::now() < deadline) {
      std::string body;
      if (httpGetIsOk(config_.host, config_.port, "/health", 2000, &body) && body.find("\"ok\"") != std::string::npos) {
        { char b[32]; std::snprintf(b, sizeof b, "%.1f", std::chrono::duration<double>(std::chrono::steady_clock::now() - tStart).count());
          NEXA_LOG_INFO("The model runtime is ready after " + std::string(b) + " s"); }
        running_ = true; return ModelError::none();
      }
#ifdef _WIN32
      if (process_ && WaitForSingleObject(process_, 0) == WAIT_OBJECT_0) { NEXA_LOG_ERROR("The model runtime exited while loading; see " + log_path_); stop(); return {"START_FAILED", "The model runtime exited while loading. Its log is " + log_path_ + "."}; }
#endif
      std::this_thread::sleep_for(std::chrono::milliseconds(750));
    }
    NEXA_LOG_ERROR("The model did not finish loading within " + std::to_string(config_.ready_timeout_s) + " s; stopping it");
    stop();
    return {"NOT_READY", "The model did not finish loading within " + std::to_string(config_.ready_timeout_s) + " seconds."};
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
