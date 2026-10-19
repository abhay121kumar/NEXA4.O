// nexa::application — the answer cache: what the model already said, remembered exactly (N10, speed; plan
// docs/roadmap/N10-ENGINEERING-PLAN-2026-10-19.md, step 2).
//
// A decorator on the model interface. Every call is keyed by everything that can change the answer: the model's
// identity (weights file and size), the protocol the contracts are written in, the knowledge source whose candidates
// went into the prompt, the instruction, the user message, the schema and the temperature. The key is a 64-bit hash
// of that canonical text, and a hit is accepted only when the stored canonical text is the same character for
// character, so a hash collision can never return the wrong answer. One JSON file per answer. The token allowance is
// a ceiling, not a sampling setting: an answer that finished under a smaller ceiling is the same answer under a larger
// one, so it is stored beside the answer and a hit needs the stored ceiling to fit the one asked for - a tuned
// allowance does not throw a whole cache away (2026-10-19, after the live cold run).
//
// What is stored is what the model SAID when it finished a usable document - never what NEXA concluded from it. The
// caller's validation, repair and planning run on every replay exactly as on a fresh answer (programme rule: cache
// only with model/knowledge/provider identities; invalidate when any relevant version changes - a changed version is
// a different key, and the old files are simply never asked for again).
//
// The runtime starts on the first miss, not before: the composition root passes `on_miss`, which starts llama-server
// and returns false with a reason if it could not. A run whose every answer is remembered never loads the model.
//
// Why a decorator: the application's passes (nexa_application.hpp) are not touched; the CLI and the Studio wrap the
// same client in the same way, so a run of one replays the other. A hit is written into the run's transcript folder
// as `cached-NNN.json`, so a run's evidence shows what was remembered and what was asked.
//
// Pure file IO on the calling thread; one caller at a time, as the model interface already requires.
#pragma once

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <algorithm>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

#include "nexa/foundation/log_paths.hpp"
#include "nexa/foundation/logger.hpp"
#include "nexa/foundation/serialization.hpp"
#include "nexa/intent/model_provider.hpp"
#include "nexa/knowledge/contracts.hpp"

namespace nexa::application {

struct AnswerCacheConfig {
  std::filesystem::path dir;          // where the answers live; empty disables
  std::string model_identity;         // "<weights file>:<bytes>" from the composition root
  std::string knowledge_source;       // the source whose candidates were offered to the model ("none" when unaided)
  std::string protocol = nexa::knowledge::contracts::kModelProtocolVersion;
  double temperature = 0.2;           // the client's sampling temperature (llama_cpp_client.hpp sends 0.2)
  bool enabled = true;
  std::string transcript_dir;         // where a hit leaves its note; empty leaves none
  double replay_delay_s = 0.0;        // tests only: a hit takes this long, so a recorded run replays at a chosen pace
  std::uintmax_t max_bytes = 256ull * 1024 * 1024;   // the disk tier's cap; the least recently used answers go first (NEXA_ANSWER_CACHE_MAX_MB)
};

/** What the cache did and holds: the two tiers' hits, the misses, and the disk tier's size. */
struct AnswerCacheStats {
  int l1_hits = 0, l2_hits = 0, misses = 0, evicted = 0;
  std::size_t entries = 0; std::uintmax_t bytes = 0;
  std::string line() const {
    return std::to_string(l1_hits) + " from memory, " + std::to_string(l2_hits) + " from disk, " + std::to_string(misses) + " asked of the model; "
         + std::to_string(entries) + " answers on disk, " + std::to_string(bytes / 1024) + " KB" + (evicted ? ", " + std::to_string(evicted) + " evicted" : "");
  }
};

/** The cache folder: NEXA_ANSWER_CACHE_DIR, else <repo>/builds/cache/answers beside the logs (D:, never the user profile).
 *  NEXA_ANSWER_CACHE=off switches the cache off wherever it is. */
inline AnswerCacheConfig answerCacheConfig(const std::filesystem::path& hint, const std::string& model_identity, const std::string& knowledge_source,
                                           const std::string& transcript_dir = {}) {
  AnswerCacheConfig c;
  c.model_identity = model_identity; c.knowledge_source = knowledge_source; c.transcript_dir = transcript_dir;
  if (const char* d = std::getenv("NEXA_ANSWER_CACHE_DIR"); d && *d) c.dir = d;
  else c.dir = nexa::foundation::logRoot(hint).parent_path() / "builds" / "cache" / "answers";
  if (const char* s = std::getenv("NEXA_ANSWER_CACHE"); s && std::string(s) == "off") c.enabled = false;
  if (const char* m = std::getenv("NEXA_ANSWER_CACHE_MAX_MB"); m && *m) { const long mb = std::atol(m); if (mb > 0) c.max_bytes = static_cast<std::uintmax_t>(mb) * 1024 * 1024; }
  return c;
}

class CachedModel final : public nexa::intent::IStructuredTextModel {
 public:
  using OnMiss = std::function<bool(std::string& error)>;   // start what answers a miss; false with a reason when it cannot

