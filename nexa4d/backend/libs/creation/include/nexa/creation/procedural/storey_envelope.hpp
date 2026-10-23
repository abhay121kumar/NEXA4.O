// nexa::creation::procedural — the storey-envelope provider: EXPERIMENTAL storeyed-building-envelope capability.
//
// Classification (checkpoint N0): an experimental storeyed-building-envelope capability, never "generic synthesis".
// It is a construction capability chosen by the registry against the capabilities a plan requires - it needs a storey
// stack and provides slabs, wall runs, hosted openings, stairs and a roof - and never by what the thing is called. Its
// own layout step (storey_planner.hpp) reads the physical system plan into a ConstructionPlan; then, given levels with
// elevations, a footprint, wall runs, hosted openings, stairs and a roof, it raises:
//
//   - a foundation slab under the lowest storey, when the plan names one
//   - one floor slab per storey at its elevation
//   - wall runs per storey, each split into pieces around its openings so a door or a window is a real gap with the
//     opening's panel standing in it (no CSG: a run with an opening is left piece, right piece, head piece, sill piece)
//   - a stair as a sloped flight from one storey's floor to the next
//   - a pitched roof as two sloped slabs over the top storey (or one flat slab)
//   - every part the plan could not lay out as a small block inside its storey, so it exists, can be found and changed
//
// Every entity traces to a graph part: a part's own entity carries its id as the plan key; derived pieces (a wall run,
// a run's segments, a roof's two halves) are children of that part's entity with keys "<part>/<piece>". Nothing here
// is measured: sizes are the plan's, and the plan says which were assumed.
#pragma once

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

#include "nexa/creation/procedural/space_layout.hpp"
#include "nexa/creation/procedural/storey_planner.hpp"
#include "nexa/creation/procedural/storey_solver.hpp"
#include "nexa/creation/templates.hpp"
#include "nexa/planning/capability.hpp"
#include "nexa/planning/construction_plan.hpp"
#include "nexa/planning/physical_system_plan.hpp"
#include "nexa/world/origin.hpp"

namespace nexa::creation::procedural {

using nexa::foundation::Json;
using nexa::planning::ConstructionPlan;
using nexa::planning::CreationPlan;
using nexa::planning::PlannedEntity;

class StoreyEnvelopeProvider final : public nexa::planning::IConstructionProvider {
 public:
  explicit StoreyEnvelopeProvider(SpatialDefaults defaults = {}, SolverOptions solver = {}, std::shared_ptr<const nexa::planning::ILayoutProposer> proposer = nullptr)
      : defaults_(defaults), solver_(solver), proposer_(std::move(proposer)) {}

  nexa::planning::CapabilityDescriptor describe() const override {
    nexa::planning::CapabilityDescriptor d;
    // v3 adds spatial.space-layout/v1. Until it did, the planner demanded that capability for any part with the role
    // Space and nothing in the repository supplied it, so every request naming rooms was refused whatever the model
    // answered. The registry picks ONE construction provider that covers every hard requirement, so a separate
    // layout provider could never be chosen alongside this one: the capability has to be declared here and the
    // reusable solver lives on its own in space_layout.hpp.
    d.provider_id = "storey-envelope"; d.version = "3";
    d.features = {"levels", "slabs", "wall-runs", "openings", "stairs", "roof", "layers", "members", "placed-inside", "space-layout"};
    d.provides = {"concept.part-entity/v1", "assembly.hierarchy/v1", "construction.storey-stack/v1", "construction.foundation/v1", "construction.wall-run/v1",
                  "assembly.host-opening/v1", "construction.stair-connection/v1", "construction.roof/v1", "assembly.attached-layer/v1",
                  "assembly.structural-member/v1", "construction.placed-inside/v1", "assembly.relation-adjustment/v1", "spatial.space-layout/v1"};
    d.needs = {"construction.storey-stack/v1"};   // without a storey there is no envelope to raise: not considered
    d.roles = {"level", "structural_element", "opening", "circulation", "surface", "equipment", "space"};
    d.relations = {"above", "below", "supports", "opens_through", "attached_to", "connects", "contains"};
    d.quality = 0.6; d.cost = 3.0;
    d.degraded_output_kind = "";   // it does not degrade: an envelope is raised whole or not at all
    return d;
  }

  /**
   * The capability path: lay the plan out (storey_planner), solve its constraints (storey_solver), then raise it.
   * A hard constraint no repair satisfies REFUSES the construction with the reason (N6); a solve that hit its
   * iteration limit yields the best validated partial result, marked incomplete.
   */
  nexa::planning::PlanResult build(const nexa::planning::PhysicalSystemPlan& system) override { return build(system, nexa::planning::ProvisionalDesign{}); }
  nexa::planning::PlanResult build(const nexa::planning::PhysicalSystemPlan& system, const nexa::planning::ProvisionalDesign& design) override {
    ConstructionPlan cp = planConstruction(system, defaults_, design.relations);
    if (!cp.hasEnvelope()) { nexa::planning::PlanResult r; r.error_code = "NO_ENVELOPE"; r.detail = cp.limitations.empty() ? "the construction plan has no storey or no footprint" : cp.limitations.front(); return r; }
    fitOnRoof(cp);
    // what cannot be built as it was asked (a person's count beyond what this provider builds) is refused in plain words
    // before anything is laid out - never built smaller without a word (2026-10-21)
    if (!cp.refusals.empty()) {
      nexa::planning::PlanResult r; r.error_code = "DOES_NOT_FIT";
      for (const auto& why : cp.refusals) r.detail += (r.detail.empty() ? "" : "; ") + why;
      return r;
    }

    // ---- the occupied spaces: divided into enclosed regions off a circulation spine, not dropped in as blocks.
    // A space that cannot be given its area, its door or its place is refused here with the reason in words. Drawing
    // it smaller, or as a loose primitive, would be pretending to have built something nobody asked for.
    const std::vector<nexa::planning::RequestedSpace> programme = spaceProgramme(system, cp);
    nexa::planning::LayoutPlan layout;
    if (!programme.empty()) {
      // a learned proposer, when the composition root gave one, proposes how each band is shared; the hard checks decide
      // (pre-N11 learning checkpoint L1); none by default
      layout = layoutSpaces(programme, cp.levels, cp.footprint, defaults_.wall_thickness_m, LayoutOptions{}, proposer_.get());
      if (!layout.complete()) {
        nexa::planning::PlanResult r; r.error_code = "SPACES_NOT_LAID_OUT";
        std::string why; for (const auto& u : layout.unresolved) { if (!why.empty()) why += "; "; why += u; }
        r.detail = why.empty() ? "the spaces asked for could not be laid out" : why;
        return r;
      }
      // They have a layout now, so they are no longer parts "the plan could not lay out".
      cp.placed.erase(std::remove_if(cp.placed.begin(), cp.placed.end(), [&](const nexa::planning::PlacedInside& p) {
                        for (const auto& want : programme) if (want.part_id == p.part_id) return true;
                        return false;
                      }), cp.placed.end());
      // Partitions and doors join the envelope's own runs and openings, so one piece of machinery raises them all.
      cp.walls.insert(cp.walls.end(), layout.partitions.begin(), layout.partitions.end());
      cp.openings.insert(cp.openings.end(), layout.doors.begin(), layout.doors.end());
      for (const auto& a : layout.assumptions) cp.assumptions.push_back(a);
    }
    const SolveReport report = solveConstruction(cp, system, solver_);
    if (!report.hardSatisfied()) {
      nexa::planning::PlanResult r; r.error_code = "CONSTRAINTS_UNSATISFIED";
      std::string why; for (const auto& u : report.unsatisfied(true)) { if (!why.empty()) why += "; "; why += u; }
      r.detail = "construction refused: " + why;
      return r;
    }
    nexa::planning::PlanResult r = raise(cp, layout);
    if (!r.ok) return r;
    r.plan.solver_report = report.toJson();
    if (!layout.learning.empty()) r.plan.layout_proposals = layout.learning;   // what the proposer offered, and what became of it
    if (!programme.empty()) {
      r.plan.solver_report["space_layout"] = layout.toJson();
      r.plan.assumptions.push_back("space layout: " + std::to_string(layout.regions.size()) + " space(s) enclosed off a circulation spine, each with one door; every region checked for containment, overlap, requested count and access");
      r.plan.limitations.push_back("space layout: rectilinear regions on horizontal storeys only - curved, open-plan, split-level and nested spaces are not laid out");
    }
    int repaired = 0; for (const auto& c : report.constraints) if (!c.repair.empty()) ++repaired;
    r.plan.assumptions.push_back("solver: " + std::to_string(report.constraints.size()) + " constraints checked in " + std::to_string(report.iterations) + " round(s), " + std::to_string(repaired) + " repaired; every hard constraint holds"
                                 + (report.trade_offs.empty() ? "" : "; trade-offs: " + std::to_string(report.trade_offs.size())));
    for (const auto& t : report.trade_offs) r.plan.assumptions.push_back("trade-off: " + t);
    if (!report.complete) { std::string soft; for (const auto& u : report.unsatisfied(false)) { if (!soft.empty()) soft += "; "; soft += u; } r.plan.limitations.push_back("the solver stopped at its iteration limit: this is the best validated partial result, marked incomplete; still unsatisfied: " + (soft.empty() ? std::string("nothing hard") : soft)); }
    else for (const auto& u : report.unsatisfied(false)) r.plan.limitations.push_back("soft constraint given up: " + u);
    // the plan's relations, between the entities that exist, with their provenance
    auto exists = [&](const std::string& key) { for (const auto& e : r.plan.entities) if (e.key == key) return true; return false; };
    for (const auto& rel : system.relations)
      if (exists(rel.from) && exists(rel.to))
        r.plan.relations.push_back({rel.type, rel.from, rel.to, Json{{"provenance", rel.provenance}, {"source", rel.source}}});
    return r;
  }

