// nexa::application — grounded semantic completion (N7A.4).
//
// THE PROBLEM. A capability needs things of an understanding: an envelope needs something that encloses, something a
// person can enter by, something over the top. A model's answer often does not have them, and until now nothing tried
// to fill the need - the gate simply failed and the run ended with a coarse concept and no explanation a person could
// act on.
//
// THE RULE. A need may be filled, but WHERE THE FILLING CAME FROM decides what it is worth. In order of strength:
//
//   1. user stated          the person's own sentence named it
//   2. already understood   a part in the answer already answers to it
//   3. recovered            the model named it as a SYSTEM and never listed it as a part ("Walls" with only `siding`
//                           under it). Recovering it reads the model's own answer and asserts nothing new.
//                           (Corrected 2026-09-18: this used to say pass A2's rule made a wall impossible. It did not -
//                           the same answers name "Foundation" as a part under the "Foundation" system.)
//   4. retrieved            a licensed source proposes it as a component of this kind of thing, and the claim id is
//                           stamped on the part
//   5. provider default     nothing filled it, so NEXA assumed the capability's default. THIS DOES NOT SATISFY THE
//                           GATE. It exists so a coarse thing can still be raised and so the person is told
//   6. unresolved           nothing filled it and the capability offered no default; it is named and left open
//
// WHAT THIS IS NOT. It is not a template and it names no category: the words come from the capability's declared slots
// and from the request, never from a list of house parts in this file. A part NEXA adds has to be somewhere, so when a
// slot declares what must hold it, completion places it and records that as NEXA's own `derived` relation - but only
// ever touching a part completion itself added, never between two parts the answer already had, which are the model's
// to relate. And a defaulted part is marked `provider_default`, which the gate refuses to count - so
// completion can never make something pass that was not understood. That is the whole point of separating 4 from 5.
#pragma once

#include <algorithm>
#include <cctype>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "nexa/knowledge/graph.hpp"
#include "nexa/knowledge/knowledge_source.hpp"
#include "nexa/knowledge/materialization.hpp"
#include "nexa/planning/capability.hpp"
#include "nexa/planning/vocabulary.hpp"

namespace nexa::application {

using nexa::knowledge::PhysicalGraph;
using nexa::knowledge::PhysicalPart;
using nexa::knowledge::PartRole;
using nexa::knowledge::Provenance;
using nexa::planning::CompletionSlot;

/** How one declared need was met, or why it was not. */
struct SlotOutcome {
  std::string slot_id, need, basis;
  std::string filled_with;                    // the part id that meets it, or ""
  Provenance provenance = Provenance::Unknown;
  std::string how;                            // ordinary words: what happened and why
  std::string source, claim_id;               // when a licensed source proposed it
  std::string hosted_in;                      // the part completion placed this one in, when the slot said it needed one
  bool added = false;                         // true when completion put a new part into the understanding
  bool counted = false;                       // true when completion wrote how many of a part nobody had counted
  bool satisfies_gate = false;                // false for a provider default: an assumed part is not an understood one

