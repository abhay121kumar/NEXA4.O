// nexa::world — relationships between entities, in two families.
#pragma once
#include <map>
#include <stdexcept>
#include <string>

#include "nexa/foundation/ids.hpp"

namespace nexa::world {

using foundation::Id; using foundation::kNoId;

enum class RelationType { PartOf, AttachedTo, Inside, Adjacent, Supports, Contains, Drives, ArticulatesAt, DependsOn, Custom };
enum class RelationFamily { Spatial, Functional };

inline RelationFamily familyOf(RelationType t) {
  switch (t) {
    case RelationType::PartOf: case RelationType::AttachedTo: case RelationType::Inside:
    case RelationType::Adjacent: case RelationType::Supports: case RelationType::Contains: return RelationFamily::Spatial;
    default: return RelationFamily::Functional;
  }
}

inline const char* relationTypeName(RelationType r) {
  switch (r) {
    case RelationType::PartOf: return "PartOf"; case RelationType::AttachedTo: return "AttachedTo"; case RelationType::Inside: return "Inside";
    case RelationType::Adjacent: return "Adjacent"; case RelationType::Supports: return "Supports"; case RelationType::Contains: return "Contains";
    case RelationType::Drives: return "Drives"; case RelationType::ArticulatesAt: return "ArticulatesAt"; case RelationType::DependsOn: return "DependsOn";
    default: return "Custom";
  }
}
inline RelationType relationTypeFromName(const std::string& s) {
  static const std::map<std::string, RelationType> m = {
    {"PartOf", RelationType::PartOf}, {"AttachedTo", RelationType::AttachedTo}, {"Inside", RelationType::Inside}, {"Adjacent", RelationType::Adjacent},
    {"Supports", RelationType::Supports}, {"Contains", RelationType::Contains}, {"Drives", RelationType::Drives}, {"ArticulatesAt", RelationType::ArticulatesAt},
    {"DependsOn", RelationType::DependsOn}, {"Custom", RelationType::Custom}};
  auto it = m.find(s); if (it == m.end()) throw std::invalid_argument("unknown relation type: " + s); return it->second;
}

struct Relation {
  Id id = kNoId;
  RelationType type = RelationType::Custom;
  std::string custom_type;   // used when type == Custom
  Id from = kNoId;
  Id to = kNoId;
  std::map<std::string, std::string> attrs;
};

}  // namespace nexa::world
