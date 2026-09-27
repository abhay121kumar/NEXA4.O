// nexa::knowledge — qualifying and controlling what retrieval is allowed to put in front of the model (N7K).
//
// WHAT WENT WRONG, from the diagnostic transcript of 2026-09-13 22:02. The model was shown sixty-seven candidate lines
// for a two-storey home. `window`, `door` and `roof` each appeared three times and `wall` twice. Among them were
// `quark or lepton`, `intellectual property`, `collective ownership`, `title`, `rule`, `interaction`, `physical
// object`, `natural resource` and `house` itself. Every one of those came from Wikidata's transitive superclass walk:
// a house is a building, a building is a structure, a structure is matter, and matter has quarks. The model then
// listed `basement` and `attic` as parts and pass B3 called them levels, so a two-storey request produced a
// four-storey gate.
//
// WHAT QUALIFICATION IS. Retrieval proposes; this decides what may be SHOWN, and records a reason for everything it
// refuses. Nothing is deleted from the pack and nothing is rewritten: a rejected candidate keeps its claim id and its
// rejection, so a person can see what was held back and why.
//
//   1. provenance and licence   a candidate without a claim id, a source or a licence is not shown, ever
//   2. subject disambiguation   when the store answers to the head with claims about several subjects, one subject is
//                               chosen by evidence and the rest are named as the alternatives they are
//   3. self-reference           a thing is not a part of itself
//   4. inheritance              a claim inherited from a class is shown only when that class is a superclass the pack
//                               itself declares for the subject. This is the rule that removes the noise, and it is
//                               generic: it names no category, it reads the taxonomy the source itself published
//   5. exact duplicate          one thing, listed once
//   6. specialisation           `flat roof` adds nothing beside `roof`; the general term is the better candidate
//   7. relevance and caps       ranked, then capped - per completion slot, or for the general list
//
// Every accepted candidate carries its relevance, its source, its licence and, when it was qualified for one, its slot.
#pragma once

#include <algorithm>
#include <cctype>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "nexa/knowledge/claims.hpp"
#include "nexa/knowledge/knowledge_source.hpp"

namespace nexa::knowledge {

enum class CandidateVerdict {
  Accepted,
  RejectedIncompleteProvenance,
  RejectedUnlicensed,
  RejectedOtherSubject,
  RejectedSelfReference,
  RejectedInheritedFromUndeclaredClass,
  RejectedDuplicate,
  RejectedSpecialisation,
  RejectedBelowRelevance,
  RejectedOverCap,
  RejectedRoleMismatch,
};

inline const char* name(CandidateVerdict v) {
  switch (v) {
    case CandidateVerdict::Accepted: return "accepted";
    case CandidateVerdict::RejectedIncompleteProvenance: return "rejected_incomplete_provenance";
    case CandidateVerdict::RejectedUnlicensed: return "rejected_unlicensed";
    case CandidateVerdict::RejectedOtherSubject: return "rejected_other_subject";
    case CandidateVerdict::RejectedSelfReference: return "rejected_self_reference";
    case CandidateVerdict::RejectedInheritedFromUndeclaredClass: return "rejected_inherited_from_undeclared_class";
    case CandidateVerdict::RejectedDuplicate: return "rejected_duplicate";
    case CandidateVerdict::RejectedSpecialisation: return "rejected_specialisation";
    case CandidateVerdict::RejectedBelowRelevance: return "rejected_below_relevance";
    case CandidateVerdict::RejectedRoleMismatch: return "rejected_role_mismatch";
    default: return "rejected_over_cap";
  }
}

/** One candidate, judged. `slot` is empty for the general list and names the completion slot when it was qualified for one. */
struct QualifiedCandidate {
  KnowledgeClaim claim;
  double relevance = 0.0;
  std::string slot;
  CandidateVerdict verdict = CandidateVerdict::Accepted;
  std::string why;

  Json toJson() const {
    return Json{{"name", claim.a}, {"claim_id", claim.claim_id}, {"source", claim.source}, {"licence", claim.licence},
                {"claim_class", claim.claim_class}, {"relevance", relevance}, {"slot", slot},
                {"verdict", nexa::knowledge::name(verdict)}, {"why", why}};
  }
};

struct QualificationPolicy {
  std::size_t max_total = 24;        // the general candidate list shown with pass A2
  std::size_t max_per_slot = 6;      // a bounded completion slot gets a short list, not a catalogue
  double min_relevance = 0.30;
};

struct QualificationReport {
  std::vector<QualifiedCandidate> accepted, rejected;
  std::string subject_chosen, subject_note;

