// nexa::application — the world planning service: from a validated understanding to a creation plan, through the
// capability registry, without the application ever constructing a provider.
//
// Checkpoint N1. Three things live here and nothing else:
//
//   IPhysicalPlanner       a validated physical graph -> a PhysicalSystemPlan (planning's own words, plus the typed,
//                          versioned capability requirements derived deterministically from roles and relations)
//   SemanticPlanner        the one implementation: applies NEXA's derivations, converts, derives requirements
//   WorldPlanningService   asks the registry which construction and behaviour providers cover the requirements, has the
//                          chosen ones build, and returns the plan with the selection and its explanation attached
//
// The application includes no concrete provider header. Providers are registered by the composition root (Studio,
// CLI, a test); this service sees them only as the registry's answer. Requirements are never derived from what the
// thing is called: a part with the role 'level' requires a storey stack whether the subject is "home" or "xyz".
#pragma once

#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "nexa/application/derivations.hpp"
#include "nexa/foundation/logger.hpp"
#include "nexa/knowledge/graph.hpp"
#include "nexa/knowledge/relations.hpp"
#include "nexa/knowledge/validator.hpp"
#include "nexa/application/completion.hpp"
#include "nexa/application/request_anchor.hpp"
#include "nexa/application/sourced_sizes.hpp"
#include "nexa/planning/capability.hpp"
#include "nexa/planning/physical_system_plan.hpp"
#include "nexa/planning/plan.hpp"
#include "nexa/planning/vocabulary.hpp"

namespace nexa::application {

using nexa::foundation::Json;

class IPhysicalPlanner {
 public:
  virtual ~IPhysicalPlanner() = default;
  virtual nexa::planning::PhysicalSystemPlan plan(const nexa::knowledge::ValidatedPhysicalGraph& understanding) const = 0;
};

class SemanticPlanner final : public IPhysicalPlanner {
 public:
  nexa::planning::PhysicalSystemPlan plan(const nexa::knowledge::ValidatedPhysicalGraph& understanding) const override {
    using namespace nexa::knowledge;
    using namespace nexa::planning;
    // NEXA's own derivations first (storey by name -> role level;
    // ordinal storeys -> above), on a copy: the saved understanding is not rewritten here, the plan carries the result
    PhysicalGraph g = understanding.graph;
    deriveFromRoles(g);

    PhysicalSystemPlan s;
    // What the sentence itself constrains, typed once here and carried with the plan. Planning never parses a
    // sentence: the anchor does that, and this copies the result so a requirement can be derived from the request.
    {
      const RequestAnchor anchor = anchorFor(g);   // with the number of floors the person said since (2026-10-23)
      s.request.level_count = anchor.level_count;
      s.request.named_level_ordinals = anchor.named_level_ordinals;
      s.request.level_conflict = anchor.level_conflict;
      // the person's own words, for a provider that assumes what people DO in the thing (2026-10-27): the sentence they
      // said, else the subject they named - never what the model called it
      s.request.words = g.source_prompt.empty() ? g.requested_subject : g.source_prompt + " " + g.requested_subject;
      s.request.level_basis = anchor.level_basis;
      // the architectural language a word of the brief names (2026-11-05): a style id, with who gave the reading
      s.request.style = g.brief.style;
      if (!g.brief.style.empty())
        s.request.style_basis = "\"" + g.brief.style_word + "\"" + (g.brief.style_by == "document" ? ", as " + g.brief.style_source + " defines it"
                              : g.brief.style_by == "person" && !g.brief.style_source.empty() ? ", as " + g.brief.style_source + " ruled" : std::string());
      // the occupied spaces the person's brief asks for, by kind and how many, with who gave each meaning (2026-10-30)
      for (const auto& b : g.brief.spaces) {
        const std::string who = b.source.substr(0, b.source.find(", \""));
        RequestConstraints::SpaceAsk ask; ask.kind = b.kind; ask.count = b.count; ask.names = b.names;
        // with why the number is what it is when none was said ("separate toilet": one, named once; checkpoint D)
        ask.basis = "your \"" + b.said + "\"" + (b.count_basis.empty() ? std::string() : " (" + b.count_basis + ")");
        if (!b.word.empty() && b.word != b.kind)
          ask.basis += ", read by what \"" + b.word + "\" means" + (b.meaning_by == "document" ? ", as " + who + " defines it"
                                                                   : b.meaning_by == "model" ? ", as NEXA's model read it (not checked by a person)" : std::string());
        s.request.spaces.push_back(ask);
      }
      // the kinds of space the brief says stand beside each other or share a wall (checkpoint G, 2026-10-31): a layout keeps
      // them together; the relation is the knowledge layer's stored one, never read from words here
      auto namesOf = [&](const std::string& kind) { for (const auto& b : g.brief.spaces) if (b.kind == kind) return b.names; return std::vector<std::string>{kind}; };
      for (const auto& r : g.brief.relations) {
        const auto* spec = nexa::knowledge::specNamed(r.predicate);
        if (r.denied || r.from.empty() || !spec || (spec->type != nexa::knowledge::RelationType::AdjacentTo && spec->type != nexa::knowledge::RelationType::AttachedTo)) continue;
        RequestConstraints::KeepTogether t; t.a = namesOf(r.from); t.b = namesOf(r.to); t.shares_wall = r.shares_wall; t.said = r.said;
        s.request.together.push_back(t);
      }
    }
    s.subject = g.subject.empty() ? g.requested_subject : g.subject;
    s.subject_type = "understood." + vocabulary::slugify(s.subject.empty() ? "thing" : s.subject);
    s.purpose = g.purpose;
    for (const auto& sys : g.systems) s.systems.push_back({sys.id, sys.name, sys.purpose});
    auto semanticPart = [&](const PhysicalPart& p) {
      SemanticPart sp; sp.id = p.id; sp.name = p.name; sp.system = p.system; sp.parent = g.part(p.parent) ? p.parent : ""; sp.material = p.material;
      sp.shape = name(p.shape); sp.count = p.count; sp.count_stated = p.count_stated; sp.role = roleFromName(name(p.role)); sp.material_behaviour = name(p.material_behaviour); sp.provenance = name(p.provenance); sp.source = p.source; sp.claim_id = p.claim_id;
      for (const auto& pl : p.placed) sp.placed.push_back({pl.count, pl.level, pl.side});   // N8 step 5: where the person put copies
      for (const auto& pl : p.taken) sp.taken.push_back({pl.count, pl.level, pl.side});     // 2026-10-19: copies the person took away
      return sp;
    };
    auto semanticRelation = [](const PhysicalRelation& r) {
      SemanticRelation sr; sr.from = r.from; sr.to = r.to; sr.type = name(r.type); sr.axis = name(r.axis); sr.provenance = name(r.provenance); sr.source = r.source; sr.note = r.note; sr.claim_id = r.claim_id;
      return sr;
    };
    for (const auto& p : g.parts) {
      SemanticPart sp = semanticPart(p);
      for (const auto& d : g.dimensions) if (d.part == p.id) sp.sizes.push_back({name(d.measure), d.si(), name(d.provenance)});
      s.parts.push_back(sp);
    }
    for (const auto& r : g.relationships) {
      if (!g.part(r.from) || !g.part(r.to)) continue;
      s.relations.push_back(semanticRelation(r));
    }
    // what the person took away, with the relations it had - never built; the gate is judged again with it (2026-10-19)
    for (const auto& t : g.taken_away) {
      s.taken_parts.push_back(semanticPart(t.part));
      for (const auto& r : t.relations) s.taken_relations.push_back(semanticRelation(r));
    }
    // What the understanding leaves open, with candidates ranked by the knowledge layer. Carried as data so the
    // provider can choose without reasoning: it may not include knowledge, and must not become the semantic reasoner.
    for (const auto& q : openRelationQuestions(g)) {
      OpenRelation o;
      o.kind = q.kind == RelationQuestion::Kind::Hosting ? "hosting" : q.kind == RelationQuestion::Kind::LoadPath ? "load_path" : "realisation";
      o.subject = q.subject; o.candidates = q.allowed_ids; o.required_destination = q.required_destination; o.why = q.why;
      s.open_relations.push_back(o);
    }
    for (const auto& b : g.behaviours) {
      if (!g.part(b.part)) continue;
      MotionRequirement m; m.part = b.part; m.driven_by = b.driven_by; m.note = b.note; m.kind = name(b.kind); m.axis = name(b.axis);
      m.amount = b.amount; m.period_s = b.period_s; m.phase_fraction = b.phase_fraction; m.provenance = name(b.provenance);
      s.behaviours.push_back(m);
    }
    if (g.cycle) { CycleRequirement c; c.name = g.cycle->name; c.duration_s = g.cycle->duration_s; for (const auto& st : g.cycle->stages) c.stages.push_back({st.name, st.describes, st.at_fraction}); s.cycle = c; }
    s.uncertainty = g.uncertainties;
    s.named_states = g.states;
    s.precision = name(g.precision);
    s.ignored_operations = g.ignored_operations;
    s.assessment_lines.push_back("assessment: " + understanding.assessment.summary());
    s.degraded = understanding.assessment.degraded;
    s.deriveStructure();
    deriveRequirements(s);
    deriveUnresolved(s);
    return s;
  }

