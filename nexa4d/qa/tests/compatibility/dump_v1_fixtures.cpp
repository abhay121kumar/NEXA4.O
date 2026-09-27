// Writes the four Phase 1 sample worlds in their ORIGINAL v1 format (nexa-world-v1) using the Phase 1 header,
// producing real "old saved worlds" for the migration/compatibility tests. The builders are a verbatim copy of
// the Phase 1 fixtures (tests/phase1_representation_tests.cpp is left untouched so its recorded sha stays valid).
// Usage: dump_v1_fixtures.exe <output-dir>
#include "nexa/world.hpp"   // Phase 1 single header (tests/history/phase1/include), kept as history
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

using namespace nexa::world;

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
    Id cap = w.addEntity("foot_cap_" + std::to_string(i + 1), "furniture.part", legs[i]);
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

int main(int argc, char** argv) {
  if (argc < 2) { std::fprintf(stderr, "usage: dump_v1_fixtures <output-dir>\n"); return 2; }
  std::filesystem::path dir = argv[1];
  std::filesystem::create_directories(dir);
  struct S { const char* file; World (*build)(); } samples[] = {
    {"stool.json", buildStool}, {"room.json", buildRoom}, {"piston_assembly.json", buildPistonAssembly}, {"skeleton.json", buildSkeleton}};
  for (auto& s : samples) {
    std::ofstream out(dir / s.file, std::ios::binary);
    out << s.build().toJson() << "\n";
    std::printf("wrote %s\n", (dir / s.file).string().c_str());
  }
  return 0;
}
