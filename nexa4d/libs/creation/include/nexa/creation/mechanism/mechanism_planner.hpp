// nexa::creation::mechanism — the mechanism translator: a PhysicalSystemPlan's kinematic graph becomes a MechanismPlan.
//
// The specialised translation for things that move (N5), beside the building capability's storey planner. It reads
// only the universal plan: parts with the role mechanism and the kinematic graph (rotates_about, slides_in, drives)
// become links and joints; motions become drivers; the cycle is carried over. It writes down what it had to assume
// (which link is the fixed frame) and what it could not resolve. No coordinates. No capability builds this plan yet:
// N12's mechanism provider will; until then an engine is honestly Partial.
#pragma once

#include <algorithm>
#include <set>
#include <string>
#include <vector>

#include "nexa/planning/mechanism_plan.hpp"
#include "nexa/planning/physical_system_plan.hpp"

namespace nexa::creation::mechanism {

inline nexa::planning::MechanismPlan planMechanism(const nexa::planning::PhysicalSystemPlan& g) {
  using namespace nexa::planning;
  MechanismPlan m; m.subject = g.subject; m.subject_type = g.subject_type;
  // links: every part that a kinematic edge or a motion touches, plus every part with the role mechanism
  std::set<std::string> linkIds;
  for (const auto& e : g.kinematic.edges) { linkIds.insert(e.from); linkIds.insert(e.to); }
  for (const auto& b : g.behaviours) linkIds.insert(b.part);
  for (const auto& p : g.parts) if (p.role == SemanticRole::Mechanism) linkIds.insert(p.id);
  for (const auto& p : g.parts) if (linkIds.count(p.id)) m.links.push_back({p.id, p.name, false});
  // joints from the kinematic graph
  for (const auto& e : g.kinematic.edges) {
    Joint j; j.id = e.from + ":" + e.type + ":" + e.to; j.child_link = e.from; j.parent_link = e.to; j.axis = e.axis; j.from_relation = e.type; j.provenance = e.provenance;
    if (e.type == "rotates_about") j.kind = "revolute"; else if (e.type == "slides_in") j.kind = "prismatic"; else if (e.type == "drives") j.kind = "gear"; else j.kind = "unknown";
    if (j.kind == "gear") { j.child_link = e.to; j.parent_link = e.from; }   // what is driven moves because of the driver
    m.joints.push_back(j);
  }
  // drivers: parts a motion moves on their own (nothing drives them)
  for (const auto& b : g.behaviours) {
    if (!b.driven_by.empty() && g.part(b.driven_by)) continue;
    Driver d; d.part_id = b.part; d.kind = b.kind; d.period_s = b.period_s.value_or(0.0); d.provenance = b.provenance; m.drivers.push_back(d);
  }
  if (g.cycle) { m.cycle_name = g.cycle->name; m.cycle_s = g.cycle->duration_s; for (const auto& s : g.cycle->stages) m.stages.push_back({s.name, s.at_fraction}); }
  // the fixed frame: a link that is a joint's parent and never a child and never a driver; the first such by plan order
  if (!m.joints.empty()) {
    std::set<std::string> children, drivers; for (const auto& j : m.joints) children.insert(j.child_link); for (const auto& d : m.drivers) drivers.insert(d.part_id);
    for (auto& l : m.links) if (!children.count(l.part_id) && !drivers.count(l.part_id) && std::any_of(m.joints.begin(), m.joints.end(), [&](const Joint& j) { return j.parent_link == l.part_id; })) { l.fixed = true; m.assumptions.push_back("'" + l.name + "' is taken as the fixed frame: joints hang from it and nothing moves it"); break; }
    if (std::none_of(m.links.begin(), m.links.end(), [](const Link& l) { return l.fixed; })) m.limitations.push_back("no link can be the fixed frame: every link moves or is moved; the mechanism has no ground");
  }
  if (m.joints.empty() && m.drivers.empty()) m.limitations.push_back("nothing in the plan moves or is jointed; there is no mechanism to plan");
  for (const auto& u : g.unresolved) m.limitations.push_back(u);
  return m;
}

}  // namespace nexa::creation::mechanism