  /** What the planner itself could not settle from the structure - questions, not assumptions. */
  static void deriveUnresolved(nexa::planning::PhysicalSystemPlan& s) {
    using namespace nexa::planning;
    const auto levels = s.idsWithRole(SemanticRole::Level);
    if (levels.size() >= 2) {
      for (const auto& l : levels) {
        bool lowest = std::none_of(s.spatial_constraints.begin(), s.spatial_constraints.end(), [&](const SpatialConstraint& c) { return c.kind == "above" && c.a == l; });
        bool carried = std::any_of(s.support.edges.begin(), s.support.edges.end(), [&](const GraphEdge& e) { return e.to == l; });
        if (!lowest && !carried) s.unresolved.push_back("nothing is said to carry '" + s.nameOf(l) + "': the load path from it to the ground is unknown");
      }
    }
    for (const auto& p : s.parts) if (p.role == SemanticRole::Opening && std::none_of(s.interfaces.begin(), s.interfaces.end(), [&](const Interface& i) { return i.kind == "opening" && i.part_a == p.id; }))
      s.unresolved.push_back("what '" + p.name + "' opens through is not said");
    for (const auto& b : s.behaviours) if (!b.driven_by.empty() && !s.part(b.driven_by)) s.unresolved.push_back("'" + s.nameOf(b.part) + "' is said to be driven by '" + b.driven_by + "', which is not a part");
  }

