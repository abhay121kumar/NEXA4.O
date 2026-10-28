// The outcome contract (2026-10-28, plan docs/roadmap/NEXA-OUTCOME-CONTRACT-CHECKPOINT-PLAN-2026-10-28.md): every reply
// says Requested / Assumed / Verified / Now, point-wise and in that order; the assumptions carry their level; what is
// verified is measured on the BUILT world (the plan's difference held against every piece's own content before and
// after, the named part measured on its pieces), never taken from the words; a refused or failed change is said with
// nothing changed, checked; take back is checked exact; "explain" gives the whole account; the ledger keeps one line
// per sentence and the six measures of the first minute.
//
// Judged on the frozen Week-0 answer run1 through the product's own loader, planner, admission, synthesiser and the
// shared change path (nexa::revision), as unit_modification is. A detection control changes a piece behind the plan's
// back and the contract must say so.
//
//   argv[1] result json   argv[2] the fixture folder qa/tests/fixtures/baseline-v4-20261001   argv[3] a scratch folder for the ledger
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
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
#include "nexa/revision/change_by_diff.hpp"
#include "nexa/revision/outcome_contract.hpp"
#include "nexa/transactions/transaction_log.hpp"

using namespace nexa::knowledge;
using nexa::application::Amendment;
using nexa::application::amendUnderstanding;
using nexa::application::AssumptionLevel;
using nexa::application::CompletionReport;
using nexa::application::NexaApplication;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::UnderstandingResult;
using nexa::application::WorldPlanningService;
using nexa::foundation::Id;
using nexa::revision::CheckKind;
using nexa::revision::CheckStatus;
using nexa::revision::composeOutcome;
using nexa::revision::Fingerprints;
using nexa::revision::fingerprintsOf;
using nexa::revision::OutcomeContract;
using nexa::revision::OutcomeInputs;

