// nexa::planning — the Physical System Plan (v1, checkpoint N5): the domain-neutral representation between an
// understanding and a specialised construction capability.
//
//   semantic assemblies      the systems, and every part that holds other parts
//   semantic parts           roles, shapes, sizes, materials, material behaviour, provenance, claim ids
//   interfaces               where two parts meet and how: opening, connection, joint, support, contact, flow, containment
//   containment graph        what holds what (parents and 'contains'), acyclic, one container per part
//   support graph            what carries what ('supports'), acyclic; its roots are what the load path ends on
//   flow graph               what conducts or supplies what
//   kinematic graph          what rotates about, slides in or drives what
//   spatial constraints      above, below, adjacent, aligned, intersects, opens_through, inside - relations, never coordinates
//   behavioural requirements the motions and the cycle
//   state variables          what can change: an angle, a displacement, an opening, a phase, a named state
//   uncertainty              what the model or the sources could not decide, and where they disagreed
//   capability requirements  typed, versioned, each pointing back at the element that caused it
//   unresolved questions     what the planner itself could not settle
//
// The specialised translations read this and nothing else: the building capability's storey planner (ConstructionPlan)
// and the mechanism translator (MechanismPlan). Nothing here is a coordinate, an actor or a category; no provider ever
// writes a default back into it.
//
// The knowledge module's PhysicalGraph is what a model said, validated. This plan is what NEXA will build from, in
// planning's own words, so that a construction provider in the creation module never sees a model's vocabulary, an
// assessment or a knowledge type. The application's planner converts one into the other and is the only code that
// sees both.
#pragma once

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <optional>
#include <regex>
#include <string>
#include <vector>

#include "nexa/foundation/serialization.hpp"
#include "nexa/planning/vocabulary.hpp"

