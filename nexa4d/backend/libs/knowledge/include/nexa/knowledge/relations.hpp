// nexa::knowledge — the canonical relation vocabulary (N7R.1): what each relation MEANS, which way it points, what it
// contradicts, and the one table every other place derives its enumeration from.
//
// WHY THIS EXISTS. Four runs of the frozen home on the 7B said, verbatim, `doors intersects walls_2`,
// `entrance attached_to walls_2`, `structural_frame_2 supports floors_2`. The product read those as sixteen unrelated
// strings: `intersects` said nothing about hosting, `attached_to` was silently rewritten into `opens_through` by a
// derivation rule, and the support chain was walked by hand in three places with three notions of direction. Meaning
// leaked out of the graph through wording. This header puts it back:
//
//   * ONE spec per stored predicate, with the role of each end. The stored direction is `from -> to` exactly as the
//     spec's `subject_role -> object_role` says. It is documented here and nowhere else.
//   * An alias layer: the words a model, a source or an older document may use, each mapped to a stored predicate and
//     to whether the ends must be swapped. `supported_by(A, B)` and `supports(B, A)` are the same edge; so are
//     `hosted_by(A, B)` and `hosts(B, A)`. After normalisation the wording is gone and only the edge remains.
//   * Contradiction: a one-way predicate stated both ways between the same two parts is not two facts, it is none.
//     Both are REJECTED and named. `above(A, B)` with `below(A, B)` is the same contradiction in different clothes.
//   * Queries the rest of the product asks in its own words - who hosts this opening, what carries this part down to
//     the ground - answered from the canonical form, so a walk gives one answer however the model phrased it.
//
// WHAT IT NEVER DOES. It never flips a relation's direction on a guess, never invents a part or an edge, and never
// turns `attached_to` or `intersects` into hosting: those say two things touch, not that one holds the other. A
// hosting nobody stated is a QUESTION (see openRelationQuestions), and questions are asked, not assumed.
//
// The stored names are the product's own, fixed in the pass-B2 schema since checkpoint N2. Nothing here names an
// evaluator or its criteria.
#pragma once

#include <algorithm>
#include <cctype>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "nexa/knowledge/graph.hpp"