namespace {
struct RevisionSink final : nexa::revision::IRevisionWorld {
  nexa::world::World world{"outcome"};
  nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs, nullptr); }
  const nexa::world::World* view() const override { return &world; }
  bool undoGroup(const std::vector<std::uint64_t>& n) override { return log.undoGroup(world, n).has_value(); }
  bool redoGroup(const std::vector<std::uint64_t>& n) override { return log.redoGroup(world, n).has_value(); }
  bool canRedoGroup(const std::vector<std::uint64_t>& n) const override { return log.nextToRedo(n); }
  std::uint64_t newestTransaction() const override { return log.newest(); }
};
struct FailingSink final : nexa::revision::IRevisionWorld {
  RevisionSink& inner; int failAt; int submits = 0;
  FailingSink(RevisionSink& i, int at) : inner(i), failAt(at) {}
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override {
    if (++submits == failAt) return nexa::foundation::Result<nexa::transactions::AppliedChange>::failure("TEST_WORLD_REFUSED", "the world refused this write on purpose");
    return inner.submit(cs);
  }
  const nexa::world::World* view() const override { return inner.view(); }
  bool undoGroup(const std::vector<std::uint64_t>& n) override { return inner.undoGroup(n); }
  bool redoGroup(const std::vector<std::uint64_t>& n) override { return inner.redoGroup(n); }
  bool canRedoGroup(const std::vector<std::uint64_t>& n) const override { return inner.canRedoGroup(n); }
  std::uint64_t newestTransaction() const override { return inner.newestTransaction(); }
};
bool has(const std::string& s, const std::string& w) { return s.find(w) != std::string::npos; }
std::size_t at(const std::string& s, const char* w) { const auto p = s.find(w); return p == std::string::npos ? std::string::npos : p; }
/** Every line after a heading begins "- " and the four headings stand in the owner's order. */
bool pointWiseInOrder(const std::string& r, std::string& why) {
  const std::size_t a = at(r, "Requested:"), b = at(r, "\nAssumed:"), c = at(r, "\nVerified:"), d = at(r, "\nNow: ");
  if (!(a == 0 && b != std::string::npos && c != std::string::npos && d != std::string::npos && a < b && b < c && c < d)) { why = "headings out of order or missing"; return false; }
  std::size_t from = 0;
  while (from < r.size()) {
    std::size_t end = r.find('\n', from); if (end == std::string::npos) end = r.size();
    const std::string line = r.substr(from, end - from);
    const bool heading = line.rfind("Requested:", 0) == 0 || line.rfind("Assumed:", 0) == 0 || line.rfind("Verified:", 0) == 0 || line.rfind("Now: ", 0) == 0;
    if (!heading && line.rfind("- ", 0) != 0) { why = "not a point: " + line.substr(0, 80); return false; }
    from = end + 1;
  }
  return true;
}
const nexa::revision::Check* checkOf(const OutcomeContract& c, CheckKind k) { for (const auto& v : c.verified) if (v.kind == k) return &v; return nullptr; }
std::size_t levelCount(const OutcomeContract& c, AssumptionLevel l) { std::size_t n = 0; for (const auto& a : c.assumed) if (a.level == l) ++n; return n; }
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "outcome-contract-result.json";
  if (argc < 4) { h.check("arguments_given", false, "argv[2] the fixture folder, argv[3] a scratch folder"); return h.finish(result); }
  const std::filesystem::path dir = argv[2], scratch = argv[3];
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  NexaApplication app(nullptr);
  UnderstandingResult u; const bool loaded = app.load((dir / "run1-20261001-0054.json").string(), u);
  h.check("A0_the_frozen_answer_loads", loaded);
  if (!loaded) return h.finish(result);
  const nexa::revision::Planner plan = [&](ValidatedPhysicalGraph& g, int rev) { CompletionReport r; return service.planWithCompletion(g, {}, {}, r, rev); };
  PlanOutcome first = plan(u.validated, 1);
  NexaApplication::recordSelection(u, first);
  const auto admitted = nexa::application::admitConstruction(u.validated, first);
  h.check("A1_the_home_is_admitted", first.ok && admitted.accepted && first.gate.passed, first.detail);
  if (!first.ok || !admitted.accepted) return h.finish(result);
  RevisionSink w; nexa::creation::UserEdits none; nexa::creation::SynthesisState state;
  { nexa::creation::Synthesiser synth(first.plan, w, none); for (const auto& o : synth.runAll(state)) if (!o.ok) h.check("A1_stage_builds", false, o.detail); }
  nexa::revision::Revisions revs;
  revs.start({"", u, first.plan, state, {}, w.log.newest()});
  const std::uint64_t h0 = w.world.contentHash();

  // ---- B: the build's contract
  OutcomeContract b;
  {
    OutcomeInputs in; in.said = u.validated.graph.source_prompt; in.result = OutcomeContract::Result::Built; in.graph = &u.validated.graph; in.plan = &first.plan;
    in.gate = &first.gate; in.assessment = &u.validated.assessment; in.world = &w.world; in.built = &state; in.after = fingerprintsOf(w.world, state);
    in.built_sizes = nexa::application::builtSizesOf(first.plan); in.limitations = first.plan.limitations; in.seconds = 12.5; in.old_reply = "the older account";
    b = composeOutcome(in);
  }
  const std::string br = b.reply();
  std::printf("BUILD REPLY\n%s\n", br.c_str());
  { std::string why; h.check("B1_the_reply_is_the_four_blocks_point_wise_in_the_owners_order", pointWiseInOrder(br, why), why); }
  h.check("B2_requested_names_the_thing_the_parts_named_and_the_floors_counted", has(br, "two-storey family home") && has(br, "with ground floor") && has(br, "with first floor") && has(br, "2 floors"), br);
  h.check("B3_assumed_carries_levels_a_visible_one_and_a_safe_default_and_none_asked_first_on_a_build",
          levelCount(b, AssumptionLevel::Visible) >= 1 && levelCount(b, AssumptionLevel::SafeDefault) >= 1 && levelCount(b, AssumptionLevel::AskFirst) == 0
          && has(br, "assumed, check it: ") && has(br, "NEXA's usual rule, safe to change: ") && has(br, "added "),
          std::to_string(levelCount(b, AssumptionLevel::Visible)) + " visible, " + std::to_string(levelCount(b, AssumptionLevel::SafeDefault)) + " safe");
  {
    const auto* intent = checkOf(b, CheckKind::Intent); const auto* geo = checkOf(b, CheckKind::Geometric); const auto* con = checkOf(b, CheckKind::Constraint);
    const auto* reg = checkOf(b, CheckKind::Regulatory); const auto* build = checkOf(b, CheckKind::Construction);
    h.check("B4_verified_has_every_kind_the_intent_and_the_pieces_passed_and_construction_needs_a_professional",
            intent && geo && con && reg && build && intent->status == CheckStatus::Passed && geo->status == CheckStatus::Passed && build->status == CheckStatus::NeedsProfessional
            && has(geo->what, "planned pieces stand, counted in the built world") && has(geo->what, "it reaches ") && (reg->status == CheckStatus::Flagged || reg->status == CheckStatus::NotChecked)
            && has(build->what, "architect or engineer") && has(br, "needs a professional: "),
            br);
    h.check("B4_the_count_of_standing_pieces_is_the_worlds", geo && has(geo->what, std::to_string(state.ids.size()) + " of " + std::to_string(first.plan.entities.size())), geo ? geo->what : "");
  }
  h.check("B5_now_is_one_line_from_the_parts_roles_and_the_world", has(b.now, "2 floors") && has(b.now, std::to_string(w.world.entities().size()) + " pieces") && b.now.find('\n') == std::string::npos && has(br, "say \"explain\""), b.now);
  {
    const std::string ex = b.explain();
    h.check("B6_explain_gives_every_assumption_with_its_level_reason_and_sentence_the_checks_by_kind_the_record_and_the_older_words",
            has(ex, "[visible]") && has(ex, "[safe default]") && has(ex, "To change it, say: ") && has(ex, "construction, needs a professional") && has(ex, "Record: attempted the first build") && has(ex, "the older account"), ex.substr(0, 400));
    const nexa::foundation::Json j = b.toJson();
    // six checks on a build: intent, the pieces, the arrangement's rules and the parts' consistency (both constraint), the documents, construction
    h.check("B7_the_record_is_json_with_the_blocks", j.value("result", std::string()) == "built" && j.at("verified").size() == 6 && j.at("reply").get<std::string>() == br, j.value("result", std::string()) + " | verified " + std::to_string(j.at("verified").size()) + " | reply same " + (j.at("reply").get<std::string>() == br ? "yes" : "no"));
    h.check("B7_and_the_counts", j.at("pieces_after").get<std::size_t>() == w.world.entities().size(), j.at("pieces_after").dump());
  }

  // ---- C: the kill sentence through the shared change path, verified on the world
  const nexa::application::BuiltSizes built0 = nexa::application::builtSizesOf(first.plan);
  const Fingerprints fp0 = fingerprintsOf(w.world, revs.current().built);
  const std::vector<nexa::revision::StatedFact> stated0 = nexa::revision::statedFactsOf(u.validated.graph);
  UnderstandingResult t1 = u;
  const Amendment a1 = amendUnderstanding(t1.validated.graph, "Make the first floor 50 cm taller.", &built0);
  nexa::revision::revalidateAmended(t1.validated);
  const nexa::revision::ChangeOutcome c1 = nexa::revision::changeByDiff("Make the first floor 50 cm taller.", t1, 2, plan, revs, w, none);
  h.check("C0_the_kill_sentence_is_applied", a1.applied && c1.applied(), c1.message);
  const std::uint64_t h1 = w.world.contentHash();
  OutcomeContract c;
  {
    OutcomeInputs in; in.said = "Make the first floor 50 cm taller."; in.result = OutcomeContract::Result::Changed; in.graph = &t1.validated.graph; in.plan_before = &first.plan; in.plan = &revs.current().plan;
    in.amendment = &a1; in.change = &c1; in.world = &w.world; in.built = &revs.current().built; in.before = fp0; in.after = fingerprintsOf(w.world, revs.current().built);
    in.built_sizes = nexa::application::builtSizesOf(revs.current().plan); in.stated_before = stated0; in.seconds = 0.4; in.old_reply = a1.explanation.empty() ? "" : a1.explanation.front() + " " + c1.words;
    in.limitations = revs.current().plan.limitations;
    c = composeOutcome(in);
  }
  const std::string cr = c.reply();
  std::printf("CHANGE REPLY\n%s\n", cr.c_str());
  { std::string why; h.check("C1_the_changes_reply_is_the_four_blocks_point_wise", pointWiseInOrder(cr, why), why); }
  h.check("C2_requested_is_the_sentence_and_nexas_reading_of_it", has(cr, "- Make the first floor 50 cm taller.") && has(cr, "3.5 m tall"), cr);
  {
    const auto* intent = checkOf(c, CheckKind::Intent);
    std::printf("INTENT %s | %s\n", intent ? nexa::revision::name(intent->status) : "none", intent ? intent->what.c_str() : "");
    {   // the numbers the measurement stands on, for the record
      const Id storey = revs.current().built.ids.count("first_floor") ? revs.current().built.ids.at("first_floor") : nexa::foundation::kNoId;
      nexa::foundation::Aabb all; if (storey != nexa::foundation::kNoId) for (const auto& bx : nexa::world::occupancy(w.world, storey)) all.add(bx);
      const nexa::foundation::Transform t = storey != nexa::foundation::kNoId ? nexa::world::worldTransform(w.world, storey) : nexa::foundation::Transform{};
      std::printf("FIRST FLOOR base z %.3f, pieces from z %.3f to %.3f, own geometry %s\n", t.position.z, all.min.z, all.max.z, storey != nexa::foundation::kNoId && nexa::world::geometryOf(w.world, storey) ? "yes" : "no");
    }
    h.check("C3_the_named_part_is_measured_on_its_built_pieces_against_what_was_asked", intent && intent->status == CheckStatus::Passed && has(intent->what, "asked 3.5 m tall") && has(intent->what, "(measured)") && c.intent_verified, intent ? intent->what : "no intent check");
  }
  {
    const auto* geo = checkOf(c, CheckKind::Geometric);
    const auto& d = c1.regeneration.diff;
    h.check("C4_the_plans_difference_is_held_against_every_piece_and_the_untouched_ones_are_identical",
            geo && geo->status == CheckStatus::Passed && c.preservation_checked && c.preserved_all && c.preserved_pieces + c.moved_with_parent_pieces == d.unchanged.size() && c.moved_with_parent_pieces == d.repositioned.size()
            && c.overreached_pieces == 0 && c.changed_pieces == d.changed.size()
            && has(geo->what, "the Walls on the First Floor") && has(geo->what, "the Roof") && has(geo->what, "Nothing else") && has(geo->what, "untouched pieces identical") && has(geo->what, "moved with their parent and stand where they stood"),
            geo ? geo->what : "no geometric check");
    h.check("C4_the_words_of_the_change_stand_inside_verified", has(cr, "Nothing else") && has(cr, "untouched pieces identical"), cr);
  }
  h.check("C5_every_kind_is_said_and_construction_still_needs_a_professional", checkOf(c, CheckKind::Intent) && checkOf(c, CheckKind::Geometric) && checkOf(c, CheckKind::Constraint) && checkOf(c, CheckKind::Regulatory)
          && checkOf(c, CheckKind::Construction) && checkOf(c, CheckKind::Construction)->status == CheckStatus::NeedsProfessional, cr);
  h.check("C6_now_counts_the_pieces_of_the_changed_world", has(c.now, std::to_string(w.world.entities().size()) + " pieces"), c.now);
  h.check("C7_the_record_says_what_was_attempted_and_changed", has(c.attempted, "Make the first floor") && has(c.changed, "the Walls on the First Floor") && c.failed.empty(), c.attempted + " | " + c.changed);

  // ---- D: the detection control - a piece changed behind the plan's back is said, never hidden
  {
    const auto& d = c1.regeneration.diff;
    // an untouched piece that did not move with a parent: its own content must stay, and a change to it must be seen
    std::string victim; for (const auto& k : d.unchanged) if (std::find(d.repositioned.begin(), d.repositioned.end(), k) == d.repositioned.end()) { victim = k; break; }
    const Id id = revs.current().built.ids.at(victim);
    nexa::transactions::WorldChangeSet cs; cs.description = "a change made behind the plan's back";
    cs.ops.push_back(nexa::transactions::ops::rename(id, "renamed behind the plan's back"));
    const bool applied = w.log.apply(w.world, cs).ok();
    OutcomeInputs in; in.said = "Make the first floor 50 cm taller."; in.result = OutcomeContract::Result::Changed; in.graph = &t1.validated.graph; in.plan_before = &first.plan; in.plan = &revs.current().plan;
    in.amendment = &a1; in.change = &c1; in.world = &w.world; in.built = &revs.current().built; in.before = fp0; in.after = fingerprintsOf(w.world, revs.current().built);
    in.built_sizes = nexa::application::builtSizesOf(revs.current().plan);
    const OutcomeContract bad = composeOutcome(in);
    const auto* geo = checkOf(bad, CheckKind::Geometric);
    h.control("D1_a_piece_changed_that_the_plan_did_not_name_turns_the_geometric_check_red_and_is_named",
              applied && geo && geo->status == CheckStatus::Failed && bad.overreached_pieces == 1 && !bad.preserved_all && has(geo->what, "changed that the plan did not name") && has(geo->what, "renamed behind the plan's back") && has(bad.failed, "differs"),
              geo ? geo->what : "no geometric check");
    w.log.undo(w.world);
    h.check("D1_the_control_is_undone", w.world.contentHash() == h1);
  }

  // ---- E: a refused change says nothing changed, checked; what fits is asked first
  {
    UnderstandingResult t2 = revs.current().understanding;
    const nexa::application::BuiltSizes built1 = nexa::application::builtSizesOf(revs.current().plan);
    const Fingerprints before = fingerprintsOf(w.world, revs.current().built);
    const Amendment a2 = amendUnderstanding(t2.validated.graph, "make the first floor 50 metres taller", &built1);
    OutcomeInputs in; in.said = "make the first floor 50 metres taller"; in.result = OutcomeContract::Result::Refused; in.graph = &revs.current().understanding.validated.graph; in.plan = &revs.current().plan; in.plan_before = &revs.current().plan;
    in.amendment = &a2; in.world = &w.world; in.built = &revs.current().built; in.before = before; in.after = fingerprintsOf(w.world, revs.current().built); in.old_reply = a2.problem; in.built_sizes = built1;
    const OutcomeContract r = composeOutcome(in);
    const std::string rr = r.reply();
    std::printf("REFUSED REPLY\n%s\n", rr.c_str());
    const auto* geo = checkOf(r, CheckKind::Geometric);
    h.check("E1_a_refused_change_says_why_under_requested_and_that_nothing_changed_checked_by_content",
            !a2.applied && has(rr, "- not done: ") && has(rr, "too tall") && geo && geo->status == CheckStatus::Passed && has(geo->what, "same content") && r.restored == "nothing to restore: nothing was changed" && w.world.contentHash() == h1,
            rr);
    // what fits, asked first: the fits record as the change path fills it
    nexa::revision::ChangeOutcome fits; fits.result = nexa::revision::ChangeOutcome::Result::Refused; fits.fits.fits = 2; fits.fits.asked = 4; fits.fits.noun = "openings"; fits.fits.noun_one = "opening"; fits.fits.sentence = "add 2 openings at the front"; fits.fits.part_id = "x";
    in.change = &fits; in.old_reply = "Only 2 more fit there. Nothing has changed.";
    const OutcomeContract f = composeOutcome(in);
    h.check("E2_more_than_fit_is_an_ask_first_assumption_with_the_sentence_that_fits", levelCount(f, AssumptionLevel::AskFirst) == 1 && has(f.reply(), "asked first: only 2 more openings fit there") && has(f.reply(), "(say: add 2 openings at the front)"), f.reply());
  }

  // ---- F: a change the world fails part-way: not applied, undone as one, said as restored
  {
    UnderstandingResult t3 = revs.current().understanding;
    const nexa::application::BuiltSizes built1 = nexa::application::builtSizesOf(revs.current().plan);
    const Fingerprints before = fingerprintsOf(w.world, revs.current().built);
    const Amendment a3 = amendUnderstanding(t3.validated.graph, "add a kitchen on the ground floor", &built1);
    nexa::revision::revalidateAmended(t3.validated);
    FailingSink failing(w, 3);
    const nexa::revision::ChangeOutcome c3 = nexa::revision::changeByDiff("add a kitchen on the ground floor", t3, 4, plan, revs, failing, none);
    OutcomeInputs in; in.said = "add a kitchen on the ground floor"; in.result = OutcomeContract::Result::NotApplied; in.graph = &revs.current().understanding.validated.graph; in.plan = &revs.current().plan; in.plan_before = &revs.current().plan;
    in.amendment = &a3; in.change = &c3; in.world = &w.world; in.built = &revs.current().built; in.before = before; in.after = fingerprintsOf(w.world, revs.current().built); in.old_reply = "NEXA could not apply that: " + c3.message; in.built_sizes = built1;
    const OutcomeContract n = composeOutcome(in);
    const auto* geo = checkOf(n, CheckKind::Geometric);
    h.check("F1_a_change_the_world_fails_part_way_is_said_as_not_applied_undone_as_one_and_the_content_checked_the_same",
            c3.result == nexa::revision::ChangeOutcome::Result::NotApplied && c3.rolled_back && geo && geo->status == CheckStatus::Passed && n.restored == "what had started was undone as one" && has(n.failed, "could not apply") && w.world.contentHash() == h1,
            n.reply());
  }

  // ---- G: take back, checked exact against the content the thing had
  {
    const nexa::application::RevisionMove back = nexa::application::undoRevision(revs, w);
    OutcomeInputs in; in.said = "take that back"; in.result = OutcomeContract::Result::TakenBack; in.graph = &revs.current().understanding.validated.graph; in.plan = &revs.current().plan;
    in.world = &w.world; in.built = &revs.current().built; in.after = fingerprintsOf(w.world, revs.current().built); in.hash_expected = h0; in.old_reply = nexa::application::takenBackWords(back.sentence);
    const OutcomeContract t = composeOutcome(in);
    const auto* geo = checkOf(t, CheckKind::Geometric);
    h.check("G1_take_back_is_checked_exact_and_says_so_with_the_old_words_inside", back.moved() && geo && geo->status == CheckStatus::Passed && t.preserved_all && has(t.reply(), "Taken back: \"Make the first floor 50 cm taller\". The home is as it was.") && has(geo->what, "exactly as it was"), t.reply());
    nexa::application::redoRevision(revs, w);
    in.hash_expected = 12345;   // a wrong expectation is reported, never passed over
    const OutcomeContract wrong = composeOutcome(in);
    h.control("G2_a_content_that_differs_from_the_expected_turns_the_check_red", checkOf(wrong, CheckKind::Geometric) && checkOf(wrong, CheckKind::Geometric)->status == CheckStatus::Failed && !wrong.preserved_all);
  }

  // ---- H: "explain" and its kin, and nothing else
  {
    bool yes = true; for (const char* s : {"explain", "Explain that", "nexa explain please", "i did not understand", "I didn't understand", "tell me more", "what do you mean", "in detail", "more details"}) if (!nexa::revision::asksForDetail(s)) { yes = false; std::printf("NOT read as explain: %s\n", s); }
    bool no = true; for (const char* s : {"explain the roof", "why?", "make the roof flat", "take that back", "details of the kitchen", "hello", "what would change if I make the first floor 50 cm taller?"}) if (nexa::revision::asksForDetail(s)) { no = false; std::printf("WRONGLY read as explain: %s\n", s); }
    h.check("H1_the_sentences_that_ask_for_the_whole_account_are_read_and_no_other", yes && no);
  }

  // ---- I: the levels, by what kind of value it is
  {
    using nexa::application::AssumedPoint; using nexa::application::levelOf;
    const AssumedPoint added{"door", "added", "1", "the thing needs it", "convention", "remove the door"};
    const AssumedPoint estimate{"Foundation", "size", "10 m long", "nobody gave it", "the model's estimate", "make the Foundation longer"};
    const AssumedPoint checked{"door", "clear width", "0.9 m", "meets at least 0.85 m", "checked", "make the door 0.85 m wide"};
    const AssumedPoint place{"window", "number and place", "8, one on each side", "nobody said", "convention", "add 2 windows at the front"};
    const AssumedPoint unchangeable{"Walls", "thickness", "0.25 m", "nobody said", "convention", ""};
    h.check("I1_a_part_added_a_models_estimate_a_place_chosen_and_a_value_no_sentence_changes_are_visible_a_checked_size_with_a_sentence_is_a_safe_default",
            levelOf(added) == AssumptionLevel::Visible && levelOf(estimate) == AssumptionLevel::Visible && levelOf(place) == AssumptionLevel::Visible && levelOf(unchangeable) == AssumptionLevel::Visible && levelOf(checked) == AssumptionLevel::SafeDefault);
  }

  // ---- J: a value the person stated earlier: replaced when named, a failed check when not
  {
    const nexa::application::BuiltSizes built1 = nexa::application::builtSizesOf(revs.current().plan);
    UnderstandingResult s1 = revs.current().understanding;
    const Amendment st = amendUnderstanding(s1.validated.graph, "make the ground floor 3 m tall", &built1);
    const auto statedNow = nexa::revision::statedFactsOf(s1.validated.graph);
    bool stated = false; for (const auto& f : statedNow) if (f.part == "ground_floor" && f.measure == "height" && std::fabs(f.value - 3.0) < 1e-6) stated = true;
    h.check("J0_an_absolute_size_is_the_persons_stated_value", st.applied && stated, st.problem);
    UnderstandingResult s2 = s1;
    const Amendment again = amendUnderstanding(s2.validated.graph, "make the ground floor 3.2 m tall", &built1);
    OutcomeInputs in; in.said = "make the ground floor 3.2 m tall"; in.result = OutcomeContract::Result::Changed; in.graph = &s2.validated.graph; in.plan = &revs.current().plan; in.plan_before = &revs.current().plan;
    in.amendment = &again; in.stated_before = statedNow; in.built_sizes = built1;
    const OutcomeContract rep = composeOutcome(in);
    h.check("J1_a_stated_value_the_sentence_names_and_replaces_is_said_as_replaced", again.applied && has(rep.reply(), "this replaces what you said before (3 m)"), rep.reply());
    std::vector<nexa::revision::StatedFact> fake = statedNow; fake.push_back({"first_floor", "height", 9.0});
    in.stated_before = fake;
    const OutcomeContract conflict = composeOutcome(in);
    bool failedCheck = false; for (const auto& v : conflict.verified) if (v.status == CheckStatus::Failed && has(v.what, "changed without being named")) failedCheck = true;
    h.control("J2_a_stated_value_that_changed_without_being_named_is_a_failed_check", failedCheck && !conflict.preserved_all, conflict.reply());
  }

  // ---- K: the ledger and the six measures
  {
    nexa::revision::OutcomeLedger ledger("test", scratch);
    OutcomeContract notApplied; notApplied.result = OutcomeContract::Result::NotApplied; notApplied.restored = "what had started was undone as one"; notApplied.said = "x";
    OutcomeContract refused; refused.result = OutcomeContract::Result::Refused; refused.said = "y";
    OutcomeContract takenBack; takenBack.result = OutcomeContract::Result::TakenBack; takenBack.preserved_all = true; takenBack.preservation_checked = true; takenBack.said = "take that back";
    bool ok = ledger.append(b); ok = ledger.append(c) && ok; ok = ledger.append(refused) && ok; ok = ledger.append(notApplied) && ok; ok = ledger.append(takenBack) && ok;
    const nexa::foundation::Json m = ledger.measures();
    std::printf("MEASURES %s\n", m.dump().c_str());
    std::ifstream f(ledger.file()); int lines = 0; for (std::string l; std::getline(f, l);) if (!l.empty()) ++lines;
    h.check("K1_one_line_per_sentence_and_the_measures_beside_it", ok && lines == 5 && std::filesystem::exists(ledger.measuresFile()), ledger.file().string() + " lines " + std::to_string(lines));
    h.check("K2_the_six_measures_are_read_from_the_records_never_typed",
            m.value("sentences", 0) == 5 && m.value("builds", 0) == 1 && m.value("changes_attempted", 0) == 3 && m.value("changes_applied", 0) == 1
            && std::fabs(m.value("edit_success_rate", 0.0) - 1.0 / 3.0) < 1e-9 && std::fabs(m.value("preservation_rate", 0.0) - 1.0) < 1e-9
            && m.value("failures", 0) == 1 && m.value("recovered", 0) == 1 && std::fabs(m.value("recovery_rate", 0.0) - 1.0) < 1e-9
            && std::fabs(m.value("time_to_first_useful_response_s", 0.0) - 12.5) < 1e-9 && std::fabs(m.value("time_to_first_verified_change_s", 0.0) - 0.4) < 1e-9
            && m.value("take_backs", 0) == 1 && m.value("take_backs_exact", 0) == 1 && m.at("cold_start_s").is_null(),
            m.dump());
  }

  // ---- L: the owner's run of 2026-10-28 18:36 - "add two windows": the wall they hang on is untouched, and what NEXA chose is said once
  {
    const nexa::application::BuiltSizes builtNow = nexa::application::builtSizesOf(revs.current().plan);
    const Fingerprints fpBefore = fingerprintsOf(w.world, revs.current().built);
    const nexa::planning::CreationPlan planBefore = revs.current().plan;
    UnderstandingResult t4 = revs.current().understanding;
    const Amendment a4 = amendUnderstanding(t4.validated.graph, "add two windows", &builtNow);
    nexa::revision::revalidateAmended(t4.validated);
    const nexa::revision::ChangeOutcome c4 = nexa::revision::changeByDiff("add two windows", t4, 5, plan, revs, w, none);
    h.check("L0_two_windows_are_added_with_a_place_nexa_chose", a4.applied && c4.applied() && a4.assumed.open(), a4.problem + " | " + c4.message);
    OutcomeInputs in; in.said = "add two windows"; in.result = OutcomeContract::Result::Changed; in.graph = &t4.validated.graph; in.plan_before = &planBefore; in.plan = &revs.current().plan;
    in.amendment = &a4; in.change = &c4; in.chose = a4.assumed.open() ? &a4.assumed : nullptr; in.world = &w.world; in.built = &revs.current().built; in.before = fpBefore; in.after = fingerprintsOf(w.world, revs.current().built);
    in.built_sizes = nexa::application::builtSizesOf(revs.current().plan);
    in.old_reply = a4.explanation.empty() ? "" : a4.explanation.front() + " " + c4.words;
    const OutcomeContract l = composeOutcome(in);
    const std::string lr = l.reply();
    std::printf("ADD REPLY\n%s\n", lr.c_str());
    const auto* geo = checkOf(l, CheckKind::Geometric);
    // the wall the windows hang on gained two children and nothing else: it is an untouched piece, identical
    h.check("L1_the_wall_the_windows_hang_on_is_untouched_and_no_piece_is_said_changed_that_the_plan_did_not_name",
            geo && geo->status == CheckStatus::Passed && l.preserved_all && l.overreached_pieces == 0 && !has(geo->what, "changed that the plan did not name"), geo ? geo->what : "no geometric check");
    std::size_t chose = 0; for (std::size_t p = lr.find("NEXA chose"); p != std::string::npos; p = lr.find("NEXA chose", p + 1)) ++chose;
    const std::size_t assumedAt = at(lr, "\nAssumed:"), choseAt = lr.find("NEXA chose");
    h.check("L2_what_nexa_chose_is_said_once_under_assumed_not_under_requested", chose == 1 && assumedAt != std::string::npos && choseAt > assumedAt, lr);
  }
  return h.finish(result);
}
