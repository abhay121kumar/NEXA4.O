// nexa::creation — the providers NEXA ships, for a composition root to register.
//
// Only a composition root (the Studio's FNexaComposition, the CLI's main, a test) calls these and hands the result to a
// CapabilityRegistry. The application layer never constructs a provider and never includes this header: it asks the
// registry, which compares what a plan requires with what each provider declares.
//
//   storey-envelope     experimental storeyed-building-envelope capability: slabs, wall runs with openings, stairs, roof
//   primitive-concept   the lowest-quality fallback: one primitive per part, placed by hierarchy
//   motion-behaviours   rotation, translation, hinge, state cycle and a named timeline
#pragma once

#include <memory>
#include <vector>

#include "nexa/creation/construction_schedule.hpp"
#include "nexa/creation/motion_behaviours.hpp"
#include "nexa/creation/primitive_concept.hpp"
#include "nexa/creation/procedural/storey_envelope.hpp"
#include "nexa/planning/capability.hpp"

namespace nexa::creation {

/**
 * Every plan a construction provider returns gets its construction schedule here (N9): a static plan - one that does
 * not move by itself - is given the stages, the `built` keyframes and the named states derived from what carries what,
 * so that any thing NEXA builds can be shown being built. A plan with behaviours of its own keeps its own timeline.
 * A decorator, so no provider is edited and none is special; everything else is forwarded untouched.
 */
class ScheduledConstruction final : public nexa::planning::IConstructionProvider {
 public:
  explicit ScheduledConstruction(std::shared_ptr<nexa::planning::IConstructionProvider> inner) : inner_(std::move(inner)) {}
  nexa::planning::CapabilityDescriptor describe() const override { return inner_->describe(); }
  nexa::planning::PlanResult build(const nexa::planning::PhysicalSystemPlan& plan) override { return scheduled(inner_->build(plan)); }
  nexa::planning::PlanResult build(const nexa::planning::PhysicalSystemPlan& plan, const nexa::planning::ProvisionalDesign& design) override { return scheduled(inner_->build(plan, design)); }
  std::vector<nexa::planning::CompletionSlot> slots(const nexa::planning::PhysicalSystemPlan& plan) const override { return inner_->slots(plan); }
  std::vector<nexa::planning::CompletionDemand> demands(const nexa::planning::PhysicalSystemPlan& plan) const override { return inner_->demands(plan); }
  nexa::planning::ProvisionalDesign propose(const nexa::planning::PhysicalSystemPlan& plan, int revision) const override { return inner_->propose(plan, revision); }
  nexa::planning::DesignFeasibility feasibility(const nexa::planning::PhysicalSystemPlan& plan, const nexa::planning::ProvisionalDesign& design) const override { return inner_->feasibility(plan, design); }
  nexa::planning::CompletenessGate gate(const nexa::planning::PhysicalSystemPlan& plan) const override { return inner_->gate(plan); }

 private:
  static nexa::planning::PlanResult scheduled(nexa::planning::PlanResult r) {
    if (r.ok && isStaticPlan(r.plan)) scheduleConstruction(r.plan);
    return r;
  }
  std::shared_ptr<nexa::planning::IConstructionProvider> inner_;
};

/** `layoutProposer`: a learned layout proposer for the storey envelope (pre-N11 learning checkpoint L1), or none - the
 *  default, and every composition before L1. The composition root decides; creation only asks it. */
inline std::vector<std::shared_ptr<nexa::planning::IConstructionProvider>> standardConstructionProviders(std::shared_ptr<const nexa::planning::ILayoutProposer> layoutProposer = nullptr) {
  return {std::make_shared<ScheduledConstruction>(std::make_shared<procedural::StoreyEnvelopeProvider>(procedural::SpatialDefaults{}, procedural::SolverOptions{}, std::move(layoutProposer))),
          std::make_shared<ScheduledConstruction>(std::make_shared<PrimitiveConceptProvider>())};
}

inline std::vector<std::shared_ptr<nexa::planning::IBehaviourProvider>> standardBehaviourProviders() {
  return {std::make_shared<MotionBehaviourProvider>()};
}

/** A registry holding every standard provider (templates included), for the two composition roots and the tests. */
inline std::shared_ptr<nexa::planning::CapabilityRegistry> standardRegistry(std::shared_ptr<const nexa::planning::ILayoutProposer> layoutProposer = nullptr) {
  auto registry = std::make_shared<nexa::planning::CapabilityRegistry>();
  for (auto& p : standardConstructionProviders(std::move(layoutProposer))) registry->addConstruction(p);
  for (auto& p : standardBehaviourProviders()) registry->addBehaviour(p);
  return registry;
}

}  // namespace nexa::creation
