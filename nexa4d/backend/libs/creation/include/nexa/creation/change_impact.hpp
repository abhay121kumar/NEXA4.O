// nexa::creation — what a change does to the built thing, in a person's words (N8 step 4).
//
// A plan difference lists pieces by key. A person thinks in parts and floors: "the Walls on the First Floor and the
// Roof". This groups the pieces a change touches by the understood part each one is or belongs to (its origin record)
// and the storey it stands on (the plan's `on_storey`, when the provider records one), counts them, and says it,
// ending with "Nothing else." - because everything not named is the same piece in the same place, which is what the
// diff proves. Pieces that only moved with their parent (`repositioned`) stand where they stood and are not named.
//
// Pure: plans in, words out. No world, no knowledge graph, no building word - the names are the plan's own. Called on
// the game thread in the Studio and on the CLI's one thread; it holds nothing.
#pragma once

#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "nexa/creation/plan_diff.hpp"
#include "nexa/planning/plan.hpp"

namespace nexa::creation {

struct ImpactGroup {
  std::string part;                    // the understood part's name, as the plan names it
  std::vector<std::string> storeys;    // the storeys its touched pieces stand on, in order of appearance
  std::size_t changed = 0, added = 0, removed = 0;
};

struct ChangeImpact {
  std::vector<ImpactGroup> groups;     // in the order the parts appear in the plan
  bool empty() const { return groups.empty(); }

  /** "This changed the Walls on the First Floor (19 pieces) and the Roof (12 pieces). Nothing else." With `would`, the
   *  same said of a change not yet made: "This would change ... Nothing else." */
  std::string words(bool would = false) const {
    std::vector<std::string> changed, rebuilt, added, removed;
    for (const auto& g : groups) {
      // each part is named ONCE (owner's run of 2026-10-23 11:28: "This changed the Walls on the Ground Floor (6 pieces)
      // ... and added the Walls on the Ground Floor (6 pieces)"). A part touched in more than one way - the same part
      // going and coming back in another form (a pitched roof made flat, 2026-10-14), or its pieces changed and more of
      // them added (walls opened for new windows) - is rebuilt: the pieces it had there become the pieces it has now.
      const int kinds = (g.changed ? 1 : 0) + (g.added ? 1 : 0) + (g.removed ? 1 : 0);
      if (kinds > 1) {
        const std::size_t before = g.changed + g.removed, after = g.changed + g.added;
        rebuilt.push_back(phrase(g, pieces(before) + (before == 1 ? " becomes " : " become ") + std::to_string(after)));
        continue;
      }
      if (g.changed) changed.push_back(phrase(g, pieces(g.changed)));
      if (g.added) added.push_back(phrase(g, pieces(g.added)));
      if (g.removed) removed.push_back(phrase(g, pieces(g.removed)));
    }
    if (changed.empty() && rebuilt.empty() && added.empty() && removed.empty()) return would ? "This would change nothing that is built." : "Nothing that is built changed.";
    std::vector<std::string> clauses;
    if (!changed.empty()) clauses.push_back((would ? "change " : "changed ") + list(changed));
    if (!rebuilt.empty()) clauses.push_back((would ? "rebuild " : "rebuilt ") + list(rebuilt));
    if (!added.empty()) clauses.push_back((would ? "add " : "added ") + list(added));
    if (!removed.empty()) clauses.push_back((would ? "remove " : "removed ") + list(removed));
    std::string s = would ? "This would " : "This ";
    for (std::size_t i = 0; i < clauses.size(); ++i) s += (i == 0 ? "" : i + 1 == clauses.size() ? ", and " : ", ") + clauses[i];
    return s + ". Nothing else.";
  }

