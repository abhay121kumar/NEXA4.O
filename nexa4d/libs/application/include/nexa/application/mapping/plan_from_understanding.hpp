// nexa::application::mapping — one entry point from a validated understanding to a CreationPlan.
//
// The application chooses how an understanding becomes a world, by what the understanding contains:
//   - if the spatial planner can raise an envelope (a part with the role 'level' and a footprint), the storey-envelope
//     construction capability builds slabs, wall runs with openings, stairs and a roof, and the rest is placed inside
//   - otherwise the primitive mapper gives one primitive per part, placed by hierarchy and relationships
// In both cases the graph's relationships and the assessment travel with the plan, and the plan says which path was
// taken (provider_id), so nothing coarse can be mistaken for measured geometry.
#pragma once

#include <string>

#include "nexa/application/mapping/physical_graph_to_plan.hpp"
#include "nexa/application/mapping/spatial_planner.hpp"
#include "nexa/creation/procedural/storey_envelope.hpp"
#include "nexa/knowledge/validator.hpp"
#include "nexa/planning/plan.hpp"

namespace nexa::application::mapping {

inline nexa::planning::CreationPlan planFromUnderstanding(const nexa::knowledge::ValidatedPhysicalGraph& understanding,
                                                          const GraphSynthesisOptions& options = {}, const SpatialDefaults& defaults = {}) {
  const nexa::planning::ConstructionPlan cp = planConstruction(understanding, defaults);
  nexa::creation::procedural::StoreyEnvelopeProvider envelope;
  if (envelope.suitability(cp) > 0.0) {
    auto r = envelope.build(cp);
    if (r.ok && r.plan.validate().empty()) {
      nexa::planning::CreationPlan plan = std::move(r.plan);
      // the graph's relationships, between the entities that exist, with their provenance
      auto exists = [&](const std::string& key) { for (const auto& e : plan.entities) if (e.key == key) return true; return false; };
      for (const auto& rel : understanding.graph.relationships)
        if (exists(rel.from) && exists(rel.to))
          plan.relations.push_back({nexa::knowledge::name(rel.type), rel.from, rel.to, Json{{"provenance", nexa::knowledge::name(rel.provenance)}, {"source", rel.source}}});
      plan.assumptions.push_back("assessment: " + understanding.assessment.summary());
      if (understanding.assessment.degraded) plan.limitations.push_back("part of the understanding could not be made to hold together and was left out; see its uncertainties");
      for (const auto& need : understanding.unsupported_capabilities) plan.limitations.push_back("building this properly needs '" + need + "', which NEXA cannot do yet");
      return plan;
    }
  }
  return planFromGraph(understanding, options);
}

}  // namespace nexa::application::mapping
