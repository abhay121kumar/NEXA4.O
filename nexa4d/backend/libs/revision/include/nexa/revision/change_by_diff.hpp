// nexa::revision — a sentence applied to the standing thing as the difference between plans (N8 steps 1-4), once.
//
// The Studio and the CLI used to orchestrate this each on their own (plan, admit, regenerate, words, revision), and on
// 2026-10-14 the audit found the two apart: a failed regeneration was handled differently in each, and nothing proved
// that the CLI's green meant the Studio's. This is the one function both call:
//
//   1. the amended understanding is planned (the caller says how: the Studio and the CLI look knowledge up differently
//      and plan with completion the same way), the provider selection is recorded into it, and the plan is admitted as
//      a final build is - refused plans change nothing;
//   2. the standing world is changed in place by the difference between the plan it was built from (the current
//      revision's) and the new plan, through the world contract; a regeneration that fails part-way is UNDONE as one
//      (the transactions it had applied), so the world never holds half a change;
//   3. what the change did is put into words from the difference, BEFORE the new revision is kept (keeping it may move
//      the history in memory, and the current revision is referred to until then);
//   4. the new revision is kept: the sentence, what NEXA understood after it, the plan, the builder's record, the
//      transactions, and the log's newest transaction - what "take that back" undoes.
//
// Threads: pure apart from the world contract; the caller runs it where the world may be written (the Studio: the game
// thread). Nothing is shared, nothing waits.
#pragma once

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

#include "nexa/application/construction_admission.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/revision_history.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/creation/change_impact.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/foundation/cancellation.hpp"
#include "nexa/revision/revision_world.hpp"
#include "nexa/revision/what_fits.hpp"

