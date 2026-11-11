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
#include "nexa/application/brief_programme.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/knowledge/pack_location.hpp"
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

  // ---- M: a brief's part of the build's reply (G1, 2026-10-29): under Requested as read; under Verified, not used yet,
  //         and what could not be read; nothing of it when there is none
  {
    OutcomeInputs in; in.said = u.validated.graph.source_prompt; in.result = OutcomeContract::Result::Built; in.graph = &u.validated.graph; in.gate = &first.gate;
    in.assessment = &u.validated.assessment; in.plan = &first.plan; in.plan_before = &first.plan; in.world = &w.world; in.built = &revs.current().built;
    in.after = fingerprintsOf(w.world, revs.current().built); in.built_sizes = nexa::application::builtSizesOf(first.plan);
    const OutcomeContract none = composeOutcome(in);
    in.brief_lines = {"a site 60 by 30 feet (18.29 m by 9.14 m)", "for 4 people"};
    in.brief_unread = {"\"6 inmates\": NEXA has not learned what this word means yet"};
    const OutcomeContract with = composeOutcome(in);
    const std::string wr = with.reply();
    std::size_t notUsed = 0, notUnderstood = 0;
    for (const auto& k : with.verified) { if (k.status == CheckStatus::NotChecked && has(k.what, "not used yet")) ++notUsed; if (has(k.what, "not understood: \"6 inmates\"")) ++notUnderstood; }
    { std::string why; h.check("M1_the_brief_is_said_point_wise_in_the_owners_order", pointWiseInOrder(wr, why), why); }
    h.check("M2_the_brief_lines_stand_under_requested_and_verified_says_they_are_not_used_yet_and_what_was_not_understood",
            has(wr, "- a site 60 by 30 feet") && has(wr, "- for 4 people") && at(wr, "for 4 people") < at(wr, "\nAssumed:") && notUsed == 1 && notUnderstood == 1
            && with.verified.size() == none.verified.size() + 2, wr);
  }

  // ---- N: the rooms that stand (2026-10-29, the owner's brief): when the plan lays rooms out, the Now line counts each
  //         once - a room the answer named and the plan laid out is not counted again as a region, and a room the plan
  //         could not lay out (a marker) is not one that stands. Before, four named rooms laid out read "10 rooms".
  {
    PhysicalGraph g; g.subject = "House";
    for (const char* n : {"Bedroom", "Kitchen", "Basement"}) { PhysicalPart p; p.id = n; p.name = n; p.role = PartRole::Space; g.parts.push_back(p); }
    nexa::planning::CreationPlan plan;
    for (const auto& [key, type] : std::vector<std::pair<std::string, std::string>>{{"Bedroom#1", "understood.part"}, {"Kitchen#1", "understood.part"}, {"assumed bathroom#1", "understood.piece"}}) {
      nexa::planning::PlannedEntity e; e.key = key; e.semantic_type = type; e.components = nexa::foundation::Json{{"detail", {{"layer", "room"}}}};
      plan.entities.push_back(e);
    }
    const std::string now = nexa::revision::outcome_detail::nowLine(&g, &plan, 10, false, 0, 0);
    h.check("N1_the_now_line_counts_the_rooms_that_stand_once", has(now, "3 rooms") && !has(now, "6 rooms") && !has(now, "4 rooms"), now);
  }

  // ---- P: the owner's second brief, designed and checked on the world (2026-10-30): the rooms the brief asked for are
  //      counted where they stand; the floors "duplex" means are said with their source and its other meaning; a room the
  //      person put inside another is measured inside it and entered from it; a refused request's Now names the earlier
  //      thing that still stands, never the new one
  {
    namespace brf = nexa::application::brief;
    const std::filesystem::path root = dir.parent_path().parent_path().parent_path().parent_path();
    const std::filesystem::path vocabDir = root / "backend" / "assets" / "knowledge" / "vocabulary";
    const brf::Vocabulary vocab = brf::Vocabulary::load(vocabDir / nexa::knowledge::kBriefVocabularyFile);
    brf::LearnedWords words; words.loadDefinitions(vocabDir / nexa::knowledge::kBriefDefinitionsFile);
    WorldPlanningService briefService(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
    briefService.useBriefReader([&](const std::string& s) { return brf::briefRead(s, vocab, words); });
    UnderstandingResult b2;
    const bool ok2 = app.load((dir.parent_path() / "owner-briefs-20261030" / "first-brief-answer-20261029-2024.json").string(), b2);
    h.check("P0_the_first_briefs_answer_loads", ok2);
    if (ok2) {
      // the second brief's sentence and name on the answer that built the first (checkpoint 3's control)
      const std::string second = "I want a 3 BHK duplex house facing east on a roadside 30 by 40 feet plot for 5 people, budget 45 lakh";
      b2.validated.graph.source_prompt = second; b2.validated.graph.requested_subject = nexa::application::anchorFor(second).requested_subject;
      b2.validated.graph.subject = b2.validated.graph.requested_subject;
      CompletionReport rep; PlanOutcome p2 = briefService.planWithCompletion(b2.validated, {}, {}, rep, 1);
      const auto adm2 = nexa::application::admitConstruction(b2.validated, p2);
      h.check("P0_the_second_brief_is_built", p2.ok && adm2.accepted, p2.ok ? adm2.message().substr(0, 300) : p2.detail);
      if (p2.ok && adm2.accepted) {
        RevisionSink w2; nexa::creation::SynthesisState s2;
        { nexa::creation::Synthesiser synth(p2.plan, w2, none); for (const auto& o : synth.runAll(s2)) if (!o.ok) h.check("P0_stage_builds", false, o.detail); }
        OutcomeInputs in; in.said = second; in.result = OutcomeContract::Result::Built; in.graph = &b2.validated.graph; in.plan = &p2.plan; in.gate = &p2.gate;
        in.assessment = &b2.validated.assessment; in.world = &w2.world; in.built = &s2; in.after = fingerprintsOf(w2.world, s2); in.built_sizes = nexa::application::builtSizesOf(p2.plan);
        const OutcomeContract c2 = composeOutcome(in);
        const std::string r2 = c2.reply();
        std::printf("SECOND BRIEF REPLY\n%s\n", r2.c_str());
        auto line = [&](const std::string& part) -> const nexa::revision::Check* { for (const auto& k : c2.verified) if (has(k.what, part)) return &k; return nullptr; };
        const auto* bedrooms = line("bedrooms asked");
        h.check("P1_the_bedrooms_asked_for_are_counted_where_they_stand", bedrooms && bedrooms->status == CheckStatus::Passed && has(bedrooms->what, "3 stand"), bedrooms ? bedrooms->what : r2.substr(0, 600));
        const auto* floors = line("from \"duplex\"");
        h.check("P2_the_floors_duplex_means_stand_and_its_other_meaning_is_said", floors && floors->status == CheckStatus::Passed && has(floors->what, "2 stand") && has(floors->what, "can also mean"),
                floors ? floors->what : r2.substr(0, 600));
        h.check("P4_requested_says_the_floors_and_where_their_number_came_from", has(r2, "2 floors (\"duplex\", as L&T Realty"), r2.substr(0, 600));
        h.check("P6_what_the_briefs_words_were_read_as_is_a_visible_assumption_with_its_source",
                has(r2, "\"3 bhk\" read as 3 bedrooms") && has(r2, "living room") && has(r2, "\"duplex\" read as 2 floors, as L&T Realty") && has(r2, "can also mean"), r2.substr(0, 900));
        // then the person says the owner's own next sentence, through the change path the product takes (the amendment
        // writes "the bedroom contains the new bathroom", theirs): the room stands inside the bedroom, entered from it,
        // measured on the world
        nexa::revision::Revisions revs2;
        revs2.start({"", b2, p2.plan, s2, {}, w2.log.newest()});
        const nexa::revision::Planner plan2 = [&](ValidatedPhysicalGraph& g, int rev) { CompletionReport r; return briefService.planWithCompletion(g, {}, {}, r, rev); };
        const nexa::application::BuiltSizes built2 = nexa::application::builtSizesOf(p2.plan);
        const Fingerprints fpBefore = fingerprintsOf(w2.world, revs2.current().built);
        UnderstandingResult t2 = b2;
        const Amendment add = amendUnderstanding(t2.validated.graph, "add bathroom in the bedroom", &built2);
        nexa::revision::revalidateAmended(t2.validated);
        const nexa::revision::ChangeOutcome ch = nexa::revision::changeByDiff("add bathroom in the bedroom", t2, 2, plan2, revs2, w2, none);
        h.check("P3_add_bathroom_in_the_bedroom_is_applied", add.applied && ch.applied(), ch.message);
        if (add.applied && ch.applied()) {
          OutcomeInputs ci; ci.said = "add bathroom in the bedroom"; ci.result = OutcomeContract::Result::Changed; ci.graph = &t2.validated.graph; ci.plan_before = &p2.plan;
          ci.plan = &revs2.current().plan; ci.amendment = &add; ci.change = &ch; ci.world = &w2.world; ci.built = &revs2.current().built; ci.before = fpBefore;
          ci.after = fingerprintsOf(w2.world, revs2.current().built); ci.built_sizes = nexa::application::builtSizesOf(revs2.current().plan);
          const OutcomeContract cc = composeOutcome(ci);
          const std::string rc = cc.reply();
          std::printf("ADD BATHROOM REPLY\n%s\n", rc.c_str());
          const nexa::revision::Check* inside = nullptr; for (const auto& k : cc.verified) if (has(k.what, "is inside the")) inside = &k;
          h.check("P3_the_bathroom_the_person_put_in_the_bedroom_is_inside_it_and_entered_from_it_measured", inside && inside->status == CheckStatus::Passed, rc.substr(0, 900));
          // the change is checked piece by piece on the world, and every piece the plan says changed did change there - in its
          // own content, or, for a piece whose only change is its moment in the build, on the world's timeline (2026-10-30:
          // 32 pipes and cables moved to a later stage were said "changed but found identical"); the detail names each one
          // that did not, with what the plan says changed in it
          std::string identical; std::size_t retimed = 0;
          for (const auto& x : ch.regeneration.diff.changed) {
            const bool timeOnly = x.paths.size() == 1 && x.paths.front() == "construction";
            const auto& before = timeOnly ? ci.before.timeline_by_key : ci.before.by_key;
            const auto& after = timeOnly ? ci.after.timeline_by_key : ci.after.by_key;
            const auto b = before.find(x.key), a = after.find(x.key);
            if (b != before.end() && a != after.end() && b->second != a->second) { if (timeOnly) ++retimed; continue; }
            std::string paths; for (const auto& p : x.paths) paths += (paths.empty() ? "" : ",") + p;
            identical += "\n  " + x.key + " [" + paths + "]";
          }
          h.check("P8_every_piece_the_change_says_it_changed_changed_in_the_world", identical.empty(), identical.substr(0, 3000));
          const nexa::revision::Check* pieces = nullptr; for (const auto& k : cc.verified) if (k.kind == CheckKind::Geometric && has(k.what, "Checked piece by piece")) pieces = &k;
          h.check("P8_and_the_reply_says_so_checked_never_changed_but_identical",
                  pieces && pieces->status == CheckStatus::Passed && !has(pieces->what, "said changed but found identical") && (retimed == 0 || has(pieces->what, "rise at another moment of the build")),
                  pieces ? pieces->what : rc.substr(0, 900));
        }
      }
    }
    // a refused request beside the earlier thing: Now names that thing and its pieces, never the new request's parts
    OutcomeInputs nb; nb.said = "I want a 3 BHK duplex house"; nb.result = OutcomeContract::Result::NotBuilt; nb.graph = &b2.validated.graph;
    nb.plan = &first.plan; nb.plan_before = &first.plan; nb.world = &w.world; nb.built = &state; nb.after = fingerprintsOf(w.world, state);
    nb.old_reply = "NEXA understood the house but could not build it yet.";
    const OutcomeContract cnb = composeOutcome(nb);
    h.check("P5_a_refused_request_says_the_earlier_thing_stands_as_it_was", has(cnb.now, "this request was not built; what stands is the earlier ") && has(cnb.now, std::to_string(w.world.entities().size()) + " pieces"), cnb.now);
    OutcomeInputs st = nb; st.result = OutcomeContract::Result::Started; st.old_reply = "NEXA is working out what it is made of.";
    const OutcomeContract cst = composeOutcome(st);
    h.check("P7_a_request_being_started_says_the_earlier_thing_stands_never_counts_it_as_the_new_one", has(cst.now, "this request is being worked on; what stands is the earlier "), cst.now);
    // checkpoint I (the live run of 2026-10-31 01:32): a refused first brief says nothing is built - never "built and checked
    // below" over 0 pieces - and its questions follow the colon once, with what is on screen after them
    nexa::planning::CompletenessGate refusedGate; refusedGate.missing = {"no size is known for 'Roof'", "no size is known for 'Walls'", "no size is known for 'Floor'"};
    OutcomeInputs rb = nb; rb.gate = &refusedGate; rb.brief_lines = {"1 kitchen", "the store beside the kitchen (near it; a shared wall not asked)"};
    rb.old_reply = "Not built yet. NEXA has 3 questions for you:";
    const std::string rr = composeOutcome(rb).reply();
    rb.old_reply = "Not built yet. NEXA has 3 questions for you: What you see is a rough sketch of it.";
    const std::string rs = composeOutcome(rb).reply();
    st.brief_lines = rb.brief_lines;
    const std::string rt = composeOutcome(st).reply();
    h.check("I1_a_refused_brief_says_nothing_is_built_and_its_questions_follow_the_colon_once",
            !has(rr, "built and checked below") && has(rr, "nothing is built yet, so nothing NEXA read from your words is held against a design")
                && has(rr, "questions for you: no size is known for 'Roof'") && !has(rr, ":;") && !has(rs, ":;")
                && has(rs, "questions for you: no size is known for 'Roof'") && has(rs, ". What you see is a rough sketch of it")
                && !has(rt, "built and checked below"),
            rr + "\n----\n" + rs + "\n----\n" + rt);
  }

  // ---- X: the owner's exact example (checkpoint D of the ruling of 2026-10-30, 20:30), on the answer that built the first
  //      brief: what the brief asks is held to on the house built from it - each room asked counted where it stands, the
  //      toilet a room of its own, the store and the kitchen measured (a shared wall passes; otherwise the distance is said
  //      and nothing is called met), and every meaning said with whose it is. The words a machine's model learns are taught
  //      here as a person would; the room words are the shipped definitions'.
  {
    namespace brf = nexa::application::brief;
    const std::filesystem::path root = dir.parent_path().parent_path().parent_path().parent_path();
    const std::filesystem::path vocabDir = root / "backend" / "assets" / "knowledge" / "vocabulary";
    brf::Vocabulary vocab = brf::Vocabulary::load(vocabDir / nexa::knowledge::kBriefVocabularyFile);
    vocab.loadPlaces(vocabDir / nexa::knowledge::kPlacesFile);   // checkpoint E: where it is built
    brf::LearnedWords words; words.loadDefinitions(vocabDir / nexa::knowledge::kBriefDefinitionsFile);
    for (const auto& [word, role] : std::vector<std::pair<std::string, std::string>>{{"people", "people"}, {"budget", "money"}, {"plot", "site"}, {"bedroom", "space"}, {"house", "thing"}}) {
      brf::WordMeaning m; m.role = role; m.by = "person"; m.source = "outcome_contract_tests"; words.words[word] = m;
    }
    WorldPlanningService exactService(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
    exactService.useBriefReader([&](const std::string& s) { return brf::briefRead(s, vocab, words); });
    UnderstandingResult ex;
    const bool exactLoaded = app.load((dir.parent_path() / "owner-briefs-20261030" / "first-brief-answer-20261029-2024.json").string(), ex);
    h.check("X0_the_first_briefs_answer_loads_for_the_exact_example", exactLoaded);
    if (exactLoaded) {
      const std::string exact = "House for 4 people, budget 30 lakh, plot 60 by 30 feet, 1 kitchen, 1 hall, 3 bedrooms, separate toilet, store beside kitchen";
      ex.validated.graph.source_prompt = exact; ex.validated.graph.requested_subject = nexa::application::anchorFor(exact).requested_subject;
      ex.validated.graph.subject = ex.validated.graph.requested_subject;
      CompletionReport rep; PlanOutcome px = exactService.planWithCompletion(ex.validated, {}, {}, rep, 1);
      const auto adm = nexa::application::admitConstruction(ex.validated, px);
      h.check("X1_the_exact_example_is_planned_and_admitted", px.ok && adm.accepted, px.ok ? adm.message().substr(0, 300) : px.detail);
      if (px.ok && adm.accepted) {
        RevisionSink wx; nexa::creation::SynthesisState sx;
        { nexa::creation::Synthesiser synth(px.plan, wx, none); for (const auto& o : synth.runAll(sx)) if (!o.ok) h.check("X1_stage_builds", false, o.detail); }
        OutcomeInputs in; in.said = exact; in.result = OutcomeContract::Result::Built; in.graph = &ex.validated.graph; in.plan = &px.plan; in.gate = &px.gate;
        in.assessment = &ex.validated.assessment; in.world = &wx.world; in.built = &sx; in.after = fingerprintsOf(wx.world, sx); in.built_sizes = nexa::application::builtSizesOf(px.plan);
        in.brief_site_m = ex.validated.graph.brief.site_m;   // the plot, as the app gives the account (checkpoint G: the house stands in it)
        const OutcomeContract cx = composeOutcome(in);
        const std::string rx = cx.reply();
        std::printf("EXACT EXAMPLE REPLY\n%s\n", rx.c_str());
        auto line = [&](const std::string& part) -> const nexa::revision::Check* { for (const auto& k : cx.verified) if (has(k.what, part)) return &k; return nullptr; };
        int roomsPassed = 0; std::string rooms;
        for (const char* asked : {"1 kitchen asked", "1 hall asked", "3 bedrooms asked", "1 toilet asked", "1 store asked"}) {
          const auto* k = line(asked);
          if (k && k->status == CheckStatus::Passed) ++roomsPassed; else rooms += std::string(asked) + (k ? ": " + k->what : std::string(": no line")) + " | ";
        }
        h.check("X2_every_room_the_exact_example_asks_for_stands_and_is_counted", roomsPassed == 5, rooms);
        const auto* own = line("a room of its own");
        h.check("X3_the_separate_toilet_is_checked_a_room_of_its_own_placed_inside_no_other",
                own && own->status == CheckStatus::Passed && has(own->what, "placed inside no other room"), own ? own->what : rx.substr(0, 900));
        const auto* beside = line("the store beside the kitchen");
        // checkpoint G: the layout keeps rooms the brief says stand beside each other together - one after the other in one band
        // of one floor - so the store and the kitchen share a wall, measured on the built pieces
        h.check("X4_the_store_beside_the_kitchen_is_laid_out_beside_it_sharing_a_wall_measured",
                beside && beside->status == CheckStatus::Passed && has(beside->what, "share a side, a partition apart"), beside ? beside->what : rx.substr(0, 900));
        bool fitted = false; for (const auto& a : px.plan.assumed) if (a.is_object() && a.value("basis", std::string()) == "fitted") fitted = true;
        h.check("X8_the_house_stands_inside_the_plot_and_what_nexa_made_smaller_for_it_is_said",
                ex.validated.graph.brief.site_m.size() == 2 && !has(rx, "reach past the plot") && !has(rx, "larger than") && fitted, rx.substr(0, 1600));
        // planning it again to fit the plot says each of NEXA's choices once (mistake 114: the windows and doors were said twice)
        std::set<std::string> seenAssumed; std::string twice;
        for (const auto& a : px.plan.assumed) {
          if (!a.is_object()) continue;
          const std::string key = a.value("about", std::string()) + "|" + a.value("what", std::string());
          if (!seenAssumed.insert(key).second) twice += key + " ";
        }
        h.check("X9_each_choice_nexa_made_is_said_once_after_planning_again_to_fit", twice.empty(), twice);
        h.check("X5_how_each_word_was_read_is_said_with_whose_meaning_it_is",
                has(rx, "\"separate toilet\" read as 1 toilet (one: named once, with no number), as the owner ruled \"toilet\" means")
                    && has(rx, "\"store beside kitchen\" read as the store beside the kitchen (near it; a shared wall not asked)")
                    && has(rx, "\"1 kitchen\" read as 1 kitchen, as Town and Country Planning Organisation"),
                rx.substr(0, 2000));
        // checkpoint E: nobody said where it is built, so no building rule is held against it, and the reply says why
        h.check("X6_with_no_place_said_no_building_rule_is_checked_and_the_reply_says_why",
                has(rx, "no building rule was checked: you did not say where it is built") && ex.validated.graph.brief.place.empty(), rx.substr(0, 1500));
        // the place said afterwards, as an answer: a listed place and no change is read as where it is built; a change is not
        const nexa::application::BuiltSizes exSizes = nexa::application::builtSizesOf(px.plan);
        const nexa::knowledge::BriefPlace answered = brf::placeAnswer("Bhubaneswar, Odisha", ex.validated.graph, vocab, &exSizes);
        const nexa::knowledge::BriefPlace change = brf::placeAnswer("add a bedroom", ex.validated.graph, vocab, &exSizes);
        h.check("X7_a_place_said_as_an_answer_is_where_it_is_built_and_a_change_is_not",
                answered.name == "Odisha" && answered.in == "India" && answered.said == "Bhubaneswar, Odisha" && has(answered.source, "National Informatics Centre") && change.empty(),
                answered.name + " | " + answered.source);
        // checkpoint J (2026-10-31, the command line's run of 03:53): what stands assumed is counted the same after a sentence
        // that changes nothing as after the build - the build said "21 assumptions" and the place answered next "14"
        OutcomeInputs ax = in; ax.said = "Kerala"; ax.result = OutcomeContract::Result::Answered; ax.plan_before = &px.plan;
        const OutcomeContract ca = composeOutcome(ax);
        auto assumedIn = [](const std::string& now) { const auto at = now.find(" assumptions"); if (at == std::string::npos) return std::string(); auto from = now.rfind(' ', at - 1); return now.substr(from + 1, at - from - 1); };
        h.check("X10_what_stands_assumed_is_counted_the_same_after_a_sentence_that_changes_nothing",
                !assumedIn(cx.now).empty() && assumedIn(cx.now) == assumedIn(ca.now), cx.now + " || " + ca.now);
      }
    }
  }

  // ---- O: the plot the person gave, held against the house as built (2026-10-29, the review: a plot is not the house's
  //         footprint). Inside it: not checked, the open space a city asks for being unknown; covering it: flagged;
  //         larger than it: failed; a part that reaches past it, measured on the world: failed (2026-10-30). The
  //         floors' plan size is read from the build, as the check reads it.
  {
    OutcomeInputs in; in.said = u.validated.graph.source_prompt; in.result = OutcomeContract::Result::Built; in.graph = &u.validated.graph; in.gate = &first.gate;
    in.assessment = &u.validated.assessment; in.plan = &first.plan; in.plan_before = &first.plan; in.world = &w.world; in.built = &revs.current().built;
    in.after = fingerprintsOf(w.world, revs.current().built); in.built_sizes = nexa::application::builtSizesOf(first.plan);
    double fx = 0.0, fy = 0.0;
    for (const auto& p : u.validated.graph.parts) {
      if (p.role != PartRole::Level) continue;
      const auto b = in.built_sizes.find(p.id);
      if (b == in.built_sizes.end()) continue;
      if (b->second.has("length")) fx = std::max(fx, b->second.m.at("length"));
      if (b->second.has("width")) fy = std::max(fy, b->second.m.at("width"));
    }
    // a copy of the line, never a pointer into a contract the next call replaces (rule 38)
    auto siteLine = [&](std::vector<double> site) -> std::optional<nexa::revision::Check> {
      in.brief_site_m = std::move(site);
      const OutcomeContract contract = composeOutcome(in);
      for (const auto& k : contract.verified) if (k.kind == CheckKind::Regulatory && has(k.what, "plot you gave")) return k;
      return std::nullopt;
    };
    const auto inside = siteLine({fx * 2.0, fy * 2.0});
    h.check("O1_a_house_inside_the_plot_is_said_and_not_checked_against_a_city_it_does_not_know",
            fx > 0.0 && inside && inside->status == CheckStatus::NotChecked && has(inside->what, "stands inside the plot you gave"), inside ? inside->what : "no line");
    // floors that cover the plot exactly, with no world to measure the parts on: what the plan alone says
    const nexa::world::World* const builtWorld = in.world;
    in.world = nullptr;
    const auto covers = siteLine({fx, fy});
    in.world = builtWorld;
    h.check("O2_a_house_whose_floors_cover_the_whole_plot_is_flagged_when_no_part_is_measured_past_it", covers && covers->status == CheckStatus::Flagged && has(covers->what, "covers the whole plot you gave"), covers ? covers->what : "no line");
    const auto larger = siteLine({fx / 2.0, fy / 2.0});
    h.check("O3_a_house_larger_than_the_plot_fails", larger && larger->status == CheckStatus::Failed && has(larger->what, "is larger than the plot you gave"), larger ? larger->what : "no line");
    h.check("O4_no_plot_said_no_line", !siteLine({}).has_value());
    // O5 (2026-10-30, the owner's brief in the app: the reply said the house covers the whole plot while, beside it, the
    // house reached 18.99 m on its pieces): with the world, every part the answer names is measured on its own built
    // pieces, and a part that reaches past the plot - eaves past the walls, a footing past the floor - fails the line,
    // each named with its measured reach. Which parts reach past is worked out here from the world's pieces.
    std::vector<std::string> pastNames;
    for (const auto& p : u.validated.graph.parts) {
      const Id id = nexa::revision::outcome_detail::entityOfPart(w.world, revs.current().built, p.id);
      if (id == nexa::foundation::kNoId) continue;
      nexa::foundation::Aabb reach; for (const auto& bx : nexa::world::occupancy(w.world, id)) reach.add(bx);
      if (reach.empty()) continue;
      const double longSide = std::max(reach.sizeX(), reach.sizeY()), shortSide = std::min(reach.sizeX(), reach.sizeY());
      if (longSide > std::max(fx, fy) + 0.01 || shortSide > std::min(fx, fy) + 0.01) pastNames.push_back(p.name);
    }
    const auto past = siteLine({fx, fy});
    std::size_t namedPast = 0, namedAtAll = 0;
    if (past) for (const auto& p : u.validated.graph.parts) {
      if (!has(past->what, "the " + p.name + " (")) continue;
      ++namedAtAll;
      if (std::find(pastNames.begin(), pastNames.end(), p.name) != pastNames.end()) ++namedPast;
    }
    std::string pastList; for (const auto& n : pastNames) pastList += (pastList.empty() ? "" : ", ") + n;
    h.check("O5_with_the_world_the_parts_whose_pieces_reach_past_the_plot_fail_the_line_each_named_with_its_measured_reach",
            !pastNames.empty() && pastNames.size() <= 4 && past && past->status == CheckStatus::Failed && has(past->what, "reach past the plot you gave")
            && namedPast == pastNames.size() && namedAtAll == pastNames.size() && has(past->what, "the whole plot"),
            "expected [" + pastList + "] | " + (past ? past->what : "no line"));
  }

  // ---- Q: the budget-aware design (2026-10-30, the owner's requirement). The house that stands is priced from the rates
  //         of a named, dated document (Government of Odisha, Works Department, 30 Jan 2024, read from its page images),
  //         storey by storey on the walls' outside faces; a change is a PROPOSAL on that design's version - priced, drawn
  //         over it, never built until approved; a total over the budget needs the person's word; an approval on a
  //         version that no longer stands builds nothing; a change that cannot be built is refused with nothing proposed;
  //         taking back returns to a version with the one it had. On a fresh build of the same frozen answer.
  {
    std::error_code ec;
    const nexa::knowledge::PackChoice vocab = nexa::knowledge::chooseVocabularyPack(nullptr, {dir, std::filesystem::current_path(ec)});
    const nexa::revision::RateBook book = vocab.path.empty() ? nexa::revision::RateBook{} : nexa::revision::RateBook::load(std::filesystem::path(vocab.path) / nexa::knowledge::kPlinthAreaRatesFile);
    const nexa::revision::RateTable* rcc = book.table("rcc_frame", "residential");
    // the document's own figures (page 4), read from its picture: the data under test is the reading itself
    h.check("Q0_the_rates_load_with_their_document_date_and_place_as_printed",
            book.loaded() && book.publisher == "Government of Odisha, Works Department" && book.dated == "2024-01-30" && rcc && rcc->ground.count(1) && rcc->ground.count(2) && rcc->ground.count(3)
            && rcc->ground.at(1) == 16613.0 && rcc->ground.at(2) == 18045.0 && rcc->ground.at(3) == 19443.0 && rcc->upper.size() == 7 && rcc->upper[0] == 15559.0 && rcc->upper[1] == 18045.0
            && book.tax_rate == 0.18 && book.not_priced.size() == 3, vocab.path + " | " + book.publisher + " " + book.dated);
    if (!book.loaded() || !rcc) return h.finish(result);
    // each storey's plinth area on the outside of its walls: more than its own plan, which the walls stand around, and
    // less than that plan grown by a metre each way
    const auto areas = nexa::revision::storeyAreas(first.plan);
    const nexa::application::BuiltSizes sizes0 = nexa::application::builtSizesOf(first.plan);
    bool areasRight = areas.size() == 2; std::string areaWords;
    for (const auto& s : areas) {
      const auto it = sizes0.find(s.key);
      const double len = it != sizes0.end() && it->second.has("length") ? it->second.m.at("length") : 0.0, wid = it != sizes0.end() && it->second.has("width") ? it->second.m.at("width") : 0.0;
      areasRight = areasRight && s.on_walls && len > 0.0 && wid > 0.0 && s.plinth_m2 > len * wid && s.plinth_m2 < (len + 1.0) * (wid + 1.0);
      areaWords += s.name + " " + std::to_string(s.plinth_m2) + " m2 (plan " + std::to_string(len) + " x " + std::to_string(wid) + "); ";
    }
    h.check("Q1_each_storeys_plinth_area_is_measured_on_the_outside_of_its_walls", areasRight, areaWords);
    nexa::revision::EstimateContext ctx; ctx.residential = true; ctx.structure = "rcc_frame"; ctx.structure_why = "the test's";
    const nexa::revision::CostEstimate e0 = nexa::revision::estimateCost(first.plan, book, ctx);
    double civil = 0.0;
    if (areas.size() == 2) civil = std::round(std::round(areas[0].plinth_m2 * 100.0) / 100.0 * rcc->ground.at(2)) + std::round(std::round(areas[1].plinth_m2 * 100.0) / 100.0 * rcc->upper[0]);
    // checkpoint F: no place said, so the tax rate NEXA has (an Uttar Pradesh order's) is not the rule here and is not added;
    // the price is the base work alone, in six parts as the owner named them, five of them said as not priced
    h.check("Q2_a_two_storey_house_is_priced_by_the_documents_rows_without_another_places_tax_and_is_incomplete_where_nothing_prices_it",
            e0.available && !e0.complete && e0.lines.size() == 2 && e0.lines[0].row == book.ground_rows.at(2) && e0.lines[1].row == book.upper_rows.at(0)
            && std::fabs(e0.civil - civil) < 1.0 && e0.tax == 0.0 && std::fabs(e0.total - e0.civil) < 1.0 && e0.not_priced.size() == 5 && e0.parts.size() == 6,
            nexa::revision::estimateLines(e0).front());
    h.check("Q3_money_is_said_as_a_person_in_india_reads_it", nexa::revision::moneyWords(3125000.0) == "INR 3,125,000 (31.25 lakh)" && nexa::revision::moneyWords(12345678.0) == "INR 12,345,678 (1.23 crore)"
            && nexa::revision::moneyWords(99999.0) == "INR 99,999", nexa::revision::moneyWords(3125000.0) + " | " + nexa::revision::moneyWords(12345678.0));
    {
      nexa::revision::EstimateContext rich = ctx; rich.budget = e0.total + 100000.0; rich.budget_currency = "INR";
      nexa::revision::EstimateContext poor = ctx; poor.budget = e0.total - 100000.0; poor.budget_currency = "INR";
      // a complete price is within the budget or over it; one that leaves kinds of work out (this one: the document prices no
      // electrical, water or sanitary work) is never "within" it - the owner's ruling of 2026-10-30, answer 2
      nexa::revision::CostEstimate whole = e0; whole.complete = true;
      h.check("Q3_the_budget_is_compared_within_it_or_over_it_and_by_how_much", has(nexa::revision::budgetWords(whole, rich), "within it, INR 100,000 (1.00 lakh) left")
              && has(nexa::revision::budgetWords(e0, poor), "over it by INR 100,000 (1.00 lakh)") && has(nexa::revision::budgetWords(e0, poor), "m2 of plinth area"), nexa::revision::budgetWords(e0, poor));
      // and what is left of the money is unknown until everything is priced (the owner's review of 2026-11-07, checkpoint 3:
      // "show the remaining budget as unknown, not as money available to spend"; until then this pinned "under it")
      h.check("Q3b_a_price_that_leaves_work_out_is_never_within_the_budget_and_what_is_left_is_unknown",
              !e0.complete && !has(nexa::revision::budgetWords(e0, rich), "within it") && has(nexa::revision::budgetWords(e0, rich), "preliminary")
                  && has(nexa::revision::budgetWords(e0, rich), "remaining unknown") && !has(nexa::revision::budgetWords(e0, rich), "under it")
                  && has(nexa::revision::budgetWords(e0, rich), "what is left to spend is not known") && !has(nexa::revision::budgetWords(e0, rich), "covers about"),
              nexa::revision::budgetWords(e0, rich));
      // the table (checkpoint 3): each storey's measured area x its rate and row = its subtotal, the priced total said partial,
      // what is not priced, the budget; every number the estimate's own
      std::string table; for (const auto& l : nexa::revision::costTable(e0, rich)) table += l + " | ";
      bool rowsRight = !e0.lines.empty();
      for (const auto& c : e0.lines) rowsRight = rowsRight && has(table, c.storey + ": " + nexa::revision::cost_detail::num(c.area_m2) + " m2 of plinth area x " + nexa::revision::moneyWords(c.rate)
                                                                        + " a m2 (row \"" + c.row + "\") = " + nexa::revision::moneyWords(c.amount));
      h.check("Q3c_the_cost_is_a_table_of_measured_quantity_rate_source_and_subtotal_with_the_total_said_partial",
              rowsRight && has(table, "a partial estimate, not the whole price") && has(table, "incomplete: not priced - ") && has(table, "remaining unknown") && has(table, "rates: "),
              table.substr(0, 900));
    }
    // ---- E (checkpoint E of the owner's ruling of 2026-10-30, answer 2: "Do not assume Odisha, Delhi or another city for my
    //      house ... mark local price ... unresolved"): the rates are the place's own only where it is built; nowhere said, or
    //      another place, and the price is a draft that is never complete, and says why
    {
      std::string all;
      const nexa::revision::CostEstimate nowhere = e0;   // the test's context names no place
      for (const auto& l : nexa::revision::estimateLines(nowhere)) all += l + " | ";
      nexa::revision::EstimateContext inOdisha = ctx; inOdisha.place_name = "Odisha"; inOdisha.place_in = "India"; inOdisha.place_said = "Bhubaneswar, Odisha";
      nexa::revision::EstimateContext inKerala = ctx; inKerala.place_name = "Kerala"; inKerala.place_in = "India"; inKerala.place_said = "Kochi, Kerala";
      const nexa::revision::CostEstimate there = nexa::revision::estimateCost(first.plan, book, inOdisha), elsewhere = nexa::revision::estimateCost(first.plan, book, inKerala);
      h.check("E1_with_no_place_said_the_local_price_is_unresolved_and_said",
              !nowhere.local && !nowhere.complete && has(nowhere.local_words, "you did not say where it is built") && has(all, "local price unresolved"), all);
      h.check("E2_where_the_rates_are_the_places_own_they_apply_and_say_so",
              there.local && there.local_words.empty() && std::any_of(there.basis.begin(), there.basis.end(), [](const std::string& basisLine) { return has(basisLine, "the rates of Odisha, where it is built"); })
                  && std::fabs(there.total - nowhere.total) < 1.0,
              there.basis.empty() ? std::string() : there.basis.back());
      h.check("E3_another_places_rates_are_a_draft_never_complete_and_say_whose_they_are",
              !elsewhere.local && !elsewhere.complete && has(elsewhere.local_words, "not Kerala's"), elsewhere.local_words);
      // with a book that leaves nothing out, the place alone decides: complete where its rates are the place's own, never
      // complete with another place's (the same plan, the same rows)
      nexa::revision::RateBook everything = book; everything.not_priced.clear(); everything.not_priced_kinds.clear(); everything.categories.clear(); everything.tax_rate = 0.0;
      const nexa::revision::CostEstimate fullThere = nexa::revision::estimateCost(first.plan, everything, inOdisha), fullElsewhere = nexa::revision::estimateCost(first.plan, everything, inKerala);
      h.check("E3b_with_nothing_left_out_the_place_alone_decides_whether_the_price_is_complete",
              fullThere.local && fullThere.complete && !fullElsewhere.local && !fullElsewhere.complete && std::fabs(fullThere.total - fullElsewhere.total) < 1.0,
              std::to_string(fullThere.complete) + " / " + std::to_string(fullElsewhere.complete));
      nexa::knowledge::PhysicalGraph unplacedGraph = u.validated.graph, placedGraph = u.validated.graph;
      unplacedGraph.brief.place = {}; placedGraph.brief.place.name = "Odisha"; placedGraph.brief.place.in = "India";
      // ---- F (checkpoint F of the owner's ruling: "Separate base work, services, equipment, tax, fees and contingency. Do not
      //      apply a tax rate from another jurisdiction as universal"; answer 1: "Do not say a room or roof change costs nothing
      //      just because a plinth-area rate does not change")
      nexa::revision::EstimateContext inUp = ctx; inUp.place_name = "Uttar Pradesh"; inUp.place_in = "India"; inUp.place_said = "Lucknow, Uttar Pradesh";
      const nexa::revision::CostEstimate upHouse = nexa::revision::estimateCost(first.plan, book, inUp);
      h.check("F1_the_tax_is_added_only_where_its_source_is_the_rule",
              there.tax == 0.0 && nowhere.tax == 0.0 && std::fabs(upHouse.tax - std::round(upHouse.civil * book.tax_rate)) < 1.0 && upHouse.tax_words == "GST at 18%"
                  && has(there.not_priced.size() > 2 ? there.not_priced[2] : std::string(), "Prevailing GST on work proper is to be added extra")
                  && has(there.not_priced.size() > 2 ? there.not_priced[2] : std::string(), "Uttar Pradesh, not of Odisha"),
              there.not_priced.size() > 2 ? there.not_priced[2] : std::to_string(there.not_priced.size()));
      std::string partNames; for (const auto& p : there.parts) partNames += p.name + (p.priced ? "+" : "-") + " ";
      h.check("F2_the_price_is_in_the_six_parts_the_owner_named_each_priced_or_said_why_not",
              partNames == "base work+ services- equipment- tax- fees- contingency- " && std::all_of(there.parts.begin(), there.parts.end(), [](const nexa::revision::CostPart& p) { return p.priced || !p.why.empty(); })
                  && std::fabs(there.parts[0].amount - there.civil) < 1.0 && has(there.parts[5].why, "does not make a percentage up"),
              partNames);
      std::string takeoff; for (const auto& q : there.quantities) takeoff += q + " | ";
      const std::vector<std::string> detailLines = nexa::revision::estimateDetail(there);
      h.check("F3_the_quantities_for_a_bill_of_quantities_are_taken_off_the_plan_and_said_not_priced",
              has(takeoff, "wall: ") && has(takeoff, " m3 as drawn")
                  && std::any_of(detailLines.begin(), detailLines.end(), [](const std::string& line) { return has(line, "NEXA has none on this machine"); }),
              takeoff.substr(0, 400));
      nexa::revision::Proposal unseen; unseen.before = there; unseen.after = there; unseen.said = {"make the roof flat"};
      std::string unseenLines; for (const auto& l : nexa::revision::proposalCostLines(unseen, inOdisha)) unseenLines += l + " | ";
      const std::string unseenSummary = nexa::revision::proposalSummary(unseen, inOdisha);
      h.check("F4_a_change_the_rates_cannot_see_is_not_priced_never_nothing_more",
              has(unseenLines, "this change: not priced") && !has(unseenLines, "nothing more") && has(unseenSummary, "not priced by these rates") && !has(unseenSummary, "INR 0"),
              unseenSummary + " || " + unseenLines);
      h.check("E4_why_no_building_rule_was_checked_names_the_place_or_that_none_was_said",
              has(nexa::revision::outcome_detail::noRuleWords(&unplacedGraph), "you did not say where it is built")
                  && has(nexa::revision::outcome_detail::noRuleWords(&placedGraph), "NEXA has no building rules of Odisha"),
              nexa::revision::outcome_detail::noRuleWords(&placedGraph));
      // checkpoint I (the live run of 2026-10-31 01:32): the place said when nothing stands or is proposed - the first brief
      // refused - is kept for the next design and said so; never "would change the design that stands", never "(a question)"
      {
        nexa::knowledge::PhysicalGraph answeredGraph = placedGraph; answeredGraph.brief.place.said = "Bhubaneswar, Odisha";
        OutcomeInputs pa; pa.said = "Bhubaneswar, Odisha"; pa.result = OutcomeContract::Result::Answered; pa.graph = &answeredGraph; pa.design_version = 0;
        const std::string nothingStands = composeOutcome(pa).reply();
        h.check("E5_a_place_said_when_nothing_stands_is_kept_for_the_next_design_and_said_so",
                has(nothingStands, "where it is built: Odisha, India (\"Bhubaneswar, Odisha\") - nothing stands or is proposed yet; the next design NEXA proposes is planned and priced for that place")
                    && !has(nothingStands, "(a question)") && !has(nothingStands, "design that stands"),
                nothingStands);
      }
    }
    RevisionSink wq; nexa::creation::SynthesisState sq;
    { nexa::creation::Synthesiser synth(first.plan, wq, none); for (const auto& o : synth.runAll(sq)) if (!o.ok) h.check("Q_stage_builds", false, o.detail); }
    nexa::revision::Revisions rq;
    rq.start({"", u, first.plan, sq, {}, wq.log.newest()});
    const std::uint64_t version1 = rq.current().version, hashStanding = wq.world.contentHash();
    h.check("Q4_a_built_design_has_a_version", version1 > 0, std::to_string(version1));
    auto amended = [&](const UnderstandingResult& from, const nexa::planning::CreationPlan& at, const std::string& said, Amendment& a) {
      UnderstandingResult t = from; const nexa::application::BuiltSizes bs = nexa::application::builtSizesOf(at);
      a = amendUnderstanding(t.validated.graph, said, &bs); nexa::revision::revalidateAmended(t.validated); return t;
    };
    Amendment af; const UnderstandingResult tf = amended(u, first.plan, "add one more floor", af);
    const nexa::revision::ProposeOutcome pf = nexa::revision::proposeChange("add one more floor", af, tf, rq, wq.world.contentHash(), nullptr, 1, 50, plan, book, ctx);
    const bool proposed = pf.result == nexa::revision::ProposeOutcome::Result::Proposed;
    std::printf("ADD ONE MORE FLOOR PROPOSAL\n%s\n", pf.reply.c_str());
    h.check("Q5_add_one_more_floor_is_a_priced_proposal_on_the_version_that_stands_and_nothing_is_built",
            af.applied && proposed && pf.proposal.base_version == version1 && !pf.proposal.diff.added.empty() && pf.proposal.after.lines.size() == 3 && pf.proposal.after.total > e0.total
            && pf.proposal.after.lines[0].row == book.ground_rows.at(3) && wq.world.contentHash() == hashStanding && rq.current().version == version1
            && has(pf.reply, "Add one more floor: estimated ") && has(pf.reply, "revised total") && has(pf.reply, "say \"approve\""),
            (af.applied ? std::string() : "not applied: " + af.problem + " | ") + pf.reply.substr(0, 700));
    if (proposed) {
      OutcomeInputs pi; pi.said = "add one more floor"; pi.result = OutcomeContract::Result::Proposed; pi.graph = &u.validated.graph; pi.plan = &rq.current().plan; pi.plan_before = &rq.current().plan;
      pi.amendment = &af; pi.proposal = &pf.proposal; pi.world = &wq.world; pi.built = &rq.current().built; pi.before = fingerprintsOf(wq.world, rq.current().built); pi.after = pi.before;
      pi.estimate_context = ctx; pi.design_version = version1;
      const OutcomeContract pc = composeOutcome(pi);
      const std::string pr = pc.reply();
      std::printf("PROPOSAL REPLY\n%s\n", pr.c_str());
      h.check("Q6_the_proposal_reply_says_what_it_would_do_its_cost_and_that_nothing_is_built_checked",
              pc.result == OutcomeContract::Result::Proposed && has(pr, "proposed, not built: This would") && has(pr, "\nCost:\n- this change: estimated ") && has(pr, "- revised total ")
              && has(pr, "incomplete: not priced - ") && has(pr, "nothing on screen was built or changed") && has(pr, "(version " + std::to_string(version1)), pr.substr(0, 1600));
      // changed in words before it is approved: priced again, on the same version
      Amendment ar; const UnderstandingResult tr = amended(pf.proposal.proposed, pf.proposal.plan, "make the second floor 3 m tall", ar);
      const nexa::revision::ProposeOutcome p2 = nexa::revision::proposeChange("make the second floor 3 m tall", ar, tr, rq, wq.world.contentHash(), &pf.proposal, 2, 51, plan, book, ctx);
      h.check("Q7_a_proposal_changed_in_words_is_priced_again_on_the_same_version",
              ar.applied && p2.result == nexa::revision::ProposeOutcome::Result::Proposed && p2.proposal.base_version == version1 && p2.proposal.said.size() == 2 && wq.world.contentHash() == hashStanding,
              (ar.applied ? std::string() : "not applied: " + ar.problem + " | ") + p2.reply.substr(0, 400));
      // the size the words asked for, held against the proposal's own plan (the owner's journey of 17:39 showed no sign of it)
      if (p2.result == nexa::revision::ProposeOutcome::Result::Proposed) {
        OutcomeInputs p2i = pi; p2i.said = "make the second floor 3 m tall"; p2i.amendment = &ar; p2i.proposal = &p2.proposal;
        const std::string p2r = composeOutcome(p2i).reply();
        h.check("Q7b_the_changed_proposal_says_the_size_asked_as_planned_and_not_built", has(p2r, "asked 3 m tall, planned 3 m in the proposal; not built") && has(p2r, "changes the open proposal \"add one more floor\""), p2r.substr(0, 1600));
      }
      const nexa::revision::Proposal& toBuild = p2.result == nexa::revision::ProposeOutcome::Result::Proposed ? p2.proposal : pf.proposal;
      nexa::revision::EstimateContext tight = ctx; tight.budget = toBuild.after.total - 1.0; tight.budget_currency = "INR";
      const std::string over = nexa::revision::approvalBlocked(toBuild, rq, wq.world.contentHash(), tight, false);
      h.check("Q8_a_total_over_the_budget_needs_the_persons_word", has(over, "over your budget") && has(over, "approve over budget") && nexa::revision::approvalBlocked(toBuild, rq, wq.world.contentHash(), tight, true).empty(), over);
      // approved while its version stands: built through the one change path, on the same house, as a new version
      const std::string ok = nexa::revision::approvalBlocked(toBuild, rq, wq.world.contentHash(), ctx, false);
      UnderstandingResult approved = toBuild.proposed;
      const nexa::revision::ChangeOutcome builtIt = ok.empty() ? nexa::revision::changeByDiff(toBuild.sentence(), approved, 52, plan, rq, wq, none) : nexa::revision::ChangeOutcome{};
      const std::uint64_t version2 = rq.current().version;
      h.check("Q9_approved_while_its_version_stands_it_is_built_on_the_same_house_as_a_new_version",
              ok.empty() && builtIt.applied() && version2 > version1 && nexa::revision::storeyAreas(rq.current().plan).size() == 3 && wq.world.contentHash() != hashStanding,
              ok + " | " + builtIt.message);
      // the approval says what every sentence of the proposal did, not only the last one's (the owner's journey of 17:39)
      {
        nexa::revision::Proposal done = toBuild; done.status = nexa::revision::Proposal::Status::Approved;
        OutcomeInputs ai2; ai2.said = "approve"; ai2.result = OutcomeContract::Result::Changed; ai2.graph = &rq.current().understanding.validated.graph; ai2.plan = &rq.current().plan;
        ai2.plan_before = &first.plan; ai2.amendment = &toBuild.reading; ai2.change = &builtIt; ai2.proposal = &done; ai2.world = &wq.world; ai2.built = &rq.current().built;
        ai2.estimate_context = ctx; ai2.design_version = version2;
        const std::string ar2 = composeOutcome(ai2).reply();
        h.check("Q9b_the_approval_says_what_each_sentence_of_the_proposal_did",
                has(ar2, "approved and built: version " + std::to_string(version1) + " became version " + std::to_string(version2)) && has(ar2, "Added the Second Floor above the First Floor") && has(ar2, "is now 3 m tall"),
                ar2.substr(0, 1200));
      }
      const std::string stale = nexa::revision::approvalBlocked(pf.proposal, rq, wq.world.contentHash(), ctx, false);
      h.check("Q10_a_proposal_priced_on_a_version_that_no_longer_stands_builds_nothing", has(stale, "priced on version " + std::to_string(version1)) && has(stale, "stands now, so it was not built"), stale);
      // taking back returns to version 1 as it was; putting back to the approved one; a new change after taking back gets a
      // version never given before
      const nexa::application::RevisionMove back = nexa::application::undoRevision(rq, wq);
      const bool backToOne = back.moved() && rq.current().version == version1 && wq.world.contentHash() == hashStanding;
      const nexa::application::RevisionMove again = nexa::application::redoRevision(rq, wq);
      const bool againTwo = again.moved() && rq.current().version == version2;
      h.check("Q13_take_back_and_put_back_return_to_the_versions_they_had", backToOne && againTwo, std::to_string(rq.current().version));
    }
    {
      Amendment ai; const UnderstandingResult ti = amended(rq.current().understanding, rq.current().plan, "add 50 windows on the first floor at the front", ai);
      const std::uint64_t hashNow = wq.world.contentHash(), versionNow = rq.current().version;
      const nexa::revision::ProposeOutcome pi2 = ai.applied ? nexa::revision::proposeChange("add 50 windows on the first floor at the front", ai, ti, rq, wq.world.contentHash(), nullptr, 3, 53, plan, book, ctx) : nexa::revision::ProposeOutcome{};
      h.check("Q11_a_change_that_cannot_be_built_is_refused_with_nothing_proposed_and_nothing_changed",
              ai.applied && pi2.result == nexa::revision::ProposeOutcome::Result::Refused && has(pi2.reply, "Nothing is proposed") && wq.world.contentHash() == hashNow && rq.current().version == versionNow,
              pi2.reply.substr(0, 400));
      // the refusal's reply does not say the refused reading as done ("Added 50 windows ... There are now 54 windows.", then
      // "not done" - the owner's journey of 17:39)
      OutcomeInputs ri; ri.said = "add 50 windows on the first floor at the front"; ri.result = OutcomeContract::Result::Refused; ri.graph = &rq.current().understanding.validated.graph;
      ri.plan = &rq.current().plan; ri.plan_before = &rq.current().plan; ri.amendment = &ai; ri.world = &wq.world; ri.built = &rq.current().built; ri.old_reply = pi2.reply;
      const std::string rr2 = composeOutcome(ri).reply();
      h.check("Q11b_a_refused_change_is_not_said_as_done", ai.applied && !ai.explanation.empty() && has(rr2, "- not done: ") && !has(rr2, "There are now") && !has(rr2, "- Added "), rr2.substr(0, 800));
    }
    using PW = nexa::revision::ProposalWord;
    h.check("Q12_the_words_that_approve_reject_and_approve_past_the_budget",
            nexa::revision::proposalWordOrAssent("Approve.") == PW::Approve && nexa::revision::proposalWordOrAssent("yes") == PW::Approve && nexa::revision::proposalWordOrAssent("approve over budget") == PW::ApproveOverBudget
            && nexa::revision::proposalWordOrAssent("reject") == PW::Reject && nexa::revision::proposalWordOrAssent("no") == PW::Reject && nexa::revision::proposalWordOrAssent("add one more floor") == PW::None
            && nexa::revision::proposalWord("yes") == PW::None);
  }
  return h.finish(result);
}
