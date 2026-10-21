// nexa::application — the task adapter of the pre-N11 learning checkpoint L1 (plan
// docs/roadmap/PRE-N11-LEARNING-CHECKPOINT-PLAN-2026-10-19.md, section 3 - the contract this file implements).
//
//   task  layout.band-shares/v1: one band of one level; the model proposes how the band's length is shared among its
//         spaces. 21 numbers in (run, depth, count, six areas, six "said" flags, six "present" flags), six values out
//         (log-shares); the proposal is their softmax over the present slots times the run.
//
// What lives here and only here: which measurements become which input, what the output means, the example record with
// its provenance, the planner's own answers as synthetic examples (labelled as such), the scoring against the planner,
// the training of a small ensemble with splits by group and a manifest, and the proposer the composition roots hand to
// the layout planner. The learning core (backend/libs/learning) knows none of this; the hard checks
// (planning/band_layout.hpp) decide whether a proposal may be built. Nothing here names a kind of room.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include "nexa/foundation/log_paths.hpp"
#include "nexa/foundation/logger.hpp"
#include "nexa/foundation/serialization.hpp"
#include "nexa/learning/network.hpp"
#include "nexa/learning/training.hpp"
#include "nexa/planning/band_layout.hpp"
#include "nexa/planning/layout_proposer.hpp"