namespace nexa::revision {

using Revisions = nexa::application::RevisionHistory<nexa::creation::SynthesisState>;
/** How the caller plans an understanding at a revision number (knowledge lookup and completion are the caller's). */
using Planner = std::function<nexa::application::PlanOutcome(nexa::knowledge::ValidatedPhysicalGraph&, int revision)>;

/** An understanding amended by a sentence is validated again before it is planned; a degraded assessment stays said. */
inline void revalidateAmended(nexa::knowledge::ValidatedPhysicalGraph& v) {
  const nexa::knowledge::ValidatedPhysicalGraph before = v;
  v = nexa::application::WorldPlanningService::revalidate(before);
  if (before.assessment.degraded) v.markDegraded(before.original_diagnostics, before.removed_information);
}

/**
 * What a change left the thing without, in the builder's own words: one sentence for each need the new plan meets only
 * by the person's word (they took away what met it) that the standing plan still met. Empty when nothing was lost.
 * 2026-10-23, the owner's run of 22:55: "remove fornt door" took away the only door and the reply said only which
 * pieces changed; the owner asked "how user can enter into the house?". The reason is the provider's completion slot's
 * ("people go in and out of it, so it needs a way in"), so no part is named here. `would`: said of a change not yet
 * made, a proposal (2026-10-30): "Then nothing in the house would be ...".
 */
inline std::string lostNeedsWords(const nexa::planning::CreationPlan& before, const nexa::planning::CreationPlan& after, const std::string& thing, bool would = false) {
  auto key = [](const nexa::foundation::Json& w) { return w.value("slot", std::string()) + "|" + w.value("what", std::string()); };
  std::vector<std::string> had;
  if (before.unmet.is_array()) for (const auto& w : before.unmet) if (w.is_object()) had.push_back(key(w));
  std::string out;
  if (!after.unmet.is_array()) return out;
  for (const auto& w : after.unmet) {
    if (!w.is_object() || std::find(had.begin(), had.end(), key(w)) != had.end()) continue;
    const std::string need = w.value("need", std::string()), basis = w.value("basis", std::string()), what = w.value("what", std::string());
    out += std::string(out.empty() ? "" : " ") + (would ? "Then nothing in the " + thing + " would be " : "Now nothing in the " + thing + " is ") + (need.empty() ? "a " + what : need)
         + (basis.empty() ? std::string(".") : ": " + basis + ".");
  }
  return out;
}

struct ChangeOutcome {
  enum class Result {
    Applied,     // the world now holds the new plan; a revision was kept
    Refused,     // the plan or its admission refused it: nothing changed, no revision kept (`message` says why)
    NotApplied   // the regeneration failed part-way and was undone: nothing changed, no revision kept
  } result = Result::Refused;
  std::string message;                                   // Refused: the admission's or the plan's words; NotApplied: the regeneration's
  nexa::application::PlanOutcome outcome;                // the plan, with the provider selection and the completion record
  nexa::application::ConstructionAdmission admission;    // its verdict and the notes the person must hear
  nexa::creation::RegenerationOutcome regeneration;      // the difference and the transactions (Applied), or the failure
  std::string words;                                     // Applied: what the change did, by part and storey, ending "Nothing else."
  bool rolled_back = false;                              // NotApplied: the transactions applied before the failure were undone as one
  // Refused by the plan itself (it does not fit, it cannot stand), 2026-10-21: how many of what the sentence added would
  // build, with the sentence to offer, and what the person hears - plain words ending "Nothing has changed."
  WhatFits fits;
  std::string refusal;
  bool applied() const { return result == Result::Applied; }
  bool planRefused() const { return result == Result::Refused && !outcome.ok; }
};

/**
 * `sentence`: what the person said. `amended`: what NEXA understands after it (the amendment applied and validated
 * again); on Applied it is what the new revision holds, on anything else the caller decides what to do with it.
 * `revision`: the plan revision number to build with. `revisions` must hold the current revision (the standing world's).
 */
inline ChangeOutcome changeByDiff(const std::string& sentence, nexa::application::UnderstandingResult& amended, int revision, const Planner& plan,
                                  Revisions& revisions, IRevisionWorld& world, const nexa::creation::UserEdits& edits,
                                  const nexa::foundation::CancellationTokenPtr& cancel = nullptr) {
  ChangeOutcome out;
  out.outcome = plan(amended.validated, revision);
  nexa::application::NexaApplication::recordSelection(amended, out.outcome);
  out.admission = nexa::application::admitConstruction(amended.validated, out.outcome, cancel);
  if (!out.outcome.ok || !out.admission.accepted) {
    out.result = ChangeOutcome::Result::Refused;
    out.message = out.outcome.ok ? out.admission.message() : "No plan: " + out.outcome.detail;
    // the plan itself was refused: how many of what was added would build, tried on copies of what NEXA understood
    // before the sentence (the standing revision's), and why, in the person's words (owner's run of 2026-10-21)
    if (!out.outcome.ok && !revisions.empty()) {
      const Revisions::Revision& before = revisions.current();
      out.fits = whatFits(sentence, before.understanding, nexa::application::builtSizesOf(before.plan), revision, plan, cancel);
      out.refusal = refusalWords(out.fits, out.message);
    }
    return out;
  }
  if (revisions.empty()) { out.result = ChangeOutcome::Result::NotApplied; out.message = "NO_STANDING_WORLD nothing built yet to change"; return out; }
  const Revisions::Revision& now = revisions.current();
  nexa::creation::SynthesisState after = now.built;
  out.regeneration = nexa::creation::regenerate(now.plan, out.outcome.plan, after, world, edits);
  if (!out.regeneration.ok) {
    // never half a change: what was applied before the failure goes back as one (it is the newest on the log)
    if (!out.regeneration.transactions.empty()) out.rolled_back = world.undoGroup(out.regeneration.transactions);
    out.result = ChangeOutcome::Result::NotApplied;
    out.message = out.regeneration.error_code + " " + out.regeneration.detail;
    return out;
  }
  out.words = nexa::creation::impactOf(out.regeneration.diff, now.plan, out.outcome.plan).words();
  // what the change left the thing without, said with the builder's reason (2026-10-23)
  if (const std::string lost = lostNeedsWords(now.plan, out.outcome.plan, nexa::application::amendment_detail::thingWord(amended.validated.graph)); !lost.empty())
    out.words += " " + lost;
  revisions.push({sentence, amended, out.outcome.plan, after, out.regeneration.transactions, world.newestTransaction()});
  out.result = ChangeOutcome::Result::Applied;
  return out;
}

}  // namespace nexa::revision