  /**
   * Typed, versioned capability requirements from roles and relations only. Every requirement says which plan element
   * made it necessary, so an unsupported one points back to the graph.
   */
  static void deriveRequirements(nexa::planning::PhysicalSystemPlan& s) {
    using namespace nexa::planning;
    auto joined = [](const std::vector<std::string>& v) { std::string o; for (const auto& x : v) { if (!o.empty()) o += ", "; o += x; } return o; };
    auto need = [&](const char* id, const std::string& because, bool hard = true) { s.capability_requirements.push_back({id, because, hard}); };
    auto needB = [&](const char* id, const std::string& because) { s.behaviour_requirements.push_back({id, because, true}); };

    need("concept.part-entity/v1", s.parts.empty() ? "the thing itself" : std::to_string(s.parts.size()) + " understood parts must each become an entity");
    bool nested = false; for (const auto& p : s.parts) if (!p.parent.empty() || !p.system.empty()) nested = true;
    if (nested) need("assembly.hierarchy/v1", "parts are mounted in or on other parts or grouped in systems");

    // Stacking is required by whichever of these is true: the answer contains levels, or the REQUEST asked for them.
    //
    // The second is what breaks an architectural cycle. A provider that builds storeys declares it needs
    // construction.storey-stack/v1; the registry will not consider a provider whose needs the plan does not require;
    // and until now the plan required stacking only when a level part already existed. So an answer with no level
    // could never reach the one provider able to give it levels, and completion - which runs only for the SELECTED
    // provider - never ran. Requiring it from the request makes that provider eligible without inventing a part:
    // nothing is created here, and a request whose level count contradicts itself is reported, never acted on.
    const auto levels = s.idsWithRole(SemanticRole::Level);
    if (!levels.empty()) need("construction.storey-stack/v1", "parts with the role level: " + joined(levels));
    else if (s.request.levelRequirementIsResolved() && *s.request.level_count > 0)
      need("construction.storey-stack/v1", "the request asks for " + std::to_string(*s.request.level_count)
                                           + " stacked levels and the answer represents none");
    // Rooms stand on a floor (2026-10-29, the owner's brief "a house for a family of 4 on a 60 by 30 feet plot beside the
    // road, budget 30 lakh"): the answer named a bedroom, a kitchen and a living room and no floor, the request said
    // nothing of floors, so the one provider that lays rooms out was never considered and every room was refused. A
    // storey is what contains spaces (the Building Topology Ontology: a storey "is intended to contain one or more
    // spaces"), so rooms need at least one floor and require the storey stack. How many floors - one - is that
    // provider's assumption, not the ontology's, said with its reason (demands()). Only for a place the PERSON's words
    // say people live in, as the rooms assumed for a home are; never when the floors asked for contradict each other,
    // which is reported and never built to.
    else if (!s.request.level_count && s.request.level_conflict.empty() && vocabulary::placeToLiveIn(s.request.words)
             && !s.idsWithRole(SemanticRole::Space).empty())
      need("construction.storey-stack/v1", "rooms stand on a floor, and the answer names rooms but no floor: " + joined(s.idsWithRole(SemanticRole::Space)));
    const auto openings = s.idsWithRole(SemanticRole::Opening);
    std::vector<std::string> opensThrough; for (const auto& r : s.relations) if (r.type == "opens_through") opensThrough.push_back(r.from + " opens_through " + r.to);
    if (!openings.empty() || !opensThrough.empty()) need("assembly.host-opening/v1", openings.empty() ? joined(opensThrough) : "parts with the role opening: " + joined(openings));
    const auto circulation = s.idsWithRole(SemanticRole::Circulation);
    const auto spaces = s.idsWithRole(SemanticRole::Space);
    if (!spaces.empty()) need("spatial.space-layout/v1", "occupied spaces need their own boundaries, placement and access: " + joined(spaces));
    if (!circulation.empty() && levels.size() >= 2) need("construction.stair-connection/v1", "parts with the role circulation between storeys: " + joined(circulation));
    if (!levels.empty()) {
      // walls: a structural element something opens through, or that carries a storey
      std::vector<std::string> walls;
      for (const auto& p : s.parts) {
        if (p.role != SemanticRole::StructuralElement && p.role != SemanticRole::Unknown) continue;
        bool wall = !s.sourcesOf(p.id, "opens_through").empty();
        for (const auto& t : s.targetsOf(p.id, "supports")) if (std::find(levels.begin(), levels.end(), t) != levels.end()) wall = true;
        if (wall) walls.push_back(p.id);
      }
      need("construction.wall-run/v1", walls.empty() ? "a storeyed thing is enclosed; no part was named as its walls, so they belong to the storeys" : "structural elements that host openings or carry a storey: " + joined(walls));
      // foundation: below the lowest storey, or the bottom of a supports chain carrying a storey
      std::vector<std::string> footing;
      for (const auto& p : s.parts) {
        if (p.role == SemanticRole::Level || p.role == SemanticRole::Opening || p.role == SemanticRole::Circulation) continue;
        bool below = false; for (const auto& l : levels) if (s.related(p.id, "below", l) || s.related(l, "above", p.id)) below = true;
        bool carries = false; for (const auto& t : s.targetsOf(p.id, "supports")) if (std::find(levels.begin(), levels.end(), t) != levels.end()) carries = true;
        if (below || (carries && s.sourcesOf(p.id, "supports").empty())) footing.push_back(p.id);
      }
      if (!footing.empty()) need("construction.foundation/v1", "structural elements under the storeys: " + joined(footing));
      // roof: a non-level part above a storey that nothing stands above
      std::vector<std::string> roofs;
      for (const auto& p : s.parts) {
        if (p.role == SemanticRole::Level) continue;
        bool aboveALevel = false; for (const auto& l : levels) if (s.related(p.id, "above", l) || s.related(l, "below", p.id)) aboveALevel = true;
        if (aboveALevel && s.sourcesOf(p.id, "above").empty()) roofs.push_back(p.id);
      }
      if (!roofs.empty()) need("construction.roof/v1", "parts above the top storey: " + joined(roofs));
      const auto surfaces = s.idsWithRole(SemanticRole::Surface);
      if (!surfaces.empty()) need("assembly.attached-layer/v1", "parts with the role surface: " + joined(surfaces), false);
      std::vector<std::string> members;
      for (const auto& p : s.parts) if (p.role == SemanticRole::StructuralElement && vocabulary::hasWord(p.name + " " + p.id, {"joist", "joists", "beam", "beams", "truss", "trusses", "rafter", "rafters", "stud", "studs", "purlin", "purlins"})) members.push_back(p.id);
      if (!members.empty()) need("assembly.structural-member/v1", "structural members under a storey or a roof: " + joined(members), false);
      std::vector<std::string> other;
      for (const auto& p : s.parts) if (p.role == SemanticRole::Equipment || p.role == SemanticRole::Space) other.push_back(p.id);
      if (!other.empty()) need("construction.placed-inside/v1", "parts without a layout of their own (rooms, equipment): " + joined(other), false);
    }
    // a mechanism: joints between MOVING parts. A relation word alone is not a joint - the 3B said "windows slides_in
    // walls" for a house (N2 integration run, 2026-09-13) - so a joint needs a part with the role mechanism or a part
    // that a motion moves at one of its ends.
    auto moves = [&](const std::string& id) {
      const auto* p = s.part(id); if (p && p->role == SemanticRole::Mechanism) return true;
      return std::any_of(s.behaviours.begin(), s.behaviours.end(), [&](const MotionRequirement& m) { return m.part == id && m.kind != "state_change"; });
    };
    std::vector<std::string> joints;
    for (const auto& r : s.relations) if ((r.type == "rotates_about" || r.type == "slides_in" || r.type == "drives") && (moves(r.from) || moves(r.to))) joints.push_back(r.from + " " + r.type + " " + r.to);
    const auto mechanisms = s.idsWithRole(SemanticRole::Mechanism);
    if (!joints.empty() || !mechanisms.empty()) need("assembly.kinematic-joint/v1", joints.empty() ? "parts with the role mechanism: " + joined(mechanisms) : joined(joints));
    if (!s.relations.empty()) need("assembly.relation-adjustment/v1", std::to_string(s.relations.size()) + " relations place parts against one another", false);
    // material behaviour (N2): what the parts are made of demands a physics NEXA may not have
    std::vector<std::string> soft, fluid, flexible, granular;
    for (const auto& p : s.parts) {
      if (p.material_behaviour == "soft_tissue") soft.push_back(p.id); else if (p.material_behaviour == "fluid") fluid.push_back(p.id);
      else if (p.material_behaviour == "flexible") flexible.push_back(p.id); else if (p.material_behaviour == "granular") granular.push_back(p.id);
    }
    if (!soft.empty()) need("physics.deformable-tissue/v1", "parts of soft tissue: " + joined(soft));
    if (!fluid.empty()) need("physics.fluid-volume/v1", "parts that are fluids: " + joined(fluid));
    if (!flexible.empty()) need("physics.flexible-body/v1", "flexible parts: " + joined(flexible), false);
    if (!granular.empty()) need("physics.granular-volume/v1", "granular parts: " + joined(granular), false);
    // precision (N2): what the whole thing needs to work
    if (s.precision == "machined") need("precision.machined/v1", "the thing needs machined precision to work");
    else if (s.precision == "fitted") need("precision.fitted/v1", "the thing needs fitted precision to work", false);

    // behaviour requirements, one per motion kind present, and the cycle
    std::vector<std::string> kinds;
    for (const auto& b : s.behaviours) if (std::find(kinds.begin(), kinds.end(), b.kind) == kinds.end()) kinds.push_back(b.kind);
    for (const auto& k : kinds) {
      std::vector<std::string> parts; for (const auto& b : s.behaviours) if (b.kind == k) parts.push_back(b.part);
      const std::string id = k == "rotate" ? "behaviour.motion.rotate/v1" : k == "translate" ? "behaviour.motion.translate/v1" : k == "open_close" ? "behaviour.motion.open-close/v1"
                           : k == "state_change" ? "behaviour.motion.state-change/v1" : "behaviour.motion.flow/v1";
      needB(id.c_str(), "parts that " + k + ": " + joined(parts));
    }
    if (s.cycle) needB("behaviour.cycle/v1", "the " + std::to_string(s.cycle->stages.size()) + "-stage cycle '" + s.cycle->name + "'");
  }
};

/** Everything the service decided, for the log, the interface and the tests. */
struct PlanOutcome {
  bool ok = false;
  nexa::planning::PhysicalSystemPlan system;
  nexa::planning::ProviderSelection construction, behaviour;
  nexa::planning::CreationPlan plan;
  std::string error_code, detail;
  // capability_coverage settled from the selection (N2): the understanding's assessment with that one dimension
  // filled - PASS when the construction is Supported, FAIL otherwise - and the typed requirements nothing covers
  nexa::knowledge::Assessment assessment;
  std::vector<std::string> unsupported_requirements;
  // the construction gate (N7): whether what was understood is complete for the chosen capability's scope; settles
  // physical_system_completeness (PASS/FAIL) and generation_status (GEOMETRY_BUILT only when the gate passes and a plan was built)
  nexa::planning::CompletenessGate gate;
  // The provider's provisional design and its verdict, kept apart from the gate: the gate is EVIDENCE (what the
  // understanding establishes), feasibility is DESIGN (what the provider chose and whether it works). Admission reads
  // the gate; the person is shown both.
  nexa::planning::ProvisionalDesign design;
  nexa::planning::DesignFeasibility feasibility;
  // N7A.4: what grounded completion filled, and with what provenance; null when nothing needed filling
  Json completion = Json();
  Json toJson() const {
    return Json{{"ok", ok}, {"error_code", error_code}, {"detail", detail}, {"construction", construction.toJson()}, {"behaviour", behaviour.toJson()},
                {"assessment", assessment.toJson()}, {"unsupported_requirements", unsupported_requirements}, {"gate", gate.toJson()},
                {"system", system.toJson()}, {"plan_entities", plan.entities.size()}, {"provider_id", plan.provider_id}};
  }
  /** The selection alone, as the understanding file records it. */
  Json selectionJson() const { return Json{{"construction", construction.toJson()}, {"behaviour", behaviour.toJson()}, {"gate", gate.toJson()},
                                           {"design", design.toJson()}, {"feasibility", feasibility.toJson()}}; }
  /** What the product may say. */
  bool built() const { return ok && gate.passed; }
  /** What a person is told about how this was decided, in order. */
  std::vector<std::string> explanation() const {
    std::vector<std::string> lines;
    lines.push_back("construction: " + std::string(nexa::planning::ProviderSelection::name(construction.kind)) + " - " + construction.reason);
    for (const auto& c : construction.considered) lines.push_back("  considered " + c);
    lines.push_back("behaviour: " + std::string(nexa::planning::ProviderSelection::name(behaviour.kind)) + " - " + behaviour.reason);
    return lines;
  }
};

class WorldPlanningService {
 public:
  WorldPlanningService(std::shared_ptr<const IPhysicalPlanner> planner, std::shared_ptr<const nexa::planning::ICapabilityRegistry> registry)
      : planner_(std::move(planner)), registry_(std::move(registry)) {}