  /**
   * What this provider needs of an understanding (N7A.4). Every line is NEXA's own rule, stated in NEXA's name: no
   * external source says a dwelling must have these, and the pack cannot raise them. The defaults exist so a coarse
   * envelope can still be raised when something is missing, and a defaulted part never satisfies the gate below.
   */
  /**
   * The levels this request asks for, as a demand rather than a slot: a slot says what the capability needs, and the
   * number of them belongs to the request. Declared only when the request states a total that does not contradict
   * itself - a contradictory one is reported by the validator and nothing is generated from it.
   *
   * Honest scope: this is a stacked BUILDING-LEVEL demand. The request vocabulary reads storey, story, floor, level
   * and deck; a ship's deck, a rack's shelf or a rocket's stage would each need their own provider's semantics and
   * constraints. Nothing here is a general repeated-part mechanism.
   */
  /**
   * Choose what the request left open - and only choose. The candidates and their ranking come from the knowledge
   * layer on the plan (`open_relations`); this provider computes none of them. It applies one construction fact it
   * alone knows: a part already serving as the envelope's walls, foundation or roof cannot also be a floor slab. Every
   * choice is a DesignDecision (ProviderAssumption) with the alternatives it passed over, and every implied edge is
   * marked "provider_assumption". Nothing is written into the plan or the understanding; the caller receives a value.
   *
   * Two things are chosen today:
   *   - which structural part REALISES each level nothing is said to realise (the first usable candidate)
   *   - what this provider's own default staircase CONNECTS (the two lowest levels), when the answer names no
   *     circulation and the slot supplied one. Its connection can only ever be this provider's decision.
   */
  nexa::planning::ProvisionalDesign propose(const nexa::planning::PhysicalSystemPlan& plan, int revision) const override {
    using nexa::planning::SemanticRole;
    nexa::planning::ProvisionalDesign out; out.revision = revision;
    const ConstructionPlan cp = planConstruction(plan, defaults_);   // only to learn which parts the envelope already uses
    std::set<std::string> taken; for (const auto& w : cp.walls) taken.insert(w.part_id);
    if (!cp.foundation_part_id.empty()) taken.insert(cp.foundation_part_id);
    if (cp.roof) taken.insert(cp.roof->part_id);
    const std::string me = describe().provider_id + "/" + describe().version;

    // The ranking is this provider's DESIGN POLICY, named so it can be seen, argued with and replaced. It is not
    // knowledge: the knowledge layer hands over every structural element in answer order and ranks nothing, because
    // "carries the rooms" is a load fact and ordering by it there would derive constitution from support by the back
    // door. Here it is a preference a building designer would state out loud, and the decision records it by name.
    static const char* kRealiserPolicy = "storey-envelope realiser policy v1 - a preference of this provider for choosing among valid candidates, asserting no physical fact: prefer the structural element that carries the region's occupants, then one that carries the region, then the answer's order; never a part already serving as walls, foundation or roof";
    auto carries = [&](const std::string& part, auto predicate) {
      for (const auto& r : plan.relations) if (r.type == "supports" && r.from == part && predicate(r.to)) return true;
      return false;
    };
    for (const auto& q : plan.open_relations) {
      if (q.kind != "realisation") continue;
      const auto* level = plan.part(q.subject);
      if (!level || level->role != SemanticRole::Level) continue;
      std::vector<std::string> ranked;
      for (int tier = 0; tier < 3; ++tier)
        for (const auto& id : q.candidates) {
          if (taken.count(id) || std::find(ranked.begin(), ranked.end(), id) != ranked.end()) continue;
          const bool occupants = carries(id, [&](const std::string& to) { const auto* t = plan.part(to); return t && t->role == SemanticRole::Space; });
          const bool region = carries(id, [&](const std::string& to) { return to == level->id; });
          if ((tier == 0 && occupants) || (tier == 1 && region) || tier == 2) ranked.push_back(id);
        }
      if (ranked.empty()) continue;   // nothing usable: the level gets an assumed slab, listed as an assumption
      const std::string chosen = ranked.front();
      std::vector<std::string> passedOver; for (std::size_t i = 1; i < ranked.size(); ++i) passedOver.push_back(plan.nameOf(ranked[i]));
      std::string excluded; for (const auto& id : q.candidates) if (taken.count(id)) excluded += (excluded.empty() ? "" : ", ") + plan.nameOf(id);
      nexa::planning::SemanticRelation rel; rel.from = level->id; rel.to = chosen; rel.type = "realized_by";
      rel.provenance = "provider_assumption"; rel.source = me; rel.note = q.why;
      out.relations.push_back(rel);
      nexa::planning::DesignDecision d;
      d.id = "structure.realises-level/" + level->id; d.provider_id = describe().provider_id; d.provider_version = describe().version;
      d.decision = "'" + level->name + "' is realised by '" + plan.nameOf(chosen) + "' (provisional)";
      d.reason = q.why + ". Chosen by " + kRealiserPolicy + (excluded.empty() ? "" : ". Not considered: " + excluded + " (already serving as walls, foundation or roof)");
      d.generation_revision = revision; d.user_requested = false; d.alternatives = passedOver;
      out.decisions.push_back(d);
    }

    // What a circulation part joins, when nothing says: a decision for ANY such part - the provider's own default
    // staircase or a part the answer named. A stated connection is never touched: a part that already connects
    // anything is skipped, so a person's "the lift joins the ground and first floors" wins by simply being there.
    const auto levels = plan.idsWithRole(SemanticRole::Level);
    if (levels.size() >= 2)
      for (const auto& p : plan.parts) {
        if (p.role != SemanticRole::Circulation) continue;
        bool connectsSomething = false; for (const auto& r : plan.relations) if (r.type == "connects" && (r.from == p.id || r.to == p.id)) connectsSomething = true;
        if (connectsSomething) continue;
        // the two lowest storeys, by the plan's own ordering; both ends stated, as the connects predicate requires
        std::vector<std::string> ends{cp.levels.size() >= 2 ? cp.levels[0].part_id : levels[0], cp.levels.size() >= 2 ? cp.levels[1].part_id : levels[1]};
        for (const auto& e : ends) { nexa::planning::SemanticRelation r; r.from = p.id; r.to = e; r.type = "connects"; r.provenance = "provider_assumption"; r.source = me; r.note = "this provider's default staircase; what it joins is its decision"; out.relations.push_back(r); }
        nexa::planning::DesignDecision d;
        d.id = "circulation.connects/" + p.id; d.provider_id = describe().provider_id; d.provider_version = describe().version;
        d.decision = "'" + p.name + "' joins '" + plan.nameOf(ends[0]) + "' and '" + plan.nameOf(ends[1]) + "' (provisional)";
        d.reason = p.provenance == "provider_default"
            ? "the answer named no circulation, so this provider supplied a staircase (an assumption); what it connects is this provider's decision, never something the answer said"
            : "the answer names '" + p.name + "' but not what it joins; joining the two lowest storeys is this provider's decision, and a stated connection would have replaced it";
        d.generation_revision = revision; d.user_requested = false;
        for (std::size_t i = 2; i < cp.levels.size(); ++i) d.alternatives.push_back(plan.nameOf(cp.levels[i].part_id));
        out.decisions.push_back(d);
      }
    return out;
  }

  std::vector<nexa::planning::CompletionDemand> demands(const nexa::planning::PhysicalSystemPlan& g) const override {
    std::vector<nexa::planning::CompletionDemand> out;
    // How many windows, where nobody said: this provider's convention, the same number planConstruction builds and the
    // sketch's assumed windows show (storey_detail::conventionalCount), so the understanding can say what is built.
    const std::size_t levels = g.idsWithRole(nexa::planning::SemanticRole::Level).size();
    if (levels > 0)
      for (const auto& p : g.parts) {
        if (p.role != nexa::planning::SemanticRole::Opening || p.count_stated || p.count > 1) continue;   // a count above one is someone's
        const std::string kind = storey_detail::openingKindOf(p);
        const int convention = std::min(storey_detail::conventionalCount(kind, levels), defaults_.max_opening_copies);
        if (convention <= 1) continue;   // one door is one door: only a number the convention makes larger is a demand
        nexa::planning::CompletionDemand c;
        c.slot_id = "daylight_opening#count"; c.part_id = p.id; c.role = "opening"; c.fills_with = kind;
        c.need = "how many of the " + p.name + " there are";
        c.basis = "nobody said how many, so NEXA put one on each side of each floor";
        c.required = convention; c.represented = p.count;
        c.source_constraint_id = "provider.convention.one-window-per-side-per-storey";
        out.push_back(c);
      }
    if (!g.request.levelRequirementIsResolved()) return out;
    const int want = *g.request.level_count;
    if (want <= 0) return out;
    nexa::planning::CompletionDemand d;
    d.slot_id = "levels";
    d.need = "the stacked heights the request asks for";
    d.basis = "NEXA provider policy: a storeyed thing is raised level by level, so each level the request asks for "
              "must be an identity of its own before anything can stand on it";
    d.required = want;
    d.represented = static_cast<int>(g.idsWithRole(nexa::planning::SemanticRole::Level).size());
    d.role = "level";
    d.fills_with = "level";
    d.names = g.request.named_level_ordinals;   // the person's own words win over any name this provider would choose
    d.source_constraint_id = "request.constraint.level_count";
    out.push_back(d);
    return out;
  }

  std::vector<nexa::planning::CompletionSlot> slots(const nexa::planning::PhysicalSystemPlan& g) const override {
    using nexa::planning::CompletionSlot;
    // Owner's process of 2026-10-22 (never ask first: assume by a reason, build, say why), applied to the three needs
    // still left as provider policy after the rulings of 2026-10-02 and 2026-10-03: what carries the lowest storey, what
    // encloses the rooms, and what covers the top. Each follows from the request itself, as the way in and the light do,
    // so what NEXA supplies for it is worked out (derived), counts, and is said with its reason. Until the owner's run of
    // 2026-10-23 14:19 an answer with no foundation was refused, and the person was asked "Should the floor have this
    // foundation?" four questions deep.
    std::vector<CompletionSlot> out{
      {"support_to_ground", "something that carries the lowest level down to the ground",
       "every storey rests on something, and at the ground that is a foundation", "foundation", "structural_element", "", true, "level"},
      {"enclosure", "something that encloses the occupied volume and can host an opening",
       "people live inside it, so it is enclosed; walls are the usual way", "wall", "structural_element", "", true},
      // Owner ruling 2026-10-03 (decision X4): a door and windows follow from the request itself - people go in and
      // out of a home, and live in daylight - so both needs are ENTAILED, like the staircase below. The door and the
      // window NEXA supplies for them are worked out by NEXA (derived), count as understood, and are announced ("NEXA
      // added a door; say otherwise"). Until then they were provider defaults that never counted, and every answer
      // naming neither was refused with "Should the home have this door?".
      {"access", "an opening a person can pass through",
       "people go in and out of it, so it needs a way in; a door is the usual way", "door", "opening", "enclosure", true},
      {"daylight_opening", "an opening in the enclosure that is not the way in",
       "people live in it by daylight, so its walls need openings for light; windows are the usual way", "window", "opening", "enclosure", true},
      {"weather_protection", "something over the topmost level",
       "people live under it, so it is covered against the weather; a roof is the usual way", "roof", "structural_element", "", true},
    };
    // vertical circulation applies only when there is more than one level to reach
    // Owner ruling 2026-10-02: this need follows from the request by reasoning - people use the upper floor, so it must be
    // reachable from the floor they enter on - so it is ENTAILED, and the staircase supplied for it is worked out by NEXA
    // (derived), not an assumption. Until then it was written as provider policy and never counted, so every two-storey
    // answer was refused for want of a staircase no model ever names.
    if (g.idsWithRole(nexa::planning::SemanticRole::Level).size() >= 2) {
      CompletionSlot circulation{"vertical_circulation", "something a person can use to reach a level above the one they enter on",
                                 "people use the upper floor, so it must be reachable from the floor they enter on; a staircase is the usual way",
                                 "staircase", "circulation"};
      circulation.entailed = true;
      out.push_back(circulation);
    }
    return out;
  }