namespace nexa::planning {

using nexa::foundation::Json;

/** What kind of thing a part is in the construction of the whole. Generic construction concepts, never a category. */
enum class SemanticRole { StructuralElement, Space, Level, Surface, Opening, Circulation, Equipment, Mechanism, AnatomicalStructure, Unknown };

inline const char* name(SemanticRole r) {
  switch (r) {
    case SemanticRole::StructuralElement: return "structural_element"; case SemanticRole::Space: return "space"; case SemanticRole::Level: return "level";
    case SemanticRole::Surface: return "surface"; case SemanticRole::Opening: return "opening"; case SemanticRole::Circulation: return "circulation";
    case SemanticRole::Equipment: return "equipment"; case SemanticRole::Mechanism: return "mechanism"; case SemanticRole::AnatomicalStructure: return "anatomical_structure";
    default: return "unknown";
  }
}
inline SemanticRole roleFromName(const std::string& s) {
  for (int i = 0; i <= static_cast<int>(SemanticRole::Unknown); ++i) if (s == name(static_cast<SemanticRole>(i))) return static_cast<SemanticRole>(i);
  return SemanticRole::Unknown;
}

/** One stated or estimated size of a part, already in SI (metres, kilograms, degrees). */
struct SemanticSize {
  std::string measure;      // length | width | height | diameter | radius | thickness | bore | stroke | pitch | mass | angle
  double si = 0.0;
  std::string provenance;   // user_stated | retrieved_reference | provider_default | derived | model_inferred | estimated | unknown
};

struct SemanticSystem { std::string id, name, purpose; };

/** Where a person put some of a part's copies: how many, on which storey (part id), on which side (their word). */
struct SemanticPlacement { int count = 1; std::string level, side; };

struct SemanticPart {
  std::string id, name, system, parent, material;
  std::string shape = "unknown";           // box | cylinder | sphere | cone | torus | disc | tube | plate | rod | profile | unknown
  int count = 1;
  bool count_stated = false;               // someone said how many; otherwise a capability's convention chooses
  SemanticRole role = SemanticRole::Unknown;
  std::string material_behaviour = "unknown";   // rigid | flexible | soft_tissue | fluid | granular | unknown (N2)
  std::string provenance = "model_inferred", source, claim_id;   // claim_id (N4): the retrieved claim the part came from, when it did
  std::vector<SemanticSize> sizes;
  std::vector<SemanticPlacement> placed;   // N8 step 5: copies a person placed on a storey and a side; the rest follow the convention
  std::vector<SemanticPlacement> taken;    // 2026-10-19: copies a person took away, by storey and side (the inverse of placed)
};

struct SemanticRelation {
  std::string from, to;
  std::string type;                        // attached_to | contains | supports | rotates_about | slides_in | drives | seals_against |
                                           // conducts_to | adjacent_to | above | below | intersects | aligned_with | opens_through | connects | supplies
  std::string axis = "none";               // x | y | z | none
  std::string provenance = "model_inferred", source, note, claim_id;
};

/** A motion the thing goes through, as a requirement on behaviour providers, never as an implemented behaviour. */
struct MotionRequirement {
  std::string part, driven_by, note;
  std::string kind = "rotate";             // rotate | translate | open_close | state_change | flow
  std::string axis = "none";
  std::optional<double> amount, period_s, phase_fraction;
  std::string provenance = "model_inferred";
};

struct CycleStageRequirement { std::string name, describes; double at_fraction = 0.0; };
struct CycleRequirement { std::string name; double duration_s = 0.0; std::vector<CycleStageRequirement> stages; };

/**
 * A typed, versioned capability id: "<domain>.<kind>[.<name>]/v<N>", e.g. "construction.storey-stack/v1",
 * "assembly.host-opening/v1", "behaviour.motion.rotate/v1". Never a free word, never authored by a model.
 */
inline bool isTypedCapabilityId(const std::string& id) {
  static const std::regex pattern("^[a-z]+(\\.[a-z][a-z0-9-]*)+/v[0-9]+$");
  return std::regex_match(id, pattern);
}

/** A system, or a part that holds other parts. */
struct SemanticAssembly { std::string id, name, purpose; std::vector<std::string> members; };

/** Where two parts meet and how. `relation` is the relation type it was read from. */
struct Interface { std::string id, part_a, part_b, kind, relation, axis = "none", provenance; };   // kind: opening | connection | joint | support | contact | flow | containment

struct GraphEdge { std::string from, to, type, axis = "none", provenance; };

struct SemanticGraph {
  std::vector<GraphEdge> edges;
  bool has(const std::string& from, const std::string& type, const std::string& to) const { for (const auto& e : edges) if (e.from == from && e.type == type && e.to == to) return true; return false; }
  /** Nodes that are a `from` and never a `to`: what everything else hangs from, is carried by, is contained in. */
  std::vector<std::string> roots() const {
    std::vector<std::string> out;
    for (const auto& e : edges) {
      bool isTo = false; for (const auto& f : edges) if (f.to == e.from) isTo = true;
      if (!isTo && std::find(out.begin(), out.end(), e.from) == out.end()) out.push_back(e.from);
    }
    return out;
  }
  /** No node reaches itself along the edges. */
  bool acyclic() const {
    std::vector<std::string> nodes; for (const auto& e : edges) { if (std::find(nodes.begin(), nodes.end(), e.from) == nodes.end()) nodes.push_back(e.from); if (std::find(nodes.begin(), nodes.end(), e.to) == nodes.end()) nodes.push_back(e.to); }
    for (const auto& start : nodes) {
      std::vector<std::string> stack{start}, seen;
      while (!stack.empty()) {
        const std::string n = stack.back(); stack.pop_back();
        for (const auto& e : edges) if (e.from == n) { if (e.to == start) return false; if (std::find(seen.begin(), seen.end(), e.to) == seen.end()) { seen.push_back(e.to); stack.push_back(e.to); } }
      }
    }
    return true;
  }
};

/** A relation between two parts that constrains where they are, without saying where. */
struct SpatialConstraint { std::string kind, a, b, axis = "none", provenance; };   // kind: above | below | adjacent | aligned | intersects | opens_through | inside

/** Something that can change over time. */
struct StateVariable { std::string part, name, kind, unit; double initial = 0.0; };   // kind: angle | displacement | open_fraction | phase | named_state

/** One thing a construction or behaviour provider must be able to do, and the plan element that made it necessary. */
struct CapabilityRequirement {
  std::string id;          // typed and versioned
  std::string because;     // "parts with the role level: ground_floor, first_floor"
  bool hard = true;        // a hard requirement unmet means the construction is not what was asked for
};

/**
 * What the REQUEST itself constrains, carried into planning so a capability can be required by something the person
 * asked for and not only by something the answer happens to contain. Filled by the application from the request
 * anchor; planning reads it and never parses a sentence itself.
 *
 * A total and a named identity are separate facts. "three-storey" states a total; "the second floor" names one level
 * and says nothing about how many there are. `conflict` is non-empty when they cannot both be true, and NOTHING may
 * be generated from a constraint that carries a conflict - it may only be reported.
 */
struct RequestConstraints {
  std::optional<int> level_count;                 // the total to build to, stated or implied by the identities named
  std::vector<std::string> named_level_ordinals;  // "ground floor", "first floor" - in the order the sentence named them
  std::string level_conflict;
  // The person's own words for the thing (the sentence, else the subject they named), never the model's: a provider
  // that assumes what people DO in the thing (rooms to live in, 2026-10-27) reads these and nothing the model said.
  std::string words;
  // Where a level count no number of the sentence states came from, in words (2026-10-30: a word of the brief, as a
  // source defines it); empty when the sentence states it
  std::string level_basis;
  /** The architectural language the brief names ("modern": a style id of the style catalogue, nexa/planning/styles.hpp)
   *  and who gave that reading (2026-11-05, the owner's references); empty when no word of the brief names one, and the
   *  providers then build as they always did. A style decides only what nobody sized or named. */
  std::string style, style_basis;
  /** Occupied spaces of a kind the person's brief asks for, and how many (2026-10-30): the kind, the other names its
   *  meaning gives it, and why NEXA reads it so. A provider that lays spaces out turns each into a demand. */
  struct SpaceAsk { std::string kind; int count = 0; std::vector<std::string> names; std::string basis; };
  std::vector<SpaceAsk> spaces;
  /** Two kinds of space the brief says stand beside each other (2026-10-31, checkpoint G of the owner's ruling, answer 7:
   *  "Show the resulting relationship and verify it in the built layout"): the names of each, whether a shared wall was
   *  asked, and the person's words. A provider that lays spaces out keeps them together. */
  struct KeepTogether { std::vector<std::string> a, b; bool shares_wall = false; std::string said; };
  std::vector<KeepTogether> together;

