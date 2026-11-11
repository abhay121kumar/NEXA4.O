// One active house, every design a proposal first (2026-10-30, the owner's ruling of 20:30, checkpoints B, C and H of
// docs/baseline/ACTIVE-DESIGN-CHECKPOINTS-A-J-RECORD-2026-10-30.md): the design that is approved and stands is kept apart
// from any draft; a draft names the version AND the world it was made on, what it asks for operation by operation, what
// NEXA assumed and what the checks of a build said; nothing a draft does reaches the world; an approval is refused when the
// world it was made on does not stand - another version, or the same version changed behind it.
//
// Judged on the frozen Week-0 answer run1 through the product's own loader, planner, admission, synthesiser and the
// shared change path (nexa::revision), as unit_outcome_contract is.
//
//   argv[1] result json   argv[2] the fixture folder qa/tests/fixtures/baseline-v4-20261001
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/revision_history.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/knowledge/pack_location.hpp"
#include "nexa/revision/change_by_diff.hpp"
#include "nexa/revision/outcome_contract.hpp"
#include "nexa/revision/proposal.hpp"
#include "nexa/transactions/transaction_log.hpp"

using namespace nexa::knowledge;
using nexa::application::Amendment;
using nexa::application::amendUnderstanding;
using nexa::application::CompletionReport;
using nexa::application::NexaApplication;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::UnderstandingResult;
using nexa::application::WorldPlanningService;
using nexa::foundation::Id;

