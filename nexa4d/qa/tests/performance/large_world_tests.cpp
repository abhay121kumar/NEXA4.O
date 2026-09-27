// Phase 1A performance/compatibility - large synthetic worlds validate and serialize (written before the implementation).
// Usage: large_world_tests.exe <result.json> [entity_count=50000]
#include "nexa/world/world.hpp"
#include "nexa/transactions/changeset.hpp"
#include "nexa/transactions/transaction_log.hpp"
#include "../support/harness.hpp"
#include <string>

using namespace nexa::foundation;
using namespace nexa::world;

int main(int argc, char** argv) {
  nexa::test::Harness H;
  const std::string result = argc > 1 ? argv[1] : "large-world-result.json";
  const std::size_t N = argc > 2 ? std::stoul(argv[2]) : 50000;

  World w("synthetic");
  nexa::test::Stopwatch build;
  Id root = w.addEntity("root", "synthetic");
  std::vector<Id> level1; // 100 assemblies, each with N/100 parts
  const std::size_t groups = 100, perGroup = N / groups;
  PropertyBag g; g.set("primitive", std::string("box")); g.set("x", metres(0.1)); g.set("y", metres(0.1)); g.set("z", metres(0.1));
  PropertyBag m; m.set("name", std::string("generic")); m.set("color", Vec3{0.5, 0.5, 0.5}); m.set("density", Quantity{1000.0, Unit::KilogramPerCubicMetre}); m.set("roughness", 0.5); m.set("metallic", 0.0);
  Id prevInGroup = kNoId;
  for (std::size_t i = 0; i < groups; ++i) {
    Id asm_ = w.addEntity("assembly_" + std::to_string(i), "synthetic.assembly", root); level1.push_back(asm_);
    prevInGroup = kNoId;
    for (std::size_t j = 0; j < perGroup; ++j) {
      Id p = w.addEntity("part_" + std::to_string(i) + "_" + std::to_string(j), "synthetic.part", asm_);
      w.entity(p).local.position = {double(j) * 0.11, double(i) * 0.11, 0.0};
      w.addComponent(p, "geometry", g);
      if (j % 4 == 0) w.addComponent(p, "material", m);
      if (prevInGroup != kNoId) w.addRelation(RelationType::Adjacent, prevInGroup, p);
      if (j % 10 == 0) w.addRelation(RelationType::Supports, asm_, p);
      prevInGroup = p;
    }
  }
  w.entity(root).state.set("scale", 1.0);
  w.addBehaviour(level1[0], BehaviourType::Rotate, "spin_deg", {{"rate_deg_per_s", 10.0}});
  w.setDuration(10.0);
  H.timing("build_ms", build.ms());
  const std::size_t entityCount = w.entities().size();
  H.check("large.entity_count", entityCount == 1 + groups + groups * perGroup, std::to_string(entityCount));

  nexa::test::Stopwatch v; auto problems = w.validate(); H.timing("validate_ms", v.ms());
  H.check("large.validates_clean", problems.empty(), std::to_string(problems.size()) + " problems");

  nexa::test::Stopwatch s; std::string text = w.dump(); H.timing("serialize_ms", s.ms());
  H.check("large.serializes", text.size() > 1000000, std::to_string(text.size()) + " bytes");

  nexa::test::Stopwatch d; World back = World::fromString(text); H.timing("deserialize_ms", d.ms());
  nexa::test::Stopwatch hsh; std::uint64_t h1 = w.contentHash(), h2 = back.contentHash(); H.timing("hash_both_ms", hsh.ms());
  H.check("large.round_trip_identical_hash", h1 == h2 && back.entities().size() == entityCount);

  // one local edit in a large world must stay local
  nexa::transactions::TransactionLog log; Id target = w.descendants(level1[5])[7];
  nexa::test::Stopwatch e; nexa::transactions::WorldChangeSet cs; cs.ops.push_back(nexa::transactions::ops::setNumber(target, "frame.position.z", 0.5));
  auto r = log.apply(w, cs); H.timing("local_edit_ms", e.ms());
  H.check("large.local_edit_affects_one_entity", r.ok() && r.value().affected.size() == 1 && r.value().affected[0] == target);
  nexa::test::Stopwatch u; bool undone = log.undo(w); H.timing("undo_ms", u.ms());
  H.check("large.undo_restores_hash", undone && w.contentHash() == h1);

  double total = 0; for (auto& t : H.timings_ms) total += t.second;
  H.check("large.total_time_under_120s", total < 120000.0, std::to_string(total) + " ms");
  return H.finish(result);
}
