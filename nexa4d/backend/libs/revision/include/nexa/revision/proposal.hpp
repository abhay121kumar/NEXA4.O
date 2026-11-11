// nexa::revision — a change to the design that stands, proposed and priced, and built only when the person approves it
// (2026-10-30, the owner's requirement: "after the user approves a priced change, the UI shows that change applied to the
// same house; without approval, the approved house remains untouched").
//
// A sentence that would change the thing is read and checked as a change always was - amended on a copy, planned, admitted
// as a final build - and what it would add, remove and change, with both designs priced the same way, is kept as a
// PROPOSAL. Nothing is written into the world. The proposal names the design version it was made on (the standing
// revision's version, which no other revision ever has). Words said while it is open change the proposal - its
// understanding is the one amended - and it is priced again, on the same version. Approving it is checked here first: the
// version must still be the one standing (else the proposal is stale and builds nothing), and a total over the person's
// budget needs their word that it may be. The caller then builds it through the one change path (changeByDiff), whose
// own checks run again; a refusal or a failure leaves the standing world as it was. One set of functions for the Studio
// and the CLI.
#pragma once

#include <cctype>
#include <cmath>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "nexa/application/construction_admission.hpp"
#include "nexa/application/pending_ask.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/creation/change_impact.hpp"
#include "nexa/creation/plan_diff.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/revision/change_by_diff.hpp"
#include "nexa/revision/cost_estimate.hpp"
#include "nexa/revision/what_fits.hpp"
#include "nexa/transactions/transaction_log.hpp"
#include "nexa/world/world.hpp"

namespace nexa::revision {

/**
 * A plan built into a world of its own in memory - never the world on screen (2026-10-30, checkpoint C): what a whole
 * design would be, built so that the checks a built house gets (the rooms asked for, the plot, a room inside a room)
 * measure its pieces before anything is built. Thrown away with the proposal; approving builds the plan again, for real.
 */
struct TrialWorld {
  nexa::world::World world{"a draft, not built"};
  nexa::transactions::TransactionLog log;
  nexa::creation::SynthesisState state;
  bool ok = false;        // every stage of the build ran
  std::string detail;     // the stage's own words when one did not
};
namespace proposal_detail {
struct TrialSink final : nexa::creation::IWorldSink {
  TrialWorld& t;
  explicit TrialSink(TrialWorld& w) : t(w) {}
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return t.log.apply(t.world, cs, nullptr); }
  const nexa::world::World* view() const override { return &t.world; }
};
}  // namespace proposal_detail
inline std::shared_ptr<TrialWorld> trialBuild(const nexa::planning::CreationPlan& plan) {
  auto t = std::make_shared<TrialWorld>();
  proposal_detail::TrialSink sink(*t);
  nexa::creation::UserEdits none;
  nexa::creation::Synthesiser synth(plan, sink, none);
  t->ok = true;
  for (const auto& o : synth.runAll(t->state)) if (!o.ok) { t->ok = false; t->detail = o.detail; break; }
  return t;
}

/**
 * The design that is approved and stands, kept apart from any draft (2026-10-30, the owner's ruling of 20:30: "Separate
 * ActiveDesign from DraftProposal"): the revision history's current revision and the world's content as it stands. Before
 * anything is approved there is none - version 0, and the world is empty.
 */
struct ActiveDesign {
  std::uint64_t version = 0;      // the approved version that stands; 0: nothing approved yet
  std::uint64_t world_hash = 0;   // the world's content hash as it stands
  bool exists() const { return version != 0; }
};
inline ActiveDesign activeDesignOf(const Revisions& revisions, std::uint64_t worldHash) {
  ActiveDesign a; a.world_hash = worldHash;
  if (!revisions.empty()) a.version = revisions.current().version;
  return a;
}

/** One thing a proposal asks for, as its reading took it: what is done to which part, with the person's own words. */
struct ProposedOperation {
  std::string verb;              // "design" (a whole design), "add", "remove" or "change"
  std::string part_id, part;     // the part it is about, by id and by name (empty for a whole design)
  std::string measure;           // what of the part: a size ("height"), "added", "removed", or a relation's name
  double value_m = 0.0;          // the size asked for, in metres, when the measure is a size
  bool assumed = false;          // NEXA chose something the words left open (said under Assumed)
  std::string said;              // the sentence
};

