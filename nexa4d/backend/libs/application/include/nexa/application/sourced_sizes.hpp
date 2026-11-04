// nexa::application — what stands, held against what the documents NEXA read say (owner's process of 2026-10-22,
// plan docs/roadmap/NEXA-UNDERSTAND-ASSUME-BUILD-EXPLAIN-PLAN-2026-10-22.md, step S4 / M3).
//
// NEXA's own model read regulations (machine-learning/knowledge) and wrote what they say about each kind of part; the
// statements that one sentence of a regulation holds, for a case NEXA can test, are normative has_dimension claims of
// a knowledge pack (machine-learning/knowledge/tools/build_pack.py). After a thing is planned, every built size those
// claims speak about is checked:
//   - a size that meets the rule is said as checked ("Foundation 0.5 m thick meets the minimum of 0.15 m, <source>");
//   - a size that does not, and that nobody stated, is set to the rule's number in the UNDERSTANDING (provenance
//     retrieved_reference, the document and page as its source) and the thing is planned again, so what is built is
//     what the rule asks and NEXA says so;
//   - a size the person stated is never changed: it is said beside the rule it breaks.
// Generic: a claim reaches a part by the part's own name, never by a list of parts; a rule is used only for the case
// it is for (its applicability, tested against the thing's storeys and height as built); and only the measures the
// provider reports it builds (built_size) are checked - a measure it does not build is said as not checked.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "nexa/application/place.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/foundation/serialization.hpp"
#include "nexa/knowledge/claim_store.hpp"
#include "nexa/knowledge/claims.hpp"
#include "nexa/knowledge/graph.hpp"

