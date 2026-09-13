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
#include <cctype>
#include <optional>
#include <string>
#include <vector>

#include "nexa/knowledge/graph.hpp"
#include "nexa/knowledge/validator.hpp"

namespace nexa::application {

namespace derive_detail {
/** The storey an ordinal name denotes; nullopt when the name carries none. Lower numbers are lower storeys. */
inline std::optional<double> storeyOrdinal(const std::string& name) {
  static const std::pair<const char*, double> table[] = {
      {"cellar", -1}, {"basement", -1}, {"lower", -0.5}, {"ground", 0}, {"first", 1}, {"second", 2}, {"third", 3}, {"fourth", 4},
      {"fifth", 5}, {"sixth", 6}, {"seventh", 7}, {"eighth", 8}, {"ninth", 9}, {"tenth", 10}, {"upper", 50}, {"top", 100},
      {"attic", 100}, {"loft", 100}, {"penthouse", 100}};
  for (const auto& w : nexa::knowledge::detail::wordsOf(name)) {
    for (const auto& [k, v] : table) if (w == k) return v;
    // "1st", "2nd", "3rd", "4th", "level 2"
    std::string digits; for (char c : w) { if (std::isdigit(static_cast<unsigned char>(c))) digits += c; else break; }
    if (!digits.empty() && digits.size() <= 2 && (digits.size() == w.size() || w.substr(digits.size()) == "st" || w.substr(digits.size()) == "nd" || w.substr(digits.size()) == "rd" || w.substr(digits.size()) == "th"))
      return std::stod(digits);
  }
  return std::nullopt;
}
/** "ground floor", "first floor", "2nd storey", "level 3": a storey by its name, whatever role the model gave it. */
inline bool isStoreyByName(const nexa::knowledge::PhysicalPart& p) {
  if (!storeyOrdinal(p.name)) return false;
  for (const auto& w : nexa::knowledge::detail::wordsOf(p.name))
    if (w == "floor" || w == "floors" || w == "storey" || w == "storeys" || w == "story" || w == "stories" || w == "level" || w == "levels") return true;
  return false;
}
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
  // 1. an opening attached to a structural element passes through it
  for (auto& r : g.relationships) {
    if (r.type != RelationType::AttachedTo) continue;
    const PhysicalPart* a = g.part(r.from); const PhysicalPart* b = g.part(r.to);
    if (!a || !b) continue;
    if (a->role == PartRole::Opening && (b->role == PartRole::StructuralElement || b->role == PartRole::Unknown)) {
      r.type = RelationType::OpensThrough; r.provenance = Provenance::Derived; r.source = "derived: an opening attached to a structural element passes through it"; ++changed;
    } else if (b->role == PartRole::Opening && (a->role == PartRole::StructuralElement || a->role == PartRole::Unknown)) {
      std::swap(r.from, r.to); r.type = RelationType::OpensThrough; r.provenance = Provenance::Derived; r.source = "derived: an opening attached to a structural element passes through it"; ++changed;
    }
  }
  // 2. storeys ordered by the ordinals in their names, where the model gave no order
  std::vector<std::pair<double, std::string>> ordered;
  for (const auto& p : g.parts) if (p.role == PartRole::Level) if (auto o = derive_detail::storeyOrdinal(p.name)) ordered.push_back({*o, p.id});
  std::stable_sort(ordered.begin(), ordered.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
  auto orderedAlready = [&](const std::string& a, const std::string& b) {
    for (const auto& r : g.relationships)
      if ((r.type == RelationType::Above || r.type == RelationType::Below) && ((r.from == a && r.to == b) || (r.from == b && r.to == a))) return true;
    return false;
  };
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