/** What the checks a build runs said of the proposal's plan when it was made (they run again on approval). */
struct ProposalValidation {
  bool admitted = false;            // planned and admitted as a final build is
  std::string scope;                // what the construction gate checked
  std::vector<std::string> notes;   // what the admission says the person must hear
};

struct Proposal {
  std::uint64_t id = 0;                     // never the same twice in a session
  std::uint64_t base_version = 0;           // the design version it was made on (0: none was approved yet)
  std::uint64_t base_hash = 0;              // the world's content hash when it was made: approval needs the same world
  bool new_design = false;                  // a whole design, not a change: approving it makes it the active design
  std::vector<std::string> said;            // the sentences that made it, in order
  std::string kind;                         // what the first sentence does: "design", "add", "remove" or "change"
  std::vector<ProposedOperation> operations;   // what it asks for, one per sentence, in order
  nexa::application::Amendment reading;     // how the last sentence was read (what the built change is then checked against)
  std::vector<std::string> explanation;     // what each of its sentences does, as their readings say it: said once it is built
  nexa::application::UnderstandingResult proposed;   // what NEXA would understand after it (a copy)
  nexa::planning::CreationPlan plan;                 // the plan it would build: planned and admitted, not built
  nexa::creation::PlanDiff diff;                     // against the standing plan
  std::string words;                                 // "This would add ... Nothing else."
  std::vector<std::string> assumptions;              // what NEXA assumed in that plan (the plan's own list)
  ProposalValidation validation;                     // the checks of a build, as they found the plan
  std::shared_ptr<const TrialWorld> trial;           // a whole design: its plan built apart from the screen, for its checks
  CostEstimate before, after;                        // the standing design and the proposed one, priced the same way
  // a whole design changed in words before approval: the draft it changes, priced the same way, so the change itself is said
  // priced or not (2026-11-07, checkpoint 3: "A change to a room, floor, roof or fitting must recalculate its affected
  // quantities and cost; an unpriced change is not zero" - "make roof flat" on the draft said only the draft's total)
  bool revises_draft = false;
  CostEstimate draft_before;
  enum class Status { Open, Approved, Rejected, Stale, Failed } status = Status::Open;

  bool open() const { return status == Status::Open; }
  std::string sentence() const {
    std::string s; for (const auto& w : said) s += (s.empty() ? "" : "; ") + w;
    return s;
  }
  double increment() const { return after.total - before.total; }
};

inline const char* name(Proposal::Status s) {
  switch (s) {
    case Proposal::Status::Open: return "open"; case Proposal::Status::Approved: return "approved"; case Proposal::Status::Rejected: return "rejected";
    case Proposal::Status::Stale: return "stale"; case Proposal::Status::Failed: return "failed";
  }
  return "open";
}

/** A measure that is a size of the part itself (the outcome contract measures these on the built pieces). */
inline bool isSizeMeasure(const std::string& m) { return m == "length" || m == "width" || m == "height" || m == "thickness" || m == "diameter"; }

/** What a sentence does, by its reading: "remove" for a part or copies taken away, "add" for something added, else "change". */
inline std::string kindOf(const nexa::application::Amendment& a) {
  if (a.measure == "removed" || a.measure == "taken") return "remove";
  if (a.has_reading) return "add";
  return "change";
}

/** The operation a sentence asks for, from its reading, with the part named as `g` names it. */
inline ProposedOperation operationOf(const nexa::application::Amendment& a, const nexa::knowledge::PhysicalGraph& g, const std::string& sentence) {
  ProposedOperation o;
  o.verb = kindOf(a); o.part_id = a.part_id;
  o.part = a.part_id.empty() ? std::string() : nexa::application::amendment_detail::nameOf(g, a.part_id);
  o.measure = a.relation.empty() ? a.measure : a.relation;
  o.value_m = isSizeMeasure(a.measure) ? a.value_m : 0.0;
  o.assumed = a.assumed.open();
  o.said = sentence;
  return o;
}

