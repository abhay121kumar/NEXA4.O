// Phase 1 proof suite - WRITTEN BEFORE THE IMPLEMENTATION (test-before-you-assert; experiment-process-order).
// Assertions below are fixed now and are not edited after seeing output. If the implementation fails one,
// the implementation changes or the failed assumption is recorded - never the assertion.
//
// What is proven: a stool, a room, a piston assembly and a skeleton all inhabit ONE representation
// (nexa/world.hpp), checked by ONE generic proof function (P1..P15). Fault-injection controls (F1..F6)
// must turn named proof checks RED, which shows the checks are wired to the behaviour they claim to test.
// The core header must be domain-free (no category words); the negative control scans this very file,
// which does contain them.
//
// Usage: phase1_representation_tests.exe <path-to-world.hpp> <path-to-this-file> <result-json-path>

#include "nexa/world.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace nexa::world;

// ------------------------------------------------------------------ tiny harness
struct Result { std::string name; bool pass; std::string detail; };
static std::vector<Result> g_results;
static std::vector<Result> g_detection;   // detection-power controls: pass == the proof went RED as intended

static void check(const std::string& name, bool cond, const std::string& detail = "") {
  g_results.push_back({name, cond, cond ? "" : detail});
  std::printf("%s %s%s%s\n", cond ? "PASS" : "FAIL", name.c_str(), cond ? "" : " : ", cond ? "" : detail.c_str());
}
static void detection(const std::string& name, bool wentRed, const std::string& detail = "") {
  g_detection.push_back({name, wentRed, wentRed ? "" : detail});
  std::printf("%s %s%s%s\n", wentRed ? "RED-AS-EXPECTED" : "DETECTION-FAILURE", name.c_str(), wentRed ? "" : " : ", wentRed ? "" : detail.c_str());
}

// ------------------------------------------------------------------ four sample worlds, generic API only
// NOTE: category/name strings live HERE (a test fixture), never in the core header.

static World buildStool() {
  World w("sample-A");
  Id root = w.addEntity("stool", "furniture");
  Id seat = w.addEntity("seat", "furniture.part", root);
  w.entity(seat).geometry = Geometry::cylinder(0.17, 0.03);
  w.entity(seat).geometry.local.position = {0, 0, 0.68};
  w.entity(seat).material = Material::named("wood", 0.55, 0.35, 0.2, 700);
  Id legs[4];
  const double lx[4] = {0.12, -0.12, 0.12, -0.12}, ly[4] = {0.12, 0.12, -0.12, -0.12};
  for (int i = 0; i < 4; ++i) {
    legs[i] = w.addEntity("leg_" + std::to_string(i + 1), "furniture.part", root);
    w.entity(legs[i]).geometry = Geometry::cylinder(0.012, 0.66);
    w.entity(legs[i]).geometry.local.position = {lx[i], ly[i], 0.33};
    w.entity(legs[i]).material = Material::named("steel", 0.6, 0.6, 0.62, 7850);
    w.addRelation(RelationType::Supports, legs[i], seat);
    Id cap = w.addEntity("foot_cap_" + std::to_string(i + 1), "furniture.part", legs[i]);   // nested part: leg -> cap
    w.entity(cap).geometry = Geometry::cylinder(0.014, 0.01);
    w.entity(cap).geometry.local.position = {lx[i], ly[i], 0.005};
    w.entity(cap).material = Material::named("rubber", 0.1, 0.1, 0.1, 1100);
    w.addRelation(RelationType::Supports, cap, legs[i]);
  }
  Id ring = w.addEntity("footring", "furniture.part", root);
  w.entity(ring).geometry = Geometry::torus(0.16, 0.008);
  w.entity(ring).geometry.local.position = {0, 0, 0.33};
  w.entity(ring).material = Material::named("steel", 0.6, 0.6, 0.62, 7850);
  for (int i = 0; i < 4; ++i) w.addRelation(RelationType::AttachedTo, ring, legs[i]);
  w.addRelation(RelationType::ArticulatesAt, seat, root, {{"axis", "z"}, {"joint", "swivel"}});
  w.entity(root).state.vars["seat_height_m"] = 0.68;
  w.addBehaviour(seat, BehaviourType::Rotate, "swivel_deg", {{"rate_deg_per_s", 30.0}});
  w.setDuration(4.0);
  w.addKeyframe(2.0, root, "seat_height_m", Value{0.72});
  return w;
}

