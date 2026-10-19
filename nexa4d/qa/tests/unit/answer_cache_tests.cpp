// N10 step 2 (2026-10-19): the answer cache - what the model already said, remembered exactly.
//
// A counting model behind the cache: a second identical call is not forwarded; a different token allowance, model
// identity, knowledge source, schema or text is; a damaged file is a miss and is replaced; a file whose hash matches
// but whose text does not is rejected; the off switch forwards everything; a hit reports 0 s and the stored text; the
// runtime hook runs once, on the first miss only, and its failure is the answer's failure; a failed answer is never
// stored; the hit leaves its note in the transcript folder.
//
//   argv[1] result json      argv[2] a scratch folder
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

#include "../support/harness.hpp"
#include "nexa/application/answer_cache.hpp"

using nexa::application::AnswerCacheConfig;
using nexa::application::CachedModel;
using nexa::foundation::Json;

namespace {
struct CountingModel final : nexa::intent::IStructuredTextModel {
  int calls = 0, ceiling = 0; bool fail = false;
  nexa::intent::ModelResponse completeJson(const std::string& i, const std::string& p) override { return completeJson(i, p, Json::object()); }
  nexa::intent::ModelResponse completeJson(const std::string& i, const std::string& p, const Json&) override {
    ++calls;
    if (fail) return {false, {}, "REQUEST_FAILED", "the model is down"};
    return {true, "{\"answer\":\"" + i.substr(0, 4) + "/" + p.substr(0, 4) + "/" + std::to_string(calls) + "\"}", {}, {}};
  }
  void setMaxTokens(int n) override { ceiling = n; }
  int maxTokens() const override { return ceiling; }
  double lastSeconds() const override { return 1.5; }
  int lastTokens() const override { return 42; }
};
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "answer-cache-results.json";
  namespace fs = std::filesystem;
  const fs::path scratch = fs::path(argc > 2 ? argv[2] : ".") / "answer-cache";
  std::error_code ec; fs::remove_all(scratch, ec); fs::create_directories(scratch, ec);
  const Json schema = Json{{"type", "object"}, {"properties", {{"answer", {{"type", "string"}}}}}};

  auto config = [&](const char* sub) { AnswerCacheConfig c; c.dir = scratch / sub; c.model_identity = "m.gguf:100"; c.knowledge_source = "test-source"; c.transcript_dir = (scratch / sub / "transcripts").string(); return c; };