namespace {
struct RevisionSink final : nexa::revision::IRevisionWorld {
  nexa::world::World world{"active-design"};
  nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs, nullptr); }
  const nexa::world::World* view() const override { return &world; }
  bool undoGroup(const std::vector<std::uint64_t>& n) override { return log.undoGroup(world, n).has_value(); }
  bool redoGroup(const std::vector<std::uint64_t>& n) override { return log.redoGroup(world, n).has_value(); }
  bool canRedoGroup(const std::vector<std::uint64_t>& n) const override { return log.nextToRedo(n); }
  std::uint64_t newestTransaction() const override { return log.newest(); }
};
bool has(const std::string& s, const std::string& w) { return s.find(w) != std::string::npos; }
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "active-design-result.json";
  if (argc < 3) { h.check("arguments_given", false, "argv[2] the fixture folder"); return h.finish(result); }
  const std::filesystem::path dir = argv[2];
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  NexaApplication app(nullptr);
  UnderstandingResult u; const bool loaded = app.load((dir / "run1-20261001-0054.json").string(), u);
  h.check("A0_the_frozen_answer_loads", loaded);
  if (!loaded) return h.finish(result);
  const nexa::revision::Planner plan = [&](ValidatedPhysicalGraph& g, int rev) { CompletionReport r; return service.planWithCompletion(g, {}, {}, r, rev); };
  PlanOutcome first = plan(u.validated, 1);
  NexaApplication::recordSelection(u, first);
  const auto admitted = nexa::application::admitConstruction(u.validated, first);
  h.check("A1_the_home_is_admitted", first.ok && admitted.accepted, first.detail);
  if (!first.ok || !admitted.accepted) return h.finish(result);

  std::error_code ec;
  const nexa::knowledge::PackChoice vocab = nexa::knowledge::chooseVocabularyPack(nullptr, {dir, std::filesystem::current_path(ec)});
  const nexa::revision::RateBook book = vocab.path.empty() ? nexa::revision::RateBook{} : nexa::revision::RateBook::load(std::filesystem::path(vocab.path) / nexa::knowledge::kPlinthAreaRatesFile);
  nexa::revision::EstimateContext ctx; ctx.residential = true; ctx.structure = "rcc_frame"; ctx.structure_why = "the test's";

  // ---- B0: before anything is approved there is no active design; once a design stands, it is the history's current
  // revision with the world's content as it stands
  RevisionSink w; nexa::creation::UserEdits none; nexa::creation::SynthesisState state;
  nexa::revision::Revisions revs;
  const nexa::revision::ActiveDesign nothing = nexa::revision::activeDesignOf(revs, w.world.contentHash());
  { nexa::creation::Synthesiser synth(first.plan, w, none); for (const auto& o : synth.runAll(state)) if (!o.ok) h.check("B0_stage_builds", false, o.detail); }
  revs.start({"", u, first.plan, state, {}, w.log.newest()});
  const std::uint64_t hashStanding = w.world.contentHash();
  const nexa::revision::ActiveDesign active = nexa::revision::activeDesignOf(revs, hashStanding);
  h.check("B0_the_active_design_is_the_approved_version_and_the_world_as_it_stands",
          !nothing.exists() && nothing.version == 0 && active.exists() && active.version == revs.current().version && active.world_hash == hashStanding,
          std::to_string(nothing.version) + " / " + std::to_string(active.version));

  // ---- B1: a draft names its base version and world, the operation asked, what NEXA assumed, what the checks found; and
  // nothing of it reaches the world
  auto amended = [&](const UnderstandingResult& from, const nexa::planning::CreationPlan& at, const std::string& said, Amendment& a) {
    UnderstandingResult t = from; const nexa::application::BuiltSizes bs = nexa::application::builtSizesOf(at);
    a = amendUnderstanding(t.validated.graph, said, &bs); nexa::revision::revalidateAmended(t.validated); return t;
  };
  Amendment a1; const UnderstandingResult t1 = amended(u, first.plan, "make the first floor 50 cm taller", a1);
  const nexa::revision::ProposeOutcome p1 = nexa::revision::proposeChange("make the first floor 50 cm taller", a1, t1, revs, w.world.contentHash(), nullptr, 1, 2, plan, book, ctx);
  const bool proposed = p1.result == nexa::revision::ProposeOutcome::Result::Proposed;
  const nexa::revision::Proposal& d1 = p1.proposal;
  h.check("B1_a_draft_names_the_version_and_the_world_it_was_made_on",
          a1.applied && proposed && d1.base_version == active.version && d1.base_hash == hashStanding && !d1.new_design,
          (a1.applied ? std::string() : "not applied: " + a1.problem + " | ") + p1.reply.substr(0, 300));
  const bool oneOp = d1.operations.size() == 1;
  h.check("B1_a_draft_says_what_it_asks_for_as_an_operation_with_the_persons_words",
          oneOp && d1.operations[0].verb == "change" && d1.operations[0].part == "First Floor" && d1.operations[0].measure == "height"
          && std::fabs(d1.operations[0].value_m - 3.5) < 0.011 && d1.operations[0].said == "make the first floor 50 cm taller",
          oneOp ? d1.operations[0].verb + " " + d1.operations[0].part + " " + d1.operations[0].measure + " " + std::to_string(d1.operations[0].value_m) : std::to_string(d1.operations.size()) + " operations");
  h.check("B1_a_draft_keeps_what_the_checks_of_a_build_found_and_what_nexa_assumed",
          d1.validation.admitted && !d1.validation.scope.empty() && d1.assumptions == d1.plan.assumptions,
          d1.validation.scope + " | " + std::to_string(d1.assumptions.size()) + " assumptions");
  h.check("B1_nothing_a_draft_does_reaches_the_world", w.world.contentHash() == hashStanding && revs.current().version == active.version);

  // ---- B2: words said to an open draft add an operation to it; the base stays the design that stands
  Amendment a2; const UnderstandingResult t2 = amended(d1.proposed, d1.plan, "make the first floor 4 m tall", a2);
  const nexa::revision::ProposeOutcome p2 = proposed ? nexa::revision::proposeChange("make the first floor 4 m tall", a2, t2, revs, w.world.contentHash(), &d1, 2, 3, plan, book, ctx)
                                                     : nexa::revision::ProposeOutcome{};
  const nexa::revision::Proposal& d2 = p2.proposal;
  h.check("B2_a_changed_draft_keeps_each_operation_and_its_base",
          p2.result == nexa::revision::ProposeOutcome::Result::Proposed && d2.operations.size() == 2 && d2.operations[1].said == "make the first floor 4 m tall"
          && d2.base_version == active.version && d2.base_hash == hashStanding && w.world.contentHash() == hashStanding,
          p2.reply.substr(0, 300));

  // ---- B3: the same version, but the world changed behind the draft: the approval is refused as stale, by the world's
  // content (before 2026-10-30 21:00 only the version was compared, and this was approved)
  {
    std::string victim;
    for (const auto& [key, id] : revs.current().built.ids) { (void)id; victim = key; break; }
    nexa::transactions::WorldChangeSet cs; cs.description = "a change made behind the draft";
    cs.ops.push_back(nexa::transactions::ops::rename(revs.current().built.ids.at(victim), "renamed behind the draft"));
    const bool changed = !victim.empty() && w.log.apply(w.world, cs).ok();
    const std::string blocked = nexa::revision::approvalBlocked(d2, revs, w.world.contentHash(), ctx, true);
    h.control("B3_a_draft_made_on_a_world_that_changed_since_is_stale_even_on_the_same_version",
              changed && revs.current().version == active.version && nexa::revision::isStale(d2, revs, w.world.contentHash()) && has(blocked, "has changed since that proposal was priced"),
              blocked);
    w.log.undo(w.world);
    h.check("B3_the_world_back_as_it_was_the_draft_is_not_stale", w.world.contentHash() == hashStanding && !nexa::revision::isStale(d2, revs, w.world.contentHash())
            && nexa::revision::approvalBlocked(d2, revs, w.world.contentHash(), ctx, true).empty());
  }

  // ---- B4: a rejected draft cannot be approved, and the world is the approved one
  {
    nexa::revision::Proposal rejected = d2; rejected.status = nexa::revision::Proposal::Status::Rejected;
    const std::string blocked = nexa::revision::approvalBlocked(rejected, revs, w.world.contentHash(), ctx, true);
    h.check("B4_a_rejected_draft_builds_nothing", has(blocked, "rejected; there is nothing to approve") && w.world.contentHash() == hashStanding, blocked);
  }

  // ---- C: the first design is a proposal too (checkpoint C): planned, admitted, built APART from the world for its
  // checks, priced - and the world stays empty until it is approved; approved, the house built is the house checked
  {
    RevisionSink e; nexa::revision::Revisions none0;
    const std::uint64_t emptyHash = e.world.contentHash();
    const nexa::revision::ProposeOutcome pd = nexa::revision::proposeDesign(u.validated.graph.source_prompt, u, first, admitted, none0, emptyHash, nullptr, nullptr, 10, book, ctx);
    const bool made = pd.result == nexa::revision::ProposeOutcome::Result::Proposed;
    const nexa::revision::Proposal& dd = pd.proposal;
    h.check("C1_a_first_design_is_proposed_on_nothing_approved_and_an_empty_world",
            made && dd.new_design && dd.base_version == 0 && dd.base_hash == emptyHash && dd.operations.size() == 1 && dd.operations[0].verb == "design" && dd.validation.admitted,
            pd.reply.substr(0, 300));
    h.check("C1_its_plan_is_built_apart_from_the_world_and_priced_and_the_world_stays_empty",
            made && dd.trial && dd.trial->ok && !dd.trial->state.ids.empty() && dd.after.available && e.world.entities().empty() && e.world.contentHash() == emptyHash,
            made && dd.trial ? std::to_string(dd.trial->state.ids.size()) + " planned pieces, " + std::to_string(e.world.entities().size()) + " in the world" : "not made");
    // its reply: said as planned and checked, nothing built, and that nothing is built yet
    if (made && dd.trial) {
      const nexa::creation::SynthesisState emptyState;
      nexa::revision::OutcomeInputs in;
      in.said = u.validated.graph.source_prompt; in.result = nexa::revision::OutcomeContract::Result::Proposed; in.proposal = &dd;
      in.graph = &dd.proposed.validated.graph; in.gate = &dd.proposed.construction_gate; in.assessment = &dd.proposed.validated.assessment;
      in.plan = &dd.plan; in.built_sizes = nexa::application::builtSizesOf(dd.plan);
      in.world = &dd.trial->world; in.built = &dd.trial->state; in.planned_only = true;
      in.before = nexa::revision::fingerprintsOf(e.world, emptyState); in.after = nexa::revision::fingerprintsOf(e.world, emptyState);
      in.estimate_context = ctx; in.design_version = 0;
      const std::string r = nexa::revision::composeOutcome(in).reply();
      h.check("C2_the_proposal_says_what_would_be_built_checked_on_its_plan_and_that_nothing_is_built",
              has(r, "- proposed, not built: This would build") && has(r, "planned, not built") && has(r, "pieces planned, built apart from what is on screen")
              && has(r, "nothing on screen was built: it is as it was before the request (checked)") && has(r, "\nCost:\n- estimated ") && has(r, "Now: nothing is built yet; the proposal waits"),
              r.substr(0, 1800));
      // checkpoint E: nobody said where it is built, so the first proposal asks it - once, here - and its price says it is a
      // draft; said, the question is not asked again
      h.check("C2b_the_first_proposal_asks_where_it_is_built_and_its_price_says_the_local_price_is_unresolved",
              has(r, "Where will it be built? Say the town and the state") && has(r, "local price unresolved: you did not say where it is built"), r.substr(0, 2400));
      nexa::revision::Proposal placedDesign = dd; placedDesign.proposed.validated.graph.brief.place.name = "Odisha"; placedDesign.proposed.validated.graph.brief.place.in = "India";
      nexa::revision::OutcomeInputs placedIn = in; placedIn.proposal = &placedDesign; placedIn.graph = &placedDesign.proposed.validated.graph;
      const std::string rp = nexa::revision::composeOutcome(placedIn).reply();
      h.check("C2c_with_the_place_said_nothing_is_asked", !has(rp, "Where will it be built?"), rp.substr(0, 600));
      // checkpoint H (the owner's ruling: "Re-run validation before applying"): an approval checks the design again before
      // anything is built - one that still passes goes on; one whose understanding no longer passes, or whose plan is not
      // whole, is refused with why, and nothing is built
      h.check("H1_an_approved_design_that_still_passes_its_checks_goes_on", nexa::revision::revalidationBlocked(dd).empty(), nexa::revision::revalidationBlocked(dd));
      nexa::revision::Proposal broken = dd;
      nexa::knowledge::PhysicalPart orphan; orphan.id = "orphan_for_the_test"; orphan.name = "Orphan For The Test"; orphan.role = nexa::knowledge::PartRole::Equipment;
      broken.proposed.validated.graph.parts.push_back(orphan);
      const std::string why = nexa::revision::revalidationBlocked(broken);
      h.check("H2_an_approved_design_whose_understanding_no_longer_passes_is_refused_with_why", has(why, "does not pass any more") && has(why, "Nothing was built") && has(why, "orphan_for_the_test"), why);
      nexa::revision::Proposal planless = dd; planless.plan.entities.clear();
      h.check("H3_an_approved_design_whose_plan_is_not_whole_is_refused", has(nexa::revision::revalidationBlocked(planless), "not whole"), nexa::revision::revalidationBlocked(planless));
    }
    // words change the open design: planned and checked again, still on nothing approved, still nothing built
    Amendment aw; UnderstandingResult tw = dd.proposed;
    { const nexa::application::BuiltSizes bs = nexa::application::builtSizesOf(dd.plan); aw = amendUnderstanding(tw.validated.graph, "make the first floor 50 cm taller", &bs); nexa::revision::revalidateAmended(tw.validated); }
    PlanOutcome pw = plan(tw.validated, 20); NexaApplication::recordSelection(tw, pw);
    const auto admw = nexa::application::admitConstruction(tw.validated, pw);
    const nexa::revision::ProposeOutcome pd2 = made ? nexa::revision::proposeDesign("make the first floor 50 cm taller", tw, pw, admw, none0, e.world.contentHash(), &dd, &aw, 11, book, ctx)
                                                    : nexa::revision::ProposeOutcome{};
    const nexa::revision::Proposal& dd2 = pd2.proposal;
    h.check("C3_words_change_the_open_design_and_nothing_is_built",
            aw.applied && pd2.result == nexa::revision::ProposeOutcome::Result::Proposed && dd2.new_design && dd2.operations.size() == 2 && dd2.operations[1].measure == "height"
            && dd2.base_version == 0 && e.world.entities().empty(),
            (aw.applied ? std::string() : "not applied: " + aw.problem + " | ") + pd2.reply.substr(0, 300));
    // what the words cost on the draft is said too: a storey made taller keeps the plinth area, so these rates cannot see it,
    // and it is said not priced - never a zero, never only the draft's total again (the owner's review of 2026-11-07,
    // checkpoint 3: "an unpriced change is not zero"; the owner's run of 17:15 said only the total after "make roof flat")
    {
      std::string costLines; for (const auto& l : nexa::revision::proposalCostLines(dd2, ctx)) costLines += l + " | ";
      const std::string summary = nexa::revision::proposalSummary(dd2, ctx);
      h.check("C3b_a_change_to_the_draft_says_what_it_costs_and_an_unpriced_one_is_never_zero",
              dd2.revises_draft && dd2.after.available && has(costLines, "this change to the draft (\"make the first floor 50 cm taller\"): not priced - ")
                  && has(summary, "\"make the first floor 50 cm taller\" is not priced by these rates") && !has(summary, "INR 0") && !has(costLines, "INR 0 "),
              summary.substr(0, 400) + " || " + costLines.substr(0, 400));
    }
    // approved: the plan its checks were made on is built for real, and becomes the active design; what is built is
    // exactly the house that was checked apart from the world
    const std::string ok = made ? nexa::revision::approvalBlocked(dd2, none0, e.world.contentHash(), ctx, true) : std::string("not made");
    nexa::creation::SynthesisState built2;
    bool builtOk = ok.empty();
    if (builtOk) { nexa::creation::Synthesiser synth(dd2.plan, e, none); for (const auto& o : synth.runAll(built2)) if (!o.ok) builtOk = false; }
    if (builtOk) none0.start({"", dd2.proposed, dd2.plan, built2, {}, e.log.newest()});
    const nexa::revision::ActiveDesign nowActive = nexa::revision::activeDesignOf(none0, e.world.contentHash());
    // piece by piece, each piece's own content (the worlds' own names differ, so their whole hashes do)
    const bool sameHouse = builtOk && nexa::revision::fingerprintsOf(e.world, built2).by_key == nexa::revision::fingerprintsOf(dd2.trial->world, dd2.trial->state).by_key;
    h.check("C4_approved_the_design_is_built_and_becomes_the_active_one_the_house_that_was_checked",
            builtOk && nowActive.exists() && !e.world.entities().empty() && sameHouse,
            ok + " | " + std::to_string(e.world.entities().size()) + " pieces, the same as checked: " + (sameHouse ? "yes" : "no"));
    // the first proposal, made before its own revision, is stale now: another design stands
    h.check("C5_an_earlier_draft_of_the_design_is_stale_once_a_design_stands",
            nexa::revision::isStale(dd, none0, e.world.contentHash()) && has(nexa::revision::approvalBlocked(dd, none0, e.world.contentHash(), ctx, true), "stands now, so it was not built"));
  }

  // ---- K1 (2026-10-31, the owner's own run of the app: "add a bedroom 50 m wide" became a part CALLED "bedroom 50 m
  //      wide", 0.6 m wide, standing on the roof, and was proposed): a size said with the thing is the thing's size, read by
  //      the size reader on the part just added; a stated size no side of the plot can hold is refused by the plan, with the
  //      size and the plot named - the owner's "failed candidate" of answer 16
  { UnderstandingResult g = u; const nexa::application::BuiltSizes bs = nexa::application::builtSizesOf(first.plan);
    const Amendment k1 = amendUnderstanding(g.validated.graph, "add a bedroom 4 m wide", &bs);
    const nexa::knowledge::PhysicalPart* room = k1.applied ? g.validated.graph.part(k1.part_id) : nullptr;
    bool widthStated = false;
    for (const auto& d : g.validated.graph.dimensions) if (room && d.part == room->id && d.measure == nexa::knowledge::Measure::Width && d.provenance == Provenance::UserStated && std::fabs(d.si() - 4.0) < 0.001) widthStated = true;
    std::string words; for (const auto& l : k1.explanation) words += l + " ";
    h.check("K1_a_size_said_with_the_thing_added_is_its_size_not_its_name",
            k1.applied && room && room->name.find(" m ") == std::string::npos && room->role == PartRole::Space && widthStated && has(words, "Added a bedroom"),
            (room ? room->name : std::string("no part")) + " | " + words + k1.problem);
    UnderstandingResult gk = u; gk.validated.graph.brief.site_m = {12.19, 9.14};
    const Amendment k2 = amendUnderstanding(gk.validated.graph, "add a bedroom 50 m wide", &bs);
    nexa::revision::revalidateAmended(gk.validated);
    const PlanOutcome pk = plan(gk.validated, 30);
    h.check("K1_a_stated_size_no_side_of_the_plot_can_hold_is_refused_by_the_plan_with_the_size_and_the_plot_named",
            k2.applied && !pk.ok && pk.error_code == "PLOT_TOO_SMALL" && has(pk.detail, "50.00 m wide") && has(pk.detail, "12.19 m by 9.14 m"),
            (pk.ok ? std::string("planned ok") : pk.error_code + ": " + pk.detail) + " | " + k2.problem);
  }

  // ---- K2 (2026-11-04, the owner's own sentences of 2026-10-31 17:48 to 17:49, typed as they were typed): "add 1floor more"
  //      put a block called "1floor more" on the roof; "i want to create one more floor , means total 2 floor" was refused
  //      on the word "i"; a word NEXA has no kind for was built as a block. Now: a number glued to a word is two words, a
  //      "more" after the thing says how it is added, a person's opening words are not the request, "create one more"
  //      adds, a restated total is held against the result, a room's name is a room, and a thing NEXA has no word for is
  //      still added as a plain block (the owner's "chimini" of 21-23 Oct) with the reply saying so - while a new thing to
  //      make ("Create a small two-storey family home ...") is no add.
  { const nexa::application::BuiltSizes bs = nexa::application::builtSizesOf(first.plan);
    auto floorsOf = [](const nexa::knowledge::PhysicalGraph& g) { int n = 0; for (const auto& p : g.parts) if (p.role == PartRole::Level) n += std::max(1, p.count); return n; };
    auto words = [](const Amendment& x) { std::string s; for (const auto& l : x.explanation) s += l + " "; return s + x.problem; };
    const int floors = floorsOf(u.validated.graph);
    { UnderstandingResult g = u; const Amendment a = amendUnderstanding(g.validated.graph, "add 1floor more", &bs);
      bool block = false; for (const auto& p : g.validated.graph.parts) if (p.name.find("1floor") != std::string::npos || p.name.find("more") != std::string::npos) block = true;
      h.check("K2_add_1floor_more_adds_one_floor_on_top_and_no_part_called_1floor_more", a.applied && floorsOf(g.validated.graph) == floors + 1 && !block, words(a)); }
    { UnderstandingResult g = u; const Amendment a = amendUnderstanding(g.validated.graph, "i want to create one more floor , means total 2 floor", &bs);
      h.check("K2_i_want_to_create_one_more_floor_adds_one_and_holds_the_total_said_against_it",
              a.applied && floorsOf(g.validated.graph) == floors + 1 && has(words(a), "You said 2 floors in total; there are now " + std::to_string(floors + 1)), words(a)); }
    { UnderstandingResult g = u; const Amendment a = amendUnderstanding(g.validated.graph, "make another bedroom", &bs);
      int rooms = 0; for (const auto& p : g.validated.graph.parts) if (p.role == PartRole::Space && nexa::planning::vocabulary::holdsAll(p.name, "bedroom")) rooms += std::max(1, p.count);
      h.check("K2_make_another_bedroom_adds_a_bedroom", a.applied && rooms >= 1, words(a)); }
    { UnderstandingResult g = u; const Amendment a = amendUnderstanding(g.validated.graph, "add a toilet", &bs);
      const nexa::knowledge::PhysicalPart* t = a.applied ? g.validated.graph.part(a.part_id) : nullptr;
      h.check("K2_add_a_toilet_adds_a_room_on_a_floor_not_a_block_on_the_roof", t && t->role == PartRole::Space, words(a)); }
    { UnderstandingResult g = u; const Amendment a = amendUnderstanding(g.validated.graph, "add a balcony", &bs);
      h.check("K2_a_thing_nexa_has_no_word_for_is_added_as_a_plain_block_and_the_reply_says_so",
              a.applied && has(words(a), "NEXA does not know what a balcony is, so it is a plain block"), words(a)); }
    { UnderstandingResult g = u; const Amendment a = amendUnderstanding(g.validated.graph, "Create a small two-storey family home with a ground floor and a first floor.", &bs);
      h.check("K2_a_new_thing_to_make_is_no_add", !a.applied && floorsOf(g.validated.graph) == floors, words(a)); }
  }

  // ---- K3 (2026-11-04, the live run of the owner's words at 04:46, the answer kept as a fixture): the model named the roof
  //      "Roofing"; "make roof flat" was read as "make Living Room flat" ("roof" one letter from "room") and the Living Room
  //      was made flat, and "add a balcony" asked where it should go. Now the one part whose name is built on the word said is
  //      that part, a word that is itself a kind of part is no slip for a name of another kind, and a roofing is the top.
  { UnderstandingResult r; const bool got = app.load((dir.parent_path() / "owner-briefs-20261030" / "owner-brief-25-lakh-live-answer-20261104-0446.json").string(), r);
    h.check("K3_the_live_answer_of_04_46_loads", got);
    if (got) {
      auto words = [](const Amendment& x) { std::string s; for (const auto& l : x.explanation) s += l + " "; return s + x.problem + " " + x.suggestion; };
      { UnderstandingResult g = r; const Amendment a = amendUnderstanding(g.validated.graph, "make roof flat");
        const nexa::knowledge::PhysicalPart* p = a.applied ? g.validated.graph.part(a.part_id) : nullptr;
        h.check("K3_make_roof_flat_makes_the_roofing_flat_not_the_living_room",
                p && p->name == "Roofing" && has(words(a), "The Roofing is now flat") && !has(words(a), "Living Room"), words(a)); }
      { const nexa::knowledge::PhysicalPart* near = nexa::application::amendment_detail::nearestPart(r.validated.graph, "roof");
        h.check("K3_roof_is_no_slip_for_room", !near || near->name != "Living Room", near ? near->name : std::string("none")); }
      { UnderstandingResult g = r; const Amendment a = amendUnderstanding(g.validated.graph, "add a balcony");
        h.check("K3_add_a_balcony_goes_on_the_roofing_not_a_question", a.applied && has(words(a), "Roofing"), words(a)); }
    }
  }
  return h.finish(result);
}
