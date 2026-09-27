// nexa::knowledge — the grounded knowledge subsystem (checkpoint N4), from the store to the evidence bundle:
//
//   LocalClaimStore      versioned packs of normalised claims read from disk (local and free; no network here)
//   Retriever            the claims about a thing whose head noun is X, plural- and alias-tolerant
//   ApplicabilityFilter  drops claims whose conditions the request does not meet ("storeys >= 2") and marks why
//   ConflictDetector     the same statement affirmed by one source and denied by another, or two values for one
//                        measure, becomes an UNCERTAINTY - never a silent pick
//   EvidenceBundle       what survived, what was dropped, what conflicts, which sources, fit for what
//
// The bundle is what the application hands to the model as CANDIDATES and to the validator as EXPECTATIONS. Two rules
// hold: a claim is a candidate, never an answer (the model may use, correct or ignore it, and what it keeps is stamped
// retrieved_reference with the claim id); and a source may only raise the gates it declared itself fit for - a
// parts-only source contributes part expectations and no structural relation, so it can never make a load path or a
// hosted opening "covered".
//
// Runtime knowledge (a pack a composition root loads from NEXA_KNOWLEDGE_PACK) and frozen evaluation truth
// (tests/reference_truth) are physically separate; a pack whose claims cite tests/ is rejected as circular.
#pragma once

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "nexa/knowledge/claims.hpp"
#include "nexa/knowledge/candidate_qualification.hpp"
#include "nexa/knowledge/knowledge_source.hpp"

namespace nexa::knowledge {

// ---------------------------------------------------------------- the pack on disk
struct KnowledgePack {
  static constexpr const char* kSchema = "nexa.knowledge-pack.v1";
  std::string pack_id, version, built_utc, path;
  std::vector<std::string> built_from;
  std::vector<SourceDescriptor> sources;
  std::map<std::string, std::vector<std::string>> subject_aliases;   // subject -> aliases the pack's builder declared, with the source in `alias_sources`
  std::map<std::string, std::string> alias_sources;
  std::vector<NormalizedClaim> claims;
  std::vector<std::string> problems;     // why claims were refused; a pack with problems still loads what was valid

  const SourceDescriptor* source(const std::string& n) const { for (const auto& s : sources) if (s.name == n) return &s; return nullptr; }

  Json toJson() const {
    Json j{{"schema", kSchema}, {"pack_id", pack_id}, {"version", version}, {"built_utc", built_utc}, {"built_from", built_from}, {"sources", Json::array()}, {"subjects", Json::array()}, {"claims", Json::array()}};
    for (const auto& s : sources) j["sources"].push_back(s.toJson());
    for (const auto& [subject, aliases] : subject_aliases) j["subjects"].push_back({{"subject", subject}, {"aliases", aliases}, {"source", alias_sources.count(subject) ? alias_sources.at(subject) : ""}});
    for (const auto& c : claims) j["claims"].push_back(c.toJson());
    return j;
  }

