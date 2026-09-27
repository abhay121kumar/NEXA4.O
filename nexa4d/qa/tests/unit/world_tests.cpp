// Phase 1A unit tests - world model (written before the implementation; assertions are frozen).
// Usage: world_tests.exe <result.json>
#include "nexa/world/world.hpp"
#include "nexa/world/events.hpp"
#include "nexa/behaviour/evaluate.hpp"
#include "nexa/constraints/evaluate.hpp"
#include "../support/harness.hpp"
#include <cmath>
#include <set>

using namespace nexa::foundation;
using namespace nexa::world;

static World smallWorld() {
  World w("unit");
  Id root = w.addEntity("whole", "test");
  Id a = w.addEntity("part_a", "test.part", root);
  Id b = w.addEntity("part_b", "test.part", root);
  Id c = w.addEntity("sub_c", "test.part", a);
  PropertyBag g; g.set("primitive", std::string("cylinder")); g.set("radius", metres(0.1)); g.set("height", metres(0.5));
  w.addComponent(a, "geometry", g);
  PropertyBag m; m.set("name", std::string("steel")); m.set("color", Vec3{0.6, 0.6, 0.62}); m.set("density", Quantity{7850.0, Unit::KilogramPerCubicMetre});
  w.addComponent(a, "material", m);
  PropertyBag g2; g2.set("primitive", std::string("box")); g2.set("x", metres(1)); g2.set("y", metres(1)); g2.set("z", metres(0.1));
  w.addComponent(b, "geometry", g2);
  w.addComponent(c, "geometry", g2);
  w.entity(a).local.position = {0, 0, 1};
  w.entity(c).local.position = {0.5, 0, 0};
  w.addRelation(RelationType::Supports, b, a);
  w.addRelation(RelationType::ArticulatesAt, c, a, {{"joint", "pin"}});
  w.entity(root).state.set("level", 0.5);
  w.addBehaviour(a, BehaviourType::Rotate, "angle_deg", {{"rate_deg_per_s", 90.0}});
  w.setDuration(4.0);
  w.addKeyframe(2.0, root, "level", Property{0.9});
  return w;
}

