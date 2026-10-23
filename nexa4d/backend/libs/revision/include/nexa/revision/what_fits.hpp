// nexa::revision — how many of what a person asked to add would fit, when all of it does not (owner's run of 2026-10-21).
//
// "add 50 windows on the first floor at the front" was refused with the solver's own words ("openings_non_overlapping:
// overlapping: window#22 and window#24 on walls_2/east_1") and left the home a sketch with those words as questions. A
// person asking for more than fits is told how many do, with that sentence to say. The number is found the only honest
// way there is: the sentence, said with a smaller number, is read, planned and admitted on a copy exactly as the change
// would be, and the largest that builds is the answer - no capacity rule of its own, so it can never disagree with the
// planner. Nothing is changed, kept or learned; the log marks every try as one.
#pragma once

#include <algorithm>
#include <cctype>
#include <string>

#include "nexa/application/construction_admission.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/foundation/cancellation.hpp"

namespace nexa::revision {

struct WhatFits {
  std::string part_id;   // the part the sentence added copies of
  std::string noun, noun_one;   // what they are called, as many ("windows") and as one ("window")
  int asked = 0;         // how many the sentence added
  int fits = -1;         // how many of them would build where they were asked for; -1: the sentence added no copies of one part
  std::string sentence;  // the sentence with that number, to offer; empty when none would
  bool found() const { return fits >= 0; }
};

/** The person's words for a refusal: the plan's codes and the solver's rule names taken out ("No plan: ",
 *  "construction refused: ", "opening_in_wall_bounds: "), the reasons themselves kept. */
inline std::string plainReason(std::string why) {
  for (const char* prefix : {"No plan: ", "construction refused: "}) if (why.rfind(prefix, 0) == 0) why = why.substr(std::string(prefix).size());
  std::string out; std::size_t from = 0;
  while (from <= why.size()) {
    const std::size_t end = std::min(why.find("; ", from), why.size());
    std::string item = why.substr(from, end - from);
    // a rule's name before its reason: lower case words joined by "_", then ": "
    const std::size_t colon = item.find(": ");
    if (colon != std::string::npos && item.find('_') < colon
        && std::all_of(item.begin(), item.begin() + static_cast<std::ptrdiff_t>(colon), [](unsigned char c) { return std::islower(c) || c == '_'; }))
      item = item.substr(colon + 2);
    if (!item.empty()) out += (out.empty() ? "" : "; ") + item;
    from = end + 2;
  }
  return out;
}

/**
 * `said`: the sentence whose change was refused. `current`: what NEXA understands now, before it (copied; untouched).
 * `built`: the sizes as built. `plan`: how the caller plans an understanding (the same planner the change used).
 */
template <typename Planner>
inline WhatFits whatFits(const std::string& said, const nexa::application::UnderstandingResult& current, const nexa::application::BuiltSizes& built,
                         int trialRevision, const Planner& plan, const nexa::foundation::CancellationTokenPtr& cancel = nullptr) {
  using nexa::application::amendUnderstanding;
  WhatFits w;
  // what the sentence added: one part's count, raised by `asked`
  nexa::application::UnderstandingResult once = current;
  const nexa::application::Amendment a = amendUnderstanding(once.validated.graph, said, &built, true);
  if (!a.applied) return w;
  const nexa::knowledge::PhysicalPart* added = nullptr; int asked = 0;
  for (const auto& p : once.validated.graph.parts) {
    const auto* before = current.validated.graph.part(p.id);
    const int more = p.count - (before ? before->count : 0);
    if (more <= 0) continue;
    if (added) return w;   // more than one part grew: not an add of copies
    added = &p; asked = more;
  }
  if (!added) return w;
  w.part_id = added->id; w.asked = asked; w.fits = 0;
  w.noun = nexa::application::amendment_detail::plural(added->name); w.noun_one = nexa::application::amendment_detail::singular(added->name);
  const std::string partName = added->name;
  if (asked < 2 || nexa::application::sentenceWithCount(said, asked, 1, partName).empty()) return w;   // nothing smaller to try
  // the largest number that builds: one more copy only ever takes room, so the answer is found by halving
  auto builds = [&](int k, std::string& sentence) {
    sentence = nexa::application::sentenceWithCount(said, asked, k, partName);
    if (sentence.empty()) return false;
    nexa::application::UnderstandingResult t = current;
    const nexa::application::Amendment b = amendUnderstanding(t.validated.graph, sentence, &built, true);
    const auto* p = t.validated.graph.part(w.part_id); const auto* before = current.validated.graph.part(w.part_id);
    if (!b.applied || !p || p->count - (before ? before->count : 0) != k) return false;
    const nexa::knowledge::ValidatedPhysicalGraph v = t.validated;
    t.validated = nexa::application::WorldPlanningService::revalidate(v);
    if (v.assessment.degraded) t.validated.markDegraded(v.original_diagnostics, v.removed_information);
    nexa::application::PlanOutcome o = plan(t.validated, trialRevision);
    return o.ok && nexa::application::admitConstruction(t.validated, o, cancel, nexa::application::AdmissionFor::Sketch).accepted;
  };
  int lo = 0, hi = asked - 1; std::string best;
  while (lo < hi) {
    const int mid = (lo + hi + 1) / 2; std::string s;
    if (builds(mid, s)) { lo = mid; best = s; } else hi = mid - 1;
  }
  w.fits = lo;
  if (lo > 0) { if (best.empty()) builds(lo, best); w.sentence = best; }
  NEXA_LOG_INFO("What fits : \"" + said + "\" asked for " + std::to_string(asked) + " more " + w.noun + "; " + std::to_string(lo) + " would build" + (w.sentence.empty() ? std::string() : " - \"" + w.sentence + "\""));
  return w;
}

/** What the person hears when a change's plan was refused: how many fit, with the sentence to say, when it added
 *  copies; else why, in plain words. Ends "Nothing has changed." */
inline std::string refusalWords(const WhatFits& w, const std::string& message) {
  std::string why = plainReason(message);
  while (!why.empty() && (why.back() == '.' || why.back() == ' ')) why.pop_back();
  if (w.found() && w.fits > 0)
    return "Only " + std::to_string(w.fits) + " more " + (w.fits == 1 ? w.noun_one + " fits" : w.noun + " fit") + " there, so NEXA has not added " + std::to_string(w.asked)
         + ". Nothing has changed. For example: " + w.sentence + ".";
  if (w.found()) return "NEXA cannot add that: " + why + ". Nothing has changed.";
  return "NEXA could not build that, so nothing has changed: " + why + ".";
}

}  // namespace nexa::revision
