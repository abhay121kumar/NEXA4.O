// Phase 1A unit tests - transactions, change sets, dependency-driven edits, undo/redo (written before the implementation).
// Usage: transactions_tests.exe <result.json>
#include "nexa/world/world.hpp"
#include "nexa/world/events.hpp"
#include "nexa/transactions/changeset.hpp"
#include "nexa/transactions/transaction_log.hpp"
#include "../support/harness.hpp"
#include <cmath>
#include <set>

using namespace nexa::foundation;
using namespace nexa::world;
using namespace nexa::transactions;

// A generic assembly: a top plate whose height drives four supports through dependency rules.
struct Fixture { World w; Id root, plate, supports[4], ring; Id rules[4]; Id rangeConstraint; };
static Fixture build() {
  Fixture f; f.w = World("txn");
  f.root = f.w.addEntity("assembly", "test");
  f.plate = f.w.addEntity("plate", "test.part", f.root);
  PropertyBag pg; pg.set("primitive", std::string("cylinder")); pg.set("radius", metres(0.17)); pg.set("height", metres(0.03));
  f.w.addComponent(f.plate, "geometry", pg);
  f.w.entity(f.root).state.set("plate_height_m", 0.68);
  for (int i = 0; i < 4; ++i) {
    f.supports[i] = f.w.addEntity("support_" + std::to_string(i + 1), "test.part", f.root);
    PropertyBag g; g.set("primitive", std::string("cylinder")); g.set("radius", metres(0.012)); g.set("height", metres(0.66));
    f.w.addComponent(f.supports[i], "geometry", g);
    f.w.addRelation(RelationType::Supports, f.supports[i], f.plate);
    DependencyRule r; r.source_entity = f.root; r.source_path = "state.plate_height_m"; r.dependent_entity = f.supports[i]; r.dependent_path = "component:geometry.height"; r.factor = 1.0; r.offset = -0.02;
    f.rules[i] = f.w.addDependency(r);
  }
  f.ring = f.w.addEntity("ring", "test.part", f.root);
  PropertyBag rg; rg.set("primitive", std::string("torus")); rg.set("major_radius", metres(0.16)); rg.set("minor_radius", metres(0.008));
  f.w.addComponent(f.ring, "geometry", rg);
  Constraint c; c.type = ConstraintType::Range; c.entity_a = f.root; c.path_a = "state.plate_height_m"; c.min = 0.40; c.max = 0.90; c.message = "plate height within 0.40..0.90 m";
  f.rangeConstraint = f.w.addConstraint(c);
  return f;
}