  /** Loads and VALIDATES: a claim without its full contract, or citing evaluation truth, is refused and named. */
  static KnowledgePack fromJson(const Json& j, const std::string& path = {}) {
    KnowledgePack p; p.path = path;
    if (!j.is_object() || j.value("schema", "") != kSchema) { p.problems.push_back("not a " + std::string(kSchema) + " document"); return p; }
    p.pack_id = j.value("pack_id", ""); p.version = j.value("version", ""); p.built_utc = j.value("built_utc", "");
    if (j.contains("built_from") && j.at("built_from").is_array()) for (const auto& s : j.at("built_from")) if (s.is_string()) p.built_from.push_back(s.get<std::string>());
    if (j.contains("sources") && j.at("sources").is_array()) for (const auto& s : j.at("sources")) { auto d = SourceDescriptor::fromJson(s); if (!d.complete()) p.problems.push_back("source '" + d.name + "' lacks licence, version, hash or retrieved date; refused"); else p.sources.push_back(d); }
    if (j.contains("subjects") && j.at("subjects").is_array()) for (const auto& s : j.at("subjects")) {
      const std::string subject = s.value("subject", ""); if (subject.empty()) continue;
      if (s.contains("aliases") && s.at("aliases").is_array()) for (const auto& a : s.at("aliases")) if (a.is_string()) p.subject_aliases[subject].push_back(a.get<std::string>());
      p.alias_sources[subject] = s.value("source", "");
    }
    std::set<std::string> ids;
    if (j.contains("claims") && j.at("claims").is_array()) for (const auto& cj : j.at("claims")) {
      NormalizedClaim c = NormalizedClaim::fromJson(cj);
      const auto missing = c.missing();
      if (!missing.empty()) { std::string m; for (const auto& x : missing) { if (!m.empty()) m += ", "; m += x; } p.problems.push_back("claim '" + (c.claim_id.empty() ? c.subject + "/" + c.predicate + "/" + c.object : c.claim_id) + "' lacks " + m + "; refused"); continue; }
      if (!p.source(c.source)) { p.problems.push_back("claim '" + c.claim_id + "' names a source the pack does not declare: " + c.source + "; refused"); continue; }
      if (c.source_url.find("reference_truth") != std::string::npos || c.source_url.find("tests/") != std::string::npos || c.source_version.find("reference_truth") != std::string::npos) { p.problems.push_back("claim '" + c.claim_id + "' cites evaluation truth; circular; refused"); continue; }
      if (!ids.insert(c.claim_id).second) { p.problems.push_back("claim id repeated: " + c.claim_id + "; second refused"); continue; }
      if (c.source_capabilities.empty()) c.source_capabilities = p.source(c.source)->capabilities;
      p.claims.push_back(c);
    }
    return p;
  }
  static KnowledgePack fromFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) { KnowledgePack p; p.path = path; p.problems.push_back("no pack at " + path); return p; }
    try { return fromJson(Json::parse(in), path); } catch (const std::exception& e) { KnowledgePack p; p.path = path; p.problems.push_back(std::string("pack unreadable: ") + e.what()); return p; }
  }
};

// ---------------------------------------------------------------- the store
class LocalClaimStore {
 public:
  /** A pack file, or a directory of pack files (every *.json with the pack schema). */
  explicit LocalClaimStore(const std::string& pathOrDir = {}) {
    if (pathOrDir.empty()) { problems_.push_back("no knowledge pack configured"); return; }
    configured_ = pathOrDir;
    std::error_code ec;
    if (std::filesystem::is_directory(pathOrDir, ec)) {
      std::vector<std::string> files;
      for (const auto& e : std::filesystem::directory_iterator(pathOrDir, ec)) if (e.is_regular_file() && e.path().extension() == ".json") files.push_back(e.path().string());
      std::sort(files.begin(), files.end());
      for (const auto& f : files) add(KnowledgePack::fromFile(f));
      if (files.empty()) problems_.push_back("no pack files in " + pathOrDir);
    } else add(KnowledgePack::fromFile(pathOrDir));
  }
  void add(KnowledgePack p) { for (const auto& pr : p.problems) problems_.push_back((p.path.empty() ? p.pack_id : p.path) + ": " + pr); if (!p.pack_id.empty() || !p.claims.empty()) packs_.push_back(std::move(p)); }
  /** Available: at least one pack loaded with at least one valid claim. A configured store that is missing is NOT available. */
  bool available() const { for (const auto& p : packs_) if (!p.claims.empty()) return true; return false; }
  const std::string& configured() const { return configured_; }
  const std::vector<std::string>& problems() const { return problems_; }
  const std::vector<KnowledgePack>& packs() const { return packs_; }
  std::size_t claimCount() const { std::size_t n = 0; for (const auto& p : packs_) n += p.claims.size(); return n; }
  std::vector<SourceDescriptor> sources() const { std::vector<SourceDescriptor> out; for (const auto& p : packs_) for (const auto& s : p.sources) out.push_back(s); return out; }
  std::string describe() const {
    std::string s; for (const auto& p : packs_) { if (!s.empty()) s += "+"; s += p.pack_id + "@" + p.version; }
    return s.empty() ? "none" : s;
  }

 private:
  std::string configured_;
  std::vector<KnowledgePack> packs_;
  std::vector<std::string> problems_;
  friend class Retriever;
};

// ---------------------------------------------------------------- retrieval
namespace store_detail {
inline std::string lower(std::string s) { for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }
inline bool sameWord(const std::string& a, const std::string& b) { return a == b || a + "s" == b || a == b + "s" || a + "es" == b || a == b + "es"; }
}  // namespace store_detail