namespace nexa::application::layout_learning {

using nexa::foundation::Json;
using nexa::planning::BandCase;
using nexa::planning::LayoutOptions;

inline constexpr const char* kTask = "layout.band-shares/v1";
inline constexpr std::size_t kSlots = 6;

// ---- provenance: what kind of knowledge an example is (plan section 4)
inline constexpr const char* kOwnerConfirmed = "owner_confirmed";       // the person accepted, corrected or rejected it
inline constexpr const char* kReferenceMeasured = "reference_measured"; // measured from a real plan, with its source
inline constexpr const char* kSolverSynthetic = "solver_synthetic";     // the planner's own answer: mechanism tests only
inline constexpr const char* kWeakFeedback = "weak_feedback";           // e.g. not taken back: recorded, never a label
inline bool independent(const std::string& provenance) { return provenance == kOwnerConfirmed || provenance == kReferenceMeasured; }
inline bool knownProvenance(const std::string& p) { return p == kOwnerConfirmed || p == kReferenceMeasured || p == kSolverSynthetic || p == kWeakFeedback; }

// ---- the contract's numbers
inline std::vector<std::string> inputNames() {
  std::vector<std::string> n{"run_m", "depth_m", "count"};
  for (std::size_t i = 1; i <= kSlots; ++i) n.push_back("area_" + std::to_string(i) + "_m2");
  for (std::size_t i = 1; i <= kSlots; ++i) n.push_back("said_" + std::to_string(i));
  for (std::size_t i = 1; i <= kSlots; ++i) n.push_back("present_" + std::to_string(i));
  return n;
}
inline std::vector<std::string> outputNames() { std::vector<std::string> n; for (std::size_t i = 1; i <= kSlots; ++i) n.push_back("logshare_" + std::to_string(i)); return n; }

/** Why the task does not cover this band (empty when it does): no space, more than six, a frame with no length. */
inline std::string declines(const BandCase& c) {
  if (c.spaces.empty()) return "the band holds no space";
  if (c.spaces.size() > kSlots) return "the band holds " + std::to_string(c.spaces.size()) + " spaces; the model was made for at most " + std::to_string(kSlots);
  if (!(c.run_m() > 0.0) || !(c.depth_m() > 0.0) || !std::isfinite(c.run_m()) || !std::isfinite(c.depth_m())) return "the band has no length or no depth";
  return {};
}
/** The identity of a band as a case (its frame and spaces, not who answered it): a prediction on a case whose identity
 *  is not in a model manifest is a case the model never saw. */
inline std::string caseId(const BandCase& c) { char b[24]; std::snprintf(b, sizeof b, "%016llx", static_cast<unsigned long long>(nexa::foundation::fnv1a64(c.toJson().dump()))); return b; }
/** The 21 inputs, in the contract's order. */
inline std::vector<double> features(const BandCase& c) {
  std::vector<double> x{c.run_m(), c.depth_m(), static_cast<double>(c.spaces.size())};
  for (std::size_t i = 0; i < kSlots; ++i) x.push_back(i < c.spaces.size() ? c.spaces[i].min_area_m2 : 0.0);
  for (std::size_t i = 0; i < kSlots; ++i) x.push_back(i < c.spaces.size() && c.spaces[i].area_said ? 1.0 : 0.0);
  for (std::size_t i = 0; i < kSlots; ++i) x.push_back(i < c.spaces.size() ? 1.0 : 0.0);
  return x;
}
/** The label for accepted widths: centred log-shares over the present slots (absent slots weigh nothing). */
inline bool target(const BandCase& c, const std::vector<double>& widths, std::vector<double>& y, std::vector<double>& w, std::string& why) {
  if (const std::string d = declines(c); !d.empty()) { why = d; return false; }
  if (widths.size() != c.spaces.size()) { why = "the widths are not one per space"; return false; }
  double sum = 0; for (double v : widths) { if (!std::isfinite(v) || v <= 0.0) { why = "a width is not a finite positive length"; return false; } sum += v; }
  if (std::fabs(sum - c.run_m()) > 1e-3) { why = "the widths do not fill the band"; return false; }
  y.assign(kSlots, 0.0); w.assign(kSlots, 0.0);
  double mean = 0; for (std::size_t i = 0; i < widths.size(); ++i) { y[i] = std::log(widths[i] / c.run_m()); mean += y[i]; }
  mean /= static_cast<double>(widths.size());
  for (std::size_t i = 0; i < widths.size(); ++i) { y[i] -= mean; w[i] = 1.0; }
  return true;
}
/** The proposal's widths from the six outputs: a softmax over the present slots, times the run. */
inline std::vector<double> widthsFromOutputs(const BandCase& c, const std::vector<double>& z) {
  const std::size_t n = std::min(c.spaces.size(), z.size());
  if (n == 0) return {};
  double m = -std::numeric_limits<double>::infinity(); for (std::size_t i = 0; i < n; ++i) m = std::max(m, z[i]);
  std::vector<double> e(n); double sum = 0; for (std::size_t i = 0; i < n; ++i) { e[i] = std::exp(z[i] - m); sum += e[i]; }
  for (auto& v : e) v = v / sum * c.run_m();
  return e;
}

// ---- the example record: one band, the widths a source gave it, and what kind of knowledge that is
struct LayoutExample {
  BandCase band;
  std::vector<double> widths;
  std::string decision = "accepted";   // accepted | rejected
  std::string provenance, group, source, note, recorded_at;
  bool isLabel() const { return decision == "accepted" && provenance != kWeakFeedback && !widths.empty(); }
  Json toJson() const {
    return Json{{"format", "nexa.layout.example/v1"}, {"task", kTask}, {"band", band.toJson()}, {"widths", widths}, {"decision", decision},
                {"provenance", provenance}, {"group", group}, {"source", source}, {"note", note}, {"recorded_at", recorded_at}};
  }
  std::string identity() const { char b[24]; std::snprintf(b, sizeof b, "%016llx", static_cast<unsigned long long>(nexa::foundation::fnv1a64(toJson().dump()))); return b; }
  /** Reads a record line; false (and why) when it is not a valid one - so a bad line is reported, never trained on. */
  static bool fromJson(const Json& j, LayoutExample& e, std::string& why) {
    try {
      if (j.value("format", std::string()) != "nexa.layout.example/v1") { why = "not a nexa.layout.example/v1 record"; return false; }
      if (j.value("task", std::string()) != kTask) { why = "a record of another task"; return false; }
      LayoutExample x;
      if (!BandCase::fromJson(j.at("band"), x.band, why)) return false;
      x.widths = j.value("widths", std::vector<double>{});
      x.decision = j.value("decision", std::string("accepted"));
      x.provenance = j.value("provenance", std::string()); x.group = j.value("group", std::string()); x.source = j.value("source", std::string());
      x.note = j.value("note", std::string()); x.recorded_at = j.value("recorded_at", std::string());
      if (x.decision != "accepted" && x.decision != "rejected") { why = "the decision must be accepted or rejected"; return false; }
      if (!knownProvenance(x.provenance)) { why = "an unknown provenance '" + x.provenance + "'"; return false; }
      if (x.group.empty()) { why = "a record needs the group it belongs to (its scenario, home or source)"; return false; }
      if (x.decision == "accepted") { std::vector<double> y, w; if (!target(x.band, x.widths, y, w, why)) return false; }
      e = std::move(x);
      return true;
    } catch (const std::exception& ex) { why = std::string("the record cannot be read: ") + ex.what(); return false; }
  }
  nexa::learning::Example toLearning() const {
    nexa::learning::Example e; std::string why; target(band, widths, e.y, e.w, why);
    e.x = features(band); e.source = source; e.note = note; e.group = group; e.provenance = provenance;
    return e;
  }
};

/** <repo>/builds/learning/layout-examples.jsonl (NEXA_LAYOUT_RECORD overrides): the person's reviewed examples. */
inline std::filesystem::path defaultRecord(const std::filesystem::path& hint = {}) {
  if (const char* p = std::getenv("NEXA_LAYOUT_RECORD"); p && *p) return p;
  return nexa::foundation::logRoot(hint).parent_path() / "builds" / "learning" / "layout-examples.jsonl";
}
/** <repo>/builds/learning/layout-model.json (NEXA_LAYOUT_MODEL_FILE overrides): the locally trained model. */
inline std::filesystem::path defaultModel(const std::filesystem::path& hint = {}) {
  if (const char* p = std::getenv("NEXA_LAYOUT_MODEL_FILE"); p && *p) return p;
  return nexa::foundation::logRoot(hint).parent_path() / "builds" / "learning" / "layout-model.json";
}
inline bool appendRecord(const std::filesystem::path& file, const LayoutExample& e) {
  std::error_code ec; std::filesystem::create_directories(file.parent_path(), ec);
  std::ofstream o(file, std::ios::binary | std::ios::app); if (!o) return false; o << e.toJson().dump() << "\n"; return static_cast<bool>(o);
}
/** Every valid record line; each refused line is said in `problems` with its line number, never silently dropped. */
inline std::vector<LayoutExample> loadRecord(const std::filesystem::path& file, std::vector<std::string>* problems = nullptr) {
  std::vector<LayoutExample> out; std::ifstream in(file, std::ios::binary); int n = 0;
  for (std::string line; std::getline(in, line);) {
    ++n; if (!line.empty() && line.back() == '\r') line.pop_back();
    if (n == 1 && line.size() >= 3 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);   // a byte-order mark an editor wrote
    if (line.empty()) continue;
    LayoutExample e; std::string why;
    try { if (LayoutExample::fromJson(Json::parse(line), e, why)) { out.push_back(e); continue; } } catch (const std::exception& ex) { why = std::string("not JSON: ") + ex.what(); }
    if (problems) problems->push_back("line " + std::to_string(n) + ": " + why);
  }
  return out;
}

// ---- a portable random source (the same numbers on every compiler, so a synthetic set is reproducible from its seed)
struct SplitMix { std::uint64_t s; double uniform() { std::uint64_t z = (s += 0x9E3779B97F4A7C15ULL); z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL; z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL; z ^= z >> 31; return static_cast<double>(z >> 11) * (1.0 / 9007199254740992.0); } };

/**
 * The planner's own answers over a seeded grid of levels: random footprints and spaces (an area said for some), framed
 * and assigned to bands by the planner's own rule (levelBands), shared by its own slice. Labelled solver_synthetic:
 * they test the mechanism and can never be evidence that the model learned anything the planner did not already do.
 */
inline std::vector<LayoutExample> synthesise(int scenarios, std::uint64_t seed, const LayoutOptions& opt = {}) {
  std::vector<LayoutExample> out;
  SplitMix rng{seed};
  for (int k = 0; k < scenarios; ++k) {
    const double fx = 6.0 + 10.0 * rng.uniform(), fy = 5.0 + 7.0 * rng.uniform(), wall = 0.25;
    const int n = 1 + static_cast<int>(std::floor(rng.uniform() * 8.0));
    std::vector<nexa::planning::BandSpaceCase> here;
    for (int i = 0; i < n; ++i) {
      nexa::planning::BandSpaceCase s; s.part_id = "space" + std::to_string(i + 1); s.id = s.part_id + "#1"; s.name = "space " + std::to_string(i + 1);
      if (rng.uniform() < 0.5) { s.min_area_m2 = std::round((4.0 + 14.0 * rng.uniform()) * 10.0) / 10.0; s.area_said = true; }
      here.push_back(s);
    }
    const auto lb = nexa::planning::levelBands(0, "Level", 2.7, -fx / 2 + wall, -fy / 2 + wall, fx / 2 - wall, fy / 2 - wall, here, opt);
    for (const auto& bc : lb.bands) {
      if (!declines(bc).empty()) continue;
      const auto cuts = nexa::planning::baselineCuts(bc, opt);
      if (cuts.empty()) continue;
      LayoutExample e; e.band = bc; e.widths = nexa::planning::widthsOfCuts(cuts);
      if (!nexa::planning::validateBandWidths(bc, e.widths, opt).empty()) continue;   // the planner's own answer must pass too
      e.provenance = kSolverSynthetic; e.group = "synthetic-" + std::to_string(seed) + "-" + std::to_string(k);
      e.source = "the planner's own answer (seed " + std::to_string(seed) + ", scenario " + std::to_string(k) + ")";
      out.push_back(e);
    }
  }
  return out;
}

// ---- the model: a small ensemble with the task's shape, and where its data came from
struct LayoutModel {
  nexa::learning::Ensemble ensemble;
  Json document;              // the file as read: task, names, data identity, verdict, counts
  std::string id() const { return ensemble.identity(); }
  std::string dataId() const { return document.is_object() ? document.value("data_id", std::string("unknown")) : std::string("unknown"); }
  /** Reads a model file and refuses one that is not this task's: wrong task, wrong widths, not values, no members. */
  static bool load(const std::filesystem::path& file, LayoutModel& out, std::string& why) {
    LayoutModel m;
    if (!nexa::learning::Ensemble::load(file.string(), m.ensemble, &why, &m.document)) return false;
    if (m.document.value("task", std::string()) != kTask) { why = "the model is not for " + std::string(kTask); return false; }
    const auto& f = m.ensemble.members.front();
    if (f.inputs() != inputNames().size() || f.outputs() != kSlots || f.output() != nexa::learning::Output::Values) { why = "the model does not have the task's 21 inputs and 6 value outputs"; return false; }
    out = std::move(m);
    return true;
  }
};

/** One band's proposal from the ensemble: each member's widths, their mean and spread (m). */
inline nexa::planning::BandProposal proposeWith(const LayoutModel& model, const BandCase& c) {
  nexa::planning::BandProposal p;
  p.model_id = model.id(); p.data_id = model.dataId();
  if (const std::string d = declines(c); !d.empty()) { p.why = d; return p; }
  p.inputs = features(c);
  if (const std::string bad = model.ensemble.checkInput(p.inputs); !bad.empty()) { p.why = "the model refused the input: " + bad; return p; }
  std::vector<std::vector<double>> each;
  for (const auto& m : model.ensemble.members) {
    const auto z = m.predict(p.inputs);
    if (z.size() != kSlots) { p.why = "a member gave no answer"; return p; }
    each.push_back(widthsFromOutputs(c, z));
  }
  const std::size_t n = c.spaces.size();
  p.widths.assign(n, 0.0); p.spread.assign(n, 0.0);
  for (const auto& w : each) for (std::size_t i = 0; i < n; ++i) p.widths[i] += w[i] / static_cast<double>(each.size());
  for (const auto& w : each) for (std::size_t i = 0; i < n; ++i) p.spread[i] += (w[i] - p.widths[i]) * (w[i] - p.widths[i]) / static_cast<double>(each.size());
  for (auto& s : p.spread) s = std::sqrt(s);
  p.offered = true;
  return p;
}

/** The proposer the composition roots hand to the layout planner. Shadow unless told to use; it never writes anything. */
class LearnedLayoutProposer final : public nexa::planning::ILayoutProposer {
 public:
  LearnedLayoutProposer(LayoutModel model, bool use) : model_(std::move(model)), use_(use) {}
  nexa::planning::BandProposal propose(const BandCase& band) const override { return proposeWith(model_, band); }
  bool useAccepted() const override { return use_; }
  const LayoutModel& model() const { return model_; }
 private:
  LayoutModel model_;
  bool use_ = false;
};

/** A proposer that offers nothing: the planner still records each band (its case and what was built), which is what
 *  `nexa layout capture` reads back. */
class ObservingProposer final : public nexa::planning::ILayoutProposer {
 public:
  nexa::planning::BandProposal propose(const BandCase&) const override { nexa::planning::BandProposal p; p.why = "observing only: no model asked"; return p; }
  bool useAccepted() const override { return false; }
};

/**
 * The proposer for this run, from NEXA_LAYOUT_MODEL (off | shadow | use; shadow when unset) and the model file (default
 * builds/learning/layout-model.json). None when off, when there is no model file, or when it is refused; `said` tells
 * the log which, in words.
 */
inline std::shared_ptr<const nexa::planning::ILayoutProposer> proposerFromEnvironment(const std::filesystem::path& hint, std::string& said) {
  const char* m = std::getenv("NEXA_LAYOUT_MODEL");
  const std::string mode = m && *m ? std::string(m) : std::string("shadow");
  if (mode == "off") { said = "the layout model is off (NEXA_LAYOUT_MODEL=off)"; return nullptr; }
  if (mode != "shadow" && mode != "use") { said = "NEXA_LAYOUT_MODEL='" + mode + "' is not off, shadow or use; the layout model is off"; return nullptr; }
  const std::filesystem::path file = defaultModel(hint);
  if (!std::filesystem::exists(file)) { said = "no layout model at " + file.string() + "; the planner lays out alone"; return nullptr; }
  LayoutModel model; std::string why;
  if (!LayoutModel::load(file, model, why)) { said = "the layout model at " + file.string() + " is refused: " + why + "; the planner lays out alone"; return nullptr; }
  said = "layout model " + model.id() + " (data " + model.dataId() + ", " + (model.document.is_object() ? model.document.value("verdict", std::string("no verdict")) : std::string("no verdict")) + ") in " + mode + " mode from " + file.string();
  return std::make_shared<LearnedLayoutProposer>(std::move(model), mode == "use");
}

// ---- scoring: the model against the planner on labelled examples (plan section 3)
struct Score {
  std::size_t examples = 0, offered = 0, refused = 0;
  double mae_model = std::numeric_limits<double>::quiet_NaN();           // over the proposals that passed every check
  double mae_baseline_same = std::numeric_limits<double>::quiet_NaN();   // the planner on those same examples
  double mae_baseline = std::numeric_limits<double>::quiet_NaN();        // the planner on every example
  std::size_t baseline_refused = 0;                                      // the planner's own answer failing a check (should be 0)
  Json toJson() const {
    auto num = [](double v) { return std::isfinite(v) ? Json(v) : Json(nullptr); };
    return Json{{"examples", examples}, {"offered", offered}, {"refused", refused}, {"mae_model_m", num(mae_model)},
                {"mae_planner_same_m", num(mae_baseline_same)}, {"mae_planner_m", num(mae_baseline)}, {"planner_refused", baseline_refused}};
  }
};
inline double meanAbs(const std::vector<double>& a, const std::vector<double>& b) { double s = 0; for (std::size_t i = 0; i < a.size() && i < b.size(); ++i) s += std::fabs(a[i] - b[i]); return a.empty() ? 0.0 : s / static_cast<double>(a.size()); }
inline Score scoreOn(const LayoutModel* model, const std::vector<LayoutExample>& set, const LayoutOptions& opt = {}) {
  Score s; double sm = 0, sbs = 0, sb = 0; std::size_t nm = 0, nb = 0;
  for (const auto& e : set) {
    if (!e.isLabel()) continue;
    ++s.examples;
    const auto cuts = nexa::planning::baselineCuts(e.band, opt);
    if (cuts.empty() || !nexa::planning::validateBandWidths(e.band, nexa::planning::widthsOfCuts(cuts), opt).empty()) { ++s.baseline_refused; continue; }
    const auto base = nexa::planning::widthsOfCuts(cuts);
    sb += meanAbs(base, e.widths); ++nb;
    if (!model) continue;
    const auto p = proposeWith(*model, e.band);
    if (!p.offered) continue;
    ++s.offered;
    if (!nexa::planning::validateBandWidths(e.band, p.widths, opt).empty()) { ++s.refused; continue; }   // refused, never adjusted
    sm += meanAbs(p.widths, e.widths); sbs += meanAbs(base, e.widths); ++nm;
  }
  if (nb) s.mae_baseline = sb / static_cast<double>(nb);
  if (nm) { s.mae_model = sm / static_cast<double>(nm); s.mae_baseline_same = sbs / static_cast<double>(nm); }
  return s;
}
/** The contract's test of usefulness (fixed before any training): on the independent test set, model error at most 90 %
 *  of the planner's and at least 0.10 m lower, at most 10 % refused, and something to judge. */
inline bool useful(const Score& s) {
  if (s.examples == 0 || s.offered == 0 || !std::isfinite(s.mae_model) || !std::isfinite(s.mae_baseline_same)) return false;
  const double refusedShare = static_cast<double>(s.refused) / static_cast<double>(s.offered);
  return s.mae_model <= 0.9 * s.mae_baseline_same && s.mae_baseline_same - s.mae_model >= 0.10 && refusedShare <= 0.10;
}

// ---- training: an ensemble on the training groups, scored on validation and test, with a manifest
struct TrainOptions { int members = 5; int epochs = 300; double rate = 0.01; std::uint32_t seed = 17; std::vector<std::size_t> hidden{16}; bool with_synthetic = false; };
struct TrainOutcome {
  bool ok = false;
  std::string why, verdict;
  LayoutModel model;
  Json manifest, report;
};

inline TrainOutcome trainLayout(const std::vector<LayoutExample>& records, const TrainOptions& o, const LayoutOptions& opt = {}) {
  TrainOutcome out;
  nexa::learning::TrainingConfig cfg;
  cfg.output = nexa::learning::Output::Values; cfg.hidden = o.hidden; cfg.epochs = o.epochs; cfg.rate = o.rate; cfg.split = nexa::learning::Split::ByGroup;
  // which records may teach: labels, and synthetic ones only when asked for; every record is placed in a split by group
  std::vector<LayoutExample> labels;
  Json entries = Json::array();
  std::map<std::string, std::map<std::string, int>> counts;   // provenance -> split -> n
  for (const auto& e : records) {
    const std::string split = nexa::learning::splitOfGroup(e.group, cfg.test_one_in, cfg.validation_one_in);
    const bool teaches = e.isLabel() && (e.provenance != kSolverSynthetic || o.with_synthetic);
    entries.push_back({{"id", e.identity()}, {"case_id", caseId(e.band)}, {"group", e.group}, {"provenance", e.provenance}, {"decision", e.decision}, {"split", split}, {"used", teaches}});
    if (teaches) { labels.push_back(e); ++counts[e.provenance][split]; }
  }
  nexa::learning::Examples data; data.input_names = inputNames(); data.output_names = outputNames();
  for (const auto& e : labels) data.items.push_back(e.toLearning());
  const std::string dataId = data.identity();
  auto inSplit = [&](const std::string& split, bool independentOnly, bool syntheticOnly) {
    std::vector<LayoutExample> v;
    for (const auto& e : labels) {
      if (nexa::learning::splitOfGroup(e.group, cfg.test_one_in, cfg.validation_one_in) != split) continue;
      if (independentOnly && !independent(e.provenance)) continue;
      if (syntheticOnly && e.provenance != kSolverSynthetic) continue;
      v.push_back(e);
    }
    return v;
  };
  const auto trainSet = inSplit("train", false, false);
  out.manifest = Json{{"format", "nexa.layout.manifest/v1"}, {"task", kTask}, {"data_id", dataId}, {"examples", entries}, {"counts", counts},
                      {"split_rule", "nexa.split/v1: a group's hash decides; test 1 in " + std::to_string(cfg.test_one_in) + ", validation 1 in " + std::to_string(cfg.validation_one_in)},
                      {"with_synthetic", o.with_synthetic}};
  if (trainSet.empty()) { out.why = "there is no labelled example in the training groups" + std::string(o.with_synthetic ? "" : " (synthetic examples were not asked for)"); return out; }
  LayoutModel model;
  Json memberReports = Json::array();
  for (int k = 0; k < o.members; ++k) {
    nexa::learning::TrainingConfig c = cfg; c.seed = o.seed + static_cast<std::uint32_t>(k);
    nexa::learning::TrainingReport r;
    nexa::learning::Network n = nexa::learning::train(data, c, r);
    if (!r.ok()) { out.why = r.line(); return out; }
    memberReports.push_back(r.toJson());
    model.ensemble.members.push_back(std::move(n));
  }
  // the document first: what the model is and which data it came from travel with every proposal it makes
  model.document = model.ensemble.toJson();
  model.document["task"] = kTask; model.document["input_names"] = inputNames(); model.document["output_names"] = outputNames();
  model.document["data_id"] = dataId; model.document["counts"] = counts;
  const Score trainScore = scoreOn(&model, trainSet, opt);
  const Score validation = scoreOn(&model, inSplit("validation", false, false), opt);
  const Score independentTest = scoreOn(&model, inSplit("test", true, false), opt);
  const Score syntheticTest = scoreOn(&model, inSplit("test", false, true), opt);
  const bool hasIndependentTest = independentTest.examples > 0;
  out.verdict = !hasIndependentTest ? "mechanism implemented; independent learning evidence pending"
              : useful(independentTest) ? "useful on independent examples: the model beats the planner by the contract's margin"
                                        : "not better than the planner on independent examples: a mechanism demonstration";
  out.report = Json{{"task", kTask}, {"data_id", dataId}, {"model_id", model.id()}, {"members", memberReports},
                    {"config", {{"members", o.members}, {"epochs", o.epochs}, {"rate", o.rate}, {"seed", o.seed}, {"hidden", o.hidden}, {"with_synthetic", o.with_synthetic}}},
                    {"scores", {{"train", trainScore.toJson()}, {"validation", validation.toJson()}, {"test_independent", independentTest.toJson()}, {"test_synthetic", syntheticTest.toJson()}}},
                    {"useful_rule", "independent test: model error <= 90% of the planner's and >= 0.10 m lower; <= 10% refused"},
                    {"verdict", out.verdict}};
  model.document["verdict"] = out.verdict;
  out.model = std::move(model);
  out.ok = true;
  return out;
}

/** The model file: the ensemble with the task, names, data identity, verdict and counts beside it. */
inline bool saveModel(const LayoutModel& m, const std::filesystem::path& file) {
  std::error_code ec; std::filesystem::create_directories(file.parent_path(), ec);
  Json extra = m.document; extra.erase("members"); extra.erase("format");
  return m.ensemble.save(file.string(), extra);
}

}  // namespace nexa::application::layout_learning