static World buildRoom() {
  World w("sample-B");
  Id root = w.addEntity("room", "architecture");
  Id floor = w.addEntity("floor", "architecture.part", root);
  w.entity(floor).geometry = Geometry::box(4.0, 5.0, 0.1);
  w.entity(floor).material = Material::named("concrete", 0.7, 0.7, 0.68, 2400);
  const char* wallNames[4] = {"wall_north", "wall_south", "wall_east", "wall_west"};
  Id walls[4];
  for (int i = 0; i < 4; ++i) {
    walls[i] = w.addEntity(wallNames[i], "architecture.part", root);
    w.entity(walls[i]).geometry = (i < 2) ? Geometry::box(4.0, 0.2, 2.7) : Geometry::box(0.2, 5.0, 2.7);
    w.entity(walls[i]).material = Material::named("plaster", 0.9, 0.9, 0.88, 800);
    w.addRelation(RelationType::Supports, floor, walls[i]);
  }
  w.addRelation(RelationType::Adjacent, walls[0], walls[2]);
  w.addRelation(RelationType::Adjacent, walls[0], walls[3]);
  w.addRelation(RelationType::Adjacent, walls[1], walls[2]);
  w.addRelation(RelationType::Adjacent, walls[1], walls[3]);
  Id door = w.addEntity("door", "architecture.part", walls[1]);
  w.entity(door).geometry = Geometry::box(0.9, 0.05, 2.1);
  w.entity(door).material = Material::named("oak", 0.5, 0.33, 0.18, 750);
  w.addRelation(RelationType::AttachedTo, door, walls[1]);
  w.addRelation(RelationType::ArticulatesAt, door, walls[1], {{"axis", "z"}, {"joint", "hinge"}});
  w.addBehaviour(door, BehaviourType::Hinge, "open_deg", {{"min_deg", 0.0}, {"max_deg", 90.0}, {"period_s", 6.0}});
  Id window = w.addEntity("window", "architecture.part", walls[0]);
  w.entity(window).geometry = Geometry::box(1.2, 0.05, 1.0);
  w.entity(window).material = Material::named("glass", 0.8, 0.9, 1.0, 2500);
  w.addRelation(RelationType::Inside, window, walls[0]);
  w.entity(root).state.vars["occupancy"] = std::int64_t{0};
  w.setDuration(8.0);
  w.addKeyframe(1.0, root, "occupancy", Value{std::int64_t{2}});
  return w;
}

