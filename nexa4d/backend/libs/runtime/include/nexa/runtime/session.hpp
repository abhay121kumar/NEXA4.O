// nexa::runtime — a session that survives being killed.
//
// Three things are needed for that, and they are cheap if they are designed together:
//   * an autosave, written atomically, on a policy rather than on hope;
//   * a marker saying whether the last session ended cleanly, so a crash is a fact rather than a guess;
//   * recovery that names what it found and how old it is, and never silently overwrites the live file.
//
// Telemetry is here too, because it is a session concern. It is off unless the person turns it on, it records
// counters and timings only, it names everything it records, and it is written beside the project rather than sent
// anywhere. Nothing in this file reaches the network.
#pragma once

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "nexa/foundation/errors.hpp"
#include "nexa/foundation/serialization.hpp"
#include "nexa/world/world.hpp"

namespace nexa::runtime {

using nexa::foundation::Json;
using nexa::foundation::Status;
using nexa::foundation::okStatus;
using nexa::world::World;

inline std::string utcNow() {
  const auto now = std::chrono::system_clock::now();
  const auto secs = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
  std::ostringstream s; s << secs;
  return s.str();      // seconds since epoch: comparable, sortable, and free of locale surprises
}

// ---------------------------------------------------------------- autosave and crash recovery

struct AutosavePolicy {
  double interval_s = 30.0;      // how often, at most
  std::size_t keep = 3;          // how many to keep, oldest deleted first
};

struct Recovery {
  bool available = false;
  std::filesystem::path world;
  std::string session, started_utc, last_autosave_utc;
  std::uint64_t generation = 0;
  std::string reason;            // ordinary words: what happened and what is being offered
};

class SessionJournal {
 public:
  SessionJournal(std::filesystem::path directory, std::string session_id, AutosavePolicy policy = {})
      : dir_(std::move(directory)), session_(std::move(session_id)), policy_(policy) {}

  const std::filesystem::path& directory() const { return dir_; }
  const std::string& session() const { return session_; }

  Status begin() {
    std::error_code ec;
    std::filesystem::create_directories(dir_, ec);
    if (ec) return Status::failure("JOURNAL_DIRECTORY", ec.message());
    started_ = utcNow();
    return writeMarker(false);
  }

  // Written atomically: a temporary file then a rename, so a kill during the write cannot leave a half file.
  Status autosave(const World& world, std::uint64_t generation, bool force = false) {
    const auto now = std::chrono::steady_clock::now();
    if (!force && wrote_once_) {
      const double since = std::chrono::duration<double>(now - last_write_).count();
      if (since < policy_.interval_s) return Status::failure("TOO_SOON", "the autosave interval has not elapsed");
    }
    std::error_code ec;
    std::filesystem::create_directories(dir_, ec);
    const std::string name = "autosave-" + session_ + "-" + std::to_string(++sequence_) + ".json";
    const std::filesystem::path target = dir_ / name;
    const std::filesystem::path temp = dir_ / (name + ".partial");
    {
      std::ofstream out(temp, std::ios::binary | std::ios::trunc);
      if (!out) return Status::failure("AUTOSAVE_OPEN", temp.string());
      out << world.dump();
      if (!out) return Status::failure("AUTOSAVE_WRITE", temp.string());
    }
    std::filesystem::rename(temp, target, ec);
    if (ec) { std::filesystem::remove(temp); return Status::failure("AUTOSAVE_RENAME", ec.message()); }
    autosaves_.push_back(target);
    generation_ = generation;
    last_autosave_ = utcNow();
    last_write_ = now;
    wrote_once_ = true;
    prune();
    return writeMarker(false);
  }

  // The session ended on purpose. What is left behind is a clean marker, so the next start does not offer recovery.
  Status endCleanly() { return writeMarker(true); }

  std::size_t autosaveCount() const { return autosaves_.size(); }
  std::uint64_t savedGeneration() const { return generation_; }

