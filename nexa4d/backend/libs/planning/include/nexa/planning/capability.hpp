// nexa::planning — capability contracts: what a provider declares, what a plan requires, and how one is chosen.
//
// Two families of provider exist. IPlanningProvider is the historical template path (the hand-written stool) and is
// chosen by suitability against an IntentDocument. IConstructionProvider and IBehaviourProvider are the capability
// path of checkpoint N1: a provider declares the typed, versioned capabilities it provides; a planner derives the
// capabilities a PhysicalSystemPlan requires; the registry compares the two and returns a selection that is one of
//
//   Supported     every hard requirement is provided               (provider, satisfied, estimated quality and cost)
//   Partial       some are, and the provider declares what it yields instead  (provider, satisfied, missing, degraded output kind)
//   Unsupported   nothing here can build it                        (missing, and the reason in ordinary words)
//
// Selection is deterministic (registration order breaks ties) and never reads what the thing is called: it reads
// requirement ids against declared ids, nothing else. The explanation is part of the result, not a log line.
#pragma once

#include <algorithm>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "nexa/intent/document.hpp"
#include "nexa/planning/physical_system_plan.hpp"
#include "nexa/planning/plan.hpp"

namespace nexa::planning {

struct CapabilityDescriptor {
  std::string provider_id, version;
  std::vector<std::string> features;          // free words for a person ("levels", "slabs", ...)
  bool progressive = false, supports_time = false;
  // ---- the capability path (N1)
  std::vector<std::string> provides;          // typed, versioned capability ids this provider implements
  std::vector<std::string> needs;             // input requirements: the plan must require every one of these for the provider to be considered at all
  std::vector<std::string> roles;             // supported semantic roles, as words ("level", "opening", ...), for a person and for N5's plan checks
  std::vector<std::string> relations;         // supported relation types, as words ("above", "opens_through", ...)
  double quality = 0.5;                       // estimated quality of what it yields, 0..1, declared by the provider
  double cost = 1.0;                          // estimated execution cost in relative units, declared by the provider
  std::string degraded_output_kind;           // what it yields when only part of a plan's requirements are met; empty = it does not degrade
  bool providesAll(const std::vector<std::string>& ids) const {
    return std::all_of(ids.begin(), ids.end(), [&](const std::string& id) { return std::find(provides.begin(), provides.end(), id) != provides.end(); });
  }
  bool providesOne(const std::string& id) const { return std::find(provides.begin(), provides.end(), id) != provides.end(); }
  /** Every declared id is typed and versioned; a provider with a free word in its declaration is misdeclared. */
  std::vector<std::string> misdeclared() const {
    std::vector<std::string> out;
    for (const auto& id : provides) if (!isTypedCapabilityId(id)) out.push_back(id);
    for (const auto& id : needs) if (!isTypedCapabilityId(id)) out.push_back(id);
    return out;
  }
};

struct PlanResult { bool ok = false; CreationPlan plan; std::string error_code, detail; };

// ---- the template path, unchanged
class IPlanningProvider {
 public:
  virtual ~IPlanningProvider() = default;
  virtual CapabilityDescriptor describe() const = 0;
  virtual double suitability(const nexa::intent::IntentDocument&) const = 0;
  virtual PlanResult plan(const nexa::intent::IntentDocument&) = 0;
};

// ---- the capability path
/**
 * The construction gate (N7): whether what was UNDERSTOOD is complete for the scope this capability builds. Judged on
 * the universal plan's understood parts and relations - never on assumed pieces, never on entity counts. `scope` names
 * what completeness means here; `missing` says what is absent in ordinary words. Only when it passes may the product
 * say "built"; otherwise the result is a coarse concept, and the gate says why.
 */
/**
 * A need a capability has of the understanding, in NEXA's own words (N7A.4). A slot is a PROVIDER POLICY: it is NEXA's
 * rule, stated in NEXA's name, and it is never presented as something an external source said. `basis` must say what
 * makes it a need, so nobody can later mistake it for retrieved knowledge.
 *
 * `fills_with` is the provider's DEFAULT for the slot - what it will assume when nothing better fills it. A part added
 * from a default is marked `provider_default` and does NOT satisfy the completeness gate: an assumed door is not a
 * door the understanding had. It exists so geometry can still be raised, and so the person is told what was assumed.
 */
struct CompletionSlot {
  std::string id;          // "enclosure", "access", "vertical_circulation"
  std::string need;        // what the capability needs, in ordinary words
  std::string basis;       // why NEXA requires it, as NEXA's own rule
  std::string fills_with;  // the default part name, or "" when the provider has none
  std::string role;        // the semantic role such a part would have: structural_element | opening | circulation | ...
  std::string hosted_by;   // the id of the slot whose part must hold this one ("access" is hosted by "enclosure"), or ""
  // true when the need follows from the REQUEST by reasoning, not from a custom or a preference (owner ruling
  // 2026-10-02, "evidence wins": NEXA must get the obvious right itself). A part completion supplies for an entailed
  // need is DERIVED - worked out by NEXA, said in plain words - and counts as understood. A customary need (an opening
  // for daylight) stays a provider default, which never counts. `basis` then says the reasoning, not a policy.
  bool entailed = false;
  // the role of what the part filling this slot carries, at the bottom of what already rests on it ("level": what carries
  // the lowest level down to the ground), or "" (2026-10-23, the owner's run of 14:19: the foundation NEXA added stood
  // unrelated beside the ground floor it was added for, and the gate asked "What carries the ground floor?")
  std::string carries;
  // the role of what the part filling this slot stands OVER ("level": a roof over the topmost storey), or "" (2026-10-31,
  // the live run of 12:45: the roof NEXA added for an answer that named none stood related to nothing, the understanding
  // failed its own check for an isolated part, and the house was refused with "Where is the roof?")
  std::string above;
  Json toJson() const { return Json{{"id", id}, {"need", need}, {"basis", basis}, {"fills_with", fills_with}, {"role", role}, {"hosted_by", hosted_by}, {"entailed", entailed}, {"carries", carries}, {"above", above}}; }
};

/**
 * A repeated need, resolved for one request. A CompletionSlot says what a capability requires; it cannot say HOW MANY,
 * because the number belongs to the request, not to the capability. So the provider computes a demand per request and
 * the application resolves it.
 *
 * `source_constraint_id` names where the number came from ("request.constraint.level_count"), so every instance the
 * completion creates can point at the constraint that justified it rather than claiming the person named it.
 */
struct CompletionDemand {
  std::string slot_id;                 // "levels"
  std::string need, basis;             // the same ordinary words a CompletionSlot carries
  int required = 0, represented = 0;   // what the request asks for, and what the answer already has
  std::string role;                    // the semantic role each created instance takes
  std::string fills_with;              // the provider's word for one of them ("level")
  std::vector<std::string> names;      // names the request itself gave, in order; empty when it named none
  std::string source_constraint_id;
  // A count, not instances (2026-10-02): the part whose number nobody stated, and the number this provider builds of it
  // by its own convention (`required`; `represented` is the count the understanding holds now). The application writes
  // that number into the understanding - still marked unstated - so what the person reads and asks about is what is
  // built. Empty for a demand of instances (the levels).
  std::string part_id;
  // The number is the provider's own, worked out from the understanding because nobody stated one (2026-10-29: rooms and
  // no floor, so one floor). What completion adds for it is said as NEXA's, never as derived from a count the person gave.
  bool assumed = false;
  int missing() const { return required > represented ? required - represented : 0; }
  bool changesACount() const { return !part_id.empty() && required != represented; }
  /** Occupied spaces of a kind the person asked for (2026-10-30): a number the answer misses either way is settled -
   *  too few are added, too many the model alone named are taken out. */
  bool reconcilesSpaces() const { return role == "space" && part_id.empty() && required != represented; }
  Json toJson() const {
    return Json{{"slot", slot_id}, {"need", need}, {"basis", basis}, {"required", required}, {"represented", represented},
                {"missing", missing()}, {"role", role}, {"fills_with", fills_with}, {"names", names},
                {"source_constraint_id", source_constraint_id}, {"part_id", part_id}, {"assumed", assumed}};
  }
};

struct CompletenessGate {
  bool passed = false;
  std::string scope;                        // "storeyed dwelling envelope"
  std::vector<std::string> present, missing;
  std::vector<std::string> missing_ids;     // N7A.4: the slot id of each missing requirement, in the same order as `missing`
  // Needs nothing in the thing meets now because the person took away the part that met them, judged met by their word
  // (since 2026-10-19 18:51): each {"slot", "what", "need", "basis"}, the need and basis from the provider's completion
  // slot. The change that took the part says them (2026-10-23, the owner's run of 22:55: the only door was taken away and
  // the reply said nothing of what that leaves).
  Json waived = Json::array();
  Json toJson() const { return Json{{"passed", passed}, {"scope", scope}, {"present", present}, {"missing", missing}, {"waived", waived}, {"missing_ids", missing_ids}}; }
};

/** Turns a PhysicalSystemPlan into a CreationPlan for the requirements it declared. Chosen by the registry, never by name. */
class IConstructionProvider {
 public:
  virtual ~IConstructionProvider() = default;
  virtual CapabilityDescriptor describe() const = 0;
  virtual PlanResult build(const PhysicalSystemPlan&) = 0;
  /** Build honouring the provider's own provisional design. Defaults to ignoring it, so an existing provider is untouched. */
  virtual PlanResult build(const PhysicalSystemPlan& plan, const ProvisionalDesign&) { return build(plan); }
  /**
   * What this capability needs of an understanding before it can build (N7A.4). Declared as data so the completion
   * stage can try to fill a need without knowing which capability asked for it. A capability that declares no slots
   * gets no completion, which is the same behaviour as before.
   */
  virtual std::vector<CompletionSlot> slots(const PhysicalSystemPlan&) const { return {}; }
  /** A capability that declares no gate never passes one: a coarse concept is all it can honestly claim. */
  /**
   * Repeated needs whose number this request fixes. Empty for a capability with no repeated parts, which is the same
   * behaviour as before. Asked only of the SELECTED provider, so a provider must first be made eligible by a
   * requirement the plan derives from the request.
   */
  virtual std::vector<CompletionDemand> demands(const PhysicalSystemPlan&) const { return {}; }
  /**
   * Settle what the request left open, by CHOOSING among candidates the plan already carries (`open_relations`).
   * Returned by value: nothing is written into the plan, nothing into the understanding. Every choice is a
   * DesignDecision with provider, version, reason, alternatives and revision, and every implied edge carries
   * provenance "provider_assumption". A provider that has nothing to choose returns an empty design.
   */
  virtual ProvisionalDesign propose(const PhysicalSystemPlan&, int /*revision*/) const { return {}; }
  /**
   * The DESIGN verdict: would this capability's own gate pass if the design's edges were true? Evaluated over a COPY
   * of the plan with the design's relations appended, so the evidence gate is untouched and the two verdicts stay
   * separate. Every provider gets this for free; one with a finer notion of feasibility may override it.
   */
  virtual DesignFeasibility feasibility(const PhysicalSystemPlan& plan, const ProvisionalDesign& design) const {
    DesignFeasibility f;
    // Two gates, and the difference between them IS the attribution. The evidence gate reads the plan as it stands.
    // The design gate reads a copy with the provider's proposed edges appended and the provider's own default parts
    // counted (in the evidence verdict a default is not understood; in the design verdict it is the provider's own
    // matter and IS counted). An item present in both was established by the understanding; an item present only in
    // the second was made true by a provider choice, and is reported as exactly that - never as understood.
    const CompletenessGate evidence = gate(plan);
    PhysicalSystemPlan with = plan;
    for (const auto& r : design.relations) with.relations.push_back(r);
    for (auto& p : with.parts)
      if (p.provenance == "provider_default") { p.provenance = "provider_assumption"; f.depends_on_assumptions.push_back(p.id); }
    const CompletenessGate design_gate = gate(with);
    f.holds_under_decisions = design_gate.passed;
    for (const auto& item : design_gate.present) {
      const bool byEvidence = std::find(evidence.present.begin(), evidence.present.end(), item) != evidence.present.end();
      (byEvidence ? f.satisfied_by_evidence : f.satisfied_under_decisions).push_back(item);
    }
    f.unresolved = design_gate.missing;
    for (const auto& d : design.decisions) f.depends_on_decisions.push_back(d.id);
    return f;
  }
  virtual CompletenessGate gate(const PhysicalSystemPlan&) const { CompletenessGate g; g.scope = describe().provider_id + " declares no completeness gate"; g.missing = {"a completeness gate for this capability"}; return g; }
};

/** Adds behaviours, timeline and dependencies to a CreationPlan for the behaviour requirements it declared. */
class IBehaviourProvider {
 public:
  virtual ~IBehaviourProvider() = default;
  virtual CapabilityDescriptor describe() const = 0;
  /** Appends to `plan`; returns the requirement ids it satisfied. Must not remove or reorder entities. */
  virtual std::vector<std::string> apply(const PhysicalSystemPlan&, CreationPlan& plan) = 0;
};

/** The outcome of choosing a provider for a set of requirements. One type carries the three shapes; `kind` says which. */
struct ProviderSelection {
  enum class Kind { Supported, Partial, Unsupported };
  Kind kind = Kind::Unsupported;
  std::string provider_id, provider_version;
  std::vector<std::string> satisfied_requirements, missing_requirements;
  double estimated_quality = 0.0, estimated_cost = 0.0;
  std::string degraded_output_kind;        // Partial only
  std::string reason;                      // ordinary language, for every kind
  std::vector<std::string> considered;     // every provider looked at and why it was or was not chosen, in order