  /**
   * The size rules NEXA holds what it builds against (owner's process of 2026-10-22, plan step S4): a regulation's
   * sizes as NEXA's model read them, from the requirements pack (sizeRules). None: nothing is checked, and the
   * composition root says so in its log. Set once, by the composition root, before planning.
   */
  void useSizeRules(std::vector<nexa::knowledge::NormalizedClaim> rules) { rules_ = std::move(rules); }
  std::size_t sizeRuleCount() const { return rules_.size(); }
  /** How a brief is read into what the design holds (2026-10-30): the composition root's reader (application/
   *  brief_programme.hpp over its vocabulary and the meanings it has). Without one nothing is read, as before. */
  void useBriefReader(std::function<nexa::knowledge::BriefRead(const std::string&)> reader) { brief_reader_ = std::move(reader); }

  /** `revision`: which build of this understanding this is (1 for the first; a preview or a rebuild after a change is the next). Recorded in every entity's origin. */

  /**
   * The gate judged a second time, with what the person took away put back (2026-10-19, owner's run 18:51: "remove the
   * roof"). A requirement that fails now and passes with the taken parts restored was met before and taken away by the
   * person's own word: it is present as that, never missing - so completion does not refill it and admission does not
   * refuse the home for it. A requirement that fails either way stays missing. Nothing here names a requirement.
   */
  static void judgeAgainWithWhatWasTaken(const nexa::planning::IConstructionProvider& provider, const nexa::planning::PhysicalSystemPlan& system,
                                         nexa::planning::CompletenessGate& gate) {
    if (gate.passed || system.taken_parts.empty()) return;
    nexa::planning::PhysicalSystemPlan restored = system;
    for (const auto& p : system.taken_parts) restored.parts.push_back(p);
    auto known = [&](const std::string& id) { return std::any_of(restored.parts.begin(), restored.parts.end(), [&](const nexa::planning::SemanticPart& p) { return p.id == id; }); };
    for (const auto& r : system.taken_relations) if (known(r.from) && known(r.to)) restored.relations.push_back(r);
    const nexa::planning::CompletenessGate before = provider.gate(restored);
    nexa::planning::CompletenessGate judged = gate; judged.missing.clear(); judged.missing_ids.clear();
    for (std::size_t i = 0; i < gate.missing.size(); ++i) {
      const std::string id = i < gate.missing_ids.size() ? gate.missing_ids[i] : std::string();
      const bool metBefore = !id.empty() && std::find(before.missing_ids.begin(), before.missing_ids.end(), id) == before.missing_ids.end();
      if (metBefore) {
        const std::string what = gate.missing[i].substr(0, gate.missing[i].find(" ("));
        judged.present.push_back(what + ": none, the person took it away");
        // what that need is for, in the builder's own words, so the change that took it can say what it leaves (2026-10-23)
        Json waived{{"slot", id}, {"what", what}, {"need", ""}, {"basis", ""}};
        for (const auto& s : provider.slots(restored)) if (s.id == id) { waived["need"] = s.need; waived["basis"] = s.basis; }
        judged.waived.push_back(waived);
        NEXA_LOG_INFO("Construction gate : '" + what + "' is met by the person's word - they took it away");
      } else { judged.missing.push_back(gate.missing[i]); judged.missing_ids.push_back(id); }
    }
    judged.passed = judged.missing.empty();
    gate = judged;
  }

  /**
   * Plan, then fill what the chosen capability said it needs, then plan again (N7A.4). One round, never a loop.
   *
   * The first plan asks the capability what it needs and which needs are unmet. Completion fills them from the
   * strongest evidence there is - the person's words, the answer's own words, a licensed source - and assumes the
   * capability's default only when there is nothing else, marking it as an assumption the gate refuses to count. The
   * second plan is over the completed understanding, so the world that gets built contains what was filled.
   *
   * `candidates` are what a licensed source proposes; pass none and completion still recovers what the model itself
   * said. The understanding is CHANGED: added parts carry their provenance, and the report says what happened.
   */
  PlanOutcome planWithCompletion(nexa::knowledge::ValidatedPhysicalGraph& understanding,
                                 const std::vector<nexa::knowledge::KnowledgeClaim>& candidates,
                                 const std::vector<std::string>& request_words,
                                 CompletionReport& report, int revision = 1) const {
    // what the person's brief asks the design to hold (2026-10-30): read from their first sentence and kept in the
    // understanding, so the plan, admission and the account all read the same facts
    if (brief_reader_ && understanding.graph.brief.empty() && !understanding.graph.source_prompt.empty()) {
      // where it is built, when the person said it after the brief (checkpoint E): kept, the first sentence does not say it
      const nexa::knowledge::BriefPlace said = understanding.graph.brief.place;
      understanding.graph.brief = brief_reader_(understanding.graph.source_prompt);
      if (understanding.graph.brief.place.empty()) understanding.graph.brief.place = said;
    }
    PlanOutcome out = planAndComplete(understanding, candidates, request_words, report, revision);
    // what the answer left open and this thing's builder settles in its own design (which part a floor stands on, what a
    // way between floors joins): NEXA takes it as its own assumption, builds, and says it (never asked first)
    out = adoptOpenDesign(understanding, std::move(out), report, revision);
    out = fitThePlot(understanding, std::move(out), report, revision);
    if (rules_.empty() || !out.ok) return out;
    // What stands, held against the documents NEXA read (2026-10-22, plan S4): a size that breaks a rule for this case,
    // and that nobody stated, is set to the rule's number in the understanding and the thing is planned once more, so
    // what is built is what the rule asks; then everything is checked again against what now stands and said.
    // the checks are amended in place: rules that cannot all hold, or a measure NEXA cannot write, are marked so there
    const nexa::knowledge::ValidatedPhysicalGraph unamended = understanding;
    std::vector<SourcedCheck> checks = checkAgainstSources(understanding.graph, builtSizesOf(out.plan), rules_);
    if (amendForSources(understanding.graph, checks, builtSizesOf(out.plan))) {
      const bool degraded = understanding.assessment.degraded;
      const auto original = understanding.original_diagnostics;
      const auto removed = understanding.removed_information;
      understanding = revalidate(understanding);
      if (degraded) understanding.markDegraded(original, removed);
      PlanOutcome again = plan(understanding, revision);
      if (again.ok) {
        again.completion = out.completion;
        if (!out.completion.is_null()) for (const auto& line : report.lines()) again.plan.assumptions.push_back(line);
        checks = settleAfterSources(checks, checkAgainstSources(understanding.graph, builtSizesOf(again.plan), rules_));
        out = again;
      } else {
        // the plan before them stands, and so does what NEXA understood before them: nothing half-applied is kept
        NEXA_LOG_WARNING("Sizes from the documents : the thing could not be planned with them (" + again.detail + "); the plan before them stands");
        understanding = unamended;
        checks = checkAgainstSources(understanding.graph, builtSizesOf(out.plan), rules_);
      }
    }
    int set = 0, met = 0;
    for (const auto& c : checks) { if (c.state == SourcedCheck::State::Changed) ++set; if (c.state == SourcedCheck::State::Meets) ++met; }
    NEXA_LOG_INFO("Sizes from the documents : " + std::to_string(checks.size()) + " rule(s) for parts of this thing; " + std::to_string(met) + " met, " + std::to_string(set) + " set by them");
    for (const auto& layer : sourcedLayers(checks)) out.plan.assumed.push_back(layer);
    return out;
  }