static World buildPistonAssembly() {
  World w("sample-C");
  Id root = w.addEntity("engine_assembly", "machine");
  Id block = w.addEntity("block", "machine.part", root);
  w.entity(block).geometry = Geometry::box(0.5, 0.3, 0.35);
  w.entity(block).material = Material::named("cast_iron", 0.35, 0.35, 0.37, 7200);
  Id crank = w.addEntity("crankshaft", "machine.part", root);
  w.entity(crank).geometry = Geometry::cylinder(0.03, 0.5);
  w.entity(crank).geometry.local.rotation_deg = {0, 90, 0};
  w.entity(crank).material = Material::named("forged_steel", 0.5, 0.5, 0.52, 7850);
  w.addRelation(RelationType::Inside, crank, block);
  w.addBehaviour(crank, BehaviourType::Rotate, "angle_deg", {{"rate_deg_per_s", 720.0}});
  const double phase[4] = {0.0, 0.25, 0.125, 0.375};
  for (int i = 0; i < 4; ++i) {
    Id piston = w.addEntity("piston_" + std::to_string(i + 1), "machine.part", root);
    w.entity(piston).geometry = Geometry::cylinder(0.04, 0.06);
    w.entity(piston).geometry.local.position = {-0.18 + 0.12 * i, 0, 0.2};
    w.entity(piston).material = Material::named("aluminium", 0.75, 0.75, 0.78, 2700);
    w.addRelation(RelationType::Inside, piston, block);
    w.addBehaviour(piston, BehaviourType::Oscillate, "stroke_m", {{"amplitude", 0.045}, {"period_s", 0.5}, {"phase_s", phase[i]}});
    Id rod = w.addEntity("connecting_rod_" + std::to_string(i + 1), "machine.part", root);
    w.entity(rod).geometry = Geometry::cylinder(0.01, 0.15);
    w.entity(rod).material = Material::named("forged_steel", 0.5, 0.5, 0.52, 7850);
    w.addRelation(RelationType::Drives, crank, rod);
    w.addRelation(RelationType::ArticulatesAt, rod, piston, {{"joint", "wrist_pin"}});
    w.addRelation(RelationType::ArticulatesAt, rod, crank, {{"joint", "big_end"}});
    Id valve = w.addEntity("valve_" + std::to_string(i + 1), "machine.part", block);
    w.entity(valve).geometry = Geometry::cylinder(0.008, 0.09);
    w.entity(valve).material = Material::named("steel", 0.6, 0.6, 0.62, 7850);
    w.addBehaviour(valve, BehaviourType::Oscillate, "lift_m", {{"amplitude", 0.005}, {"period_s", 1.0}, {"phase_s", phase[i]}});
  }
  w.entity(root).state.vars["rpm"] = 120.0;
  w.setDuration(6.0);
  w.addKeyframe(3.0, root, "rpm", Value{240.0});
  return w;
}

static World buildSkeleton() {
  World w("sample-D");
  Id root = w.addEntity("skeleton", "anatomy");
  Id pelvis = w.addEntity("pelvis", "anatomy.part", root);
  w.entity(pelvis).geometry = Geometry::box(0.28, 0.16, 0.18);
  w.entity(pelvis).material = Material::named("bone", 0.93, 0.9, 0.82, 1900);
  Id prev = pelvis;
  for (int i = 1; i <= 3; ++i) {
    Id seg = w.addEntity("spine_segment_" + std::to_string(i), "anatomy.part", prev);
    w.entity(seg).geometry = Geometry::cylinder(0.02, 0.15);
    w.entity(seg).geometry.local.position = {0, 0, 0.15 * i};
    w.entity(seg).material = Material::named("bone", 0.93, 0.9, 0.82, 1900);
    w.addRelation(RelationType::ArticulatesAt, seg, prev, {{"joint", "intervertebral"}});
    prev = seg;
  }
  Id skull = w.addEntity("skull", "anatomy.part", prev);
  w.entity(skull).geometry = Geometry::sphere(0.095);
  w.entity(skull).material = Material::named("bone", 0.93, 0.9, 0.82, 1900);
  w.addRelation(RelationType::ArticulatesAt, skull, prev, {{"joint", "atlanto_occipital"}});
  const char* side[2] = {"left", "right"};
  const double sx[2] = {-0.1, 0.1};
  for (int s = 0; s < 2; ++s) {
    Id femur = w.addEntity(std::string("femur_") + side[s], "anatomy.part", pelvis);
    w.entity(femur).geometry = Geometry::cylinder(0.018, 0.45);
    w.entity(femur).geometry.local.position = {sx[s], 0, -0.3};
    w.entity(femur).material = Material::named("bone", 0.93, 0.9, 0.82, 1900);
    w.addRelation(RelationType::ArticulatesAt, femur, pelvis, {{"joint", "hip"}});
    Id tibia = w.addEntity(std::string("tibia_") + side[s], "anatomy.part", femur);
    w.entity(tibia).geometry = Geometry::cylinder(0.015, 0.42);
    w.entity(tibia).geometry.local.position = {sx[s], 0, -0.75};
    w.entity(tibia).material = Material::named("bone", 0.93, 0.9, 0.82, 1900);
    w.addRelation(RelationType::ArticulatesAt, tibia, femur, {{"joint", "knee"}});
    w.addBehaviour(tibia, BehaviourType::Hinge, "flex_deg", {{"min_deg", 0.0}, {"max_deg", 60.0}, {"period_s", 1.2}});
    Id foot = w.addEntity(std::string("foot_") + side[s], "anatomy.part", tibia);
    w.entity(foot).geometry = Geometry::box(0.09, 0.25, 0.05);
    w.entity(foot).material = Material::named("bone", 0.93, 0.9, 0.82, 1900);
    w.addRelation(RelationType::Supports, foot, tibia);
  }
  w.entity(root).state.vars["gait_phase"] = std::int64_t{0};
  w.setDuration(2.4);
  w.addKeyframe(0.6, root, "gait_phase", Value{std::int64_t{1}});
  return w;
}

