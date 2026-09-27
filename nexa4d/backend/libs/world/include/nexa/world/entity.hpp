// nexa::world — entity. One type for whole (root), assembly (has children) and component-part (has parent).
#pragma once
#include <string>
#include <vector>

#include "nexa/foundation/ids.hpp"
#include "nexa/foundation/math.hpp"
#include "nexa/foundation/properties.hpp"

namespace nexa::world {

using foundation::Transform;

struct Entity {
  Id id = kNoId;
  std::string name;
  std::string category;          // free semantic label supplied by the creator; the core never interprets it
  Id parent = kNoId;
  std::vector<Id> children;
  Transform local{};             // frame relative to the parent
  std::vector<Id> components;
  PropertyBag state;             // named state variables
  std::vector<std::string> tags;
};

}  // namespace nexa::world
