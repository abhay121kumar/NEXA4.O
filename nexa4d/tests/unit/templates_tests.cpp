// Phase 5, for real: a provider that knows what a stool is. Frozen before the run.
//
// The prompt is read by the real interpreter, planned by the template provider, and synthesised into a world. The
// checks are about the geometry a stool must have, not about names matching names: the seat top at the height asked
// for, legs that reach the floor and stand wider at the bottom than at the top, even spacing, a height that drives
// everything else, and an assembly that comes together over time.
#include <cmath>
#include <string>
#include <vector>

#include "nexa/behaviour/evaluate.hpp"
#include "nexa/behaviour/states.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/creation/templates/all.hpp"
#include "nexa/intent/compiler.hpp"
#include "nexa/intent/interpreter.hpp"
#include "nexa/planning/capability.hpp"
#include "../support/harness.hpp"

using nexa::foundation::Id;
using nexa::foundation::Json;
using nexa::world::World;

struct LogSink final : nexa::creation::IWorldSink {
  World world{"made"};
  nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs); }
};

struct Made {
  bool ok = false;
  std::string error;
  nexa::intent::IntentDocument intent;
  nexa::planning::CreationPlan plan;
  LogSink sink;
  nexa::creation::SynthesisState state;
  Id id(const char* key) const { auto it = state.ids.find(key); return it == state.ids.end() ? nexa::foundation::kNoId : it->second; }
  double number(const char* key, const char* path) const { auto v = sink.world.readNumber(id(key), path); return v ? *v : -999.0; }
};

static Made make(const std::string& prompt) {
  Made m;
  nexa::intent::Interpreter interpreter;
  nexa::intent::IntentCompiler compiler(interpreter);
  auto compiled = compiler.compile(prompt);
  if (!compiled.ok) { m.error = compiled.errors.empty() ? "INTENT" : compiled.errors.front(); return m; }
  m.intent = compiled.document;
  nexa::planning::CapabilityRegistry registry;
  registry.add(nexa::creation::standardTemplates());
  auto planned = registry.createPlan(m.intent);
  if (!planned.ok) { m.error = planned.error_code + ": " + planned.detail; return m; }
  m.plan = planned.plan;
  nexa::creation::UserEdits none;
  nexa::creation::Synthesiser synth(m.plan, m.sink, none);
  for (const auto& o : synth.runAll(m.state)) if (!o.ok) { m.error = "SYNTHESIS " + o.error_code + ": " + o.detail; return m; }
  m.ok = m.state.done();
  return m;
}

static std::vector<std::string> legKeys(const Made& m) {
  std::vector<std::string> out;
  for (const auto& e : m.plan.entities) if (e.key.rfind("leg_", 0) == 0) out.push_back(e.key);
  return out;
}