class Retriever {
 public:
  explicit Retriever(const LocalClaimStore& store) : store_(store) {}
  /** Every claim whose subject (or a declared alias of it) answers to `head`. Deterministic order: pack order, then claim order. */
  std::vector<NormalizedClaim> about(const std::string& head) const {
    std::vector<NormalizedClaim> out; const std::string h = store_detail::lower(head);
    for (const auto& p : store_.packs()) for (const auto& c : p.claims) {
      bool hit = store_detail::sameWord(store_detail::lower(c.subject), h);
      if (!hit) { auto it = p.subject_aliases.find(c.subject); if (it != p.subject_aliases.end()) for (const auto& a : it->second) if (store_detail::sameWord(store_detail::lower(a), h)) hit = true; }
      if (hit) out.push_back(c);
    }
    return out;
  }
 private:
  const LocalClaimStore& store_;
};

// ---------------------------------------------------------------- applicability
/** What is known about the request when the claims are filtered: words the sentence used, numbers it stated. */
struct RequestContext {
  std::string head, phrase;
  std::set<std::string> words;                 // lower-case words of the request
  std::map<std::string, double> numbers;       // "storeys" -> 2, "seats" -> 4
};

class ApplicabilityFilter {
 public:
  struct Dropped { NormalizedClaim claim; std::string why; };
  struct Result { std::vector<NormalizedClaim> kept; std::vector<Dropped> dropped; };
  /**
   * A condition is one of: "word:<w>" (the request used that word), "<key> >= N", "<key> <= N", "<key> == N" (a number the
   * request stated; an unstated number leaves the claim APPLICABLE - absence of information never drops knowledge),
   * "not-word:<w>". Unknown condition forms drop the claim and say so: a claim NEXA cannot judge must not pass as applicable.
   */
  Result apply(const std::vector<NormalizedClaim>& claims, const RequestContext& ctx) const {
    Result r;
    for (const auto& c : claims) {
      std::string why;
      for (const auto& cond : c.applicability) if (!holds(cond, ctx, why)) break;
      if (why.empty()) r.kept.push_back(c); else r.dropped.push_back({c, why});
    }
    return r;
  }
 private:
  static bool holds(const std::string& cond, const RequestContext& ctx, std::string& why) {
    if (cond.empty()) return true;
    if (cond.rfind("word:", 0) == 0) { const std::string w = store_detail::lower(cond.substr(5)); if (ctx.words.count(w)) return true; why = "the request does not mention '" + w + "'"; return false; }
    if (cond.rfind("not-word:", 0) == 0) { const std::string w = store_detail::lower(cond.substr(9)); if (!ctx.words.count(w)) return true; why = "the request mentions '" + w + "'"; return false; }
    for (const char* op : {">=", "<=", "=="}) {
      const auto at = cond.find(op);
      if (at == std::string::npos) continue;
      std::string key = cond.substr(0, at); while (!key.empty() && key.back() == ' ') key.pop_back();
      double n = 0.0; try { n = std::stod(cond.substr(at + 2)); } catch (...) { why = "condition '" + cond + "' is not a number NEXA can read"; return false; }
      auto it = ctx.numbers.find(key);
      if (it == ctx.numbers.end()) return true;   // unstated: applicable
      const double v = it->second;
      const bool ok = std::string(op) == ">=" ? v >= n : std::string(op) == "<=" ? v <= n : v == n;
      if (!ok) why = "the request states " + key + " = " + std::to_string(v).substr(0, std::to_string(v).find('.') + 2) + ", the claim needs " + key + " " + op + " " + std::to_string(n).substr(0, std::to_string(n).find('.') + 2);
      return ok;
    }
    why = "condition '" + cond + "' is in a form NEXA cannot judge";
    return false;
  }
};

// ---------------------------------------------------------------- conflicts
struct Conflict { std::string subject, predicate, object; std::vector<std::string> claim_ids; std::string description; };