  // ---- C1: a second identical call is remembered; the model is asked once; the hit reports 0 s and the same text
  { auto m = std::make_shared<CountingModel>(); int starts = 0;
    CachedModel c(m, config("c1"), [&](std::string&) { ++starts; return true; });
    c.setMaxTokens(120);
    const auto a = c.completeJson("instruction one", "user one", schema);
    const auto b = c.completeJson("instruction one", "user one", schema);
    h.check("C1_the_first_call_goes_to_the_model_the_second_is_remembered", a.ok && b.ok && m->calls == 1 && a.text == b.text && c.hits() == 1 && c.misses() == 1, a.text + " | calls " + std::to_string(m->calls));
    h.check("C1_a_hit_reports_no_time_and_no_tokens_and_the_runtime_hook_ran_once", c.lastSeconds() == 0.0 && c.lastTokens() == 0 && starts == 1 && c.runtimeStarted());
    h.check("C1_the_hit_left_its_note_in_the_transcript_folder", fs::exists(scratch / "c1" / "transcripts" / "cached-001.json"));
    // the file is what the design says: version, key, the canonical request, the text, the tokens then
    Json stored; const bool read = CachedModel::read(scratch / "c1", CachedModel::keyOf(CachedModel::canonicalRequest(c.config(), "instruction one", "user one", schema)), stored);
    h.check("C1_the_stored_file_carries_the_request_the_answer_and_the_allowance", read && stored.value("tokens", 0) == 42 && stored.value("text", std::string()) == a.text && stored.value("max_tokens", 0) == 120);
  }
  // ---- C2: everything that can change the answer is in the key
  { auto m = std::make_shared<CountingModel>(); CachedModel c(m, config("c2"));
    c.setMaxTokens(120); c.completeJson("instruction", "user", schema);
    c.setMaxTokens(240); c.completeJson("instruction", "user", schema);          // a larger room: the answer that fitted 120 fits 240 - remembered
    c.setMaxTokens(30); c.completeJson("instruction", "user", schema);           // a room smaller than the answer's 42 tokens: asked again, stored with 30
    c.setMaxTokens(120); c.completeJson("instruction", "user other", schema);
    c.completeJson("instruction other", "user", schema);
    c.completeJson("instruction", "user", Json{{"type", "object"}});
    c.completeJson("instruction", "user", schema);   // the first again: remembered (42 tokens fit 120)
    h.check("C2_text_and_schema_are_part_of_the_key_and_the_allowance_must_fit", m->calls == 5 && c.hits() == 2 && c.misses() == 5, "calls " + std::to_string(m->calls) + " hits " + std::to_string(c.hits()));
    auto other = config("c2"); other.model_identity = "other.gguf:200";
    CachedModel c2(m, other); c2.setMaxTokens(120); c2.completeJson("instruction", "user", schema);
    auto src = config("c2"); src.knowledge_source = "another-source";
    CachedModel c3(m, src); c3.setMaxTokens(120); c3.completeJson("instruction", "user", schema);
    auto proto = config("c2"); proto.protocol = "v0";
    CachedModel c4(m, proto); c4.setMaxTokens(120); c4.completeJson("instruction", "user", schema);
    h.check("C2_a_different_model_source_or_protocol_is_a_different_key", m->calls == 8 && c2.misses() == 1 && c3.misses() == 1 && c4.misses() == 1);
  }
  // ---- C3: a damaged file is a miss and is replaced; a same-hash file with other text is rejected
  { auto m = std::make_shared<CountingModel>(); CachedModel c(m, config("c3")); c.setMaxTokens(100);
    const std::string canonical = CachedModel::canonicalRequest(c.config(), "i", "u", schema);
    const fs::path file = CachedModel::fileFor(scratch / "c3", CachedModel::keyOf(canonical));
    fs::create_directories(file.parent_path(), ec);
    { std::ofstream o(file, std::ios::binary); o << "{ not json"; }
    const auto a = c.completeJson("i", "u", schema);
    Json after; const bool readable = CachedModel::read(scratch / "c3", CachedModel::keyOf(canonical), after);
    h.check("C3_a_damaged_file_is_a_miss_and_the_fresh_answer_replaces_it", a.ok && m->calls == 1 && readable && after.value("text", std::string()) == a.text);
    // the same file name, another request's text (a hash collision, made by hand): a new process reads the disk,
    // rejects it, asks again and overwrites it (this process would answer from its memory tier and never read the file)
    { Json forged = after; forged["request"] = "something else"; forged["text"] = "{\"answer\":\"forged\"}"; std::ofstream o(file, std::ios::binary); o << forged.dump(); }
    CachedModel fresh(m, config("c3")); fresh.setMaxTokens(100);
    const auto b = fresh.completeJson("i", "u", schema);
    h.check("C3_a_same_name_file_with_another_request_is_rejected_never_returned", b.ok && b.text != "{\"answer\":\"forged\"}" && m->calls == 2 && fresh.stats().misses == 1);
  }
  // ---- C4: off switch; a failed answer is not stored; a runtime that cannot start fails the call with its reason
  { auto m = std::make_shared<CountingModel>(); auto off = config("c4"); off.enabled = false; CachedModel c(m, off); c.setMaxTokens(100);
    c.completeJson("i", "u", schema); c.completeJson("i", "u", schema);
    h.check("C4_switched_off_every_call_goes_to_the_model_and_nothing_is_written", m->calls == 2 && !fs::exists(scratch / "c4") );
    auto m2 = std::make_shared<CountingModel>(); m2->fail = true; CachedModel c2(m2, config("c4b")); c2.setMaxTokens(100);
    const auto f = c2.completeJson("i", "u", schema);
    m2->fail = false; const auto g = c2.completeJson("i", "u", schema);
    h.check("C4_a_failed_answer_is_not_stored_so_the_next_call_asks_again", !f.ok && g.ok && m2->calls == 2 && c2.hits() == 0);
    auto m3 = std::make_shared<CountingModel>(); int tries = 0;
    CachedModel c3(m3, config("c4c"), [&](std::string& e) { ++tries; e = "no runtime here"; return false; }); c3.setMaxTokens(100);
    const auto r = c3.completeJson("i", "u", schema);
    h.check("C4_a_runtime_that_cannot_start_fails_the_call_with_its_reason_and_the_model_is_not_asked", !r.ok && r.detail == "no runtime here" && m3->calls == 0 && tries == 1 && !c3.runtimeStarted());
  }
  // ---- C5b: a replay delay (tests only) paces a hit without touching what it returns
  { auto m = std::make_shared<CountingModel>(); auto paced = config("c5b"); paced.replay_delay_s = 0.2; CachedModel c(m, paced); c.setMaxTokens(100);
    const auto a = c.completeJson("i", "u", schema);
    const auto t0 = std::chrono::steady_clock::now(); const auto b = c.completeJson("i", "u", schema);
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    h.check("C5b_a_paced_hit_waits_the_delay_and_returns_the_same_text", a.ok && b.ok && a.text == b.text && secs >= 0.19 && m->calls == 1, std::to_string(secs));
  }
  // ---- C6: two tiers - the second identical call in one process comes from memory, a new process reads the disk
  { auto m = std::make_shared<CountingModel>(); CachedModel c(m, config("c6")); c.setMaxTokens(100);
    c.completeJson("i", "u", schema); c.completeJson("i", "u", schema);
    const auto s1 = c.stats();
    CachedModel again(m, config("c6")); again.setMaxTokens(100); again.completeJson("i", "u", schema); again.completeJson("i", "u", schema);
    const auto s2 = again.stats();
    h.check("C6_the_second_call_in_a_process_is_served_from_memory_a_new_process_from_disk_then_memory",
            s1.l1_hits == 1 && s1.l2_hits == 0 && s1.misses == 1 && s2.l2_hits == 1 && s2.l1_hits == 1 && s2.misses == 0 && m->calls == 1 && s2.entries == 1 && s2.bytes > 0,
            "first " + s1.line() + " | second " + s2.line());
  }
  // ---- C7: the disk tier's cap sheds the least recently used answers and keeps the rest
  { auto m = std::make_shared<CountingModel>(); auto capped = config("c7"); capped.max_bytes = 1; CachedModel c(m, capped); c.setMaxTokens(100);
    c.completeJson("a", "u", schema); c.completeJson("b", "u", schema); c.completeJson("c", "u", schema);
    const auto s = c.stats();
    h.check("C7_a_cap_of_one_byte_keeps_no_answer_on_disk_and_counts_the_evictions", s.entries == 0 && s.evicted >= 3, s.line());
    auto roomy = config("c7b"); roomy.max_bytes = 100ull * 1024 * 1024; CachedModel r(m, roomy); r.setMaxTokens(100);
    r.completeJson("a", "u", schema); r.completeJson("b", "u", schema);
    const auto s2 = r.stats();
    h.check("C7_under_the_cap_every_answer_stays", s2.entries == 2 && s2.evicted == 0, s2.line());
  }
  // ---- C5: the folder and the switch from the environment
  { const auto c = nexa::application::answerCacheConfig(scratch, "m.gguf:1", "none");
    h.check("C5_the_default_folder_is_builds_cache_answers_beside_the_logs", c.dir.filename() == "answers" && c.dir.parent_path().filename() == "cache" && c.dir.parent_path().parent_path().filename() == "builds" && c.enabled);
  }
  return h.finish(result);
}
