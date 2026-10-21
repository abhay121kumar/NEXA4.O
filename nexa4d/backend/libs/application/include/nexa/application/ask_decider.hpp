// nexa::application — ask or act: the judgement a sentence that adds a part calls for, learned from examples
// (ASK-NOT-GUESS plan, section 4b; owner 2026-10-19: "let a program learn relationships from examples ... wherever
// required you can add the rules").
//
// The reader turns what it has into numbers - how many were asked, whether the count was said, how many floors the
// home has, whether the floor and the side were said, whether a host was named, whether the thing is an opening,
// whether it already exists and in how many copies, how many sides a host has, whether the count equals the sides -
// and the learned unit (learning/network.hpp) gives a score for each of ACT and ASK. The examples it learns from are
// the owner's rulings (the seed below) and every add NEXA records afterwards with what followed (`nexa learn`).
//
// What stays a rule, and why: a plural with no count cannot be built (how many?); an opening that is placed needs a
// floor and a side in the end - when the decider says ACT with one unsaid, NEXA fills it with the convention and SAYS
// so, never silently; a part cannot go in itself. The rule's own decision is also what NEXA uses when no parameters
// file is on the machine, so the product stands without the file and tells the log which it used.
#pragma once

#include <cstdlib>
#include <filesystem>
#include <mutex>
#include <string>
#include <vector>

#include "nexa/foundation/log_paths.hpp"
#include "nexa/foundation/logger.hpp"
#include "nexa/learning/network.hpp"
#include "nexa/learning/training.hpp"

namespace nexa::application {

/** The measurements of an add, as the reader has them. Numbers only; no word of the sentence reaches the model. */
struct AddReading {
  int count = 0;                 // how many were asked for (0 when none was said)
  bool count_said = false;
  int floors = 0;                // floors the home has
  bool floor_said = false;
  bool side_said = false;
  bool host_named = false;       // "in the walls", "on the roof": the person named where
  bool is_opening = false;       // a door, a window: it goes in a wall of some floor, on some side
  bool exists = false;           // a part by that name is already understood
  int copies = 0;                // how many of it stand already
  int sides = 4;                 // the sides a host has (an enclosure: front, back, left, right)
  bool count_equals_sides = false;
  static std::vector<std::string> featureNames() {
    return {"count", "count_said", "floors", "floor_said", "side_said", "host_named", "is_opening", "exists", "copies", "sides", "count_equals_sides"};
  }
  std::vector<double> features() const {
    return {static_cast<double>(count), count_said ? 1.0 : 0.0, static_cast<double>(floors), floor_said ? 1.0 : 0.0, side_said ? 1.0 : 0.0, host_named ? 1.0 : 0.0,
            is_opening ? 1.0 : 0.0, exists ? 1.0 : 0.0, static_cast<double>(copies), static_cast<double>(sides), count_equals_sides ? 1.0 : 0.0};
  }
  nexa::foundation::Json toJson() const {
    nexa::foundation::Json j = nexa::foundation::Json::object();
    const auto n = featureNames(); const auto f = features();
    for (std::size_t i = 0; i < n.size(); ++i) j[n[i]] = f[i];
    return j;
  }
};

enum class Decision { Act, Ask };
inline const char* name(Decision d) { return d == Decision::Ask ? "ask" : "act"; }

struct AskDecision {
  Decision decision = Decision::Ask;
  double ask_score = 1.0;       // the ASK score (the ACT score is 1 - this)
  bool from_model = false;      // true when learned parameters decided; false when the rule did
  std::string why;              // one line for the log
};

class AskDecider {
 public:
  static const std::vector<std::string>& outputNames() { static const std::vector<std::string> n{"act", "ask"}; return n; }

  /** The rule, as the regulations state it: ask when something that must be known for the build is unsaid and the
   *  convention does not settle it (four openings named into the walls are the four sides). */
  static Decision ruleOf(const AddReading& r) {
    if (!r.count_said && r.count == 0) return Decision::Ask;
    if (!r.is_opening) return Decision::Act;
    if (r.host_named && r.count_equals_sides) return Decision::Act;
    const bool floorMissing = r.floors > 1 && !r.floor_said;
    return (floorMissing || !r.side_said) ? Decision::Ask : Decision::Act;
  }