  /**
   * The construction gate for a storeyed dwelling envelope (N7). Judged on what was UNDERSTOOD (the universal plan's
   * parts, roles and relations), never on the pieces or assumptions this provider adds: an assumed door is not a door
   * the understanding had. Requirements, each named present or missing:
   *   foundation · every storey the plan names (at least one) · exterior walls · door · windows · a staircase joining
   *   two storeys when there are two or more · roof · every opening hosted by a wall · a support path from the top
   *   storey down to the foundation
   */
  nexa::planning::CompletenessGate gate(const nexa::planning::PhysicalSystemPlan& g) const override {
    using nexa::planning::SemanticRole; namespace voc = nexa::planning::vocabulary;
    nexa::planning::CompletenessGate out; out.scope = "storeyed dwelling envelope";
    auto req = [&](bool ok, const std::string& what, const std::string& why, const char* slot = "") {
      if (ok) out.present.push_back(what);
      else { out.missing.push_back(what + " (" + why + ")"); out.missing_ids.push_back(slot); }
    };
    // N7A.4: a part NEXA assumed for the person's sake is not a part the understanding had. The gate judges only what
    // was understood - user stated, retrieved, derived from the answer, or the model's own - never a provider default.
    auto understood = [](const nexa::planning::SemanticPart& p) { return p.provenance != "provider_default"; };
    const auto levels = g.idsWithRole(SemanticRole::Level);
    // foundation: below the lowest storey, named as one, or at the bottom of a supports chain that carries a storey
    std::string foundation;
    for (const auto& p : g.parts) {
      if (!understood(p)) continue;
      if (p.role == SemanticRole::Level || p.role == SemanticRole::Opening || p.role == SemanticRole::Circulation) continue;
      bool below = false; for (const auto& l : levels) if (g.related(p.id, "below", l) || g.related(l, "above", p.id)) below = true;
      bool carries = false; for (const auto& t : g.targetsOf(p.id, "supports")) if (std::find(levels.begin(), levels.end(), t) != levels.end()) carries = true;
      if (below || (carries && g.sourcesOf(p.id, "supports").empty()) || voc::hasWord(p.name + " " + p.id, {"foundation", "foundations", "footing", "footings", "plinth"})) { foundation = p.id; break; }
    }
    req(!foundation.empty(), "foundation", "no part is below the lowest storey, named as a foundation, or at the bottom of what carries a storey", "support_to_ground");
    req(!levels.empty(), levels.size() >= 2 ? std::to_string(levels.size()) + " storeys" : "1 storey", "no part has the role level", "levels");
    // walls: a structural element something opens through or that carries a storey, or named as walls - but NEVER a
    // structural member. Joists, beams, trusses, rafters, studs, purlins, columns and posts carry storeys and are not
    // the walls; the storey planner has excluded them from wall candidates since N1, and the gate must agree, or a
    // frame of joists reads as an enclosure. (Found by N7A.1: all three 7B acceptance runs reported "exterior walls"
    // present because 'floor_joists supports first_floor'.)
    auto isMember = [&](const nexa::planning::SemanticPart& p) { return voc::hasWord(p.name + " " + p.id, {"joist", "joists", "beam", "beams", "truss", "trusses", "rafter", "rafters", "stud", "studs", "purlin", "purlins", "column", "columns", "post", "posts"}); };
    std::vector<std::string> walls;
    for (const auto& p : g.parts) {
      if (!understood(p)) continue;
      if (p.role != SemanticRole::StructuralElement && p.role != SemanticRole::Unknown) continue;
      if (isMember(p)) continue;
      bool wall = !g.sourcesOf(p.id, "opens_through").empty() || voc::hasWord(p.name + " " + p.id, {"wall", "walls"});
      for (const auto& t : g.targetsOf(p.id, "supports")) if (std::find(levels.begin(), levels.end(), t) != levels.end()) wall = true;
      if (wall && p.id != foundation) walls.push_back(p.id);
    }
    req(!walls.empty(), "exterior walls", "no structural element that is not a member hosts an opening, carries a storey or is named as walls", "enclosure");
    bool door = false, window = false;
    for (const auto& p : g.parts) if (p.role == SemanticRole::Opening && understood(p)) { if (voc::hasWord(p.name + " " + p.id, {"door", "doors", "gate", "entrance"})) door = true; if (voc::hasWord(p.name + " " + p.id, {"window", "windows", "skylight", "glazing"})) window = true; }
    req(door, "door", "no understood opening is a door; an assumed one does not count", "access");
    req(window, "windows", "no understood opening is a window; assumed ones do not count", "daylight_opening");
    const auto circulation = g.idsWithRole(SemanticRole::Circulation);
    if (levels.size() >= 2) {
      bool joins = false;
      for (const auto& c : circulation) { const auto* cp = g.part(c); if (cp && !understood(*cp)) continue; int hit = 0; for (const auto& l : levels) if (g.related(c, "connects", l) || g.related(l, "connects", c)) ++hit; if (hit >= 2) joins = true; }
      req(!circulation.empty() && joins, "staircase joining the storeys", circulation.empty() ? "no part has the role circulation" : "the circulation part is not said to connect two storeys", "vertical_circulation");
    }
    std::string roof;
    // a roof is never a storey, a room, an opening, a way between floors or equipment (as in the storey planner)
    for (const auto& p : g.parts) { if (!understood(p) || p.role == SemanticRole::Level || p.role == SemanticRole::Space || p.role == SemanticRole::Opening || p.role == SemanticRole::Circulation
                                         || p.role == SemanticRole::Equipment || p.id == foundation) continue; bool above = false; for (const auto& l : levels) if (g.related(p.id, "above", l) || g.related(l, "below", p.id)) above = true; if (above || voc::hasWord(p.name + " " + p.id, {"roof", "roofs"})) { roof = p.id; break; } }
    req(!roof.empty(), "roof", "no part is above the top storey or named as a roof; an assumed roof does not count", "weather_protection");
    // hosted openings: every opening opens through a wall
    std::vector<std::string> unhosted;
    for (const auto& p : g.parts) if (p.role == SemanticRole::Opening && understood(p)) { bool hosted = false; for (const auto& t : g.targetsOf(p.id, "opens_through")) if (std::find(walls.begin(), walls.end(), t) != walls.end()) hosted = true; if (!hosted) unhosted.push_back(p.name); }
    bool anyOpening = std::any_of(g.parts.begin(), g.parts.end(), [&](const nexa::planning::SemanticPart& p) { return p.role == SemanticRole::Opening && understood(p); });
    req(anyOpening && unhosted.empty(), "every opening hosted by a wall", anyOpening ? "not said to open through a wall: " + [&] { std::string s; for (const auto& u : unhosted) { if (!s.empty()) s += ", "; s += u; } return s; }() : "no openings", "opening_hosting");
    // support path: from the top storey, following 'supports' backwards, the foundation is reached
    bool path = false;
    if (!levels.empty() && !foundation.empty()) {
      std::string top = levels.front(); for (const auto& l : levels) for (const auto& m : levels) if (g.related(l, "above", m) && l != top && g.related(l, "above", top)) top = l;
      // the highest storey is one nothing is above
      for (const auto& l : levels) if (std::none_of(levels.begin(), levels.end(), [&](const std::string& m) { return g.related(m, "above", l); })) { top = l; break; }
      // A storey is a spatial identity; it carries nothing. The walk therefore starts from whatever structural part
      // REALISES the top storey, and from the storey itself only when nothing realises it yet. That keeps the load
      // path running through parts that can actually carry a load - a frame, a slab, walls - which is how the answer
      // itself routes it (foundation -> structural_frame -> floors). Requiring the storey to be supported directly
      // would demand a fact that contradicts that chain.
      std::vector<std::string> frontier; std::set<std::string> seen;
      for (const auto& realiser : g.targetsOf(top, "realized_by")) { frontier.push_back(realiser); seen.insert(realiser); }
      if (frontier.empty()) { frontier.push_back(top); seen.insert(top); }
      while (!frontier.empty() && !path) { const std::string n = frontier.back(); frontier.pop_back(); for (const auto& s : g.sourcesOf(n, "supports")) { if (s == foundation) { path = true; break; } if (seen.insert(s).second) frontier.push_back(s); } }
    }
    req(path, "support path from the top storey to the foundation", foundation.empty() ? "no foundation to reach" : "no chain of 'supports' leads from the top storey down to the foundation", "load_path");
    out.passed = out.missing.empty();
    return out;
  }