  // Is there work left behind by a session that never finished? Answers from the files alone.
  static Recovery findRecoverable(const std::filesystem::path& directory) {
    Recovery out;
    const std::filesystem::path markerPath = directory / "session.json";
    if (!std::filesystem::exists(markerPath)) { out.reason = "There is nothing to recover."; return out; }
    Json marker;
    try {
      std::ifstream in(markerPath);
      in >> marker;
    } catch (const std::exception&) { out.reason = "The session record could not be read."; return out; }
    if (marker.value("clean", true)) { out.reason = "The last session was closed properly."; return out; }
    out.session = marker.value("session", std::string{});
    out.started_utc = marker.value("started_utc", std::string{});
    out.last_autosave_utc = marker.value("last_autosave_utc", std::string{});
    out.generation = marker.value("generation", std::uint64_t{0});
    const std::string named = marker.value("last_autosave", std::string{});
    if (named.empty()) {
      out.reason = "The last session stopped unexpectedly, but nothing had been saved yet.";
      return out;
    }
    const std::filesystem::path world = directory / named;
    if (!std::filesystem::exists(world)) {
      out.reason = "The last session stopped unexpectedly and its saved work is missing.";
      return out;
    }
    out.available = true;
    out.world = world;
    out.reason = "The last session stopped unexpectedly. There is saved work from it, and I can open that.";
    return out;
  }

  // Recovery reads the file and hands back a world. It never writes over anything.
  static nexa::foundation::Result<World> recover(const Recovery& found) {
    if (!found.available) return nexa::foundation::Result<World>::failure("NOTHING_TO_RECOVER", found.reason);
    try {
      std::ifstream in(found.world);
      std::stringstream buffer; buffer << in.rdbuf();
      return nexa::foundation::Result<World>::success(World::fromString(buffer.str()));
    } catch (const std::exception& e) {
      return nexa::foundation::Result<World>::failure("RECOVERY_UNREADABLE", e.what());
    }
  }

 private:
  Status writeMarker(bool clean) {
    Json marker{{"session", session_}, {"started_utc", started_}, {"clean", clean},
                {"generation", generation_}, {"last_autosave_utc", last_autosave_},
                {"last_autosave", autosaves_.empty() ? std::string{} : autosaves_.back().filename().string()},
                {"autosaves_kept", autosaves_.size()}};
    const std::filesystem::path target = dir_ / "session.json";
    const std::filesystem::path temp = dir_ / "session.json.partial";
    {
      std::ofstream out(temp, std::ios::binary | std::ios::trunc);
      if (!out) return Status::failure("MARKER_OPEN", temp.string());
      out << marker.dump(2) << "\n";
      if (!out) return Status::failure("MARKER_WRITE", temp.string());
    }
    std::error_code ec;
    std::filesystem::rename(temp, target, ec);
    if (ec) { std::filesystem::remove(temp); return Status::failure("MARKER_RENAME", ec.message()); }
    return okStatus();
  }

  void prune() {
    while (autosaves_.size() > policy_.keep) {
      std::error_code ec;
      std::filesystem::remove(autosaves_.front(), ec);
      autosaves_.erase(autosaves_.begin());
    }
  }

  std::filesystem::path dir_;
  std::string session_, started_, last_autosave_;
  AutosavePolicy policy_;
  std::vector<std::filesystem::path> autosaves_;
  std::uint64_t generation_ = 0;
  std::size_t sequence_ = 0;
  std::chrono::steady_clock::time_point last_write_{};
  bool wrote_once_ = false;
};

// ---------------------------------------------------------------- telemetry, off by default

class Telemetry {
 public:
  // Off unless the person turns it on. Nothing is counted while it is off, so there is nothing to leak.
  void enable() { enabled_ = true; }
  void disable() { enabled_ = false; counters_.clear(); timings_.clear(); }
  bool enabled() const { return enabled_; }

