// nexa::planning — the MechanismPlan: the specialised translation of a PhysicalSystemPlan for things that move
// (checkpoint N5). A building capability reads the universal plan into a ConstructionPlan (levels, walls, openings);
// a mechanism capability reads it into this: links (the rigid bodies), joints between them (revolute, prismatic,
// fixed, gear), drivers (what moves on its own) and the operating cycle. Like the ConstructionPlan it carries no
// coordinates and no actor: a joint says "piston slides in cylinder along z", not where the piston is.
//
// No mechanism construction capability exists yet (N12 builds one to prove the architecture is not building-only);
// this contract and its translator exist now so that the same universal plan is shown to represent both the frozen
// home and the frozen engine, which is N5's exit gate.
#pragma once

#include <string>
#include <vector>

#include "nexa/foundation/serialization.hpp"

namespace nexa::planning {

using nexa::foundation::Json;

struct Link { std::string part_id, name; bool fixed = false; };   // fixed: the frame nothing moves relative to
struct Joint {
  std::string id;
  std::string kind;                 // revolute | prismatic | fixed | gear | unknown
  std::string parent_link, child_link;   // part ids: the child moves relative to the parent
  std::string axis = "none";        // x | y | z | none
  std::string from_relation;        // "rotates_about" | "slides_in" | "attached_to" | "drives"
  std::string provenance;
};
struct Driver { std::string part_id, kind; double period_s = 0.0; std::string provenance; };   // kind: rotate | translate | open_close | state_change
struct CycleStage { std::string name; double at_fraction = 0.0; };

struct MechanismPlan {
  std::string subject, subject_type;
  std::vector<Link> links;
  std::vector<Joint> joints;
  std::vector<Driver> drivers;
  std::string cycle_name; double cycle_s = 0.0; std::vector<CycleStage> stages;
  std::vector<std::string> assumptions, limitations;

  bool hasMechanism() const { return !joints.empty() || !drivers.empty(); }
  const Link* link(const std::string& id) const { for (const auto& l : links) if (l.part_id == id) return &l; return nullptr; }

  Json toJson() const {
    Json j{{"subject", subject}, {"subject_type", subject_type}, {"links", Json::array()}, {"joints", Json::array()}, {"drivers", Json::array()},
           {"cycle_name", cycle_name}, {"cycle_s", cycle_s}, {"stages", Json::array()}, {"assumptions", assumptions}, {"limitations", limitations}};
    for (const auto& l : links) j["links"].push_back({{"part_id", l.part_id}, {"name", l.name}, {"fixed", l.fixed}});
    for (const auto& x : joints) j["joints"].push_back({{"id", x.id}, {"kind", x.kind}, {"parent_link", x.parent_link}, {"child_link", x.child_link}, {"axis", x.axis}, {"from_relation", x.from_relation}, {"provenance", x.provenance}});
    for (const auto& d : drivers) j["drivers"].push_back({{"part_id", d.part_id}, {"kind", d.kind}, {"period_s", d.period_s}, {"provenance", d.provenance}});
    for (const auto& s : stages) j["stages"].push_back({{"name", s.name}, {"at_fraction", s.at_fraction}});
    return j;
  }
};

}  // namespace nexa::planning