class ConflictDetector {
 public:
  /** Same subject+predicate+object affirmed and denied; or two different values for one has_dimension measure. */
  std::vector<Conflict> find(const std::vector<NormalizedClaim>& claims) const {
    std::vector<Conflict> out;
    std::map<std::string, std::vector<const NormalizedClaim*>> groups;
    for (const auto& c : claims) groups[store_detail::lower(c.subject) + "|" + c.predicate + "|" + store_detail::lower(c.object)].push_back(&c);
    for (const auto& [key, group] : groups) {
      bool yes = false, no = false; for (const auto* c : group) (c->negated ? no : yes) = true;
      if (yes && no) {
        Conflict k; k.subject = group.front()->subject; k.predicate = group.front()->predicate; k.object = group.front()->object;
        std::string aff, den; for (const auto* c : group) { k.claim_ids.push_back(c->claim_id); (c->negated ? den : aff) += (c->negated ? (den.empty() ? "" : ", ") : (aff.empty() ? "" : ", ")) + c->source; }
        k.description = aff + " say(s) " + k.subject + " " + k.predicate + " " + k.object + "; " + den + " say(s) it does not; NEXA takes neither as fact";
        out.push_back(k);
      }
      if (group.front()->predicate == "has_dimension" && group.size() > 1) {
        std::set<std::string> values; for (const auto* c : group) values.insert(c->value.dump());
        if (values.size() > 1) { Conflict k; k.subject = group.front()->subject; k.predicate = group.front()->predicate; k.object = group.front()->object; for (const auto* c : group) k.claim_ids.push_back(c->claim_id);
          k.description = std::to_string(values.size()) + " sources give different values for " + k.subject + " " + k.object + "; NEXA takes none as fact"; out.push_back(k); }
      }
    }
    return out;
  }
};

// ---------------------------------------------------------------- the bundle
struct EvidenceBundle {
  std::string store;                              // describe()
  bool store_available = false;
  std::vector<std::string> store_problems;
  std::string head;
  std::vector<NormalizedClaim> kept;              // applicable, not in conflict
  std::vector<ApplicabilityFilter::Dropped> dropped;
  std::vector<Conflict> conflicts;
  std::vector<SourceDescriptor> sources;          // the sources that contributed kept claims
  std::string unchecked_reason;                   // why nothing external can be checked, when nothing can

  /**
   * Part expectations the validator may raise. N7A.2R: ONLY a universal statement may become an expectation. A
   * Wikidata "a house has a door" is existential - some houses do - and may propose a candidate, never fail an answer.
   * Before this rule the N4 house run failed on 'room' and 'majlis' because a typical part list was read as a
   * requirement; that was an existential statement made universal, and it is now impossible.
   */
  std::vector<std::string> externalComponents() const {
    std::vector<std::string> out;
    for (const auto& c : kept) if (c.predicate == "has_part" && !c.negated && c.raisesRequirement() && c.confidence >= 0.75 && c.fitFor(SourceCapability::PartWhole))
      if (std::find(out.begin(), out.end(), c.object) == out.end()) out.push_back(c.object);
    return out;
  }
  /** What the model may be shown as candidate parts: the existential and taxonomic claims, which propose but never require. */
  std::vector<std::string> candidateComponents() const {
    std::vector<std::string> out;
    for (const auto& c : kept) if (c.predicate == "has_part" && !c.negated && c.proposesCandidate())
      if (std::find(out.begin(), out.end(), c.object) == out.end()) out.push_back(c.object);
    return out;
  }
  /** Structural relation expectations: only from sources fit for structural knowledge. A parts-only source contributes none. */
  std::vector<std::array<std::string, 3>> externalRelations() const {
    std::vector<std::array<std::string, 3>> out;
    for (const auto& c : kept) if (c.predicate.rfind("relation:", 0) == 0 && !c.negated && c.raisesRequirement() && c.confidence >= 0.75 && c.fitFor(SourceCapability::Structural)) out.push_back({c.part_a, c.predicate.substr(9), c.object});
    return out;
  }
  /** The candidates as the application's older seam expects them. */
  std::vector<KnowledgeClaim> asCandidates() const {
    std::vector<KnowledgeClaim> out;
    for (const auto& c : kept) {
      if (c.negated || !c.proposesCandidate()) continue;
      KnowledgeClaim k; k.head = c.subject; k.source = c.source; k.licence = c.licence; k.claim_id = c.claim_id; k.claim_class = name(c.claim_class);
      if (c.predicate == "has_part") { k.kind = KnowledgeClaim::Kind::Component; k.a = c.object; }
      else if (c.predicate.rfind("relation:", 0) == 0) { k.kind = KnowledgeClaim::Kind::Relation; k.a = c.part_a; k.relation = c.predicate.substr(9); k.b = c.object; }
      else if (c.predicate.rfind("motion:", 0) == 0) { k.kind = KnowledgeClaim::Kind::Motion; k.a = c.object; k.relation = c.predicate.substr(7); }
      else if (c.predicate == "function") { k.kind = KnowledgeClaim::Kind::Function; k.a = c.part_a; k.relation = c.object; }
      else continue;   // is_a, has_dimension: not shown as candidates yet
      out.push_back(k);
    }
    return out;
  }
  Json toJson() const {
    Json j{{"store", store}, {"store_available", store_available}, {"store_problems", store_problems}, {"head", head}, {"kept", kept.size()}, {"dropped", Json::array()}, {"conflicts", Json::array()}, {"sources", Json::array()}, {"unchecked_reason", unchecked_reason}};
    Json ids = Json::array(); for (const auto& c : kept) ids.push_back(c.claim_id); j["kept_claim_ids"] = ids;
    for (const auto& d : dropped) j["dropped"].push_back({{"claim_id", d.claim.claim_id}, {"why", d.why}});
    for (const auto& k : conflicts) j["conflicts"].push_back({{"description", k.description}, {"claim_ids", k.claim_ids}});
    for (const auto& s : sources) j["sources"].push_back(s.toJson());
    j["external_components"] = externalComponents(); j["candidate_components"] = candidateComponents();
    Json byClass = Json::object(); for (const auto& c : kept) byClass[name(c.claim_class)] = byClass.value(name(c.claim_class), 0) + 1;
    j["kept_by_class"] = byClass;
    Json rels = Json::array(); for (const auto& r : externalRelations()) rels.push_back({r[0], r[1], r[2]}); j["external_relations"] = rels;
    return j;
  }
};

