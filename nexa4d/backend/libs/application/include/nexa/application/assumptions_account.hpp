// nexa::application — what NEXA assumed, said after it builds (owner's process of 2026-10-22): NEXA never asks first; it
// reasons, assumes what nobody said, builds, then tells the person point-wise and short what it assumed and why, so any
// assumption can be changed by a sentence and NEXA calculates and builds again (plan
// docs/roadmap/NEXA-UNDERSTAND-ASSUME-BUILD-EXPLAIN-PLAN-2026-10-22.md, M2 and M5).
//
// One function for the Studio and the CLI, generic: it reads only what the understanding and the plan carry - no part
// is named here. Three kinds of assumption, in this order:
//   1. a part NEXA added that nobody named (provenance derived from NEXA's own working, or a provider default);
//   2. a size the model estimated (provenance estimated, model_inferred, or unknown when the model did not say) AND the
//      build used - an estimate the plan
//      replaced (a height the floors set, a size outside what is built) is not what stands, so it is not said;
//   3. a value the provider chose where nothing was said (CreationPlan::assumed), with its reason and how to change it,
//      and what was held against the documents NEXA read (sourced_sizes.hpp): set by them, or checked and meeting them.
// The account groups them by why NEXA took them, so it stays a few short points however many parts the thing has.
// Until 2026-10-22 the Studio found these by searching the provider's notes for set phrases.
#pragma once

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "nexa/application/understanding_amendment.hpp"
#include "nexa/foundation/serialization.hpp"
#include "nexa/knowledge/graph.hpp"

