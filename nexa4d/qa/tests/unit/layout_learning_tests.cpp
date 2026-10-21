// The pre-N11 learning checkpoint L1 (plan docs/roadmap/PRE-N11-LEARNING-CHECKPOINT-PLAN-2026-10-19.md): the task
// adapter layout.band-shares/v1, its examples and their provenance, training by group with a manifest, the scoring
// against the planner, and the proposer inside the real layout planner - shadow, use, refused, observed.
//
//   argv[1] result json      argv[2] a scratch folder
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>

#include "../support/harness.hpp"
#include "nexa/application/layout_learning.hpp"
#include "nexa/creation/procedural/space_layout.hpp"

using namespace nexa::application::layout_learning;
using nexa::planning::BandCase;
using nexa::planning::LayoutOptions;

namespace {
BandCase band(double run, double depth, std::vector<double> areas) {
  BandCase c; c.level = 0; c.band = 0; c.level_name = "Level"; c.spine_along_x = true;
  c.along_from = -run / 2; c.along_to = run / 2; c.band_lo = 0.6; c.band_hi = 0.6 + depth; c.spine_edge = 0.6; c.height_m = 2.7;
  c.interior_x0 = -run / 2; c.interior_y0 = -(0.6 + depth); c.interior_x1 = run / 2; c.interior_y1 = 0.6 + depth;
  for (std::size_t i = 0; i < areas.size(); ++i) c.spaces.push_back({"s" + std::to_string(i + 1) + "#1", "s" + std::to_string(i + 1), "space " + std::to_string(i + 1), areas[i], areas[i] > 0});
  return c;
}
/** A stand-in proposer with fixed widths, for the planner's side of the seam. */
struct FixedProposer final : nexa::planning::ILayoutProposer {
  std::vector<double> share; bool use = false;
  nexa::planning::BandProposal propose(const BandCase& c) const override {
    nexa::planning::BandProposal p; p.offered = true; p.model_id = "fixed"; p.data_id = "none";
    double s = 0; for (std::size_t i = 0; i < c.spaces.size(); ++i) s += share[i % share.size()];
    for (std::size_t i = 0; i < c.spaces.size(); ++i) p.widths.push_back(share[i % share.size()] / s * c.run_m());
    p.spread.assign(c.spaces.size(), 0.0);
    return p;
  }
  bool useAccepted() const override { return use; }
};
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "layout-learning-result.json";
  namespace fs = std::filesystem;
  const fs::path scratch = fs::path(argc > 2 ? argv[2] : ".") / "layout-learning";
  std::error_code ec; fs::create_directories(scratch, ec);
  const LayoutOptions opt;