namespace nexa::application {

struct SourcedCheck {
  // Breaks: found broken and nobody stated the size (amendForSources sets it); Changed / NotHonoured: what that came to
  // once planned again (settleAfterSources)
  // NotForThisPlace (2026-10-30, checkpoint E): the rule is not the rule where the thing is built - another place's, a model
  // for rules only, or nobody said where it is built - so it neither sizes nor checks anything
  enum class State { Meets, Breaks, Changed, NotHonoured, PersonsSizeBreaksIt, NotForThisCase, NotBuilt, Conflicting, NotForThisPlace };
  State state = State::NotBuilt;
  std::string part_id, part_name;
  std::string measure;             // as the document writes it: "thickness", "height", ...
  std::string bound;               // "at least" | "at most" | "exactly" | "about"
  double rule_si = 0.0;            // the rule's number, in metres
  double built = -1.0;             // what stands, in metres (-1: the provider does not build this measure)
  double before = -1.0;            // Changed: what stood before NEXA applied the rule
  std::string source;              // "Approved Document A: Structure (...), page 38"
  std::string url;                 // opens the document at its page
  std::string claim_id;
  std::string when;                // the case the rule is for, in the document's words as read ("for toilets ..."); may be empty
  std::string note;                // NotForThisCase / Conflicting: why, in plain words
  bool applies() const { return state != State::NotForThisCase && state != State::NotForThisPlace; }
};

namespace sourced_detail {
inline std::string lower(std::string s) { for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }
inline std::string metres(double v) {
  char b[32]; std::snprintf(b, sizeof b, "%.3f", v); std::string s = b;
  while (s.find('.') != std::string::npos && (s.back() == '0' || s.back() == '.')) { const bool dot = s.back() == '.'; s.pop_back(); if (dot) break; }
  return s + " m";
}
/** The measure the provider reports it built ("built_size"), for a measure as a document writes it; empty when none. */
inline std::string builtKey(const std::string& measure) {
  const std::string m = lower(measure);
  if (m == "length" || m == "width" || m == "height" || m == "thickness") return m;
  if (m == "clear width") return "width";
  if (m == "clear height") return "height";
  return {};
}
inline bool measureFrom(const std::string& name, nexa::knowledge::Measure& out) {
  using nexa::knowledge::Measure;
  const std::string m = lower(name);
  if (m == "length") out = Measure::Length; else if (m == "width") out = Measure::Width; else if (m == "height") out = Measure::Height;
  else if (m == "thickness") out = Measure::Thickness; else if (m == "diameter") out = Measure::Diameter; else return false;
  return true;
}
/** A claim's subject names this part: its own name or id, a plural either way. Nothing else is matched. */
inline bool names(const std::string& subject, const nexa::knowledge::PhysicalPart& p) {
  const std::string s = lower(subject);
  std::string id = lower(p.id); std::replace(id.begin(), id.end(), '_', ' ');
  for (const std::string& n : {lower(p.name), id})
    if (nexa::knowledge::store_detail::sameWord(s, n)) return true;
  return false;
}
/** "Approved Document A: Structure (2004 edition ...), page 38" -> "Approved Document A, page 38": the document's short
 *  name and the page, so the account stays short; the full title stays in the pack and the source link. */
inline std::string shortSource(const std::string& basis) {
  const auto colon = basis.find(':'), page = basis.rfind(", page ");
  return colon != std::string::npos && page != std::string::npos && colon < page ? basis.substr(0, colon) + basis.substr(page) : basis;
}
inline bool meets(double built, const std::string& bound, double rule) {
  if (bound == "at least") return built >= rule - 1e-6;
  if (bound == "at most") return built <= rule + 1e-6;
  if (bound == "about") return std::abs(built - rule) <= 0.1 * rule + 1e-6;
  return std::abs(built - rule) <= 0.005;   // exactly
}
}  // namespace sourced_detail

/** The case a rule is tested against: how many storeys the thing has and how tall they stand, as built. */
inline nexa::knowledge::RequestContext caseOf(const nexa::knowledge::PhysicalGraph& g, const BuiltSizes& built) {
  nexa::knowledge::RequestContext ctx;
  int storeys = 0; double height = 0.0; bool everyHeight = true;
  for (const auto& p : g.parts) {
    if (p.role != nexa::knowledge::PartRole::Level) continue;
    ++storeys;
    const auto b = built.find(p.id);
    if (b != built.end() && b->second.has("height")) height += b->second.m.at("height"); else everyHeight = false;
  }
  if (storeys > 0) ctx.numbers["storeys"] = storeys;
  if (storeys > 0 && everyHeight) ctx.numbers["height_m"] = height;
  return ctx;
}

/** Only the claims that may size what NEXA builds: a regulation's size rules, as the pack marks them - each with what its
 *  source says of where it is the rule ("jurisdiction: England"), copied from the source when the claim does not carry it
 *  (2026-10-30, checkpoint E), so a rule is held against a design only where it is the rule. */
inline std::vector<nexa::knowledge::NormalizedClaim> sizeRules(const nexa::knowledge::LocalClaimStore& store) {
  std::vector<nexa::knowledge::NormalizedClaim> out;
  for (const auto& pack : store.packs())
    for (const auto& c : pack.claims)
      if (c.predicate == "has_dimension" && c.claim_class == nexa::knowledge::ClaimClass::NormativeRequirement && !c.negated && c.value.is_object()
          && c.value.contains("si") && c.value.at("si").is_number() && c.value.at("si").get<double>() > 0.0) {
        nexa::knowledge::NormalizedClaim kept = c;
        if (place::jurisdictionOf(kept.known_limitations).empty())
          for (const auto& s : pack.sources)
            if (s.name == kept.source) for (const auto& note : s.known_limitations) kept.known_limitations.push_back(note);
        out.push_back(kept);
      }
  return out;
}

/** Every rule the pack holds for a part of `g`, checked against what stands. */
inline std::vector<SourcedCheck> checkAgainstSources(const nexa::knowledge::PhysicalGraph& g, const BuiltSizes& built,
                                                     const std::vector<nexa::knowledge::NormalizedClaim>& rules) {
  using namespace sourced_detail;
  std::vector<SourcedCheck> out;
  const nexa::knowledge::RequestContext ctx = caseOf(g, built);
  const nexa::knowledge::ApplicabilityFilter filter;
  for (const auto& c : rules)
    for (const auto& p : g.parts) {
      if (!names(c.subject, p)) continue;
      SourcedCheck k;
      k.part_id = p.id; k.part_name = p.name; k.claim_id = c.claim_id;
      k.measure = c.value.value("measure", std::string());
      k.bound = c.value.value("bound", std::string("exactly"));
      k.rule_si = c.value.at("si").get<double>();
      k.source = c.basis.empty() ? c.source : c.basis;
      k.url = c.source_url;
      k.when = c.value.value("when", std::string());
      // the rule where it is built, or none (checkpoint E): another place's rule, a model for rules, or a rule of a place
      // when nobody said where it is built, sizes nothing and checks nothing
      const place::Applicability where = place::applies(place::jurisdictionOf(c.known_limitations), g.brief.place.name, g.brief.place.in);
      if (where.fit != place::Fit::Applies) { k.state = SourcedCheck::State::NotForThisPlace; k.note = where.why; out.push_back(k); continue; }
      const auto kept = filter.apply({c}, ctx);
      if (kept.kept.empty()) { k.state = SourcedCheck::State::NotForThisCase; k.note = kept.dropped.empty() ? std::string() : kept.dropped.front().why; out.push_back(k); continue; }
      const std::string key = builtKey(k.measure);
      const auto b = built.find(p.id);
      if (key.empty() || b == built.end() || !b->second.has(key)) { k.state = SourcedCheck::State::NotBuilt; out.push_back(k); continue; }
      // a measure another part decides (a stair climbs as high as the floors it joins) is not this part's to size: the
      // rule is not held against it - checked against the part that decides it, when a rule names that part
      if (b->second.set_by.count(key)) { k.state = SourcedCheck::State::NotBuilt; k.note = "its " + key + " comes from " + b->second.set_by.at(key).words; out.push_back(k); continue; }
      k.built = b->second.m.at(key);
      if (meets(k.built, k.bound, k.rule_si)) { k.state = SourcedCheck::State::Meets; out.push_back(k); continue; }
      // the size that stands is the person's own (said under the measure the provider read, or standing at exactly a
      // number they said): kept, and said beside the rule it breaks
      const auto from = b->second.read_from.count(key) ? b->second.read_from.at(key) : key;
      nexa::knowledge::Measure m{};
      const bool known = measureFrom(from, m);
      bool persons = false;
      for (const auto& d : g.dimensions)
        if (d.part == p.id && d.provenance == nexa::knowledge::Provenance::UserStated && ((known && d.measure == m) || std::abs(d.si() - k.built) <= 0.001)) persons = true;
      k.state = persons ? SourcedCheck::State::PersonsSizeBreaksIt : SourcedCheck::State::Breaks;
      out.push_back(k);
    }
  return out;
}

/**
 * Sets every size that breaks an applicable rule, and that nobody stated, to the rule's number, in the understanding.
 * Several rules on one measure of one part: the largest "at least" and the smallest "at most" decide; when they cannot
 * both hold nothing is changed and the checks say so. Returns true when the understanding changed (plan again).
 */
inline bool amendForSources(nexa::knowledge::PhysicalGraph& g, std::vector<SourcedCheck>& checks, const BuiltSizes& built) {
  using namespace sourced_detail;
  std::map<std::pair<std::string, std::string>, std::vector<SourcedCheck*>> groups;   // (part, built measure) -> the rules that break
  for (auto& k : checks) if (k.state == SourcedCheck::State::Breaks) groups[{k.part_id, builtKey(k.measure)}].push_back(&k);
  bool changed = false;
  for (auto& [key, broken] : groups) {
    double lo = -1.0, hi = -1.0, exact = -1.0;
    for (const auto& k : checks) {   // every applicable rule on this measure, met or not, bounds the target
      if (k.part_id != key.first || builtKey(k.measure) != key.second || !k.applies() || k.state == SourcedCheck::State::NotBuilt) continue;
      if (k.bound == "at least") lo = std::max(lo, k.rule_si);
      else if (k.bound == "at most") hi = hi < 0.0 ? k.rule_si : std::min(hi, k.rule_si);
      else if (exact < 0.0) exact = k.rule_si;
    }
    const double now = broken.front()->built;
    double target = exact >= 0.0 ? exact : now;
    if (lo >= 0.0 && target < lo) target = lo;
    if (hi >= 0.0 && target > hi) target = hi;
    if ((lo >= 0.0 && hi >= 0.0 && lo > hi) || (exact >= 0.0 && ((lo >= 0.0 && exact < lo) || (hi >= 0.0 && exact > hi)))) {
      for (auto* k : broken) { k->state = SourcedCheck::State::Conflicting; k->note = "the documents' rules for it cannot all hold at once"; }
      continue;
    }
    const auto b = built.find(key.first);
    const std::string from = b != built.end() && b->second.read_from.count(key.second) ? b->second.read_from.at(key.second) : key.second;
    nexa::knowledge::Measure m{};
    if (!measureFrom(from, m)) { for (auto* k : broken) { k->state = SourcedCheck::State::NotBuilt; k->note = "NEXA cannot write this measure"; } continue; }
    bool replaced = false;
    for (auto& d : g.dimensions)
      if (d.part == key.first && d.measure == m) {
        d.value = target; d.unit = nexa::knowledge::Unit::M; d.provenance = nexa::knowledge::Provenance::RetrievedReference; d.source = broken.front()->source; replaced = true;
      }
    if (!replaced) {
      nexa::knowledge::PhysicalDimension d; d.part = key.first; d.measure = m; d.value = target; d.unit = nexa::knowledge::Unit::M;
      d.provenance = nexa::knowledge::Provenance::RetrievedReference; d.source = broken.front()->source;
      g.dimensions.push_back(d);
    }
    for (auto* k : broken) k->before = now;
    changed = true;
  }
  return changed;
}

/** What setting the sizes came to, once the thing was planned again: a rule broken before and met now was met by NEXA
 *  setting the size (Changed, with what stood before); one still broken was not honoured by the build (NotHonoured). */
inline std::vector<SourcedCheck> settleAfterSources(const std::vector<SourcedCheck>& before, std::vector<SourcedCheck> after) {
  for (auto& a : after)
    for (const auto& b : before) {
      if (b.claim_id != a.claim_id || b.part_id != a.part_id) continue;
      if (b.state == SourcedCheck::State::Conflicting) { a.state = b.state; a.note = b.note; }
      else if (b.state == SourcedCheck::State::Breaks && b.before >= 0.0) {
        if (a.state == SourcedCheck::State::Meets) { a.state = SourcedCheck::State::Changed; a.before = b.before; }
        else { a.state = SourcedCheck::State::NotHonoured; a.before = b.before; a.note = "NEXA set it by the documents, but the build kept " + sourced_detail::metres(a.built); }
      }
      break;
    }
  return after;
}

/** The checks as the account's layers (CreationPlan::assumed entries): what was changed to meet a rule, what was
 *  checked and meets it, what the person said that breaks one. Rules for another case, and measures this provider
 *  does not build, are not said - they say nothing about what stands. */
inline nexa::foundation::Json sourcedLayers(const std::vector<SourcedCheck>& checks) {
  using namespace sourced_detail;
  nexa::foundation::Json out = nexa::foundation::Json::array();
  // one point per measure of a part, so the account stays short: the rule that decided it (set by, or broken), else the
  // strictest one it meets; the case the rule is for is said with it, so a rule for another case cannot read as general
  auto weight = [](SourcedCheck::State s) {
    switch (s) { case SourcedCheck::State::Changed: return 6; case SourcedCheck::State::NotHonoured: return 5; case SourcedCheck::State::Conflicting: return 4;
                 case SourcedCheck::State::PersonsSizeBreaksIt: return 3; case SourcedCheck::State::Breaks: return 2; case SourcedCheck::State::Meets: return 1; default: return 0; }
  };
  auto stricter = [](const SourcedCheck& a, const SourcedCheck& b) {   // a is stricter than b
    if (a.bound == "at least" && b.bound == "at least") return a.rule_si > b.rule_si;
    if (a.bound == "at most" && b.bound == "at most") return a.rule_si < b.rule_si;
    return false;
  };
  std::vector<const SourcedCheck*> chosen;
  for (const auto& k : checks) {
    if (weight(k.state) == 0) continue;
    auto same = std::find_if(chosen.begin(), chosen.end(), [&](const SourcedCheck* c) { return c->part_id == k.part_id && builtKey(c->measure) == builtKey(k.measure); });
    if (same == chosen.end()) { chosen.push_back(&k); continue; }
    // among rules in the same state: the stricter - except that among rules it meets, one for any such part is said
    // before one for a special case (a door meets "any door: at least 0.85 m" before "toilets for wheelchairs: 0.86 m")
    auto general = [](const SourcedCheck& c) { const std::string w = lower(c.when); return w.empty() || w.rfind("any ", 0) == 0 || w.rfind("every ", 0) == 0 || w.rfind("all ", 0) == 0; };
    const bool met = k.state == SourcedCheck::State::Meets;
    const bool better = weight(k.state) > weight((*same)->state)
                     || (weight(k.state) == weight((*same)->state) && (met && general(k) != general(**same) ? general(k) : stricter(k, **same)));
    if (better) *same = &k;
  }
  for (const SourcedCheck* chosenCheck : chosen) {
    const SourcedCheck& k = *chosenCheck;
    // the case, when the reading gave one: words that only restate the rule (its measure, its number) are no case
    std::string caseWords = k.when.size() > 90 ? k.when.substr(0, k.when.rfind(' ', 90)) + " ..." : k.when;
    { const std::string w = lower(k.when), mm = std::to_string(static_cast<long>(std::lround(k.rule_si * 1000.0)));
      std::string m = metres(k.rule_si); m = m.substr(0, m.size() - 2);
      if (w.find(lower(k.measure)) != std::string::npos || w.find(mm) != std::string::npos || w.find(m) != std::string::npos) caseWords.clear(); }
    const std::string rule = k.bound + " " + metres(k.rule_si) + (caseWords.empty() ? std::string() : ", the rule for " + caseWords);
    std::string value, why, basis;
    switch (k.state) {
      case SourcedCheck::State::Changed:
        value = metres(k.built); basis = "sourced";
        why = "the documents ask " + rule + " (" + shortSource(k.source) + "); it was " + metres(k.before) + ", so NEXA made it " + metres(k.built);
        break;
      case SourcedCheck::State::Meets:
        value = metres(k.built); basis = "checked";
        why = "meets " + rule + " (" + shortSource(k.source) + ")";
        break;
      case SourcedCheck::State::PersonsSizeBreaksIt:
        value = metres(k.built); basis = "checked";
        why = "you said it; the documents ask " + rule + " (" + shortSource(k.source) + ")";
        break;
      case SourcedCheck::State::Conflicting:
      case SourcedCheck::State::NotHonoured:
        value = metres(k.built); basis = "checked";
        why = k.note + "; the documents ask " + rule + " (" + shortSource(k.source) + ")";
        break;
      case SourcedCheck::State::Breaks:
        value = metres(k.built); basis = "checked";
        why = "does not meet " + rule + " (" + shortSource(k.source) + ")";
        break;
      default: continue;
    }
    out.push_back(nexa::foundation::Json{{"about", k.part_id}, {"about_name", k.part_name}, {"what", lower(k.measure)}, {"value", value}, {"why", why},
                                         {"basis", basis}, {"source", k.url},
                                         {"change", "make the " + k.part_name + " " + metres(k.built + (k.bound == "at most" ? -0.05 : 0.05))
                                                    + (builtKey(k.measure) == "thickness" ? " thick" : builtKey(k.measure) == "height" ? " tall" : builtKey(k.measure) == "width" ? " wide" : " long")}});
  }
  return out;
}

}  // namespace nexa::application
