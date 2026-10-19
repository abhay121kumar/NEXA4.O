// nexa::models — where the local runtime and its weights are, and how it is run.
//
// Resolution order, first hit wins:
//   1. environment       NEXA_LLAMA_SERVER, NEXA_MODEL_GGUF, NEXA_MODEL_PORT
//   2. a file            nexa-model.json beside the executable  {"server": "...", "model": "..."}
//   3. the machine's own toolchain, at the path it has lived at since NEXA-3
//
// Nothing here downloads anything. If the runtime or the weights are not where these say, the answer is an error a
// person can read, and the search that found them is written into that error so it can be fixed.
#pragma once

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

#include "nexa/foundation/log_paths.hpp"
#include "nexa/foundation/logger.hpp"
#include "nexa/foundation/serialization.hpp"

namespace nexa::models {

struct LlamaCppConfig {
  std::filesystem::path server_exe;
  std::filesystem::path model_gguf;
  std::string host = "127.0.0.1";
  int port = 8099;
  // 12, not 8, since 2026-10-19: llama-bench on this machine (i7-1355U, 10 cores / 12 threads, the 7B Q4_K_M, prompt 256,
  // answer 64, three repetitions) gave 3.69 tokens/s at 6 and 8 threads, 3.40 at 10 and 4.04 at 12 for the answer,
  // and 14.5 / 17.0 / 18.3 / 19.1 tokens/s for the prompt (third_party/ai_agent_debugging/evidence/n10/thread-bench-
  // 20261019-082707.md). The live run of N10 step 6 checks it holds beside the Studio; if not, this goes back to 8.
  int threads = 12;
  // Memory management (N10, 2026-10-19): after this many idle seconds the runtime puts the model to sleep (its 4.4 GB
  // of weights leave memory) and reloads it on the next request, which then takes the load time (~15-18 s here) more.
  // 0 keeps the model resident. NEXA_MODEL_IDLE_SLEEP_S and "idle_sleep_s" in nexa-model.json override it.
  int idle_sleep_s = 900;
  int context_tokens = 4096;        // half the KV cache: these passes never approach 4k, and memory here is shared with the GPU
  int ready_timeout_s = 240;        // the 7B takes ~15-30 s to load on this machine; a cold disk can triple that
  // Past that, the wait goes on while the runtime is still visibly loading (its memory still growing), up to this cap,
  // and ends early once it has not grown for ready_stall_s. 2026-10-02 18:07: on a machine short of memory the load
  // took 4 min 0.1 s and was stopped at 240 s, a tenth of a second before it would have answered.
  int ready_cap_s = 600;
  int ready_stall_s = 60;
  int request_timeout_s = 900;      // a full structure pass at 3.6 tok/s can run past five minutes
  std::filesystem::path log_dir;    // where the server's own output goes; empty means <repo>/logs/model (log_paths.hpp)
  std::string how_resolved;         // for the error message and the diagnostic record

  static LlamaCppConfig resolve(const std::filesystem::path& executable_dir = {}) {
    LlamaCppConfig c;
    if (const char* s = std::getenv("NEXA_LLAMA_SERVER")) { c.server_exe = s; c.how_resolved = "environment"; }
    if (const char* m = std::getenv("NEXA_MODEL_GGUF")) { c.model_gguf = m; c.how_resolved = "environment"; }
    if (const char* p = std::getenv("NEXA_MODEL_PORT")) { const int port = std::atoi(p); if (port > 0 && port < 65536) c.port = port; }
    if (const char* s = std::getenv("NEXA_MODEL_IDLE_SLEEP_S")) { if (*s) c.idle_sleep_s = std::max(0, std::atoi(s)); }

    if ((c.server_exe.empty() || c.model_gguf.empty()) && !executable_dir.empty()) {
      const auto file = executable_dir / "nexa-model.json";
      std::ifstream in(file);
      if (in) {
        try {
          const auto j = nexa::foundation::Json::parse(in);
          if (c.server_exe.empty() && j.contains("server")) c.server_exe = j.at("server").get<std::string>();
          if (c.model_gguf.empty() && j.contains("model")) c.model_gguf = j.at("model").get<std::string>();
          if (j.contains("port")) c.port = j.at("port").get<int>();
          if (j.contains("threads")) c.threads = j.at("threads").get<int>();
          if (j.contains("idle_sleep_s")) c.idle_sleep_s = std::max(0, j.at("idle_sleep_s").get<int>());
          c.how_resolved = c.how_resolved.empty() ? file.string() : c.how_resolved + " + " + file.string();
        } catch (...) { /* an unreadable file is the same as no file */ }
      }
    }

    // The runtime and weights this machine already had before NEXA-4 existed. Machine-specific, and named as such.
    if (c.server_exe.empty()) { c.server_exe = R"(D:\personal project\NEXA-3\.toolchain\llama.cpp\llama-server.exe)"; c.how_resolved += (c.how_resolved.empty() ? "" : " + ") + std::string("NEXA-3 toolchain default"); }
    if (c.model_gguf.empty()) { c.model_gguf = R"(D:\personal project\NEXA-3\.toolchain\models\qwen2.5-7b-instruct-q4_k_m.gguf)"; }
    // owner rule 2026-09-27: every log under one folder; the executable's folder is the hint that finds the repository
    // named here, created by the process that starts the runtime: naming must not make folders, or an editor run
    // whose executable lives on another drive leaves an empty logs\model there before the real path is chosen
    if (c.log_dir.empty()) c.log_dir = nexa::foundation::logRoot(executable_dir) / "model";
    return c;
  }

  std::string baseUrl() const { return "http://" + host + ":" + std::to_string(port); }
};

}  // namespace nexa::models