/** "version 3", or that nothing was approved yet. */
inline std::string versionWords(std::uint64_t v) { return v == 0 ? std::string("no approved design") : "version " + std::to_string(v); }

/** The proposal was made on a design that does not stand now: another version, or a world changed since. */
inline bool isStale(const Proposal& p, const Revisions& revisions, std::uint64_t worldHashNow) {
  return (revisions.empty() ? 0 : revisions.current().version) != p.base_version || worldHashNow != p.base_hash;
}

/** The first words of a sentence made the head of a line: "add one more floor" -> "Add one more floor". */
inline std::string asHeading(std::string s) {
  if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = static_cast<char>(s[0] - 'a' + 'A');
  return s;
}

/** What a change costs, as one line (`label`: "this change", or the draft's change named): the plinth area it adds or takes
 *  away priced, or - when it keeps the plinth area - not priced and why, never a zero (checkpoint F, the owner's answer 1;
 *  the review of 2026-11-07, checkpoint 3: "an unpriced change is not zero"). */
inline std::string changeCostLine(const CostEstimate& before, const CostEstimate& after, const std::string& label) {
  const double more = after.total - before.total;
  if (std::fabs(more) < 1.0)
    return label + ": not priced - the rates price a building by its plinth area, which this change keeps at " + cost_detail::num(after.area_m2)
         + " m2, so they cannot see it; a bill of quantities would, and NEXA has no schedule of rates of the place to price one";
  return label + ": estimated " + moneyWords(std::fabs(more), after.currency) + (more > 0.0 ? " more" : " less") + " (the plinth area " + cost_detail::num(before.area_m2)
       + " m2 becomes " + cost_detail::num(after.area_m2) + " m2)";
}

/** The short summary a person reads first (the owner's own example: "Add fourth floor: estimated X; revised total Y"). */
inline std::string proposalSummary(const Proposal& p, const EstimateContext& ctx) {
  std::string s = asHeading(p.sentence()) + ": ";
  if (!p.after.available) s += "not priced (" + (p.after.not_priced.empty() ? std::string("no rates") : p.after.not_priced.front()) + ")";
  else if (p.new_design) {
    // a whole design: its own estimate, beside what the design that stands costs when one does
    s += "estimated " + moneyWords(p.after.total, p.after.currency) + (p.before.available ? " (the one that stands: " + moneyWords(p.before.total, p.before.currency) + ")" : std::string());
    if (!p.after.complete) s += " (preliminary: " + std::to_string(p.after.not_priced.size()) + " kinds of work not priced)";
    // the draft changed in words: what the change itself costs, or that these rates cannot see it (2026-11-07)
    if (p.revises_draft && p.draft_before.available && !p.said.empty()) {
      const double more = p.after.total - p.draft_before.total;
      s += std::fabs(more) < 1.0 ? "; \"" + p.said.back() + "\" is not priced by these rates (the plinth area does not change)"
                                 : "; \"" + p.said.back() + "\" " + moneyWords(std::fabs(more), p.after.currency) + (more > 0.0 ? " more" : " less");
    }
  }
  else {
    const double more = p.increment();
    // a change the rates cannot see is not priced, never "INR 0 more" (checkpoint F, the owner's answer 1)
    if (std::fabs(more) < 1.0) s += "not priced by these rates (the plinth area does not change); the total stays " + moneyWords(p.after.total, p.after.currency) + " without it";
    else s += "estimated " + (more >= 0.0 ? moneyWords(more, p.after.currency) + (p.before.available ? " more" : "") : moneyWords(-more, p.after.currency) + " less")
            + "; revised total " + moneyWords(p.after.total, p.after.currency);
    if (!p.after.complete) s += " (incomplete: " + std::to_string(p.after.not_priced.size()) + " kinds of work not priced)";
  }
  const std::string budget = budgetWords(p.after, ctx);
  return s + "." + (budget.empty() ? std::string() : " " + asHeading(budget) + ".");
}

/** The proposal's cost in the lines of a reply: what the change adds or saves, the revised total, what is left out, the
 *  budget, the rates. A change that keeps the plinth area is said to cost nothing BY THESE RATES, with that reason: the
 *  document prices a building by its plinth area, so a flat roof or a moved window is not seen in it. */