  bool levelRequirementIsResolved() const { return level_count.has_value() && level_conflict.empty(); }
  Json toJson() const {
    Json j{{"named_level_ordinals", named_level_ordinals}, {"level_conflict", level_conflict}, {"words", words}};
    if (level_count) j["level_count"] = *level_count; else j["level_count"] = nullptr;
    if (!level_basis.empty()) j["level_basis"] = level_basis;
    if (!style.empty()) { j["style"] = style; j["style_basis"] = style_basis; }
    if (!spaces.empty()) { j["spaces"] = Json::array(); for (const auto& s : spaces) j["spaces"].push_back({{"kind", s.kind}, {"count", s.count}, {"names", s.names}, {"basis", s.basis}}); }
    if (!together.empty()) { j["together"] = Json::array(); for (const auto& t : together) j["together"].push_back({{"a", t.a}, {"b", t.b}, {"shares_wall", t.shares_wall}, {"said", t.said}}); }
    return j;
  }
};

/**
 * A choice the selected provider made because the request did not settle it — which structural assembly stands for a
 * storey, which storey a room goes on, what a staircase joins. These are DESIGN decisions, not evidence. They live in
 * the plan and never in the understanding, so a provider's choice can never come back looking like something the
 * person said or the model proposed.
 *
 * Without them an application cannot answer an ordinary sentence at all: every underspecified request would refuse.
 * With them, the person is shown what was assumed, can change it, and a stated preference overrides it as a hard
 * request constraint.
 */
struct DesignDecision {
  std::string id;                        // "structure.realises-level/level_1"
  std::string provider_id, provider_version;
  std::string decision;                  // what was chosen, in ordinary words
  std::string reason;                    // why this one
  int generation_revision = 0;
  bool user_requested = false;           // true only when the request itself asked for this
  std::vector<std::string> alternatives; // other choices that were open, when there were any
  Json toJson() const {
    return Json{{"id", id}, {"provider_id", provider_id}, {"provider_version", provider_version}, {"decision", decision},
                {"reason", reason}, {"generation_revision", generation_revision}, {"user_requested", user_requested},
                {"alternatives", alternatives}};
  }
};

/**
 * A relation the understanding leaves OPEN, with the ids that may answer it, ranked best first. Computed by the
 * knowledge layer, carried here as data so a provider can CHOOSE among candidates without ever computing them: the
 * layering forbids `creation` from including `knowledge`, and that is deliberate - the provider must not become the
 * semantic reasoner. kind: "hosting" | "load_path" | "realisation".
 */
struct OpenRelation {
  std::string kind, subject;
  std::vector<std::string> candidates;   // best first
  std::string required_destination;      // load_path only
  std::string why;
  Json toJson() const { return Json{{"kind", kind}, {"subject", subject}, {"candidates", candidates}, {"required_destination", required_destination}, {"why", why}}; }
};

/**
 * What the selected provider CHOSE because the request did not settle it, as a whole: the decisions and the edges
 * they imply. Returned by value from propose(); consumed by feasibility() and build(). It never enters the
 * understanding and never enters the universal plan - U5 and C4 hold because nothing here is written back.
 */
struct ProvisionalDesign {
  std::vector<DesignDecision> decisions;
  std::vector<SemanticRelation> relations;   // provenance "provider_assumption" on every one
  int revision = 0;
  bool empty() const { return decisions.empty() && relations.empty(); }
  Json toJson() const {
    Json d = Json::array(); for (const auto& x : decisions) d.push_back(x.toJson());
    Json r = Json::array(); for (const auto& x : relations) r.push_back({{"from", x.from}, {"type", x.type}, {"to", x.to}, {"provenance", x.provenance}, {"source", x.source}, {"note", x.note}});
    return Json{{"decisions", d}, {"relations", r}, {"revision", revision}};
  }
};

/**
 * The DESIGN verdict, kept apart from the EVIDENCE verdict (CompletenessGate). Evidence asks what the understanding
 * establishes and may never consume a provider's choice. Feasibility asks whether the provider's design, choices
 * included, satisfies the same requirements - and names the decisions it leans on, so nobody can mistake a feasible
 * design for an established fact.
 */
struct DesignFeasibility {
  bool holds_under_decisions = false;                 // NOT evidence-backed constructability: the design holds IF its choices are taken as true
  std::vector<std::string> satisfied_by_evidence;     // met by the understanding alone - the evidence gate would say the same
  std::vector<std::string> satisfied_under_decisions; // met only once the provider's choices are taken as true
  std::vector<std::string> unresolved;                // met by neither
  std::vector<std::string> depends_on_decisions;      // choices among parts that exist (which part plays a role, what a part joins)
  std::vector<std::string> depends_on_assumptions;    // parts that exist only because the provider supplied them
  Json toJson() const {
    return Json{{"holds_under_decisions", holds_under_decisions}, {"satisfied_by_evidence", satisfied_by_evidence},
                {"satisfied_under_decisions", satisfied_under_decisions}, {"unresolved", unresolved},
                {"depends_on_decisions", depends_on_decisions}, {"depends_on_assumptions", depends_on_assumptions}};
  }
};

struct PhysicalSystemPlan {
  std::string schema = "nexa.physical-system-plan.v1";   // v1: checkpoint N5
  std::string subject, subject_type, purpose;
  std::string precision = "unknown";                     // coarse | fitted | machined | unknown: what the whole thing needs (N2)
  std::vector<SemanticSystem> systems;
  std::vector<SemanticPart> parts;
  std::vector<SemanticRelation> relations;
  std::vector<MotionRequirement> behaviours;
  std::optional<CycleRequirement> cycle;
  // ---- v1 (N5): derived structure - filled by deriveStructure() from the parts, relations, motions and states
  std::vector<SemanticAssembly> assemblies;
  std::vector<Interface> interfaces;
  SemanticGraph containment, support, flow, kinematic;
  std::vector<SpatialConstraint> spatial_constraints;
  std::vector<StateVariable> state_variables;
  std::vector<std::string> named_states;                          // states the understanding named for the thing as a whole
  RequestConstraints request;                                   // what the person asked for, typed; never parsed here
  std::vector<OpenRelation> open_relations;                     // what the understanding leaves open, with ranked candidates
  std::vector<DesignDecision> design_decisions;                 // what the provider chose because the request did not say
  std::vector<CapabilityRequirement> capability_requirements;   // construction.* and assembly.* : for construction providers
  std::vector<CapabilityRequirement> behaviour_requirements;    // behaviour.* : for behaviour providers
  std::vector<std::string> uncertainty;                          // carried from the understanding, for the person
  std::vector<std::string> unresolved;                           // what the planner could not decide
  std::vector<std::string> assessment_lines;                     // the understanding's assessment, as text that travels with the plan
  std::vector<std::string> ignored_operations;                   // build operations a model offered; recorded, never a requirement (N2)
  bool degraded = false;
  // Whole parts the person took away, with the relations they had (2026-10-19). Never built; read only to judge the
  // gate again with them put back, and by a provider that would otherwise invent one in their place (an assumed roof).
  std::vector<SemanticPart> taken_parts;
  std::vector<SemanticRelation> taken_relations;

