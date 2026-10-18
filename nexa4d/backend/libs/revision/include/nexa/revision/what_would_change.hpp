// nexa::revision — "what would change if ...": the change a sentence WOULD make, said without making it (N8 step 4).
//
// The same reading, planning and admission a change gets, on a copy of what NEXA understands; the standing world's plan
// is only compared with, never written. One function for the Studio and the CLI (2026-10-14): the reply they give is
// the same words, and the sentence is handed back so the caller can offer it (the Studio as a button, the CLI in words).
#pragma once

#include <string>

#include "nexa/application/construction_admission.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/creation/change_impact.hpp"
#include "nexa/creation/plan_diff.hpp"
#include "nexa/foundation/cancellation.hpp"
#include "nexa/revision/change_by_diff.hpp"

namespace nexa::revision {

struct WhatWouldChange {
  std::string reply;     // what the person is told
  std::string offered;   // the sentence to say to make it so; empty when NEXA would refuse it or could not build it
  nexa::creation::PlanDiff diff;   // the difference it would make (when it would apply)
  bool wouldApply() const { return !offered.empty(); }
};

/**
 * `asked`: the change inside the question ("make the first floor 50 cm taller"). `current`: what NEXA understands now
 * (copied; untouched). `currentPlan`: the plan the standing world was built from. `built`: the sizes as built, which a
 * relative change starts from. `trialRevision`: a plan revision number for the trial; nothing keeps it.
 */
inline WhatWouldChange whatWouldChange(const std::string& asked, const nexa::application::UnderstandingResult& current, const nexa::planning::CreationPlan& currentPlan,
                                       const nexa::application::BuiltSizes& built, int trialRevision, const Planner& plan,
                                       const nexa::foundation::CancellationTokenPtr& cancel = nullptr) {
  WhatWouldChange w;
  nexa::application::UnderstandingResult trial = current;
  const nexa::application::Amendment a = nexa::application::amendUnderstanding(trial.validated.graph, asked, &built, true);
  if (!a.answer.empty() || !a.understood || !a.applied) {
    w.reply = "If you said \"" + asked + "\", NEXA would answer: " + (a.answer.empty() ? a.problem : a.answer) + " Nothing has changed.";
    return w;
  }
  revalidateAmended(trial.validated);
  nexa::application::PlanOutcome next = plan(trial.validated, trialRevision);
  const nexa::application::ConstructionAdmission adm = nexa::application::admitConstruction(trial.validated, next, cancel, nexa::application::AdmissionFor::Sketch);
  if (!next.ok || !adm.accepted) {
    w.reply = "If you said \"" + asked + "\", NEXA could not build it: " + (next.ok ? adm.message() : next.detail) + " Nothing has changed.";
    return w;
  }
  const nexa::creation::PlanDiff d = nexa::creation::diffPlans(currentPlan, next.plan);
  if (d.empty()) {   // "make the roof flat" on a roof that is flat already (2026-10-17): said so, and nothing to offer
    w.reply = "If you say \"" + asked + "\": nothing that is built would change. The home is already that way.";
    return w;
  }
  w.reply = "If you say \"" + asked + "\": " + nexa::creation::impactOf(d, currentPlan, next.plan).words(true) + " Nothing has changed yet.";
  w.offered = asked;
  w.diff = d;
  return w;
}

}  // namespace nexa::revision