inline std::vector<std::string> proposalCostLines(const Proposal& p, const EstimateContext& ctx) {
  std::vector<std::string> out;
  const CostEstimate& a = p.after;
  if (!a.available) { out.push_back("not priced: " + (a.not_priced.empty() ? std::string("no rates") : a.not_priced.front())); return out; }
  if (p.new_design) {
    // a whole design: the estimate as a built one is said, as the table (2026-11-07, checkpoint 3), and the budget in it;
    // nothing is "more" or "less" of a house not built - but a draft changed in words says what that change costs
    std::vector<std::string> lines = costTable(a, ctx);
    if (p.revises_draft && p.draft_before.available && !p.said.empty())
      lines.insert(lines.begin(), changeCostLine(p.draft_before, a, "this change to the draft (\"" + p.said.back() + "\")"));
    return lines;
  }
  const double more = p.increment();
  // a change the plinth-area rate cannot see is not priced, never "nothing more" (checkpoint F, the owner's answer 1: "Do not
  // say a room or roof change costs nothing just because a plinth-area rate does not change")
  out.push_back(changeCostLine(p.before, a, "this change"));
  out.push_back(std::fabs(more) < 1.0 ? "the total stays " + moneyWords(a.total, a.currency) + ", without this change in it"
                                      : "revised total " + moneyWords(a.total, a.currency) + " (now " + moneyWords(p.before.total, a.currency) + ")");
  for (const auto& c : a.lines) out.push_back(storeyLine(c, a.currency));   // the quantities after it, measured again (checkpoint 3)
  if (!a.not_priced.empty()) out.push_back("incomplete: not priced - " + notPricedNames(a));
  if (!a.local) out.push_back(a.local_words);   // checkpoint E: the rates are not the place's own, or nobody said where
  if (const std::string b = budgetWords(a, ctx); !b.empty()) out.push_back(b);
  out.push_back(ratesLine(a));
  return out;
}

/** What to say to it, last: what approves it, that words change it, what drops it. */
inline std::string proposalAsk(const Proposal& p, const EstimateContext& ctx) {
  const bool over = ctx.budget && p.after.available && p.after.total > *ctx.budget && (ctx.budget_currency.empty() || ctx.budget_currency == p.after.currency);
  return std::string("Not built yet: say \"") + (over ? "approve over budget" : "approve") + "\" to build it, change it in words, or say \"reject\".";
}

struct ProposeOutcome {
  enum class Result { Proposed, NothingChanges, Refused } result = Result::Refused;
  Proposal proposal;
  std::string reply;      // what the person is told
  WhatFits fits;          // refused by the plan itself: how much of what was added would build
};

/**
 * `sentence`: what the person said. `reading`: how it was read (the amendment). `amended`: the understanding after it,
 * amended and validated again by the caller as for any change. `revisions`: the standing design (its current revision).
 * `worldHash`: the world's content hash as it stands now (approval needs the same). `revising`: the open proposal the
 * sentence changes, or null for a new one on the standing design. `id`: the new proposal's id. `trialRevision`: a plan
 * revision number for the trial; nothing keeps it.
 */
