// nexa::world — constraint DATA (Specification pattern). Evaluation lives in nexa::constraints.
// Paths: "state.<key>" | "component:<type>.<key>" | "component.<id>.<key>" | "frame.position.x" (y,z) | "frame.rotation_deg.x" | "frame.scale.x"
#pragma once
#include <limits>
#include <string>

#include "nexa/foundation/ids.hpp"

namespace nexa::world {

using foundation::Id; using foundation::kNoId;

enum class ConstraintType { Range, Equal, Fixed };

inline const char* constraintTypeName(ConstraintType c) { switch (c) { case ConstraintType::Range: return "Range"; case ConstraintType::Equal: return "Equal"; default: return "Fixed"; } }
inline ConstraintType constraintTypeFromName(const std::string& s) { if (s == "Range") return ConstraintType::Range; if (s == "Equal") return ConstraintType::Equal; return ConstraintType::Fixed; }

struct Constraint {
  Id id = kNoId;
  ConstraintType type = ConstraintType::Range;
  Id entity_a = kNoId; std::string path_a;
  Id entity_b = kNoId; std::string path_b;     // Equal only
  double min = -std::numeric_limits<double>::infinity();
  double max = std::numeric_limits<double>::infinity();
  double fixed = 0.0;                          // Fixed only
  double tolerance = 1e-9;
  std::string message;
  bool enabled = true;
};

}  // namespace nexa::world