  CachedModel(std::shared_ptr<nexa::intent::IStructuredTextModel> inner, AnswerCacheConfig config, OnMiss on_miss = {})
      : inner_(std::move(inner)), config_(std::move(config)), on_miss_(std::move(on_miss)) {}

  using nexa::intent::IStructuredTextModel::completeJson;
  nexa::intent::ModelResponse completeJson(const std::string& instruction, const std::string& user_prompt) override {
    return completeJson(instruction, user_prompt, nexa::foundation::Json::object());
  }

  nexa::intent::ModelResponse completeJson(const std::string& instruction, const std::string& user_prompt, const nexa::foundation::Json& schema) override {
    using nexa::foundation::Json;
    const std::string canonical = canonicalRequest(config_, instruction, user_prompt, schema);
    const std::uint64_t key = keyOf(canonical);
    if (config_.enabled) {
      // tier 1: this process's memory (what this run already asked or answered; no file is read)
      if (const auto it = l1_.find(key); it != l1_.end() && it->second.request == canonical && it->second.need <= max_tokens_) {
        ++hits_; ++stats_.l1_hits;
        last_seconds_ = 0.0; last_tokens_ = 0;
        if (config_.replay_delay_s > 0.0) std::this_thread::sleep_for(std::chrono::duration<double>(config_.replay_delay_s));
        NEXA_LOG_INFO("Answer from cache (memory) : " + hex(key) + " (" + std::to_string(it->second.text.size()) + " characters)");
        note(key, Json{{"text", it->second.text}, {"tokens", it->second.need}, {"stored_utc", "this process"}, {"seconds", 0.0}});   // every remembered answer is in the run's evidence
        return {true, it->second.text, {}, {}};
      }
      // tier 2: the disk. The stored answer fits when its own length fits the room asked for (its length when known,
      // else the room it had). A hit is touched, so the least recently used answers are the ones a full cache sheds.
      if (!config_.dir.empty()) {
        Json stored;
        if (read(config_.dir, key, stored) && stored.value("request", std::string()) == canonical
            && (stored.value("tokens", 0) > 0 ? stored.value("tokens", 0) : stored.value("max_tokens", 0)) <= max_tokens_) {
          ++hits_; ++stats_.l2_hits;
          last_seconds_ = 0.0; last_tokens_ = 0;   // nothing was generated now; the tokens were the model's once
          const std::string text = stored.value("text", std::string());
          l1_[key] = L1Entry{canonical, text, stored.value("tokens", 0) > 0 ? stored.value("tokens", 0) : stored.value("max_tokens", 0)};
          touch(config_.dir, key);
          if (config_.replay_delay_s > 0.0) std::this_thread::sleep_for(std::chrono::duration<double>(config_.replay_delay_s));
          NEXA_LOG_INFO("Answer from cache : " + hex(key) + " (" + std::to_string(text.size()) + " characters; the model said it on " + stored.value("stored_utc", std::string("?")) + ")");
          note(key, stored);
          return {true, text, {}, {}};
        }
      }
    }
    ++misses_; ++stats_.misses;
    if (on_miss_ && !ready_) {
      std::string err;
      if (!on_miss_(err)) { last_seconds_ = 0.0; last_tokens_ = 0; return {false, {}, "REQUEST_FAILED", err.empty() ? std::string("The model runtime could not be started.") : err}; }
      ready_ = true;
    }
    inner_->setMaxTokens(max_tokens_);
    const auto r = inner_->completeJson(instruction, user_prompt, schema);
    last_seconds_ = inner_->lastSeconds(); last_tokens_ = inner_->lastTokens();
    if (r.ok && config_.enabled) {
      l1_[key] = L1Entry{canonical, r.text, last_tokens_ > 0 ? last_tokens_ : max_tokens_};
      if (!config_.dir.empty()) { store(config_.dir, canonical, r.text, last_tokens_, last_seconds_, max_tokens_); stats_.evicted += evictOverCap(config_.dir, config_.max_bytes); }
    }
    return r;
  }

