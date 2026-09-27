// Phase 2 performance - transaction cost must be O(touched), not O(world), on the 50,000-entity world.
// Fixes the Phase 1A measured limitation (local edit 2,586 ms; undo 957 ms). Written before the implementation.
// Usage: kernel_perf_tests.exe <result.json> [entity_count=50000]
#include "nexa/runtime/kernel.hpp"
#include "../support/harness.hpp"
#include <string>

using namespace nexa::foundation;
using namespace nexa::world;
using namespace nexa::transactions;
using namespace nexa::runtime;

int main(int argc, char** argv) {
  nexa::test::Harness H;
  const std::string result = argc > 1 ? argv[1] : "kernel-perf-result.json";
  const std::size_t N = argc > 2 ? std::stoul(argv[2]) : 50000;

  World w("perf");
  Id root = w.addEntity("root", "synthetic");
  PropertyBag g; g.set("primitive", std::string("box")); g.set("x", metres(0.1)); g.set("y", metres(0.1)); g.set("z", metres(0.1));
  std::vector<Id> asms;
  // RUN 1 (2026-09-06) FAILED perf.world_intact_after_undo: this fixture built an INVALID world (1,800 dangling relations at
  // N=2000; ~49,700 at N=50000) because `p - 2` assumed ids advance by two per part; with relations allocated they
  // advance by three. The kernel restored the (invalid) world exactly; the check caught the fixture. Fixed by tracking
  // the previous part id explicitly, as tests/performance/large_world_tests.cpp does. Assertions unchanged.
  for (std::size_t i = 0; i < 100; ++i) {
    Id a = w.addEntity("assembly_" + std::to_string(i), "synthetic.assembly", root); asms.push_back(a);
    Id prev = kNoId;
    for (std::size_t j = 0; j < N / 100; ++j) { Id p = w.addEntity("part", "synthetic.part", a); w.addComponent(p, "geometry", g); if (prev != kNoId) w.addRelation(RelationType::Adjacent, prev, p); prev = p; }
  }
  WorldKernel k(std::move(w), 0);
  Id target = k.view().descendants(asms[7])[3];

  nexa::test::Stopwatch e; WorldChangeSet cs; cs.ops.push_back(ops::setNumber(target, "frame.position.z", 0.5)); auto r = k.submit(cs); double editMs = e.ms(); H.timing("local_edit_ms", editMs);
  H.check("perf.local_edit_under_50ms_on_50k", r.ok() && editMs < 50.0, std::to_string(editMs));
  H.check("perf.local_edit_affects_one_entity", r.ok() && r.value().affected.size() == 1);

  nexa::test::Stopwatch u; bool undone = k.undo(); double undoMs = u.ms(); H.timing("undo_ms", undoMs);
  H.check("perf.undo_under_50ms_on_50k", undone && undoMs < 50.0, std::to_string(undoMs));
  nexa::test::Stopwatch rd; bool redone = k.redo(); double redoMs = rd.ms(); H.timing("redo_ms", redoMs);
  H.check("perf.redo_under_50ms_on_50k", redone && redoMs < 50.0, std::to_string(redoMs));

  // structural edit: add 100 entities with components in one change set
  WorldChangeSet add; for (int i = 0; i < 100; ++i) { add.ops.push_back(ops::addEntity("new_" + std::to_string(i), "synthetic.part", asms[3])); }
  nexa::test::Stopwatch s; auto r2 = k.submit(add); double addMs = s.ms(); H.timing("add_100_entities_ms", addMs);
  H.check("perf.add_100_entities_under_50ms", r2.ok() && addMs < 50.0, std::to_string(addMs));

  // removal of a 500-part assembly (cascade) and its undo
  nexa::test::Stopwatch rm; WorldChangeSet del; del.ops.push_back(ops::removeEntity(asms[9])); auto r3 = k.submit(del); double rmMs = rm.ms(); H.timing("remove_500_subtree_ms", rmMs);
  nexa::test::Stopwatch ru; bool undone2 = k.undo(); double ru2 = ru.ms(); H.timing("undo_remove_500_ms", ru2);
  H.check("perf.remove_and_undo_subtree_under_250ms", r3.ok() && undone2 && rmMs < 250.0 && ru2 < 250.0, std::to_string(rmMs) + "/" + std::to_string(ru2));
  H.check("perf.world_intact_after_undo", k.view().entities().size() == 1 + 100 + N + 100 && k.view().validate().empty());

  nexa::test::Stopwatch sn; auto snap = k.snapshot(); double snapMs = sn.ms(); H.timing("snapshot_50k_ms", snapMs);
  H.check("perf.snapshot_reported", snap != nullptr);

  nexa::test::Stopwatch dy; auto dyn = k.dynamicStateAt(1.0); double dynMs = dy.ms(); H.timing("dynamic_state_ms", dynMs);
  H.check("perf.dynamic_state_under_5ms_when_no_behaviours", dynMs < 5.0 && dyn.empty(), std::to_string(dynMs));

  return H.finish(result);
}
