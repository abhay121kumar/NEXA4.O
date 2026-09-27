// Acceptance: unseen sentences through the whole product pipeline, scored on the outcome.
//
// The prompt file is read at run time. Its "expect" blocks are handed only to the scorer, after each case has run;
// the interpreter, planner, synthesiser and conversation never see them. That is the difference between this and the
// earlier breadth test, which fed the pipeline its own answers and searched for them.
//
// A case the product cannot make yet is expected to be refused with the thing named. That is counted as unsupported
// and reported as such; it is never counted as a pass.
#include <cmath>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include "nexa/behaviour/states.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/creation/templates/all.hpp"
#include "nexa/intent/compiler.hpp"
#include "nexa/intent/interpreter.hpp"
#include "nexa/interaction/conversation.hpp"
#include "nexa/planning/capability.hpp"
#include "nexa/runtime/kernel.hpp"
#include "../support/harness.hpp"

using nexa::foundation::Id;
using nexa::foundation::Json;
using nexa::world::World;

struct KernelSink final : nexa::creation::IWorldSink {
  nexa::runtime::WorldKernel& kernel;
  explicit KernelSink(nexa::runtime::WorldKernel& k) : kernel(k) {}
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return kernel.submit(cs); }
};

struct Run {
  std::unique_ptr<nexa::runtime::WorldKernel> kernel;
  nexa::creation::SynthesisState state;
  nexa::intent::IntentDocument intent;
  nexa::planning::CreationPlan plan;
  bool made = false;
  std::string refusal;
  Id id(const std::string& key) const { auto it = state.ids.find(key); return it == state.ids.end() ? nexa::foundation::kNoId : it->second; }
  double number(const std::string& key, const char* path) const { if (!kernel) return -999.0; auto v = kernel->view().readNumber(id(key), path); return v ? *v : -999.0; }
};

static std::unique_ptr<Run> make(const std::string& sentence) {
  auto r = std::make_unique<Run>();
  nexa::intent::Interpreter interpreter; nexa::intent::IntentCompiler compiler(interpreter);
  auto compiled = compiler.compile(sentence);
  if (!compiled.ok) { r->refusal = compiled.errors.empty() ? "not understood" : compiled.errors.front(); return r; }
  r->intent = compiled.document;
  nexa::planning::CapabilityRegistry registry; registry.add(nexa::creation::standardTemplates());
  auto planned = registry.createPlan(r->intent);
  if (!planned.ok) { r->refusal = planned.detail; return r; }
  r->plan = planned.plan;
  r->kernel = std::make_unique<nexa::runtime::WorldKernel>(World("acceptance"), 1);
  KernelSink sink(*r->kernel);
  nexa::creation::UserEdits none;
  nexa::creation::Synthesiser synth(r->plan, sink, none);
  for (const auto& o : synth.runAll(r->state)) if (!o.ok) { r->refusal = "synthesis stopped: " + o.detail; return r; }
  r->made = r->state.done();
  return r;
}