namespace nexa::application {

struct AssumedPoint {
  std::string about;    // whose: a part's name, or the thing's
  std::string what;     // which layer: "height", "size", "number and place", "added", ...
  std::string value;    // what NEXA took
  std::string why;      // the reason, in plain words
  std::string basis;    // "sourced" | "checked" | "calculated" | "convention" | "the model's estimate" | "worked out"
  std::string change;   // a sentence that changes it; empty when NEXA cannot change it by a sentence yet
  std::string line() const {
    std::string s = about + ", " + what + ": " + value + ". " + why + ".";
    s += change.empty() ? std::string(" (NEXA cannot change this by a sentence yet.)") : " To change it, say: " + change + ".";
    return s;
  }
};

// The three levels of an assumption (the owner's note of 2026-10-28, "a rigorous definition of the obvious"): a SAFE
// DEFAULT is a convention or a checked rule with a sentence that changes it, reversible and low in cost; a VISIBLE
// assumption is one the person must see every time - a part NEXA added, a place or a count it chose, a room it laid
// out, a size the model estimated, or anything no sentence can change yet; ASK FIRST is where NEXA stops instead of
// acting (the decider's question, the number that fits). Decided by what kind of value it is, never by a part's name.
enum class AssumptionLevel { SafeDefault, Visible, AskFirst };
inline const char* name(AssumptionLevel l) { return l == AssumptionLevel::SafeDefault ? "safe default" : l == AssumptionLevel::Visible ? "visible" : "ask first"; }
inline AssumptionLevel levelOf(const AssumedPoint& p) {
  if (p.what == "added") return AssumptionLevel::Visible;
  if (p.basis == "the model's estimate") return AssumptionLevel::Visible;
  if (p.change.empty()) return AssumptionLevel::Visible;   // nothing a sentence can change yet: the person must know
  for (const char* w : {"place", "number", "rooms", "where", "which", "layout"}) if (p.what.find(w) != std::string::npos) return AssumptionLevel::Visible;
  return AssumptionLevel::SafeDefault;   // a convention, a checked or sourced size, a worked-out value, with a sentence that changes it
}

namespace account_detail {
inline std::string metres(double v) {
  char b[32]; std::snprintf(b, sizeof b, "%.2f", v); std::string s = b;
  while (s.find('.') != std::string::npos && (s.back() == '0' || s.back() == '.')) { const bool dot = s.back() == '.'; s.pop_back(); if (dot) break; }
  return s;
}
// the measure a built size is kept under ("length", "width", "height", and "thickness" where the provider reports it);
// empty for one the plan does not record
inline std::string builtKey(nexa::knowledge::Measure m) {
  using nexa::knowledge::Measure;
  return m == Measure::Length ? "length" : m == Measure::Width ? "width" : m == Measure::Height ? "height" : m == Measure::Thickness ? "thickness" : std::string();
}
// "10 m long", "8 m wide", "6 m tall", "0.3 m thick"
inline std::string sizeWords(const std::string& key, double metresValue) {
  const std::string v = metres(metresValue) + " m";
  return key == "length" ? v + " long" : key == "width" ? v + " wide" : key == "height" ? v + " tall" : key == "thickness" ? v + " thick" : v + " " + key;
}
}  // namespace account_detail

/** Every assumption behind the thing as it stands, in the order: added parts, the model's estimates the build used,
 *  the provider's choices. `assumed`: the plan's CreationPlan::assumed; `built`: builtSizesOf(that plan). */
inline std::vector<AssumedPoint> assumptionsOf(const nexa::knowledge::PhysicalGraph& g, const nexa::foundation::Json& assumed, const BuiltSizes& built) {
  using namespace account_detail;
  using nexa::knowledge::Provenance;
  std::vector<AssumedPoint> out;
  for (const auto& p : g.parts) {
    // what NEXA added: marked so by completion, or (in an understanding saved before the mark) worked out by NEXA or a
    // provider's default
    const bool workedOut = p.provenance == Provenance::Derived && p.source.rfind("worked out by NEXA", 0) == 0;
    if (!p.added_by_nexa && !workedOut && p.provenance != Provenance::ProviderDefault) continue;
    std::string why = workedOut ? p.source.substr(std::min<std::size_t>(p.source.size(), 20))
                    : p.provenance == Provenance::RetrievedReference && !p.source.empty() ? p.source + " lists it for this kind of thing"
                    : p.provenance == Provenance::ProviderDefault ? std::string("the thing needs it, and nothing better was known")
                    : std::string("the answer's own words name it");
    // a floor NEXA added because rooms stand on one (2026-10-29) is not offered for removal: with the rooms still there it
    // would be worked out again, so "remove the Ground Floor" would change nothing; no sentence is offered instead
    const bool aFloor = p.role == nexa::knowledge::PartRole::Level;
    out.push_back({p.name, "added", p.count > 1 ? std::to_string(p.count) : std::string("1"), why,
                   workedOut ? "worked out" : p.provenance == Provenance::RetrievedReference ? "sourced" : "convention", aFloor ? std::string() : "remove the " + p.name});
  }
  for (const auto& p : g.parts) {
    const auto b = built.find(p.id);
    if (b == built.end()) continue;   // not built: its estimate is not part of what stands
    std::string value, first;
    for (const char* key : {"length", "width", "height", "thickness"})
      for (const auto& d : g.dimensions) {
        if (d.part != p.id || builtKey(d.measure) != key) continue;
        // a size the model gave without saying how it knew ("unknown") is as much its estimate: the owner's run of
        // 2026-10-23 14:19 built the ground floor at the model's 100 m by 50 m, labelled so, and never said it
        if (d.provenance != Provenance::Estimated && d.provenance != Provenance::ModelInferred && d.provenance != Provenance::Unknown) continue;
        if (b->second.set_by.count(key) || !b->second.has(key) || std::abs(b->second.m.at(key) - d.si()) > 0.01) continue;   // the plan built another size
        value += (value.empty() ? "" : ", ") + sizeWords(key, d.si());
        if (first.empty()) first = key;
        break;
      }
    if (value.empty()) continue;
    out.push_back({p.name, "size", value, "nobody gave it; it is the model's estimate", "the model's estimate",
                   "make the " + p.name + (first == "height" ? " taller" : first == "width" ? " wider" : first == "thickness" ? " thicker" : " longer")});
  }
  if (assumed.is_array())
    for (const auto& a : assumed) {
      if (!a.is_object()) continue;
      out.push_back({a.value("about_name", std::string()), a.value("what", std::string()), a.value("value", std::string()), a.value("why", std::string()),
                     a.value("basis", std::string("convention")), a.value("change", std::string())});
    }
  return out;
}

/** The account as the person reads it after a build: a few short points, each a group of assumptions that share their
 *  reason, with one sentence that changes them. Empty when NEXA assumed nothing. */
inline std::string assumptionsAccount(const nexa::knowledge::PhysicalGraph& g, const nexa::foundation::Json& assumed, const BuiltSizes& built) {
  const auto points = assumptionsOf(g, assumed, built);
  if (points.empty()) return {};
  struct Group { std::string heading; std::vector<const AssumedPoint*> members; };
  // "owner's reference" (2026-11-08): a value read off the reference pictures the owner chose - the owner's ruling, never a
  // document's rule, so it has its own heading and is never said as held against the documents NEXA read
  std::vector<Group> groups{{"Added, because nobody named them: ", {}},
                            {"Sizes the model estimated, because nobody gave them: ", {}},
                            {"Set by the documents NEXA read: ", {}},
                            {"Checked against the documents NEXA read: ", {}},
                            {"From the reference look you chose: ", {}},
                            {"Worked out: ", {}},
                            {"NEXA's usual choice, because nobody said: ", {}}};
  enum { Added, Estimated, Sourced, Checked, Reference, Calculated, Usual };
  for (const auto& p : points) {
    const std::size_t at = p.what == "added" ? Added : p.basis == "the model's estimate" ? Estimated : p.basis == "sourced" ? Sourced
                         : p.basis == "checked" ? Checked : p.basis == "owner's reference" ? Reference : p.basis == "calculated" ? Calculated : Usual;
    groups[at].members.push_back(&p);
  }
  std::string s = "What NEXA assumed, because nobody said it. Say any of it otherwise and NEXA works it out again:";
  for (std::size_t at = 0; at < groups.size(); ++at) {
    const auto& grp = groups[at];
    if (grp.members.empty()) continue;
    std::string items, change;
    for (const auto* p : grp.members) {
      std::string item = at == Added ? p->about + (p->value == "1" ? std::string() : ", " + p->value + " of them") + " (" + p->why + ")"
                       : at == Estimated ? p->about + " " + p->value
                       : at == Usual ? p->about + " " + p->what + ": " + p->value
                                     : p->about + " " + p->what + ": " + p->value + " (" + p->why + ")";
      if (p->change.empty()) item += " (not by a sentence yet)";
      else if (change.empty()) change = p->change;
      items += (items.empty() ? "" : "; ") + item;
    }
    s += "\n- " + grp.heading + items + "." + (change.empty() ? std::string() : " To change it, say: " + change + ".");
  }
  return s;
}

}  // namespace nexa::application