 private:
  static std::string pieces(std::size_t n) { return std::to_string(n) + (n == 1 ? " piece" : " pieces"); }
  static std::string phrase(const ImpactGroup& g, const std::string& count) {
    std::string s = "the " + g.part;
    // a part already named by the storey it is on (a second part of a name, named by where it is: "bedroom on the First
    // Floor") is not said to be on it again (2026-10-30: "add the bedroom on the First Floor on the First Floor")
    std::vector<std::string> storeys;
    for (const auto& st : g.storeys) if (g.part.find(st) == std::string::npos) storeys.push_back(st);
    if (!storeys.empty()) {
      s += " on the ";
      for (std::size_t i = 0; i < storeys.size(); ++i) s += (i == 0 ? "" : i + 1 == storeys.size() ? " and the " : ", the ") + storeys[i];
    }
    return s + " (" + count + ")";
  }
  static std::string list(const std::vector<std::string>& items) {
    std::string s;
    for (std::size_t i = 0; i < items.size(); ++i) s += (i == 0 ? "" : i + 1 == items.size() ? " and " : ", ") + items[i];
    return s;
  }
};

namespace impact_detail {
/** The understood part a planned entity is or realises: its origin record's semantic id, else its own key. */
inline std::string partOf(const nexa::planning::PlannedEntity& e) {
  if (e.components.is_object() && e.components.contains("origin") && e.components.at("origin").is_object()) {
    const std::string id = e.components.at("origin").value("semantic_entity_id", std::string());
    if (!id.empty()) return id;
  }
  return e.key;
}
inline std::string storeyOf(const nexa::planning::PlannedEntity& e) {
  return e.components.is_object() && e.components.contains("on_storey") && e.components.at("on_storey").is_string() ? e.components.at("on_storey").get<std::string>() : std::string();
}
}  // namespace impact_detail

/** What the difference from `before` to `after` does, grouped by understood part and storey. */
inline ChangeImpact impactOf(const PlanDiff& d, const nexa::planning::CreationPlan& before, const nexa::planning::CreationPlan& after) {
  using namespace impact_detail;
  std::map<std::string, const nexa::planning::PlannedEntity*> inBefore, inAfter;
  for (const auto& e : before.entities) inBefore[e.key] = &e;
  for (const auto& e : after.entities) inAfter[e.key] = &e;
  // a name a person reads for a plan key: the entity's own name in either plan; the thing itself for the root
  // (a part realised as numbered copies - a room laid out as "kitchen#1" - is named by its first copy)
  auto nameOf = [&](const std::string& key, const nexa::planning::PlannedEntity& fallback) {
    for (const std::string& k : {key, key + "#1"}) {
      if (const auto a = inAfter.find(k); a != inAfter.end()) return a->second->name;
      if (const auto b = inBefore.find(k); b != inBefore.end()) return b->second->name;
    }
    return fallback.name;   // never a key: a part with no entity of its own is named by the piece
  };
  ChangeImpact out;
  std::map<std::string, std::size_t> index;   // part key -> group
  auto touch = [&](const nexa::planning::PlannedEntity& e, int kind) {
    const std::string part = partOf(e);
    auto it = index.find(part);
    if (it == index.end()) { it = index.emplace(part, out.groups.size()).first; out.groups.push_back({nameOf(part, e), {}, 0, 0, 0}); }
    ImpactGroup& g = out.groups[it->second];
    const std::string storey = storeyOf(e);
    // a storey is not "on" itself: the First Floor's own container is just "the First Floor"
    if (!storey.empty() && storey != part) {
      const std::string name = nameOf(storey, e);
      bool seen = false; for (const auto& s : g.storeys) if (s == name) seen = true;
      if (!seen) g.storeys.push_back(name);
    }
    (kind == 0 ? g.changed : kind == 1 ? g.added : g.removed)++;
  };
  // in the plan's own order, so the parts are said in the order the thing is built (one pass, keys looked up in sets)
  std::set<std::string> changedKeys, addedKeys(d.added.begin(), d.added.end());
  for (const auto& c : d.changed) if (!(c.paths.size() == 1 && c.has("construction"))) changedKeys.insert(c.key);   // a moved slot alone is nothing a person sees (N9)
  for (const auto& e : after.entities) {
    if (changedKeys.count(e.key)) touch(e, 0);
    else if (addedKeys.count(e.key)) touch(e, 1);
  }
  for (const auto& k : d.removed) if (const auto b = inBefore.find(k); b != inBefore.end()) touch(*b->second, 2);
  return out;
}

}  // namespace nexa::creation
