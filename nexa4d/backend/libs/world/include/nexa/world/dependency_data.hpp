// nexa::world — dependency rule DATA: dependent = factor * source + offset, on numeric paths.
// Propagation (and its reporting) lives in nexa::transactions.
#pragma once
#include <string>

#include "nexa/foundation/ids.hpp"

namespace nexa::world {

using foundation::Id; using foundation::kNoId;

struct DependencyRule {
  Id id = kNoId;
  Id source_entity = kNoId;    std::string source_path;
  Id dependent_entity = kNoId; std::string dependent_path;
  double factor = 1.0;
  double offset = 0.0;
  bool enabled = true;
};

}  // namespace nexa::world