int main(int argc, char** argv) {
  nexa::test::Harness H;
  const std::string result = argc > 1 ? argv[1] : "world-result.json";

  // ---- structure
  { World w = smallWorld();
    Id root = w.roots()[0];
    H.check("world.single_root_and_hierarchy", w.roots().size() == 1 && w.descendants(root).size() == 3 && w.depth(w.descendants(root).back()) >= 1);
    Id a = kNoId; for (auto& [id, e] : w.entities()) if (e.name == "part_a") a = id;
    H.check("world.components_by_type", w.componentsOf(a, "geometry").size() == 1 && w.componentsOf(a, "material").size() == 1 && w.componentsOf(a).size() == 2);
    H.check("world.validate_clean", w.validate().empty()); }

  // ---- frames: world transform composes parent chain
  { World w = smallWorld(); Id c = kNoId; for (auto& [id, e] : w.entities()) if (e.name == "sub_c") c = id;
    Transform t = w.worldTransform(c);
    H.check("world.world_transform_composes", approx(t.position, Vec3{0.5, 0, 1}, 1e-9), std::to_string(t.position.x) + "," + std::to_string(t.position.z)); }

  // ---- canonical serialization round trip + hash
  { World w = smallWorld(); std::string c1 = w.canonicalDump(); World w2 = World::fromString(w.dump());
    H.check("world.canonical_round_trip_identical", w2.canonicalDump() == c1 && w2.contentHash() == w.contentHash());
    w2.meta().transaction_number = 99;
    H.check("world.meta_excluded_from_canonical_content", w2.canonicalDump() == c1);
    H.check("world.format_and_schema_version", World::fromString(w.dump()).dump().find("nexa-world-v3") != std::string::npos && World::kSchemaVersion == 3); }

  // ---- unknown future component types are preserved verbatim
  { World w = smallWorld(); Id b = kNoId; for (auto& [id, e] : w.entities()) if (e.name == "part_b") b = id;
    PropertyBag p; p.set("field", std::string("value")); p.set("payload", Json::parse(R"({"nested":[1,2,{"x":true}]})"));
    Json extra = Json::parse(R"({"vendor_block":{"opaque":"bytes","n":42}})");
    Id cid = w.addComponent(b, "future.hologram", p, extra);
    std::string before = w.canonicalDump();
    World back = World::fromString(w.dump());
    H.check("world.unknown_component_preserved_through_round_trip", back.canonicalDump() == before && back.component(cid).type == "future.hologram" && canonicalDump(back.component(cid).extra) == canonicalDump(extra));
    auto problems = back.validate(); bool onlyInfo = true; for (auto& pr : problems) if (pr.code != "UNKNOWN_COMPONENT_TYPE") onlyInfo = false;
    H.check("world.unknown_component_is_info_not_error", onlyInfo && problems.size() == 1);
    // a JSON document with an unknown top-level key inside a component object survives too
    Json j = w.toJson();
    for (auto& cj : j["components"]) if (cj["id"].get<Id>() == cid) cj["someday_field"] = "keep me";
    World again = World::fromJson(j);
    H.check("world.unknown_component_json_field_preserved", again.dump().find("someday_field") != std::string::npos); }

  // ---- schema validation for known types
  { World w = smallWorld(); Id b = kNoId; for (auto& [id, e] : w.entities()) if (e.name == "part_b") b = id;
    PropertyBag bad; bad.set("radius", metres(0.1));   // geometry without required 'primitive'
    w.addComponent(b, "geometry", bad);
    bool flagged = false; for (auto& p : w.validate()) if (p.code == "COMPONENT_SCHEMA_VIOLATION") flagged = true;
    H.check("world.schema_violation_flagged", flagged);
    H.control("world.control_missing_required_property_detected", flagged); }

  // ---- read/write numeric paths
  { World w = smallWorld(); Id a = kNoId; for (auto& [id, e] : w.entities()) if (e.name == "part_a") a = id;
    auto h = w.readNumber(a, "component:geometry.height"); auto z = w.readNumber(a, "frame.position.z"); auto lvl = w.readNumber(w.roots()[0], "state.level");
    H.check("world.read_paths", h && std::fabs(*h - 0.5) < 1e-12 && z && std::fabs(*z - 1.0) < 1e-12 && lvl && std::fabs(*lvl - 0.5) < 1e-12);
    bool ok = w.writeNumber(a, "component:geometry.height", 0.75); auto h2 = w.readNumber(a, "component:geometry.height");
    H.check("world.write_path_keeps_unit", ok && h2 && std::fabs(*h2 - 0.75) < 1e-12 && w.component(w.componentsOf(a, "geometry")[0]).props.get<Quantity>("height")->unit == Unit::Metre);
    H.check("world.unknown_path_unreadable", !w.readNumber(a, "component:geometry.nothing") && !w.writeNumber(a, "frame.position.q", 1.0)); }

  // ---- behaviour + timeline evaluation
  { World w = smallWorld(); Id a = kNoId; for (auto& [id, e] : w.entities()) if (e.name == "part_a") a = id;
    auto s0 = nexa::behaviour::stateAt(w, 0.0), s1 = nexa::behaviour::stateAt(w, 1.0), s4 = nexa::behaviour::stateAt(w, 4.0);
    const double* a0 = s0.states[a].get<double>("angle_deg"); const double* a1 = s1.states[a].get<double>("angle_deg");
    H.check("behaviour.rotate_changes_over_time", a0 && a1 && std::fabs(*a0) < 1e-12 && std::fabs(*a1 - 90.0) < 1e-9);
    const double* lvl = s4.states[w.roots()[0]].get<double>("level");
    H.check("behaviour.keyframe_applied_at_time", lvl && std::fabs(*lvl - 0.9) < 1e-12);
    auto s0b = nexa::behaviour::stateAt(w, 0.0);
    H.check("behaviour.deterministic_playback", canonicalDump(s0.states[a].toJson()) == canonicalDump(s0b.states[a].toJson()));
    w.timeline().events.push_back(Event{1.5, "door_opened", a, Json::object()});
    auto ev = nexa::behaviour::eventsUpTo(w, 2.0); auto ev0 = nexa::behaviour::eventsUpTo(w, 1.0);
    H.check("behaviour.events_by_time", ev.size() == 1 && ev0.empty()); }

  // ---- constraints (Specification): evaluate violations
  { World w = smallWorld(); Id root = w.roots()[0];
    Constraint c; c.type = ConstraintType::Range; c.entity_a = root; c.path_a = "state.level"; c.min = 0.0; c.max = 0.8; c.message = "level within range";
    Id cid = w.addConstraint(c);
    auto v0 = nexa::constraints::evaluate(w);
    w.writeNumber(root, "state.level", 0.95);
    auto v1 = nexa::constraints::evaluate(w);
    H.check("constraints.range_violation_detected", v0.empty() && v1.size() == 1 && v1[0].constraint == cid);
    H.control("constraints.control_disabled_constraint_not_evaluated", [&] { World w2 = w; for (auto& [id, cc] : w2.constraints()) w2.setConstraintEnabled(id, false); return nexa::constraints::evaluate(w2).empty(); }()); }

  // ---- dependency graph: cycle detection
  { World w = smallWorld(); Id a = kNoId, b = kNoId; for (auto& [id, e] : w.entities()) { if (e.name == "part_a") a = id; if (e.name == "part_b") b = id; }
    DependencyRule r1; r1.source_entity = a; r1.source_path = "frame.position.z"; r1.dependent_entity = b; r1.dependent_path = "frame.position.z"; r1.factor = 1.0;
    DependencyRule r2 = r1; r2.source_entity = b; r2.dependent_entity = a;
    w.addDependency(r1);
    H.check("dependency.acyclic_valid", w.validate().empty());
    w.addDependency(r2);
    bool cyc = false; for (auto& p : w.validate()) if (p.code == "DEPENDENCY_CYCLE") cyc = true;
    H.check("dependency.cycle_flagged", cyc);
    H.control("dependency.control_cycle_detected", cyc); }

  // ---- events: sink assigns increasing sequence numbers, handlers receive
  { EventSink sink; std::vector<std::uint64_t> seen;
    sink.subscribe([&](const WorldEvent& e) { seen.push_back(e.seq); });
    sink.publish(WorldEvent{0, WorldEventKind::EntityAdded, 1, "", ""}); sink.publish(WorldEvent{0, WorldEventKind::EntityChanged, 1, "state.level", ""});
    H.check("events.sequence_and_delivery", seen.size() == 2 && seen[0] == 1 && seen[1] == 2 && sink.sequence() == 2); }

  // ---- snapshot immutability: later mutation does not change a published snapshot
  { World w = smallWorld(); WorldSnapshot snap = w.snapshot(); std::uint64_t h = snap.content_hash;
    w.writeNumber(w.roots()[0], "state.level", 0.1);
    H.check("snapshot.immutable_after_source_mutation", snap.world->contentHash() == h && w.contentHash() != h); }

  // ---- removal cascades and ids never reused
  { World w = smallWorld(); Id a = kNoId; for (auto& [id, e] : w.entities()) if (e.name == "part_a") a = id;
    Id maxBefore = w.peekNextId(); auto subtree = w.descendants(a);
    bool removed = w.removeEntity(a);
    bool gone = !w.hasEntity(a); for (Id d : subtree) if (w.hasEntity(d)) gone = false;
    bool noDangling = w.validate().empty();
    Id fresh = w.addEntity("new", "test.part", w.roots()[0]);
    H.check("world.remove_cascades_and_ids_not_reused", removed && gone && noDangling && fresh >= maxBefore && !w.componentsOf(a).size()); }

  return H.finish(result);
}
