// nexa::foundation — one place for every log NEXA writes.
//
// Owner rule 2026-09-27: whatever NEXA produces while it runs - the application log, the model server's output, the
// raw model transcripts, build and harness logs, bench and probe output - goes under ONE folder, <repo>/logs, never
// beside a model, under builds/, or wherever a script happened to point. NEXA_LOG_DIR overrides the root for a run.
//
//   logs/app/                        the running application (Unreal -abslog), one file per launch
//   logs/build/                      native and Studio builds, packaging, the build tools' own test runs
//   logs/model/                      nexa-llama-server.log: the local runtime's own output
//   logs/runs/<stamp>/transcripts/   every request body and raw response of one understanding, numbered
//   logs/cli/                        command-line runs the scripts redirect
//   logs/bench/                      local-model bench output and its transcripts
//   logs/probe/                      read-only knowledge-source studies
//   logs/harness/                    verification harness logs and their done-markers
//
// The repository root is found by walking up from a hint (an executable's folder, the Studio project folder) to the
// first folder that holds CMakeLists.txt and backend/. An installed copy that lives outside the repository logs under
// its own folder. Nothing here throws: a log path that cannot be created still comes back, and the writer says so.
#pragma once

#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <optional>
#include <string>

namespace nexa::foundation {

/** The nexa4d folder that contains `hint`, if any: the first ancestor holding CMakeLists.txt and backend/. */
inline std::optional<std::filesystem::path> repoRootFrom(std::filesystem::path hint) {
  std::error_code ec;
  if (hint.empty()) hint = std::filesystem::current_path(ec);
  hint = std::filesystem::absolute(hint, ec);
  for (int up = 0; up < 10 && !hint.empty(); ++up) {
    if (std::filesystem::exists(hint / "CMakeLists.txt", ec) && std::filesystem::is_directory(hint / "backend", ec)) return hint;
    const std::filesystem::path parent = hint.parent_path();
    if (parent == hint) break;
    hint = parent;
  }
  return std::nullopt;
}

/** The one log folder: NEXA_LOG_DIR, else <repo>/logs found from the hint, else from the working directory, else <hint>/logs. */
inline std::filesystem::path logRoot(const std::filesystem::path& hint = {}) {
  if (const char* e = std::getenv("NEXA_LOG_DIR")) if (*e) return std::filesystem::path(e);
  if (auto root = repoRootFrom(hint)) return *root / "logs";
  if (auto root = repoRootFrom({})) return *root / "logs";
  std::error_code ec;
  return (hint.empty() ? std::filesystem::current_path(ec) : hint) / "logs";
}

/** `logs/<kind>`, created if it can be. */
inline std::filesystem::path logDir(const char* kind, const std::filesystem::path& hint = {}) {
  const std::filesystem::path dir = logRoot(hint) / kind;
  std::error_code ec;
  std::filesystem::create_directories(dir, ec);
  return dir;
}

/** yyyymmdd-HHMMSS, local time: the stamp every run folder and log file carries. */
inline std::string runStamp() {
  const std::time_t now = std::time(nullptr);
  char s[32];
  std::strftime(s, sizeof s, "%Y%m%d-%H%M%S", std::localtime(&now));
  return s;
}

}  // namespace nexa::foundation
