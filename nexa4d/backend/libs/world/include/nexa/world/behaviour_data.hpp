// nexa::world — behaviour, keyframe, event and timeline DATA. Evaluation lives in nexa::behaviour.
#pragma once
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include "nexa/foundation/ids.hpp"
#include "nexa/foundation/properties.hpp"

namespace nexa::world {

using foundation::Id; using foundation::kNoId; using foundation::Json; using foundation::Property;

enum class BehaviourType { Rotate, Oscillate, Hinge, Cycle };
// Rotate    : rate_deg_per_s                 -> var = fmod(rate * t, 360)
// Oscillate : amplitude, period_s, [phase_s] -> var = amplitude * sin(2*pi*(t+phase)/period)
// Hinge     : min_deg, max_deg, period_s     -> var = min + (max-min) * (0.5 - 0.5*cos(2*pi*t/period))
// Cycle     : phases, period_s               -> var = int64( floor(t/period * phases) ) mod phases

inline const char* behaviourTypeName(BehaviourType b) {
  switch (b) { case BehaviourType::Rotate: return "Rotate"; case BehaviourType::Oscillate: return "Oscillate"; case BehaviourType::Hinge: return "Hinge"; default: return "Cycle"; }
}
inline BehaviourType behaviourTypeFromName(const std::string& s) {
  static const std::map<std::string, BehaviourType> m = {{"Rotate", BehaviourType::Rotate}, {"Oscillate", BehaviourType::Oscillate}, {"Hinge", BehaviourType::Hinge}, {"Cycle", BehaviourType::Cycle}};
  auto it = m.find(s); if (it == m.end()) throw std::invalid_argument("unknown behaviour type: " + s); return it->second;
}

struct Behaviour {
  Id id = kNoId;
  Id target = kNoId;
  BehaviourType type = BehaviourType::Rotate;
  std::string state_var;
  std::map<std::string, double> params;
  bool enabled = true;
};

struct Keyframe { double t = 0.0; Id target = kNoId; std::string var; Property value; };
struct Event { double t = 0.0; std::string type; Id target = kNoId; Json payload = Json::object(); };

struct Timeline {
  double duration_s = 0.0;
  std::vector<Keyframe> keys;
  std::vector<Event> events;
};

}  // namespace nexa::world
