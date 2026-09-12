#pragma once
#include <memory>
#include <string>
#include <vector>
#include "nexa/intent/document.hpp"
#include "nexa/planning/construction_plan.hpp"
#include "nexa/planning/plan.hpp"
namespace nexa::planning {
struct CapabilityDescriptor { std::string provider_id, version; std::vector<std::string> features; bool progressive=false, supports_time=false; };
struct PlanResult { bool ok=false; CreationPlan plan; std::string error_code, detail; };
class IPlanningProvider {
 public:
  virtual ~IPlanningProvider() = default;
  virtual CapabilityDescriptor describe() const = 0;
  virtual double suitability(const nexa::intent::IntentDocument&) const = 0;
  virtual PlanResult plan(const nexa::intent::IntentDocument&) = 0;
};
/**
 * A construction capability: turns a ConstructionPlan (levels, walls, openings, stairs, roof - generic construction
 * concepts) into a CreationPlan. Chosen by suitability against the plan's contents, never by what the thing is called;
 * a provider that raises storeyed envelopes serves a home, a school and a barn alike, and refuses an engine.
 */
class IConstructionCapabilityProvider {
 public:
  virtual ~IConstructionCapabilityProvider() = default;
  virtual CapabilityDescriptor describe() const = 0;
  virtual double suitability(const ConstructionPlan&) const = 0;
  virtual PlanResult build(const ConstructionPlan&) = 0;
};

class CapabilityRegistry {
 public:
  void add(std::shared_ptr<IPlanningProvider> p) { providers_.push_back(std::move(p)); }
  std::size_t size() const { return providers_.size(); }
  PlanResult createPlan(const nexa::intent::IntentDocument& intent) const {
    std::shared_ptr<IPlanningProvider> best; double score=0.0;
    for (const auto& p : providers_) { double s=p->suitability(intent); if (s>score) { score=s; best=p; } }
    if (!best) return {false, {}, "CAPABILITY_UNAVAILABLE", "nothing here knows how to make a " + (intent.subject.empty() ? std::string("thing like that") : intent.subject) + " yet"};
    PlanResult r=best->plan(intent); if (!r.ok) return r;
    r.plan.provider_id=best->describe().provider_id;
    auto errors=r.plan.validate();
    if (!errors.empty()) return {false, {}, "INVALID_CREATION_PLAN", errors.front()};
    return r;
  }
 private:
  std::vector<std::shared_ptr<IPlanningProvider>> providers_;
};
}  // namespace nexa::planning