  /**
   * A link the answer did not state, under the owner's process of 2026-10-22 (never ask first: assume by a reason, build,
   * say it). When the construction gate is not met and the chosen builder's own provisional design settles links the
   * answer left open - the relations it marks as its assumption, such as which part a floor stands on or what a way
   * between floors joins - NEXA takes those links into the understanding as its own (provenance derived, the reason as
   * the source), plans again, and keeps them only when the thing can then be built. Each is said in the account after
   * the build (CreationPlan::assumed). Until then such a choice stayed a provisional note the gate never counted, and the
   * person was asked first ("What carries the ground floor?", the owner's run of 22 Oct 12:46). Generic: the links are
   * the builder's, taken by relation type; no part is named here.
   */
  /**
   * The thing inside the plot the person gave (2026-10-31, checkpoint G of the owner's ruling; answer 16: "verify plot
   * bounds"). Its pieces are measured on the plan - the services NEXA runs out to the street and the sewer left aside, as
   * they leave the house on purpose - long side against long side. When they reach past the plot, every plan size nobody
   * stated that makes the storeys, the foundation and the walls as large as they are is made smaller by as much as the
   * pieces reach past, and the thing is planned once more; what was done is said as NEXA's. A size the person stated is
   * never changed (the account then says it reaches past), and a plan the smaller sizes break keeps the one before.
   */
  PlanOutcome fitThePlot(nexa::knowledge::ValidatedPhysicalGraph& understanding, PlanOutcome out, CompletionReport& report, int revision) const {
    using nexa::knowledge::Measure;
    const std::vector<double>& site = understanding.graph.brief.site_m;
    if (!out.ok || site.size() != 2 || site[0] <= 0.0 || site[1] <= 0.0) return out;
    // a size the person stated that no side of the plot can hold (2026-10-31, the owner's "add a bedroom 50 m wide" on a
    // 12.19 m by 9.14 m plot: first drawn as a block on the roof, then laid out inside the floor as if 50 m had not been
    // said): refused by the plan with the size and the plot named, before anything is measured on the plan - the room
    // layout keeps every room inside its floor whatever was said, so the plan's reach cannot show it; never made smaller
    // (the size is theirs) and never kept and merely said - a stated size wins unless a hard rule is broken (the owner's
    // answer 9), and the plot's edge is one
    const double plotLongSide = std::max(site[0], site[1]), plotShortSide = std::min(site[0], site[1]);
    for (const auto& d : understanding.graph.dimensions) {
      if (d.provenance != nexa::knowledge::Provenance::UserStated || (d.measure != Measure::Length && d.measure != Measure::Width)) continue;
      if (d.si() <= plotLongSide + 0.01) continue;
      const auto* p = understanding.graph.part(d.part);
      char said[240];
      std::snprintf(said, sizeof said, "the %s you asked for is %.2f m %s, and no side of the plot you gave (%.2f m by %.2f m) is that long; say a size that fits, or a bigger plot",
                    p ? p->name.c_str() : d.part.c_str(), d.si(), d.measure == Measure::Length ? "long" : "wide", plotLongSide, plotShortSide);
      out.ok = false; out.error_code = "PLOT_TOO_SMALL"; out.detail = said;
      NEXA_LOG_INFO("Plot : refused - " + out.detail);
      return out;
    }
    auto reach = [](const nexa::planning::CreationPlan& p, double& ex, double& ey) {
      std::map<std::string, const nexa::planning::PlannedEntity*> byKey; for (const auto& e : p.entities) byKey[e.key] = &e;
      double x0 = 1e18, y0 = 1e18, x1 = -1e18, y1 = -1e18;
      for (const auto& e : p.entities) {
        if (!e.components.is_object() || !e.components.contains("detail") || !e.components.at("detail").is_object()) continue;
        const std::string layer = e.components.at("detail").value("layer", std::string());
        if (layer.empty() || layer == "service") continue;
        if (!e.components.contains("geometry") || !e.components.at("geometry").is_object() || e.components.at("geometry").value("primitive", std::string()) != "box") continue;
        const Json& gm = e.components.at("geometry");
        const nexa::foundation::Transform w = nexa::planning::plan_frames::worldOf(byKey, e.key);
        const double hx = gm.value("x", 0.0) / 2.0, hy = gm.value("y", 0.0) / 2.0, hz = gm.value("z", 0.0) / 2.0;
        for (int k = 0; k < 8; ++k) {
          const nexa::foundation::Vec3 c = w.apply(nexa::foundation::Vec3{(k & 1) ? hx : -hx, (k & 2) ? hy : -hy, (k & 4) ? hz : -hz});
          x0 = std::min(x0, c.x); x1 = std::max(x1, c.x); y0 = std::min(y0, c.y); y1 = std::max(y1, c.y);
        }
      }
      ex = x1 - x0; ey = y1 - y0;
      return x1 > x0 && y1 > y0;
    };
    double ex = 0.0, ey = 0.0;
    if (!reach(out.plan, ex, ey)) return out;
    const double plotLong = std::max(site[0], site[1]), plotShort = std::min(site[0], site[1]);
    const bool xLong = ex >= ey;
    const double cutX = std::max(0.0, (xLong ? ex - plotLong : ex - plotShort)), cutY = std::max(0.0, (xLong ? ey - plotShort : ey - plotLong));
    if (cutX <= 1e-3 && cutY <= 1e-3) return out;
    // the plan sizes that make it as large as it is: the largest length and width the storeys, the foundation and the walls
    // carry (nothing a person stated), each made smaller by as much as the pieces reach past, and a centimetre
    double fx = 0.0, fy = 0.0;
    for (const auto& d : understanding.graph.dimensions) {
      const auto* p = understanding.graph.part(d.part);
      if (!p || (p->role != nexa::knowledge::PartRole::Level && p->role != nexa::knowledge::PartRole::StructuralElement)) continue;
      if (d.measure == Measure::Length) fx = std::max(fx, d.si()); else if (d.measure == Measure::Width) fy = std::max(fy, d.si());
    }
    const nexa::knowledge::ValidatedPhysicalGraph before = understanding;
    bool changed = false, stated = false;
    for (auto& d : understanding.graph.dimensions) {
      const auto* p = understanding.graph.part(d.part);
      if (!p || (p->role != nexa::knowledge::PartRole::Level && p->role != nexa::knowledge::PartRole::StructuralElement)) continue;
      const bool isX = d.measure == Measure::Length && cutX > 1e-3 && std::fabs(d.si() - fx) < 0.01;
      const bool isY = d.measure == Measure::Width && cutY > 1e-3 && std::fabs(d.si() - fy) < 0.01;
      if (!isX && !isY) continue;
      if (d.provenance == nexa::knowledge::Provenance::UserStated) { stated = true; continue; }
      d.value = d.si() - (isX ? cutX : cutY) - 0.01; d.unit = nexa::knowledge::Unit::M;
      d.provenance = nexa::knowledge::Provenance::Derived; d.source = "made smaller so it stands inside the plot you gave";
      changed = true;
    }
    if (!changed) {
      NEXA_LOG_INFO("Plot : the pieces reach past the plot you gave and " + std::string(stated ? "the size is yours, so NEXA keeps it" : "no plan size of it can be made smaller") + "; said in the account");
      return out;
    }
    PlanOutcome again = plan(understanding, revision);
    double ax = 0.0, ay = 0.0;
    if (!again.ok || !reach(again.plan, ax, ay)) {
      NEXA_LOG_WARNING("Plot : the thing could not be planned smaller (" + again.detail + "); the plan before stands");
      understanding = before;
      return out;
    }
    again.completion = out.completion;
    if (!out.completion.is_null()) for (const auto& line : report.lines()) again.plan.assumptions.push_back(line);
    // what the plan before said that planning again does not say anew (the builder's choices taken above), once each
    for (const auto& a : out.plan.assumed) {
      const bool said = std::any_of(again.plan.assumed.begin(), again.plan.assumed.end(), [&](const Json& b) {
        return b.value("about", std::string()) == a.value("about", std::string()) && b.value("what", std::string()) == a.value("what", std::string()); });
      if (!said) again.plan.assumed.push_back(a);
    }
    char words[200];
    std::snprintf(words, sizeof words, "%.2f m by %.2f m, to stand inside the plot you gave (%.2f m by %.2f m); it reached %.2f m by %.2f m", ax, ay, site[0], site[1], ex, ey);
    // first among NEXA's own choices, so the short account shows it: the thing was made smaller than the answer had it
    again.plan.assumed.insert(again.plan.assumed.begin(), Json{{"about", ""}, {"about_name", ""}, {"what", "plan size"}, {"value", std::string(words)},
                                      {"why", "nobody said how big it is, and the size NEXA had would reach past your plot"}, {"basis", "fitted"}, {"source", ""}, {"change", ""}});
    NEXA_LOG_INFO("Plot : made smaller to stand inside the plot you gave - " + std::string(words));
    return again;
  }