  /** The accepted candidates, in rank order, as the seam that shows them to the model expects. */
  std::vector<KnowledgeClaim> claims() const {
    std::vector<KnowledgeClaim> out; out.reserve(accepted.size());
    for (const auto& q : accepted) out.push_back(q.claim);
    return out;
  }
  std::map<std::string, int> rejectionCounts() const {
    std::map<std::string, int> out;
    for (const auto& r : rejected) ++out[nexa::knowledge::name(r.verdict)];
    return out;
  }
  Json toJson() const {
    Json a = Json::array(), r = Json::array();
    for (const auto& q : accepted) a.push_back(q.toJson());
    for (const auto& q : rejected) r.push_back(q.toJson());
    Json counts = Json::object(); for (const auto& [k, v] : rejectionCounts()) counts[k] = v;
    return Json{{"subject_chosen", subject_chosen}, {"subject_note", subject_note}, {"accepted", a}, {"rejected", r}, {"rejection_counts", counts}};
  }
};

namespace qualification_detail {

inline std::string lower(std::string s) { for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }
inline std::vector<std::string> words(const std::string& s) {
  std::vector<std::string> out; std::string cur;
  for (unsigned char c : s) { if (std::isalnum(c)) cur += static_cast<char>(std::tolower(c)); else if (!cur.empty()) { out.push_back(cur); cur.clear(); } }
  if (!cur.empty()) out.push_back(cur);
  return out;
}
inline bool sameWord(const std::string& a, const std::string& b) { return a == b || a + "s" == b || a == b + "s" || a + "es" == b || a == b + "es"; }
inline bool answersTo(const std::string& text, const std::string& word) {
  if (word.empty()) return false;
  const auto have = words(text), want = words(word);
  if (want.empty()) return false;
  for (const auto& w : want) for (const auto& h : have) if (sameWord(w, h)) return true;
  return false;
}
/** "inherited from class 'building'" -> building; "" for a direct or reverse claim. */
inline std::string inheritedClass(const std::string& scope) {
  const auto a = scope.find('\''); if (a == std::string::npos) return {};
  const auto b = scope.find('\'', a + 1); if (b == std::string::npos) return {};
  return scope.substr(a + 1, b - a - 1);
}

}  // namespace qualification_detail

/**
 * Qualify what an evidence bundle would show. Templated on the bundle and the request context so this header
 * stands below the store that uses it: it needs only `bundle.kept`, `ctx.head` and `ctx.words`. `slot_word`, when given, restricts the list to candidates that answer to
 * that word and applies the per-slot cap, so a completion slot gets a short, traceable list rather than a catalogue.
 *
 * The bundle is not modified. Nothing is removed from any pack.
 */
template <class Bundle, class Context>
QualificationReport qualifyCandidates(const Bundle& bundle, const Context& ctx,
                                      const QualificationPolicy& policy = {}, const std::string& slot_word = {}) {
  namespace d = qualification_detail;
  QualificationReport report;
  auto reject = [&](const KnowledgeClaim& c, CandidateVerdict v, const std::string& why, double rel = 0.0) {
    QualifiedCandidate q; q.claim = c; q.verdict = v; q.why = why; q.relevance = rel; q.slot = slot_word;
    report.rejected.push_back(q);
  };

  // ---- 1. which subject is this? The store may answer to the head with claims about more than one thing.
  std::map<std::string, int> bySubject;
  for (const auto& c : bundle.kept) if (c.predicate == "has_part") ++bySubject[c.subject];
  std::string subject; int best = -1;
  for (const auto& [s, n] : bySubject) {
    const int score = n + (d::answersTo(s, ctx.head) ? 1000 : 0);
    if (score > best) { best = score; subject = s; }
  }
  report.subject_chosen = subject;
  if (bySubject.size() > 1) {
    std::string others; for (const auto& [s, n] : bySubject) if (s != subject) { if (!others.empty()) others += ", "; others += s + " (" + std::to_string(n) + ")"; }
    report.subject_note = "the store answers to '" + ctx.head + "' with claims about " + std::to_string(bySubject.size()) + " subjects; '" + subject
                        + "' was chosen because it answers to the request and carries the most claims. Not shown: " + others;
  } else if (!subject.empty()) {
    report.subject_note = "'" + subject + "' is the only subject the store answers to for '" + ctx.head + "'";
  }

  // ---- the superclasses the PACK ITSELF declares for the chosen subject, from its own taxonomy claims
  std::set<std::string> declaredSuperclasses;
  for (const auto& c : bundle.kept)
    if (c.predicate == "is_a" && !c.negated && c.subject == subject) declaredSuperclasses.insert(d::lower(c.object));

  // ---- 2..6, in order, with a reason for every refusal
  std::vector<QualifiedCandidate> ranked;
  std::set<std::string> seen;
  for (const auto& c : bundle.kept) {
    if (c.predicate != "has_part" || c.negated || !c.proposesCandidate()) continue;
    KnowledgeClaim k; k.kind = KnowledgeClaim::Kind::Component; k.head = c.subject; k.a = c.object;
    k.source = c.source; k.licence = c.licence; k.claim_id = c.claim_id; k.claim_class = nexa::knowledge::name(c.claim_class);

    if (k.claim_id.empty() || k.source.empty()) { reject(k, CandidateVerdict::RejectedIncompleteProvenance, "a candidate without a claim id and a source cannot be traced, so it is not shown"); continue; }
    if (k.licence.empty()) { reject(k, CandidateVerdict::RejectedUnlicensed, "a candidate whose licence is unknown is not shown"); continue; }
    if (c.subject != subject) { reject(k, CandidateVerdict::RejectedOtherSubject, "this is a part of '" + c.subject + "', which is not the subject chosen for '" + ctx.head + "'"); continue; }
    if (d::answersTo(k.a, subject) || d::answersTo(k.a, ctx.head)) { reject(k, CandidateVerdict::RejectedSelfReference, "'" + k.a + "' answers to the thing itself; a thing is not one of its own parts"); continue; }

    const std::string cls = d::inheritedClass(c.scope);
    if (!cls.empty()) {
      const bool declared = declaredSuperclasses.count(d::lower(cls)) > 0 || d::answersTo(cls, subject);
      if (!declared) {
        reject(k, CandidateVerdict::RejectedInheritedFromUndeclaredClass,
               "inherited from the class '" + cls + "', which this pack does not declare as a class of '" + subject + "'"
               + (declaredSuperclasses.empty() ? "; the pack declares no classes for it at all" : ""));
        continue;
      }
    }
    if (!slot_word.empty() && !d::answersTo(k.a, slot_word)) { reject(k, CandidateVerdict::RejectedRoleMismatch, "'" + k.a + "' does not answer to the need '" + slot_word + "'"); continue; }

    const std::string key = d::lower(k.a);
    if (!seen.insert(key).second) { reject(k, CandidateVerdict::RejectedDuplicate, "'" + k.a + "' is already in the list"); continue; }

    // relevance: what the source itself says, plus how directly it was stated, plus whether the request mentions it
    double rel = c.confidence;
    if (c.scope == "direct") rel += 0.10;
    else if (cls.empty()) rel += 0.05;                       // reverse of part-of: stated about this thing, not a class
    for (const auto& w : ctx.words) if (d::answersTo(k.a, w)) { rel += 0.15; break; }
    QualifiedCandidate q; q.claim = k; q.relevance = rel; q.slot = slot_word;
    q.why = "from " + c.source + " (" + c.scope + ", the source's own confidence " + std::to_string(c.confidence).substr(0, 4) + ")";
    ranked.push_back(q);
  }

  // ---- 6. a specialisation adds nothing beside the general term it specialises
  std::set<std::string> generalNames;
  for (const auto& q : ranked) if (d::words(q.claim.a).size() == 1) generalNames.insert(d::lower(q.claim.a));
  std::vector<QualifiedCandidate> kept;
  for (auto& q : ranked) {
    const auto w = d::words(q.claim.a);
    if (w.size() > 1 && generalNames.count(w.back())) { reject(q.claim, CandidateVerdict::RejectedSpecialisation, "'" + q.claim.a + "' is a kind of '" + w.back() + "', which is already in the list", q.relevance); continue; }
    kept.push_back(q);
  }

  // ---- 7. rank, then cap. A stable sort keeps the pack's order among equals, so the list is deterministic.
  std::stable_sort(kept.begin(), kept.end(), [](const QualifiedCandidate& a, const QualifiedCandidate& b) { return a.relevance > b.relevance; });
  const std::size_t cap = slot_word.empty() ? policy.max_total : policy.max_per_slot;
  for (std::size_t i = 0; i < kept.size(); ++i) {
    if (kept[i].relevance < policy.min_relevance) { reject(kept[i].claim, CandidateVerdict::RejectedBelowRelevance, "scored " + std::to_string(kept[i].relevance).substr(0, 4) + ", below the threshold", kept[i].relevance); continue; }
    if (report.accepted.size() >= cap) { reject(kept[i].claim, CandidateVerdict::RejectedOverCap, "the list is capped at " + std::to_string(cap) + "; this scored " + std::to_string(kept[i].relevance).substr(0, 4) + " and did not reach it", kept[i].relevance); continue; }
    report.accepted.push_back(kept[i]);
  }
  return report;
}

}  // namespace nexa::knowledge