// ------------------------------------------------------------------ the ONE generic proof
// Returns the names of the checks that FAILED (empty == world inhabits the representation).
// `record` controls whether results are pushed into the global report (false for fault-injection runs).
static std::vector<std::string> proveInhabits(World w, const std::string& tag, bool record) {
  std::vector<std::string> failed;
  auto C = [&](const std::string& n, bool ok, const std::string& d = "") {
    if (record) check(tag + "." + n, ok, d);
    if (!ok) failed.push_back(n);
  };

  // P1 exactly one root, and it is a whole with at least three parts
  auto roots = w.roots();
  C("P1_single_root_with_parts", roots.size() == 1 && w.descendants(roots[0]).size() >= 3,
    "roots=" + std::to_string(roots.size()));
  Id root = roots.empty() ? kNoId : roots[0];

  // P2 nesting: at least one entity at depth >= 2 (an assembly inside the whole)
  int maxDepth = 0;
  for (auto& [id, e] : w.entities()) maxDepth = std::max(maxDepth, w.depth(id));
  C("P2_assembly_nesting_depth_ge_2", maxDepth >= 2, "maxDepth=" + std::to_string(maxDepth));

  // P3 both relationship families are present
  bool spatial = false, functional = false;
  for (auto& [id, r] : w.relations()) {
    if (familyOf(r.type) == RelationFamily::Spatial) spatial = true; else functional = true;
  }
  C("P3_spatial_and_functional_relations", spatial && functional);

  // P4 every part (non-root) has geometry with strictly positive finite dimensions
  bool geomOk = true; std::string geomDetail;
  for (auto& [id, e] : w.entities()) {
    if (id == root) continue;
    if (e.geometry.type == GeometryType::None || e.geometry.dims.empty()) { geomOk = false; geomDetail = e.name + ":none"; break; }
    for (auto& [k, v] : e.geometry.dims) if (!(v > 0.0) || !std::isfinite(v)) { geomOk = false; geomDetail = e.name + ":" + k; }
  }
  C("P4_parts_have_positive_geometry", geomOk, geomDetail);

  // P5 every part has a named material
  bool matOk = true;
  for (auto& [id, e] : w.entities()) if (id != root && e.material.name.empty()) matOk = false;
  C("P5_parts_have_material", matOk);

  // P6 at least one enabled behaviour
  int enabled = 0; for (auto& [id, b] : w.behaviours()) if (b.enabled) ++enabled;
  C("P6_has_enabled_behaviour", enabled >= 1);

  // P7 at least one state variable somewhere
  int vars = 0; for (auto& [id, e] : w.entities()) vars += (int)e.state.vars.size();
  C("P7_has_state_variable", vars >= 1);

  // P8 timeline with duration and an in-range keyframe
  const Timeline& tl = w.timeline();
  bool kfOk = tl.duration_s > 0 && !tl.keys.empty();
  for (auto& k : tl.keys) if (k.t < 0 || k.t > tl.duration_s) kfOk = false;
  C("P8_timeline_with_keyframe", kfOk, "duration=" + std::to_string(tl.duration_s) + " keys=" + std::to_string(tl.keys.size()));

  // P9 time changes something: a behaviour-driven variable differs between t=0 and t=0.37*duration
  Snapshot s0 = w.stateAt(0.0), s1 = w.stateAt(0.37 * tl.duration_s);
  bool timeChanges = false;
  for (auto& [id, b] : w.behaviours()) {
    if (!b.enabled) continue;
    auto a = s0.states[b.target].vars.find(b.state_var);
    auto c = s1.states[b.target].vars.find(b.state_var);
    if (a != s0.states[b.target].vars.end() && c != s1.states[b.target].vars.end() && !(a->second == c->second)) timeChanges = true;
  }
  C("P9_behaviour_changes_state_over_time", timeChanges);

  // P10 keyframes take effect: at t=duration every keyframe's value is present in the snapshot
  Snapshot sEnd = w.stateAt(tl.duration_s);
  bool kfApplied = !tl.keys.empty();
  for (auto& k : tl.keys) {
    auto it = sEnd.states[k.target].vars.find(k.var);
    if (it == sEnd.states[k.target].vars.end() || !(it->second == k.value)) kfApplied = false;
  }
  C("P10_keyframes_apply_at_end", kfApplied);

  // P11 structurally valid
  auto problems = w.validate();
  std::string pd; for (auto& p : problems) pd += p.code + " ";
  C("P11_validate_clean", problems.empty(), pd);

  // P12 JSON round trip is byte-identical
  std::string j1 = w.toJson();
  World w2 = World::fromJson(j1);
  C("P12_json_round_trip_identical", w2.toJson() == j1);

  // P13 a dimension edit on one leaf changes only that leaf, keeps every id
  Id leaf = kNoId; std::string dimKey;
  for (auto& [id, e] : w.entities()) {
    if (id != root && e.children.empty() && !e.geometry.dims.empty()) { leaf = id; dimKey = e.geometry.dims.begin()->first; break; }
  }
  std::set<Id> idsBefore; for (auto& [id, e] : w.entities()) idsBefore.insert(id);
  std::map<Id, std::string> perEntityBefore; for (auto& [id, e] : w.entities()) perEntityBefore[id] = w.entityJson(id);
  double oldDim = w.entity(leaf).geometry.dims[dimKey];
  std::string contentBefore = w.toJson();
  Transformation tr = w.apply(TransformationType::SetDimension, leaf, dimKey, Value{oldDim * 1.25}, "proof edit");
  bool onlyTarget = tr.affected.size() == 1 && tr.affected[0] == leaf;
  bool idsKept = true; for (Id id : idsBefore) if (!w.hasEntity(id)) idsKept = false;
  bool othersSame = true;
  for (auto& [id, before] : perEntityBefore) if (id != leaf && w.entityJson(id) != before) othersSame = false;
  bool changed = std::fabs(w.entity(leaf).geometry.dims[dimKey] - oldDim * 1.25) < 1e-12;
  C("P13_local_edit_affects_only_target", onlyTarget && idsKept && othersSame && changed,
    std::string("affected=") + std::to_string(tr.affected.size()) + " idsKept=" + (idsKept ? "1" : "0") + " othersSame=" + (othersSame ? "1" : "0"));
  std::string contentAfter = w.toJson();

  // P14 undo restores the exact pre-edit bytes; redo restores the exact post-edit bytes
  bool undone = w.undo();
  bool undoExact = undone && w.toJson() == contentBefore;
  bool redone = w.redo();
  bool redoExact = redone && w.toJson() == contentAfter;
  C("P14_undo_redo_byte_exact", undoExact && redoExact && w.versionCount() == 1);

  // P15 removing an assembly node removes its subtree and touching relations, stays valid, and undoes exactly
  Id assemblyNode = kNoId;
  for (auto& [id, e] : w.entities()) if (id != root && !e.children.empty()) { assemblyNode = id; break; }
  if (assemblyNode == kNoId) {   // no nested assembly with children beyond root: remove a leaf with relations instead
    for (auto& [id, e] : w.entities()) if (id != root) { assemblyNode = id; break; }
  }
  auto subtree = w.descendants(assemblyNode); subtree.push_back(assemblyNode);
  std::set<Id> expected(subtree.begin(), subtree.end());
  for (auto& [rid, r] : w.relations()) if (expected.count(r.from) || expected.count(r.to)) expected.insert(rid);
  std::string beforeRemove = w.toJson();
  Transformation rm = w.removeEntity(assemblyNode, "proof removal");
  std::set<Id> affectedSet(rm.affected.begin(), rm.affected.end());
  bool coversSubtree = true; for (Id id : expected) if (!affectedSet.count(id)) coversSubtree = false;
  bool gone = true; for (Id id : subtree) if (w.hasEntity(id)) gone = false;
  bool stillValid = w.validate().empty();
  bool undoRm = w.undo() && w.toJson() == beforeRemove;
  C("P15_remove_subtree_valid_and_undoable", coversSubtree && gone && stillValid && undoRm,
    std::string("coversSubtree=") + (coversSubtree ? "1" : "0") + " gone=" + (gone ? "1" : "0") + " valid=" + (stillValid ? "1" : "0"));

  return failed;
}

