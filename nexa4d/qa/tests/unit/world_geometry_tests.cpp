// The 8 x 6 geometry proof: does the world NEXA actually built match the geometry it calculated?
//
// Every geometric assertion before this one read the PLAN. `construction_tests::zOf` sums placement values down the
// parent chain and compares the total - it verifies what was intended, and cannot notice that synthesis produced
// something else. If the geometry stage silently failed, all of them would still pass.
//
// These read the built world: entity transforms composed from the root, geometry components as stored, bounds in
// world space. A test here fails when the plan is right and the world is wrong.
//
// SCOPE, stated so it is not overclaimed:
//   - axis-aligned box leaves only. An AABB is a conservative over-estimate of a shape, so a negative answer is
//     sound and a positive one is exact only when nothing on the way down rotates. Every accepting check below
//     asserts that precondition first rather than assuming it.
//   - "rests on" is bounding-box adjacency. It is NOT load-bearing adequacy: no section, no material strength, no
//     span and no load case exists anywhere in NEXA, and none is claimed here.
//   - this is not a geometry kernel. No mesh, no CSG, no swept volume, no exact solid containment.
#include <cmath>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/creation/procedural/storey_envelope.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/foundation/geometry.hpp"
#include "nexa/transactions/transaction_log.hpp"
#include "nexa/world/geometry_query.hpp"
#include "nexa/world/origin.hpp"

using nexa::foundation::Aabb;
using nexa::foundation::coverageOf;
using nexa::foundation::RectXY;
using nexa::planning::PhysicalSystemPlan;
using nexa::planning::SemanticPart;
using nexa::planning::SemanticRelation;
using nexa::planning::SemanticRole;
using namespace nexa::world;

namespace {

constexpr double kFootX = 8.0, kFootY = 6.0, kStorey = 2.7, kWall = 0.25, kSlab = 0.25;

/** Two storeys of 2.7 m on an 8 x 6 m footprint, with the sizes stated so nothing is defaulted. */
PhysicalSystemPlan TwoStoreys() {
  PhysicalSystemPlan s;
  s.subject = "two storey block";
  s.subject_type = "understood.two_storey_block";
  s.purpose = "prove the geometry";
  auto part = [&](const char* id, const char* name, SemanticRole role, const char* parent = "") {
    SemanticPart p; p.id = id; p.name = name; p.role = role; p.parent = parent; p.system = "structure";
    s.parts.push_back(p);
    return &s.parts.back();
  };
  auto size = [&](const char* id, const char* measure, double v) {
    for (auto& p : s.parts) if (p.id == id) { nexa::planning::SemanticSize d; d.measure = measure; d.si = v; d.provenance = "user_stated"; p.sizes.push_back(d); }
  };
  part("foundation", "foundation", SemanticRole::StructuralElement);
  part("level_1", "ground floor", SemanticRole::Level);        // realised by nothing: the provider must ASSUME a slab
  part("level_2", "first floor", SemanticRole::Level);         // realised by 'floors', as the plan states below
  part("walls", "external walls", SemanticRole::StructuralElement);
  part("frame", "structural frame", SemanticRole::StructuralElement);   // structural, but realises no level
  part("floors", "floors", SemanticRole::StructuralElement);           // the designated realiser of the first floor
  for (const char* id : {"level_1", "level_2"}) { size(id, "length", kFootX); size(id, "width", kFootY); size(id, "height", kStorey); }
  auto rel = [&](const char* from, const char* type, const char* to) {
    SemanticRelation r; r.from = from; r.type = type; r.to = to; r.provenance = "user_stated"; s.relations.push_back(r);
  };
  rel("level_2", "above", "level_1");
  rel("foundation", "supports", "level_1");
  rel("walls", "supports", "level_2");
  rel("foundation", "supports", "frame");     // the load chain runs through structural parts, as the 7B answer's did
  rel("frame", "supports", "floors");
  rel("level_2", "realized_by", "floors");    // Option A: the level is spatial; this part owns its slab
  s.capability_requirements = {{"construction.storey-stack/v1", "two levels", true}};
  return s;
}

struct LogSink final : nexa::creation::IWorldSink {
  World world{"geometry-proof"};
  nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs); }
};