  // ---- T1: the contract's inputs, in order; a band beyond six spaces is declined
  { const BandCase c = band(8.0, 2.6, {12.0, 0.0, 9.0});
    const auto x = features(c);
    h.check("T1_twenty_one_inputs_in_the_contracts_order", x.size() == 21 && inputNames().size() == 21 && x[0] == 8.0 && std::fabs(x[1] - 2.6) < 1e-12 && x[2] == 3.0
            && x[3] == 12.0 && x[4] == 0.0 && x[5] == 9.0 && x[9] == 1.0 && x[10] == 0.0 && x[11] == 1.0 && x[15] == 1.0 && x[17] == 1.0 && x[18] == 0.0);
    h.check("T1_a_band_of_seven_spaces_is_declined", !declines(band(20.0, 3.0, {0, 0, 0, 0, 0, 0, 0})).empty() && declines(c).empty());
  }
  // ---- T2: a label and its proposal agree: accepted widths -> log-shares -> the same widths back
  { const BandCase c = band(9.0, 3.0, {0, 0, 0});
    std::vector<double> y, w; std::string why;
    const bool ok = target(c, {4.0, 2.5, 2.5}, y, w, why);
    const auto back = widthsFromOutputs(c, y);
    h.check("T2_widths_to_label_and_back_are_the_same", ok && back.size() == 3 && std::fabs(back[0] - 4.0) < 1e-9 && std::fabs(back[1] - 2.5) < 1e-9 && w[3] == 0.0 && w[0] == 1.0, why);
    h.check("T2_widths_that_do_not_fill_the_band_are_no_label", !target(c, {4.0, 2.0, 2.0}, y, w, why) && !why.empty(), why);
  }
  // ---- T3: the hard checks: the planner's own widths pass; a share that breaks a rule is refused, never stretched
  { const BandCase c = band(9.0, 3.0, {12.0, 0.0, 0.0});
    const auto base = nexa::planning::widthsOfCuts(nexa::planning::baselineCuts(c, opt));
    h.check("T3_the_planners_own_widths_pass", !base.empty() && nexa::planning::validateBandWidths(c, base, opt).empty());
    const auto narrow = nexa::planning::validateBandWidths(c, {6.0, 1.5, 1.5}, opt);
    const auto small = nexa::planning::validateBandWidths(c, {2.0, 3.5, 3.5}, opt);
    const auto missing = nexa::planning::validateBandWidths(c, {4.5, 4.5}, opt);
    const auto overfull = nexa::planning::validateBandWidths(c, {4.0, 3.0, 3.0}, opt);
    h.check("T3_too_narrow_too_small_wrong_count_or_overfull_are_refused", !narrow.empty() && !small.empty() && !missing.empty() && !overfull.empty(),
            (narrow.empty() ? "" : narrow.front()) + " | " + (small.empty() ? "" : small.front()));
  }
  // ---- T4: the record: written and read back; a bad line is reported with its number, never trained on
  { const fs::path rec = scratch / "record.jsonl"; fs::remove(rec, ec);
    LayoutExample e; e.band = band(9.0, 3.0, {0, 0, 0}); e.widths = {4.0, 2.5, 2.5}; e.provenance = kReferenceMeasured; e.group = "plan-A"; e.source = "a test plan";
    LayoutExample bad = e; bad.provenance = "guess";
    appendRecord(rec, e);
    { std::ofstream o(rec, std::ios::binary | std::ios::app); o << bad.toJson().dump() << "\n" << "{ not json\n"; }
    std::vector<std::string> problems;
    const auto back = loadRecord(rec, &problems);
    const fs::path bom = scratch / "bom.jsonl";
    { std::ofstream o(bom, std::ios::binary | std::ios::trunc); o << "\xEF\xBB\xBF" << e.toJson().dump() << "\r\n"; }
    std::vector<std::string> bomProblems;
    h.check("T4_a_record_an_editor_wrote_with_a_byte_order_mark_is_read", loadRecord(bom, &bomProblems).size() == 1 && bomProblems.empty(), bomProblems.empty() ? "" : bomProblems.front());
    h.check("T4_a_record_is_read_back_and_bad_lines_are_said", back.size() == 1 && back[0].identity() == e.identity() && problems.size() == 2 && problems[0].rfind("line 2", 0) == 0,
            problems.empty() ? "" : problems.front());
  }
  // ---- T5: synthetic examples are the planner's own answers, labelled so, reproducible from their seed
  const auto syntheticA = synthesise(400, 99, opt), syntheticB = synthesise(400, 99, opt);
  { bool labelled = !syntheticA.empty(), valid = true, same = syntheticA.size() == syntheticB.size();
    for (std::size_t i = 0; i < syntheticA.size(); ++i) {
      labelled = labelled && syntheticA[i].provenance == kSolverSynthetic && syntheticA[i].group.rfind("synthetic-", 0) == 0;
      valid = valid && nexa::planning::validateBandWidths(syntheticA[i].band, syntheticA[i].widths, opt).empty();
      if (same) same = syntheticA[i].identity() == syntheticB[i].identity();
    }
    h.check("T5_synthetic_examples_are_labelled_valid_and_reproducible", labelled && valid && same, std::to_string(syntheticA.size()) + " examples");
    const Score planner = scoreOn(nullptr, syntheticA, opt);
    h.check("T5_on_its_own_answers_the_planner_has_no_error_so_synthetic_data_can_never_show_usefulness", planner.examples == syntheticA.size() && planner.mae_baseline < 1e-9);
  }
  // ---- T6: no synthetic asked for and no independent example: training is refused, with the reason
  { TrainOptions o; o.members = 2; o.epochs = 5;
    const auto t = trainLayout(syntheticA, o, opt);
    h.check("T6_with_nothing_independent_and_no_synthetic_asked_for_training_is_refused", !t.ok && t.why.find("no labelled example") != std::string::npos, t.why);
  }
  // ---- T7: synthetic only: it trains, the verdict says the evidence is pending, the manifest splits by group
  { TrainOptions o; o.members = 3; o.epochs = 60; o.with_synthetic = true;
    const auto t = trainLayout(syntheticA, o, opt);
    bool disjoint = true; std::map<std::string, std::string> splitOf;
    for (const auto& e : t.manifest.at("examples")) { const std::string g = e.at("group"), s = e.at("split"); if (splitOf.count(g) && splitOf[g] != s) disjoint = false; splitOf[g] = s; }
    h.check("T7_synthetic_trains_and_the_verdict_says_independent_evidence_is_pending", t.ok && t.verdict == "mechanism implemented; independent learning evidence pending"
            && t.report.at("scores").at("test_independent").at("examples") == 0 && t.report.at("scores").at("test_synthetic").at("examples").get<int>() > 0, t.ok ? t.verdict : t.why);
    h.check("T7_no_group_is_in_two_splits", disjoint && !splitOf.empty());
    const fs::path file = scratch / "layout-model.json";
    LayoutModel back; std::string why;
    const bool saved = t.ok && saveModel(t.model, file) && LayoutModel::load(file, back, why);
    const BandCase c = band(9.0, 3.0, {12.0, 0.0, 0.0});
    const auto p1 = proposeWith(t.model, c), p2 = saved ? proposeWith(back, c) : nexa::planning::BandProposal{};
    h.check("T7_the_model_is_saved_and_read_back_with_the_same_identity_and_proposal", saved && back.id() == t.model.id() && back.dataId() == t.model.dataId() && p1.offered && p2.offered && p1.widths == p2.widths && p1.spread.size() == 3, why);
    // a model file of another task, or of the wrong shape, is refused
    nexa::foundation::Json j; { std::ifstream in(file); in >> j; }
    j["task"] = "something.else/v1"; { std::ofstream o(scratch / "other-task.json"); o << j.dump(); }
    LayoutModel refused;
    h.check("T7_a_model_of_another_task_is_refused", !LayoutModel::load(scratch / "other-task.json", refused, why) && why.find("not for") != std::string::npos, why);
  }
  // ---- T8: the verdict can go both ways on independent examples. A fixture of measured plans (made here, labelled a
  //      fixture - it is a test of the scoring, not evidence) whose first space is always 60 % larger than the planner
  //      gives it: the model can learn that and beat the planner; with labels equal to the planner's, it cannot.
  { std::vector<LayoutExample> fixture;
    for (const auto& s : synthesise(900, 7, opt)) {
      if (s.band.spaces.size() < 2) continue;
      LayoutExample e = s; e.provenance = kReferenceMeasured; e.group = "fixture-" + s.group; e.source = "test fixture: the first space 60% larger";
      std::vector<double> w = e.widths; const double extra = w[0] * 0.6; w[0] += extra;
      for (std::size_t i = 1; i < w.size(); ++i) w[i] -= extra / static_cast<double>(w.size() - 1);
      if (!nexa::planning::validateBandWidths(e.band, w, opt).empty()) continue;
      e.widths = w; fixture.push_back(e);
    }
    TrainOptions o; o.members = 3; o.epochs = 150; o.rate = 0.01;
    const auto t = trainLayout(fixture, o, opt);
    const auto& test = t.report.at("scores").at("test_independent");
    h.check("T8_on_independent_examples_with_a_pattern_the_planner_lacks_the_model_is_judged_useful", t.ok && t.verdict.rfind("useful on independent examples", 0) == 0,
            t.ok ? t.verdict + " | " + test.dump() : t.why);
    std::vector<LayoutExample> same;
    for (const auto& s : synthesise(500, 11, opt)) { LayoutExample e = s; e.provenance = kReferenceMeasured; e.group = "fixture-same-" + s.group; same.push_back(e); }
    const auto t2 = trainLayout(same, o, opt);
    h.check("T8_when_the_measured_widths_are_the_planners_the_model_is_not_judged_useful", t2.ok && t2.verdict.rfind("not better than the planner", 0) == 0,
            t2.ok ? t2.verdict + " | " + t2.report.at("scores").at("test_independent").dump() : t2.why);
  }
  // ---- T9: inside the real planner. Shadow: recorded, the planner's layout built. Use: an accepted proposal built.
  //      Refused: recorded with the reason, the planner's layout built. Observed: every band recorded with its case.
  { using nexa::planning::RequestedSpace; using nexa::planning::Level;
    std::vector<RequestedSpace> programme; for (int i = 0; i < 3; ++i) { RequestedSpace s; s.part_id = "room" + std::to_string(i + 1); s.name = "room " + std::to_string(i + 1); s.quantity = 1; s.level = 0; programme.push_back(s); }
    std::vector<Level> levels(1); levels[0].part_id = "ground"; levels[0].name = "Ground"; levels[0].index = 0; levels[0].height_m = 2.7;
    const nexa::planning::Footprint fp{10.0, 8.0};
    const auto plain = nexa::creation::layoutSpaces(programme, levels, fp, 0.25);
    FixedProposer shadow; shadow.share = {2.0, 1.0}; shadow.use = false;
    const auto inShadow = nexa::creation::layoutSpaces(programme, levels, fp, 0.25, {}, &shadow);
    bool sameRegions = inShadow.regions.size() == plain.regions.size();
    for (std::size_t i = 0; sameRegions && i < plain.regions.size(); ++i) sameRegions = inShadow.regions[i].x0 == plain.regions[i].x0 && inShadow.regions[i].x1 == plain.regions[i].x1;
    h.check("T9_shadow_records_the_proposal_and_builds_the_planners_layout", inShadow.complete() && sameRegions && !inShadow.learning.empty() && inShadow.learning[0].at("mode") == "shadow"
            && inShadow.learning[0].at("used") == false && plain.learning.empty(), inShadow.learning.dump());
    FixedProposer use = shadow; use.use = true;
    const auto inUse = nexa::creation::layoutSpaces(programme, levels, fp, 0.25, {}, &use);
    bool usedSomewhere = false; for (const auto& r : inUse.learning) if (r.at("used") == true) usedSomewhere = true;
    bool differs = false; for (std::size_t i = 0; i < plain.regions.size() && i < inUse.regions.size(); ++i) if (std::fabs(inUse.regions[i].x1 - plain.regions[i].x1) > 1e-6) differs = true;
    h.check("T9_use_builds_an_accepted_proposal_and_the_layout_still_passes_every_check", inUse.complete() && usedSomewhere && differs, inUse.learning.dump());
    FixedProposer bad; bad.share = {50.0, 1.0}; bad.use = true;   // the second space far below the minimum side
    const auto refused = nexa::creation::layoutSpaces(programme, levels, fp, 0.25, {}, &bad);
    bool recordedRefusal = false; for (const auto& r : refused.learning) if (r.at("valid") == false && r.at("used") == false && !r.at("failures").empty()) recordedRefusal = true;
    bool asPlain = refused.regions.size() == plain.regions.size();
    for (std::size_t i = 0; asPlain && i < plain.regions.size(); ++i) asPlain = refused.regions[i].x1 == plain.regions[i].x1;
    h.check("T9_a_refused_proposal_is_recorded_and_the_planners_layout_is_built_unchanged", refused.complete() && recordedRefusal && asPlain, refused.learning.dump());
    ObservingProposer observe;
    const auto observed = nexa::creation::layoutSpaces(programme, levels, fp, 0.25, {}, &observe);
    bool cases = !observed.learning.empty();
    for (const auto& r : observed.learning) { BandCase c; std::string why; cases = cases && r.at("offered") == false && BandCase::fromJson(r.at("case"), c, why) && r.at("built_widths").size() == c.spaces.size(); }
    h.check("T9_observing_records_every_band_with_its_case_and_what_was_built", cases && observed.complete(), observed.learning.dump());
  }
  // ---- T10: the proposer for a run: off, no file, a refused file, a good file in shadow and in use
  { const fs::path none = scratch / "no-model-here.json"; fs::remove(none, ec);
    std::string said;
#ifdef _WIN32
    _putenv_s("NEXA_LAYOUT_MODEL", "off"); _putenv_s("NEXA_LAYOUT_MODEL_FILE", none.string().c_str());
#else
    setenv("NEXA_LAYOUT_MODEL", "off", 1); setenv("NEXA_LAYOUT_MODEL_FILE", none.string().c_str(), 1);
#endif
    const bool off = proposerFromEnvironment({}, said) == nullptr && said.find("off") != std::string::npos;
#ifdef _WIN32
    _putenv_s("NEXA_LAYOUT_MODEL", "shadow");
#else
    setenv("NEXA_LAYOUT_MODEL", "shadow", 1);
#endif
    const bool missing = proposerFromEnvironment({}, said) == nullptr && said.find("no layout model") != std::string::npos;
    const fs::path broken = scratch / "broken-model.json"; { std::ofstream o(broken); o << "{\"format\":\"nexa.learning.ensemble/v1\",\"members\":[]}"; }
#ifdef _WIN32
    _putenv_s("NEXA_LAYOUT_MODEL_FILE", broken.string().c_str());
#else
    setenv("NEXA_LAYOUT_MODEL_FILE", broken.string().c_str(), 1);
#endif
    const bool refusedFile = proposerFromEnvironment({}, said) == nullptr && said.find("refused") != std::string::npos;
    const std::string refusedSaid = said;
#ifdef _WIN32
    _putenv_s("NEXA_LAYOUT_MODEL_FILE", (scratch / "layout-model.json").string().c_str()); _putenv_s("NEXA_LAYOUT_MODEL", "use");
#else
    setenv("NEXA_LAYOUT_MODEL_FILE", (scratch / "layout-model.json").string().c_str(), 1); setenv("NEXA_LAYOUT_MODEL", "use", 1);
#endif
    const auto good = proposerFromEnvironment({}, said);
    h.check("T10_the_run_proposer_is_off_absent_refused_or_loaded_and_says_which", off && missing && refusedFile && good && good->useAccepted() && said.find("use mode") != std::string::npos, refusedSaid + " | " + said);
#ifdef _WIN32
    _putenv_s("NEXA_LAYOUT_MODEL", ""); _putenv_s("NEXA_LAYOUT_MODEL_FILE", "");
#else
    unsetenv("NEXA_LAYOUT_MODEL"); unsetenv("NEXA_LAYOUT_MODEL_FILE");
#endif
  }
  return h.finish(result);
}