int main(int argc, char** argv) {
  nexa::test::Harness h;

  // ---- 1. the sentence a person types, end to end into a world
  {
    Made m = make("Make me a simple three-legged wooden stool about 45 cm high.");
    h.check("T5_1_a_stool_is_planned_and_built_from_the_sentence", m.ok && m.plan.provider_id == "parametric-templates", m.error);
    const auto legs = legKeys(m);
    h.check("T5_2_it_has_a_seat_three_legs_and_a_foot_ring",
            legs.size() == 3 && m.id("seat") != nexa::foundation::kNoId && m.id("foot_ring") != nexa::foundation::kNoId &&
            m.sink.world.entities().size() == 6);
    const double seatZ = m.number("seat", "frame.position.z");
    const double seatT = m.number("seat", "component:geometry.height");
    h.check("T5_3_the_seat_top_is_at_the_height_asked_for", std::fabs((seatZ + seatT / 2.0) - 0.45) < 1e-9,
            "seat top at " + std::to_string(seatZ + seatT / 2.0));
    bool floor = true, splayOut = true, sizesEqual = true;
    double topRadius = -1.0, bottomRadius = -1.0;
    for (const auto& k : legs) {
      const double cz = m.number(k.c_str(), "frame.position.z");
      const double len = m.number(k.c_str(), "component:geometry.height");
      const double tilt = m.number(k.c_str(), "frame.rotation_deg.y");
      const double cx = m.number(k.c_str(), "frame.position.x"), cy = m.number(k.c_str(), "frame.position.y");
      const double rMid = std::sqrt(cx * cx + cy * cy);
      const double half = len / 2.0;
      const double bottomZ = cz - half * std::cos(nexa::creation::rad(tilt));
      const double topZ = cz + half * std::cos(nexa::creation::rad(tilt));
      if (std::fabs(bottomZ) > 1e-6) floor = false;
      if (std::fabs(topZ - (0.45 - seatT)) > 1e-6) floor = false;
      // the tilt is negative about y and the leg is yawed to face the centre, so its bottom stands further out
      const double rBottom = rMid + half * std::sin(std::fabs(nexa::creation::rad(tilt)));
      const double rTop = rMid - half * std::sin(std::fabs(nexa::creation::rad(tilt)));
      if (!(rBottom > rTop + 0.01)) splayOut = false;
      if (topRadius < 0.0) { topRadius = rTop; bottomRadius = rBottom; }
      else if (std::fabs(rTop - topRadius) > 1e-6 || std::fabs(rBottom - bottomRadius) > 1e-6) sizesEqual = false;
    }
    h.check("T5_4_every_leg_stands_on_the_floor_and_meets_the_seat", floor);
    h.check("T5_5_the_legs_stand_wider_at_the_bottom_than_at_the_top", splayOut);
    h.check("T5_6_all_legs_are_the_same", sizesEqual);
    // even spacing: the angle between neighbouring legs is 360 / 3
    std::vector<double> angles;
    for (const auto& k : legs) angles.push_back(std::atan2(m.number(k.c_str(), "frame.position.y"), m.number(k.c_str(), "frame.position.x")));
    std::sort(angles.begin(), angles.end());
    bool even = true;
    for (std::size_t i = 0; i < angles.size(); ++i) {
      const double next = i + 1 < angles.size() ? angles[i + 1] : angles[0] + 2.0 * nexa::creation::kPi;
      if (std::fabs((next - angles[i]) - 2.0 * nexa::creation::kPi / 3.0) > 1e-6) even = false;
    }
    h.check("T5_7_the_legs_are_evenly_spaced", even);
    h.check("T5_8_the_seat_is_wider_than_where_the_legs_meet_it", m.number("seat", "component:geometry.radius") > topRadius);
    h.check("T5_9_the_foot_ring_sits_between_floor_and_seat_and_inside_the_legs_at_that_height",
            m.number("foot_ring", "frame.position.z") > 0.05 && m.number("foot_ring", "frame.position.z") < seatZ &&
            m.number("foot_ring", "component:geometry.major_radius") > topRadius && m.number("foot_ring", "component:geometry.major_radius") < bottomRadius);
    // material
    const auto seatMats = m.sink.world.componentsOf(m.id("seat"), "material");
    bool wood = false;
    if (!seatMats.empty()) { const auto* n = m.sink.world.component(seatMats.front()).props.get<std::string>("name"); wood = n && *n == "wood"; }
    h.check("T5_10_wooden_becomes_a_wood_material_with_a_colour", wood && !seatMats.empty() &&
            m.sink.world.component(seatMats.front()).props.get<nexa::foundation::Vec3>("color") != nullptr);
    h.check("T5_11_links_say_what_holds_what", m.sink.world.relations().size() == 6);
    h.check("T5_12_the_plan_says_what_it_assumed_in_plain_words",
            !m.plan.assumptions.empty() && m.plan.limitations.empty());
  }

  // ---- 2. the height is one number that drives the whole stool
  {
    Made m = make("Make me a three-legged wooden stool about 45 cm high.");
    h.check("T5_13_dependency_rules_and_a_limit_were_written_into_the_world",
            m.ok && m.sink.world.dependencies().size() >= 12 && m.sink.world.constraints().size() == 1);
    nexa::transactions::WorldChangeSet taller;
    taller.description = "make it taller";
    taller.ops.push_back(nexa::transactions::ops::setNumber(m.id("root"), "state.height_m", 0.60));
    auto applied = m.sink.log.apply(m.sink.world, taller);
    const double seatTop = m.number("seat", "frame.position.z") + m.number("seat", "component:geometry.height") / 2.0;
    bool legsFollow = true;
    for (const auto& k : legKeys(m)) {
      const double cz = m.number(k.c_str(), "frame.position.z");
      const double len = m.number(k.c_str(), "component:geometry.height");
      const double tilt = m.number(k.c_str(), "frame.rotation_deg.y");
      if (std::fabs((cz - len / 2.0 * std::cos(nexa::creation::rad(tilt)))) > 1e-6) legsFollow = false;
      if (std::fabs((cz + len / 2.0 * std::cos(nexa::creation::rad(tilt))) - (0.60 - 0.03)) > 1e-6) legsFollow = false;
    }
    h.check("T5_14_one_height_change_moves_the_seat_and_lengthens_the_legs", applied.ok() && std::fabs(seatTop - 0.60) < 1e-6 && legsFollow,
            "seat top " + std::to_string(seatTop));
    h.check("T5_15_the_change_reported_its_consequences", applied.ok() && applied.value().dependent_changes.size() >= 12);
    nexa::transactions::WorldChangeSet absurd;
    absurd.ops.push_back(nexa::transactions::ops::setNumber(m.id("root"), "state.height_m", 3.0));
    h.control("F5T_1_a_height_no_stool_can_have_is_refused_by_the_limit", !m.sink.log.apply(m.sink.world, absurd).ok());
  }

  // ---- 3. what was asked for changes what is built
  {
    Made four = make("Build a four-legged stool 60 cm tall.");
    h.check("T5_16_four_legs_when_four_are_asked_for", four.ok && legKeys(four).size() == 4 && four.sink.world.entities().size() == 7);
    h.check("T5_17_sixty_centimetres_when_sixty_are_asked_for",
            four.ok && std::fabs((four.number("seat", "frame.position.z") + four.number("seat", "component:geometry.height") / 2.0) - 0.60) < 1e-9);
    Made square = make("Make a square wooden stool.");
    const auto geoms = square.sink.world.componentsOf(square.id("seat"), "geometry");
    const std::string* prim = geoms.empty() ? nullptr : square.sink.world.component(geoms.front()).props.get<std::string>("primitive");
    h.check("T5_18_a_square_stool_has_a_square_seat", square.ok && prim && *prim == "box");
    Made steel = make("Make me a steel stool.");
    const auto mats = steel.sink.world.componentsOf(steel.id("seat"), "material");
    const std::string* mname = mats.empty() ? nullptr : steel.sink.world.component(mats.front()).props.get<std::string>("name");
    h.check("T5_19_steel_when_steel_is_asked_for", steel.ok && mname && *mname == "steel");
    Made paraphrase = make("I want a wooden stool with three legs, about 45 centimetres tall.");
    Made original = make("Make me a three-legged wooden stool about 45 cm high.");
    h.check("T5_20_a_paraphrase_builds_the_same_stool",
            paraphrase.ok && original.ok && paraphrase.sink.world.contentHash() == original.sink.world.contentHash());
  }

  // ---- 4. the stool comes together over time
  {
    Made m = make("Make me a wooden stool.");
    const auto states = nexa::behaviour::namedStates(m.sink.world);
    h.check("T5_21_the_assembly_has_named_states_in_order",
            m.ok && states.size() == 4 && states.front().name == "parts laid out" && states.back().name == "finished");
    auto at = [&](double t, const char* key, const char* var) {
      auto dyn = nexa::behaviour::dynamicStateAt(m.sink.world, t);
      auto it = dyn.find(m.id(key));
      if (it == dyn.end()) return -999.0;
      const auto* p = it->second.find(var);
      double v = -999.0;
      if (p) nexa::foundation::propertyNumber(*p, v);
      return v;
    };
    h.check("T5_22_the_seat_starts_lifted_and_ends_in_place",
            std::fabs(at(0.0, "seat", "assembly_z_m") - 0.30) < 1e-9 && std::fabs(at(4.5, "seat", "assembly_z_m")) < 1e-9);
    h.check("T5_23_the_seat_moves_smoothly_between_the_two", std::fabs(at(3.5, "seat", "assembly_z_m") - 0.15) < 1e-9,
            "at 3.5 s: " + std::to_string(at(3.5, "seat", "assembly_z_m")));
    const double legX0 = at(0.0, "leg_1", "assembly_x_m"), legY0 = at(0.0, "leg_1", "assembly_y_m");
    h.check("T5_24_the_legs_start_outside_and_slide_in",
            std::sqrt(legX0 * legX0 + legY0 * legY0) > 0.2 && std::fabs(at(2.5, "leg_1", "assembly_x_m")) < 1e-9 && std::fabs(at(2.5, "leg_1", "assembly_y_m")) < 1e-9);
    h.check("T5_25_time_never_changes_what_the_stool_is", m.sink.world.entities().size() == 6 && m.sink.world.validate().empty());
  }

  // ---- 4b. added 2026-09-07 after the ACCEPTANCE run: a shape word on the seat, a size stated for the seat
  {
    Made sq = make("Please make a steel stool 30 cm tall with a square seat.");
    auto g = sq.sink.world.componentsOf(sq.id("seat"), "geometry");
    const std::string* prim = g.empty() ? nullptr : sq.sink.world.component(g.front()).props.get<std::string>("primitive");
    h.check("T5_26_a_square_seat_asked_for_on_the_seat_is_a_box", sq.ok && prim && *prim == "box");
    Made wide = make("Design a five-legged pine stool 500 mm high with a seat 35 cm across.");
    h.check("T5_27_a_seat_size_stated_for_the_seat_sets_the_seat", wide.ok && std::fabs(wide.number("seat", "component:geometry.radius") - 0.175) < 1e-9);
    Made whole = make("Make me a stool 40 cm wide.");
    h.check("T5_28_a_width_stated_for_the_whole_stool_still_sets_the_seat", whole.ok && std::fabs(whole.number("seat", "component:geometry.radius") - 0.20) < 1e-9);
  }

  // ---- 5. what it cannot do, it says
  {
    Made ship = make("Make me a spaceship.");
    h.control("F5T_2_a_thing_no_template_knows_is_refused_with_its_name",
              !ship.ok && ship.error.find("CAPABILITY_UNAVAILABLE") != std::string::npos && ship.error.find("spaceship") != std::string::npos);
    Made tall = make("Make me a stool 5 m high.");
    bool adjusted = false;
    for (const auto& a : tall.plan.assumptions) if (a.find("cannot have height") != std::string::npos) adjusted = true;
    h.control("F5T_3_an_impossible_size_is_brought_inside_a_sensible_range_and_said",
              tall.ok && adjusted && std::fabs((tall.number("seat", "frame.position.z") + tall.number("seat", "component:geometry.height") / 2.0) - 1.10) < 1e-9);
    Made cup = make("Make me a wooden stool with a cup holder.");
    bool limited = false;
    for (const auto& l : cup.plan.limitations) if (l.find("cup holder") != std::string::npos) limited = true;
    h.control("F5T_4_a_part_the_template_cannot_make_is_named_as_a_limit_not_dropped_silently", cup.ok && limited);
  }

  return h.finish(argc > 1 ? argv[1] : "templates-result.json");
}