static bool failedContains(const std::vector<std::string>& f, const std::string& name) {
  for (auto& x : f) if (x == name) return true;
  return false;
}

// ------------------------------------------------------------------ domain-free scan
static int countDomainWords(const std::string& path, std::string& hitsOut) {
  static const char* words[] = {"stool", "seat", "footring", "piston", "crankshaft", "engine", "skeleton", "bone", "femur",
                                "room", "wall", "door", "window", "house", "car", "motorcycle", "stadium", "anatomy", "furniture"};
  std::ifstream in(path); std::stringstream ss; ss << in.rdbuf(); std::string text = ss.str();
  for (auto& c : text) c = (char)std::tolower((unsigned char)c);
  int hits = 0;
  for (const char* wd : words) {
    std::string w(wd); size_t pos = 0; int n = 0;
    while ((pos = text.find(w, pos)) != std::string::npos) { ++n; pos += w.size(); }
    if (n) { hits += n; hitsOut += w + "=" + std::to_string(n) + " "; }
  }
  return hits;
}

// ------------------------------------------------------------------ main
int main(int argc, char** argv) {
  if (argc < 4) { std::fprintf(stderr, "usage: %s <world.hpp> <this-test.cpp> <result.json>\n", argv[0]); return 2; }
  const std::string headerPath = argv[1], testPath = argv[2], resultPath = argv[3];

  // --- the four worlds through the ONE proof
  std::vector<std::pair<std::string, std::function<World()>>> samples = {
    {"A_stool", buildStool}, {"B_room", buildRoom}, {"C_piston_assembly", buildPistonAssembly}, {"D_skeleton", buildSkeleton}};
  for (auto& [tag, build] : samples) {
    auto failed = proveInhabits(build(), tag, true);
    check(tag + ".ALL_P_CHECKS", failed.empty(), std::to_string(failed.size()) + " failed");
  }

  // --- same representation: the four worlds together use every layer of the 4D definition
  {
    std::set<std::string> layers;
    for (auto& [tag, build] : samples) {
      World w = build();
      if (!w.entities().empty()) layers.insert("geometry"), layers.insert("semantic_parts");
      if (!w.relations().empty()) layers.insert("relationships");
      if (!w.behaviours().empty()) layers.insert("behaviour");
      for (auto& [id, e] : w.entities()) if (!e.state.vars.empty()) layers.insert("state");
      if (w.timeline().duration_s > 0) layers.insert("time");
      World edited = w; Id anyLeaf = kNoId; std::string k;
      for (auto& [id, e] : edited.entities()) if (e.children.empty() && !e.geometry.dims.empty()) { anyLeaf = id; k = e.geometry.dims.begin()->first; break; }
      if (anyLeaf != kNoId) { edited.apply(TransformationType::SetDimension, anyLeaf, k, Value{1.0}); if (edited.versionCount() == 1) layers.insert("transformation"); }
    }
    check("ALL.seven_4d_layers_present", layers.size() == 7, std::to_string(layers.size()) + " layers");
  }

  // --- detection power: each injected fault must turn the NAMED check red (results not recorded as proofs)
  {
    World w = buildStool();
    w.addRelation(RelationType::AttachedTo, w.roots()[0], 999999);
    auto f = proveInhabits(w, "F1", false);
    detection("F1_dangling_relation_turns_P11_red", failedContains(f, "P11_validate_clean"));
  }
  {
    World w = buildPistonAssembly();
    for (auto& [id, b] : w.behaviours()) w.setBehaviourEnabled(id, false);
    auto f = proveInhabits(w, "F2", false);
    detection("F2_all_behaviours_disabled_turns_P6_and_P9_red", failedContains(f, "P6_has_enabled_behaviour") && failedContains(f, "P9_behaviour_changes_state_over_time"));
  }
  {
    World w = buildRoom();
    w.clearKeyframes();
    auto f = proveInhabits(w, "F3", false);
    detection("F3_no_keyframes_turns_P8_red", failedContains(f, "P8_timeline_with_keyframe"));
  }
  {
    World w = buildSkeleton();
    std::string j = w.toJson();
    size_t pos = j.find("\"femur_left\"");
    bool tamperedDetected = false;
    if (pos != std::string::npos) { j.replace(pos, std::string("\"femur_left\"").size(), "\"femur_LEFT\""); tamperedDetected = World::fromJson(j).toJson() != w.toJson(); }
    detection("F4_tampered_json_differs_after_round_trip", tamperedDetected, pos == std::string::npos ? "anchor not found" : "");
  }
  {
    World w = buildRoom();
    for (auto& [id, e] : w.entities()) if (e.name == "door") { w.entity(id).geometry.dims["x"] = -0.9; break; }
    auto f = proveInhabits(w, "F5", false);
    bool flagged = false; for (auto& p : w.validate()) if (p.code == "GEOMETRY_NONPOSITIVE_DIM") flagged = true;
    detection("F5_negative_dimension_turns_P4_red_and_is_flagged", failedContains(f, "P4_parts_have_positive_geometry") && flagged);
  }
  {
    World w = buildStool();
    Id root = w.roots()[0]; Id leaf = kNoId;
    for (auto& [id, e] : w.entities()) if (e.children.empty()) { leaf = id; break; }
    w.entity(root).parent = leaf;   // deliberate cycle
    bool flagged = false; for (auto& p : w.validate()) if (p.code == "HIERARCHY_CYCLE") flagged = true;
    detection("F6_hierarchy_cycle_flagged_by_validate", flagged);
  }

  // --- domain-free core header; negative control = this file, which contains the words
  {
    std::string hitsHeader, hitsTest;
    int h = countDomainWords(headerPath, hitsHeader);
    int t = countDomainWords(testPath, hitsTest);
    check("CORE.header_is_domain_free", h == 0, "hits: " + hitsHeader);
    detection("SCAN_negative_control_test_file_has_domain_words", t > 0, "hits=" + std::to_string(t));
  }

  // --- summary + JSON result
  int pass = 0, fail = 0, red = 0, notRed = 0;
  for (auto& r : g_results) (r.pass ? pass : fail)++;
  for (auto& r : g_detection) (r.pass ? red : notRed)++;
  std::printf("TOTAL checks=%zu PASS=%d FAIL=%d | detection controls=%zu RED-AS-EXPECTED=%d DETECTION-FAILURE=%d\n",
              g_results.size(), pass, fail, g_detection.size(), red, notRed);
  {
    std::ofstream out(resultPath);
    out << "{\n  \"checks\": [\n";
    for (size_t i = 0; i < g_results.size(); ++i) {
      out << "    {\"name\": \"" << g_results[i].name << "\", \"pass\": " << (g_results[i].pass ? "true" : "false") << "}" << (i + 1 < g_results.size() ? "," : "") << "\n";
    }
    out << "  ],\n  \"detection_controls\": [\n";
    for (size_t i = 0; i < g_detection.size(); ++i) {
      out << "    {\"name\": \"" << g_detection[i].name << "\", \"went_red_as_expected\": " << (g_detection[i].pass ? "true" : "false") << "}" << (i + 1 < g_detection.size() ? "," : "") << "\n";
    }
    out << "  ],\n  \"summary\": {\"checks\": " << g_results.size() << ", \"pass\": " << pass << ", \"fail\": " << fail
        << ", \"detection_controls\": " << g_detection.size() << ", \"red_as_expected\": " << red << ", \"detection_failures\": " << notRed << "}\n}\n";
  }
  return (fail == 0 && notRed == 0) ? 0 : 1;
}
