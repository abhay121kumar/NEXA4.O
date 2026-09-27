// Diagnostic (not a test): reproduce the perf_kernel sequence and print what validate() reports after undoing a
// subtree removal. Compiled ad hoc into builds/tmp; never part of the product.
#include "nexa/runtime/kernel.hpp"
#include <cstdio>
using namespace nexa::foundation; using namespace nexa::world; using namespace nexa::transactions; using namespace nexa::runtime;
int main() {
  const std::size_t N = 2000;   // smaller, same structure
  World w("diag"); Id root = w.addEntity("root", "synthetic");
  PropertyBag g; g.set("primitive", std::string("box")); g.set("x", metres(0.1)); g.set("y", metres(0.1)); g.set("z", metres(0.1));
  std::vector<Id> asms;
  for (std::size_t i = 0; i < 100; ++i) { Id a = w.addEntity("assembly_" + std::to_string(i), "synthetic.assembly", root); asms.push_back(a);
    for (std::size_t j = 0; j < N / 100; ++j) { Id p = w.addEntity("part", "synthetic.part", a); w.addComponent(p, "geometry", g); if (j > 0) w.addRelation(RelationType::Adjacent, p - 2, p); } }
  std::printf("initial: entities=%zu problems=%zu\n", w.entities().size(), w.validate().size());
  for (auto& p : w.validate()) std::printf("  initial %s %s\n", p.code.c_str(), p.detail.c_str());
  WorldKernel k(std::move(w), 1);
  Id target = k.view().descendants(asms[7])[3];
  WorldChangeSet cs; cs.ops.push_back(ops::setNumber(target, "frame.position.z", 0.5)); k.submit(cs); k.undo(); k.redo();
  WorldChangeSet add; for (int i = 0; i < 100; ++i) add.ops.push_back(ops::addEntity("new_" + std::to_string(i), "synthetic.part", asms[3])); auto r2 = k.submit(add);
  std::printf("after add: ok=%d entities=%zu\n", (int)r2.ok(), k.view().entities().size());
  std::uint64_t hBefore = k.view().contentHash();
  WorldChangeSet del; del.ops.push_back(ops::removeEntity(asms[9])); auto r3 = k.submit(del);
  std::printf("after remove: ok=%d entities=%zu affected=%zu\n", (int)r3.ok(), k.view().entities().size(), r3.ok() ? r3.value().affected.size() : 0);
  bool u = k.undo();
  std::printf("after undo: ok=%d entities=%zu expected=%zu hashEqual=%d\n", (int)u, k.view().entities().size(), 1 + 100 + N + 100, (int)(k.view().contentHash() == hBefore));
  auto probs = k.view().validate(); std::printf("problems=%zu\n", probs.size());
  std::size_t shown = 0; for (auto& p : probs) { if (shown++ < 12) std::printf("  %s %s\n", p.code.c_str(), p.detail.c_str()); }
  return 0;
}