  static const char* name(Kind k) { return k == Kind::Supported ? "Supported" : k == Kind::Partial ? "Partial" : "Unsupported"; }
  bool usable() const { return kind != Kind::Unsupported; }
  Json toJson() const {
    return Json{{"kind", name(kind)}, {"provider_id", provider_id}, {"provider_version", provider_version},
                {"satisfied_requirements", satisfied_requirements}, {"missing_requirements", missing_requirements},
                {"estimated_quality", estimated_quality}, {"estimated_cost", estimated_cost}, {"degraded_output_kind", degraded_output_kind},
                {"reason", reason}, {"considered", considered}};
  }
};

class ICapabilityRegistry {
 public:
  virtual ~ICapabilityRegistry() = default;
  virtual ProviderSelection selectConstruction(const PhysicalSystemPlan&) const = 0;
  virtual ProviderSelection selectBehaviour(const PhysicalSystemPlan&) const = 0;
  virtual std::shared_ptr<IConstructionProvider> construction(const std::string& provider_id) const = 0;
  virtual std::shared_ptr<IBehaviourProvider> behaviour(const std::string& provider_id) const = 0;
  virtual std::vector<CapabilityDescriptor> constructionDescriptors() const = 0;
  virtual std::vector<CapabilityDescriptor> behaviourDescriptors() const = 0;
};

class CapabilityRegistry final : public ICapabilityRegistry {
 public:
  // ---- template path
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

