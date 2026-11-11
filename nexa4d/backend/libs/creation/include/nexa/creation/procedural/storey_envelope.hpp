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
#include <set>
#include <string>
#include <vector>

#include "nexa/creation/procedural/quantities.hpp"
#include "nexa/creation/procedural/service_planner.hpp"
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
  explicit StoreyEnvelopeProvider(SpatialDefaults defaults = {}, SolverOptions solver = {}, std::shared_ptr<const nexa::planning::ILayoutProposer> proposer = nullptr,
                                  ServiceDefaults services = {})
      : defaults_(defaults), solver_(solver), proposer_(std::move(proposer)), services_(services) {}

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
    std::vector<nexa::planning::RequestedSpace> programme = spaceProgramme(system, cp);
    // what the model alone put inside other spaces is laid out beside them, and said (2026-10-30)
    if (const auto nested = nestedByTheModel(system, programme); !nested.empty()) {
      std::string list; for (std::size_t i = 0; i < nested.size() && i < 4; ++i) list += (i ? ", " : "") + nested[i].first + " (in " + nested[i].second + ")";
      if (nested.size() > 4) list += " and " + std::to_string(nested.size() - 4) + " more";
      cp.assume("", "rooms inside rooms", "laid out as rooms of their own, each off the corridor: " + list,
                "the answer put them inside other rooms; you did not ask for that, and no document NEXA has says they belong there",
                "convention", "");
    }
    // A room that is the answer's own name for a group of its rooms - named as its own system is, a system that holds other
    // rooms too, and named by the word for a room itself ("Interior Spaces") - is not one more room (2026-10-30, the
    // owner's second brief in the app: it was laid out beside the kitchen with a door, a light and a switch of its own).
    // Its rooms are laid out; it stands as a part with nothing of its own drawn (raise), and that is said.
    if (const auto groupedRooms = groupsOfRooms(system, programme); !groupedRooms.empty()) {
      std::string groupsSaid;
      for (const auto& group : groupedRooms) {
        const std::string& groupId = group.first;   // a name, not a structured binding: a lambda below captures it
        const std::string& members = group.second;
        programme.erase(std::remove_if(programme.begin(), programme.end(), [&](const nexa::planning::RequestedSpace& asked) { return asked.part_id == groupId; }), programme.end());
        cp.placed.erase(std::remove_if(cp.placed.begin(), cp.placed.end(), [&](const nexa::planning::PlacedInside& marker) { return marker.part_id == groupId; }), cp.placed.end());
        cp.groups.push_back(groupId);
        groupsSaid += (groupsSaid.empty() ? "" : "; ") + cp.nameOf(groupId) + " (" + members + ")";
      }
      cp.assume("", "rooms named as a group", "not laid out as rooms of their own: " + groupsSaid,
                "the answer gives each the name of the group that holds those rooms, and the rooms themselves are laid out", "convention", "");
    }
    // A room whose name is itself a storey below or above every floor built - a basement, an attic (their ordinals in
    // planning/vocabulary) - is not laid out as a room on one of those floors (2026-10-29, the owner's brief: the answer
    // listed a Basement as big as the whole plot among the rooms, and the layout refused the whole house for it). It
    // stays where the planner put it, a marker inside its floor, with the reason said: NEXA builds no storey below the
    // floors it builds, or inside the roof, yet. A room on a named floor ("First Floor Bedroom") is not one of these.
    {
      namespace voc = nexa::planning::vocabulary;
      std::optional<double> lowest, highest;
      for (const auto& L : cp.levels)
        if (const auto o = voc::storeyOrdinal(L.name)) { lowest = lowest ? std::min(*lowest, *o) : *o; highest = highest ? std::max(*highest, *o) : *o; }
      std::string notLaidOut;
      if (lowest && highest)
        programme.erase(std::remove_if(programme.begin(), programme.end(), [&](const nexa::planning::RequestedSpace& want) {
                          const auto o = voc::storeyOrdinal(voc::headWord(want.name));
                          if (!o || (*o >= *lowest && *o <= *highest)) return false;
                          const bool below = *o < *lowest;
                          for (auto& p : cp.placed)
                            if (p.part_id == want.part_id)
                              p.reason = below ? "named as a storey below the floors built; NEXA builds no storey below them yet"
                                               : "named as a storey above the floors built; NEXA builds no storey inside the roof yet";
                          notLaidOut += (notLaidOut.empty() ? "" : ", ") + want.name + (below ? " (below the floors built)" : " (above the floors built)");
                          return true;
                        }), programme.end());
      if (!notLaidOut.empty()) cp.limitations.push_back("not laid out as rooms: " + notLaidOut + "; NEXA builds no storey there yet, so each stands as a marker inside its floor");
    }
    nexa::planning::LayoutPlan layout;
    // Inside the home (2026-10-27): a place people live in has rooms. When the understanding names none, NEXA assumes
    // the usual ones for the storeys it has - pieces, never understood parts, said in the assumptions - and tries fewer
    // when the footprint cannot hold them. A room the person names replaces them by the path below.
    // The usual rooms are assumed when none of the rooms named is one to live, cook, wash or sleep in (the owner's home
    // of 2026-10-23 names a "Ceiling" as its only room, by the model's word); a named room is kept and laid out with them.
    // Only for a place people LIVE in, by the request's own words (home, house, family, ...) or by a named room to live,
    // cook, wash or sleep in. An office, a school or a workshop is a storeyed thing too, and gets no bedroom assumed
    // (review of 2026-10-27: the rule had no such check and would have put a kitchen in an office).
    // Only the PERSON's evidence counts for this default: their own words for the thing (request.words), or a room they
    // named themselves (provenance user_stated). A room the model named is laid out and fitted by its purpose, but it is
    // the model's proposal and never makes the thing a dwelling by itself (review of 2026-10-27).
    // Two different questions. (1) Is a room to live, cook, wash or sleep in already named, by anyone? Then the usual
    // rooms are not assumed on top of it (a model's kitchen is still the kitchen that is laid out). (2) Is the thing a
    // dwelling? Only the person's evidence answers that: their words, or such a room THEY named (provenance
    // user_stated). A model's word never makes it one.
    bool anyRoomLivedIn = false, personsRoomLivedIn = false;
    for (const auto& want : programme) {
      const std::string p = nexa::planning::vocabulary::roomPurposeOf(want.name + " " + want.part_id);
      if (p != "live" && p != "cook" && p != "wash" && p != "sleep") continue;
      anyRoomLivedIn = true;
      if (want.provenance == "user_stated") personsRoomLivedIn = true;
    }
    const bool wordsSayLivedIn = nexa::planning::vocabulary::placeToLiveIn(system.request.words);
    const bool livedIn = wordsSayLivedIn || personsRoomLivedIn;
    const std::vector<nexa::planning::RequestedSpace> named = programme;
    bool roomsAssumed = false;
    // why the rooms nobody sized take the share of their floor they do (layoutSpaces, vocabulary roomShareOf; 2026-11-07)
    const std::string shareWhy = "each takes its floor in proportion to the least area India's National Building Code 2016 (Part 4, clause 5.4) asks of its "
                                 "use - a room to live in 9.5 m2, another habitable room 7.5 m2, a kitchen 5.0 m2, a bath with a WC 2.8 m2, a WC 1.1 m2 - as "
                                 "weights, never as sizes it must have (NEXA-3's validation table, to be checked against the BIS text)";
    if (wordsSayLivedIn && !anyRoomLivedIn && services_.rooms_when_none_named) {
      for (int attempt = 0; attempt <= 2; ++attempt) {
        std::map<std::string, std::string> names; std::string words;
        std::vector<nexa::planning::RequestedSpace> assumed = assumedRooms(cp.levels, attempt, names, words);
        if (assumed.empty()) break;
        std::vector<nexa::planning::RequestedSpace> both = named; both.insert(both.end(), assumed.begin(), assumed.end());
        nexa::planning::LayoutPlan trial = layoutSpaces(both, cp.levels, cp.footprint, defaults_.wall_thickness_m, LayoutOptions{}, nullptr);
        if (!trial.complete()) continue;
        programme = both; layout = trial; roomsAssumed = true;
        for (const auto& [id, name] : names) cp.names[id] = name;
        // the rooms NEXA assumed carry their sizing in this one point (a point of its own made the account's longest point 674
        // characters, past the account's 600: mistake 201)
        cp.assume("", "rooms", (attempt == 0 ? std::string("the usual four below, two bedrooms and a bathroom per floor above") : words) + ", each sized by what it is for",
                  std::string(named.empty() ? "nobody said what rooms it has" : "none of the rooms named is one to live, cook, wash or sleep in") + "; " + shareWhy,
                  "convention", "add a kitchen");
        if (attempt > 0) cp.assumptions.push_back("the footprint cannot hold the usual rooms, so fewer were assumed: " + words);
        break;
      }
      if (!roomsAssumed) cp.limitations.push_back("the footprint is too small for any assumed room; the storeys stand open inside");
    } else if (!livedIn && programme.empty()) cp.limitations.push_back("no room is assumed: nothing in the request says people live in it");
    if (!programme.empty() && !roomsAssumed) {
      // Which floor each room stands on, where nobody said (2026-10-30, the owner's second brief: by an even spread in the
      // order the rooms were named, the duplex had its kitchen and living room upstairs). In a place people live in, NEXA's
      // convention, said as one: from the floor people enter upwards, the rooms they live, cook and work in first, then the
      // rest, the rooms they sleep in last; each floor takes its share in turn. A layout it cannot fit keeps the even spread.
      std::vector<nexa::planning::RequestedSpace> byUse = programme;
      std::string onFloors;
      if (livedIn && cp.levels.size() >= 2) onFloors = floorsByUse(byUse, cp);
      // two rooms asked to stand beside each other stand on one floor: the one the room they stand beside is on (checkpoint G)
      for (auto& w : byUse) if (!w.beside.empty()) for (const auto& o : byUse) if (o.part_id == w.beside && o.level >= 0 && w.level != o.level) w.level = o.level;
      bool usedByUse = false;
      if (!onFloors.empty()) {
        nexa::planning::LayoutPlan trial = layoutSpaces(byUse, cp.levels, cp.footprint, defaults_.wall_thickness_m, LayoutOptions{}, proposer_.get());
        if (trial.complete()) { layout = trial; programme = byUse; usedByUse = true; }
      }
      if (usedByUse) {
        std::string upstairs; for (const auto& w : byUse) if (w.level > 0 && w.inside_of.empty()) { upstairs = w.name; break; }
        cp.assume("", "which floor each room is on", onFloors, "nobody said which floor each room is on; NEXA puts the rooms people live, cook and wash in on the floor they enter, and the rooms they sleep in above",
                  "convention", upstairs.empty() ? std::string() : "put the " + upstairs + " on the " + cp.levels.front().name);
      }
      // a learned proposer, when the composition root gave one, proposes how each band is shared; the hard checks decide
      // (pre-N11 learning checkpoint L1); none by default
      if (!usedByUse) layout = layoutSpaces(programme, cp.levels, cp.footprint, defaults_.wall_thickness_m, LayoutOptions{}, proposer_.get());
      if (!layout.complete()) {
        nexa::planning::PlanResult r; r.error_code = "SPACES_NOT_LAID_OUT";
        std::string why; for (const auto& u : layout.unresolved) { if (!why.empty()) why += "; "; why += u; }
        r.detail = why.empty() ? "the spaces asked for could not be laid out" : why;
        return r;
      }
    }
    if (!programme.empty()) {
      // They have a layout now, so they are no longer parts "the plan could not lay out".
      cp.placed.erase(std::remove_if(cp.placed.begin(), cp.placed.end(), [&](const nexa::planning::PlacedInside& p) {
                        for (const auto& want : programme) if (want.part_id == p.part_id) return true;
                        return false;
                      }), cp.placed.end());
      // Partitions and doors join the envelope's own runs and openings, so one piece of machinery raises them all.
      cp.walls.insert(cp.walls.end(), layout.partitions.begin(), layout.partitions.end());
      cp.openings.insert(cp.openings.end(), layout.doors.begin(), layout.doors.end());
      for (const auto& a : layout.assumptions) cp.assumptions.push_back(a);
      // the rooms nobody sized share their floor by what each is for (layoutSpaces, vocabulary roomShareOf; 2026-11-07, the
      // owner's run of 17:15: every room as big as every other), said as NEXA's assumption with its source. No words to change
      // it are offered: a room's length alone does not size it yet (a size needs its length and its width), and saying a way
      // that does nothing would be a promise NEXA does not keep. Rooms NEXA assumed say it in their own point (above).
      std::size_t unsized = 0;
      for (const auto& want : programme) if (want.min_area_m2 <= 0.0 && want.provenance != "provider_assumption") ++unsized;
      if (unsized > 0)
        cp.assume("", "room sizes", std::to_string(unsized) + (unsized == 1 ? " kind of room" : " kinds of room") + " nobody sized share their floor by what each is for",
                  "nobody said how big they are; " + shareWhy,
                  "convention", std::string(), "NBC 2016 Part 4 cl. 5.4 least areas, as NEXA-3's validation table carries them (to be checked against the BIS text)");
    }
    // Inside the home (2026-10-27): what is in the rooms and what runs through the construction - fittings by what each
    // room is for, and water, drains and wiring routed from a source to every fitting. Pieces, said as assumptions.
    planServices(cp, layout, services_, livedIn);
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
      r.plan.limitations.push_back("space layout: rectilinear regions on horizontal storeys only - curved, open-plan and split-level spaces are not laid out, and a space is put inside another only where the person said so");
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
    // a member - beams, columns, joists, a frame laid along a storey - is not a floor slab either (2026-10-31, the live run
    // of 14:43: "structural beams and columns" was chosen to realise the Ground Floor and planned as its members too, and
    // the plan refused itself for the one key planned twice)
    for (const auto& m : cp.members) taken.insert(m.part_id);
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

    // What carries the lowest storey, when nothing the answer says carries it (2026-10-31, the live run of the owner's exact
    // example at 04:59: the answer said only that the Structure is attached to the Foundation, and NEXA asked "What carries
    // the Ground Floor?"). This provider raises the lowest storey on the foundation (the solver's foundation_below), so the
    // foundation carries the part that realises that storey - chosen above, or given by the answer - or the storey itself
    // when nothing realises it. A "supports" the answer states wins by being there. What else the foundation carries does not
    // matter (2026-11-04, the live run of the owner's own brief at 01:57: the Foundation carried a Basement, so the choice was
    // never made, the Ground Floor NEXA added stood related to nothing, and the house was refused with "What carries it?").
    if (!cp.foundation_part_id.empty() && !cp.levels.empty()) {
      const std::string lowest = cp.levels.front().part_id;
      std::string target = lowest;
      for (const auto& r : plan.relations) if (r.type == "realized_by" && r.from == lowest) target = r.to;
      for (const auto& r : out.relations) if (r.type == "realized_by" && r.from == lowest) target = r.to;
      const bool carried = std::any_of(plan.relations.begin(), plan.relations.end(), [&](const nexa::planning::SemanticRelation& r) { return r.type == "supports" && r.to == target; });
      if (!carried && target != cp.foundation_part_id && plan.part(target)) {
        nexa::planning::SemanticRelation onFoundation; onFoundation.from = cp.foundation_part_id; onFoundation.to = target; onFoundation.type = "supports";
        onFoundation.provenance = "provider_assumption"; onFoundation.source = me;
        onFoundation.note = "nothing in the answer carries the lowest storey; this provider raises it on the foundation";
        out.relations.push_back(onFoundation);
        nexa::planning::DesignDecision carry;
        carry.id = "structure.carries-lowest-storey/" + lowest; carry.provider_id = describe().provider_id; carry.provider_version = describe().version;
        carry.decision = "'" + plan.nameOf(cp.foundation_part_id) + "' carries '" + plan.nameOf(target) + "' (provisional)";
        carry.reason = "nothing in the answer says what carries '" + plan.nameOf(lowest) + "', and this provider raises the lowest storey on the foundation";
        carry.generation_revision = revision; carry.user_requested = false;
        out.decisions.push_back(carry);
      }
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
    // The occupied spaces the person's brief asks for, by kind and how many (2026-10-30, the owner's direction of 12:10:
    // gather, keep as relations, decide). The answer's spaces that answer to the kind by one of its names count; a number
    // that differs either way is a demand completion settles - too few are added, too many the model alone named are taken
    // out - each said with its reason. Any kind of space: the kinds and their names are the request's data.
    for (const auto& ask : g.request.spaces) {
      if (ask.count <= 0 || ask.names.empty()) continue;
      int have = 0;
      for (const auto& p : g.parts)
        if (p.role == nexa::planning::SemanticRole::Space && nexa::planning::vocabulary::holdsAny(p.name + " " + p.id, ask.names)) have += std::max(1, p.count);
      nexa::planning::CompletionDemand d;
      d.slot_id = "space:" + ask.kind;
      d.need = "the " + ask.kind + " the request asks for, and how many";
      d.basis = ask.basis;
      d.required = ask.count; d.represented = have;
      d.role = "space"; d.fills_with = ask.kind; d.names = ask.names;
      d.source_constraint_id = "request.brief.space/" + nexa::planning::vocabulary::slugify(ask.kind);
      out.push_back(d);
    }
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
    if (!g.request.levelRequirementIsResolved()) {
      // Rooms and no floor, with nothing said of floors (2026-10-29, the owner's brief): the planner required the storey
      // stack because rooms stand on a floor - the ontology says a storey contains spaces, so AT LEAST one. That it is ONE
      // is this provider's assumption, not the ontology's (the review of 2026-10-29), and the reason says so and how to
      // have more: NEXA cannot add a whole floor to a built thing yet, so a new request that says how many builds that
      // many. A count the person says replaces it; a count that contradicts itself is reported and never built to. The
      // same three conditions as the planner's requirement.
      if (levels == 0 && !g.request.level_count && g.request.level_conflict.empty() && !g.idsWithRole(nexa::planning::SemanticRole::Space).empty()
          && nexa::planning::vocabulary::placeToLiveIn(g.request.words)) {
        nexa::planning::CompletionDemand d;
        d.slot_id = "levels";
        d.need = "a floor for the rooms to stand on";
        d.basis = "nobody said how many floors, and rooms need at least one, so NEXA built one; to have more, ask for it anew saying how many floors";
        d.required = 1;
        d.represented = 0;
        d.role = "level";
        d.fills_with = "level";
        d.assumed = true;
        d.source_constraint_id = "provider.rooms-stand-on-a-floor";
        out.push_back(d);
      }
      return out;
    }
    const int want = *g.request.level_count;
    if (want <= 0) return out;
    nexa::planning::CompletionDemand d;
    d.slot_id = "levels";
    d.need = "the stacked heights the request asks for";
    d.basis = "NEXA provider policy: a storeyed thing is raised level by level, so each level the request asks for "
              "must be an identity of its own before anything can stand on it";
    // a number of floors a word of the brief means (2026-10-30: "duplex", as a source defines it) says where it came from
    if (!g.request.level_basis.empty()) d.basis = std::to_string(want) + " " + nexa::planning::vocabulary::plainRoleNoun("level", want != 1) + " from " + g.request.level_basis;
    d.required = want;
    d.represented = static_cast<int>(g.idsWithRole(nexa::planning::SemanticRole::Level).size());
    d.role = "level";
    d.fills_with = "level";
    d.names = g.request.named_level_ordinals;   // the person's own words win over any name this provider would choose
    d.source_constraint_id = g.request.level_basis.empty() ? "request.constraint.level_count" : "request.brief.level_count";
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
       "people live under it, so it is covered against the weather; a roof is the usual way", "roof", "structural_element", "", true, "", "level"},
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
                                         || p.role == SemanticRole::Equipment || p.id == foundation) continue; bool above = false; for (const auto& l : levels) if (g.related(p.id, "above", l) || g.related(l, "below", p.id)) above = true; if (above || voc::hasWord(p.name + " " + p.id, {"roof", "roofs", "roofing"})) { roof = p.id; break; } }   // "roofing" as the storey planner reads it (the live run of 2026-10-31 12:45 named the roof so)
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
      // the plate is the room's floor, finished by what the room is for (the second pass, 2026-10-28): oak where people
      // live or sleep, tile where they cook or wash; a material the understanding names for the room wins
      // a room with rooms inside it keeps the floor they leave it (2026-10-30); its plate is its whole plan, and theirs lie
      // on it, a centimetre higher, so each shows its own finish
      Json c{{"geometry", box(region.width_m(), region.depth_m(), 0.02)}, {"material", material(cp.materialOf(region.part_id, floorFinishOf(purposeOfRoom(cp, region.part_id, region.name))))},
             {"state", Json{{"space_on", level.part_id}, {"area_m2", layout.netArea(region)}, {"reached_through", region.access_wall_id}, {"adjacent", region.adjacent}}}};
      if (!region.inside.empty()) c["state"]["inside"] = region.inside;   // in that room and entered from it (2026-10-30)
      const double lift = region.inside.empty() ? 0.01 : 0.02;
      builtSize(c, region.width_m(), region.depth_m(), level.height_m);
      setBy(c, "height", "the floor it is on", level.part_id); sizeIsItsPlan(c);
      // relative to the level container, which stands at the level's elevation (add() works that out from the world
      // position; adding the elevation again once put every upper-storey room at twice its height)
      // a room NEXA assumed (inside the home, 2026-10-27) is a piece, named as one; a room the understanding names is the part
      const bool assumedRoom = region.part_id.rfind("assumed ", 0) == 0;
      c["detail"] = Json{{"layer", "room"}};
      add(region.id, assumedRoom ? region.name + " (assumed)" : region.name, assumedRoom ? "understood.piece" : "understood.part", level.part_id, c,
          Vec{(region.x0 + region.x1) / 2.0, (region.y0 + region.y1) / 2.0, level.elevation_m + lift});
    }

    // ---- wall parts (containers), their runs, and the openings in them
    std::vector<nexa::planning::Opening> assumedOpenings;
    // "no opening" means no EXTERIOR opening: a room's door through a partition (keyed "layout/...") is not a way into
    // the house or daylight for it (2026-10-27: with the rooms assumed, the room doors left the home with no front
    // door and no window)
    const bool anyExteriorOpening = std::any_of(cp.openings.begin(), cp.openings.end(), [](const nexa::planning::Opening& o) { return o.wall_id.rfind("layout/", 0) != 0; });
    if (!anyExteriorOpening && !cp.openings_taken_away) {
      // a building envelope has an entrance and windows; the understanding named none, so conventional ones are added
      // as ASSUMED pieces (keyed under the run, listed in the assumptions, never counted as understood parts). The
      // convention is the planner's own - a window on each side of each storey, a door on the front of the lowest - and
      // the openings are spread by the planner's own rule, so this sketch and the build that follows put the same
      // windows in the same places (2026-10-02: the sketch had two to a long side, the build one window in all).
      for (const auto& w : cp.walls) {
        if (w.side == "interior") continue;   // a room's partition gets no window to the outside (2026-10-27: it got one per partition)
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
      // the style's facade section (2026-11-05, reference 3): a piece of this run whose middle lies in one of its zones wears
      // the zone's material and stands proud of the face (outward is the run's local -y)
      auto zoneAt = [&](double x0, double x1, double z0, double z1) -> const nexa::planning::FacadeZone* {
        const double xm = (x0 + x1) / 2.0, zm = (z0 + z1) / 2.0;
        for (const auto& z : cp.facade_zones) if (z.wall_id == w.id && xm >= z.from_m - 1e-6 && xm <= z.to_m + 1e-6 && zm >= z.z0_m && zm <= z.z1_m) return &z;
        return nullptr;
      };
      const Json runOutward = Json::array({std::sin(yawDeg * kPi / 180.0), -std::cos(yawDeg * kPi / 180.0), 0.0});
      auto piece = [&](const std::string& suffix, double x0, double x1, double z0, double z1) {
        if (x1 - x0 <= 0.01 || z1 - z0 <= 0.01) return;
        const nexa::planning::FacadeZone* zone = zoneAt(x0, x1, z0, z1);
        const double proud = zone ? zone->proud_m : 0.0;
        PlannedEntity e; e.key = w.id + "/" + suffix; e.name = suffix + " of the " + w.side + " wall"; e.semantic_type = "understood.piece"; e.parent_key = w.id;
        e.components = Json{{"geometry", box(x1 - x0, w.thickness_m + proud, z1 - z0)}, {"material", material(zone ? zone->material : wallMaterial)}, {"state", Json::object()},
                            {"placement", placement((x0 + x1) / 2.0 - len / 2.0, -proud / 2.0, (z0 + z1) / 2.0 - w.height_m / 2.0)}};
        plan.entities.push_back(std::move(e));
      };
      // openings that share a stretch of the run stand in one column (2026-11-06, the facade section's small pane above its
      // tall panel): the sill lies under the lowest, a transom between stacked openings, the head above the highest, and
      // a jamb beside a narrower one, so no opening's head or sill covers another (the first pictures showed plain wall
      // where the two rows of glass stood)
      struct Column { double x0, x1; std::vector<const nexa::planning::Opening*> ops; };
      std::vector<Column> columns;
      for (const auto* o : list) {
        const double ox0 = std::clamp(o->offset_m, 0.0, len), ox1 = std::clamp(o->offset_m + o->width_m, 0.0, len);
        if (!columns.empty() && ox0 < columns.back().x1 - 1e-6) { columns.back().x0 = std::min(columns.back().x0, ox0); columns.back().x1 = std::max(columns.back().x1, ox1); columns.back().ops.push_back(o); }
        else columns.push_back({ox0, ox1, {o}});
      }
      for (auto& column : columns) {
       std::sort(column.ops.begin(), column.ops.end(), [](const nexa::planning::Opening* a, const nexa::planning::Opening* b) { return a->sill_m < b->sill_m; });
       const int kc = k + 1;
       piece("segment " + std::to_string(kc), cursor, column.x0, 0.0, w.height_m);
       double zc = 0.0; bool firstInColumn = true;
       for (const auto* o : column.ops) {
        const double x0 = std::clamp(o->offset_m, 0.0, len), x1 = std::clamp(o->offset_m + o->width_m, 0.0, len);
        const double z0 = std::clamp(o->sill_m, 0.0, w.height_m), z1 = std::clamp(o->sill_m + o->height_m, 0.0, w.height_m);
        ++k;
        piece((firstInColumn ? "sill " : "transom ") + std::to_string(k), column.x0, column.x1, zc, z0);
        piece("jamb " + std::to_string(k) + " left", column.x0, x0, z0, z1);
        piece("jamb " + std::to_string(k) + " right", x1, column.x1, z0, z1);
        firstInColumn = false; zc = std::max(zc, z1);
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
                            + (room.rfind("assumed ", 0) == 0 ? " (assumed)" : "")
               : cp.nameOf(o->part_id.substr(0, o->part_id.find('#')));
        if (!assumed && !roomDoor && o->part_id.find('#') != std::string::npos) p.name += " " + o->part_id.substr(o->part_id.find('#') + 1);
        // a door must read against its wall: walnut, never the wall's own wood; a window is glass
        const std::string panelMaterial = o->kind == "door" ? "walnut" : o->kind == "window" ? "glass" : "plain";
        // the section's glass stands back from the face in its reveal (2026-11-06, the owner's review: flush glass read flat);
        // outward is the run's local -y, so inward is +y
        const double recess = std::clamp(o->recess_m, 0.0, w.thickness_m * 0.35);
        p.components = Json{{"geometry", box(std::max(0.05, x1 - x0 - 0.05), w.thickness_m * 0.3, std::max(0.05, z1 - z0 - 0.05))}, {"material", material(cp.materialOf(p.key, panelMaterial))},
                            {"state", Json{{"kind", o->kind}, {"open_deg", 0.0}}}, {"placement", placement((x0 + x1) / 2.0 - len / 2.0, recess, (z0 + z1) / 2.0 - w.height_m / 2.0)}};
        // the size of the opening itself (the pane or leaf sits 5 cm inside it): how wide along its wall, how tall
        if (!assumed && !roomDoor) {
          builtSize(p.components, 0.0, x1 - x0, z1 - z0);
          // the planner takes 0.3-6 m wide and 0.3-5 m tall, and the run then keeps it inside its length and below its top
          range(p.components, "width", 0.3, std::min(6.0, len - 0.2)); range(p.components, "height", 0.3, std::min(5.0, w.height_m - o->sill_m - 0.1));
        }
        // the facade section's glass (2026-11-05): seen through in every view, so the lit room shows behind it as in the picture
        if (o->see_through) p.components["detail"] = Json{{"layer", "wall"}, {"outward", runOutward}, {"see_through", 1.0}};
        plan.entities.push_back(std::move(p));
        // its frame (2026-11-05, the owner's review: a leaf or a pane standing bare in a hole read as unfinished): a member
        // 60 mm wide up each side and across the top, and across the bottom of a window; a mullion between the two
        // shutters of a window wider than 0.9 m. As deep as the wall up to 100 mm (a door frame is usually about 100 by
        // 60 mm). Teak round a door and white round a window, unless a material was said for the opening. It stands in the
        // gap, deeper than the leaf or pane, so it covers their edges.
        if (x1 - x0 > 0.15 && z1 - z0 > 0.15) {
          const double fw = o->frame_width_m > 0.0 ? o->frame_width_m : 0.06, fd = std::min(w.thickness_m, 0.10);
          const bool isDoor = o->kind != "window";
          std::string frameMaterial = o->frame_material.empty() ? cp.materialOf(o->part_id, isDoor ? "teak" : "white") : o->frame_material;   // the facade section's dark frames (2026-11-05)
          if (frameMaterial.find("glass") != std::string::npos) frameMaterial = isDoor ? "teak" : "white";   // the pane is the glass, never its frame
          auto member = [&](const std::string& side, double ax0, double ax1, double az0, double az1) {
            if (ax1 - ax0 <= 0.01 || az1 - az0 <= 0.01) return;
            // a piece of its wall, built with it and named as the wall's other pieces are ("frame 1, left, of the south wall"):
            // the opening itself is the leaf or the pane, built last
            PlannedEntity e; e.key = w.id + "/frame " + std::to_string(k) + ", " + side; e.semantic_type = "understood.piece"; e.parent_key = w.id;
            e.name = "frame " + std::to_string(k) + ", " + side + ", of the " + w.side + " wall";
            e.components = Json{{"geometry", box(ax1 - ax0, fd, az1 - az0)}, {"material", material(frameMaterial)}, {"state", Json::object()},
                                {"placement", placement((ax0 + ax1) / 2.0 - len / 2.0, recess, (az0 + az1) / 2.0 - w.height_m / 2.0)}};
            plan.entities.push_back(std::move(e));
          };
          member("left", x0, x0 + fw, z0, z1);
          member("right", x1 - fw, x1, z0, z1);
          member("top", x0 + fw, x1 - fw, z1 - fw, z1);
          if (!isDoor) member("bottom", x0 + fw, x1 - fw, z0, z0 + fw);
          // the section's openings are one pane each, with a transom bar where the section says (2026-11-06); the usual
          // window wider than 0.9 m keeps its two shutters
          if (!isDoor && x1 - x0 > 0.9 && !o->keeps_place) member("middle", (x0 + x1) / 2.0 - 0.025, (x0 + x1) / 2.0 + 0.025, z0 + fw, z1 - fw);
          if (o->transom_m > fw && o->transom_m < z1 - z0 - fw) member("transom", x0 + fw, x1 - fw, z0 + o->transom_m - fw / 2.0, z0 + o->transom_m + fw / 2.0);
        }
       }
       piece("head " + std::to_string(kc), column.x0, column.x1, zc, w.height_m);
       cursor = column.x1;
      }
      piece("segment " + std::to_string(++k), cursor, len, 0.0, w.height_m);
    }
    // ---- the facade section's own pieces (2026-11-05, reference 3): the stone bay's top above the roof, the band between the
    //      floors, the cladding boards - boxes in plan coordinates, turned with their run, keyed under the wall part, each a
    //      piece of the outside wall for the view (its outward is the run's)
    for (const auto& fp : cp.facade_pieces) {
      Json c{{"geometry", box(fp.sx_m, fp.sy_m, fp.sz_m)}, {"material", material(fp.material)}, {"state", Json::object()}, {"placement", placement(0.0, 0.0, 0.0, 0.0, 0.0, fp.yaw_deg)},
             {"detail", Json{{"layer", "wall"}, {"outward", Json::array({fp.outward_x, fp.outward_y, 0.0})}}}};
      add(fp.key, fp.name, "understood.piece", fp.parent, c, Vec{fp.x_m, fp.y_m, fp.z_m});
    }

    // ---- stairs: a flight from one floor to the next, as it is climbed (2026-11-05, the owner's review: one sloped plank
    //      from floor to floor read as a ramp, and it rose through the floor above). The part is the flight's waist - the
    //      sloped slab every step stands on, along the line through the steps' inner corners - and its pieces are the steps
    //      and a handrail on each side that no wall stands beside. Risers of at most 190 mm (NBC 2016's limit for a
    //      residence, as reported); the treads share the run (the planner gives it the 250 mm treads need when it can). The
    //      floor above is not opened over it yet: its slab is one part of the plan (said in the limitations).
    for (const auto& s : cp.stairs) {
      const auto lower = std::find_if(cp.levels.begin(), cp.levels.end(), [&](const nexa::planning::Level& L) { return L.index == s.from_level; });
      const auto upper = std::find_if(cp.levels.begin(), cp.levels.end(), [&](const nexa::planning::Level& L) { return L.index == s.to_level; });
      if (lower == cp.levels.end() || upper == cp.levels.end()) continue;
      const double rise = upper->elevation_m - lower->elevation_m, run = std::max(0.5, s.run_m);
      const int risers = stairRisers(rise, defaults_.stair_max_riser_m);
      const double riser = rise / risers, tread = run / (risers - 1);
      // the waist: from the foot of the first riser to the foot of the last, one riser below the floor above, 0.15 m thick
      const double waistRise = rise - riser, waistT = 0.15;
      const double slope = std::atan2(waistRise, run), length = std::hypot(run, waistRise), pitchDeg = -slope * 180.0 / kPi;
      // a copy of a counted staircase ("staircase#2") is that part too, named as the window copies are
      const std::string base = s.part_id.substr(0, s.part_id.find('#'));
      const std::string stairName = cp.nameOf(base) + (s.part_id.find('#') == std::string::npos ? std::string() : " " + s.part_id.substr(s.part_id.find('#') + 1));
      const std::string stairMaterial = cp.materialOf(base, "wood");
      Json c{{"geometry", box(length, s.width_m, waistT)}, {"material", material(stairMaterial)},
             {"state", Json{{"rise_m", rise}, {"run_m", run}, {"risers", risers}, {"riser_m", riser}, {"tread_m", tread}}},
             {"placement", placement(0, 0, 0, 0, pitchDeg, 0)}};
      builtSize(c, run, s.width_m, rise);   // how far it runs along the floor, how wide; how high it climbs is the floors'
      setBy(c, "height", "the floors it joins", lower->part_id);
      { const nexa::planning::Footprint W = cp.footprintWithin(s.from_level, s.to_level);   // the planner's own bounds for a stated run and width
        range(c, "length", 1.0, std::max(1.0, W.x_m - 1.0)); range(c, "width", 0.5, 4.0); }
      // the waist's centre: its top surface runs through the steps' inner corners, (0, 0) to (run, rise - riser) from the foot
      const double cx = s.x_m + run / 2.0, cz = lower->elevation_m + waistRise / 2.0 - (waistT / 2.0) / std::cos(slope);
      add(s.part_id, stairName, "understood.part", "root", c, Vec{cx, s.y_m, cz});
      // its pieces are placed in its own tilted frame; turned back by its slope so each stands upright
      auto upright = [&](const std::string& suffix, const std::string& name, Json geom, const std::string& mat, double worldX, double worldY, double worldZ) {
        const double dx = worldX - cx, dz = worldZ - cz;
        const double lx = dx * std::cos(slope) + dz * std::sin(slope), lz = -dx * std::sin(slope) + dz * std::cos(slope);
        PlannedEntity e; e.key = s.part_id + "/" + suffix; e.name = stairName + ", " + name; e.semantic_type = "understood.piece"; e.parent_key = s.part_id;
        e.components = Json{{"geometry", std::move(geom)}, {"material", material(mat)}, {"state", Json::object()},
                            {"placement", placement(lx, worldY - s.y_m, lz, 0.0, -pitchDeg, 0.0)}};
        plan.entities.push_back(std::move(e));
      };
      // step k (1 .. risers - 1): its riser at (k - 1) treads from the foot, its tread k risers up; one riser tall, so its
      // lower corner rests in the waist
      for (int k = 1; k < risers; ++k)
        upright("step " + std::to_string(k), "step " + std::to_string(k), box(tread, s.width_m, riser), stairMaterial,
                s.x_m + (k - 0.5) * tread, s.y_m, lower->elevation_m + (k - 0.5) * riser);
      // a handrail 0.9 m above the line of the nosings (NBC 2016 as reported: 900 mm from the nosing), on posts at the
      // first and last step and about every metre between, on each side no wall stands beside. It ends 5 cm under the slab
      // of the floor above (2026-11-05, measured on the owner's house: its upper posts stood 0.7 m up through the floor of
      // the room above, which has no opening over the stair yet)
      const double railH = 0.9, nose0z = lower->elevation_m + riser, nose1xFull = s.x_m + (risers - 2) * tread, nose1zFull = lower->elevation_m + (risers - 1) * riser;
      const double railTop = upper->elevation_m - slabT - 0.05;
      const double reach = nose1zFull > nose0z ? std::clamp((railTop - railH - nose0z) / (nose1zFull - nose0z), 0.0, 1.0) : 1.0;
      const double nose1x = s.x_m + reach * (nose1xFull - s.x_m), nose1z = nose0z + reach * (nose1zFull - nose0z);
      const double railRun = nose1x - s.x_m, railRise = nose1z - nose0z;
      for (int side = -1; side <= 1; side += 2) {
        const double y = s.y_m + side * (s.width_m / 2.0 - 0.03);
        const bool walled = std::any_of(cp.walls.begin(), cp.walls.end(), [&](const nexa::planning::WallRun& w) {
          return w.level == s.from_level && std::fabs(w.y1 - w.y0) < 1e-6 && std::fabs(w.y0 - y) < w.thickness_m / 2.0 + 0.15 &&
                 std::max(std::min(w.x0, w.x1), s.x_m) < std::min(std::max(w.x0, w.x1), s.x_m + run);
        }) || std::any_of(layout.partitions.begin(), layout.partitions.end(), [&](const nexa::planning::WallRun& w) {
          return w.level == s.from_level && std::fabs(w.y1 - w.y0) < 1e-6 && std::fabs(w.y0 - y) < w.thickness_m / 2.0 + 0.15 &&
                 std::max(std::min(w.x0, w.x1), s.x_m) < std::min(std::max(w.x0, w.x1), s.x_m + run);
        });
        if (walled || railRun <= 0.1) continue;
        const std::string which = side < 0 ? "south" : "north";
        const double railLen = std::hypot(railRun, railRise), railPitch = -std::atan2(railRise, railRun) * 180.0 / kPi;
        {
          const double wx = s.x_m + railRun / 2.0, wz = nose0z + railRise / 2.0 + railH;
          const double dx = wx - cx, dz = wz - cz;
          PlannedEntity e; e.key = s.part_id + "/handrail, " + which; e.name = stairName + ", handrail on the " + which; e.semantic_type = "understood.piece"; e.parent_key = s.part_id;
          // the rail keeps its own slope: turned back by the waist's, then on by the line of the nosings
          e.components = Json{{"geometry", box(railLen, 0.05, 0.05)}, {"material", material("wood")}, {"state", Json::object()},
                              {"placement", placement(dx * std::cos(slope) + dz * std::sin(slope), y - s.y_m, -dx * std::sin(slope) + dz * std::cos(slope), 0.0, -pitchDeg + railPitch, 0.0)}};
          plan.entities.push_back(std::move(e));
        }
        const int posts = std::max(2, static_cast<int>(std::ceil(railRun / 1.0)) + 1);
        for (int i = 0; i < posts; ++i) {
          const double t = static_cast<double>(i) / (posts - 1);
          const double px = s.x_m + t * railRun, foot = nose0z + t * railRise;
          upright("post " + std::to_string(i + 1) + ", " + which, "post on the " + which, box(0.04, 0.04, railH), "wood", px, y, foot + railH / 2.0);
        }
      }
    }

    // ---- the roof over the top storey: the understanding's roof part, or an assumed one (a storeyed envelope has a roof)
    nexa::planning::Roof roofToBuild; bool haveRoof = cp.roof.has_value(); std::string roofKey;
    if (haveRoof) { roofToBuild = *cp.roof; roofKey = roofToBuild.part_id; }
    else if (cp.roof_taken_away) {}   // the person took it away (2026-10-19): the top storey stands open
    else {
      roofToBuild.part_id = cp.levels.back().part_id + "/assumed roof"; roofKey = roofToBuild.part_id;
      // the style the brief names decides the assumed roof's form too (2026-11-05): the same rule as the storey planner's
      // for a named roof, so a brief that says "modern" never gets a pitched roof by either path
      const nexa::planning::Style& assumedStyle = nexa::planning::styleOf(cp.style_id);
      if (!assumedStyle.usual() && assumedStyle.roof_kind == "flat") { roofToBuild.kind = "flat"; roofToBuild.pitch_deg = 0.0; roofToBuild.overhang_m = assumedStyle.roof_overhang_m; roofToBuild.thickness_m = assumedStyle.roof_thickness_m; if (!assumedStyle.roof_material.empty()) roofToBuild.material = assumedStyle.roof_material; }
      const std::string assumedForm = roofToBuild.kind == "flat" ? "flat" : "pitched";
      plan.assumptions.push_back("a " + assumedForm + " roof was added over the top storey because a building envelope has one; the understanding named no roof (marked 'assumed')");
      // the roof is a piece here, not a part: no sentence names it yet, so none is offered (2026-10-22)
      plan.assumed.push_back(Json{{"about", ""}, {"about_name", cp.subject}, {"what", "roof"}, {"value", assumedForm + ", over the " + cp.levels.back().name},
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
      const std::string tile = cp.materialOf(R.part_id, R.material);   // the roof's own material when the style names one (2026-11-06)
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
          if (w.side == "interior") continue;   // cladding is the outside face: a room's partition has none (2026-10-27: one key per interior run otherwise)
          if (openingsOf.count(w.id) && !openingsOf.at(w.id).empty()) continue;   // its pieces already wear the cladding
          const double dx = w.x1 - w.x0, dy = w.y1 - w.y0, len = std::hypot(dx, dy), yaw = std::atan2(dy, dx);
          const double nx = std::sin(yaw), ny = -std::cos(yaw);   // outward normal of a run drawn counter-clockwise
          const nexa::planning::Level& L = cp.levels[static_cast<std::size_t>(std::clamp(w.level, 0, static_cast<int>(cp.levels.size()) - 1))];
          PlannedEntity e; e.key = a.part_id + "/" + w.side + "_" + std::to_string(w.level); e.name = cp.nameOf(a.part_id) + ", " + w.side + " face, " + L.name;
          e.semantic_type = "understood.piece"; e.parent_key = a.part_id;
          const double off = w.thickness_m / 2.0 + 0.02;
          e.components = Json{{"geometry", box(len, 0.03, w.height_m - 0.05)}, {"material", material(mat)}, {"state", Json::object()},
                              {"placement", placement((w.x0 + w.x1) / 2.0 + nx * off, (w.y0 + w.y1) / 2.0 + ny * off, L.elevation_m + w.height_m / 2.0, 0.0, 0.0, yaw * 180.0 / kPi)},
                              {"detail", Json{{"layer", "wall"}, {"outward", Json::array({nx, ny, 0.0})}}}};   // the outside face of its run (second pass, 2026-10-28)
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
      // where it stands is one rule with the services planner's, which keeps the fittings clear of it (placedMarkerAt)
      const nexa::planning::PlanPoint at = placedMarkerAt(cp.footprintOf(level.index), slot[level.index]++, level.elevation_m);
      Json c{{"geometry", box(kPlacedMarkerM, kPlacedMarkerM, kPlacedMarkerM)}, {"material", material(cp.materialOf(p.part_id, "plain"))}, {"state", Json{{"placed_inside", true}}}};
      // a marker, not the part's size: nothing here lays it out, so no size said for it would change what is drawn
      builtSize(c, kPlacedMarkerM, kPlacedMarkerM, kPlacedMarkerM);
      for (const char* m : {"length", "width", "height"}) setBy(c, m, "a marker NEXA draws for a part it has no layout for yet", "");
      add(p.part_id, cp.nameOf(p.part_id), "understood.part", level.part_id, c, Vec{at.x, at.y, at.z});
    }

    // ---- a part that is the answer's own name for a group of its rooms (2026-10-30): an entity, so the part is there and
    //      can be found by its name, with nothing drawn of its own and no stand-in - its rooms are the regions above
    for (const auto& groupId : cp.groups)
      if (!worldOf.count(groupId) && !ownEntityElsewhere(groupId))
        add(groupId, cp.nameOf(groupId), "understood.part", "root", Json{{"stand_in", false}, {"state", Json{{"names_a_group", true}}}}, Vec{0, 0, 0});

    // ---- inside the home (2026-10-27): the systems that run through it, and what is fixed or placed in its rooms.
    //      A system is one container at the top ("Water supply (assumed)") with a straight piece per run under it, each
    //      knowing how far along its route it lies, so the view can show the flow. A fitting is a container at its
    //      place under its room (or its storey), with its pieces under it; a fan's blades carry the pivot they turn on.
    raiseServices(cp, layout, plan, add, worldOf, levelKey);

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

    // ---- the layer every drawn piece belongs to (inside the home, 2026-10-27; the second pass, 2026-10-28), read by
    //      the view. The envelope knows which way it looks out, so the view can tell a wall standing between the viewer
    //      and the rooms (drawn as glass) from one behind them (left solid, so every room has a back):
    //        wall       an exterior run and everything in it (segments, heads, sills, a door, a window), with `outward`,
    //                   the run's own: runs are drawn counter-clockwise, so it is (sin yaw, -cos yaw), as the cladding has it
    //        partition  a room's wall and its door: solid always
    //        roof       the deck, the slopes, a flat top, what covers it: looks up; a gable looks out of its end
    //        slab       a storey's slab: glass from either side, it lies between the viewer and a storey
    //        structure  stairs, members, what stands on the roof, markers: solid
    //      Rooms, fittings, people and services said their layer where they were made. Set here only where nothing
    //      above said otherwise.
    {
      std::set<std::string> structure;
      for (const auto& s : cp.stairs) structure.insert(s.part_id);
      for (const auto& m : cp.members) structure.insert(m.part_id);
      for (const auto& id : cp.on_roof) structure.insert(id);
      for (const auto& p : cp.placed) structure.insert(p.part_id);
      std::map<std::string, const nexa::planning::WallRun*> runOf;
      for (const auto& w : cp.walls) runOf[w.id] = &w;
      std::set<std::string> roofParts;
      if (!roofKey.empty()) roofParts.insert(roofKey);
      for (const auto& a : cp.layers) if (a.host_kind == "roof") roofParts.insert(a.part_id);
      std::set<std::string> slabKeys;
      if (!cp.foundation_part_id.empty()) slabKeys.insert(cp.foundation_part_id);   // the foundation is the lowest slab
      for (const auto& L : cp.levels) {
        if (L.realized_by.empty()) slabKeys.insert(L.part_id + "/assumed slab");
        else { slabKeys.insert(L.realized_by); slabKeys.insert(L.realized_by + "/" + L.name + " slab"); }
      }
      auto outwardOf = [](const nexa::planning::WallRun& w) {
        const double yaw = std::atan2(w.y1 - w.y0, w.x1 - w.x0);
        return Json::array({std::sin(yaw), -std::cos(yaw), 0.0});
      };
      for (auto& e : plan.entities) {
        if (!e.components.is_object() || !e.components.contains("geometry")) continue;
        if (e.components.contains("detail") && e.components.at("detail").is_object() && e.components.at("detail").contains("layer")) continue;
        const std::string base = e.key.substr(0, std::min(e.key.find('/'), e.key.find('#')));
        Json d;
        auto run = runOf.find(e.key);
        if (run == runOf.end()) run = runOf.find(e.parent_key);
        if (structure.count(base)) d = Json{{"layer", "structure"}};
        else if (run != runOf.end()) d = run->second->side == "interior" ? Json{{"layer", "partition"}} : Json{{"layer", "wall"}, {"outward", outwardOf(*run->second)}};
        else if (slabKeys.count(e.key)) d = Json{{"layer", "slab"}};
        else if (roofParts.count(base) || roofParts.count(e.parent_key)) {
          // the gables are the roof's end walls and look out of their end; the rest of the roof looks up
          Json out = Json::array({0.0, 0.0, 1.0});
          if (e.key.find("/south gable") != std::string::npos) out = Json::array({0.0, -1.0, 0.0});
          else if (e.key.find("/north gable") != std::string::npos) out = Json::array({0.0, 1.0, 0.0});
          d = Json{{"layer", "roof"}, {"outward", out}};
        }
        else d = Json{{"layer", "shell"}};
        e.components["detail"] = d;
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
    stampOrigins(plan, cp, layout);
    // what the house is made of, measured on this plan, for the price list of everything bought (2026-11-08)
    plan.quantities = quantitiesOf(cp, plan);
    r.ok = true; r.plan = std::move(plan);
    return r;
  }

  /**
   * What occupied spaces this understanding asks for, as data. Quantity is the part's own count, so "three bedrooms"
   * recorded as one part with count 3 comes out as three regions. The storey comes from the part's parent when that
   * parent is a storey, or from a storey that contains it; -1 leaves the choice to the layout, which records that it
   * chose rather than presenting it as something the person asked for. An area is used only when the person, a document
   * or NEXA's own working gave one (2026-10-29); a model's estimate is not a requirement.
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
      // Only a size the person, a document or NEXA's own working gave is an area the room must have; a model's estimate is
      // its proposal, never a requirement the layout refuses for (the review of 2026-10-29: the model's Basement, as big
      // as the whole plot, would have made the layout refuse the house). Such a room shares its floor like one nobody sized.
      double length = 0.0, width = 0.0;
      for (const auto& size : p.sizes) {
        if (ConstructionPlan::rankOf(size.provenance) < ConstructionPlan::rankOf("derived")) continue;
        if (size.measure == "length") length = size.si;
        else if (size.measure == "width") width = size.si;
      }
      if (length > 0.0 && width > 0.0) want.min_area_m2 = length * width;
      // Inside another space only where the PERSON said so (2026-10-30, the owner's direction of 12:10): their word is the
      // strongest evidence there is. A space the model alone put inside another (its parent, or its own "contains") is laid
      // out as a space of its own, and build() says so: nobody asked for it, and no document NEXA has says it belongs there.
      for (const auto& r : system.relations) {
        if (r.type != "contains" || r.to != p.id || r.provenance != "user_stated") continue;
        const nexa::planning::SemanticPart* host = system.part(r.from);
        if (!host || host->role != nexa::planning::SemanticRole::Space || host->id == p.id) continue;
        want.inside_of = host->id; want.inside_name = host->name.empty() ? host->id : host->name; want.inside_by = r.provenance;
        break;
      }
      programme.push_back(want);
    }
    // Two kinds of space the brief says stand beside each other (2026-10-31, checkpoint G): the first space answering to the
    // one stands beside the first answering to the other - both off the spine, neither inside another - so the layout keeps
    // them together. The kinds and their names are the request's data.
    for (const auto& t : system.request.together) {
      nexa::planning::RequestedSpace* first = nullptr; const nexa::planning::RequestedSpace* other = nullptr;
      for (auto& w : programme) if (!first && w.inside_of.empty() && nexa::planning::vocabulary::holdsAny(w.name + " " + w.part_id, t.a)) first = &w;
      for (const auto& w : programme) if (!other && first && &w != first && w.inside_of.empty() && nexa::planning::vocabulary::holdsAny(w.name + " " + w.part_id, t.b)) other = &w;
      if (first && other) first->beside = other->part_id;
    }
    return programme;
  }

  /**
   * Floors for the rooms nobody put on one, by what each is for (2026-10-30): from the floor people enter upwards, the
   * rooms to live, cook and work in first, then the rest, the rooms to sleep in last; each floor takes its share of the
   * rooms in turn, a room already on a floor counting towards that floor's share. A room inside another goes where its
   * host goes (the layout puts it there). NEXA's convention, not a document's. Returns the floors in words for the account
   * ("Ground Floor: Living Room, Kitchen; First Floor: Bedroom (3)"); empty when there was nothing to decide.
   */
  static std::string floorsByUse(std::vector<nexa::planning::RequestedSpace>& programme, const ConstructionPlan& cp) {
    namespace voc = nexa::planning::vocabulary;
    static const std::map<std::string, int> order = {{"live", 0}, {"cook", 1}, {"work", 2}, {"pass", 3}, {"store", 4}, {"wash", 5}, {"", 6}, {"sleep", 7}};
    const int floors = static_cast<int>(cp.levels.size());
    std::vector<std::size_t> open;
    std::vector<int> onFloor(static_cast<std::size_t>(std::max(0, floors)), 0);
    int total = 0;
    for (std::size_t i = 0; i < programme.size(); ++i) {
      const auto& w = programme[i];
      if (!w.inside_of.empty()) continue;
      total += std::max(1, w.quantity);
      if (w.level >= 0 && w.level < floors) onFloor[static_cast<std::size_t>(w.level)] += std::max(1, w.quantity);
      else open.push_back(i);
    }
    if (open.empty() || floors < 1) return {};
    auto rankOf = [&](const nexa::planning::RequestedSpace& w) { const auto it = order.find(voc::roomPurposeOf(w.name + " " + w.part_id)); return it == order.end() ? 6 : it->second; };
    std::stable_sort(open.begin(), open.end(), [&](std::size_t a, std::size_t b) { return rankOf(programme[a]) < rankOf(programme[b]); });
    const int share = (total + floors - 1) / floors;
    int f = 0;
    for (const std::size_t i : open) {
      // a kind is kept together on one floor ("Bedroom (3)"); it goes up a floor when it would pass this floor's share
      const int q = std::max(1, programme[i].quantity);
      while (f < floors - 1 && onFloor[static_cast<std::size_t>(f)] > 0 && onFloor[static_cast<std::size_t>(f)] + q > share) ++f;
      programme[i].level = f;
      onFloor[static_cast<std::size_t>(f)] += q;
    }
    std::string words;
    for (int k = 0; k < floors; ++k) {
      std::string here;
      for (const auto& w : programme) if (w.level == k && w.inside_of.empty()) here += (here.empty() ? "" : ", ") + w.name + (w.quantity > 1 ? " (" + std::to_string(w.quantity) + ")" : "");
      if (!here.empty()) words += (words.empty() ? "" : "; ") + cp.levels[static_cast<std::size_t>(k)].name + ": " + here;
    }
    return words;
  }

  /** The spaces the model put inside other spaces, which are laid out as spaces of their own (2026-10-30): each with the
   *  space it was put in, for the account. Empty when the answer nests none, or only where the person said so. */
  static std::vector<std::pair<std::string, std::string>> nestedByTheModel(const nexa::planning::PhysicalSystemPlan& system, const std::vector<nexa::planning::RequestedSpace>& programme) {
    std::vector<std::pair<std::string, std::string>> out;
    for (const auto& want : programme) {
      if (!want.inside_of.empty()) continue;
      const nexa::planning::SemanticPart* p = system.part(want.part_id);
      if (!p) continue;
      std::string host;
      if (const auto* parent = system.part(p->parent); parent && parent->role == nexa::planning::SemanticRole::Space) host = parent->name;
      for (const auto& r : system.relations)
        if (host.empty() && r.type == "contains" && r.to == p->id)
          if (const auto* h = system.part(r.from); h && h->role == nexa::planning::SemanticRole::Space && h->id != p->id) host = h->name;
      if (!host.empty()) out.push_back({want.name, host});
    }
    return out;
  }

  /** The rooms that are the answer's own name for a group of its rooms (2026-10-30): a room named as its own system is,
   *  by the word for a room itself, in a system that holds other rooms too; never one the person named or put inside
   *  another. Each with those rooms' names, for the account. Empty when the answer names no such group. */
  static std::vector<std::pair<std::string, std::string>> groupsOfRooms(const nexa::planning::PhysicalSystemPlan& system, const std::vector<nexa::planning::RequestedSpace>& programme) {
    namespace voc = nexa::planning::vocabulary;
    std::vector<std::pair<std::string, std::string>> out;
    for (const auto& want : programme) {
      if (!want.inside_of.empty() || want.provenance == "user_stated") continue;
      const nexa::planning::SemanticPart* p = system.part(want.part_id);
      if (!p || p->system.empty() || !voc::namesOnlyItsRole(p->name, nexa::planning::name(p->role))) continue;
      const auto own = std::find_if(system.systems.begin(), system.systems.end(), [&](const nexa::planning::SemanticSystem& s) { return s.id == p->system; });
      if (own == system.systems.end() || voc::wordsOf(own->name) != voc::wordsOf(p->name)) continue;
      std::string members;
      for (const auto& q : system.parts)
        if (q.id != p->id && q.system == p->system && q.role == p->role) members += (members.empty() ? "" : ", ") + (q.name.empty() ? q.id : q.name);
      if (!members.empty()) out.push_back({p->id, members});
    }
    return out;
  }

  /**
   * N3: every planned entity says where it came from. A part's own entity IS the semantic part, with the kind its
   * provenance earns; a copy ("windows#2") is that part too; anything keyed "<part>/..." is a piece this provider
   * GENERATED to realise that part; anything keyed with "/assumed " is a provider ASSUMPTION the understanding never
   * named (a door, windows, a roof), attributed to the part or storey it was added for. The root is what the person asked for.
   */
  static void stampOrigins(CreationPlan& plan, const ConstructionPlan& cp, const nexa::planning::LayoutPlan& layout = {}) {
    using nexa::world::OriginKind; using nexa::world::OriginRecord;
    for (auto& e : plan.entities) {
      OriginRecord o; o.provider_id = "storey-envelope"; o.provider_version = "3"; o.origin_id = o.provider_id + "/" + e.key;
      // a room's walls are keyed "layout/<room>#<n>/..." by the room layout: they are pieces of that room, never of a part
      // called "layout" (world evaluator, 2026-10-02); a wall between two rooms belongs to the first of them
      const std::string key = e.key.rfind("layout/", 0) == 0 ? e.key.substr(7) : e.key;
      const std::string base = key.substr(0, std::min(key.find('/'), key.find('|')));
      const std::string partId = base.substr(0, base.find('#'));
      // inside the home (2026-10-27): a system's container and its runs ("water_supply/3"), a fitting and its pieces
      // ("assumed kitchen#1/assumed sink/bowl"), an assumed room and what hangs under it ("assumed bedroom#1", its walls
      // and its door) are all this provider's ASSUMPTIONS, attributed to the room, storey or system they were made for
      // Each is attributed to a part that IS an entity, as every piece must be (the world evaluator's rule): the storey
      // it serves or stands on (a system's run: the storey the planner says it serves; a system's container: the lowest).
      // The ASSUMPTION is the container - the room, the system, the fitting - named "(assumed)"; what hangs under it
      // (a run, a blade, a partition) is a piece GENERATED for it, as a wall's segments are for the wall. The one
      // exception is an assumed room's door, an assumption in its own right and named so.
      const bool serviceKey = std::any_of(cp.services.begin(), cp.services.end(), [&](const nexa::planning::ServiceSystem& s) { return partId == "assumed " + s.id; });
      const nexa::planning::Fitting* fitting = nullptr;
      for (const auto& f : cp.fittings) if (e.key == f.id || e.key.rfind(f.id + "/", 0) == 0) { fitting = &f; break; }
      const nexa::planning::ServiceRun* run = nullptr;
      if (serviceKey && !fitting) for (const auto& r : cp.runs) if (r.id == e.key) { run = &r; break; }
      const bool roomKey = partId.rfind("assumed ", 0) == 0;
      auto levelOfIndex = [&](int index) { for (const auto& L : cp.levels) if (L.index == index) return L.part_id; return cp.levels.empty() ? std::string("root") : cp.levels.front().part_id; };
      if (e.key == "root") { o.kind = OriginKind::UserStated; o.semantic_entity_id = "root"; o.confidence = 1.0; }
      else if (serviceKey || fitting || roomKey) {
        const bool container = fitting ? e.key == fitting->id : serviceKey ? e.key == partId : (e.key == base || e.key == base + "/door");
        o.kind = container ? OriginKind::ProviderAssumption : OriginKind::GeneratedPiece;
        if (container) o.assumption_id = serviceKey ? "assumed-services" : fitting ? "assumed-fittings" : "assumed-rooms";
        if (fitting) o.semantic_entity_id = levelOfIndex(fitting->level);
        else if (run) o.semantic_entity_id = levelOfIndex(run->level);
        else if (serviceKey) o.semantic_entity_id = levelOfIndex(0);
        else { std::string level = levelOfIndex(0); for (const auto& r : layout.regions) if (r.id == base || r.part_id == partId) { level = levelOfIndex(r.level); break; } o.semantic_entity_id = level; }
        o.confidence = OriginRecord::defaultConfidence(o.kind);
      }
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

  /**
   * Inside the home (2026-10-27): the service systems and the fittings of a construction plan, as planned entities.
   * `add` is raise()'s own entity maker (world position in, placement relative to the parent out), so every piece here
   * is placed exactly as the envelope's are. A run is a box along its direction (a cylinder when it stands upright),
   * drawn no thinner than the planner's visible minimum, with its flow step in its `detail`; a fitting is a container at
   * its place with its pieces under it, in world-axis offsets (the container is never turned). A fan's blades carry
   * the pivot they turn on, so the view can turn them without the world knowing.
   */
  template <class Add>
  void raiseServices(const ConstructionPlan& cp, const nexa::planning::LayoutPlan& layout, CreationPlan& plan, Add& add,
                     std::map<std::string, Vec>& worldOf, const std::map<int, std::string>& levelKey) const {
    if (cp.fittings.empty() && cp.runs.empty()) return;
    // ---- the systems: one container each, its runs under it
    for (const auto& s : cp.services) {
      double x0 = 1e9, y0 = 1e9, z0 = 1e9, x1 = -1e9, y1 = -1e9, z1 = -1e9; int n = 0;
      for (const auto& r : cp.runs) {
        if (r.system_id != s.id) continue;
        for (const nexa::planning::PlanPoint* p : {&r.from, &r.to}) { x0 = std::min(x0, p->x); y0 = std::min(y0, p->y); z0 = std::min(z0, p->z); x1 = std::max(x1, p->x); y1 = std::max(y1, p->y); z1 = std::max(z1, p->z); }
        ++n;
      }
      if (n == 0) continue;
      // a stand-in box while it is built, retired once its runs exist (as the walls' container is): an entity born
      // without one cannot have it retired, and the geometry stage then failed on it (the chain of 2026-10-27 13:34)
      Json c{{"bounding", {{"x", std::max(0.5, x1 - x0)}, {"y", std::max(0.5, y1 - y0)}, {"z", std::max(0.5, z1 - z0)}}},
             {"state", Json{{"medium", s.medium}, {"carrier", s.carrier}, {"main_bore_m", s.main_bore_m}, {"branch_bore_m", s.branch_bore_m}, {"source", s.source}, {"pieces", n}}}};
      const std::string systemKey = "assumed " + s.id;   // never a part's own id: the model may name a part "electricity"
      add(systemKey, s.name + " (assumed)", "understood.piece", "root", c, Vec{0, 0, 0});
      int k = 0;
      for (const auto& r : cp.runs) {
        if (r.system_id != s.id) continue;
        ++k;
        const double b = std::max(r.bore_m, services_.drawn_bore_min_m);
        const double dx = r.to.x - r.from.x, dy = r.to.y - r.from.y, dz = r.to.z - r.from.z;
        const double L = std::sqrt(dx * dx + dy * dy + dz * dz);
        Json geom, place;
        if (std::fabs(dx) < 1e-6 && std::fabs(dy) < 1e-6) { geom = cylinder(b / 2.0, L + b); place = placement(0, 0, 0); }                                  // upright
        else if (std::fabs(dy) < 1e-6) { geom = box(L + b, b, b); place = placement(0, 0, 0, 0.0, -std::atan2(dz, dx) * 180.0 / kPi, 0.0); }         // along x, tilted when it falls
        else if (std::fabs(dx) < 1e-6) { geom = box(b, L + b, b); place = placement(0, 0, 0, std::atan2(dz, dy) * 180.0 / kPi, 0.0, 0.0); }          // along y, tilted when it falls
        else { geom = box(L + b, b, b); place = placement(0, 0, 0, 0.0, 0.0, std::atan2(dy, dx) * 180.0 / kPi); }
        // the bore NEXA planned is in the name; the piece is drawn no thinner than the visible minimum (a schematic, said so in the limitations)
        const std::string name = s.name + " " + (s.carrier == "cable" ? "cable" : "pipe") + " " + std::to_string(k) + " (" + storey_detail::num(r.bore_m * 1000.0) + " mm)" + (r.where.empty() ? std::string() : ", " + r.where);
        Json comp{{"geometry", geom}, {"material", material(s.material)}, {"state", Json{{"bore_m", r.bore_m}, {"drawn_m", b}, {"feeds", r.feeds}}}, {"placement", place},
                  {"detail", Json{{"layer", "service"}, {"system", s.id}, {"flow_step", r.step_m}, {"flow_length", L}}}, {"construction_hint", Json{{"phase", "services"}}}};
        // the storey it serves, so a change says "the First Floor (6 pieces)" when its riser lengthens
        if (const auto lk = levelKey.find(r.level); lk != levelKey.end()) comp["on_storey"] = lk->second;
        add(r.id, name, "understood.piece", systemKey, comp, Vec{(r.from.x + r.to.x) / 2.0, (r.from.y + r.to.y) / 2.0, (r.from.z + r.to.z) / 2.0});
      }
    }
    // ---- the fittings: a container at its place, its pieces under it in world-axis offsets
    for (const auto& f : cp.fittings) {
      std::string parent;
      const std::string head = f.id.substr(0, f.id.find('/'));
      if (!f.room_id.empty() && worldOf.count(f.room_id)) parent = f.room_id;
      else if (worldOf.count(head) && std::any_of(cp.services.begin(), cp.services.end(), [&](const nexa::planning::ServiceSystem& s) { return "assumed " + s.id == head; })) parent = head;
      else { const auto L = levelKey.find(f.level); parent = L != levelKey.end() && worldOf.count(L->second) ? L->second : std::string("root"); }
      const Vec at{f.at.x, f.at.y, f.at.z};
      // the way to the nearest wall of its room, for what stands against a wall (a sofa's back, a cistern, a pillow)
      double wx = 0.0, wy = -1.0;
      bool inRoom = false; double rx0 = 0.0, ry0 = 0.0, rx1 = 0.0, ry1 = 0.0;
      if (!f.room_id.empty())
        for (const auto& region : layout.regions) {
          if (region.id != f.room_id) continue;
          inRoom = true; rx0 = region.x0; ry0 = region.y0; rx1 = region.x1; ry1 = region.y1;
          const double left = f.at.x - region.x0, right = region.x1 - f.at.x, front = f.at.y - region.y0, back = region.y1 - f.at.y;
          const double least = std::min({left, right, front, back});
          if (least == left) { wx = -1.0; wy = 0.0; } else if (least == right) { wx = 1.0; wy = 0.0; } else if (least == front) { wx = 0.0; wy = -1.0; } else { wx = 0.0; wy = 1.0; }
          break;
        }
      const bool turned = std::fabs(f.yaw_deg) > 1e-6;
      const double ex = (turned ? f.width_m : f.length_m) / 2.0, ey = (turned ? f.length_m : f.width_m) / 2.0;   // half extents on the plan's axes
      const double toWall = std::fabs(wx) > 0.0 ? ex : ey;
      // the way from its middle to the wall a piece of furniture stands against, on one of its OWN axes: `ofLength` for an
      // end of its longer side (a bed's head, a WC's cistern), otherwise for a longer side (a sofa's back, a counter's
      // back) - of the two, the one nearer a wall of its room (2026-11-05: once a piece has moved clear of a door, the
      // nearest wall of its room need not be the one it stands against, and a back on the nearest wall then stood at an end)
      auto againstWall = [&](bool ofLength, double& ax, double& ay) {
        const bool onX = ofLength ? ex >= ey : ex < ey;
        ax = 0.0; ay = 0.0;
        if (onX) ax = inRoom && f.at.x - rx0 > rx1 - f.at.x ? 1.0 : -1.0;
        else ay = inRoom && f.at.y - ry0 > ry1 - f.at.y ? 1.0 : -1.0;
      };
      Json c{{"bounding", {{"x", f.length_m}, {"y", f.width_m}, {"z", f.height_m}}},
             {"state", Json{{"kind", f.kind}, {"mount", f.mount}, {"basis", f.basis}, {"source", f.source_note}, {"served_by", f.systems}}}};
      add(f.id, f.name + " (assumed)", "understood.piece", parent, c, at);
      const Json detail{{"layer", f.kind == "person" ? "person" : "fitting"}};
      auto piece = [&](const std::string& suffix, Json geom, const char* mat, double ox, double oy, double oz, double yaw = 0.0, Json extraDetail = Json()) {
        PlannedEntity e; e.key = f.id + "/" + suffix; e.name = f.name + (suffix == "body" ? std::string() : ", " + suffix); e.semantic_type = "understood.piece"; e.parent_key = f.id;
        Json d = detail; if (extraDetail.is_object()) for (auto it = extraDetail.begin(); it != extraDetail.end(); ++it) d[it.key()] = it.value();
        e.components = Json{{"geometry", std::move(geom)}, {"material", material(mat)}, {"state", Json::object()}, {"placement", placement(ox, oy, oz, 0.0, 0.0, yaw)}, {"detail", d}};
        // a fitting comes with the finish; the chamber is part of the drains, laid in the ground with them
        e.components["construction_hint"] = Json{{"phase", f.kind == "chamber" ? "services" : "fit_out"}};
        plan.entities.push_back(std::move(e));
      };
      const double l = f.length_m, w = f.width_m, h = f.height_m, yaw = f.yaw_deg;
      if (f.kind == "fan") {
        const double drop = h;
        piece("rod", cylinder(0.015, std::max(0.05, drop - 0.06)), "metal", 0, 0, 0.06 + std::max(0.05, drop - 0.06) / 2.0);
        piece("hub", cylinder(0.09, 0.12), "metal", 0, 0, 0);
        for (int i = 0; i < 3; ++i) {
          const double a = i * 120.0, rad = a * kPi / 180.0;
          piece("blade " + std::to_string(i + 1), box(l / 2.0 - 0.10, 0.10, 0.012), "metal", std::cos(rad) * (l / 4.0 + 0.06), std::sin(rad) * (l / 4.0 + 0.06), -0.04, a,
                Json{{"spin_deg_per_s", 200.0}, {"spin_pivot", Json::array({f.at.x, f.at.y, f.at.z})}});
        }
      } else if (f.kind == "sink") {
        // a counter as it is built (2026-11-05, the owner's review: one block read as a box): a plinth set 5 cm back from the
        // front for the feet, the cupboards on it, a 4 cm stone worktop reaching 2 cm past their front, and the sink's bowl
        // set into the worktop (a box standing on it read as a crate)
        double bx = 0.0, by = 0.0; againstWall(false, bx, by);
        const bool backOnX = std::fabs(bx) > 0.0;   // its back faces along x: its length runs along y
        const double depth = 2.0 * (backOnX ? ex : ey), length = 2.0 * (backOnX ? ey : ex);
        const double plinth = 0.10, top = 0.04;
        piece("plinth", box(backOnX ? depth - 0.05 : length, backOnX ? length : depth - 0.05, plinth), "wood", bx * 0.025, by * 0.025, -h / 2.0 + plinth / 2.0);
        piece("counter", box(backOnX ? depth : length, backOnX ? length : depth, h - plinth - top), "wood", 0, 0, (plinth - top) / 2.0);
        piece("worktop", box(backOnX ? depth + 0.02 : length, backOnX ? length : depth + 0.02, top), "stone", -bx * 0.01, -by * 0.01, h / 2.0 - top / 2.0);
        piece("bowl", box(backOnX ? 0.40 : 0.50, backOnX ? 0.50 : 0.40, 0.02), "steel", 0, 0, h / 2.0);
        piece("tap", cylinder(0.012, 0.25), "steel", bx * 0.22, by * 0.22, h / 2.0 + 0.125);
      } else if (f.kind == "basin") {
        piece("bowl", box(l, w, 0.15), "white", 0, 0, h / 2.0 - 0.075, yaw);
        piece("pedestal", box(0.20, 0.20, h - 0.15), "white", 0, 0, -0.075, yaw);
        piece("tap", cylinder(0.012, 0.20), "steel", wx * 0.18, wy * 0.18, h / 2.0 + 0.10);
      } else if (f.kind == "wc") {
        piece("pan", box(l, w, h), "white", 0, 0, 0, yaw);
        // the cistern at the end of the pan against its wall (2026-11-05: on its own axis, as the bed's head)
        double cx = 0.0, cy = 0.0; againstWall(true, cx, cy);
        const double half = std::fabs(cx) > 0.0 ? ex : ey, across = 2.0 * (std::fabs(cx) > 0.0 ? ey : ex);
        piece("cistern", box(std::fabs(cx) > 0.0 ? 0.18 : across, std::fabs(cx) > 0.0 ? across : 0.18, 0.40), "white", cx * (half - 0.09), cy * (half - 0.09), h);
      } else if (f.kind == "shower") {
        piece("tray", box(l, w, h), "white", 0, 0, 0, yaw);
        piece("head", box(0.12, 0.12, 0.06), "steel", wx * (toWall - 0.06), wy * (toWall - 0.06), 1.90);
      } else if (f.kind == "bed") {
        piece("base", box(l, w, 0.35), "wood", 0, 0, -0.075, yaw);
        piece("mattress", box(l - 0.1, w - 0.1, 0.20), "linen", 0, 0, 0.20, yaw);
        // its head against a wall, at an end of its length: a headboard from the floor to 1.0 m, and a pillow for each
        // sleeper - two side by side on a bed 1.2 m or wider (2026-11-05, the owner's review: one small pillow on a double
        // bed). The furniture guides give a headboard 1.0 to 1.2 m from the floor and a pillow about 650 by 420 mm.
        double hx = 0.0, hy = 0.0; againstWall(true, hx, hy);
        const bool headOnX = std::fabs(hx) > 0.0;
        const double half = headOnX ? ex : ey, across = 2.0 * (headOnX ? ey : ex);   // half its length; its width
        const double foot = -0.25;   // the base's underside, on the floor (the base is 0.35 m tall, 0.075 m below the middle)
        piece("headboard", box(headOnX ? 0.06 : across, headOnX ? across : 0.06, 1.0), "wood", hx * (half - 0.03), hy * (half - 0.03), foot + 0.5);
        const double mattressHalf = across / 2.0 - 0.05;
        const int sleepers = across >= 1.2 ? 2 : 1;
        const double pillowW = sleepers == 2 ? std::min(0.65, mattressHalf - 0.02) : std::min(0.65, 2.0 * mattressHalf - 0.04);
        for (int k = 0; k < sleepers; ++k) {
          const double side = sleepers == 1 ? 0.0 : (k == 0 ? -0.5 : 0.5) * mattressHalf;   // across the bed
          piece(sleepers == 1 ? std::string("pillow") : "pillow " + std::to_string(k + 1), box(headOnX ? 0.42 : pillowW, headOnX ? pillowW : 0.42, 0.12), "white",
                hx * (half - 0.30) + (headOnX ? 0.0 : side), hy * (half - 0.30) + (headOnX ? side : 0.0), 0.36);
        }
      } else if (f.kind == "sofa") {
        // its back against a wall along its length, and an arm at each end (2026-11-05, the owner's review: a seat and a back
        // read as a bench): arms 15 cm wide and 0.62 m from the floor - the low end of the 0.61 to 0.81 m the furniture
        // guides give - and the seat, 0.45 m high, between them
        double bx = 0.0, by = 0.0; againstWall(false, bx, by);
        const bool backOnX = std::fabs(bx) > 0.0;   // its back faces along x: its length runs along y
        const double depth = 2.0 * (backOnX ? ex : ey), length = 2.0 * (backOnX ? ey : ex);
        const double armW = 0.15, armH = 0.62, backT = 0.25, foot = -h / 2.0;
        const double inner = std::max(0.3, length - 2.0 * armW);
        piece("seat", box(backOnX ? depth : inner, backOnX ? inner : depth, 0.45), "cloth", 0, 0, foot + 0.225);
        piece("back", box(backOnX ? backT : length, backOnX ? length : backT, h), "cloth", bx * (depth / 2.0 - backT / 2.0), by * (depth / 2.0 - backT / 2.0), 0.0);
        for (int end = -1; end <= 1; end += 2) {
          const double along = end * (length / 2.0 - armW / 2.0);
          piece(end < 0 ? "arm 1" : "arm 2", box(backOnX ? depth : armW, backOnX ? armW : depth, armH), "cloth", backOnX ? 0.0 : along, backOnX ? along : 0.0, foot + armH / 2.0);
        }
      } else if (f.kind == "table" || f.kind == "desk") {
        piece("top", box(l, w, 0.05), "wood", 0, 0, h / 2.0 - 0.025, yaw);
        int leg = 0;
        for (int sx = -1; sx <= 1; sx += 2) for (int sy = -1; sy <= 1; sy += 2) piece("leg " + std::to_string(++leg), box(0.06, 0.06, h - 0.05), "wood", sx * (ex - 0.08), sy * (ey - 0.08), -0.025);
      } else if (f.kind == "person") {
        piece("legs", box(0.36, 0.22, 0.80), "cloth", 0, 0, 0.40, yaw);
        piece("body", box(0.44, 0.24, 0.62), "linen", 0, 0, 1.11, yaw);
        piece("head", Json{{"primitive", "sphere"}, {"radius", 0.11}}, "skin", 0, 0, h - 0.11);
      } else if (f.kind == "chamber") {
        // hollow: a floor, four walls and a cover. The drain enters through the near (south) wall and the sewer leaves
        // through the far (north) wall, each through an OPENING: that wall is four pieces around a hole the pipe's
        // drawn size plus a finger, so no pipe is drawn through solid concrete (review of 2026-10-27). The pipe lies
        // at the chamber's invert, 0.15 m above its floor, on its centre line.
        const double t = services_.chamber_wall_m;
        const double holeZ = -h / 2.0 + 0.15, hole = std::max(services_.soil_bore_m, services_.drawn_bore_min_m) / 2.0 + 0.01;
        piece("floor", box(l, w, t), "concrete", 0, 0, -h / 2.0 + t / 2.0);
        for (int side = -1; side <= 1; side += 2) {
          const std::string wall = side < 0 ? "south wall" : "north wall";
          const double y = side * (w / 2.0 - t / 2.0);
          piece(wall + ", west of the pipe", box(l / 2.0 - hole, t, h), "concrete", -(l / 2.0 + hole) / 2.0, y, 0);
          piece(wall + ", east of the pipe", box(l / 2.0 - hole, t, h), "concrete", (l / 2.0 + hole) / 2.0, y, 0);
          piece(wall + ", above the pipe", box(2 * hole, t, h / 2.0 - holeZ - hole), "concrete", 0, y, (h / 2.0 + holeZ + hole) / 2.0);
          piece(wall + ", below the pipe", box(2 * hole, t, holeZ - hole + h / 2.0), "concrete", 0, y, (holeZ - hole - h / 2.0) / 2.0);
        }
        piece("west wall", box(t, w - 2 * t, h), "concrete", -l / 2.0 + t / 2.0, 0, 0);
        piece("east wall", box(t, w - 2 * t, h), "concrete", l / 2.0 - t / 2.0, 0, 0);
        piece("cover", box(l + 0.06, w + 0.06, 0.06), "concrete", 0, 0, h / 2.0 + 0.03);
      } else {   // light, switch, socket, board: one plate; a light is a lamp, which the view lights while looking inside
        piece("body", box(l, w, h), f.kind == "board" ? "plastic" : f.kind == "light" ? "lamp" : "white", 0, 0, 0, yaw);
      }
    }
  }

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
  ServiceDefaults services_;   // inside the home (2026-10-27): the rooms assumed, the fittings, the systems
};

}  // namespace nexa::creation::procedural
