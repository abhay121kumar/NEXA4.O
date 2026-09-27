// nexa::behaviour — named states, and inspection at a named state.
//
// A building has a construction sequence. A body has states you want to look at. An engine has an operating cycle.
// All three are the same thing: points in time worth naming. A named state is an event of type "state" carrying a
// name, so no new schema is needed and every existing mechanism (keyframes, behaviour, events, save and load)
// applies to it unchanged.
#pragma once

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

#include "nexa/behaviour/evaluate.hpp"
#include "nexa/world/world.hpp"

namespace nexa::behaviour {

using nexa::foundation::Id;
using nexa::world::World;

struct NamedState {
  std::string name;
  double t = 0.0;
  Id target = nexa::foundation::kNoId;   // set when the state belongs to one thing rather than the whole world
};

inline std::vector<NamedState> namedStates(const World& w) {
  std::vector<NamedState> out;
  for (const auto& e : w.timeline().events) {
    if (e.type != "state") continue;
    if (!e.payload.is_object() || !e.payload.contains("name")) continue;
    out.push_back({e.payload.at("name").get<std::string>(), e.t, e.target});
  }
  std::stable_sort(out.begin(), out.end(), [](const NamedState& a, const NamedState& b) { return a.t < b.t; });
  return out;
}

inline std::optional<double> timeOfState(const World& w, const std::string& name) {
  for (const auto& s : namedStates(w)) if (s.name == name) return s.t;
  return std::nullopt;
}

// The world as it stands at a named state. Reading never changes anything: the state comes back as a snapshot.
inline std::optional<StateSnapshot> stateNamed(const World& w, const std::string& name) {
  auto t = timeOfState(w, name);
  if (!t) return std::nullopt;
  return stateAt(w, *t);
}

// One value at a named state, for inspection: "how tall is the wall at 'frame'?".
inline std::optional<double> readNumberAtState(const World& w, const std::string& state, Id entity, const std::string& var) {
  auto snapshot = stateNamed(w, state);
  if (!snapshot) return std::nullopt;
  auto it = snapshot->states.find(entity);
  if (it == snapshot->states.end()) return std::nullopt;
  const auto* p = it->second.find(var);
  if (!p) return std::nullopt;
  double out = 0.0;
  if (!nexa::foundation::propertyNumber(*p, out)) return std::nullopt;
  return out;
}

}  // namespace nexa::behaviour