  // ---- capability path
  void addConstruction(std::shared_ptr<IConstructionProvider> p) { construction_.push_back(std::move(p)); }
  void addBehaviour(std::shared_ptr<IBehaviourProvider> p) { behaviour_.push_back(std::move(p)); }
  std::size_t constructionCount() const { return construction_.size(); }
  std::size_t behaviourCount() const { return behaviour_.size(); }

  /**
   * Deterministic: providers are considered in registration order. A provider that provides every hard requirement is a
   * candidate for Supported; among candidates the highest declared quality wins, then the lowest cost, then order. When
   * none does, a provider that declares a degraded output kind and provides at least one requirement is a candidate for
   * Partial; the one providing the most requirements wins, then quality, then order. Otherwise Unsupported.
   */
  ProviderSelection selectConstruction(const PhysicalSystemPlan& plan) const override {
    std::vector<std::string> hard, all;
    for (const auto& r : plan.capability_requirements) { all.push_back(r.id); if (r.hard) hard.push_back(r.id); }
    std::vector<CapabilityDescriptor> ds; for (const auto& p : construction_) ds.push_back(p->describe());
    return select(ds, hard, all, plan, "construct");
  }
  ProviderSelection selectBehaviour(const PhysicalSystemPlan& plan) const override {
    std::vector<std::string> hard, all;
    for (const auto& r : plan.behaviour_requirements) { all.push_back(r.id); if (r.hard) hard.push_back(r.id); }
    std::vector<CapabilityDescriptor> ds; for (const auto& p : behaviour_) ds.push_back(p->describe());
    if (all.empty()) { ProviderSelection s; s.kind = ProviderSelection::Kind::Supported; s.reason = "the plan requires no behaviour"; return s; }
    return select(ds, hard, all, plan, "animate");
  }
  std::shared_ptr<IConstructionProvider> construction(const std::string& id) const override {
    for (const auto& p : construction_) if (p->describe().provider_id == id) return p; return nullptr;
  }
  std::shared_ptr<IBehaviourProvider> behaviour(const std::string& id) const override {
    for (const auto& p : behaviour_) if (p->describe().provider_id == id) return p; return nullptr;
  }
  std::vector<CapabilityDescriptor> constructionDescriptors() const override { std::vector<CapabilityDescriptor> out; for (const auto& p : construction_) out.push_back(p->describe()); return out; }
  std::vector<CapabilityDescriptor> behaviourDescriptors() const override { std::vector<CapabilityDescriptor> out; for (const auto& p : behaviour_) out.push_back(p->describe()); return out; }