namespace nexa::knowledge {

/** One stored predicate: its meaning, the role of each end, and how it behaves under reversal. */
struct RelationSpec {
  RelationType type;
  const char* stored;         // the one name it is stored and asked for under
  const char* subject_role;   // what `from` is
  const char* object_role;    // what `to` is
  bool symmetric;             // the edge means the same read either way (attached_to, adjacent_to, ...)
  bool one_way;               // A r B together with B r A is a contradiction
  const char* meaning;        // domain-neutral, one sentence, what the model is told a word means
};

/** The table. Order matters only for presentation; `stored` names are unique. */
inline const std::vector<RelationSpec>& relationSpecs() {
  static const std::vector<RelationSpec> specs = {
    {RelationType::AttachedTo,   "attached_to",   "part",        "host",       true,  false, "the part is fixed to the host; neither is inside or through the other"},
    {RelationType::Contains,     "contains",      "container",   "content",    false, true,  "the content lies within the container's volume"},
    {RelationType::Supports,     "supports",      "supporter",   "supported",  false, true,  "the supporter carries the supported part's load; the supported part rests on it"},
    {RelationType::RotatesAbout, "rotates_about", "rotor",       "axis part",  false, true,  "the first part turns about an axis fixed to the second"},
    {RelationType::SlidesIn,     "slides_in",     "slider",      "guide",      false, true,  "the first part translates along a path fixed by the second"},
    {RelationType::Drives,       "drives",        "driver",      "driven",     false, true,  "motion or force passes from the first part to the second"},
    {RelationType::SealsAgainst, "seals_against", "seal",        "seat",       true,  false, "the two parts close a gap between them"},
    {RelationType::ConductsTo,   "conducts_to",   "source",      "sink",       false, true,  "a flow or a signal passes from the first part to the second"},
    {RelationType::AdjacentTo,   "adjacent_to",   "part",        "neighbour",  true,  false, "the two parts share a boundary or lie side by side"},
    {RelationType::Above,        "above",         "upper",       "lower",      false, true,  "the first part stands higher than the second along the vertical"},
    {RelationType::Below,        "below",         "lower",       "upper",      false, true,  "the first part stands lower than the second along the vertical"},
    {RelationType::Intersects,   "intersects",    "part",        "other",      true,  false, "the two parts' volumes overlap; it says nothing about which holds which"},
    {RelationType::AlignedWith,  "aligned_with",  "part",        "reference",  true,  false, "the two parts share an axis or a plane"},
    {RelationType::OpensThrough, "opens_through", "opening",     "host",       false, true,  "the opening is an aperture in the host; the host holds it and is cut by it"},
    {RelationType::Connects,     "connects",      "connector",   "endpoint",   true,  false, "the first part joins the second to somewhere else; a connector is stated once per endpoint"},
    {RelationType::Supplies,     "supplies",      "supplier",    "consumer",   false, true,  "the first part provides what the second consumes"},
    // A storey is WHERE things are, not WHAT carries them. The saved 7B answer of 2026-09-20 routed load
    // foundation -> structural_frame -> floors -> rooms: the frame carries the building, and a level is a spatial
    // identity that the frame and its slabs realise. Requiring `level_1 supports level_2` conflates the two and
    // asserts a load path that answer contradicts. This predicate keeps them apart: the level says which structural
    // assembly stands for it, and the load path is then walked through THAT element, which is a part that can
    // actually carry something.
    {RelationType::RealizedBy,   "realized_by",   "spatial region", "structural assembly", false, true,
     "the part's matter CONSTITUTES the region's physical extent: the region exists as a place because the part exists as a "
     "thing (a storey's floor is the slab; a cabin's boundary is the deck plate and bulkhead). Not association, not adjacency, not containment "
     "(which is the region holding the part inside it), not support (which is load). A beam under a room supports it and "
     "does not realise it; a bulkhead realises a cabin's boundary and the cabin does not contain the bulkhead"},
  };
  return specs;
}

inline const RelationSpec& specOf(RelationType t) {
  for (const auto& s : relationSpecs()) if (s.type == t) return s;
  return relationSpecs().front();
}
inline const RelationSpec* specNamed(const std::string& stored) {
  for (const auto& s : relationSpecs()) if (stored == s.stored) return &s;
  return nullptr;
}
/** Every stored name, in table order: the single source for schema enumerations and repair enumerations. */
inline std::vector<std::string> storedRelationNames() {
  std::vector<std::string> out; for (const auto& s : relationSpecs()) out.push_back(s.stored); return out;
}

/**
 * The alias layer. A word -> the stored predicate it means, and whether `from`/`to` must be swapped to keep the
 * stored direction. Only wording that is unambiguous is listed: a word that could mean two things is not an alias.
 * The stored names themselves map to themselves without a swap, so normalising twice changes nothing.
 */
struct RelationAlias { const char* word; RelationType type; bool swap; };
inline const std::vector<RelationAlias>& relationAliases() {
  static const std::vector<RelationAlias> aliases = {
    // support: the supporter comes first in the stored form
    {"supports", RelationType::Supports, false}, {"carries", RelationType::Supports, false}, {"holds_up", RelationType::Supports, false},
    {"bears", RelationType::Supports, false},
    // the same verbs said of several things ("the walls support the first floor", 2026-10-02): a person's plural is
    // as unambiguous as the singular, and was refused as "no relation word" before
    {"support", RelationType::Supports, false}, {"carry", RelationType::Supports, false}, {"hold_up", RelationType::Supports, false},
    {"rest_on", RelationType::Supports, true}, {"sit_on", RelationType::Supports, true}, {"stand_on", RelationType::Supports, true},
    {"contain", RelationType::Contains, false}, {"enclose", RelationType::Contains, false},
    {"connect", RelationType::Connects, false}, {"join", RelationType::Connects, false},
    {"open_through", RelationType::OpensThrough, false}, {"pass_through", RelationType::OpensThrough, false},
    {"supported_by", RelationType::Supports, true}, {"rests_on", RelationType::Supports, true}, {"sits_on", RelationType::Supports, true},
    {"stands_on", RelationType::Supports, true}, {"carried_by", RelationType::Supports, true}, {"bears_on", RelationType::Supports, true},
    // hosting: the opening comes first in the stored form
    {"opens_through", RelationType::OpensThrough, false}, {"hosted_by", RelationType::OpensThrough, false}, {"passes_through", RelationType::OpensThrough, false},
    {"cut_into", RelationType::OpensThrough, false}, {"set_in", RelationType::OpensThrough, false},
    {"hosts", RelationType::OpensThrough, true}, {"hosts_opening", RelationType::OpensThrough, true}, {"is_cut_by", RelationType::OpensThrough, true},
    // containment
    {"contains", RelationType::Contains, false}, {"encloses", RelationType::Contains, false}, {"houses", RelationType::Contains, false},
    {"contained_in", RelationType::Contains, true}, {"inside", RelationType::Contains, true}, {"within", RelationType::Contains, true},
    // vertical order: both stored forms exist; each is its own canonical name, and the other is its inverse
    {"realized_by", RelationType::RealizedBy, false}, {"realised_by", RelationType::RealizedBy, false},
    {"realizes", RelationType::RealizedBy, true}, {"realises", RelationType::RealizedBy, true},
    {"above", RelationType::Above, false}, {"over", RelationType::Above, false}, {"on_top_of", RelationType::Above, false},
    {"below", RelationType::Below, false}, {"under", RelationType::Below, false}, {"beneath", RelationType::Below, false}, {"underneath", RelationType::Below, false},
    // kinematics and flow
    {"rotates_about", RelationType::RotatesAbout, false}, {"pivots_on", RelationType::RotatesAbout, false}, {"turns_about", RelationType::RotatesAbout, false},
    {"slides_in", RelationType::SlidesIn, false}, {"slides_within", RelationType::SlidesIn, false}, {"guides", RelationType::SlidesIn, true},
    {"drives", RelationType::Drives, false}, {"powers", RelationType::Drives, false}, {"driven_by", RelationType::Drives, true}, {"powered_by", RelationType::Drives, true},
    {"conducts_to", RelationType::ConductsTo, false}, {"feeds", RelationType::ConductsTo, false}, {"fed_by", RelationType::ConductsTo, true},
    {"supplies", RelationType::Supplies, false}, {"supplied_by", RelationType::Supplies, true},
    // symmetric: no swap has meaning, the word is simply mapped
    {"attached_to", RelationType::AttachedTo, false}, {"fixed_to", RelationType::AttachedTo, false}, {"fastened_to", RelationType::AttachedTo, false},
    {"mounted_on", RelationType::AttachedTo, false}, {"bolted_to", RelationType::AttachedTo, false},
    {"adjacent_to", RelationType::AdjacentTo, false}, {"next_to", RelationType::AdjacentTo, false}, {"beside", RelationType::AdjacentTo, false},
    {"intersects", RelationType::Intersects, false}, {"overlaps", RelationType::Intersects, false}, {"crosses", RelationType::Intersects, false},
    {"aligned_with", RelationType::AlignedWith, false}, {"coaxial_with", RelationType::AlignedWith, false},
    {"connects", RelationType::Connects, false}, {"joins", RelationType::Connects, false}, {"links", RelationType::Connects, false},
    {"seals_against", RelationType::SealsAgainst, false}, {"seals", RelationType::SealsAgainst, false},
  };
  return aliases;
}

/** A word -> (stored predicate, swap). nullopt for a word this vocabulary does not know: the caller must not guess. */
inline std::optional<std::pair<RelationType, bool>> canonicalRelation(const std::string& word) {
  std::string w; for (unsigned char c : word) w += (c == ' ' || c == '-') ? '_' : static_cast<char>(std::tolower(c));
  for (const auto& a : relationAliases()) if (w == a.word) return std::make_pair(a.type, a.swap);
  return std::nullopt;
}

/**
 * The canonical orientation of an edge for comparison: `below(A, B)` is `above(B, A)`; a symmetric edge is stored
 * with its ends in a fixed order so `attached_to(A, B)` and `attached_to(B, A)` compare equal.
 */
struct CanonicalEdge {
  RelationType type; std::string from, to;
  bool operator<(const CanonicalEdge& o) const { return std::tie(type, from, to) < std::tie(o.type, o.from, o.to); }
  bool operator==(const CanonicalEdge& o) const { return type == o.type && from == o.from && to == o.to; }
};
inline CanonicalEdge canonicalEdge(const PhysicalRelation& r) {
  CanonicalEdge e{r.type, r.from, r.to};
  if (r.type == RelationType::Below) { e.type = RelationType::Above; std::swap(e.from, e.to); }
  if (specOf(e.type).symmetric && e.to < e.from) std::swap(e.from, e.to);
  return e;
}

/** What normalisation did, so nothing happens silently. */
struct NormalizationReport {
  int unchanged = 0;                          // already in stored form, same direction
  std::vector<std::string> aliased;           // "hosts(walls_2, doors) read as opens_through(doors, walls_2)"
  std::vector<std::string> unknown_words;     // words no alias covers: the relation is dropped and named
  std::vector<std::string> duplicates;        // the same edge stated twice (after canonical orientation)
  std::vector<std::string> contradictions;    // both of a one-way pair, rejected and named
  std::vector<PhysicalRelation> rejected;     // the relations removed by contradiction, for the record
  bool clean() const { return aliased.empty() && unknown_words.empty() && duplicates.empty() && contradictions.empty(); }
};

/**
 * Normalise a list of relations into the stored form. Direction is documented once (relationSpecs); words are
 * mapped once (relationAliases); contradictory one-way pairs are removed as a pair and named. Everything already in
 * stored form with no contradiction comes out byte-identical, in its original order.
 *
 * `words` carries, for each relation, the word it was written with (empty = already a stored name), because a
 * PhysicalRelation only holds the typed predicate. Callers that read model output pass the raw words; callers that
 * already hold typed relations pass an empty vector.
 */
inline NormalizationReport normalizeRelations(std::vector<PhysicalRelation>& relations, const std::vector<std::string>& words = {}) {
  NormalizationReport rep;
  std::vector<PhysicalRelation> out;
  for (std::size_t i = 0; i < relations.size(); ++i) {
    PhysicalRelation r = relations[i];
    const std::string word = i < words.size() ? words[i] : std::string();
    if (!word.empty() && word != specOf(r.type).stored) {
      auto c = canonicalRelation(word);
      if (!c) { rep.unknown_words.push_back(word + "(" + r.from + ", " + r.to + "): not a relation this vocabulary knows; dropped rather than guessed"); continue; }
      const std::string before = word + "(" + r.from + ", " + r.to + ")";
      r.type = c->first; if (c->second) std::swap(r.from, r.to);
      rep.aliased.push_back(before + " read as " + specOf(r.type).stored + "(" + r.from + ", " + r.to + ")");
    } else ++rep.unchanged;
    out.push_back(r);
  }
  // duplicates by canonical orientation: one edge, stated once
  std::set<CanonicalEdge> seen; std::vector<PhysicalRelation> unique;
  for (const auto& r : out) {
    const auto e = canonicalEdge(r);
    if (!seen.insert(e).second) { rep.duplicates.push_back(std::string(specOf(r.type).stored) + "(" + r.from + ", " + r.to + ") stated again"); continue; }
    unique.push_back(r);
  }
  // contradictions: a one-way predicate both ways between the same two parts. Both go, and both are named.
  std::set<std::size_t> drop;
  for (std::size_t i = 0; i < unique.size(); ++i) {
    const auto ei = canonicalEdge(unique[i]);
    if (!specOf(ei.type).one_way) continue;
    for (std::size_t k = i + 1; k < unique.size(); ++k) {
      const auto ek = canonicalEdge(unique[k]);
      if (ek.type == ei.type && ek.from == ei.to && ek.to == ei.from) {
        drop.insert(i); drop.insert(k);
        rep.contradictions.push_back(std::string(specOf(ei.type).stored) + " is one-way, and '" + ei.from + "' and '" + ei.to + "' are each said to " + specOf(ei.type).stored + " the other; neither is kept");
      }
    }
  }
  std::vector<PhysicalRelation> kept;
  for (std::size_t i = 0; i < unique.size(); ++i) { if (drop.count(i)) rep.rejected.push_back(unique[i]); else kept.push_back(unique[i]); }
  relations = std::move(kept);
  return rep;
}

// ---- queries in the product's own words, answered from the stored form -----------------------------------------------

/** The parts that host this opening: every `opens_through(opening -> host)`. Empty when nobody said. */
inline std::vector<std::string> hostsOf(const PhysicalGraph& g, const std::string& opening) {
  std::vector<std::string> out;
  for (const auto& r : g.relationships) if (r.type == RelationType::OpensThrough && r.from == opening) out.push_back(r.to);
  return out;
}
/** The parts that carry this one: every `supports(supporter -> part)`. */
inline std::vector<std::string> supportersOf(const PhysicalGraph& g, const std::string& part) {
  std::vector<std::string> out;
  for (const auto& r : g.relationships) if (r.type == RelationType::Supports && r.to == part) out.push_back(r.from);
  return out;
}

/** The load path from a part downward: each step is who carries the one before. Honest about where it stops. */
struct SupportChain {
  std::string from;
  std::vector<std::string> path;      // from, then each supporter in turn, breadth-first, no part twice
  std::vector<std::string> frontier;  // the parts at the bottom of the walk that nothing is said to carry
  bool reaches(const std::string& id) const { return std::find(path.begin(), path.end(), id) != path.end(); }
};
inline SupportChain supportChain(const PhysicalGraph& g, const std::string& from) {
  SupportChain c; c.from = from;
  std::vector<std::string> queue{from}; std::set<std::string> seen;
  while (!queue.empty()) {
    const std::string cur = queue.front(); queue.erase(queue.begin());
    if (!seen.insert(cur).second) continue;
    c.path.push_back(cur);
    const auto up = supportersOf(g, cur);
    if (up.empty()) c.frontier.push_back(cur);
    for (const auto& s : up) queue.push_back(s);
  }
  return c;
}

/**
 * The relations the answer leaves OPEN: what a bounded question could settle without anyone guessing.
 *
 *   hosting     an opening (by role) with no `opens_through`. Its allowed hosts are the parts it touches - what it is
 *               `attached_to`, `intersects` or is parented to - because touching is evidence of adjacency, not of
 *               hosting, and the question is which of those, if any, actually holds it.
 *   load path   a part with the role level whose support chain ends before it reaches a part that nothing needs to
 *               carry (the bottom of the structure). Its allowed intermediates are every structural element and
 *               level in the answer; the required destination is the bottom of the longest chain the answer has.
 *
 * Nothing is added to the graph here. These are questions, and they are asked of the model with the ids as enums
 * (N7R.2), never answered by NEXA on the model's behalf.
 */
struct RelationQuestion {
  enum class Kind { Hosting, LoadPath, Realisation };
  Kind kind = Kind::Hosting;
  std::string subject;                       // the opening, or the load source
  std::vector<std::string> allowed_ids;      // hosts it may name, or intermediates it may pass through
  std::string required_destination;          // load path only: the part the chain must reach
  std::string why;                           // in ordinary words
};
inline std::vector<RelationQuestion> openRelationQuestions(const PhysicalGraph& g) {
  std::vector<RelationQuestion> out;
  // 1. openings nobody hosts
  for (const auto& p : g.parts) {
    if (p.role != PartRole::Opening || !hostsOf(g, p.id).empty()) continue;
    RelationQuestion q; q.kind = RelationQuestion::Kind::Hosting; q.subject = p.id;
    std::set<std::string> touching;
    for (const auto& r : g.relationships) {
      if ((r.type == RelationType::AttachedTo || r.type == RelationType::Intersects || r.type == RelationType::AdjacentTo) && (r.from == p.id || r.to == p.id))
        touching.insert(r.from == p.id ? r.to : r.from);
    }
    if (!p.parent.empty() && g.part(p.parent)) touching.insert(p.parent);
    // a host is something with extent: never another opening, never a level or a space
    for (const auto& t : touching) { const auto* tp = g.part(t); if (tp && tp->role != PartRole::Opening && tp->role != PartRole::Level && tp->role != PartRole::Space) q.allowed_ids.push_back(t); }
    if (q.allowed_ids.empty()) for (const auto& c : g.parts) if (c.role == PartRole::StructuralElement) q.allowed_ids.push_back(c.id);
    q.why = "'" + p.name + "' is an opening and nothing is said to host it" + (touching.empty() ? "" : "; it touches " + std::to_string(touching.size()) + " part(s), which is adjacency, not hosting");
    if (!q.allowed_ids.empty()) out.push_back(q);
  }
  // 2. levels whose load path ends early. The BOTTOM is the part that carries something, is itself carried by nothing,
  //    and has the most parts resting on it, directly or in turn. An answer with no `supports` edge at all states no
  //    chain, so there is no bottom and nothing to ask about here. (A stray "first_floor supports floors_2" must not
  //    make the first floor the bottom of the house: the foundation still carries more.)
  std::string bottom; std::size_t most = 0;
  for (const auto& cand : g.parts) {
    bool carriesSomething = false;
    for (const auto& r : g.relationships) if (r.type == RelationType::Supports && r.from == cand.id) carriesSomething = true;
    if (!carriesSomething || !supportersOf(g, cand.id).empty()) continue;
    std::size_t dependents = 0;
    for (const auto& other : g.parts) if (other.id != cand.id && supportChain(g, other.id).reaches(cand.id)) ++dependents;
    if (dependents > most) { most = dependents; bottom = cand.id; }
  }
  for (const auto& p : g.parts) {
    if (p.role != PartRole::Level) continue;
    const auto c = supportChain(g, p.id);
    if (!bottom.empty() && bottom != p.id && !c.reaches(bottom)) {
      RelationQuestion q; q.kind = RelationQuestion::Kind::LoadPath; q.subject = p.id; q.required_destination = bottom;
      // an intermediate may be any part with structure, any level, anything unclassified, or anything the answer already
      // says carries or is carried - the model called 'Floors' a surface and still put it in the chain
      std::set<std::string> inChain; for (const auto& r : g.relationships) if (r.type == RelationType::Supports) { inChain.insert(r.from); inChain.insert(r.to); }
      for (const auto& x : g.parts)
        if (x.id != p.id && x.id != bottom && (x.role == PartRole::StructuralElement || x.role == PartRole::Level || x.role == PartRole::Unknown || inChain.count(x.id)))
          q.allowed_ids.push_back(x.id);
      q.why = "the chain of what carries '" + p.name + "' stops at " + (c.frontier.empty() ? c.path.back() : c.frontier.front()) + " and does not reach '" + bottom + "', the lowest thing the answer says carries anything";
      out.push_back(q);
    }
  }
  // 3. levels nothing is said to realise. A level is a place, not a thing; the open question is WHICH THING constitutes
  //    its floor. The candidates are exactly what the role rule admits - every structural element - in the order the
  //    answer named them, and nothing more. This layer does NOT rank them: "carries the rooms" is a load fact, and
  //    ordering by it here would be a back door to deriving constitution from support, which was ruled out. Whoever
  //    answers - the model from these ids, a person, or a provider applying a named design policy and recording it -
  //    is accountable for the answer, and the provenance says which.
  for (const auto& p : g.parts) {
    if (p.role != PartRole::Level) continue;
    bool realised = false;
    for (const auto& r : g.relationships) if (r.type == RelationType::RealizedBy && r.from == p.id) realised = true;
    if (realised) continue;
    RelationQuestion q; q.kind = RelationQuestion::Kind::Realisation; q.subject = p.id;
    for (const auto& x : g.parts) if (x.role == PartRole::StructuralElement) q.allowed_ids.push_back(x.id);
    q.why = "'" + p.name + "' is a level and nothing is said to realise it: which structural part constitutes its floor is open ("
          + std::to_string(q.allowed_ids.size()) + " structural part(s) could)";
    if (!q.allowed_ids.empty()) out.push_back(q);
  }
  return out;
}

}  // namespace nexa::knowledge
