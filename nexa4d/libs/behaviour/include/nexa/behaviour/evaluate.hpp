// nexa::behaviour — evaluates a world's state at time t: base state, then keyframes <= t, then behaviours.
// Deterministic: the same world and t always give the same result.
#pragma once
#include <algorithm>
#include <cmath>
#include <map>
#include <vector>

#include "nexa/foundation/properties.hpp"
#include "nexa/world/world.hpp"

namespace nexa::behaviour {

using foundation::Id; using foundation::PropertyBag; using foundation::Property;
using world::World; using world::Behaviour; using world::BehaviourType; using world::Keyframe; using world::Event;

struct StateSnapshot { double t = 0.0; std::map<Id, PropertyBag> states; };

inline Property evaluateBehaviour(const Behaviour& b, double t) {
  auto p = [&](const char* k, double dflt) { auto it = b.params.find(k); return it == b.params.end() ? dflt : it->second; };
  constexpr double twoPi = 6.283185307179586476925286766559;
  switch (b.type) {
    case BehaviourType::Rotate: return Property{std::fmod(p("rate_deg_per_s", 0.0) * t, 360.0)};
    case BehaviourType::Oscillate: { double a = p("amplitude", 0.0), per = p("period_s", 1.0), ph = p("phase_s", 0.0); return Property{per > 0.0 ? a * std::sin(twoPi * (t + ph) / per) : 0.0}; }
    case BehaviourType::Hinge: { double lo = p("min_deg", 0.0), hi = p("max_deg", 0.0), per = p("period_s", 1.0); return Property{per > 0.0 ? lo + (hi - lo) * (0.5 - 0.5 * std::cos(twoPi * t / per)) : lo}; }
    case BehaviourType::Cycle: {
      double phases = p("phases", 1.0), per = p("period_s", 1.0); std::int64_t n = static_cast<std::int64_t>(std::max(1.0, phases));
      std::int64_t k = per > 0.0 ? static_cast<std::int64_t>(std::floor(t / per * static_cast<double>(n))) : 0; return Property{static_cast<std::int64_t>(((k % n) + n) % n)};
    }
  }
  return Property{0.0};
}

// Keyframes: the latest one at or before t sets the value. Where the next keyframe of the same variable is numeric,
// the value moves linearly towards it, so a part slides into place instead of jumping. Values that are not numbers
// (names, flags) step. Deterministic: a function of t alone.
inline void applyKeyframes(const World& w, double t, std::map<Id, PropertyBag>& states) {
  std::vector<const Keyframe*> keys;
  for (auto& k : w.timeline().keys) keys.push_back(&k);
  std::stable_sort(keys.begin(), keys.end(), [](const Keyframe* a, const Keyframe* b) { return a->t < b->t; });
  for (std::size_t i = 0; i < keys.size(); ++i) {
    const Keyframe* k = keys[i];
    if (k->t > t) continue;
    // is there a later keyframe for the same target and variable that is still ahead of t?
    const Keyframe* next = nullptr;
    for (std::size_t j = i + 1; j < keys.size(); ++j)
      if (keys[j]->target == k->target && keys[j]->var == k->var) { next = keys[j]; break; }
    if (next && next->t > t && next->t > k->t) {
      double a = 0.0, b = 0.0;
      if (foundation::propertyNumber(k->value, a) && foundation::propertyNumber(next->value, b)) {
        const double u = (t - k->t) / (next->t - k->t);
        const double v = a + (b - a) * u;
        if (const auto* q = std::get_if<foundation::Quantity>(&k->value)) states[k->target].set(k->var, Property{foundation::Quantity{v, q->unit}});
        else states[k->target].set(k->var, Property{v});
        continue;
      }
    }
    if (!next || next->t > t) states[k->target].set(k->var, k->value);
  }
}

inline StateSnapshot stateAt(const World& w, double t) {
  StateSnapshot s; s.t = t;
  for (auto& [id, e] : w.entities()) s.states[id] = e.state;
  applyKeyframes(w, t, s.states);
  for (auto& [id, b] : w.behaviours()) if (b.enabled) s.states[b.target].set(b.state_var, evaluateBehaviour(b, t));
  return s;
}

// Only the variables that time changes (keyframes and behaviours), for the runtime loop.
inline std::map<Id, PropertyBag> dynamicStateAt(const World& w, double t) {
  std::map<Id, PropertyBag> out;
  applyKeyframes(w, t, out);
  for (auto& [id, b] : w.behaviours()) if (b.enabled) out[b.target].set(b.state_var, evaluateBehaviour(b, t));
  return out;
}

inline std::vector<Event> eventsUpTo(const World& w, double t) {
  std::vector<Event> out; for (auto& e : w.timeline().events) if (e.t <= t) out.push_back(e);
  std::stable_sort(out.begin(), out.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
  return out;
}

}  // namespace nexa::behaviour