static int legCount(const Run& r) { int n = 0; for (const auto& e : r.plan.entities) if (e.key.rfind("leg_", 0) == 0) n++; return n; }
static std::string seatMaterial(const Run& r) {
  auto mats = r.kernel->view().componentsOf(r.id("seat"), "material");
  if (mats.empty()) return "";
  const auto* n = r.kernel->view().component(mats.front()).props.get<std::string>("name");
  return n ? *n : "";
}
static std::string seatShape(const Run& r) {
  auto g = r.kernel->view().componentsOf(r.id("seat"), "geometry");
  if (g.empty()) return "";
  const auto* p = r.kernel->view().component(g.front()).props.get<std::string>("primitive");
  return p ? *p : "";
}
static bool near(double a, double b, double tol = 1e-6) { return std::fabs(a - b) <= tol; }

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string resultPath = argc > 1 ? argv[1] : "acceptance-result.json";
  const std::string promptPath = argc > 2 ? argv[2] : "ACCEPTANCE-PROMPTS-v1.json";
  const std::string reportPath = argc > 3 ? argv[3] : "acceptance-report.json";

  std::ifstream in(promptPath);
  if (!in) { std::printf("FAIL cannot read %s\n", promptPath.c_str()); return 1; }
  Json file; in >> file;

  Json report = Json::object();
  report["schema"] = "nexa.acceptance-report.v1";
  report["prompt_file"] = promptPath;
  report["cases"] = Json::array();
  std::size_t supported = 0, madeRight = 0, changedRight = 0, unsupportedExpected = 0, refusedHonestly = 0, wrong = 0;

  for (const Json& c : file.at("cases")) {
    Json row = Json::object();
    row["id"] = c.at("id");
    const std::string sentence = c.at("make").get<std::string>();
    row["make"] = sentence;
    const Json& expect = c.at("expect");
    auto r = make(sentence);               // the pipeline sees only the sentence
    row["made"] = r->made;
    row["refusal"] = r->refusal;
    bool caseOk = true;
    std::vector<std::string> problems;

    if (!expect.value("made", false)) {
      unsupportedExpected++;
      const std::string names = expect.value("refusal_names", std::string{});
      const bool honest = !r->made && (names.empty() || r->refusal.find(names) != std::string::npos);
      if (honest) refusedHonestly++; else { caseOk = false; problems.push_back(r->made ? "was made although it should have been refused" : "refusal did not name the thing: " + r->refusal); }
      row["outcome"] = honest ? "unsupported, refused honestly" : "wrong";
      row["problems"] = problems;
      report["cases"].push_back(row);
      if (!caseOk) wrong++;
      continue;
    }

    supported++;
    if (!r->made) { problems.push_back("not made: " + r->refusal); caseOk = false; }
    else {
      if (expect.contains("head") && r->intent.head != expect.at("head").get<std::string>()) problems.push_back("head is " + r->intent.head);
      if (expect.contains("legs") && legCount(*r) != expect.at("legs").get<int>()) problems.push_back("legs: " + std::to_string(legCount(*r)));
      if (expect.contains("seat_top_m")) {
        // a disc seat has a height, a box seat a z size
        const double thick = seatShape(*r) == "box" ? r->number("seat", "component:geometry.z") : r->number("seat", "component:geometry.height");
        const double top = r->number("seat", "frame.position.z") + thick / 2.0;
        if (!near(top, expect.at("seat_top_m").get<double>())) problems.push_back("seat top at " + std::to_string(top));
      }
      if (expect.contains("material") && seatMaterial(*r) != expect.at("material").get<std::string>()) problems.push_back("material is " + seatMaterial(*r));
      if (expect.contains("ring") && (r->id("foot_ring") != nexa::foundation::kNoId) != expect.at("ring").get<bool>()) problems.push_back(std::string("ring ") + (r->id("foot_ring") != nexa::foundation::kNoId ? "present" : "absent"));
      if (expect.contains("seat_shape") && seatShape(*r) != expect.at("seat_shape").get<std::string>()) problems.push_back("seat shape is " + seatShape(*r));
      if (expect.contains("seat_radius_m") && !near(r->number("seat", "component:geometry.radius"), expect.at("seat_radius_m").get<double>())) problems.push_back("seat radius " + std::to_string(r->number("seat", "component:geometry.radius")));
      if (expect.contains("adjusted")) {
        bool said = false; for (const auto& a : r->plan.assumptions) if (a.find("cannot have") != std::string::npos) said = true;
        if (!said) problems.push_back("an impossible size was not said to be adjusted");
      }
      // every made thing must be internally consistent and reload identically
      if (!r->kernel->view().validate().empty()) problems.push_back("world is not internally consistent");
      try { World again = World::fromString(r->kernel->view().dump()); if (again.contentHash() != r->kernel->view().contentHash()) problems.push_back("save and reload differ"); }
      catch (const std::exception& e) { problems.push_back(std::string("save and reload failed: ") + e.what()); }
      if (problems.empty()) madeRight++;
    }

    // ---- the change, in ordinary words, scored on what happened
    if (r->made && c.contains("change")) {
      const std::string change = c.at("change").get<std::string>();
      row["change"] = change;
      nexa::interaction::Conversation talk(r->kernel->view());
      auto out = talk.say(change);
      bool applied = false;
      if (out.understood && out.proposal.ok && out.proposal.touchesTheWorld()) applied = r->kernel->submit(out.proposal.changes).ok();
      row["change_applied"] = applied;
      row["change_reply"] = out.problem.empty() ? (out.explanation.empty() ? "" : out.explanation.front()) : out.problem;
      std::vector<std::string> changeProblems;
      if (!applied) changeProblems.push_back("change not applied: " + out.problem);
      else if (c.contains("expect_after")) {
        const Json& ea = c.at("expect_after");
        if (ea.contains("height_m") && !near(r->number("root", "state.height_m"), ea.at("height_m").get<double>())) changeProblems.push_back("height is " + std::to_string(r->number("root", "state.height_m")));
        if (ea.contains("seat_radius_m") && !near(r->number("seat", "component:geometry.radius"), ea.at("seat_radius_m").get<double>())) changeProblems.push_back("seat radius is " + std::to_string(r->number("seat", "component:geometry.radius")));
        if (ea.contains("leg_radius_m")) for (int i = 1; i <= legCount(*r); ++i) if (!near(r->number("leg_" + std::to_string(i), "component:geometry.radius"), ea.at("leg_radius_m").get<double>())) { changeProblems.push_back("a leg radius is " + std::to_string(r->number("leg_" + std::to_string(i), "component:geometry.radius"))); break; }
        if (ea.contains("parts") && r->kernel->view().entities().size() != static_cast<std::size_t>(ea.at("parts").get<int>())) changeProblems.push_back("parts: " + std::to_string(r->kernel->view().entities().size()));
      }
      if (changeProblems.empty() && applied) changedRight++;
      for (const auto& p : changeProblems) problems.push_back(p);
      // and it must undo exactly
      const auto afterHash = r->kernel->view().contentHash();
      if (applied && !(r->kernel->undo() && r->kernel->redo() && r->kernel->view().contentHash() == afterHash)) problems.push_back("undo and redo were not exact");
    }

    caseOk = caseOk && problems.empty();
    row["outcome"] = caseOk ? "made and changed as asked" : "wrong";
    row["problems"] = problems;
    row["parts"] = r->kernel ? r->kernel->view().entities().size() : 0;
    if (!caseOk) wrong++;
    report["cases"].push_back(row);
  }

  Json summary = Json::object();
  summary["supported_cases"] = supported;
  summary["made_right"] = madeRight;
  summary["changed_right"] = changedRight;
  summary["unsupported_cases"] = unsupportedExpected;
  summary["refused_honestly"] = refusedHonestly;
  summary["wrong"] = wrong;
  report["summary"] = summary;
  { std::ofstream out(reportPath); out << report.dump(2) << "\n"; }

  h.check("A_1_every_supported_sentence_made_the_right_thing", madeRight == supported, std::to_string(madeRight) + "/" + std::to_string(supported));
  h.check("A_2_every_change_did_what_was_asked_and_undid_exactly", changedRight == supported, std::to_string(changedRight) + "/" + std::to_string(supported));
  h.control("F_A_1_every_unsupported_sentence_was_refused_with_the_thing_named", refusedHonestly == unsupportedExpected, std::to_string(refusedHonestly) + "/" + std::to_string(unsupportedExpected));
  h.check("A_3_nothing_was_wrong", wrong == 0, std::to_string(wrong) + " wrong");
  return h.finish(resultPath);
}
