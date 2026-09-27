// nexa::knowledge — the retrieval boundary: where a physical fact may come from besides the model.
//
// A local model recalls what it recalls. A 3B is fast and lists a door's edges as parts; a 7B knows more and takes 70 s
// to say it, and still never says that the connecting rod joins the piston. The owner's direction is to stop asking a
// model to recall everything unaided: retrieve candidate components, functions, relations and motions for the thing
// asked about from open, licensed, local knowledge, let the model select and connect them, validate every claim as
// before, and keep the provenance of each - user-stated, retrieved, model-inferred, derived, unknown.
//
// This header is the boundary only. IKnowledgeSource answers "what is known about a thing whose head noun is X"; the
// application shows those candidates to the model as candidates, never as answers, and stamps whatever the model
// keeps as RetrievedReference with the source's name and licence. A FileKnowledgeSource reads one JSON document of
// claims. NEXA ships no claims of its own: a source is a licensed corpus the owner chooses, and until one exists the
// NullKnowledgeSource makes the application behave exactly as before. Nothing here is a template for a particular
// thing, and nothing here is consulted by the evaluator.
#pragma once

#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "nexa/foundation/serialization.hpp"
#include "nexa/knowledge/claims.hpp"

namespace nexa::knowledge {

/** One retrieved statement about a kind of thing, with where it came from. */
struct KnowledgeClaim {
  enum class Kind { Component, Relation, Motion, Function };
  Kind kind = Kind::Component;
  std::string head;         // the kind of thing the claim is about, singular head noun: "engine"
  std::string a;            // Component/Motion/Function: the part; Relation: the first part
  std::string relation;     // Relation: attached_to, slides_in, ...; Motion: rotate, translate, open_close, ...; Function: what it does
  std::string b;            // Relation: the second part
  std::string source;       // corpus name
  std::string licence;      // its licence, as the corpus states it
  std::string claim_id;     // N4: the normalised claim this candidate came from; stamped onto whatever the model keeps
  std::string claim_class;  // N7A.2R: what kind of statement it is (candidate_component, taxonomy, provider_default, ...)
};

inline const char* name(KnowledgeClaim::Kind k) {
  switch (k) { case KnowledgeClaim::Kind::Component: return "component"; case KnowledgeClaim::Kind::Relation: return "relation";
               case KnowledgeClaim::Kind::Motion: return "motion"; default: return "function"; }
}

class IKnowledgeSource {
 public:
  virtual ~IKnowledgeSource() = default;
  virtual std::string name() const = 0;
  /** Everything known about a thing whose head noun is `head` ("engine"); `phrase` is the fuller request ("single-cylinder four-stroke engine"). */
  virtual std::vector<KnowledgeClaim> lookup(const std::string& head, const std::string& phrase) const = 0;
  // ---- N4: what the source is, whether it is there, and what the last lookup can let the validator expect
  /** A store was named (a path, a file). False for the null source. */
  virtual bool configured() const { return false; }
  /** The named store is present and holds claims. A configured-but-missing store is not available: that is an honest coverage failure. */
  virtual bool available() const { return true; }
  virtual SourceCapabilities capabilities() const { return {}; }
  /** Part expectations the last lookup earned (from sources fit for part-whole knowledge). */
  virtual std::vector<std::string> externalComponents() const { return {}; }
  /** Structural relation expectations {part, type, part} the last lookup earned (only from sources fit for structural knowledge). */
  virtual std::vector<std::array<std::string, 3>> externalRelations() const { return {}; }
  /** Contradictions the last lookup found, in ordinary words; each becomes an uncertainty on the understanding. */
  virtual std::vector<std::string> conflictNotes() const { return {}; }
  /** Why nothing external could be checked, when nothing could. */
  virtual std::string uncheckedReason() const { return "no knowledge store is configured"; }
  /** The evidence bundle of the last lookup, for the record. */
  virtual Json evidence() const { return Json{{"store", name()}, {"store_available", false}, {"unchecked_reason", uncheckedReason()}}; }
};

/** No source. The application behaves exactly as it did before retrieval existed. */
class NullKnowledgeSource final : public IKnowledgeSource {
 public:
  std::string name() const override { return "none"; }
  std::vector<KnowledgeClaim> lookup(const std::string&, const std::string&) const override { return {}; }
};

/**
 * One JSON document of claims:
 *   {"source": "…", "licence": "…", "entries": [{"head": "door", "aliases": ["doors"],
 *      "components": ["leaf", "frame", "hinge"],
 *      "relations": [{"a": "hinge", "relation": "attached_to", "b": "frame"}],
 *      "motions": [{"part": "leaf", "kind": "rotate"}],
 *      "functions": [{"part": "hinge", "does": "lets the leaf swing"}]}]}
 * Matching is by head noun, plural-tolerant. A file that does not load is an empty source with a reason.
 */
class FileKnowledgeSource final : public IKnowledgeSource {
 public:
  explicit FileKnowledgeSource(const std::string& path) : path_(path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) { problem_ = "no knowledge file at " + path; return; }
    try { doc_ = nexa::foundation::Json::parse(in); } catch (const std::exception& e) { problem_ = std::string("knowledge file unreadable: ") + e.what(); return; }
    if (!doc_.is_object() || !doc_.contains("entries") || !doc_.at("entries").is_array()) { problem_ = "knowledge file has no entries"; doc_ = nexa::foundation::Json(); return; }
    source_ = doc_.value("source", path); licence_ = doc_.value("licence", "unstated");
  }
  std::string name() const override { return source_.empty() ? "none" : source_; }
  const std::string& licence() const { return licence_; }
  const std::string& problem() const { return problem_; }
  bool loaded() const { return problem_.empty(); }
  bool configured() const override { return true; }
  bool available() const override { return loaded(); }
  /** The one-document format carries components, relations, motions and functions, so it is declared fit for all four kinds. */
  SourceCapabilities capabilities() const override { return {SourceCapability::PartWhole, SourceCapability::Structural, SourceCapability::Functional, SourceCapability::Behavioural}; }
  std::vector<std::string> externalComponents() const override { return lastComponents_; }
  std::string uncheckedReason() const override { return loaded() ? (lastComponents_.empty() ? "the file knows nothing about this thing" : "") : "the configured knowledge file could not be read: " + problem_; }
  Json evidence() const override { return Json{{"store", name()}, {"store_available", loaded()}, {"store_problems", loaded() ? Json::array() : Json::array({problem_})}, {"external_components", lastComponents_}, {"unchecked_reason", uncheckedReason()}}; }
  std::size_t entries() const { return loaded() ? doc_.at("entries").size() : 0; }