/** The mechanical part of building a pack from an adapter's documents. Deciding to ship the result is the owner's. */
inline KnowledgePack buildPack(const ISourceAdapter& adapter, const std::vector<std::pair<std::string, Json>>& documents, const std::string& packId, const std::string& version, const std::string& builtUtc) {
  KnowledgePack p; p.pack_id = packId; p.version = version; p.built_utc = builtUtc;
  const SourceDescriptor d = adapter.descriptor(); p.sources.push_back(d);
  for (const auto& [file, doc] : documents) p.built_from.push_back(file);
  std::vector<std::string> problems;
  std::set<std::string> ids;
  for (const auto& raw : adapter.read(documents, problems)) {
    NormalizedClaim c = normalize(raw, d);
    if (!c.valid()) { problems.push_back("claim " + c.claim_id + " incomplete; refused"); continue; }
    if (!ids.insert(c.claim_id).second) continue;   // the same statement twice (direct and reverse) is one statement; the first wins
    p.claims.push_back(c);
  }
  p.problems = problems;
  return p;
}

/** One pass of the pipeline from a store: retrieve, filter, detect conflicts, bundle. Conflicting claims are excluded from `kept`. */
inline EvidenceBundle gatherEvidence(const LocalClaimStore& store, const RequestContext& ctx) {
  EvidenceBundle b; b.store = store.describe(); b.store_available = store.available(); b.store_problems = store.problems(); b.head = ctx.head;
  if (!b.store_available) { b.unchecked_reason = store.configured().empty() ? "no knowledge store is configured" : "the configured knowledge store could not be read: " + (store.problems().empty() ? store.configured() : store.problems().front()); return b; }
  const auto about = Retriever(store).about(ctx.head);
  if (about.empty()) { b.unchecked_reason = "the store knows nothing about '" + ctx.head + "'"; return b; }
  const auto filtered = ApplicabilityFilter().apply(about, ctx);
  b.dropped = filtered.dropped;
  const auto conflicts = ConflictDetector().find(filtered.kept);
  b.conflicts = conflicts;
  std::set<std::string> conflicting; for (const auto& k : conflicts) for (const auto& id : k.claim_ids) conflicting.insert(id);
  std::set<std::string> sourceNames;
  for (const auto& c : filtered.kept) if (!conflicting.count(c.claim_id)) { b.kept.push_back(c); sourceNames.insert(c.source); }
  for (const auto& s : store.sources()) if (sourceNames.count(s.name)) b.sources.push_back(s);
  if (b.kept.empty()) b.unchecked_reason = "every claim about '" + ctx.head + "' was dropped or is in conflict";
  return b;
}