  const SemanticPart* part(const std::string& id) const { for (const auto& p : parts) if (p.id == id) return &p; return nullptr; }
  const SemanticSystem* system(const std::string& id) const { for (const auto& s : systems) if (s.id == id) return &s; return nullptr; }
  std::string nameOf(const std::string& id) const { const auto* p = part(id); return p ? p->name : id; }

  /** The first positive size of one of the given measures, in SI; 0 when the part carries none. */
  double sizeOf(const std::string& partId, std::initializer_list<const char*> measures) const {
    const auto* p = part(partId); if (!p) return 0.0;
    for (const char* m : measures) for (const auto& s : p->sizes) if (s.measure == m && std::isfinite(s.si) && s.si > 0.0) return s.si;
    return 0.0;
  }
  /** The largest positive size of one measure across the part's sizes; 0 when none. */
  double largestOf(const std::string& partId, const char* measure) const {
    const auto* p = part(partId); if (!p) return 0.0;
    double best = 0.0; for (const auto& s : p->sizes) if (s.measure == measure && std::isfinite(s.si) && s.si > best) best = s.si;
    return best;
  }
  /** The thing's own scale: its largest stated length-like size, else the fallback. */
  double scale(double fallback) const {
    double s = 0.0;
    for (const auto& p : parts) for (const auto& d : p.sizes) if (d.measure != "mass" && d.measure != "angle" && std::isfinite(d.si) && d.si > 0.0) s = std::max(s, d.si);
    return s > 0.0 ? s : fallback;
  }
  bool related(const std::string& from, const char* type, const std::string& to) const {
    for (const auto& r : relations) if (r.from == from && r.to == to && r.type == type) return true;
    return false;
  }
  std::vector<std::string> targetsOf(const std::string& from, const char* type) const {
    std::vector<std::string> out; for (const auto& r : relations) if (r.from == from && r.type == type) out.push_back(r.to); return out;
  }
  std::vector<std::string> sourcesOf(const std::string& to, const char* type) const {
    std::vector<std::string> out; for (const auto& r : relations) if (r.to == to && r.type == type) out.push_back(r.from); return out;
  }
  bool hasRole(SemanticRole role) const { return std::any_of(parts.begin(), parts.end(), [&](const SemanticPart& p) { return p.role == role; }); }
  std::vector<std::string> idsWithRole(SemanticRole role) const { std::vector<std::string> out; for (const auto& p : parts) if (p.role == role) out.push_back(p.id); return out; }
  bool requiresCapability(const std::string& id) const {
    return std::any_of(capability_requirements.begin(), capability_requirements.end(), [&](const CapabilityRequirement& r) { return r.id == id; })
        || std::any_of(behaviour_requirements.begin(), behaviour_requirements.end(), [&](const CapabilityRequirement& r) { return r.id == id; });
  }