 private:
  static std::string joined(const std::vector<std::string>& v) { std::string s; for (const auto& x : v) { if (!s.empty()) s += ", "; s += x; } return s.empty() ? "nothing" : s; }
  static std::string because(const PhysicalSystemPlan& plan, const std::string& id) {
    for (const auto& r : plan.capability_requirements) if (r.id == id) return r.because;
    for (const auto& r : plan.behaviour_requirements) if (r.id == id) return r.because;
    return {};
  }

  static ProviderSelection select(const std::vector<CapabilityDescriptor>& ds, const std::vector<std::string>& hard, const std::vector<std::string>& all,
                                  const PhysicalSystemPlan& plan, const char* verb) {
    ProviderSelection out;
    int bestFull = -1, bestPartial = -1; std::size_t bestPartialCount = 0;
    for (std::size_t i = 0; i < ds.size(); ++i) {
      const auto& d = ds[i];
      std::size_t have = 0; for (const auto& id : all) if (d.providesOne(id)) ++have;
      // input requirements first: a provider that needs a storey is not considered for a plan that requires none
      std::string unmetNeed; for (const auto& n : d.needs) if (!plan.requiresCapability(n)) { unmetNeed = n; break; }
      if (!unmetNeed.empty()) { out.considered.push_back(d.provider_id + ": not considered, it needs " + unmetNeed + " which this plan does not require"); continue; }
      if (d.providesAll(hard)) {
        if (bestFull < 0 || d.quality > ds[bestFull].quality || (d.quality == ds[bestFull].quality && d.cost < ds[bestFull].cost)) bestFull = static_cast<int>(i);
        out.considered.push_back(d.provider_id + ": provides every hard requirement (" + std::to_string(have) + " of " + std::to_string(all.size()) + "), quality " + trimmed(d.quality) + ", cost " + trimmed(d.cost));
      } else if (!d.degraded_output_kind.empty() && have > 0) {
        if (bestPartial < 0 || have > bestPartialCount || (have == bestPartialCount && d.quality > ds[bestPartial].quality)) { bestPartial = static_cast<int>(i); bestPartialCount = have; }
        out.considered.push_back(d.provider_id + ": provides " + std::to_string(have) + " of " + std::to_string(all.size()) + " requirements and can yield " + d.degraded_output_kind);
      } else {
        out.considered.push_back(d.provider_id + ": provides " + std::to_string(have) + " of " + std::to_string(all.size()) + " requirements and does not degrade");
      }
    }
    if (bestFull >= 0) {
      const auto& d = ds[bestFull];
      out.kind = ProviderSelection::Kind::Supported; out.provider_id = d.provider_id; out.provider_version = d.version;
      for (const auto& id : all) (d.providesOne(id) ? out.satisfied_requirements : out.missing_requirements).push_back(id);
      out.estimated_quality = d.quality; out.estimated_cost = d.cost;
      out.reason = d.provider_id + " can " + verb + " this: it provides " + joined(out.satisfied_requirements) + (out.missing_requirements.empty() ? "" : "; the soft requirement(s) " + joined(out.missing_requirements) + " are not provided and are left out");
      return out;
    }
    if (bestPartial >= 0) {
      const auto& d = ds[bestPartial];
      out.kind = ProviderSelection::Kind::Partial; out.provider_id = d.provider_id; out.provider_version = d.version;
      for (const auto& id : all) (d.providesOne(id) ? out.satisfied_requirements : out.missing_requirements).push_back(id);
      out.estimated_quality = d.quality; out.estimated_cost = d.cost; out.degraded_output_kind = d.degraded_output_kind;
      std::string why; for (const auto& id : out.missing_requirements) { if (!why.empty()) why += "; "; why += id; const std::string b = because(plan, id); if (!b.empty()) why += " (" + b + ")"; }
      out.reason = "no provider can " + std::string(verb) + " all of this; " + d.provider_id + " yields " + d.degraded_output_kind + " and leaves unsupported: " + why;
      return out;
    }
    out.kind = ProviderSelection::Kind::Unsupported; out.missing_requirements = all;
    std::string why; for (const auto& id : all) { if (!why.empty()) why += "; "; why += id; const std::string b = because(plan, id); if (!b.empty()) why += " (" + b + ")"; }
    out.reason = ds.empty() ? "nothing here can " + std::string(verb) + " anything yet: no provider is registered"
                            : "nothing here can " + std::string(verb) + " this: it needs " + why;
    return out;
  }
  static std::string trimmed(double v) { char buf[32]; std::snprintf(buf, sizeof buf, "%.2f", v); return buf; }

  std::vector<std::shared_ptr<IPlanningProvider>> providers_;
  std::vector<std::shared_ptr<IConstructionProvider>> construction_;
  std::vector<std::shared_ptr<IBehaviourProvider>> behaviour_;
};

}  // namespace nexa::planning