// ---------------------------------------------------------------- the source the application sees
/** An IKnowledgeSource over a local claim store. `evidence()` is the bundle of the last lookup, for the record. */
class KnowledgePackSource final : public IKnowledgeSource {
 public:
  explicit KnowledgePackSource(const std::string& pathOrDir) : store_(pathOrDir) {}
  std::string name() const override { return store_.available() ? store_.describe() : (store_.configured().empty() ? "none" : "unavailable:" + store_.configured()); }
  bool available() const override { return store_.available(); }
  bool configured() const override { return !store_.configured().empty(); }
  /** What is known about the request, built once so a lookup and a slot query ask the same question. */
  static RequestContext contextFor(const std::string& head, const std::string& phrase) {
    RequestContext ctx; ctx.head = head; ctx.phrase = phrase;
    std::string cur; for (unsigned char ch : phrase) { if (std::isalnum(ch)) cur += static_cast<char>(std::tolower(ch)); else if (!cur.empty()) { ctx.words.insert(cur); cur.clear(); } }
    if (!cur.empty()) ctx.words.insert(cur);
    // numbers the sentence states about storeys: "two-storey" -> storeys = 2
    static const std::pair<const char*, double> words[] = {{"one", 1}, {"two", 2}, {"three", 3}, {"four", 4}, {"five", 5}, {"six", 6}, {"single", 1}, {"double", 2}};
    for (const auto& [w, n] : words) if (ctx.words.count(w) && (ctx.words.count("storey") || ctx.words.count("storeys") || ctx.words.count("story") || ctx.words.count("floor"))) ctx.numbers["storeys"] = n;
    return ctx;
  }
  std::vector<KnowledgeClaim> lookup(const std::string& head, const std::string& phrase) const override {
    const RequestContext ctx = contextFor(head, phrase);
    last_ = gatherEvidence(store_, ctx);
    // N7K: retrieval proposes; qualification decides what may be SHOWN, and records a reason for everything it refuses.
    last_qualification_ = qualifyCandidates(last_, ctx, policy_);
    return last_qualification_.claims();
  }
  Json evidence() const override { Json j = last_.toJson(); j["qualification"] = last_qualification_.toJson(); return j; }
  /** N7K: the qualification of the last lookup - what was shown, what was held back, and why. */
  const QualificationReport& qualification() const { return last_qualification_; }
  /** The candidates that answer to one completion slot, capped and traceable. */
  std::vector<KnowledgeClaim> forSlot(const std::string& head, const std::string& phrase, const std::string& slot_word) const {
    RequestContext ctx = contextFor(head, phrase);
    const auto bundle = gatherEvidence(store_, ctx);
    return qualifyCandidates(bundle, ctx, policy_, slot_word).claims();
  }
  std::vector<std::string> externalComponents() const override { return last_.externalComponents(); }
  std::vector<std::array<std::string, 3>> externalRelations() const override { return last_.externalRelations(); }
  std::vector<std::string> conflictNotes() const override { std::vector<std::string> out; for (const auto& k : last_.conflicts) out.push_back(k.description); return out; }
  std::string uncheckedReason() const override { return last_.unchecked_reason; }
  const LocalClaimStore& store() const { return store_; }
  const EvidenceBundle& lastEvidence() const { return last_; }

  /** N7K: the policy that caps and ranks what is shown. A composition root may tighten it; nothing widens it silently. */
  void setQualificationPolicy(const QualificationPolicy& p) { policy_ = p; }
  const QualificationPolicy& qualificationPolicy() const { return policy_; }

 private:
  LocalClaimStore store_;
  mutable EvidenceBundle last_;
  mutable QualificationReport last_qualification_;
  QualificationPolicy policy_{};
};

}  // namespace nexa::knowledge