  /**
   * The derived structure, deterministic from what the plan already holds. Safe to call more than once. Systems and
   * parts with children become assemblies; relations become graph edges, interfaces and spatial constraints; motions
   * and named states become state variables. Nothing here invents a part or a relation.
   */
  void deriveStructure() {
    assemblies.clear(); interfaces.clear(); containment.edges.clear(); support.edges.clear(); flow.edges.clear(); kinematic.edges.clear(); spatial_constraints.clear(); state_variables.clear();
    for (const auto& s : systems) { SemanticAssembly a; a.id = "system:" + s.id; a.name = s.name; a.purpose = s.purpose; for (const auto& p : parts) if (p.system == s.id) a.members.push_back(p.id); assemblies.push_back(a); }
    for (const auto& p : parts) {
      std::vector<std::string> kids; for (const auto& q : parts) if (q.parent == p.id) kids.push_back(q.id);
      if (!kids.empty()) { SemanticAssembly a; a.id = p.id; a.name = p.name; a.members = kids; assemblies.push_back(a); }
      if (!p.parent.empty() && part(p.parent)) containment.edges.push_back({p.parent, p.id, "contains", "none", "hierarchy"});
    }
    for (const auto& r : relations) {
      Interface i; i.id = r.from + ":" + r.type + ":" + r.to; i.part_a = r.from; i.part_b = r.to; i.relation = r.type; i.axis = r.axis; i.provenance = r.provenance;
      if (r.type == "opens_through") { i.kind = "opening"; spatial_constraints.push_back({"opens_through", r.from, r.to, r.axis, r.provenance}); }
      else if (r.type == "connects") i.kind = "connection";
      else if (r.type == "rotates_about" || r.type == "slides_in" || r.type == "drives") { i.kind = "joint"; kinematic.edges.push_back({r.from, r.to, r.type, r.axis, r.provenance}); }
      else if (r.type == "supports") { i.kind = "support"; support.edges.push_back({r.from, r.to, r.type, r.axis, r.provenance}); }
      else if (r.type == "conducts_to" || r.type == "supplies") { i.kind = "flow"; flow.edges.push_back({r.from, r.to, r.type, r.axis, r.provenance}); }
      else if (r.type == "contains") { i.kind = "containment"; if (!containment.has(r.from, "contains", r.to)) containment.edges.push_back({r.from, r.to, "contains", "none", r.provenance}); spatial_constraints.push_back({"inside", r.to, r.from, "none", r.provenance}); }
      else if (r.type == "attached_to" || r.type == "seals_against") i.kind = "contact";
      else if (r.type == "adjacent_to") { i.kind = "contact"; spatial_constraints.push_back({"adjacent", r.from, r.to, r.axis, r.provenance}); }
      else if (r.type == "above" || r.type == "below" || r.type == "aligned_with" || r.type == "intersects") { i.kind = "contact"; spatial_constraints.push_back({r.type == "aligned_with" ? "aligned" : r.type, r.from, r.to, r.axis, r.provenance}); }
      else i.kind = "contact";
      interfaces.push_back(i);
    }
    for (const auto& b : behaviours) {
      StateVariable s; s.part = b.part;
      if (b.kind == "rotate") { s.kind = "angle"; s.name = "spin_deg"; s.unit = "deg"; }
      else if (b.kind == "translate") { s.kind = "displacement"; s.name = "stroke_" + (b.axis == "none" ? std::string("z") : b.axis) + "_m"; s.unit = "m"; }
      else if (b.kind == "open_close") { s.kind = "open_fraction"; s.name = "open_deg"; s.unit = "deg"; }
      else if (b.kind == "state_change") { s.kind = "phase"; s.name = "phase"; s.unit = ""; }
      else continue;   // flow has no state variable of its own yet
      state_variables.push_back(s);
    }
    for (const auto& n : named_states) { StateVariable s; s.part = ""; s.kind = "named_state"; s.name = n; s.unit = ""; state_variables.push_back(s); }
  }