  void setMaxTokens(int n) override { max_tokens_ = n; inner_->setMaxTokens(n); }
  int maxTokens() const override { return max_tokens_; }
  double lastSeconds() const override { return last_seconds_; }
  int lastTokens() const override { return last_tokens_; }
  int hits() const { return hits_; }
  int misses() const { return misses_; }
  /** The two tiers' counts for this process, and the disk tier as it stands now (one directory scan). */
  AnswerCacheStats stats() const { AnswerCacheStats s = stats_; if (!config_.dir.empty()) diskSize(config_.dir, s.entries, s.bytes); return s; }
  static void diskSize(const std::filesystem::path& dir, std::size_t& entries, std::uintmax_t& bytes) {
    entries = 0; bytes = 0; std::error_code ec;
    if (!std::filesystem::exists(dir, ec)) return;
    for (const auto& e : std::filesystem::directory_iterator(dir, ec)) if (e.is_regular_file(ec) && e.path().extension() == ".json" && e.path().filename() != "fixture.json") { ++entries; bytes += e.file_size(ec); }
  }
  /** The disk tier's cap: the least recently used answers (by last use) go until the folder fits. Returns how many went. */
  static int evictOverCap(const std::filesystem::path& dir, std::uintmax_t max_bytes) {
    if (max_bytes == 0) return 0;
    std::error_code ec; std::uintmax_t bytes = 0;
    std::vector<std::pair<std::filesystem::file_time_type, std::filesystem::path>> files;
    for (const auto& e : std::filesystem::directory_iterator(dir, ec))
      if (e.is_regular_file(ec) && e.path().extension() == ".json" && e.path().filename() != "fixture.json") { bytes += e.file_size(ec); files.push_back({e.last_write_time(ec), e.path()}); }
    if (bytes <= max_bytes) return 0;
    std::sort(files.begin(), files.end());   // oldest use first
    int gone = 0;
    for (const auto& [t, p] : files) { if (bytes <= max_bytes) break; const auto sz = std::filesystem::file_size(p, ec); if (std::filesystem::remove(p, ec)) { bytes -= std::min(sz, bytes); ++gone; } }
    if (gone) NEXA_LOG_INFO("Answer cache over its cap : " + std::to_string(gone) + " least recently used answer(s) removed; " + std::to_string(bytes / 1024) + " KB stay");
    return gone;
  }
  static void touch(const std::filesystem::path& dir, std::uint64_t key) { std::error_code ec; std::filesystem::last_write_time(fileFor(dir, key), std::filesystem::file_time_type::clock::now(), ec); }
  bool runtimeStarted() const { return ready_; }
  const AnswerCacheConfig& config() const { return config_; }