  /** The envelope from a laid-out construction plan (and the spaces laid out on its storeys, when there are any).
   *  Public so the layout and the raising can be tested apart. */
  nexa::planning::PlanResult raise(const ConstructionPlan& cp, const nexa::planning::LayoutPlan& layout = {}) {
    nexa::planning::PlanResult r;
    if (!cp.hasEnvelope()) { r.error_code = "NO_ENVELOPE"; r.detail = cp.limitations.empty() ? "the construction plan has no storey or no footprint" : cp.limitations.front(); return r; }
    CreationPlan plan;
    plan.purpose = "a coarse constructed envelope of " + cp.subject;
    plan.strategy = "storeyed envelope: foundation, floor slabs, wall runs split around their openings, stairs, roof; parts without a layout placed inside their storey";
    plan.provider_id = describe().provider_id;
    // The envelope's footprint spans every storey; each storey has a plan size of its own (N8 step 2: its stated one,
    // else the envelope's). What stands on a storey is as big as that storey, the roof covers the top one, the
    // foundation carries the lowest; the root and the walls' container span the envelope.
    const double X = cp.footprint.x_m, Y = cp.footprint.y_m;
    const nexa::planning::Footprint topPlan = cp.footprintOf(cp.levels.back().index), lowPlan = cp.footprintOf(cp.levels.front().index);
    const double RX = topPlan.x_m, RY = topPlan.y_m;
    const double slabT = 0.25;
    double topZ = 0.0; for (const auto& L : cp.levels) topZ = std::max(topZ, L.elevation_m + L.height_m);
    std::map<std::string, Vec> worldOf;   // entity key -> its world position (unrotated parents), for local placement

    auto add = [&](const std::string& key, const std::string& name, const std::string& type, const std::string& parent, Json components, Vec world) {
      PlannedEntity e; e.key = key; e.name = name; e.semantic_type = type; e.parent_key = parent; e.components = std::move(components);
      const Vec p = parent.empty() ? Vec{} : worldOf[parent];
      if (!e.components.contains("placement")) e.components["placement"] = placement(world.x - p.x, world.y - p.y, world.z - p.z);
      else { e.components["placement"]["x"] = world.x - p.x; e.components["placement"]["y"] = world.y - p.y; e.components["placement"]["z"] = world.z - p.z; }
      worldOf[key] = world;
      plan.entities.push_back(std::move(e));
    };

    // whether the plan raises `id` as an entity of its own somewhere below (a member, a layer, a wall part, a part placed
    // inside or on the roof, the foundation, the roof, a stair or an opening): such a part needs no second entity
    auto ownEntityElsewhere = [&](const std::string& id) {
      for (const auto& a : cp.members) if (a.part_id == id) return true;
      for (const auto& a : cp.layers) if (a.part_id == id) return true;
      for (const auto& w : cp.walls) if (w.part_id == id) return true;
      for (const auto& p : cp.placed) if (p.part_id == id) return true;
      for (const auto& r : cp.on_roof) if (r == id) return true;
      for (const auto& s : cp.stairs) if (s.part_id.substr(0, s.part_id.find('#')) == id) return true;
      for (const auto& o : cp.openings) if (o.part_id.substr(0, o.part_id.find('#')) == id) return true;
      return id == cp.foundation_part_id || (cp.roof && cp.roof->part_id == id);
    };

    // How big each understood part was BUILT, in the person's measures, and which of them another part decides: a
    // relative change ("make the walls bigger") starts from this when the understanding holds no size, and NEXA never
    // offers to change a measure this provider would not honour (2026-10-02: "no size is known for the Walls yet" beside
    // walls standing 8 m long). Carried in the plan only - the builder turns no unknown component into world data.
    const std::string lowest = cp.levels.front().part_id;
    auto builtSize = [](Json& components, double length, double width, double height) {
      Json b = Json::object();
      if (length > 0.0) b["length"] = length;
      if (width > 0.0) b["width"] = width;
      if (height > 0.0) b["height"] = height;
      components["built_size"] = b;
    };
    auto setBy = [](Json& components, const char* measure, const std::string& by, const std::string& part) {
      components["built_size"]["set_by"][measure] = Json{{"by", by}, {"part", part}};
    };
    // A measure several parts hold one value for - the floor plan the storeys share (N8 step 2). The storeys are its
    // members; the walls and the foundation ARE the whole. The amendment reads this to keep the other storeys at the
    // size they were built at when one is changed, and to carry them when the whole is.
    auto shared = [](Json& components, const char* measure, bool whole) {
      components["built_size"]["shared"][measure] = Json{{"group", "the floor plan"}, {"whole", whole}};
    };
    // What a space's SIZE is: its floor plan. "Make the ground floor bigger" gives the floor more room; its height is
    // a measure of its own, said with "taller" (N8 step 2: the height grew with it and lifted the floor above).
    auto sizeIsItsPlan = [](Json& components) { components["built_size"]["size"] = Json::array({"length", "width"}); };
    // The sizes this provider BUILDS a measure at: one outside the range would be replaced or cut down without a word
    // (2026-10-03: "make the first floor 50 metres taller" would have built it at the 2.7 m default, shorter than it was).
    // The amendment refuses a size outside it, in words, before anything changes.
    auto range = [](Json& components, const char* measure, double lo, double hi) { components["built_size"]["range"][measure] = Json::array({lo, std::max(lo, hi)}); };
    // What decides the plan the roof covers: the top storey when it has a plan of its own; else the part that IS the
    // whole floor plan (the walls), so "make the roof bigger" is pointed at a change that keeps the home standing - one
    // storey made bigger on its own would reach past the walls below it (N8 step 2)
    std::string wholePlan;
    for (const auto& w : cp.walls)
      if (w.side != "interior" && std::none_of(cp.levels.begin(), cp.levels.end(), [&](const nexa::planning::Level& L) { return L.part_id == w.part_id; })) { wholePlan = w.part_id; break; }
    const bool topHasOwnPlan = cp.levels.back().footprint.x_m > 0.0 && cp.levels.back().footprint.y_m > 0.0;
    const std::string roofPlanBy = topHasOwnPlan || wholePlan.empty() ? cp.levels.back().part_id : wholePlan;

    // ---- the thing itself
    // The root and every container that spans the whole height stand ON THE GROUND (z = 0), not at half the height:
    // a piece's placement is then its own and does not shift when the total height changes above it. Until 2026-10-03
    // the root sat at topZ / 2, so "make the first floor taller" moved every ground-floor piece's placement by a
    // quarter of a metre although nothing below had moved (N8 step 1, the kill test's "nothing else").
    add("root", cp.subject, cp.subject_type, "", Json{{"bounding", {{"x", X + 1.0}, {"y", Y + 1.0}, {"z", topZ + 2.0}}}, {"state", Json::object()}}, Vec{0, 0, 0});

    // ---- the foundation under the lowest storey, as thick as the understanding says (0.3 m where it says nothing). Its
    //      thickness may be said as its height, its thickness or its depth: the best-sourced of them is built - a
    //      person's or a document's over the model's estimate (2026-10-22: "make the foundation 0.6 m thick" changed
    //      nothing while the model's 0.5 m height stood) - and the plan says which one it read, so a rule NEXA holds
    //      the built thickness against is written to that measure (application/sourced_sizes.hpp)
    if (!cp.foundation_part_id.empty()) {
      const std::string& f = cp.foundation_part_id;
      std::string read;
      const double foundT = cp.statedFirstOf(f, {"height", "thickness", "depth"}, 0.3, 0.1, 3.0, &read);
      Json c{{"geometry", box(lowPlan.x_m + 0.4, lowPlan.y_m + 0.4, foundT)}, {"material", material(cp.materialOf(f, "concrete"))}, {"state", Json::object()}};
      builtSize(c, lowPlan.x_m, lowPlan.y_m, foundT);   // its plan size IS the lowest storey's (it reaches 0.2 m past it on every side)
      c["built_size"]["thickness"] = foundT; c["built_size"]["read_from"]["thickness"] = read.empty() ? std::string("thickness") : read;
      if (read.empty())
        plan.assumed.push_back(Json{{"about", f}, {"about_name", cp.nameOf(f)}, {"what", "thickness"}, {"value", storey_detail::num(foundT) + " m"},
                                    {"why", "nobody said how thick it is; NEXA's usual foundation when none is said"}, {"basis", "convention"}, {"source", ""},
                                    {"change", "make the " + cp.nameOf(f) + " 0.5 m thick"}});
      shared(c, "length", true); shared(c, "width", true);
      range(c, "height", 0.1, 3.0); range(c, "length", defaults_.min_plan_m, defaults_.max_plan_m); range(c, "width", defaults_.min_plan_m, defaults_.max_plan_m);
      add(f, cp.nameOf(f), "understood.part", "root", c, Vec{0, 0, -slabT - foundT / 2.0});
    }

    // ---- one slab per storey
    std::map<int, std::string> levelKey;
    std::vector<std::string> assumedSlabs;
    for (const auto& L : cp.levels) {
      levelKey[L.index] = L.part_id;
      // an upper slab reaches 0.15 m past the walls, so the storeys read as storeys from outside
      const double reach = L.index > 0 ? 0.15 : 0.0;
      const nexa::planning::Footprint F = cp.footprintOf(L.index);   // this storey's own plan size
      // Option A (2026-09-24). A level is a spatial identity: a container with extent and NO solid of its own. The
      // slab belongs to the structural part the plan says REALISES the level, keyed as that part, so the load chain
      // the answer states (foundation -> frame -> floors) lands on real geometry instead of on 0.3 m cubes. Where no
      // part realises a level, a slab is still raised - a storey nobody can stand on is not a storey - but as this
      // provider's ASSUMPTION: keyed "/assumed slab", attributed ProviderAssumption, listed. Never as the level.
      {
        Json c{{"bounding", {{"x", F.x_m}, {"y", F.y_m}, {"z", L.height_m}}}, {"state", Json{{"elevation_m", L.elevation_m}, {"storey_height_m", L.height_m}}}, {"realized_by", L.realized_by}};
        builtSize(c, F.x_m, F.y_m, L.height_m);   // every measure its own: its height is the storey's, its plan its own
        shared(c, "length", false); shared(c, "width", false); sizeIsItsPlan(c);
        range(c, "height", defaults_.min_storey_m, defaults_.max_storey_m); range(c, "length", defaults_.min_plan_m, defaults_.max_plan_m); range(c, "width", defaults_.min_plan_m, defaults_.max_plan_m);
        add(L.part_id, L.name, "understood.part", "root", c, Vec{0, 0, L.elevation_m});
      }
      // a storey's slab is also the ceiling of the storey below, so it covers the larger of the two plans: where the
      // storey below reaches out past this one, the slab over it is a flat terrace (N8 step 2; until 2026-10-03 the ground
      // floor made bigger on its own stood open to the sky around the first floor)
      nexa::planning::Footprint slabPlan = F;
      if (L.index > 0) { const nexa::planning::Footprint below = cp.footprintOf(L.index - 1); slabPlan = {std::max(F.x_m, below.x_m), std::max(F.y_m, below.y_m)}; }
      const Json slabGeometry = box(slabPlan.x_m + 2 * reach, slabPlan.y_m + 2 * reach, slabT);
      const Vec slabAt{0, 0, L.elevation_m - slabT / 2.0};
      if (!L.realized_by.empty()) {
        int realises = 0; for (const auto& other : cp.levels) if (other.realized_by == L.realized_by) ++realises;
        Json state{{"realizes", L.part_id}, {"by_design", L.realized_by_design}};
        if (L.realized_by_design) state["design_decision"] = "structure.realises-level/" + L.part_id;   // the choice that put this slab here
        if (realises == 1)
          add(L.realized_by, cp.nameOf(L.realized_by), "understood.part", L.part_id,
              Json{{"geometry", slabGeometry}, {"material", material(cp.materialOf(L.realized_by, "concrete"))}, {"state", state}}, slabAt);
        else {   // one part standing for every floor: a slab piece per storey, each attributed to that part
          // ...and the part itself is an entity, so it exists in the world and its slabs name a part that is there. Until
          // 2026-10-02 it had none, and the world evaluator found 'Floors' missing and both of its slabs pointing at
          // nothing. Its solid IS those slabs, so it has no stand-in; and it is added only when the part is not already
          // an entity of its own (a member or a layer the plan raises later under the same key)
          if (!worldOf.count(L.realized_by) && !ownEntityElsewhere(L.realized_by))
            add(L.realized_by, cp.nameOf(L.realized_by), "understood.part", "root",
                Json{{"stand_in", false}, {"state", Json{{"realizes_levels", realises}}}}, Vec{0, 0, 0});
          add(L.realized_by + "/" + L.name + " slab", cp.nameOf(L.realized_by) + " (" + L.name + ")", "understood.piece", L.part_id,
              Json{{"geometry", slabGeometry}, {"material", material(cp.materialOf(L.realized_by, "concrete"))}, {"state", state}}, slabAt);
        }
      } else {
        add(L.part_id + "/assumed slab", L.name + " slab (assumed)", "understood.piece", L.part_id,
            Json{{"geometry", slabGeometry}, {"material", material(cp.materialOf(L.part_id, "concrete"))}, {"state", Json{{"realizes", L.part_id}}}}, slabAt);
        assumedSlabs.push_back("assumed: a slab under '" + L.name + "' - the understanding names no structural part that realises this storey, so this provider raised one; an assumption, not the level and not an understood part");
      }
    }

    // ---- the spaces laid out on the storeys: each a floor region of its own size on its own storey, named and
    //      selectable. It is the semantic part, not a piece generated for it, so a person can pick "Bedroom 2" and change
    //      it; and it is the PARENT of the partitions the layout gave it, so a room's walls are the room's and its card
    //      shows the room's size (N8 step 2; until 2026-10-03 the partitions hung under a house-sized container named
    //      after the room, and the kitchen's card read the house's size). Its height is its storey's.
    for (const auto& region : layout.regions) {
      const auto L = std::find_if(cp.levels.begin(), cp.levels.end(), [&](const nexa::planning::Level& l) { return l.index == region.level; });
      const nexa::planning::Level& level = L == cp.levels.end() ? cp.levels.front() : *L;
      Json c{{"geometry", box(region.width_m(), region.depth_m(), 0.02)}, {"material", material(cp.materialOf(region.part_id, "plaster"))},
             {"state", Json{{"space_on", level.part_id}, {"area_m2", region.area_m2()}, {"reached_through", region.access_wall_id}, {"adjacent", region.adjacent}}}};
      builtSize(c, region.width_m(), region.depth_m(), level.height_m);
      setBy(c, "height", "the floor it is on", level.part_id); sizeIsItsPlan(c);
      // relative to the level container, which stands at the level's elevation (add() works that out from the world
      // position; adding the elevation again once put every upper-storey room at twice its height)
      add(region.id, region.name, "understood.part", level.part_id, c, Vec{(region.x0 + region.x1) / 2.0, (region.y0 + region.y1) / 2.0, level.elevation_m + 0.01});
    }

    // ---- wall parts (containers), their runs, and the openings in them
    std::vector<nexa::planning::Opening> assumedOpenings;
    if (cp.openings.empty() && !cp.openings_taken_away) {
      // a building envelope has an entrance and windows; the understanding named none, so conventional ones are added
      // as ASSUMED pieces (keyed under the run, listed in the assumptions, never counted as understood parts). The
      // convention is the planner's own - a window on each side of each storey, a door on the front of the lowest - and
      // the openings are spread by the planner's own rule, so this sketch and the build that follows put the same
      // windows in the same places (2026-10-02: the sketch had two to a long side, the build one window in all).
      for (const auto& w : cp.walls) {
        std::vector<nexa::planning::Opening> run;
        if (w.level == 0 && w.side == "south") {
          nexa::planning::Opening d; d.part_id = w.id + "/assumed door"; d.kind = "door"; d.wall_id = w.id; d.width_m = 0.9; d.height_m = 2.1; d.sill_m = 0.0;
          run.push_back(d);
        }
        nexa::planning::Opening win; win.part_id = w.id + (run.empty() ? "/assumed window 1" : "/assumed window"); win.kind = "window"; win.wall_id = w.id;
        win.width_m = 1.2; win.height_m = 1.2; win.sill_m = 0.9;
        run.push_back(win);
        storey_detail::spreadAlong(w, run);
        for (const auto& o : run) assumedOpenings.push_back(o);
      }
      plan.assumptions.push_back("a door on the south face and a window on each side of each storey were added because a building envelope has them; the understanding named no openings (marked 'assumed')");
      // the same choice as a layer the person can read (2026-10-22); these are pieces, not parts, so no sentence names them yet
      plan.assumed.push_back(Json{{"about", ""}, {"about_name", cp.subject}, {"what", "openings"},
                                  {"value", "a door at the front of the lowest floor and a window on each side of each floor"},
                                  {"why", "nobody named a way in or any opening, and walls that people live behind have them"},
                                  {"basis", "convention"}, {"source", ""}, {"change", ""}});
    }
    std::map<std::string, std::vector<const nexa::planning::Opening*>> openingsOf;
    for (const auto& o : cp.openings) openingsOf[o.wall_id].push_back(&o);
    for (const auto& o : assumedOpenings) openingsOf[o.wall_id].push_back(&o);
    // a cladding layer (siding, render) is the face of the walls: runs with openings wear its material instead of a
    // plate that would cover their door and window gaps; runs without openings get the plate as well
    std::string cladding; for (const auto& a : cp.layers) if (a.host_kind == "walls") cladding = cp.materialOf(a.part_id, "render");
    for (const auto& w : cp.walls) {
      // the run belongs to a wall part (one container entity) or to its storey (the slab)
      const bool ownedByLevel = std::any_of(cp.levels.begin(), cp.levels.end(), [&](const nexa::planning::Level& L) { return L.part_id == w.part_id; });
      if (!ownedByLevel && !worldOf.count(w.part_id)) {
        // the walls stand as long and wide as the floor plan their length and width set, and as tall as the floors are
        Json c{{"bounding", {{"x", X}, {"y", Y}, {"z", topZ}}}, {"state", Json::object()}};
        builtSize(c, X, Y, topZ);
        // how thick its runs stand, read from the wall part's own thickness when it has one (planner), so a rule on wall
        // thickness is held against what stands (2026-10-22)
        c["built_size"]["thickness"] = w.thickness_m; c["built_size"]["read_from"]["thickness"] = "thickness";
        setBy(c, "height", "the floors", lowest);
        shared(c, "length", true); shared(c, "width", true);   // the walls ARE the floor plan: a change to them is the whole house's
        range(c, "length", defaults_.min_plan_m, defaults_.max_plan_m); range(c, "width", defaults_.min_plan_m, defaults_.max_plan_m);
        add(w.part_id, cp.nameOf(w.part_id), "understood.part", "root", c, Vec{0, 0, 0});
      }
      const double dx = w.x1 - w.x0, dy = w.y1 - w.y0, len = std::hypot(dx, dy);
      const double yawDeg = std::atan2(dy, dx) * 180.0 / kPi;
      const nexa::planning::Level& L = cp.levels[static_cast<std::size_t>(std::clamp(w.level, 0, static_cast<int>(cp.levels.size()) - 1))];
      const Vec centre{(w.x0 + w.x1) / 2.0, (w.y0 + w.y1) / 2.0, L.elevation_m + w.height_m / 2.0};
      // a room's partition belongs to the room as laid out ("kitchen#1"): the room's material is the part's
      const std::string wallMaterial = cladding.empty() ? cp.materialOf(w.part_id.substr(0, w.part_id.find('#')), "plaster") : cladding;
      // named by the floor it stands on, in the floor's own name ("south wall, Ground Floor"); until 2026-10-02 this was
      // "south wall, storey 1", a word the plain-words rule keeps off the screen
      const std::string runName = w.side + " wall, " + L.name;
      auto runIt = openingsOf.find(w.id);
      if (runIt == openingsOf.end() || runIt->second.empty()) {
        Json c{{"geometry", box(len, w.thickness_m, w.height_m)}, {"material", material(wallMaterial)}, {"state", Json::object()}, {"placement", placement(0, 0, 0, 0, 0, yawDeg)}};
        add(w.id, runName, "understood.piece", w.part_id, c, centre);
        continue;
      }
      // a run with openings: a container turned along the run, its pieces and panels placed along its own x axis
      add(w.id, runName, "understood.piece", w.part_id,
          Json{{"bounding", {{"x", len}, {"y", w.thickness_m}, {"z", w.height_m}}}, {"state", Json::object()}, {"placement", placement(0, 0, 0, 0, 0, yawDeg)}}, centre);
      std::vector<const nexa::planning::Opening*> list = runIt->second;
      std::sort(list.begin(), list.end(), [](const nexa::planning::Opening* a, const nexa::planning::Opening* b) { return a->offset_m < b->offset_m; });
      double cursor = 0.0; int k = 0;
      auto piece = [&](const std::string& suffix, double x0, double x1, double z0, double z1) {
        if (x1 - x0 <= 0.01 || z1 - z0 <= 0.01) return;
        PlannedEntity e; e.key = w.id + "/" + suffix; e.name = suffix + " of the " + w.side + " wall"; e.semantic_type = "understood.piece"; e.parent_key = w.id;
        e.components = Json{{"geometry", box(x1 - x0, w.thickness_m, z1 - z0)}, {"material", material(wallMaterial)}, {"state", Json::object()},
                            {"placement", placement((x0 + x1) / 2.0 - len / 2.0, 0.0, (z0 + z1) / 2.0 - w.height_m / 2.0)}};
        plan.entities.push_back(std::move(e));
      };
      for (const auto* o : list) {
        const double x0 = std::clamp(o->offset_m, 0.0, len), x1 = std::clamp(o->offset_m + o->width_m, 0.0, len);
        const double z0 = std::clamp(o->sill_m, 0.0, w.height_m), z1 = std::clamp(o->sill_m + o->height_m, 0.0, w.height_m);
        piece("segment " + std::to_string(++k), cursor, x0, 0.0, w.height_m);
        piece("head " + std::to_string(k), x0, x1, z1, w.height_m);
        piece("sill " + std::to_string(k), x0, x1, 0.0, z0);
        // the opening's own panel stands in the gap: a door leaf or a window pane, keyed by the graph part
        const bool assumed = o->part_id.find("/assumed ") != std::string::npos;
        // the door the room layout made for a room ("kitchen#1/door") is a piece of that room, not a part of the
        // understanding; until 2026-10-02 it was typed as one and named "kitchen 1/door"
        const bool roomDoor = !assumed && o->part_id.find('/') != std::string::npos;
        PlannedEntity p; p.key = o->part_id; p.parent_key = w.id;
        p.semantic_type = assumed || roomDoor ? "understood.piece" : "understood.part";
        const std::string room = o->part_id.substr(0, o->part_id.find('/'));
        p.name = assumed ? o->part_id.substr(o->part_id.find("/assumed ") + 1) + " (assumed)"
               : roomDoor ? "door of the " + cp.nameOf(room.substr(0, room.find('#'))) + (room.find('#') != std::string::npos && room.substr(room.find('#') + 1) != "1" ? " " + room.substr(room.find('#') + 1) : std::string())
               : cp.nameOf(o->part_id.substr(0, o->part_id.find('#')));
        if (!assumed && !roomDoor && o->part_id.find('#') != std::string::npos) p.name += " " + o->part_id.substr(o->part_id.find('#') + 1);
        // a door must read against its wall: walnut, never the wall's own wood; a window is glass
        const std::string panelMaterial = o->kind == "door" ? "walnut" : o->kind == "window" ? "glass" : "plain";
        p.components = Json{{"geometry", box(std::max(0.05, x1 - x0 - 0.05), w.thickness_m * 0.3, std::max(0.05, z1 - z0 - 0.05))}, {"material", material(cp.materialOf(p.key, panelMaterial))},
                            {"state", Json{{"kind", o->kind}, {"open_deg", 0.0}}}, {"placement", placement((x0 + x1) / 2.0 - len / 2.0, 0.0, (z0 + z1) / 2.0 - w.height_m / 2.0)}};
        // the size of the opening itself (the pane or leaf sits 5 cm inside it): how wide along its wall, how tall
        if (!assumed && !roomDoor) {
          builtSize(p.components, 0.0, x1 - x0, z1 - z0);
          // the planner takes 0.3-6 m wide and 0.3-5 m tall, and the run then keeps it inside its length and below its top
          range(p.components, "width", 0.3, std::min(6.0, len - 0.2)); range(p.components, "height", 0.3, std::min(5.0, w.height_m - o->sill_m - 0.1));
        }
        plan.entities.push_back(std::move(p));
        cursor = x1;
      }
      piece("segment " + std::to_string(++k), cursor, len, 0.0, w.height_m);
    }

    // ---- stairs: a sloped flight from one floor to the next
    for (const auto& s : cp.stairs) {
      const auto lower = std::find_if(cp.levels.begin(), cp.levels.end(), [&](const nexa::planning::Level& L) { return L.index == s.from_level; });
      const auto upper = std::find_if(cp.levels.begin(), cp.levels.end(), [&](const nexa::planning::Level& L) { return L.index == s.to_level; });
      if (lower == cp.levels.end() || upper == cp.levels.end()) continue;
      const double rise = upper->elevation_m - lower->elevation_m, run = std::max(0.5, s.run_m);
      const double length = std::hypot(run, rise), pitchDeg = -std::atan2(rise, run) * 180.0 / kPi;
      // a copy of a counted staircase ("staircase#2") is that part too, named as the window copies are
      const std::string base = s.part_id.substr(0, s.part_id.find('#'));
      const std::string stairName = cp.nameOf(base) + (s.part_id.find('#') == std::string::npos ? std::string() : " " + s.part_id.substr(s.part_id.find('#') + 1));
      Json c{{"geometry", box(length, s.width_m, 0.2)}, {"material", material(cp.materialOf(base, "wood"))}, {"state", Json{{"rise_m", rise}, {"run_m", run}}},
             {"placement", placement(0, 0, 0, 0, pitchDeg, 0)}};
      builtSize(c, run, s.width_m, rise);   // how far it runs along the floor, how wide; how high it climbs is the floors'
      setBy(c, "height", "the floors it joins", lower->part_id);
      { const nexa::planning::Footprint W = cp.footprintWithin(s.from_level, s.to_level);   // the planner's own bounds for a stated run and width
        range(c, "length", 1.0, std::max(1.0, W.x_m - 1.0)); range(c, "width", 0.5, 4.0); }
      add(s.part_id, stairName, "understood.part", "root", c, Vec{s.x_m + run / 2.0, s.y_m, lower->elevation_m + rise / 2.0});
    }

    // ---- the roof over the top storey: the understanding's roof part, or an assumed one (a storeyed envelope has a roof)
    nexa::planning::Roof roofToBuild; bool haveRoof = cp.roof.has_value(); std::string roofKey;
    if (haveRoof) { roofToBuild = *cp.roof; roofKey = roofToBuild.part_id; }
    else if (cp.roof_taken_away) {}   // the person took it away (2026-10-19): the top storey stands open
    else {
      roofToBuild.part_id = cp.levels.back().part_id + "/assumed roof"; roofKey = roofToBuild.part_id;
      plan.assumptions.push_back("a pitched roof was added over the top storey because a building envelope has one; the understanding named no roof (marked 'assumed')");
      // the roof is a piece here, not a part: no sentence names it yet, so none is offered (2026-10-22)
      plan.assumed.push_back(Json{{"about", ""}, {"about_name", cp.subject}, {"what", "roof"}, {"value", "pitched, over the " + cp.levels.back().name},
                                  {"why", "nothing in the answer is a roof, and a storey open to the sky is not built unless the person takes the roof away"},
                                  {"basis", "convention"}, {"source", ""}, {"change", ""}});
    }
    if (haveRoof || !cp.roof_taken_away) {
      const auto& R = roofToBuild;
      Json rc{{"bounding", {{"x", RX + 2 * R.overhang_m}, {"y", RY + 2 * R.overhang_m}, {"z", 1.0}}}, {"state", Json{{"pitch_deg", R.pitch_deg}}}};
      // a roof covers the top storey's plan and rises by its slope: none of its own measures is the roof's to set here
      if (haveRoof) {
        builtSize(rc, RX + 2 * R.overhang_m, RY + 2 * R.overhang_m, R.kind == "flat" ? R.thickness_m : (RX / 2.0 + R.overhang_m) * std::tan(R.pitch_deg * kPi / 180.0));
        setBy(rc, "length", "the floor plan under it", roofPlanBy);
        setBy(rc, "width", "the floor plan under it", roofPlanBy);
        setBy(rc, "height", R.kind == "flat" ? "its being flat" : "its slope", "");
      }
      add(roofKey, haveRoof ? cp.nameOf(R.part_id) : "roof (assumed)", haveRoof ? "understood.part" : "understood.piece", haveRoof ? "root" : cp.levels.back().part_id,
          rc, Vec{0, 0, topZ});
      const std::string tile = cp.materialOf(R.part_id, "tile");
      if (R.kind == "flat") {
        PlannedEntity e; e.key = roofKey + "/deck"; e.name = "roof deck"; e.semantic_type = "understood.piece"; e.parent_key = roofKey;
        e.components = Json{{"geometry", box(RX + 2 * R.overhang_m, RY + 2 * R.overhang_m, R.thickness_m)}, {"material", material(tile)}, {"state", Json::object()}, {"placement", placement(0, 0, R.thickness_m / 2.0)}};
        plan.entities.push_back(std::move(e));
      } else {
        const double half = RX / 2.0 + R.overhang_m, pitch = R.pitch_deg * kPi / 180.0;
        const double rise = half * std::tan(pitch), slope = half / std::cos(pitch);
        for (int side = -1; side <= 1; side += 2) {
          PlannedEntity e; e.key = roofKey + (side < 0 ? "/west slope" : "/east slope"); e.name = std::string(side < 0 ? "west" : "east") + " slope of the roof";
          e.semantic_type = "understood.piece"; e.parent_key = roofKey;
          e.components = Json{{"geometry", box(slope, RY + 2 * R.overhang_m, R.thickness_m)}, {"material", material(tile)}, {"state", Json::object()},
                              {"placement", placement(side * half / 2.0, 0.0, rise / 2.0, 0.0, side * R.pitch_deg, 0.0)}};
          plan.entities.push_back(std::move(e));
        }
        // gable ends: the two slopes leave open triangles at the ends; each is closed with stepped slats (a coarse
        // gable from boxes), keyed under the roof and in the walls' material. Every slat stays under both slopes: it is
        // as wide as the room under the roof's underside at its TOP, and no wider than the walls, so no corner stands
        // out through the tiles; and the slats are low (about 0.25 m), so the steps they leave under the slopes are
        // small. Until 2026-10-02 a slat was as wide as the triangle at its middle, and its upper corners stood up to
        // 0.2 m out of the roof: the rows of white dots in every picture of a pitched roof (test N7G1).
        const std::string gableMaterial = cladding.empty() ? "plaster" : cladding;
        const double under = R.thickness_m / (2.0 * std::cos(pitch));   // the underside lies this far below a slope's middle
        const int steps = rise > 0.05 ? std::clamp(static_cast<int>(std::ceil(rise / 0.25)), 6, 24) : 0;
        for (int end = -1; end <= 1; end += 2) {
          for (int k = 0; k < steps; ++k) {
            const double z0 = rise * k / steps, z1 = rise * (k + 1) / steps;
            const double width = 2.0 * std::min(RX / 2.0, half * (1.0 - (z1 + under) / rise));   // narrows towards the ridge
            if (width < 0.2) continue;
            PlannedEntity e; e.key = roofKey + (end < 0 ? "/south gable " : "/north gable ") + std::to_string(k + 1);
            e.name = std::string(end < 0 ? "south" : "north") + " gable, step " + std::to_string(k + 1); e.semantic_type = "understood.piece"; e.parent_key = roofKey;
            e.components = Json{{"geometry", box(width, 0.2, z1 - z0)}, {"material", material(gableMaterial)}, {"state", Json::object()},
                                {"placement", placement(0.0, end * (RY / 2.0 - 0.1), (z0 + z1) / 2.0)}};
            plan.entities.push_back(std::move(e));
          }
        }
        // ... and under each slope a board closes the steps the slats leave: turned with the slope, 1 cm under its
        // underside (so no face is shared), one step deep, from its foot at the ridge line to where its lower edge
        // meets the walls' top. The gable is then a clean triangle with no teeth along the roof's edge (2026-10-02: a
        // fine comb of step ends along the near verge in the pictures; test N7G3).
        const double step = steps > 0 ? rise / steps : 0.0, deep = step * std::cos(pitch) + 0.01;
        const double top = R.thickness_m / 2.0 + 0.01, middle = top + deep / 2.0, bottom = top + deep;   // below a slope's middle
        const double from = bottom * std::tan(pitch), to = (rise - bottom * std::cos(pitch)) / std::sin(pitch);   // along it, from the ridge
        if (steps > 0 && to > from + 0.2)
          for (int end = -1; end <= 1; end += 2)
            for (int side = -1; side <= 1; side += 2) {
              const double along = (from + to) / 2.0;
              PlannedEntity e; e.key = roofKey + (end < 0 ? "/south gable edge " : "/north gable edge ") + (side < 0 ? "west" : "east");
              e.name = std::string(end < 0 ? "south" : "north") + " gable, under the " + (side < 0 ? "west" : "east") + " slope";
              e.semantic_type = "understood.piece"; e.parent_key = roofKey;
              e.components = Json{{"geometry", box(to - from, 0.18, deep)}, {"material", material(gableMaterial)}, {"state", Json::object()},
                                  {"placement", placement(side * (along * std::cos(pitch) - middle * std::sin(pitch)), end * (RY / 2.0 - 0.1),
                                                          rise - along * std::sin(pitch) - middle * std::cos(pitch), 0.0, side * R.pitch_deg, 0.0)}};
              plan.entities.push_back(std::move(e));
            }
        // ... and the lower corners, between the lowest step's end and the wall line, under the slope near the eaves:
        // narrow upright pieces, each as tall as the roof's underside at its outer edge (so none stands out through the
        // tiles), from the walls' top up. Until 2026-10-03 a corner about 0.3 m wide stayed open at each lower end (the
        // owner's run of 21:44; test N7G4). Kept out of the walls below: they start at the walls' top.
        if (steps > 0) {
          auto undersideAt = [&](double x) { return (half - x) * std::tan(pitch) - under; };   // above the walls' top, at distance x from the middle
          const double z1 = rise / steps, lowestEnd = std::min(RX / 2.0, half * (1.0 - (z1 + under) / rise));
          const double gap = RX / 2.0 - lowestEnd;
          const int pieces = gap > 0.02 ? static_cast<int>(std::ceil(gap / 0.04)) : 0;
          // a thin board along the slope, 1 mm under its underside across the corner, as deep as it can be without going
          // below the walls' top at the wall line: it closes the last few centimetres under the tiles the steps leave
          const double skin = R.thickness_m / 2.0 + 0.001;   // below the slope's middle line, to the board's top face
          const double alongA = (lowestEnd + skin * std::sin(pitch)) / std::cos(pitch), alongB = (RX / 2.0 + skin * std::sin(pitch)) / std::cos(pitch);
          const double boardDeep = std::clamp((rise - alongB * std::sin(pitch) - 0.001) / std::cos(pitch) - skin, 0.0, 0.06);
          for (int end = -1; end <= 1; end += 2)
            for (int side = -1; side <= 1; side += 2) {
              const std::string cornerKey = roofKey + (end < 0 ? "/south gable corner " : "/north gable corner ") + (side < 0 ? "west " : "east ");
              const std::string cornerName = std::string(end < 0 ? "south" : "north") + " gable, " + (side < 0 ? "west" : "east") + " corner";
              for (int k = 0; k < pieces; ++k) {
                const double xa = lowestEnd + gap * k / pieces, xb = lowestEnd + gap * (k + 1) / pieces, tall = undersideAt(xb) - 0.005;
                if (tall < 0.01) continue;
                PlannedEntity e; e.key = cornerKey + std::to_string(k + 1); e.name = cornerName; e.semantic_type = "understood.piece"; e.parent_key = roofKey;
                e.components = Json{{"geometry", box(xb - xa, 0.2, tall)}, {"material", material(gableMaterial)}, {"state", Json::object()},
                                    {"placement", placement(side * (xa + xb) / 2.0, end * (RY / 2.0 - 0.1), tall / 2.0)}};
                plan.entities.push_back(std::move(e));
              }
              if (pieces > 0 && boardDeep >= 0.01) {
                const double alongC = (alongA + alongB) / 2.0, depthC = skin + boardDeep / 2.0;
                PlannedEntity e; e.key = cornerKey + "board"; e.name = cornerName; e.semantic_type = "understood.piece"; e.parent_key = roofKey;
                e.components = Json{{"geometry", box(alongB - alongA, 0.2, boardDeep)}, {"material", material(gableMaterial)}, {"state", Json::object()},
                                    {"placement", placement(side * (alongC * std::cos(pitch) - depthC * std::sin(pitch)), end * (RY / 2.0 - 0.1),
                                                            rise - alongC * std::sin(pitch) - depthC * std::cos(pitch), 0.0, side * R.pitch_deg, 0.0)}};
                plan.entities.push_back(std::move(e));
              }
            }
        }
      }
    }

    // ---- what stands on the roof (a chimney a person added "on the roof"): a block on the east slope with its foot in
    //      the roof, or on the deck of a flat roof; as big as the understanding says, else 0.6 m by 0.6 m and 1.5 m tall,
    //      a size this provider assumed and listed in the plan's assumptions. A counted part is one block per copy, keyed
    //      "<part>#2" and named "<name> 2" like the openings (2026-10-21: "add one more chimini on the roof" counted two
    //      and the roof stood with one). Each part's first block keeps the place it always had; the further copies take
    //      the next places in turn (roofPlace), and fitOnRoof has already refused or capped what has no place.
    {
      const auto& R = roofToBuild;
      const bool flat = R.kind == "flat";
      const double half = RX / 2.0 + R.overhang_m, rise = flat ? 0.0 : half * std::tan(R.pitch_deg * kPi / 180.0);
      std::vector<std::pair<std::string, int>> order;   // (part, copy) in the order they take places
      for (const auto& id : cp.on_roof) order.push_back({id, 0});
      for (const auto& id : cp.on_roof) for (int copy = 1; copy < cp.countOf(id); ++copy) order.push_back({id, copy});
      int k = 0;
      for (const auto& id : cp.on_roof)   // what nobody sized is sized by this provider, and said
        if (cp.statedOr(id, "length", -1.0, 0.1, 5.0) < 0.0 || cp.statedOr(id, "width", -1.0, 0.1, 5.0) < 0.0 || cp.statedOr(id, "height", -1.0, 0.1, 10.0) < 0.0)
          plan.assumed.push_back(Json{{"about", id}, {"about_name", cp.nameOf(id)}, {"what", "size"},
                                      {"value", storey_detail::num(cp.statedOr(id, "length", 0.6, 0.1, 5.0)) + " m by " + storey_detail::num(cp.statedOr(id, "width", 0.6, 0.1, 5.0)) + " m, " + storey_detail::num(cp.statedOr(id, "height", 1.5, 0.1, 10.0)) + " m tall"},
                                      {"why", "nobody said how big; NEXA's usual size for something standing on the roof when none is said"}, {"basis", "convention"}, {"source", ""},
                                      {"change", "make the " + cp.nameOf(id) + " 1 m wide"}});
      for (const auto& [id, copy] : order) {
        const double bl = cp.statedOr(id, "length", 0.6, 0.1, 5.0), bw = cp.statedOr(id, "width", 0.6, 0.1, 5.0), bh = cp.statedOr(id, "height", 1.5, 0.1, 10.0);
        const auto [x, y] = roofPlace(k++, flat, RX, RY);
        const double surface = flat ? R.thickness_m : rise * (1.0 - std::abs(x) / half) + R.thickness_m / 2.0;
        Json c{{"geometry", box(bl, bw, bh)}, {"material", material(cp.materialOf(id, "stone"))}, {"state", Json{{"stands_on", roofKey}}}};
        builtSize(c, bl, bw, bh);
        range(c, "length", 0.1, 5.0); range(c, "width", 0.1, 5.0); range(c, "height", 0.1, 10.0);
        add(copy == 0 ? id : id + "#" + std::to_string(copy + 1), copy == 0 ? cp.nameOf(id) : cp.nameOf(id) + " " + std::to_string(copy + 1), "understood.part", roofKey, c,
            Vec{x, y, topZ + surface + bh / 2.0 - (flat ? 0.0 : 0.3)});
      }
    }

    // ---- surfaces on their hosts and members under them: thin plates and rods keyed to the part, never loose blocks
    const double roofHalf = RX / 2.0 + roofToBuild.overhang_m, roofPitch = roofToBuild.pitch_deg * kPi / 180.0;
    const double roofRise = roofHalf * std::tan(roofPitch), roofSlope = roofHalf / std::cos(roofPitch);
    for (const auto& a : cp.layers) {
      const std::string mat = cp.materialOf(a.part_id, a.host_kind == "roof" ? "shingle" : a.host_kind == "walls" ? "render" : "timber");
      if (a.host_kind == "level") {
        const auto L = std::find_if(cp.levels.begin(), cp.levels.end(), [&](const nexa::planning::Level& l) { return l.part_id == a.host; });
        const nexa::planning::Level& level = L == cp.levels.end() ? cp.levels.front() : *L;
        const nexa::planning::Footprint F = cp.footprintOf(level.index);
        add(a.part_id, cp.nameOf(a.part_id), "understood.part", level.part_id,
            Json{{"geometry", box(F.x_m - 2 * 0.3, F.y_m - 2 * 0.3, 0.03)}, {"material", material(mat)}, {"state", Json{{"layer_on", level.part_id}}}}, Vec{0, 0, level.elevation_m + 0.015});
      } else if (a.host_kind == "roof") {
        add(a.part_id, cp.nameOf(a.part_id), "understood.part", roofKey, Json{{"bounding", {{"x", RX}, {"y", RY}, {"z", 0.2}}}, {"state", Json{{"layer_on", roofKey}}}}, Vec{0, 0, topZ});
        // laid on the roof, it takes the roof's shape as built: on a flat roof one flat plate, 1 cm above the deck
        // (2026-10-23, the owner's "make roof flat": the deck was flat, but what lay on it kept two slopes at the old
        // pitch, so the house still looked pitched)
        if (roofToBuild.kind == "flat") {
          PlannedEntity e; e.key = a.part_id + "/top"; e.name = cp.nameOf(a.part_id) + ", flat top"; e.semantic_type = "understood.piece"; e.parent_key = a.part_id;
          e.components = Json{{"geometry", box(RX + 2 * roofToBuild.overhang_m, RY + 2 * roofToBuild.overhang_m, 0.04)}, {"material", material(mat)}, {"state", Json::object()},
                              {"placement", placement(0.0, 0.0, roofToBuild.thickness_m + 0.03)}};
          plan.entities.push_back(std::move(e));
        } else
        for (int side = -1; side <= 1; side += 2) {
          PlannedEntity e; e.key = a.part_id + (side < 0 ? "/west" : "/east"); e.name = cp.nameOf(a.part_id) + (side < 0 ? ", west slope" : ", east slope"); e.semantic_type = "understood.piece"; e.parent_key = a.part_id;
          const double lift = (roofToBuild.thickness_m / 2.0 + 0.03) / std::cos(roofPitch);
          e.components = Json{{"geometry", box(roofSlope, RY + 2 * roofToBuild.overhang_m, 0.04)}, {"material", material(mat)}, {"state", Json::object()},
                              {"placement", placement(side * roofHalf / 2.0, 0.0, roofRise / 2.0 + lift, 0.0, side * roofToBuild.pitch_deg, 0.0)}};
          plan.entities.push_back(std::move(e));
        }
      } else {   // cladding: a thin plate outside every run, keyed under the surface part
        add(a.part_id, cp.nameOf(a.part_id), "understood.part", "root", Json{{"bounding", {{"x", X}, {"y", Y}, {"z", topZ}}}, {"state", Json{{"layer_on", "walls"}}}}, Vec{0, 0, 0});
        for (const auto& w : cp.walls) {
          if (openingsOf.count(w.id) && !openingsOf.at(w.id).empty()) continue;   // its pieces already wear the cladding
          const double dx = w.x1 - w.x0, dy = w.y1 - w.y0, len = std::hypot(dx, dy), yaw = std::atan2(dy, dx);
          const double nx = std::sin(yaw), ny = -std::cos(yaw);   // outward normal of a run drawn counter-clockwise
          const nexa::planning::Level& L = cp.levels[static_cast<std::size_t>(std::clamp(w.level, 0, static_cast<int>(cp.levels.size()) - 1))];
          PlannedEntity e; e.key = a.part_id + "/" + w.side + "_" + std::to_string(w.level); e.name = cp.nameOf(a.part_id) + ", " + w.side + " face, " + L.name;
          e.semantic_type = "understood.piece"; e.parent_key = a.part_id;
          const double off = w.thickness_m / 2.0 + 0.02;
          e.components = Json{{"geometry", box(len, 0.03, w.height_m - 0.05)}, {"material", material(mat)}, {"state", Json::object()},
                              {"placement", placement((w.x0 + w.x1) / 2.0 + nx * off, (w.y0 + w.y1) / 2.0 + ny * off, L.elevation_m + w.height_m / 2.0, 0.0, 0.0, yaw * 180.0 / kPi)}};
          plan.entities.push_back(std::move(e));
        }
      }
    }
    for (const auto& a : cp.members) {
      const std::string mat = cp.materialOf(a.part_id, "timber");
      if (a.host_kind == "roof") {
        add(a.part_id, cp.nameOf(a.part_id), "understood.part", roofKey, Json{{"bounding", {{"x", RX}, {"y", RY}, {"z", 0.3}}}, {"state", Json{{"member_under", roofKey}}}}, Vec{0, 0, topZ});
        const int n = std::max(2, static_cast<int>(RY / 2.0));
        // under a flat roof they lie flat: one across the plan under the deck each, 1 cm below it (the same rule as above)
        if (roofToBuild.kind == "flat")
          for (int k = 0; k < n; ++k) {
            PlannedEntity e; e.key = a.part_id + "/" + std::to_string(k + 1); e.name = cp.nameOf(a.part_id) + " " + std::to_string(k + 1); e.semantic_type = "understood.piece"; e.parent_key = a.part_id;
            e.components = Json{{"geometry", box(RX, 0.12, 0.2)}, {"material", material(mat)}, {"state", Json::object()},
                                {"placement", placement(0.0, -RY / 2.0 + RY * (k + 0.5) / n, -0.11)}};
            plan.entities.push_back(std::move(e));
          }
        else
        for (int k = 0; k < n; ++k) for (int side = -1; side <= 1; side += 2) {
          PlannedEntity e; e.key = a.part_id + "/" + std::to_string(k + 1) + (side < 0 ? "w" : "e"); e.name = cp.nameOf(a.part_id) + " " + std::to_string(k + 1); e.semantic_type = "understood.piece"; e.parent_key = a.part_id;
          const double y = -RY / 2.0 + RY * (k + 0.5) / n, drop = (roofToBuild.thickness_m / 2.0 + 0.1) / std::cos(roofPitch);
          e.components = Json{{"geometry", box(roofSlope * 0.95, 0.12, 0.2)}, {"material", material(mat)}, {"state", Json::object()},
                              {"placement", placement(side * roofHalf / 2.0, y, roofRise / 2.0 - drop, 0.0, side * roofToBuild.pitch_deg, 0.0)}};
          plan.entities.push_back(std::move(e));
        }
      } else {   // joists and beams under a storey's slab, across the footprint
        const auto L = std::find_if(cp.levels.begin(), cp.levels.end(), [&](const nexa::planning::Level& l) { return l.part_id == a.host; });
        const nexa::planning::Level& level = L == cp.levels.end() ? cp.levels.front() : *L;
        const nexa::planning::Footprint F = cp.footprintOf(level.index);
        add(a.part_id, cp.nameOf(a.part_id), "understood.part", level.part_id, Json{{"bounding", {{"x", F.x_m}, {"y", F.y_m}, {"z", 0.25}}}, {"state", Json{{"member_under", level.part_id}}}}, Vec{0, 0, level.elevation_m - slabT - 0.1});
        const int n = std::max(3, static_cast<int>(F.x_m / 1.2));
        for (int k = 0; k < n; ++k) {
          PlannedEntity e; e.key = a.part_id + "/" + std::to_string(k + 1); e.name = cp.nameOf(a.part_id) + " " + std::to_string(k + 1); e.semantic_type = "understood.piece"; e.parent_key = a.part_id;
          e.components = Json{{"geometry", box(0.1, F.y_m - 0.6, 0.2)}, {"material", material(mat)}, {"state", Json::object()}, {"placement", placement(-F.x_m / 2.0 + F.x_m * (k + 0.5) / n, 0.0, 0.0)}};
          plan.entities.push_back(std::move(e));
        }
      }
    }

    // ---- parts with no layout of their own: small blocks inside their storey, in a row
    std::map<int, int> slot;
    for (const auto& p : cp.placed) {
      const auto L = std::find_if(cp.levels.begin(), cp.levels.end(), [&](const nexa::planning::Level& l) { return l.index == p.level; });
      const nexa::planning::Level& level = L == cp.levels.end() ? cp.levels.front() : *L;
      const nexa::planning::Footprint F = cp.footprintOf(level.index);
      const double PX = F.x_m, PY = F.y_m;
      const int n = slot[level.index]++;
      const double x = -PX / 2.0 + 1.0 + (n % std::max(1, static_cast<int>(PX - 1.5))) * 1.0, y = -PY / 2.0 + 1.0 + (n / std::max(1, static_cast<int>(PX - 1.5))) * 1.0;
      Json c{{"geometry", box(0.3, 0.3, 0.3)}, {"material", material(cp.materialOf(p.part_id, "plain"))}, {"state", Json{{"placed_inside", true}}}};
      // a marker, not the part's size: nothing here lays it out, so no size said for it would change what is drawn
      builtSize(c, 0.3, 0.3, 0.3);
      for (const char* m : {"length", "width", "height"}) setBy(c, m, "a marker NEXA draws for a part it has no layout for yet", "");
      add(p.part_id, cp.nameOf(p.part_id), "understood.part", level.part_id, c,
          Vec{std::min(x, PX / 2.0 - 0.5), std::min(y, PY / 2.0 - 0.5), level.elevation_m + 0.2});
    }

    // ---- which storey each piece stands on, so a change can be said the way a person sees it ("the Walls on the First
    //      Floor"): a storey's own entity and everything under it, a storey's runs and everything under them, a room and
    //      everything under it. Carried in the plan only - the builder writes no unknown component into the world (N8 step 4).
    {
      std::map<std::string, std::string> storeyOf, parentOf;
      auto levelId = [&](int index) { return cp.levels[static_cast<std::size_t>(std::clamp(index, 0, static_cast<int>(cp.levels.size()) - 1))].part_id; };
      for (const auto& L : cp.levels) storeyOf[L.part_id] = L.part_id;
      for (const auto& w : cp.walls) storeyOf[w.id] = levelId(w.level);
      for (const auto& region : layout.regions) storeyOf[region.id] = levelId(region.level);
      for (const auto& e : plan.entities) parentOf[e.key] = e.parent_key;
      for (auto& e : plan.entities) {
        std::string k = e.key;
        for (int guard = 0; !k.empty() && guard < 64; ++guard) {
          const auto it = storeyOf.find(k);
          if (it != storeyOf.end()) { e.components["on_storey"] = it->second; break; }
          const auto p = parentOf.find(k);
          k = p == parentOf.end() ? std::string() : p->second;
        }
      }
    }

    plan.assumptions = cp.assumptions;
    for (const auto& a : assumedSlabs) plan.assumptions.push_back(a);
    {   // the planner's assumed values first (whole thing, storeys, parts), then what this raise step chose
      Json all = cp.assumed;
      for (const auto& a : plan.assumed) all.push_back(a);
      plan.assumed = all;
    }
    plan.limitations = cp.limitations;
    // storeys of different plan sizes (N8 step 2), said as they are: what this coarse envelope does not yet build
    for (std::size_t i = 1; i < cp.levels.size(); ++i) {
      const nexa::planning::Footprint lo = cp.footprintOf(cp.levels[i - 1].index), up = cp.footprintOf(cp.levels[i].index);
      if (up.x_m > lo.x_m + 1e-6 || up.y_m > lo.y_m + 1e-6)
        plan.limitations.push_back("'" + cp.levels[i].name + "' reaches past the walls of '" + cp.levels[i - 1].name + "' below it; nothing is built yet to hold up the part that reaches out");
      if (lo.x_m > up.x_m + 1e-6 || lo.y_m > up.y_m + 1e-6)
        plan.assumptions.push_back("the part of '" + cp.levels[i - 1].name + "' that reaches past '" + cp.levels[i].name + "' above it is covered by the slab of '" + cp.levels[i].name + "', as a flat terrace");
    }
    plan.assumptions.insert(plan.assumptions.begin(), "This is a coarse constructed envelope: slabs, wall runs with openings, stairs and a roof from the understanding's roles and relations. Nothing here was measured.");
    plan.timeline = Json{{"duration_s", 1.0}, {"states", Json::array({namedState("as understood", 0.0)})}};
    stampOrigins(plan, cp);
    r.ok = true; r.plan = std::move(plan);
    return r;
  }