  Json toJson() const {
    Json j{{"schema", schema}, {"subject", subject}, {"subject_type", subject_type}, {"purpose", purpose}, {"degraded", degraded}, {"precision", precision},
           {"uncertainty", uncertainty}, {"unresolved", unresolved}, {"assessment", assessment_lines}, {"ignored_operations", ignored_operations},
           {"systems", Json::array()}, {"parts", Json::array()}, {"relations", Json::array()}, {"behaviours", Json::array()},
           {"capability_requirements", Json::array()}, {"behaviour_requirements", Json::array()}};
    for (const auto& s : systems) j["systems"].push_back({{"id", s.id}, {"name", s.name}, {"purpose", s.purpose}});
    for (const auto& p : parts) {
      Json sizes = Json::array(); for (const auto& s : p.sizes) sizes.push_back({{"measure", s.measure}, {"si", s.si}, {"provenance", s.provenance}});
      Json x{{"id", p.id}, {"name", p.name}, {"system", p.system}, {"parent", p.parent}, {"material", p.material}, {"shape", p.shape},
             {"count", p.count}, {"role", name(p.role)}, {"material_behaviour", p.material_behaviour}, {"provenance", p.provenance}, {"source", p.source}, {"sizes", sizes}};
      if (!p.placed.empty()) { x["placed"] = Json::array(); for (const auto& pl : p.placed) x["placed"].push_back({{"count", pl.count}, {"level", pl.level}, {"side", pl.side}}); }
      if (!p.taken.empty()) { x["taken"] = Json::array(); for (const auto& pl : p.taken) x["taken"].push_back({{"count", pl.count}, {"level", pl.level}, {"side", pl.side}}); }
      j["parts"].push_back(x);
    }
    if (!taken_parts.empty()) { j["taken_away"] = Json::array(); for (const auto& p : taken_parts) j["taken_away"].push_back({{"id", p.id}, {"name", p.name}, {"role", name(p.role)}}); }
    for (const auto& r : relations) j["relations"].push_back({{"from", r.from}, {"type", r.type}, {"to", r.to}, {"axis", r.axis}, {"provenance", r.provenance}, {"source", r.source}, {"note", r.note}});
    for (const auto& b : behaviours) {
      Json m{{"part", b.part}, {"kind", b.kind}, {"axis", b.axis}, {"driven_by", b.driven_by}, {"provenance", b.provenance}, {"note", b.note}};
      if (b.amount) m["amount"] = *b.amount; if (b.period_s) m["period_s"] = *b.period_s; if (b.phase_fraction) m["phase_fraction"] = *b.phase_fraction;
      j["behaviours"].push_back(m);
    }
    if (cycle) { Json c{{"name", cycle->name}, {"duration_s", cycle->duration_s}, {"stages", Json::array()}}; for (const auto& s : cycle->stages) c["stages"].push_back({{"name", s.name}, {"describes", s.describes}, {"at_fraction", s.at_fraction}}); j["cycle"] = c; }
    for (const auto& r : capability_requirements) j["capability_requirements"].push_back({{"id", r.id}, {"because", r.because}, {"hard", r.hard}});
    for (const auto& r : behaviour_requirements) j["behaviour_requirements"].push_back({{"id", r.id}, {"because", r.because}, {"hard", r.hard}});
    // v1 structure
    j["assemblies"] = Json::array(); for (const auto& a : assemblies) j["assemblies"].push_back({{"id", a.id}, {"name", a.name}, {"purpose", a.purpose}, {"members", a.members}});
    j["interfaces"] = Json::array(); for (const auto& i : interfaces) j["interfaces"].push_back({{"id", i.id}, {"part_a", i.part_a}, {"part_b", i.part_b}, {"kind", i.kind}, {"relation", i.relation}, {"axis", i.axis}, {"provenance", i.provenance}});
    auto graph = [](const SemanticGraph& g) { Json e = Json::array(); for (const auto& x : g.edges) e.push_back({{"from", x.from}, {"to", x.to}, {"type", x.type}, {"axis", x.axis}, {"provenance", x.provenance}}); return Json{{"edges", e}, {"roots", g.roots()}, {"acyclic", g.acyclic()}}; };
    j["containment"] = graph(containment); j["support"] = graph(support); j["flow"] = graph(flow); j["kinematic"] = graph(kinematic);
    j["spatial_constraints"] = Json::array(); for (const auto& c : spatial_constraints) j["spatial_constraints"].push_back({{"kind", c.kind}, {"a", c.a}, {"b", c.b}, {"axis", c.axis}, {"provenance", c.provenance}});
    j["state_variables"] = Json::array(); for (const auto& s : state_variables) j["state_variables"].push_back({{"part", s.part}, {"name", s.name}, {"kind", s.kind}, {"unit", s.unit}, {"initial", s.initial}});
    j["named_states"] = named_states;
    return j;
  }