  // ---- the key, shared with whatever writes answers into a cache (the fixture builder in the CLI)
  static std::string canonicalRequest(const AnswerCacheConfig& c, const std::string& instruction, const std::string& user_prompt,
                                      const nexa::foundation::Json& schema) {
    char temp[32]; std::snprintf(temp, sizeof temp, "%.3f", c.temperature);
    return "model=" + c.model_identity + "\nprotocol=" + c.protocol + "\nsource=" + c.knowledge_source
         + "\ntemperature=" + temp + "\nschema=" + (schema.is_object() && !schema.empty() ? schema.dump() : std::string("-"))
         + "\n--- instruction ---\n" + instruction + "\n--- user ---\n" + user_prompt;
  }
  static std::uint64_t keyOf(const std::string& canonical) { return nexa::foundation::fnv1a64(canonical); }
  static std::string hex(std::uint64_t key) { char b[24]; std::snprintf(b, sizeof b, "%016llx", static_cast<unsigned long long>(key)); return b; }
  static std::filesystem::path fileFor(const std::filesystem::path& dir, std::uint64_t key) { return dir / (hex(key) + ".json"); }

  /** Writes one answer. True when the file stands. Used on every miss and by the fixture builder. */
  static bool store(const std::filesystem::path& dir, const std::string& canonical, const std::string& text, int tokens, double seconds, int max_tokens) {
    using nexa::foundation::Json;
    std::error_code ec; std::filesystem::create_directories(dir, ec);
    const std::uint64_t key = keyOf(canonical);
    Json j{{"version", 2}, {"key", hex(key)}, {"request", canonical}, {"text", text}, {"tokens", tokens}, {"seconds", seconds}, {"max_tokens", max_tokens}, {"stored_utc", nowUtc()}};
    const std::filesystem::path path = fileFor(dir, key), temp = path.string() + ".partial";
    { std::ofstream o(temp, std::ios::binary | std::ios::trunc); if (!o) return false; o << j.dump(1); if (!o) return false; }
    std::filesystem::rename(temp, path, ec);
    if (ec) { std::filesystem::remove(path, ec); std::filesystem::rename(temp, path, ec); }
    return !ec;
  }
  /** Reads one answer file; false when absent or unreadable (a damaged file is a miss, and the next store replaces it). */
  static bool read(const std::filesystem::path& dir, std::uint64_t key, nexa::foundation::Json& out) {
    std::ifstream in(fileFor(dir, key), std::ios::binary);
    if (!in) return false;
    try { in >> out; } catch (const std::exception&) { return false; }
    return out.is_object() && out.value("version", 0) == 2 && out.contains("text") && out.at("text").is_string();
  }
  static std::string nowUtc() {
    const std::time_t t = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    char b[32]; std::strftime(b, sizeof b, "%Y-%m-%dT%H:%M:%SZ", &tm); return b;
  }

 private:
  void note(std::uint64_t key, const nexa::foundation::Json& stored) {
    if (config_.transcript_dir.empty()) return;
    std::error_code ec; std::filesystem::create_directories(config_.transcript_dir, ec);
    char n[8]; std::snprintf(n, sizeof n, "%03d", hits_);
    nexa::foundation::Json j{{"cached", true}, {"hit", hits_}, {"key", hex(key)}, {"stored_utc", stored.value("stored_utc", std::string())},
                             {"tokens_then", stored.value("tokens", 0)}, {"seconds_then", stored.value("seconds", 0.0)}, {"text", stored.value("text", std::string())}};
    std::ofstream o(std::filesystem::path(config_.transcript_dir) / (std::string("cached-") + n + ".json"), std::ios::binary | std::ios::trunc);
    if (o) o << j.dump(1);
  }

  struct L1Entry { std::string request, text; int need = 0; };
  std::unordered_map<std::uint64_t, L1Entry> l1_;
  AnswerCacheStats stats_;
  std::shared_ptr<nexa::intent::IStructuredTextModel> inner_;
  AnswerCacheConfig config_;
  OnMiss on_miss_;
  bool ready_ = false;
  int max_tokens_ = 3000;
  double last_seconds_ = 0.0;
  int last_tokens_ = 0;
  int hits_ = 0, misses_ = 0;
};

}  // namespace nexa::application