  /**
   * What occupied spaces this understanding asks for, as data. Quantity is the part's own count, so "three bedrooms"
   * recorded as one part with count 3 comes out as three regions. The storey comes from the part's parent when that
   * parent is a storey, or from a storey that contains it; -1 leaves the choice to the layout, which records that it
   * chose rather than presenting it as something the person asked for. An area is used only when one was given.
   *
   * Nothing here names a kind of room. A space is a part with the role Space, whatever it happens to be called.
   */
  static std::vector<nexa::planning::RequestedSpace> spaceProgramme(const nexa::planning::PhysicalSystemPlan& system,
                                                                    const ConstructionPlan& cp) {
    std::vector<nexa::planning::RequestedSpace> programme;
    auto levelIndexOf = [&](const std::string& part_id) {
      for (const auto& l : cp.levels) if (l.part_id == part_id) return l.index;
      return -1;
    };
    for (const auto& p : system.parts) {
      if (p.role != nexa::planning::SemanticRole::Space) continue;
      nexa::planning::RequestedSpace want;
      want.part_id = p.id;
      want.name = p.name.empty() ? p.id : p.name;
      want.quantity = std::max(1, p.count);
      want.provenance = p.provenance;
      want.level = levelIndexOf(p.parent);
      if (want.level < 0)
        for (const auto& holder : system.sourcesOf(p.id, "contains")) { const int idx = levelIndexOf(holder); if (idx >= 0) { want.level = idx; break; } }
      double length = 0.0, width = 0.0;
      for (const auto& size : p.sizes) {
        if (size.measure == "length") length = size.si;
        else if (size.measure == "width") width = size.si;
      }
      if (length > 0.0 && width > 0.0) want.min_area_m2 = length * width;
      programme.push_back(want);
    }
    return programme;
  }