inline ProposeOutcome proposeChange(const std::string& sentence, const nexa::application::Amendment& reading, nexa::application::UnderstandingResult amended,
                                    const Revisions& revisions, std::uint64_t worldHash, const Proposal* revising, std::uint64_t id, int trialRevision,
                                    const Planner& plan, const RateBook& book, const EstimateContext& ctx,
                                    const nexa::foundation::CancellationTokenPtr& cancel = nullptr) {
  ProposeOutcome out;
  if (revisions.empty()) { out.reply = "Nothing is built yet to change."; return out; }
  const auto& now = revisions.current();
  const std::string thing = nexa::application::amendment_detail::thingWord(now.understanding.validated.graph);
  nexa::application::PlanOutcome next = plan(amended.validated, trialRevision);
  nexa::application::NexaApplication::recordSelection(amended, next);
  const nexa::application::ConstructionAdmission adm = nexa::application::admitConstruction(amended.validated, next, cancel);
  if (!next.ok || !adm.accepted) {
    const std::string message = next.ok ? adm.message() : "No plan: " + next.detail;
    if (!next.ok) {
      const nexa::application::UnderstandingResult& from = revising ? revising->proposed : now.understanding;
      out.fits = whatFits(sentence, from, nexa::application::builtSizesOf(revising ? revising->plan : now.plan), trialRevision, plan, cancel);
      out.reply = refusalWords(out.fits, message);
    } else out.reply = "NEXA could not build that: " + plainReason(message);
    while (!out.reply.empty() && (out.reply.back() == ' ')) out.reply.pop_back();
    if (!out.reply.empty() && out.reply.back() != '.') out.reply += ".";
    out.reply += " Nothing is proposed; the " + thing + " stands as it was" + (revising ? ", and the proposal before stays open." : ".");
    return out;
  }
  Proposal p;
  p.id = id; p.base_version = now.version; p.base_hash = worldHash;
  p.kind = revising ? revising->kind : kindOf(reading);
  p.reading = reading;
  if (revising) { p.said = revising->said; p.explanation = revising->explanation; p.operations = revising->operations; }
  p.said.push_back(sentence);
  p.operations.push_back(operationOf(reading, amended.validated.graph, sentence));
  for (const auto& l : reading.explanation) p.explanation.push_back(l);
  p.validation.admitted = adm.accepted; p.validation.scope = next.gate.scope; p.validation.notes = adm.notes;
  p.diff = nexa::creation::diffPlans(now.plan, next.plan);
  if (p.diff.empty()) {
    // the plan did not change: "already that way" only when it is. A size asked for that the plan does not give is not
    // done, and the reply says the size the plan gives (2026-10-30, the owner's journey: "make the hall 5 m long" was
    // answered "the house is already that way", measured nowhere)
    if (reading.applied && !reading.part_id.empty() && isSizeMeasure(reading.measure)) {
      namespace ad = nexa::application::amendment_detail;
      const nexa::application::BuiltSizes sizes = nexa::application::builtSizesOf(next.plan);
      const auto it = sizes.find(reading.part_id);
      const bool known = it != sizes.end() && it->second.has(reading.measure);
      if (!known || std::fabs(it->second.m.at(reading.measure) - reading.value_m) >= 0.011) {
        const std::string name = ad::nameOf(amended.validated.graph, reading.part_id), how = ad::measureAdjective(reading.measure);
        out.reply = "NEXA cannot make the " + name + " " + ad::plainMetres(reading.value_m) + " " + how + " yet: the plan it makes would not change, and keeps the "
                  + name + (known ? " " + ad::plainMetres(it->second.m.at(reading.measure)) + " " + how : std::string(" as it is")) + ". Nothing is proposed; the " + thing
                  + " stands as it was" + (revising ? ", and the proposal before stays open." : ".");
        return out;
      }
    }
    out.result = ProposeOutcome::Result::NothingChanges;
    out.reply = "Nothing that is built would change: the " + thing + " is already that way." + (revising ? " The proposal is dropped." : "");
    return out;
  }
  p.words = nexa::creation::impactOf(p.diff, now.plan, next.plan).words(true);
  // what it would leave the thing without, said before it is approved, as a change said it once built (2026-10-23)
  if (const std::string lost = lostNeedsWords(now.plan, next.plan, thing, true); !lost.empty()) p.words += " " + lost;
  p.before = estimateCost(now.plan, book, ctx);
  p.after = estimateCost(next.plan, book, ctx);
  p.assumptions = next.plan.assumptions;
  p.proposed = std::move(amended);
  p.plan = std::move(next.plan);
  out.result = ProposeOutcome::Result::Proposed;
  out.reply = proposalSummary(p, ctx) + " " + p.words + " " + proposalAsk(p, ctx);
  out.proposal = std::move(p);
  return out;
}

/**
 * A whole design proposed (2026-10-30, checkpoint C of the owner's ruling: "My first brief produces a draft proposal ...
 * NEXA must not construct or replace the active house until I approve that proposal and its budget"). `planned` and
 * `adm`: its plan and admission, made by the caller as a final build's are (the caller answers a refusal as a refused
 * build always was; a refused plan is never proposed). The plan is built into a trial world for its checks, priced, and
 * NOT built. `revisions` and `worldHash`: what stands - nothing approved yet, or the design a new one would replace.
 * `revising`: the open design that words changed (its sentences go on), with `reading` how the words were read; null for
 * a design asked for afresh.
 */
