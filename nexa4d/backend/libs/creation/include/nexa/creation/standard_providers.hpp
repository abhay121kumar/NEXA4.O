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

#include "nexa/creation/motion_behaviours.hpp"
#include "nexa/creation/primitive_concept.hpp"
#include "nexa/creation/procedural/storey_envelope.hpp"
#include "nexa/planning/capability.hpp"

namespace nexa::creation {

inline std::vector<std::shared_ptr<nexa::planning::IConstructionProvider>> standardConstructionProviders() {
  return {std::make_shared<procedural::StoreyEnvelopeProvider>(), std::make_shared<PrimitiveConceptProvider>()};
}

inline std::vector<std::shared_ptr<nexa::planning::IBehaviourProvider>> standardBehaviourProviders() {
  return {std::make_shared<MotionBehaviourProvider>()};
}

/** A registry holding every standard provider (templates included), for the two composition roots and the tests. */
inline std::shared_ptr<nexa::planning::CapabilityRegistry> standardRegistry() {
  auto registry = std::make_shared<nexa::planning::CapabilityRegistry>();
  for (auto& p : standardConstructionProviders()) registry->addConstruction(p);
  for (auto& p : standardBehaviourProviders()) registry->addBehaviour(p);
  return registry;
}

}  // namespace nexa::creation
