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
#include <cctype>
#include <fstream>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "nexa/foundation/serialization.hpp"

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
  std::size_t entries() const { return loaded() ? doc_.at("entries").size() : 0; }

  std::vector<KnowledgeClaim> lookup(const std::string& head, const std::string& /*phrase*/) const override {
    std::vector<KnowledgeClaim> out;
    if (!loaded()) return out;
    const std::string h = lower(head);
    for (const auto& e : doc_.at("entries")) {
      if (!matches(e, h)) continue;
      auto claim = [&](KnowledgeClaim::Kind k) { KnowledgeClaim c; c.kind = k; c.head = e.value("head", h); c.source = source_; c.licence = licence_; return c; };
      if (e.contains("components")) for (const auto& c : e.at("components")) if (c.is_string()) { auto k = claim(KnowledgeClaim::Kind::Component); k.a = c.get<std::string>(); out.push_back(k); }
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
};

/**
 * Candidates as the model is shown them: grouped by kind, named as candidates, with the source named once. The
 * model may use, refine or ignore them; nothing here is presented as the answer. Empty when there is nothing.
 */
inline std::string candidatesText(const std::vector<KnowledgeClaim>& claims, KnowledgeClaim::Kind kind) {
  std::vector<std::string> lines; std::string source;
  for (const auto& c : claims) {
    if (c.kind != kind) continue;
    source = c.source;
    switch (kind) {
      case KnowledgeClaim::Kind::Component: lines.push_back(c.a); break;
      case KnowledgeClaim::Kind::Relation: lines.push_back(c.a + " " + c.relation + " " + c.b); break;
      case KnowledgeClaim::Kind::Motion: lines.push_back(c.a + ": " + c.relation); break;
      case KnowledgeClaim::Kind::Function: lines.push_back(c.a + ": " + c.relation); break;
    }
  }
  if (lines.empty()) return {};
  std::string s = std::string("Candidates from ") + source + " (use, correct or ignore them; they are not the answer):\n";
  for (const auto& l : lines) s += "  - " + l + "\n";
  return s;
}

}  // namespace nexa::knowledge