  nexa::foundation::Json toJson() const {
    return nexa::foundation::Json{{"slot", slot_id}, {"need", need}, {"basis", basis}, {"filled_with", filled_with},
                                  {"provenance", nexa::knowledge::name(provenance)}, {"how", how}, {"source", source},
                                  {"claim_id", claim_id}, {"hosted_in", hosted_in}, {"added", added}, {"counted", counted}, {"satisfies_gate", satisfies_gate}};
  }
};

struct CompletionReport {
  std::vector<SlotOutcome> outcomes;
  int added = 0, assumed = 0, unresolved = 0, placed = 0;
  /** What a person is told, one line per thing NEXA had to do something about. */
  std::vector<std::string> lines() const {
    std::vector<std::string> out;
    for (const auto& o : outcomes) if (o.added || o.counted || o.provenance == Provenance::Unknown) out.push_back(o.how);
    return out;
  }
  nexa::foundation::Json toJson() const {
    nexa::foundation::Json a = nexa::foundation::Json::array();
    for (const auto& o : outcomes) a.push_back(o.toJson());
    return nexa::foundation::Json{{"slots", a}, {"added", added}, {"assumed", assumed}, {"unresolved", unresolved}, {"placed", placed}};
  }
};

namespace completion_detail {

namespace voc = nexa::planning::vocabulary;

inline PartRole roleFrom(const std::string& s) {
  if (s == "structural_element") return PartRole::StructuralElement;
  if (s == "opening") return PartRole::Opening;
  if (s == "circulation") return PartRole::Circulation;
  if (s == "level") return PartRole::Level;
  if (s == "space") return PartRole::Space;
  if (s == "surface") return PartRole::Surface;
  return PartRole::Unknown;
}
/** Does any word of `text` answer to the slot's default word, plural-tolerantly? */
inline bool answersTo(const std::string& text, const std::string& word) {
  if (word.empty()) return false;
  const auto have = voc::wordsOf(text), want = voc::wordsOf(word);
  // the work named by the thing names the thing: "Roofing" answers to a roof, "Flooring" to a floor (the live run of
  // 2026-10-31 12:45 named the roof "Roofing", and NEXA added a second roof beside it)
  for (const auto& w : want) for (const auto& h : have) if (voc::sameWord(w, h) || h == w + "ing" || w == h + "ing") return true;
  return false;
}
inline std::string uniqueId(const PhysicalGraph& g, std::string base) {
  // unique among parts AND systems: an answer with a "roof" system and no roof part used to get a supplied part with the
  // id "roof", which the validator refuses as one id for two things - a refusal no sentence of the person could settle
  base = voc::slugify(base);
  if (base.empty()) base = "part";
  if (!g.part(base) && !g.system(base)) return base;
  for (int i = 2; i < 100; ++i) { const std::string t = base + "_" + std::to_string(i); if (!g.part(t) && !g.system(t)) return t; }
  return base + "_x";
}

}  // namespace completion_detail

/**
 * Fills what the capability said it needs, from the strongest evidence available, and says so.
 *
 * `missing_slot_ids` comes from the capability's own gate, so completion never guesses what is missing.
 * `candidates` are what a licensed source proposes (N7A.2R: candidates, never requirements).
 * `request_words` are the person's own words.
 *
 * The graph is changed only by ADDING: parts, each with its provenance, and the placement relation for a part
 * completion itself added. Nothing existing is renamed, removed or related to anything new.
 */
inline CompletionReport complete(PhysicalGraph& g,
                                 const std::vector<CompletionSlot>& slots,
                                 const std::vector<std::string>& missing_slot_ids,
                                 const std::vector<nexa::knowledge::KnowledgeClaim>& candidates,
                                 const std::vector<std::string>& request_words) {
  namespace cd = completion_detail;
  CompletionReport report;
  std::map<std::string, std::string> filled;   // slot id -> the part that meets it, for slots that host other slots
  std::set<std::string> mine;                  // the parts completion itself put into the answer
  nexa::knowledge::classifySystems(g, [&] { std::vector<std::string> n; for (const auto& c : candidates) if (c.kind == nexa::knowledge::KnowledgeClaim::Kind::Component) n.push_back(c.a); return n; }());

  // What already meets each slot, whether or not the capability reported it missing. A need that is met can still be
  // the HOST of one that is not: when the walls are understood and only the door is absent, the door NEXA adds must
  // still go in those walls, not float.
  for (const auto& slot : slots)
    for (const auto& p : g.parts)
      if (p.provenance != Provenance::ProviderDefault && cd::answersTo(p.name + " " + p.id, slot.fills_with)) { filled[slot.id] = p.id; break; }

  for (const auto& slot : slots) {
    if (std::find(missing_slot_ids.begin(), missing_slot_ids.end(), slot.id) == missing_slot_ids.end()) continue;
    SlotOutcome o; o.slot_id = slot.id; o.need = slot.need; o.basis = slot.basis;
    const std::string word = slot.fills_with;

    // 1. the person's own sentence named it
    bool userStated = false;
    for (const auto& w : request_words) if (cd::answersTo(w, word)) userStated = true;

    // 2. a part already in the answer answers to it (the gate rejected it for another reason, so say that and stop)
    const PhysicalPart* already = nullptr;
    for (const auto& p : g.parts) if (cd::answersTo(p.name + " " + p.id, word)) { already = &p; break; }
    // A slot for circulation is answered by ANY circulation part the answer has - a lift, a ramp, a ladder - not only
    // by one named like the provider's default. Matching by name alone would add a default staircase beside a stated
    // lift and let a provider default stand next to a person's contradicting words.
    if (!already && slot.role == "circulation")
      for (const auto& p : g.parts) if (p.role == PartRole::Circulation) { already = &p; break; }
    if (already) {
      // A part NEXA only assumed under the old rule, for a need the request itself entails (a way up to a used floor):
      // the need is now worked out, so that same part is worked out by NEXA (owner ruling 2026-10-02). Understandings
      // saved before the ruling carry such a staircase; without this it would stay "assumed" and never count.
      if (slot.entailed && already->provenance == Provenance::ProviderDefault)
        for (auto& p : g.parts) if (p.id == already->id) {
          p.provenance = Provenance::Derived; p.source = "worked out by NEXA: " + slot.basis;
          o.how = "'" + p.name + "' was NEXA's assumption; it is now worked out by NEXA: " + slot.basis;
          o.filled_with = p.id; o.provenance = p.provenance; o.satisfies_gate = true; o.added = false;
          filled[slot.id] = p.id;
          break;
        }
      if (o.filled_with == already->id) { report.outcomes.push_back(o); continue; }
      o.filled_with = already->id; o.provenance = already->provenance; o.satisfies_gate = true;
      o.how = "'" + already->name + "' is already in the answer and answers to " + slot.need + "; the capability still reports the need unmet, so the reason is not a missing part";
      filled[slot.id] = already->id;
      report.outcomes.push_back(o); continue;
    }

    // 3. recovered: the model named it as a SYSTEM and the old representation had nowhere to put it
    const nexa::knowledge::PhysicalSystem* aggregate = nullptr;
    for (const auto& s : g.systems)
      if (s.materialization == nexa::knowledge::Materialization::Unmaterialized && cd::answersTo(s.name, word)) { aggregate = &s; break; }

    // 4. retrieved: a licensed source proposes it for this kind of thing
    const nexa::knowledge::KnowledgeClaim* candidate = nullptr;
    for (const auto& c : candidates)
      if (c.kind == nexa::knowledge::KnowledgeClaim::Kind::Component && cd::answersTo(c.a, word)) { candidate = &c; break; }

    if (!userStated && !aggregate && !candidate && word.empty()) {
      o.how = "nothing in the request, the answer or the sources fills " + slot.need + ", and the capability offers no default; it is left open";
      ++report.unresolved; report.outcomes.push_back(o); continue;
    }

    PhysicalPart np;
    np.id = cd::uniqueId(g, word.empty() ? slot.id : word);
    np.name = word.empty() ? slot.id : word;
    np.role = cd::roleFrom(slot.role);
    // filed with what holds it, or with the floors a way between floors joins - never simply under the first system the
    // answer listed (2026-10-02: the staircase NEXA added was listed under "Foundation" on the owner's parts card)
    std::string near;
    if (!slot.hosted_by.empty()) if (auto host = filled.find(slot.hosted_by); host != filled.end()) if (const auto* hp = g.part(host->second)) if (g.system(hp->system)) near = hp->system;
    if (near.empty() && np.role == PartRole::Circulation) for (const auto& p : g.parts) if (p.role == PartRole::Level && g.system(p.system)) { near = p.system; break; }
    if (aggregate) np.system = aggregate->id;
    else if (!near.empty()) np.system = near;
    else if (!g.systems.empty()) np.system = g.systems.front().id;

    if (userStated) {
      np.provenance = Provenance::UserStated;
      o.how = "the request itself names " + np.name + "; added as stated by the person";
      o.satisfies_gate = true;
    } else if (aggregate) {
      np.provenance = Provenance::Derived;
      o.how = "the answer names '" + aggregate->name + "' as a system of this thing and " + aggregate->note
            + ". The model did say it; the old representation had nowhere to put it, so '" + np.name + "' is recovered from the answer's own words";
      o.satisfies_gate = true;
      if (candidate) { np.source = candidate->source; np.claim_id = candidate->claim_id; o.source = candidate->source; o.claim_id = candidate->claim_id;
                       o.how += ", and " + candidate->source + " also lists it for this kind of thing"; }
    } else if (candidate) {
      np.provenance = Provenance::RetrievedReference; np.source = candidate->source; np.claim_id = candidate->claim_id;
      o.source = candidate->source; o.claim_id = candidate->claim_id;
      o.satisfies_gate = true;
      o.how = candidate->source + " lists '" + candidate->a + "' as a component of this kind of thing (" + candidate->claim_id + "); added as retrieved, not as a requirement";
    } else if (slot.entailed) {
      // the need follows from the request itself (a used upper floor must be reachable): NEXA's own reasoning, said so
      np.provenance = Provenance::Derived;
      np.source = "worked out by NEXA: " + slot.basis;
      o.satisfies_gate = true;
      o.how = "worked out by NEXA: " + slot.basis + "; added '" + np.name + "'";
    } else {
      np.provenance = Provenance::ProviderDefault;
      o.satisfies_gate = false;
      o.how = "nothing in the request, the answer or the sources fills " + slot.need
            + ", so NEXA assumed its default '" + np.name + "'. This is NEXA's assumption, it does not count as understood, and the gate still reports the need unmet";
      ++report.assumed;
    }
    np.added_by_nexa = !userStated;   // the person's own word is not NEXA's assumption (2026-10-22)
    o.filled_with = np.id; o.provenance = np.provenance; o.added = true;
    if (np.provenance != Provenance::ProviderDefault) ++report.added;
    filled[slot.id] = np.id; mine.insert(np.id);
    // A part NEXA adds has to be SOMEWHERE. When the slot says what must hold it and that thing is present, completion
    // places it and says so. The relation is NEXA's own (`derived`), it is only ever made between parts completion
    // itself added, and it is never asserted between two parts the answer already had - those are the model's to state.
    if (!slot.hosted_by.empty()) {
      auto host = filled.find(slot.hosted_by);
      if (host != filled.end() && (mine.count(np.id) || mine.count(host->second))) {
        nexa::knowledge::PhysicalRelation rel;
        rel.from = np.id; rel.to = host->second; rel.type = nexa::knowledge::RelationType::OpensThrough;
        rel.provenance = Provenance::Derived;
        rel.note = "NEXA added '" + np.name + "' and placed it in '" + host->second + "'; the answer did not say where it goes";
        g.relationships.push_back(rel);
        np.parent = host->second;
        o.hosted_in = host->second; ++report.placed;
        o.how += ", and placed in '" + host->second + "' because " + slot.id + " must be held by " + slot.hosted_by;
      }
    }
    // A part NEXA adds to carry something carries it (2026-10-23, the owner's run of 14:19). When the slot says it carries
    // the lowest part of a role, that part is found, then what already rests on it is followed down to the part nothing
    // carries, and NEXA's part goes under that one. The relation is NEXA's own (`derived`), made only because NEXA added
    // this part; what the answer itself says carries what is kept as it is.
    if (!slot.carries.empty() && mine.count(np.id)) {
      using nexa::knowledge::RelationType;
      auto said = [&](const std::string& a, RelationType t, const std::string& b) {
        return std::any_of(g.relationships.begin(), g.relationships.end(), [&](const nexa::knowledge::PhysicalRelation& r) { return r.from == a && r.to == b && r.type == t; });
      };
      const PartRole carriedRole = cd::roleFrom(slot.carries);
      std::vector<std::string> ofRole;
      for (const auto& p : g.parts) if (p.role == carriedRole) ofRole.push_back(p.id);
      // the lowest: the one that stands above none of the others
      std::string lowest;
      for (const auto& id : ofRole)
        if (std::none_of(ofRole.begin(), ofRole.end(), [&](const std::string& other) { return other != id && (said(id, RelationType::Above, other) || said(other, RelationType::Below, id)); })) { lowest = id; break; }
      // then down what carries it, to the part nothing carries
      std::string bottom = lowest;
      for (int guard = 0; !bottom.empty() && guard < 16; ++guard) {
        std::string under;
        for (const auto& r : g.relationships) if (r.type == RelationType::Supports && r.to == bottom && r.from != bottom) { under = r.from; break; }
        if (under.empty()) break;
        bottom = under;
      }
      if (!bottom.empty() && bottom != np.id) {
        nexa::knowledge::PhysicalRelation rel;
        rel.from = np.id; rel.to = bottom; rel.type = nexa::knowledge::RelationType::Supports;
        rel.provenance = Provenance::Derived;
        rel.note = "NEXA added '" + np.name + "' to carry what stands above it; the answer did not say what it carries";
        g.relationships.push_back(rel);
        o.how += ", under '" + bottom + "', which it carries";
      }
    }
    // A part NEXA adds to stand over something stands over it (2026-10-31, the live run of 12:45: the roof NEXA added for
    // an answer with no roof word stood related to nothing, the understanding failed its own isolated-part check, and the
    // house was refused with "Where is the roof?"). When the slot says what role it stands over, the topmost part of that
    // role is found - the one none of the others is above - and NEXA's part goes above it. The relation is NEXA's own
    // (`derived`), made only because NEXA added this part.
    if (!slot.above.empty() && mine.count(np.id)) {
      using nexa::knowledge::RelationType;
      auto said = [&](const std::string& a, RelationType t, const std::string& b) {
        return std::any_of(g.relationships.begin(), g.relationships.end(), [&](const nexa::knowledge::PhysicalRelation& r) { return r.from == a && r.to == b && r.type == t; });
      };
      const PartRole overRole = cd::roleFrom(slot.above);
      std::vector<std::string> ofRole;
      for (const auto& p : g.parts) if (p.role == overRole) ofRole.push_back(p.id);
      std::string top;
      for (const auto& id : ofRole)
        if (std::none_of(ofRole.begin(), ofRole.end(), [&](const std::string& other) { return other != id && (said(other, RelationType::Above, id) || said(id, RelationType::Below, other)); })) { top = id; break; }
      if (!top.empty() && top != np.id) {
        nexa::knowledge::PhysicalRelation rel;
        rel.from = np.id; rel.to = top; rel.type = RelationType::Above;
        rel.provenance = Provenance::Derived;
        rel.note = "NEXA added '" + np.name + "' over what stands highest; the answer did not say what it covers";
        g.relationships.push_back(rel);
        o.how += ", over '" + top + "', which it covers";
      }
    }
    g.parts.push_back(np);
    if (aggregate) for (auto& s : g.systems) if (s.id == aggregate->id) { s.materialization = nexa::knowledge::Materialization::Materialized; s.materialised_by.push_back(np.id); }
    report.outcomes.push_back(o);
  }
  return report;
}

/**
 * Occupied spaces of a kind the person's brief asks for, and how many (2026-10-30, the owner's direction of 12:10:
 * gather, keep as relations, decide). The answer's spaces that answer to the kind by one of its names are counted.
 *   - Too few: one such space whose number nobody stated takes the person's number; otherwise a space is added, named by
 *     the person's word for the kind, with as many as are missing.
 *   - Too many: spaces only the model named, and named by the kind's own word, are taken out from the last, or their
 *     number lowered - never one the person named, and never one another part hangs in.
 * Provenance Derived: the person gave the number, through what a word means; never the parts or their names. Any kind of
 * space: the kind, its names and the number are the demand's data.
 */
inline void completeSpaces(PhysicalGraph& g, const nexa::planning::CompletionDemand& d, CompletionReport& report) {
  namespace voc = nexa::planning::vocabulary;
  auto answers = [&](const PhysicalPart& p) { return p.role == PartRole::Space && voc::holdsAny(p.name + " " + p.id, d.names); };
  auto many = [](const std::string& kind, int n) { return std::to_string(n) + " " + kind + (n != 1 && !kind.empty() && kind.back() != 's' ? "s" : ""); };
  int have = 0; std::vector<std::string> ids;
  for (const auto& p : g.parts) if (answers(p)) { have += std::max(1, p.count); ids.push_back(p.id); }
  if (have == d.required || d.required < 1) return;
  SlotOutcome o;
  o.slot_id = d.slot_id; o.need = d.need; o.basis = d.basis; o.source = d.source_constraint_id;
  o.provenance = Provenance::Derived; o.satisfies_gate = true; o.counted = true;
  const std::string asked = many(d.fills_with, d.required) + ", as you asked (" + d.basis + ")";
  // the person's own word since the brief is newer than the brief's count (2026-10-30, the owner's journey: "add a bedroom"
  // on a brief of 3 bedrooms took out the model's Bedroom 3 to keep 3): a room of this kind they added, or one they took
  // away, keeps the number they made, and that is said
  const bool personAdded = std::any_of(g.parts.begin(), g.parts.end(), [&](const PhysicalPart& p) { return answers(p) && p.provenance == Provenance::UserStated; });
  const bool personTookOne = std::any_of(g.taken_away.begin(), g.taken_away.end(), [&](const nexa::knowledge::TakenAway& t) { return answers(t.part); });
  if ((have > d.required && personAdded) || (have < d.required && personTookOne)) {
    o.how = asked + ": there are " + std::to_string(have) + " now, by your own words since, so NEXA keeps " + (have == 1 ? "it" : "them");
    report.outcomes.push_back(o);
    return;
  }
  if (have < d.required) {
    const int missing = d.required - have;
    PhysicalPart* only = nullptr;
    if (ids.size() == 1) for (auto& p : g.parts) if (p.id == ids.front() && p.provenance != Provenance::UserStated && !p.count_stated) only = &p;
    if (only) {
      only->count += missing; only->count_stated = true;
      o.filled_with = only->id;
      o.how = asked + ": the answer had " + std::to_string(have) + " (" + only->name + "); NEXA made it " + std::to_string(d.required);
    } else {
      PhysicalPart np;
      std::string name = d.fills_with; if (!name.empty()) name[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(name[0])));
      if (have > 0) name += " " + std::to_string(have + 1);
      np.name = name; np.id = completion_detail::uniqueId(g, name); np.role = PartRole::Space; np.count = missing; np.count_stated = true;
      np.provenance = Provenance::Derived; np.source = "from your words: " + d.basis;
      // listed with the spaces the answer has, else under the first system
      for (const auto& p : g.parts) if (p.role == PartRole::Space && !p.system.empty()) { np.system = p.system; break; }
      if (np.system.empty() && !g.systems.empty()) np.system = g.systems.front().id;
      // Where it hangs (2026-10-30, checkpoint D: a kind of room the answer did not have - the owner's "separate toilet",
      // "store beside kitchen" - was added connected to nothing, and the whole house was refused for it). On the only storey
      // there is, when there is one: a storey contains its spaces (bot:Storey, the vocabulary's source). Otherwise where the
      // answer hangs its own rooms that stand in no other room, so the layout chooses its floor as it does theirs. Said.
      std::vector<std::string> levels; for (const auto& p : g.parts) if (p.role == PartRole::Level) levels.push_back(p.id);
      if (levels.size() == 1) np.parent = levels.front();
      else
        for (const auto& p : g.parts) {
          const PhysicalPart* holder = p.role == PartRole::Space ? g.part(p.parent) : nullptr;
          if (holder && holder->role != PartRole::Space) { np.parent = holder->id; break; }
        }
      const PhysicalPart* hung = g.part(np.parent);
      const std::string where = !hung ? std::string() : hung->role == PartRole::Level ? (levels.size() == 1 ? " on the " + hung->name + ", the only floor" : " on the " + hung->name)
                                                                                     : " with the answer's own rooms, under the " + hung->name;
      g.parts.push_back(np);
      o.filled_with = np.id; o.added = true; ++report.added;
      o.how = asked + ": the answer had " + std::to_string(have) + "; NEXA added " + (missing == 1 ? "'" + np.name + "'" : many(d.fills_with, missing) + " as '" + np.name + "'") + where;
    }
    report.outcomes.push_back(o);
    return;
  }
  // too many: what only the model named as a plain copy of the kind ("Bedroom 4": the kind's own words and a number), the
  // last first; a room named as one of its own ("Master Bedroom", "Dining Hall") stays, and so does one another part
  // hangs in
  auto plainCopy = [&](const PhysicalPart& p) {
    // the kind's words with a number, apart or run on ("Bedroom 4", "Bedroom4" - the live answer of 2026-10-31 04:59)
    std::vector<std::string> words;
    for (auto w : voc::wordsOf(p.name)) {
      while (!w.empty() && std::isdigit(static_cast<unsigned char>(w.back()))) w.pop_back();
      if (!w.empty()) words.push_back(w);
    }
    const auto kind = voc::wordsOf(d.fills_with);
    if (words.size() != kind.size()) return false;
    for (std::size_t i = 0; i < words.size(); ++i) if (!voc::sameWord(words[i], kind[i])) return false;
    return true;
  };
  // a room NEXA itself added for the person's number before ("from your words: ..."), when the answer's own rooms now
  // answer to the kind (2026-10-31: the model's "Bedroom1" to "Bedroom3" read as no bedrooms until then, so an
  // understanding saved before held NEXA's Bedroom for three beside them): taken out or counted fewer first
  auto nexasOwn = [&](const PhysicalPart& p) { return p.provenance == Provenance::Derived && p.source.rfind("from your words: ", 0) == 0; };
  int extra = have - d.required;
  std::vector<std::string> lowered, removed;
  auto settle = [&](bool own) {
    for (auto it = ids.rbegin(); it != ids.rend() && extra > 0; ++it) {
      PhysicalPart* p = nullptr; for (auto& q : g.parts) if (q.id == *it) p = &q;
      if (!p || nexasOwn(*p) != own) continue;
      if (!own && (p->provenance == Provenance::UserStated || p->count_stated || !plainCopy(*p))) continue;
      const bool holdsOthers = std::any_of(g.parts.begin(), g.parts.end(), [&](const PhysicalPart& c) { return c.parent == p->id; });
      const int count = std::max(1, p->count);
      if (holdsOthers || count > extra) {
        if (count > 1) { const int by = std::min(extra, count - 1); p->count -= by; extra -= by; lowered.push_back(p->name); }
        continue;
      }
      const std::string id = p->id, name = p->name;
      g.relationships.erase(std::remove_if(g.relationships.begin(), g.relationships.end(), [&](const nexa::knowledge::PhysicalRelation& r) { return r.from == id || r.to == id; }), g.relationships.end());
      g.dimensions.erase(std::remove_if(g.dimensions.begin(), g.dimensions.end(), [&](const nexa::knowledge::PhysicalDimension& x) { return x.part == id; }), g.dimensions.end());
      g.behaviours.erase(std::remove_if(g.behaviours.begin(), g.behaviours.end(), [&](const nexa::knowledge::PhysicalBehaviour& b) { return b.part == id; }), g.behaviours.end());
      for (auto& s : g.systems) s.materialised_by.erase(std::remove(s.materialised_by.begin(), s.materialised_by.end(), id), s.materialised_by.end());
      g.parts.erase(std::remove_if(g.parts.begin(), g.parts.end(), [&](const PhysicalPart& q) { return q.id == id; }), g.parts.end());
      removed.push_back(name); extra -= count;
    }
  };
  settle(true);
  settle(false);
  std::string done;
  if (!removed.empty()) { done += "NEXA took out "; for (std::size_t i = 0; i < removed.size(); ++i) done += (i ? ", " : "") + std::string("'") + removed[i] + "'"; }
  if (!lowered.empty()) { done += std::string(done.empty() ? "NEXA" : ", and") + " counted fewer of "; for (std::size_t i = 0; i < lowered.size(); ++i) done += (i ? ", " : "") + std::string("'") + lowered[i] + "'"; }
  o.how = asked + ": the answer had " + std::to_string(have) + (done.empty() ? std::string() : "; " + done)
        + (extra > 0 ? "; " + std::to_string(extra) + " more stay as named, because each has a name of its own, you named it, or other parts are in it" : std::string());
  report.outcomes.push_back(o);
}