int main(int argc, char** argv) {
  nexa::test::Harness H;
  const std::string result = argc > 1 ? argv[1] : "transactions-result.json";

  // ---- T1 apply a change set; events; transaction number; affected set
  { Fixture f = build(); TransactionLog log; EventSink sink; std::vector<WorldEvent> got; sink.subscribe([&](const WorldEvent& e) { got.push_back(e); });
    WorldChangeSet cs; cs.description = "raise plate"; cs.ops.push_back(ops::setNumber(f.root, "state.plate_height_m", 0.72));
    std::string before = f.w.canonicalDump();
    auto r = log.apply(f.w, cs, &sink);
    H.check("txn.apply_succeeds", r.ok(), r.ok() ? "" : r.error().code + " " + r.error().detail);
    if (r.ok()) {
      const AppliedChange& a = r.value();
      std::set<Id> affected(a.affected.begin(), a.affected.end());
      bool hasAll = affected.count(f.root) == 1; for (Id s : f.supports) if (!affected.count(s)) hasAll = false;
      H.check("txn.affected_is_target_plus_dependents", hasAll && affected.size() == 5 && !affected.count(f.ring));
      H.check("txn.dependent_changes_reported_with_rule", a.dependent_changes.size() == 4 && a.dependent_changes[0].rule != kNoId && std::fabs(a.dependent_changes[0].after - 0.70) < 1e-12 && std::fabs(a.dependent_changes[0].before - 0.66) < 1e-12);
      bool supportsUpdated = true; for (Id s : f.supports) { auto h = f.w.readNumber(s, "component:geometry.height"); if (!h || std::fabs(*h - 0.70) > 1e-12) supportsUpdated = false; }
      H.check("txn.dependency_propagated_to_world", supportsUpdated);
      H.check("txn.transaction_number_incremented", a.transaction_number == 1 && f.w.meta().transaction_number == 1);
      bool sawApplied = false, sawDependent = false; for (auto& e : got) { if (e.kind == WorldEventKind::TransactionApplied) sawApplied = true; if (e.kind == WorldEventKind::DependentChanged) sawDependent = true; }
      H.check("txn.events_published", sawApplied && sawDependent && !got.empty() && got.front().seq == 1);
      // ED-1: semantic content outside the affected set identical (ring, plate)
      World prev = World::fromString(before);
      H.check("txn.unaffected_semantically_identical", prev.entityCanonical(f.ring) == f.w.entityCanonical(f.ring) && prev.entityCanonical(f.plate) == f.w.entityCanonical(f.plate));
      std::string afterEdit = f.w.canonicalDump();
      // ED-3: undo restores canonical content exactly; redo restores the edited content exactly
      bool u = log.undo(f.w, &sink); bool undoExact = u && f.w.canonicalDump() == before;
      bool rd = log.redo(f.w, &sink); bool redoExact = rd && f.w.canonicalDump() == afterEdit;
      H.check("txn.undo_redo_canonical_exact_across_dependency_edit", undoExact && redoExact && log.size() == 1);
      H.check("txn.undo_bumps_transaction_number_not_content", f.w.meta().transaction_number == 3);
    } }

  // ---- T2 constraint violation rejects the whole change set and leaves the world untouched
  { Fixture f = build(); TransactionLog log;
    std::string before = f.w.canonicalDump();
    WorldChangeSet cs; cs.ops.push_back(ops::setNumber(f.root, "state.plate_height_m", 1.50));
    auto r = log.apply(f.w, cs);
    H.check("txn.constraint_violation_rejects", !r.ok() && r.error().code == "CONSTRAINT_VIOLATION" && r.error().detail.find("plate height") != std::string::npos);
    H.check("txn.rejected_change_leaves_world_untouched", f.w.canonicalDump() == before && log.size() == 0 && f.w.meta().transaction_number == 0);
    H.control("txn.control_constraint_disabled_lets_edit_through", [&] { Fixture g = build(); g.w.setConstraintEnabled(g.rangeConstraint, false); TransactionLog l; WorldChangeSet c; c.ops.push_back(ops::setNumber(g.root, "state.plate_height_m", 1.50)); return l.apply(g.w, c).ok(); }()); }

  // ---- T3 invalid ops: unknown entity, unknown path, wrong schema -> rejected atomically
  { Fixture f = build(); TransactionLog log; std::string before = f.w.canonicalDump();
    WorldChangeSet cs; cs.ops.push_back(ops::setNumber(f.root, "state.plate_height_m", 0.70)); cs.ops.push_back(ops::setNumber(999999, "state.x", 1.0));
    auto r = log.apply(f.w, cs);
    H.check("txn.atomic_rejection_on_bad_op", !r.ok() && r.error().code == "TARGET_NOT_FOUND" && f.w.canonicalDump() == before);
    WorldChangeSet cs2; PropertyBag bad; bad.set("radius", metres(1.0)); cs2.ops.push_back(ops::addComponent(f.ring, "geometry", bad));
    auto r2 = log.apply(f.w, cs2);
    H.check("txn.schema_violation_rejected", !r2.ok() && r2.error().code == "COMPONENT_SCHEMA_VIOLATION" && f.w.canonicalDump() == before); }

  // ---- T4 structural ops: add entity + component + relation in one change set; remove cascades; ids never reused
  { Fixture f = build(); TransactionLog log;
    WorldChangeSet cs; cs.description = "add a bracket";
    cs.ops.push_back(ops::addEntity("bracket", "test.part", f.root));
    auto r = log.apply(f.w, cs);
    Id bracket = r.ok() && !r.value().created_ids.empty() ? r.value().created_ids[0] : kNoId;
    WorldChangeSet cs2; PropertyBag g; g.set("primitive", std::string("box")); g.set("x", metres(0.05)); g.set("y", metres(0.05)); g.set("z", metres(0.01));
    cs2.ops.push_back(ops::addComponent(bracket, "geometry", g)); cs2.ops.push_back(ops::addRelation(RelationType::AttachedTo, bracket, f.supports[0]));
    auto r2 = log.apply(f.w, cs2);
    H.check("txn.structural_ops_apply", r.ok() && r2.ok() && f.w.hasEntity(bracket) && f.w.componentsOf(bracket, "geometry").size() == 1 && f.w.relations().size() == 5);
    std::string withBracket = f.w.canonicalDump();
    WorldChangeSet rm; rm.ops.push_back(ops::removeEntity(f.supports[0]));
    auto r3 = log.apply(f.w, rm);
    bool cascade = r3.ok() && !f.w.hasEntity(f.supports[0]) && f.w.relations().size() == 3 && f.w.dependencies().size() == 3 && f.w.validate().empty();
    H.check("txn.remove_cascades_relations_and_dependencies", cascade, r3.ok() ? ("relations=" + std::to_string(f.w.relations().size()) + " deps=" + std::to_string(f.w.dependencies().size())) : r3.error().code);
    std::set<Id> affected(r3.ok() ? r3.value().affected.begin() : r3.value().affected.end(), r3.ok() ? r3.value().affected.end() : r3.value().affected.end());
    H.check("txn.remove_affected_lists_removed_relations_and_rules", r3.ok() && affected.count(f.supports[0]) && affected.size() >= 4);
    bool undone = log.undo(f.w) && f.w.canonicalDump() == withBracket;
    H.check("txn.undo_restores_removed_subtree_exactly", undone);
    WorldChangeSet add2; add2.ops.push_back(ops::addEntity("later", "test.part", f.root));
    auto r4 = log.apply(f.w, add2);
    H.check("txn.ids_never_reused_after_removal_and_undo", r4.ok() && r4.value().created_ids[0] > bracket); }

  // ---- T5 chained dependencies propagate transitively and once per rule
  { World w("chain"); Id root = w.addEntity("r", "t"); Id a = w.addEntity("a", "t.p", root), b = w.addEntity("b", "t.p", root), c = w.addEntity("c", "t.p", root);
    w.entity(a).state.set("v", 1.0); w.entity(b).state.set("v", 0.0); w.entity(c).state.set("v", 0.0);
    DependencyRule ab; ab.source_entity = a; ab.source_path = "state.v"; ab.dependent_entity = b; ab.dependent_path = "state.v"; ab.factor = 2.0; w.addDependency(ab);
    DependencyRule bc; bc.source_entity = b; bc.source_path = "state.v"; bc.dependent_entity = c; bc.dependent_path = "state.v"; bc.factor = 1.0; bc.offset = 1.0; w.addDependency(bc);
    TransactionLog log; WorldChangeSet cs; cs.ops.push_back(ops::setNumber(a, "state.v", 5.0));
    auto r = log.apply(w, cs);
    H.check("txn.transitive_propagation", r.ok() && std::fabs(*w.readNumber(b, "state.v") - 10.0) < 1e-12 && std::fabs(*w.readNumber(c, "state.v") - 11.0) < 1e-12 && r.value().dependent_changes.size() == 2);
    H.control("txn.control_removed_rule_stops_propagation", [&] { World w2("chain2"); Id r2 = w2.addEntity("r", "t"); Id x = w2.addEntity("x", "t.p", r2), y = w2.addEntity("y", "t.p", r2); w2.entity(x).state.set("v", 1.0); w2.entity(y).state.set("v", 0.0); TransactionLog l; WorldChangeSet c2; c2.ops.push_back(ops::setNumber(x, "state.v", 5.0)); auto rr = l.apply(w2, c2); return rr.ok() && rr.value().dependent_changes.empty() && std::fabs(*w2.readNumber(y, "state.v")) < 1e-12; }()); }

  // ---- T6 refining a component named by type (added for Phase 6: callers hold plan keys, not component ids)
  { World w("bytype"); Id root = w.addEntity("r", "t"); Id part = w.addEntity("p", "t.p", root);
    PropertyBag g; g.set("primitive", std::string("box")); g.set("x", metres(1.0)); g.set("coarse", true);
    Id comp = w.addComponent(part, "geometry", g);
    TransactionLog log;
    WorldChangeSet cs; cs.description = "refine by type";
    cs.ops.push_back(ops::setComponentPropertyByType(part, "geometry", "x", metres(0.5)));
    auto r = log.apply(w, cs);
    H.check("txn.set_component_property_by_type_refines_in_place",
            r.ok() && w.componentsOf(part, "geometry").size() == 1 && w.componentsOf(part, "geometry")[0] == comp &&
            std::fabs(*w.readNumber(part, "component:geometry.x") - 0.5) < 1e-12);
    WorldChangeSet missing; missing.ops.push_back(ops::setComponentPropertyByType(part, "material", "name", std::string("steel")));
    auto bad = log.apply(w, missing);
    H.control("txn.control_refining_an_absent_component_type_is_rejected",
              !bad.ok() && bad.error().code == "COMPONENT_TYPE_NOT_FOUND");
    H.check("txn.rejected_by_type_refinement_changed_nothing", w.componentsOf(part, "material").empty());
    H.check("txn.by_type_refinement_undoes_exactly",
            log.undo(w) && std::fabs(*w.readNumber(part, "component:geometry.x") - 1.0) < 1e-12);
    WorldChangeSet retire; retire.ops.push_back(ops::removeComponentByType(part, "geometry"));
    auto gone = log.apply(w, retire);
    H.check("txn.remove_component_by_type_retires_it",
            gone.ok() && w.componentsOf(part, "geometry").empty() && w.hasEntity(part));
    H.check("txn.retiring_a_component_undoes_exactly",
            log.undo(w) && w.componentsOf(part, "geometry").size() == 1 &&
            std::fabs(*w.readNumber(part, "component:geometry.x") - 1.0) < 1e-12);
    WorldChangeSet absent; absent.ops.push_back(ops::removeComponentByType(part, "material"));
    auto missingType = log.apply(w, absent);
    H.control("txn.control_retiring_an_absent_component_type_is_rejected",
              !missingType.ok() && missingType.error().code == "COMPONENT_TYPE_NOT_FOUND"); }

  // ---- T7 erasing one property by type (Phase 5: refinement must leave no stale coarse keys behind)
  { World w("erase"); Id root = w.addEntity("r", "t"); Id part = w.addEntity("p", "t.p", root);
    PropertyBag g; g.set("primitive", std::string("box")); g.set("x", metres(1.0)); g.set("coarse", true);
    w.addComponent(part, "geometry", g);
    TransactionLog log;
    WorldChangeSet erase; erase.ops.push_back(ops::eraseComponentPropertyByType(part, "geometry", "coarse"));
    erase.ops.push_back(ops::eraseComponentPropertyByType(part, "geometry", "x"));
    auto r = log.apply(w, erase);
    const auto& props = w.component(w.componentsOf(part, "geometry")[0]).props;
    H.check("txn.erase_component_property_by_type_removes_only_what_is_named", r.ok() && !props.has("coarse") && !props.has("x") && props.has("primitive"));
    H.check("txn.erasing_undoes_exactly", log.undo(w) && w.component(w.componentsOf(part, "geometry")[0]).props.has("coarse") && w.component(w.componentsOf(part, "geometry")[0]).props.has("x"));
    WorldChangeSet absent; absent.ops.push_back(ops::eraseComponentPropertyByType(part, "geometry", "never_there"));
    H.check("txn.erasing_a_property_that_is_not_there_reaches_the_goal_without_error", log.apply(w, absent).ok());
    WorldChangeSet noType; noType.ops.push_back(ops::eraseComponentPropertyByType(part, "material", "name"));
    H.control("txn.control_erasing_from_an_absent_component_type_is_rejected", !log.apply(w, noType).ok()); }

  return H.finish(result);
}