  /** Where the learned parameters live: <repo>/backend/assets/learning/ask-decider.json (NEXA_ASK_DECIDER overrides). */
  static std::filesystem::path defaultParameters(const std::filesystem::path& hint = {}) {
    if (const char* p = std::getenv("NEXA_ASK_DECIDER"); p && *p) return p;
    if (auto root = nexa::foundation::repoRootFrom(hint)) return *root / "backend" / "assets" / "learning" / "ask-decider.json";
    return "ask-decider.json";
  }
  static std::filesystem::path defaultExamples(const std::filesystem::path& hint = {}) {
    if (auto root = nexa::foundation::repoRootFrom(hint)) return *root / "backend" / "assets" / "learning" / "ask-decider-examples.json";
    return "ask-decider-examples.json";
  }
  /** Test runs and scripts never feed the record (NEXA_LEARNING_RECORD=off): the examples must be a person's. */
  static bool recordingOff() { const char* r = std::getenv("NEXA_LEARNING_RECORD"); return r && std::string(r) == "off"; }
  /** The running record every add is appended to with what followed: <repo>/builds/learning/ask-decider.jsonl. */
  static std::filesystem::path defaultRecord(const std::filesystem::path& hint = {}) {
    const std::filesystem::path dir = nexa::foundation::logRoot(hint).parent_path() / "builds" / "learning";
    std::error_code ec; std::filesystem::create_directories(dir, ec);
    return dir / "ask-decider.jsonl";
  }

  bool load(const std::filesystem::path& path) {
    nexa::learning::Network n;
    if (!nexa::learning::Network::load(path.string(), n) || n.inputs() != AddReading::featureNames().size() || n.outputs() != 2) { loaded_ = false; return false; }
    model_ = std::move(n); loaded_ = true; path_ = path.string();
    NEXA_LOG_INFO("Ask decider : learned parameters loaded from " + path_ + " (" + std::to_string(model_.parameters()) + " parameters)");
    return true;
  }
  void unload() { loaded_ = false; path_.clear(); }
  bool loaded() const { return loaded_; }
  const std::string& path() const { return path_; }

  AskDecision decide(const AddReading& r) const {
    AskDecision d;
    const Decision rule = ruleOf(r);
    if (!loaded_) { d.decision = rule; d.ask_score = rule == Decision::Ask ? 1.0 : 0.0; d.from_model = false; d.why = "by the rule (no learned parameters loaded)"; return d; }
    const auto p = model_.predict(r.features());
    // a refused input (wrong width, a number that is not finite) is never read as a score of 0: the rule decides
    if (p.size() != 2) { d.decision = rule; d.ask_score = rule == Decision::Ask ? 1.0 : 0.0; d.from_model = false; d.why = "by the rule (the learned parameters refused the input: " + model_.checkInput(r.features()) + ")"; return d; }
    d.ask_score = p[1];
    d.decision = d.ask_score >= 0.5 ? Decision::Ask : Decision::Act;
    d.from_model = true;
    char b[96]; std::snprintf(b, sizeof b, "learned: ask %.2f / act %.2f", d.ask_score, 1.0 - d.ask_score);
    d.why = b;
    // the regulation stands over the judgement where the build could not happen at all: a count nobody said
    if (!r.count_said && r.count == 0 && d.decision == Decision::Act) { d.decision = Decision::Ask; d.why += "; the rule asks how many first"; }
    if (d.decision != rule) d.why += std::string("; the rule would ") + name(rule);
    return d;
  }

  /** One example for the record: the reading, the known outcome, where it came from. */
  static nexa::learning::Example exampleOf(const AddReading& r, Decision outcome, const std::string& source, const std::string& note) {
    nexa::learning::Example e; e.x = r.features(); e.y = outcome == Decision::Ask ? std::vector<double>{0, 1} : std::vector<double>{1, 0}; e.source = source; e.note = note; return e;
  }