/**
 * Resolve the repeated needs a provider declared for THIS request - today, the stacked levels.
 *
 * Two things happen here, in this order, and the order matters.
 *
 * 1. An aggregate is normalised. A model may answer one part called "Floors" with count 2 and the role level. A
 *    construction level is an individually identifiable instance: one thing cannot be two storeys. So the aggregate
 *    is split into instances before anything is counted, otherwise one aggregate plus one added level reads as two
 *    and a two-storey request quietly becomes three.
 *
 * 2. What is still missing is created, one instance per index, each with its own outcome record.
 *
 * Provenance is `Derived`, never `UserStated`. The person stated a COUNT; they did not state these parts, their
 * names or the order they stand in. Those are NEXA's deterministic derivations FROM a user-stated count, and each
 * instance records the constraint it came from. A derivation from an explicit request may satisfy the gate - that is
 * what makes it different from a provider's guess - but it must never be described as the person's own words.
 */
inline void completeDemands(PhysicalGraph& g, const std::vector<nexa::planning::CompletionDemand>& demands, CompletionReport& report) {
  using nexa::knowledge::PhysicalPart;
  using nexa::knowledge::Provenance;
  for (const auto& d : demands) {
    // A count nobody stated, settled by the capability's convention (2026-10-02). The part keeps its own provenance and
    // stays unstated, so a person's number replaces it the moment one is said; only the number is written, with why.
    if (!d.part_id.empty()) {
      for (auto& p : g.parts) {
        if (p.id != d.part_id || p.count_stated || p.count > 1 || p.count == d.required || d.required < 1) continue;
        p.count = d.required;
        SlotOutcome o;
        o.slot_id = d.slot_id; o.need = d.need; o.basis = d.basis; o.filled_with = p.id; o.source = d.source_constraint_id;
        o.provenance = Provenance::Derived; o.counted = true; o.satisfies_gate = true;
        o.how = std::to_string(p.count) + " of the " + p.name + ": " + d.basis + ". Say how many you want and NEXA builds that many.";
        report.outcomes.push_back(o);
      }
      continue;
    }
    if (d.role == "space") { completeSpaces(g, d, report); continue; }
    if (d.role != "level") continue;   // the other repeated need of instances any capability declares today
    const auto role = completion_detail::roleFrom(d.role);

    // ---- 1. normalise an aggregate into instances
    for (std::size_t i = 0; i < g.parts.size(); ++i) {
      if (g.parts[i].role != role || g.parts[i].count <= 1) continue;
      const PhysicalPart aggregate = g.parts[i];
      const int n = aggregate.count;
      g.parts.erase(g.parts.begin() + static_cast<long>(i));
      for (int k = 0; k < n; ++k) {
        PhysicalPart inst = aggregate;
        inst.count = 1;
        inst.name = aggregate.name + " " + std::to_string(k + 1);
        inst.id = completion_detail::uniqueId(g, inst.name);
        inst.provenance = Provenance::Derived;
        inst.source = "normalised from '" + aggregate.name + "'";
        g.parts.push_back(inst);
      }
      SlotOutcome o;
      o.slot_id = d.slot_id + "#aggregate";
      o.need = d.need; o.basis = d.basis;
      o.provenance = Provenance::Derived;
      o.how = "'" + aggregate.name + "' was one part standing for " + std::to_string(n) + " levels; a construction level "
              "is an individually identifiable instance, so it was separated into " + std::to_string(n) + " of them";
      o.satisfies_gate = true;
      report.outcomes.push_back(o);
      break;   // one aggregate per demand; a second would be a contradiction, not a normalisation
    }

    // ---- 2. create what is still missing
    int have = 0; for (const auto& p : g.parts) if (p.role == role) ++have;
    // the system the storeys already stand in (the model's own floor part), so the one NEXA adds is listed with them,
    // not under the first system (2026-10-15: "Level 2" under Foundation); the first system when there is none yet
    std::string system = g.systems.empty() ? std::string() : g.systems.front().id;
    for (const auto& p : g.parts) if (p.role == role && !p.system.empty()) { system = p.system; break; }
    for (int k = have; k < d.required; ++k) {
      PhysicalPart np;
      // the person's own word for this level when they gave one; otherwise the storey's plain name by its place from the
      // ground ("First Floor" for the one above the model's single floor), unless a storey already carries that name;
      // then the provider's, numbered
      const bool named = k < static_cast<int>(d.names.size());
      std::string plain = nexa::planning::vocabulary::storeyNameFor(k);
      for (const auto& p : g.parts) if (p.role == role && nexa::planning::vocabulary::wordsOf(p.name) == nexa::planning::vocabulary::wordsOf(plain)) { plain.clear(); break; }
      np.name = named ? d.names[static_cast<std::size_t>(k)] : !plain.empty() ? plain : (d.fills_with.empty() ? "level" : d.fills_with) + " " + std::to_string(k + 1);
      np.id = completion_detail::uniqueId(g, np.name);
      np.role = role;
      np.system = system;
      np.count = 1;
      np.provenance = Provenance::Derived;
      // a number nobody stated (2026-10-29: rooms and no floor): the part is NEXA's own working, said with its reason in
      // the account after the build (assumptions_account.hpp reads "worked out by NEXA" and added_by_nexa)
      np.source = d.assumed ? "worked out by NEXA: " + d.basis : d.source_constraint_id;
      np.added_by_nexa = d.assumed;
      g.parts.push_back(np);

      SlotOutcome o;
      o.slot_id = d.slot_id + "#" + std::to_string(k);
      o.need = d.need; o.basis = d.basis;
      o.filled_with = np.id;
      o.provenance = Provenance::Derived;
      o.added = true;
      o.satisfies_gate = true;   // derived from a count the person stated, or worked out from what the answer names; never guessed
      o.source = d.source_constraint_id;
      // a number of floors a word of the brief means (2026-10-30: "duplex", as a source defines it) is said as that, never
      // as a count the person stated
      const bool fromBrief = d.source_constraint_id == "request.brief.level_count";
      o.how = d.assumed
            ? "worked out by NEXA: " + d.basis + "; added '" + np.name + "' (" + d.source_constraint_id + ")"
            : fromBrief
            ? "level " + std::to_string(k + 1) + " of " + std::to_string(d.required) + ": " + d.basis + "; " + (!plain.empty() ? "named by its place from the ground" : "named by " + std::string("provider policy"))
              + ". To have another number of floors, ask anew saying how many."
            : "level " + std::to_string(k + 1) + " of " + std::to_string(d.required) + " derived from the count the request states ("
              + d.source_constraint_id + "); " + (named ? "named by the request" : !plain.empty() ? "named by its place from the ground" : "named by " + std::string("provider policy"))
              + ". The person stated how many, not which parts or what they are called.";
      report.outcomes.push_back(o);
      ++report.added;
    }
  }
}

}  // namespace nexa::application