  PlanOutcome adoptOpenDesign(nexa::knowledge::ValidatedPhysicalGraph& understanding, PlanOutcome out, CompletionReport& report, int revision) const {
    using nexa::knowledge::PhysicalRelation;
    using nexa::knowledge::RelationType;
    if (!out.ok || out.gate.passed || out.design.relations.empty()) return out;
    nexa::knowledge::ValidatedPhysicalGraph trial = understanding;
    const std::string because = "nothing in the answer says it, so NEXA took its builder's choice";
    Json layers = Json::array();
    for (const auto& r : out.design.relations) {
      const auto type = nexa::knowledge::relationFrom(r.type);
      const auto* from = trial.graph.part(r.from);
      const auto* to = trial.graph.part(r.to);
      if (!type || !from || !to) continue;
      const bool stated = std::any_of(trial.graph.relationships.begin(), trial.graph.relationships.end(),
                                      [&](const PhysicalRelation& x) { return x.from == r.from && x.to == r.to && x.type == *type; });
      if (stated) continue;
      PhysicalRelation rel;
      rel.from = r.from; rel.to = r.to; rel.type = *type; rel.provenance = nexa::knowledge::Provenance::Derived;
      rel.source = "worked out by NEXA: " + because; rel.note = r.note;
      std::string what = *type == RelationType::RealizedBy ? "stands on" : *type == RelationType::Connects ? "joins" : nexa::knowledge::name(*type);
      std::replace(what.begin(), what.end(), '_', ' ');
      layers.push_back(Json{{"about", r.from}, {"about_name", from->name}, {"what", what}, {"value", "the " + to->name}, {"why", because},
                            {"basis", "convention"}, {"source", ""}, {"change", ""}});
      trial.graph.relationships.push_back(rel);   // after the names are read: the parts may move in memory
    }
    if (layers.empty()) return out;
    const bool degraded = trial.assessment.degraded;
    const auto original = trial.original_diagnostics;
    const auto removed = trial.removed_information;
    trial = revalidate(trial);
    // every check of the understanding, read as admission reads them (before any mark that a piece was left out)
    bool checked = true;
    std::string failingChecks;   // named in the log line below when the choices are not taken (2026-10-30)
    for (int i = 0; i <= static_cast<int>(nexa::knowledge::Dimension::DimensionBounds); ++i)
      if (trial.assessment.of(static_cast<nexa::knowledge::Dimension>(i)) != nexa::knowledge::Outcome::Pass) {
        checked = false;
        failingChecks += (failingChecks.empty() ? "" : ", ") + std::string(nexa::knowledge::name(static_cast<nexa::knowledge::Dimension>(i)));
      }
    if (degraded) trial.markDegraded(original, removed);
    PlanOutcome again = plan(trial, revision);
    // kept only when the thing can then be built: a choice that leaves the build refused for another reason is not
    // written, or it would sit in the understanding unsaid and could stand against what the person then answers
    if (!again.ok || !again.gate.passed || !checked) {
      // which of the three held the choices back, so the log and the saved understanding read together (2026-10-30:
      // a floor's "stands on" was not taken because an unrelated check failed, and the log said only "could not")
      std::string heldBack;
      if (!again.ok) heldBack = "no plan: " + again.detail;
      else if (!again.gate.passed) { heldBack = "the gate still misses "; for (std::size_t i = 0; i < again.gate.missing.size(); ++i) heldBack += (i ? "; " : "") + again.gate.missing[i]; }
      if (!checked) heldBack += (heldBack.empty() ? "" : "; ") + std::string("the understanding still fails ") + failingChecks;
      NEXA_LOG_INFO("Builder's choices : the thing could still not be built with them (" + heldBack + "); the understanding is kept as it was");
      return out;
    }
    again.completion = out.completion;
    if (!out.completion.is_null()) for (const auto& line : report.lines()) again.plan.assumptions.push_back(line);
    for (const auto& l : layers) {
      again.plan.assumed.push_back(l);
      NEXA_LOG_INFO("Builder's choice taken : " + l.value("about_name", std::string()) + " " + l.value("what", std::string()) + " " + l.value("value", std::string()) + " - " + because);
    }
    understanding = trial;
    return again;
  }

