// nexa::creation — the motion behaviour provider: a plan's motions become the runtime's behaviours, its cycle the timeline.
//
// A behaviour capability. It declares which kinds of motion it can give a world (rotation, translation, opening and
// closing, a state change, and a named cycle) and leaves the rest - flow - as an explicit missing requirement the
// registry reports. It appends to a CreationPlan that a construction provider already filled; it never moves or
// removes an entity.
#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "nexa/creation/templates.hpp"
#include "nexa/planning/capability.hpp"
#include "nexa/planning/physical_system_plan.hpp"

namespace nexa::creation {

struct MotionBehaviourOptions {
  double default_cycle_s = 4.0;      // one operating cycle when the plan names none
  double hinge_open_deg = 60.0;      // how far an open_close part swings when no amount is given
};

class MotionBehaviourProvider final : public nexa::planning::IBehaviourProvider {
 public:
  explicit MotionBehaviourProvider(MotionBehaviourOptions options = {}) : options_(options) {}

  nexa::planning::CapabilityDescriptor describe() const override {
    nexa::planning::CapabilityDescriptor d;
    d.provider_id = "motion-behaviours"; d.version = "1";
    d.features = {"rotation", "oscillating translation", "hinge", "state cycle", "named timeline states"};
    d.provides = {"behaviour.motion.rotate/v1", "behaviour.motion.translate/v1", "behaviour.motion.open-close/v1", "behaviour.motion.state-change/v1", "behaviour.cycle/v1"};
    d.needs = {};
    d.quality = 0.4; d.cost = 0.5; d.supports_time = true;
    d.degraded_output_kind = "the motions it knows, the rest left still";
    return d;
  }

  std::vector<std::string> apply(const nexa::planning::PhysicalSystemPlan& g, nexa::planning::CreationPlan& plan) override {
    std::vector<std::string> satisfied;
    auto mark = [&](const char* id) { if (std::find(satisfied.begin(), satisfied.end(), id) == satisfied.end()) satisfied.push_back(id); };
    auto extentOf = [&](const std::string& key) {
      for (const auto& e : plan.entities) if (e.key == key && e.components.contains("geometry")) {
        const auto& geometry = e.components["geometry"]; double ext = 0.0;
        for (const char* k : {"x", "y", "z", "height", "major_radius"}) if (geometry.contains(k) && geometry.at(k).is_number()) ext = std::max(ext, geometry.at(k).get<double>());
        for (const char* k : {"radius", "minor_radius"}) if (geometry.contains(k) && geometry.at(k).is_number()) ext = std::max(ext, 2.0 * geometry.at(k).get<double>());
        return ext > 0.0 ? ext : 0.1;
      }
      return 0.1;
    };
    auto hasEntity = [&](const std::string& key) { return std::any_of(plan.entities.begin(), plan.entities.end(), [&](const nexa::planning::PlannedEntity& e) { return e.key == key; }); };

    const double cycle_s = (g.cycle && g.cycle->duration_s > 0.0) ? g.cycle->duration_s : options_.default_cycle_s;
    for (const auto& b : g.behaviours) {
      if (!hasEntity(b.part)) continue;
      const double period = (b.period_s && *b.period_s > 0.0) ? *b.period_s : cycle_s;
      const double phase = b.phase_fraction ? *b.phase_fraction * period : 0.0;
      const std::string axis = b.axis == "x" ? "x" : b.axis == "y" ? "y" : "z";
      if (b.kind == "rotate") {
        plan.behaviours.push_back(Json{{"target_key", b.part}, {"type", "Rotate"}, {"state_var", "spin_deg"}, {"initial", 0.0}, {"params", {{"rate_deg_per_s", 360.0 / period}}}});
        mark("behaviour.motion.rotate/v1");
      } else if (b.kind == "translate") {
        const double amplitude = (b.amount && *b.amount > 0.0) ? *b.amount : extentOf(b.part) * 0.25;
        plan.behaviours.push_back(Json{{"target_key", b.part}, {"type", "Oscillate"}, {"state_var", "stroke_" + axis + "_m"}, {"initial", 0.0},
                                       {"params", {{"amplitude", amplitude}, {"period_s", period}, {"phase_s", phase}}}});
        mark("behaviour.motion.translate/v1");
      } else if (b.kind == "open_close") {
        plan.behaviours.push_back(Json{{"target_key", b.part}, {"type", "Hinge"}, {"state_var", "open_deg"}, {"initial", 0.0},
                                       {"params", {{"min_deg", 0.0}, {"max_deg", (b.amount && *b.amount > 0.0) ? *b.amount : options_.hinge_open_deg}, {"period_s", period}}}});
        mark("behaviour.motion.open-close/v1");
      } else if (b.kind == "state_change") {
        plan.behaviours.push_back(Json{{"target_key", b.part}, {"type", "Cycle"}, {"state_var", "phase"}, {"initial", 0.0}, {"params", {{"phases", 2.0}, {"period_s", period}}}});
        mark("behaviour.motion.state-change/v1");
      }
      // flow: not provided; the registry reports it as missing
    }
    if (g.cycle || !g.behaviours.empty()) {
      plan.timeline["duration_s"] = cycle_s;
      plan.timeline["states"] = Json::array();
      if (g.cycle) { for (const auto& s : g.cycle->stages) plan.timeline["states"].push_back(namedState(s.name, std::clamp(s.at_fraction, 0.0, 1.0) * cycle_s)); mark("behaviour.cycle/v1"); }
      else plan.timeline["states"].push_back(namedState("as understood", 0.0));
    }
    return satisfied;
  }

 private:
  MotionBehaviourOptions options_;
};

}  // namespace nexa::creation