inline ProposeOutcome proposeDesign(const std::string& sentence, nexa::application::UnderstandingResult understood, nexa::application::PlanOutcome planned,
                                    const nexa::application::ConstructionAdmission& adm, const Revisions& revisions, std::uint64_t worldHash,
                                    const Proposal* revising, const nexa::application::Amendment* reading, std::uint64_t id,
                                    const RateBook& book, const EstimateContext& ctx) {
  ProposeOutcome out;
  const std::string thing = nexa::application::amendment_detail::thingWord(understood.validated.graph);
  if (!planned.ok || !adm.accepted) {
    out.reply = "NEXA could not plan that so that it can be built: " + plainReason(planned.ok ? adm.message() : "No plan: " + planned.detail) + ". Nothing is proposed.";
    return out;
  }
  Proposal p;
  p.id = id; p.new_design = true; p.kind = "design";
  p.base_version = revisions.empty() ? 0 : revisions.current().version; p.base_hash = worldHash;
  if (revising) { p.said = revising->said; p.operations = revising->operations; p.explanation = revising->explanation; }
  p.said.push_back(sentence);
  if (reading) {
    p.reading = *reading;
    p.operations.push_back(operationOf(*reading, understood.validated.graph, sentence));
    for (const auto& l : reading->explanation) p.explanation.push_back(l);
  } else {
    ProposedOperation o; o.verb = "design"; o.part = thing; o.said = sentence;
    p.operations.push_back(o);
  }
  p.validation.admitted = adm.accepted; p.validation.scope = planned.gate.scope; p.validation.notes = adm.notes;
  p.assumptions = planned.plan.assumptions;
  const nexa::planning::CreationPlan standing = revisions.empty() ? nexa::planning::CreationPlan{} : revisions.current().plan;
  p.diff = nexa::creation::diffPlans(standing, planned.plan);
  p.trial = trialBuild(planned.plan);
  if (!p.trial->ok) { out.reply = "NEXA could not build that plan even apart from the screen: " + p.trial->detail + ". Nothing is proposed."; return out; }
  if (!revisions.empty()) p.before = estimateCost(standing, book, ctx);
  p.after = estimateCost(planned.plan, book, ctx);
  if (revising && revising->new_design) { p.revises_draft = true; p.draft_before = revising->after; }
  p.words = "This would build the " + thing + " (" + std::to_string(p.trial->state.ids.size()) + " pieces)"
          + (revisions.empty() ? std::string("; nothing is built yet.")
                               : " in place of the " + nexa::application::amendment_detail::thingWord(revisions.current().understanding.validated.graph) + " that stands ("
                                 + versionWords(p.base_version) + "), which stays as it is until you approve.");
  p.proposed = std::move(understood);
  p.plan = std::move(planned.plan);
  out.result = ProposeOutcome::Result::Proposed;
  out.reply = proposalSummary(p, ctx) + " " + p.words + " " + proposalAsk(p, ctx);
  out.proposal = std::move(p);
  return out;
}

/** Checked again when a whole design is approved (2026-10-31, checkpoint H of the owner's ruling: "Re-run validation before
 *  applying"): its understanding is validated anew against what the request asks - the same check admission runs on the
 *  current graph - and its plan and trial build must still be whole. Empty when they are; else why not, and nothing is built.
 *  A change needs no such call: the change path plans and admits it anew when it is approved. */
inline std::string revalidationBlocked(const Proposal& p) {
  if (!p.new_design) return {};
  if (p.plan.entities.empty() || !p.trial || !p.trial->ok) return "Checked again before building, its plan is not whole any more, so nothing was built.";
  const auto expected = nexa::application::anchorFor(p.proposed.validated.graph).expectations();
  const auto checked = nexa::knowledge::Validator().validate(p.proposed.validated.graph, true, expected);
  std::string why;
  for (int i = 0; i <= static_cast<int>(nexa::knowledge::Dimension::DimensionBounds); ++i) {
    const auto dimension = static_cast<nexa::knowledge::Dimension>(i);
    if (checked.assessment.of(dimension) == nexa::knowledge::Outcome::Pass) continue;
    for (const auto& d : checked.diagnostics) if (d.dimension == dimension && why.find(d.detail) == std::string::npos) why += (why.empty() ? "" : "; ") + d.detail;
    if (why.empty()) why = std::string("the ") + nexa::knowledge::name(dimension) + " check has not passed";
  }
  return why.empty() ? std::string() : "Checked again before building, it does not pass any more: " + why + ". Nothing was built.";
}