/** Build the plan into a real world through the transaction log, exactly as the product does. */
World BuildWorld(const nexa::planning::CreationPlan& plan, bool& ok, std::string& why) {
  LogSink sink;
  nexa::creation::UserEdits none;
  nexa::creation::SynthesisState state;
  nexa::creation::Synthesiser synth(plan, sink, none);
  ok = true;
  for (const auto& o : synth.runAll(state)) if (!o.ok) { ok = false; why = o.detail; break; }
  return sink.world;
}

double Round(double v) { return std::round(v * 1e6) / 1e6; }

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;

  // ---- the core predicates, on known numbers, before any world exists
  {
    const Aabb unit = Aabb::centredBox(2.0, 4.0, 1.0);
    h.check("G1_a_centred_box_has_the_bounds_it_was_given",
            Round(unit.min.x) == -1.0 && Round(unit.max.x) == 1.0 && Round(unit.min.y) == -2.0 && Round(unit.max.y) == 2.0
            && Round(unit.sizeZ()) == 1.0);

    nexa::foundation::Transform t; t.position = {5.0, 0.0, 3.0};
    const Aabb moved = unit.transformedBy(t);
    h.check("G2_bounds_move_with_the_transform", Round(moved.min.x) == 4.0 && Round(moved.max.x) == 6.0 && Round(moved.centre().z) == 3.0);

    nexa::foundation::Transform spun; spun.rotation_deg = {0, 0, 45};
    h.check("G3_a_rotation_makes_the_bounds_conservative_not_exact",
            !Aabb::isExactFor(spun) && unit.transformedBy(spun).areaXY() > unit.areaXY() + 1e-6);

    // the counterexample this whole design turns on: four walls round an empty room
    const RectXY room{-3.75, -2.75, 3.75, 2.75};
    std::vector<Aabb> perimeter;
    for (int side = 0; side < 4; ++side) {
      nexa::foundation::Transform at;
      const bool ns = side < 2;
      at.position = {ns ? 0.0 : (side == 2 ? -3.625 : 3.625), ns ? (side == 0 ? -2.625 : 2.625) : 0.0, 0.0};
      perimeter.push_back(Aabb::centredBox(ns ? 7.5 : 0.25, ns ? 0.25 : 5.5, 0.2).transformedBy(at));
    }
    const auto ring = coverageOf(room, perimeter);
    h.check("G4_four_walls_round_an_empty_room_do_not_cover_its_floor", !ring.complete(), std::to_string(Round(ring.fraction())));
    h.check("G4_the_uncovered_middle_is_reported_not_just_a_shortfall", !ring.uncovered.empty() && ring.uncoveredArea() > 30.0,
            std::to_string(Round(ring.uncoveredArea())) + " m2 uncovered");

    const auto slab = coverageOf(room, {Aabb::centredBox(kFootX, kFootY, kSlab)});
    h.check("G5_one_slab_covers_the_whole_floor", slab.complete() && slab.uncovered.empty(), std::to_string(Round(slab.fraction())));

    const Aabb lower = Aabb::centredBox(4, 4, 1);                       // z in [-0.5, 0.5]
    nexa::foundation::Transform up; up.position = {0, 0, 1.0};
    const Aabb upper = Aabb::centredBox(4, 4, 1).transformedBy(up);     // z in [0.5, 1.5]
    h.check("G6_a_box_resting_on_another_is_detected", nexa::foundation::restsOn(upper, lower, 1e-6, 1.0));
    nexa::foundation::Transform gap; gap.position = {0, 0, 1.2};
    h.check("G6_a_gap_is_not_contact", !nexa::foundation::restsOn(Aabb::centredBox(4, 4, 1).transformedBy(gap), lower, 1e-6, 1.0));
    nexa::foundation::Transform corner; corner.position = {3.9, 3.9, 1.0};
    h.check("G6_a_corner_touch_is_not_bearing",
            !nexa::foundation::restsOn(Aabb::centredBox(4, 4, 1).transformedBy(corner), lower, 1e-6, 1.0));
  }

  // ---- the plan, then the world built from it
  nexa::creation::procedural::StoreyEnvelopeProvider provider;
  const PhysicalSystemPlan system = TwoStoreys();
  auto result = provider.build(system);
  h.check("W0_the_two_storey_plan_builds", result.ok, result.error_code + ": " + result.detail);
  if (!result.ok) return h.finish(argc > 1 ? argv[1] : "world-geometry-result.json");

  bool built = false; std::string why;
  World w = BuildWorld(result.plan, built, why);
  h.check("W0_the_plan_synthesises_into_a_world", built && !w.entities().empty(),
          built ? std::to_string(w.entities().size()) + " entities" : why);

  // ---- the detector nothing had ever read: a coarse stand-in that the geometry stage never refined
  {
    std::vector<std::string> stillCoarse;
    for (const auto& [id, e] : w.entities()) if (isCoarse(w, id)) stillCoarse.push_back(e.name);
    h.check("W1_no_entity_is_left_as_a_coarse_stand_in", stillCoarse.empty(),
            stillCoarse.empty() ? "" : std::to_string(stillCoarse.size()) + " coarse: " + stillCoarse.front());
  }

  // ---- the world's own geometry, at the elevations the plan calculated
  {
    const Id ground = byName(w, "ground floor"), first = byName(w, "first floor");
    const Id floors = byName(w, "floors"), gslab = byName(w, "ground floor slab (assumed)");
    const Id frame = byName(w, "structural frame"), walls = byName(w, "external walls");
    h.check("W2_both_storeys_reached_the_world", ground != nexa::foundation::kNoId && first != nexa::foundation::kNoId);
    h.check("A0_the_realiser_and_the_assumed_slab_both_reached_the_world", floors != nexa::foundation::kNoId && gslab != nexa::foundation::kNoId,
            std::string(floors == nexa::foundation::kNoId ? "no 'floors' " : "") + (gslab == nexa::foundation::kNoId ? "no assumed slab" : ""));
    if (ground != nexa::foundation::kNoId && first != nexa::foundation::kNoId && floors != nexa::foundation::kNoId && gslab != nexa::foundation::kNoId) {
      // ---- Option A, the heart of it: the level is a spatial identity and owns NO solid
      h.check("A1_a_level_owns_no_solid_of_its_own", ownBounds(w, first).empty() && ownBounds(w, ground).empty() && !geometryOf(w, first),
              geometryOf(w, first) ? "the first floor still carries geometry" : "");
      const Aabb g = ownBounds(w, gslab), f = ownBounds(w, floors);
      h.check("W2_bounds_are_exact_for_these_parts", boundsAreExact(w, gslab) && boundsAreExact(w, floors));
      // elevation is the TOP of the slab: the slab is kSlab thick and centred at elevation - kSlab/2
      h.check("W3_the_assumed_ground_slab_tops_out_at_zero", !g.empty() && std::fabs(g.max.z - 0.0) < 1e-6, std::to_string(Round(g.max.z)));
      h.check("W3_the_realisers_slab_tops_out_at_the_storey_height", !f.empty() && std::fabs(f.max.z - kStorey) < 1e-6, std::to_string(Round(f.max.z)));
      h.check("W3_each_slab_is_its_stated_thickness", std::fabs(g.sizeZ() - kSlab) < 1e-6 && std::fabs(f.sizeZ() - kSlab) < 1e-6,
              std::to_string(Round(g.sizeZ())));
      h.check("W4_each_slab_spans_at_least_the_footprint",
              g.sizeX() >= kFootX - 1e-6 && g.sizeY() >= kFootY - 1e-6 && f.sizeX() >= kFootX - 1e-6 && f.sizeY() >= kFootY - 1e-6,
              std::to_string(Round(f.sizeX())) + " x " + std::to_string(Round(f.sizeY())));

      // ---- realisation, measured over the interior the storey must offer
      const RectXY interior{-kFootX / 2 + kWall, -kFootY / 2 + kWall, kFootX / 2 - kWall, kFootY / 2 - kWall};
      const auto byRealiser = coverageOf(interior, occupancy(w, floors));
      h.check("W5_the_designated_realiser_occupies_the_slab", byRealiser.complete(), std::to_string(Round(byRealiser.fraction())));
      const auto byFrame = coverageOf(interior, occupancy(w, frame));
      h.check("A2_a_structural_part_that_realises_nothing_does_not_cover_the_floor", frame != nexa::foundation::kNoId && !byFrame.complete(),
              std::to_string(Round(byFrame.fraction())) + " covered");
      h.check("A2_it_was_placed_as_a_loose_block_not_as_a_slab", frame != nexa::foundation::kNoId && ownBounds(w, frame).sizeX() < 1.0,
              std::to_string(Round(ownBounds(w, frame).sizeX())) + " m across");
      if (walls != nexa::foundation::kNoId) {
        const auto byWalls = coverageOf(interior, occupancy(w, walls));
        h.check("W6_the_walls_do_not_realise_a_storey", !byWalls.complete(),
                std::to_string(Round(byWalls.fraction())) + " covered, " + std::to_string(Round(byWalls.uncoveredArea())) + " m2 open");
        h.check("W6_the_open_floor_is_reported_as_regions", !byWalls.uncovered.empty());
      }

      // ---- provenance: the realiser is the answer's own part; the assumed slab says so and names its level
      const auto fo = originOf(w, floors), go = originOf(w, gslab);
      h.check("A3_the_realisers_slab_is_the_answers_part_not_an_assumption",
              fo && fo->kind != nexa::world::OriginKind::ProviderAssumption && fo->semantic_entity_id == "floors",
              fo ? std::string(nexa::world::name(fo->kind)) : "no origin");
      h.check("A3_the_assumed_slab_is_a_provider_assumption_naming_its_level",
              go && go->kind == nexa::world::OriginKind::ProviderAssumption && go->assumption_id == "assumed-slab" && go->semantic_entity_id == "level_1",
              go ? std::string(nexa::world::name(go->kind)) + "/" + go->assumption_id : "no origin");
      int floorsNamed = 0; for (const auto& [id, e] : w.entities()) if (e.name == "floors") ++floorsNamed;
      h.check("A4_the_realiser_is_one_entity_not_a_slab_and_a_cube", floorsNamed == 1, std::to_string(floorsNamed));
      bool realisationRecorded = false, assumptionRecorded = false;
      for (const auto& a : result.plan.assumptions) {
        if (a.find("'first floor' is realised by 'floors'") != std::string::npos) realisationRecorded = true;
        if (a.find("assumed: a slab under 'ground floor'") != std::string::npos) assumptionRecorded = true;
      }
      h.check("A5_the_realisation_and_the_assumption_are_both_written_down", realisationRecorded && assumptionRecorded);

      // ---- measurement, from the world, between the two slabs
      const Measurement m = measureBetween(w, gslab, floors);
      h.check("W7_a_measurement_between_the_slabs_returns_the_clear_height",
              m.ok && std::fabs(m.vertical_clearance_m - (kStorey - kSlab)) < 1e-6, std::to_string(Round(m.vertical_clearance_m)));
      h.check("W7_the_measurement_reports_whether_it_is_exact", m.exact);

      // ---- a deliberately wrong world must be caught
      World broken = w;
      for (auto& [id, e] : const_cast<std::map<Id, Entity>&>(broken.entities())) if (id == floors) e.local.position.z += 0.40;
      const Aabb moved = ownBounds(broken, floors);
      h.check("W8_a_slab_moved_off_its_elevation_is_detected", std::fabs(moved.max.z - kStorey) > 1e-6, std::to_string(Round(moved.max.z)));
      h.check("W8_and_it_no_longer_measures_the_clear_height",
              std::fabs(measureBetween(broken, gslab, floors).vertical_clearance_m - (kStorey - kSlab)) > 1e-6);
    }
  }

  // ---- disconnected support, by geometry rather than by label
  {
    const Id gslab = byName(w, "ground floor slab (assumed)");
    if (gslab != nexa::foundation::kNoId) {
      const Aabb g = ownBounds(w, gslab);
      nexa::foundation::Transform adrift; adrift.position = {0, 0, 9.0};
      const Aabb floating = Aabb::centredBox(kFootX, kFootY, kSlab).transformedBy(adrift);
      h.check("W9_a_part_far_above_everything_rests_on_nothing",
              !nexa::foundation::restsOn(floating, g, 1e-3, 1.0));
      // restsOn is bounding-box adjacency, so a thin sheet resting on a huge slab passes on contact alone. That is
      // correct for "rests on" and says nothing about whether the slab could carry it - which is why the wording in
      // the product must stay "rests on". Asserted here so the limit is visible in the test, not only in a comment.
      nexa::foundation::Transform sitting; sitting.position = {0, 0, g.max.z + 0.005};
      const Aabb sheet = Aabb::centredBox(0.5, 0.5, 0.01).transformedBy(sitting);
      h.check("W9_contact_is_geometric_only_and_says_nothing_about_capacity",
              nexa::foundation::restsOn(sheet, g, 0.01, 0.2));
    }
  }

  return h.finish(argc > 1 ? argv[1] : "world-geometry-result.json");
}