  /** The plan's own consistency: ids unique, parents and relation ends exist, every requirement id typed and versioned. */
  std::vector<std::string> validate() const {
    std::vector<std::string> errors;
    for (std::size_t i = 0; i < parts.size(); ++i) {
      if (parts[i].id.empty()) errors.push_back("PART_WITHOUT_ID");
      for (std::size_t k = i + 1; k < parts.size(); ++k) if (parts[i].id == parts[k].id) errors.push_back("DUPLICATE_PART_ID " + parts[i].id);
      if (!parts[i].parent.empty() && !part(parts[i].parent)) errors.push_back("PARENT_UNKNOWN " + parts[i].id + " -> " + parts[i].parent);
    }
    for (const auto& r : relations) if (!part(r.from) || !part(r.to)) errors.push_back("RELATION_END_UNKNOWN " + r.from + " " + r.type + " " + r.to);
    for (const auto& b : behaviours) if (!part(b.part)) errors.push_back("BEHAVIOUR_PART_UNKNOWN " + b.part);
    for (const auto& r : capability_requirements) if (!isTypedCapabilityId(r.id)) errors.push_back("UNTYPED_CAPABILITY_ID " + r.id);
    for (const auto& r : behaviour_requirements) if (!isTypedCapabilityId(r.id)) errors.push_back("UNTYPED_CAPABILITY_ID " + r.id);
    // v1 (N5): the graphs hold together, and an invalid one is refused before anything is synthesised
    auto ends = [&](const SemanticGraph& g, const char* which) { for (const auto& e : g.edges) if (!part(e.from) || !part(e.to)) errors.push_back(std::string("GRAPH_END_UNKNOWN ") + which + " " + e.from + " -> " + e.to); };
    ends(containment, "containment"); ends(support, "support"); ends(flow, "flow"); ends(kinematic, "kinematic");
    if (!containment.acyclic()) errors.push_back("CONTAINMENT_CYCLE a part contains itself through others");
    for (const auto& p : parts) { int containers = 0; for (const auto& e : containment.edges) if (e.to == p.id) ++containers; if (containers > 1) errors.push_back("CONTAINMENT_TWO_PARENTS " + p.id + " is held by " + std::to_string(containers) + " parts"); }
    if (!support.acyclic()) errors.push_back("SUPPORT_CYCLE a part carries itself through others");
    for (const auto& e : kinematic.edges) if (e.from == e.to) errors.push_back("KINEMATIC_SELF_JOINT " + e.from + " " + e.type + " itself");
    for (const auto& i : interfaces) if (!part(i.part_a) || !part(i.part_b)) errors.push_back("INTERFACE_END_UNKNOWN " + i.id);
    return errors;
  }
};

}  // namespace nexa::planning
