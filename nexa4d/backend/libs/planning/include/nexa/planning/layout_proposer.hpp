// nexa::planning — the seam through which a learned model may PROPOSE how a band of a level is shared among its
// spaces (pre-N11 learning checkpoint L1, 2026-10-19; plan docs/roadmap/PRE-N11-LEARNING-CHECKPOINT-PLAN-2026-10-19.md).
//
// The layout planner (creation) asks a proposer, when one is given, for every band it lays out. The proposal is a set
// of widths; the planner validates it with the hard checks of band_layout.hpp and records the outcome. It never writes
// the world and never overrides a check:
//   shadow  the proposal is validated, recorded and compared; the planner's own layout is built
//   use     an accepted proposal is built; a refused one is recorded and the planner's own layout is built
// Which mode, and which model, is the composition root's to say (the Studio, the CLI, a test). Nothing here learns.
#pragma once

#include <string>
#include <vector>

#include "nexa/planning/band_layout.hpp"

namespace nexa::planning {

/** What a proposer offers for one band. `offered` false (with `why`) when it declines: no model, a band outside what it
 *  was trained for, an input it refuses. */
struct BandProposal {
  bool offered = false;
  std::vector<double> widths;     // metres, one per space, in band order
  std::vector<double> spread;     // metres: how much the model disagrees with itself, per space
  std::vector<double> inputs;     // the numbers the model received, for the record
  std::string model_id, data_id;  // the model's identity and the identity of the data it was trained on
  std::string why;
};

class ILayoutProposer {
 public:
  virtual ~ILayoutProposer() = default;
  virtual BandProposal propose(const BandCase& band) const = 0;
  /** true: an accepted proposal is built (use); false: it is only validated and recorded (shadow). */
  virtual bool useAccepted() const = 0;
};

/** What happened to one proposal, kept with the layout and written to the log. */
struct BandProposalRecord {
  int level = 0, band = 0;
  std::string mode;                       // "shadow" | "use"
  bool offered = false, valid = false, used = false;
  std::vector<double> inputs, widths, spread, baseline_widths;
  std::vector<double> built_widths;       // what was built for the band: the proposal when used, else the planner's own
  Json band_case = Json::object();        // the band as a case (its frame and spaces), so a reviewed layout can be captured
  std::vector<std::string> failures;      // why the proposal was refused (the hard checks' words), or why none was offered
  std::string model_id, data_id;
  Json toJson() const {
    return Json{{"level", level}, {"band", band}, {"mode", mode}, {"offered", offered}, {"valid", valid}, {"used", used},
                {"inputs", inputs}, {"widths", widths}, {"spread", spread}, {"baseline_widths", baseline_widths},
                {"failures", failures}, {"model_id", model_id}, {"data_id", data_id}, {"built_widths", built_widths}, {"case", band_case}};
  }
  /** One line for the log: what was proposed, against what, and what became of it. */
  std::string line() const {
    auto list = [](const std::vector<double>& v) { std::string s; char b[32]; for (std::size_t i = 0; i < v.size(); ++i) { std::snprintf(b, sizeof b, "%s%.2f", i ? " " : "", v[i]); s += b; } return s; };
    if (!offered) return "level " + std::to_string(level) + " band " + std::to_string(band) + ": no proposal (" + (failures.empty() ? std::string("declined") : failures.front()) + ")";
    std::string out = "level " + std::to_string(level) + " band " + std::to_string(band) + " [" + mode + "] model " + model_id + " data " + data_id
                    + ": inputs [" + list(inputs) + "]; widths [" + list(widths) + "] m, spread [" + list(spread) + "] m, planner [" + list(baseline_widths) + "] m; "
                    + (valid ? "passes every hard check" : "REFUSED: " + (failures.empty() ? std::string("?") : failures.front())) + (used ? "; built" : "; not built");
    return out;
  }
};

/**
 * Ask `proposer` for one band, validate what it offers with the hard checks, and say what becomes of it. `baseline` is
 * the planner's own cuts for the band, recorded beside the proposal. A proposer that throws has declined.
 */
inline BandProposalRecord proposeBand(const ILayoutProposer& proposer, const BandCase& c, const std::vector<double>& baseline, const LayoutOptions& opt) {
  BandProposalRecord r;
  r.level = c.level; r.band = c.band; r.mode = proposer.useAccepted() ? "use" : "shadow";
  r.baseline_widths = widthsOfCuts(baseline);
  BandProposal p;
  try { p = proposer.propose(c); } catch (const std::exception& e) { p = BandProposal{}; p.why = std::string("the proposer failed: ") + e.what(); }
  r.offered = p.offered; r.inputs = p.inputs; r.widths = p.widths; r.spread = p.spread; r.model_id = p.model_id; r.data_id = p.data_id;
  if (!p.offered) { r.failures.push_back(p.why.empty() ? std::string("the proposer declined") : p.why); return r; }
  r.failures = validateBandWidths(c, p.widths, opt);
  r.valid = r.failures.empty();
  r.used = r.valid && proposer.useAccepted();
  return r;
}

}  // namespace nexa::planning