  void count(const std::string& what, std::uint64_t times = 1) { if (enabled_) counters_[what] += times; }
  void measure(const std::string& what, double ms) {
    if (!enabled_) return;
    auto& t = timings_[what];
    t.samples++; t.total_ms += ms; t.worst_ms = std::max(t.worst_ms, ms);
  }
  std::uint64_t counter(const std::string& what) const {
    auto it = counters_.find(what); return it == counters_.end() ? 0 : it->second;
  }
  std::size_t measurements() const { return timings_.size(); }

  // Exactly what would be written, in ordinary words, so consent can be informed.
  std::vector<std::string> whatIsRecorded() const {
    std::vector<std::string> out;
    out.push_back("How many times each action happened, as numbers.");
    out.push_back("How long actions took, as milliseconds.");
    out.push_back("Nothing else. Not what you made, not what you typed, not who you are.");
    out.push_back("It is written to a file beside the project and is never sent anywhere.");
    return out;
  }

  Json toJson() const {
    Json counters = Json::object();
    for (const auto& [k, v] : counters_) counters[k] = v;
    Json times = Json::object();
    for (const auto& [k, v] : timings_)
      times[k] = Json{{"samples", v.samples}, {"total_ms", v.total_ms}, {"worst_ms", v.worst_ms},
                      {"mean_ms", v.samples ? v.total_ms / static_cast<double>(v.samples) : 0.0}};
    return Json{{"schema", "nexa.telemetry.v1"}, {"enabled", enabled_}, {"local_only", true},
                {"counters", counters}, {"timings", times}, {"records", whatIsRecorded()}};
  }

  Status write(const std::filesystem::path& file) const {
    if (!enabled_) return Status::failure("TELEMETRY_OFF", "nothing is recorded while telemetry is off");
    std::error_code ec;
    std::filesystem::create_directories(file.parent_path(), ec);
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    if (!out) return Status::failure("TELEMETRY_OPEN", file.string());
    out << toJson().dump(2) << "\n";
    return okStatus();
  }

 private:
  struct Timing { std::uint64_t samples = 0; double total_ms = 0.0, worst_ms = 0.0; };
  bool enabled_ = false;
  std::map<std::string, std::uint64_t> counters_;
  std::map<std::string, Timing> timings_;
};

// ---------------------------------------------------------------- what this installation can actually do

struct Environment {
  bool language_model = false;
  std::size_t planning_providers = 0;
  bool renderer = false;
  bool writable_storage = true;
};

struct Capability { std::string name; bool available = false; std::string detail; };

// Says plainly what works and what does not, so a person is never left guessing why something is missing. An
// installation with nothing but storage can still open, look at, inspect and edit a world: that is the minimum mode.
inline std::vector<Capability> capabilities(const Environment& env) {
  std::vector<Capability> out;
  out.push_back({"open and save a world", env.writable_storage,
                 env.writable_storage ? "Storage is available." : "There is nowhere to write."});
  out.push_back({"look at and inspect a world", true, "This always works."});
  out.push_back({"change a world", true, "Structured changes always work."});
  out.push_back({"move through time", true, "Motion is computed, so this always works."});
  out.push_back({"make something new from a description", env.planning_providers > 0,
                 env.planning_providers > 0 ? "There are " + std::to_string(env.planning_providers) + " ways to build things."
                                            : "Nothing here knows how to build things yet."});
  out.push_back({"understand ordinary words", env.language_model,
                 env.language_model ? "A language model is configured." : "No language model is configured."});
  out.push_back({"show it in three dimensions", env.renderer,
                 env.renderer ? "The renderer is available." : "The renderer is not available; everything else still works."});
  return out;
}

inline bool canStillWork(const Environment& env) { return env.writable_storage; }

inline std::vector<std::string> capabilityLines(const Environment& env) {
  std::vector<std::string> out;
  for (const auto& c : capabilities(env)) out.push_back(std::string(c.available ? "yes: " : "no: ") + c.name + " - " + c.detail);
  return out;
}

}  // namespace nexa::runtime