  /**
   * N3: every planned entity says where it came from. A part's own entity IS the semantic part, with the kind its
   * provenance earns; a copy ("windows#2") is that part too; anything keyed "<part>/..." is a piece this provider
   * GENERATED to realise that part; anything keyed with "/assumed " is a provider ASSUMPTION the understanding never
   * named (a door, windows, a roof), attributed to the part or storey it was added for. The root is what the person asked for.
   */
  static void stampOrigins(CreationPlan& plan, const ConstructionPlan& cp) {
    using nexa::world::OriginKind; using nexa::world::OriginRecord;
    for (auto& e : plan.entities) {
      OriginRecord o; o.provider_id = "storey-envelope"; o.provider_version = "3"; o.origin_id = o.provider_id + "/" + e.key;
      // a room's walls are keyed "layout/<room>#<n>/..." by the room layout: they are pieces of that room, never of a part
      // called "layout" (world evaluator, 2026-10-02); a wall between two rooms belongs to the first of them
      const std::string key = e.key.rfind("layout/", 0) == 0 ? e.key.substr(7) : e.key;
      const std::string base = key.substr(0, std::min(key.find('/'), key.find('|')));
      const std::string partId = base.substr(0, base.find('#'));
      if (e.key == "root") { o.kind = OriginKind::UserStated; o.semantic_entity_id = "root"; o.confidence = 1.0; }
      else if (e.key.find("/assumed ") != std::string::npos) {
        o.kind = OriginKind::ProviderAssumption; o.semantic_entity_id = partId;
        o.assumption_id = e.key.find("assumed roof") != std::string::npos ? "assumed-roof"
                        : e.key.find("assumed slab") != std::string::npos ? "assumed-slab" : "assumed-openings";
        o.confidence = OriginRecord::defaultConfidence(o.kind);
      } else if (e.key.find('/') == std::string::npos && cp.names.count(partId)) {
        const std::string prov = cp.provenance.count(partId) ? cp.provenance.at(partId) : "unknown";
        o.kind = OriginRecord::kindFromProvenance(prov); o.semantic_entity_id = partId; o.confidence = OriginRecord::defaultConfidence(o.kind, prov);
        if (cp.claim_ids.count(partId)) o.source_claim_ids.push_back(cp.claim_ids.at(partId));
      } else { o.kind = OriginKind::GeneratedPiece; o.semantic_entity_id = partId; o.confidence = OriginRecord::defaultConfidence(o.kind); }
      e.components["origin"] = o.toJson();
    }
  }

