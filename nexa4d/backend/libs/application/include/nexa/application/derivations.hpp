// nexa::application — derived claims: what the roles make certain, written into the graph with provenance 'derived'.
//
// A small model says "attached_to" for almost everything and rarely says "above". Once every part has a role (pass
// B3), two things follow without any knowledge of what the thing is:
//
//   1. an opening that is attached_to a structural element passes through it: attached_to -> opens_through
//   2. storeys whose names carry ordinals (basement, ground, first, second, ..., top) stand in that order: when no
//      above/below relation orders two levels, an 'above' relation is added between each adjacent pair
//
// Both are construction vocabulary, not a category; both carry provenance Derived and name their rule as the source,
// so a person can see which relations the model gave and which NEXA inferred from the model's own roles and names.
#pragma once

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

#include "nexa/foundation/logger.hpp"
#include "nexa/knowledge/graph.hpp"
#include "nexa/knowledge/relations.hpp"
#include "nexa/knowledge/validator.hpp"
#include "nexa/planning/vocabulary.hpp"

namespace nexa::application {

namespace derive_detail {
// The construction vocabulary itself (ordinal storey names) lives in planning/vocabulary.hpp, shared with the building
// capability's own layout step; these are the graph-typed conveniences the derivations use.
inline std::optional<double> storeyOrdinal(const std::string& name) { return nexa::planning::vocabulary::storeyOrdinal(name); }
inline bool isStoreyByName(const nexa::knowledge::PhysicalPart& p) { return nexa::planning::vocabulary::isStoreyName(p.name); }
}  // namespace derive_detail

/** Applies the derivations; returns how many roles or relations were changed or added. Safe to call more than once. */
inline int deriveFromRoles(nexa::knowledge::PhysicalGraph& g) {
  using namespace nexa::knowledge;
  int changed = 0;
  // 0. a part named as a storey is a storey (the 7B called "ground floor" and "first floor" structural elements, and
  //    without a level no envelope can be raised); the model's role is kept in the uncertainties for the record
  for (auto& p : g.parts) {
    if (p.role == PartRole::Level || !derive_detail::isStoreyByName(p)) continue;
    if (p.role != PartRole::Unknown) g.uncertainties.push_back("'" + p.name + "' is treated as a storey by its name; the model called it " + std::string(name(p.role)));
    p.role = PartRole::Level; ++changed;
  }
  // 1. (N7R.1) an opening ATTACHED TO a structural element is no longer rewritten as opening THROUGH it. Attachment says
  //    two parts touch; hosting says one is an aperture in the other, and the model did not say that. The edge stays
  //    exactly as stated, and the hosting is recorded as an open question, which the bounded relation-completion
  //    request asks of the model with the touching parts as the only allowed answers. Nothing here guesses.
  //    (The open questions themselves are computed by openRelationQuestions() and asked by the bounded relation
  //    completion round in the application, which records what was asked, answered and left open.)
  // 2. storeys ordered by the ordinals in their names, where the model gave no order
  std::vector<std::pair<double, std::string>> ordered;
  for (const auto& p : g.parts) if (p.role == PartRole::Level) if (auto o = derive_detail::storeyOrdinal(p.name)) ordered.push_back({*o, p.id});
  std::stable_sort(ordered.begin(), ordered.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
  auto orderedAlready = [&](const std::string& a, const std::string& b) {
    for (const auto& r : g.relationships)
      if ((r.type == RelationType::Above || r.type == RelationType::Below) && ((r.from == a && r.to == b) || (r.from == b && r.to == a))) return true;
    return false;
  };
  // A MODEL statement that puts the storeys in the opposite order of their own names is removed (2026-10-02, root cause
  // of homes built upside down: the 7B wrote {"from":"ground_floor","to":"first_floor","type":"above"} in 3 of 5 runs,
  // and the rule above treated ANY order statement as settling the pair). What the names mean is knowledge and outranks
  // the model's guess (evidence wins); a statement the PERSON made is never overridden. The removal is said in plain words.
  auto nameOf = [&](const std::string& id) { const auto* p = g.part(id); return p ? p->name : id; };
  for (std::size_t i = 1; i < ordered.size(); ++i) {
    if (ordered[i].first == ordered[i - 1].first) continue;
    const std::string& lower = ordered[i - 1].second; const std::string& upper = ordered[i].second;
    for (auto it = g.relationships.begin(); it != g.relationships.end();) {
      const bool inverted = (it->type == RelationType::Above && it->from == lower && it->to == upper)
                         || (it->type == RelationType::Below && it->from == upper && it->to == lower);
      if (inverted && it->provenance != Provenance::UserStated) {
        g.uncertainties.push_back("The model put '" + nameOf(lower) + "' above '" + nameOf(upper) + "'. A '" + nameOf(lower) + "' is below a '"
                                  + nameOf(upper) + "', so NEXA corrected the order.");
        NEXA_LOG_WARNING("Floor order corrected : the model put '" + nameOf(lower) + "' above '" + nameOf(upper) + "'; by what the names mean it is the lower one, so the model's statement is removed");
        it = g.relationships.erase(it); ++changed; continue;
      }
      ++it;
    }
  }
  for (std::size_t i = 1; i < ordered.size(); ++i) {
    const std::string& lower = ordered[i - 1].second; const std::string& upper = ordered[i].second;
    if (ordered[i].first == ordered[i - 1].first || orderedAlready(lower, upper)) continue;
    PhysicalRelation r; r.from = upper; r.to = lower; r.type = RelationType::Above; r.axis = Axis::Z;
    r.provenance = Provenance::Derived; r.source = "derived: storeys named with ordinals stand in that order";
    g.relationships.push_back(r); ++changed;
  }
  return changed;
}

}  // namespace nexa::application