/** Why a proposal may not be built now, or empty when it may: it is not open, the design it was made on does not stand
 *  (another version, or the world changed since: `worldHashNow`), or it goes over the person's budget and they have not
 *  said it may. Checked before anything is written. */
inline std::string approvalBlocked(const Proposal& p, const Revisions& revisions, std::uint64_t worldHashNow, const EstimateContext& ctx, bool overBudgetSaid) {
  if (!p.open()) return "That proposal is " + std::string(name(p.status)) + "; there is nothing to approve. Say the change again to price it on what stands.";
  const std::uint64_t standing = revisions.empty() ? 0 : revisions.current().version;
  if (standing != p.base_version)
    return "That proposal was priced on " + versionWords(p.base_version) + (p.base_version == 0 ? std::string() : " of the design") + ", and "
         + versionWords(standing) + " stands now, so it was not built. Say the change again to price it on what stands.";
  if (worldHashNow != p.base_hash)
    return "What stands on screen has changed since that proposal was priced (" + versionWords(standing) + "), so it was not built. Say the change again to price it on what stands.";
  if (ctx.budget && p.after.available && p.after.total > *ctx.budget && (ctx.budget_currency.empty() || ctx.budget_currency == p.after.currency) && !overBudgetSaid)
    return "This would bring the total to " + moneyWords(p.after.total, p.after.currency) + ", over your budget of " + moneyWords(*ctx.budget, p.after.currency)
         + " by " + moneyWords(p.after.total - *ctx.budget, p.after.currency) + ". Say \"approve over budget\" to build it anyway, change it in words, or say \"reject\".";
  return {};
}

/** The words that approve, reject or approve beyond the budget (any letter case, a full stop or ! at the end). */
enum class ProposalWord { None, Approve, ApproveOverBudget, Reject };
inline ProposalWord proposalWord(std::string s) {
  for (auto& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  while (!s.empty() && (s.back() == '.' || s.back() == '!' || s.back() == ' ')) s.pop_back();
  while (!s.empty() && s.front() == ' ') s.erase(s.begin());
  for (const char* w : {"approve over budget", "approve it over budget", "build it over budget", "approve anyway", "build it anyway", "yes, over budget", "yes over budget"})
    if (s == w) return ProposalWord::ApproveOverBudget;
  for (const char* w : {"approve", "approve it", "approved", "approve this", "approve the proposal", "build it", "yes, build it", "yes build it", "go ahead and build it", "i approve", "i approve it"})
    if (s == w) return ProposalWord::Approve;
  for (const char* w : {"reject", "reject it", "rejected", "reject the proposal", "no, reject it", "no reject it", "drop it", "discard it", "cancel the proposal", "do not build it", "don't build it"})
    if (s == w) return ProposalWord::Reject;
  return ProposalWord::None;
}
/** While a proposal is open, a plain yes ("yes", "ok", "go ahead") approves it and a plain no ("no", "no thanks") rejects
 *  it, as the words above do; the same assent words NEXA already reads elsewhere (application/pending_ask.hpp). */
inline ProposalWord proposalWordOrAssent(const std::string& s) {
  if (const ProposalWord w = proposalWord(s); w != ProposalWord::None) return w;
  const std::vector<std::string> w = nexa::application::asking::wordsOf(nexa::application::asking::foldWords(s));
  if (nexa::application::asking::isAssent(w)) return ProposalWord::Approve;
  std::string joined; for (const auto& x : w) joined += (joined.empty() ? "" : " ") + x;
  for (const char* no : {"no", "nope", "no thanks", "no thank you", "not now"}) if (joined == no) return ProposalWord::Reject;
  return ProposalWord::None;
}

}  // namespace nexa::revision
