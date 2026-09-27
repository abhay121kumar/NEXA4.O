// Application boundary between a proposed plan and world mutation. Used by CLI and Studio.
// Provider selection describes capability coverage; it does not authorize primitive proxies as a finished object.
#pragma once

#include "nexa/application/planning_service.hpp"
#include "nexa/application/request_anchor.hpp"
#include "nexa/foundation/cancellation.hpp"
#include "nexa/foundation/logger.hpp"

namespace nexa::application {

struct ConstructionAdmission {
  bool accepted = false;
  std::vector<std::string> reasons;
  std::string message() const {
    if (accepted) return "A validated coarse construction plan is ready.";
    std::string text = "Construction is incomplete. ";
    for (const auto& reason : reasons) { text += reason; if (text.back() != '.') text += '.'; text += ' '; }
    return text + "The current world has been kept.";
  }
  Json toJson() const { return Json{{"accepted", accepted}, {"reasons", reasons}}; }
};

/**
 * `cancel` makes this the last line of defence for a stopped request. Callers are expected to stop earlier, but this
 * is the one function both the CLI and Studio must pass through to change a world, so a cancelled request is refused
 * here even if a caller forgets. Admission is the only place allowed to say yes; it must never say yes to work
 * nobody is waiting for.
 */
inline ConstructionAdmission admitConstruction(const nexa::knowledge::ValidatedPhysicalGraph& understanding, PlanOutcome& outcome,
                                               const nexa::foundation::CancellationTokenPtr& cancel = nullptr) {
  using namespace nexa::knowledge;
  using nexa::planning::ProviderSelection;
  ConstructionAdmission result;
  auto reject = [&](const std::string& why) {
    if (!why.empty() && std::find(result.reasons.begin(), result.reasons.end(), why) == result.reasons.end()) result.reasons.push_back(why);
  };
  if (nexa::foundation::stopRequested(cancel)) {
    reject("This request was stopped before it finished: " + nexa::foundation::stopReason(cancel));
    outcome.assessment.generation_status = Generation::SemanticOutline;
    return result;   // nothing else is worth checking, and nothing may be published
  }
  if (!outcome.ok) reject(outcome.detail.empty() ? "No valid construction plan is available" : outcome.detail);
  if (outcome.construction.kind != ProviderSelection::Kind::Supported || outcome.behaviour.kind != ProviderSelection::Kind::Supported) {
    for (const auto& id : outcome.unsupported_requirements) reject(WorldPlanningService::reasonOrEmpty(outcome.system, id));
    if (result.reasons.empty()) reject("The available providers do not cover this request");
  }
  if (!outcome.gate.passed) {
    for (const auto& reason : outcome.gate.missing) reject(reason);
    if (outcome.gate.missing.empty()) reject("Construction completeness has not been established");
  }
  // Recheck the current graph after completion. A saved PASS or an earlier pass cannot authorize changed data.
  auto expected = anchorFor(understanding.graph.source_prompt).expectations();
  const auto checked = Validator().validate(understanding.graph, true, expected);
  for (int i = 0; i <= static_cast<int>(Dimension::DimensionBounds); ++i) {
    const auto dimension = static_cast<Dimension>(i);
    outcome.assessment.of(dimension) = checked.assessment.of(dimension);
    if (checked.assessment.of(dimension) != Outcome::Pass) {
      bool explained = false;
      for (const auto& d : checked.diagnostics) if (d.dimension == dimension) { reject(d.detail); explained = true; }
      if (!explained) reject(std::string("The ") + name(dimension) + " check has not passed");
    }
  }
  if (understanding.assessment.degraded || outcome.assessment.degraded) reject("Required information was removed during understanding; this result remains degraded");
  const auto& report = outcome.plan.solver_report;
  if (report.is_object() && !report.empty()) {
    if (!report.value("complete", false)) reject("The arrangement solver did not complete");
    if (report.contains("constraints")) for (const auto& constraint : report.at("constraints"))
      if (constraint.value("hard", true) && !constraint.value("satisfied", false)) reject(constraint.value("explanation", std::string("A required construction constraint failed")));
  }
  result.accepted = result.reasons.empty();
  if (!result.accepted) outcome.assessment.generation_status = Generation::SemanticOutline;
  if (result.accepted) NEXA_LOG_INFO("Admission : accepted - a validated construction plan may replace the world");
  else { NEXA_LOG_ERROR("Admission : refused, " + std::to_string(result.reasons.size()) + " reason(s); the current world is kept"); for (const auto& r : result.reasons) NEXA_LOG_ERROR("Admission refused because : " + r); }
  return result;
}

}  // namespace nexa::application