 private:
  struct Vec { double x = 0, y = 0, z = 0; };

  /** How many blocks stand on a roof, one to a place: a pitched roof's two slopes, three to a slope; a flat roof's three
   *  rows of three (2026-10-21). */
  static int roofPlaces(bool flat) { return flat ? 9 : 6; }
  /**
   * The k-th place on the roof, on the plan of the top storey (`rx` by `ry`): along the east slope first - the place a
   * single chimney has always had is the first - then the west slope; on a flat roof the middle row first, then the
   * west and the east rows. Beyond the places it starts again (fitOnRoof keeps the copies within them).
   */
  static std::pair<double, double> roofPlace(int k, bool flat, double rx, double ry) {
    const int row = k % 3, column = (k / 3) % (flat ? 3 : 2);
    const double x = flat ? (column == 0 ? 0.0 : column == 1 ? -rx / 4.0 : rx / 4.0) : (column == 0 ? rx / 4.0 : -rx / 4.0);
    return {x, -ry / 4.0 + row * (ry / 4.0)};
  }
  /**
   * The copies of what stands on the roof, kept within its places. A count a person gave beyond them is refused in plain
   * words (the change path then says how many fit); a count the model gave is built up to them, and the plan says how
   * many were left out. Each part's first block always stands, as it always has.
   */
  static void fitOnRoof(ConstructionPlan& cp) {
    if (cp.on_roof.empty()) return;
    const bool flat = cp.roof && cp.roof->kind == "flat";
    const int places = roofPlaces(flat);
    int asked = static_cast<int>(cp.on_roof.size());
    for (const auto& id : cp.on_roof) asked += cp.countOf(id) - 1;
    if (asked <= places) return;
    const std::string roofName = cp.roof ? "the " + cp.nameOf(cp.roof->part_id) : std::string("the roof");
    int room = std::max(0, places - static_cast<int>(cp.on_roof.size()));
    bool refused = false;
    for (const auto& id : cp.on_roof) {
      const int more = cp.countOf(id) - 1, given = std::min(more, room);
      room -= given;
      if (given == more) continue;
      const auto prov = cp.provenance.find(id);
      if (prov != cp.provenance.end() && prov->second == "user_stated") {
        if (!refused) cp.refusals.push_back(roofName + " has room for " + std::to_string(places) + " things standing on it, and " + std::to_string(asked) + " were asked for");
        refused = true;
        continue;
      }
      cp.counts[id] = given + 1;
      cp.limitations.push_back(std::to_string(given + 1) + " of the " + std::to_string(more + 1) + " " + cp.nameOf(id) + " stand on " + roofName + ": it has room for " + std::to_string(places) + " things");
    }
  }

  SpatialDefaults defaults_;
  std::shared_ptr<const nexa::planning::ILayoutProposer> proposer_;
  SolverOptions solver_;
};

}  // namespace nexa::creation::procedural