  /** The owner's rulings as known outcomes (2026-10-02, 2026-10-19), the seed every training starts from. */
  static nexa::learning::Examples seed() {
    using nexa::learning::Examples;
    Examples ex; ex.input_names = AddReading::featureNames(); ex.output_names = outputNames();
    auto add = [&](int count, bool countSaid, int floors, bool floorSaid, bool sideSaid, bool host, bool opening, bool exists, int copies, Decision d, const char* source, const char* note) {
      AddReading r; r.count = count; r.count_said = countSaid; r.floors = floors; r.floor_said = floorSaid; r.side_said = sideSaid; r.host_named = host; r.is_opening = opening; r.exists = exists; r.copies = copies; r.sides = 4;
      r.count_equals_sides = countSaid && count == r.sides;
      ex.items.push_back(exampleOf(r, d, source, note));
    };
    const char* o19 = "owner ruling 2026-10-19"; const char* n7 = "N7 frozen conversation (approved 2026-10-02)"; const char* n8 = "N8 frozen modification (approved 2026-10-18)"; const char* plan = "ASK-NOT-GUESS plan 2026-10-19";
    add(2, true, 2, false, false, false, true, true, 8, Decision::Ask, o19, "add windows 2: which floor, which side");
    add(2, true, 2, true, false, false, true, true, 8, Decision::Ask, o19, "add 2 window at 1st floors: which side");
    add(2, true, 2, true, false, false, true, true, 10, Decision::Ask, o19, "add 2 window at 2nd floor: which side");
    add(2, true, 2, true, true, false, true, true, 8, Decision::Act, n8, "add 2 window in first floor in back side of home");
    add(4, true, 2, false, false, true, true, true, 8, Decision::Act, n7, "add four windows in the walls: one on each side");
    add(1, true, 2, false, false, true, false, false, 0, Decision::Act, n7, "put a chimney on the roof");
    add(1, true, 2, true, false, true, false, false, 0, Decision::Act, n7, "add a kitchen on the ground floor");
    add(1, true, 2, false, false, false, true, true, 1, Decision::Ask, plan, "add a door: which floor, which side");
    add(1, true, 2, true, true, false, true, true, 1, Decision::Act, plan, "add a door on the ground floor at the front");
    add(2, true, 2, false, true, false, true, true, 8, Decision::Ask, plan, "add 2 windows at the back: which floor");
    add(2, true, 1, false, false, false, true, true, 4, Decision::Ask, plan, "one floor, add 2 windows: which side");
    add(2, true, 1, false, true, false, true, true, 4, Decision::Act, plan, "one floor, add 2 windows at the front");
    add(3, true, 2, false, false, true, true, true, 8, Decision::Ask, plan, "add 3 windows in the walls: three are not the four sides");
    add(4, true, 2, false, false, false, true, true, 8, Decision::Ask, plan, "add 4 windows with no place named: asked");
    add(1, true, 3, true, true, false, true, true, 12, Decision::Act, plan, "three floors, a window on the second floor at the left");
    add(1, true, 3, true, false, false, true, true, 12, Decision::Ask, plan, "three floors, a window on the second floor: which side");
    add(1, true, 3, false, false, false, true, true, 12, Decision::Ask, plan, "three floors, a window: which floor, which side");
    add(2, false, 2, false, false, false, true, true, 8, Decision::Ask, plan, "add windows with no count: how many");
    add(1, true, 2, false, false, true, false, true, 1, Decision::Act, plan, "add a chimney on the roof, one already there");
    add(2, true, 2, true, false, true, false, false, 0, Decision::Act, plan, "add 2 rooms on the first floor");
    // the regulation itself as examples (owner: "wherever required you can add the rules"): the rule's own answer over
    // the whole grid of readings, so the model starts where the rule stands and the record of real adds moves it from
    // there - never below it in the cases the owner ruled on (2026-10-19 16:41: a door "at the front" with no floor said
    // was acted on by parameters that had seen no such case; the rule asks the floor)
    for (int count : {1, 2, 3, 4, 6})
      for (int floors : {1, 2, 3})
        for (int fs = 0; fs < 2; ++fs) for (int ss = 0; ss < 2; ++ss) for (int hn = 0; hn < 2; ++hn) for (int op = 0; op < 2; ++op) for (int ex2 = 0; ex2 < 2; ++ex2) for (int cp : {1, 2, 8}) {
          if (floors == 1 && fs) continue;   // one floor: nothing to say about it
          if (!ex2 && cp != 1) continue;     // what does not exist has no copies
          AddReading r; r.count = count; r.count_said = true; r.floors = floors; r.floor_said = fs != 0; r.side_said = ss != 0; r.host_named = hn != 0;
          r.is_opening = op != 0; r.exists = ex2 != 0; r.copies = ex2 ? cp : 0; r.sides = 4; r.count_equals_sides = count == 4;
          ex.items.push_back(exampleOf(r, ruleOf(r), "the rule's own answer (regulation, 2026-10-19)", ""));
        }
    return ex;
  }

  /** The process-wide decider the reader consults; a composition root loads the parameters once at start. */
  static AskDecider& instance() { static AskDecider d; return d; }

 private:
  nexa::learning::Network model_;
  bool loaded_ = false;
  std::string path_;
};

}  // namespace nexa::application