  /** planWithCompletion without the documents' size rules: plan, complete what the capability needs, plan again. */
  PlanOutcome planAndComplete(nexa::knowledge::ValidatedPhysicalGraph& understanding,
                              const std::vector<nexa::knowledge::KnowledgeClaim>& candidates,
                              const std::vector<std::string>& request_words,
                              CompletionReport& report, int revision = 1) const {
    // NEXA's own reasoning first, on the UNDERSTANDING (2026-10-02): an understanding saved before a rule existed (the
    // rooms NEXA once misread as floors, a floor order the names settle) is brought up to the rules before it is judged,
    // because admission re-checks the understanding itself. The same reasoning runs again after completion below.
    reasonInto(understanding);
    PlanOutcome first = plan(understanding, revision);
    auto provider = registry_->construction(first.construction.provider_id);
    if (!provider) return first;

    // A repeated need the REQUEST fixes the number of - the stacked levels - is resolved first. It has to come before
    // the slot round: the slots a provider declares depend on how many levels there are (vertical circulation is only
    // needed when there are two), and the gate cannot report on levels that do not exist yet.
    // The same round settles a count nobody stated (how many windows), by the capability's own convention.
    const auto demands = provider->demands(first.system);
    bool changed = false;
    for (const auto& d : demands) if (d.missing() > 0 || d.changesACount() || d.reconcilesSpaces()) changed = true;
    if (changed) {
      completeDemands(understanding.graph, demands, report);
      // revalidated, and a degraded mark kept: an answer that lost information stays one, whatever completion adds
      // (2026-10-02: a window count settled here made every degraded answer read as clean, and its question vanished)
      const bool degraded = understanding.assessment.degraded;
      const auto original = understanding.original_diagnostics;
      const auto removed = understanding.removed_information;
      understanding = revalidate(understanding);
      if (degraded) understanding.markDegraded(original, removed);
      first = plan(understanding, revision);
      provider = registry_->construction(first.construction.provider_id);
      if (!provider) return first;
    }

    if (first.gate.missing_ids.empty()) {
      if (!changed) return first;
      PlanOutcome settled = plan(understanding, revision);
      settled.completion = report.toJson();
      for (const auto& line : report.lines()) settled.plan.assumptions.push_back(line);
      return settled;
    }
    const auto slots = provider->slots(first.system);
    if (slots.empty() && !changed) return first;
    if (!slots.empty()) {
      // Merge, never replace. The demand round has already written one outcome per level it created; assigning the
      // slot round's report over the top would erase that record and leave the completion looking as though the
      // levels appeared from nowhere.
      CompletionReport slotReport = complete(understanding.graph, slots, first.gate.missing_ids, candidates, request_words);
      report.outcomes.insert(report.outcomes.end(), slotReport.outcomes.begin(), slotReport.outcomes.end());
      report.added += slotReport.added;
      report.assumed += slotReport.assumed;
      report.unresolved += slotReport.unresolved;
      report.placed += slotReport.placed;
      // a part completion has just added may have a count nobody stated (the window a source lists): the capability's
      // convention settles it now - the number its build draws - so what NEXA says and what is built agree (2026-10-02)
      std::vector<nexa::planning::CompletionDemand> counts;
      for (const auto& d : provider->demands(planner_->plan(understanding))) if (d.changesACount()) counts.push_back(d);
      if (!counts.empty()) completeDemands(understanding.graph, counts, report);
    }
    // a system the answer listed that nothing fills, now that completion has had its chance to recover a part from it
    // (2026-10-31, the live run of the owner's exact example at 14:59: a "Utilities" system with no part, and the house
    // was refused for it - "NEXA found something in the answer it cannot settle by itself"). An empty grouping is no fact
    // about the thing: it is left out and said; the water, drains and wiring a home needs are worked out by NEXA from its
    // rooms whatever the answer groups.
    int emptied = 0;
    for (auto it = understanding.graph.systems.begin(); it != understanding.graph.systems.end();) {
      const bool empty = std::none_of(understanding.graph.parts.begin(), understanding.graph.parts.end(), [&](const nexa::knowledge::PhysicalPart& p) { return p.system == it->id; })
                      && it->materialised_by.empty();
      if (!empty) { ++it; continue; }
      understanding.graph.uncertainties.push_back("The answer listed '" + it->name + "' as a system with nothing in it, so NEXA left it out.");
      NEXA_LOG_INFO("Empty system left out : '" + it->name + "' names a system and nothing in the answer belongs to it");
      it = understanding.graph.systems.erase(it); ++emptied;
    }
    if (report.outcomes.empty() && emptied == 0) return first;
    // NEXA's own reasoning over what completion added (owner ruling 2026-10-02): the staircase it worked out joins the
    // two floors, a floor order the names settle is corrected. Written into the UNDERSTANDING with provenance derived,
    // because admission re-checks the understanding itself and must see what the plan sees. A degraded answer stays
    // marked degraded: revalidating must never wash that out.
    reasonInto(understanding);
    PlanOutcome second = plan(understanding, revision);
    second.completion = report.toJson();
    for (const auto& line : report.lines()) second.plan.assumptions.push_back(line);
    return second;
  }