  std::vector<KnowledgeClaim> lookup(const std::string& head, const std::string& /*phrase*/) const override {
    std::vector<KnowledgeClaim> out; lastComponents_.clear();
    if (!loaded()) return out;
    const std::string h = lower(head);
    for (const auto& e : doc_.at("entries")) {
      if (!matches(e, h)) continue;
      auto claim = [&](KnowledgeClaim::Kind k) { KnowledgeClaim c; c.kind = k; c.head = e.value("head", h); c.source = source_; c.licence = licence_; return c; };
      if (e.contains("components")) for (const auto& c : e.at("components")) if (c.is_string()) { auto k = claim(KnowledgeClaim::Kind::Component); k.a = c.get<std::string>(); k.claim_id = source_ + "/" + h + "/has-part/" + k.a; out.push_back(k); lastComponents_.push_back(k.a); }
      if (e.contains("relations")) for (const auto& r : e.at("relations")) { auto k = claim(KnowledgeClaim::Kind::Relation); k.a = r.value("a", ""); k.relation = r.value("relation", ""); k.b = r.value("b", ""); if (!k.a.empty() && !k.b.empty()) out.push_back(k); }
      if (e.contains("motions")) for (const auto& m : e.at("motions")) { auto k = claim(KnowledgeClaim::Kind::Motion); k.a = m.value("part", ""); k.relation = m.value("kind", ""); if (!k.a.empty()) out.push_back(k); }
      if (e.contains("functions")) for (const auto& f : e.at("functions")) { auto k = claim(KnowledgeClaim::Kind::Function); k.a = f.value("part", ""); k.relation = f.value("does", ""); if (!k.a.empty()) out.push_back(k); }
    }
    return out;
  }

 private:
  static std::string lower(std::string s) { for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }
  static bool sameWord(const std::string& a, const std::string& b) { return a == b || a + "s" == b || a == b + "s" || a + "es" == b || a == b + "es"; }
  static bool matches(const nexa::foundation::Json& entry, const std::string& head) {
    if (sameWord(lower(entry.value("head", "")), head)) return true;
    if (entry.contains("aliases")) for (const auto& al : entry.at("aliases")) if (al.is_string() && sameWord(lower(al.get<std::string>()), head)) return true;
    return false;
  }
  std::string path_, source_, licence_, problem_;
  nexa::foundation::Json doc_;
  mutable std::vector<std::string> lastComponents_;
};

/**
 * Candidates as the model is shown them: grouped by kind, named as candidates, with the source named once. The
 * model may use, refine or ignore them; nothing here is presented as the answer. Empty when there is nothing.
 */
/**
 * The candidates as the model is shown them.
 *
 * Deduplicated, because one thing can be claimed by several statements and the model should not be shown it several
 * times. The first diagnostic run of 2026-09-13 sent the 7B sixty-seven lines in which `window`, `door` and `roof`
 * each appeared three times and `wall` twice: repetition it has to read, pay for and see through. A thing is listed
 * once, in the order the source's strongest claim for it came in.
 */
inline std::string candidatesText(const std::vector<KnowledgeClaim>& claims, KnowledgeClaim::Kind kind) {
  std::vector<std::string> lines; std::set<std::string> seen; std::string source;
  auto add = [&](std::string line) {
    std::string key; for (unsigned char c : line) if (std::isalnum(c)) key += static_cast<char>(std::tolower(c));
    if (key.empty() || !seen.insert(key).second) return;
    lines.push_back(std::move(line));
  };
  for (const auto& c : claims) {
    if (c.kind != kind) continue;
    source = c.source;
    switch (kind) {
      case KnowledgeClaim::Kind::Component: add(c.a); break;
      case KnowledgeClaim::Kind::Relation: add(c.a + " " + c.relation + " " + c.b); break;
      case KnowledgeClaim::Kind::Motion: add(c.a + ": " + c.relation); break;
      case KnowledgeClaim::Kind::Function: add(c.a + ": " + c.relation); break;
    }
  }
  if (lines.empty()) return {};
  std::string s = std::string("Candidates from ") + source + " (use, correct or ignore them; they are not the answer):\n";
  for (const auto& l : lines) s += "  - " + l + "\n";
  return s;
}

}  // namespace nexa::knowledge
