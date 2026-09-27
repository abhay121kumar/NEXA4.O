// Diagnostic only, not part of the suite: what actually happens to background work and to undo when instructions
// are spoken while refinement runs.
#include <cstdio>
#include <cmath>
#include "nexa/interaction/modification.hpp"
#include "nexa/runtime/kernel.hpp"
using namespace nexa::interaction;
using nexa::foundation::Id; using nexa::foundation::Json; using nexa::foundation::metres; using nexa::foundation::PropertyBag;
int main() {
  nexa::world::World w("scene");
  Id root = w.addEntity("building", "physical.assembly");
  Id classroom = w.addEntity("classroom", "physical.room", root);
  Id chair = w.addEntity("chair", "physical.assembly", classroom);
  Id library = w.addEntity("library", "physical.room", root);
  w.entity(library).local.position = {6.0, 0.0, 0.0};
  Id seat = w.addEntity("seat", "physical.part", chair);
  PropertyBag g; g.set("primitive", std::string("box")); g.set("x", metres(0.45)); g.set("y", metres(0.40));
  w.addComponent(seat, "geometry", g);
  w.entity(chair).state.set("seat_height_m", 0.45);
  Id legs[2];
  for (int i = 0; i < 2; ++i) {
    legs[i] = w.addEntity("leg_" + std::to_string(i + 1), "physical.part", chair);
    PropertyBag lg; lg.set("primitive", std::string("cylinder")); lg.set("radius", metres(0.02)); lg.set("height", metres(0.43));
    w.addComponent(legs[i], "geometry", lg);
    nexa::world::DependencyRule r; r.source_entity = chair; r.source_path = "state.seat_height_m";
    r.dependent_entity = legs[i]; r.dependent_path = "component:geometry.height"; r.factor = 1.0; r.offset = -0.02;
    w.addDependency(r);
  }
  const std::size_t base = w.entities().size();
  nexa::runtime::WorldKernel kernel(w, 2);
  for (int i = 0; i < 8; ++i)
    kernel.scheduleJob("refine", [chair, i](const std::atomic<bool>&) {
      nexa::transactions::WorldChangeSet cs; PropertyBag gg; gg.set("primitive", std::string("box")); gg.set("x", metres(0.05));
      for (int k = 0; k < 20; ++k) cs.ops.push_back(nexa::transactions::ops::addEntityWith("filler_" + std::to_string(i) + "_" + std::to_string(k), "physical.part", chair, {{"geometry", gg}}));
      return cs;
    });
  ModificationRequest rename = ModificationRequest::fromJson(Json{{"schema","nexa.modification.v1"},{"action","rename"},{"target","the seat"},{"text","wide seat"}});
  int ticks = 0;
  for (int step = 0; step < 3; ++step) {
    kernel.tick(8.0); ticks++;
    ModificationEngine engine(kernel.view());
    Proposal p = engine.propose(rename);
    std::printf("step %d: proposal ok=%d pending=%zu entities=%zu\n", step, (int)p.ok, kernel.pendingJobs(), kernel.view().entities().size());
    if (p.ok) kernel.submit(p.changes);
  }
  int guard = 0;
  while (kernel.pendingJobs() > 0 && guard++ < 2000) { kernel.tick(8.0); ticks++; }
  std::printf("after drain: ticks=%d entities=%zu expected=%zu name=%s\n", ticks, kernel.view().entities().size(), base + 160, kernel.view().entity(seat).name.c_str());
  kernel.undo();
  std::printf("after one undo: entities=%zu name=%s\n", kernel.view().entities().size(), kernel.view().entity(seat).name.c_str());
  return 0;
}