  PlanOutcome plan(const nexa::knowledge::ValidatedPhysicalGraph& understanding, int revision = 1) const {
    using nexa::planning::ProviderSelection;
    PlanOutcome out;
    out.assessment = understanding.assessment;
    out.system = planner_->plan(understanding);
    const auto systemErrors = out.system.validate();
    if (!systemErrors.empty()) { out.error_code = "INVALID_PHYSICAL_SYSTEM_PLAN"; out.detail = systemErrors.front(); return out; }
    out.construction = registry_->selectConstruction(out.system);
    out.behaviour = registry_->selectBehaviour(out.system);
    NEXA_LOG_INFO(std::string("Planning : ") + std::to_string(out.system.parts.size()) + " parts, " + std::to_string(out.system.relations.size()) + " relations, "
                  + std::to_string(out.system.capability_requirements.size()) + " capability requirements derived from the understanding of '" + out.system.subject + "'");
    NEXA_LOG_INFO(std::string("Construction provider selection : ") + ProviderSelection::name(out.construction.kind) + " - " + out.construction.reason);
    NEXA_LOG_INFO(std::string("Behaviour provider selection : ") + ProviderSelection::name(out.behaviour.kind) + " - " + out.behaviour.reason);
    settleCoverage(out);
    if (!out.construction.usable()) { out.error_code = "CAPABILITY_UNAVAILABLE"; out.detail = out.construction.reason; return out; }
    auto provider = registry_->construction(out.construction.provider_id);
    if (!provider) { out.error_code = "PROVIDER_MISSING"; out.detail = "the registry chose " + out.construction.provider_id + " but cannot hand it over"; return out; }
    // Three things, kept apart. The provider CHOOSES what the request left open (design, by value, written nowhere).
    // The gate judges the EVIDENCE alone - it never sees the design. Feasibility judges the DESIGN. Construction
    // honours the design; admission still reads the gate, so a provisional design cannot slip through as a fact.
    out.design = provider->propose(out.system, revision);
    for (const auto& d : out.design.decisions) NEXA_LOG_INFO("Design decision (provisional, not a fact) : " + d.decision + " - " + d.reason);
    out.gate = provider->gate(out.system);
    judgeAgainWithWhatWasTaken(*provider, out.system, out.gate);
    NEXA_LOG_INFO(std::string("Construction gate (") + out.gate.scope + ") : " + (out.gate.passed ? "PASSED" : "NOT PASSED") + ", "
                  + std::to_string(out.gate.present.size()) + " present, " + std::to_string(out.gate.missing.size()) + " missing");
    for (const auto& m : out.gate.missing) NEXA_LOG_WARNING("Construction gate missing : " + m);
    out.feasibility = provider->feasibility(out.system, out.design);
    out.assessment.of(nexa::knowledge::Dimension::PhysicalSystemCompleteness) = out.gate.passed ? nexa::knowledge::Outcome::Pass : nexa::knowledge::Outcome::Fail;
    auto built = provider->build(out.system, out.design);
    if (!built.ok) { out.error_code = built.error_code.empty() ? "PROVIDER_FAILED" : built.error_code; out.detail = built.detail; return out; }
    out.plan = std::move(built.plan);
    out.plan.unmet = out.gate.waived;   // what only the person's word meets, carried with the plan (2026-10-23)
    // N7A.5: how far this actually got. The gate settles CONCEPT_COMPLETE; raising the plan settles GEOMETRY_GENERATED;
    // the capability's own constraint report settles CONSTRAINTS_SATISFIED. Nothing here may award a higher level.
    out.assessment.generation_status = out.gate.passed ? nexa::knowledge::Generation::ConceptComplete : nexa::knowledge::Generation::SemanticOutline;
    if (out.gate.passed && !out.plan.entities.empty()) out.assessment.generation_status = nexa::knowledge::Generation::GeometryGenerated;
    out.plan.assumptions.push_back(std::string("construction gate (") + out.gate.scope + "): " + (out.gate.passed ? "passed" : "not passed"));
    for (const auto& m : out.gate.missing) out.plan.limitations.push_back("incomplete: " + m);
    out.plan.provider_id = out.construction.provider_id;
    out.plan.revision = revision;
    // behaviour, through its own selection (made above, with the construction's)
    if (out.behaviour.usable() && !out.behaviour.provider_id.empty()) {
      if (auto bp = registry_->behaviour(out.behaviour.provider_id)) bp->apply(out.system, out.plan);
    }
    // what travels with the plan: the selection, the unsupported requirements, the understanding's own caveats
    out.plan.assumptions.push_back("selection: " + std::string(ProviderSelection::name(out.construction.kind)) + " by " + out.construction.provider_id + " - " + out.construction.reason);
    for (const auto& id : out.construction.missing_requirements) out.plan.limitations.push_back("unsupported: " + id + " (" + because(out.system, id) + ")");
    for (const auto& id : out.behaviour.missing_requirements) out.plan.limitations.push_back("unsupported: " + id + " (" + because(out.system, id) + ")");
    for (const auto& line : out.system.assessment_lines) out.plan.assumptions.push_back(line);
    if (out.system.degraded) out.plan.limitations.push_back("part of the understanding could not be made to hold together and was left out; see its uncertainties");
    if (!out.system.ignored_operations.empty()) { std::string list; for (const auto& o : out.system.ignored_operations) { if (!list.empty()) list += ", "; list += o; } out.plan.assumptions.push_back("the model offered build operations (" + list + "); ignored - NEXA derived what it needs from the structure"); }
    const auto errors = out.plan.validate();
    if (!errors.empty()) { out.error_code = "INVALID_CREATION_PLAN"; out.detail = errors.front(); return out; }
    out.ok = true;
    return out;
  }

  const nexa::planning::ICapabilityRegistry& registry() const { return *registry_; }

  /** The typed requirements a planner derives for an understanding, as the understanding file records them. */
  static Json requirementsJson(const nexa::planning::PhysicalSystemPlan& s) {
    Json a = Json::array();
    for (const auto& r : s.capability_requirements) a.push_back({{"id", r.id}, {"because", r.because}, {"hard", r.hard}, {"for", "construction"}});
    for (const auto& r : s.behaviour_requirements) a.push_back({{"id", r.id}, {"because", r.because}, {"hard", r.hard}, {"for", "behaviour"}});
    return a;
  }

  /**
   * The plan's own words for one requirement id, generated from THIS answer's parts and roles - for example
   * "parts with the role level: ground_floor, first_floor". Public because the screen must never show a person a
   * capability id: `construction.storey-stack/v1` means nothing to anyone outside this codebase, while the `because`
   * describes whatever was actually asked for, in any domain. Both lists are searched, since unsupported_requirements
   * merges construction and behaviour ids.
   *
   * Empty when the id carries no generated reason. Callers that put the text on screen must use this and drop the
   * empty ones, because there is no sentence a person can read in an identifier. `because` keeps the old sentinel for
   * logs and records, where a placeholder is better than a blank.
   */
  /**
   * Validate the graph again after completion has changed it. A saved assessment describes the answer as it was; once
   * levels have been added the counts, references and hierarchy are different facts and must be established afresh
   * rather than inherited. Admission checks this too, but the plan must not be built from a stale assessment first.
   */
  /** NEXA's derivations applied to the understanding itself; revalidated when anything changed, a degraded mark kept. */
  static void reasonInto(nexa::knowledge::ValidatedPhysicalGraph& understanding) {
    if (deriveFromRoles(understanding.graph) == 0) return;
    const bool degraded = understanding.assessment.degraded;
    const auto original = understanding.original_diagnostics;
    const auto removed = understanding.removed_information;
    understanding = revalidate(understanding);
    if (degraded) understanding.markDegraded(original, removed);
  }

  static nexa::knowledge::ValidatedPhysicalGraph revalidate(const nexa::knowledge::ValidatedPhysicalGraph& u) {
    auto expected = anchorFor(u.graph).expectations();
    return nexa::knowledge::Validator().validate(u.graph, true, expected);
  }

  static std::string reasonOrEmpty(const nexa::planning::PhysicalSystemPlan& s, const std::string& id) {
    for (const auto& r : s.capability_requirements) if (r.id == id) return r.because;
    for (const auto& r : s.behaviour_requirements) if (r.id == id) return r.because;
    return {};
  }
  static std::string because(const nexa::planning::PhysicalSystemPlan& s, const std::string& id) {
    const std::string r = reasonOrEmpty(s, id);
    return r.empty() ? "required by the plan" : r;
  }

 private:
  static void settleCoverage(PlanOutcome& out) {
    using nexa::knowledge::Dimension; using nexa::knowledge::Outcome; using nexa::planning::ProviderSelection;
    out.unsupported_requirements = out.construction.missing_requirements;
    for (const auto& id : out.behaviour.missing_requirements) if (std::find(out.unsupported_requirements.begin(), out.unsupported_requirements.end(), id) == out.unsupported_requirements.end()) out.unsupported_requirements.push_back(id);
    const bool covered = out.construction.kind == ProviderSelection::Kind::Supported && out.behaviour.kind == ProviderSelection::Kind::Supported;
    out.assessment.of(Dimension::CapabilityCoverage) = covered ? Outcome::Pass : Outcome::Fail;
  }
  std::shared_ptr<const IPhysicalPlanner> planner_;
  std::shared_ptr<const nexa::planning::ICapabilityRegistry> registry_;
  std::vector<nexa::knowledge::NormalizedClaim> rules_;   // useSizeRules (2026-10-22)
  std::function<nexa::knowledge::BriefRead(const std::string&)> brief_reader_;   // useBriefReader (2026-10-30)
};

}  // namespace nexa::application
