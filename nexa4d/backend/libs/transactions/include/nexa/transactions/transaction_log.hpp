// nexa::transactions — applies WorldChangeSets atomically (Command pattern), in place, recording only the
// records it touches (O(touched), not O(world)): validate, propagate dependency rules, check constraints,
// commit. Undo/redo restore canonical content byte-exactly from before/after record fragments; ids are never
// reused (the id counter is part of the version). Every affected id and every dependency-driven change is reported.
#pragma once
#include <algorithm>
#include <deque>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "nexa/constraints/evaluate.hpp"
#include "nexa/foundation/errors.hpp"
#include "nexa/transactions/changeset.hpp"
#include "nexa/world/events.hpp"
#include "nexa/world/world.hpp"

namespace nexa::transactions {

using foundation::Result; using world::World; using world::WorldEvent; using world::WorldEventKind; using world::EventSink;

struct DependentChange { Id entity = kNoId; std::string path; double before = 0.0, after = 0.0; Id rule = kNoId; };

struct AppliedChange {
  std::uint64_t transaction_number = 0;
  std::string description;
  std::vector<Id> affected;                 // every id whose content changed, was created or was removed
  std::vector<Id> created_ids;              // in op order (all kinds)
  std::vector<Id> created_entities;
  std::vector<Id> removed_ids;              // all kinds
  std::vector<Id> removed_entities;
  std::vector<DependentChange> dependent_changes;
  std::vector<WorldEvent> events;
};

struct Reverted {
  std::uint64_t transaction_number = 0;
  std::vector<Id> affected;
  std::vector<Id> entities_added;    // entities that exist after the revert and did not before
  std::vector<Id> entities_removed;  // entities that existed before the revert and do not after
};

class TransactionLog {
 public:
  struct Version {
    std::uint64_t number = 0; std::string description;
    Json before; Json after;                       // record fragments
    std::vector<std::pair<char, Id>> created;      // kind tag: E C R B K D
    std::vector<std::pair<char, Id>> removed;
    std::vector<Id> created_entities, removed_entities, touched_entities;
    Id next_before = kNoId, next_after = kNoId;
  };

  Result<AppliedChange> apply(World& w, const WorldChangeSet& cs, EventSink* sink = nullptr) {
    Touch T; T.next_before = w.peekNextId();
    AppliedChange out; out.description = cs.description;
    std::set<Id> affected; std::vector<WorldEvent> pending; std::deque<std::pair<Id, std::string>> changedNumeric;
    auto ev = [&](WorldEventKind k, Id target, std::string path = {}, std::string detail = {}) { pending.push_back(WorldEvent{0, k, target, std::move(path), std::move(detail)}); };
    auto fail = [&](const std::string& code, const std::string& detail) {
      rollback(w, T);
      if (sink) sink->publish(WorldEvent{0, WorldEventKind::TransactionRejected, kNoId, "", code + ": " + detail});
      return Result<AppliedChange>::failure(code, detail);
    };
    auto touchPath = [&](Id entity, const std::string& rawPath) { if (auto cid = w.pathComponent(entity, rawPath)) T.comp(w, *cid); else T.ent(w, entity); };

    for (const ChangeOp& op : cs.ops) {
      using K = ChangeOp::Kind;
      switch (op.kind) {
        case K::AddEntity: {
          if (op.secondary != kNoId && !w.hasEntity(op.secondary)) return fail("TARGET_NOT_FOUND", "parent " + std::to_string(op.secondary));
          if (op.secondary != kNoId) { T.ent(w, op.secondary); affected.insert(op.secondary); }
          Id id = w.addEntity(op.name, op.category, op.secondary); T.create('E', id); out.created_ids.push_back(id); affected.insert(id); ev(WorldEventKind::EntityAdded, id);
          w.entity(id).local = op.transform;   // identity unless the op set a placement
          for (const auto& [ctype, cprops] : op.components) { Id cid = w.addComponent(id, ctype, cprops); T.create('C', cid); out.created_ids.push_back(cid); affected.insert(cid); ev(WorldEventKind::ComponentAdded, cid, ctype); }
          break;
        }
        case K::RemoveEntity: {
          if (!w.hasEntity(op.target)) return fail("TARGET_NOT_FOUND", "entity " + std::to_string(op.target));
          Id parent = w.entity(op.target).parent; if (parent != kNoId) { T.ent(w, parent); affected.insert(parent); }
          std::vector<Id> subtree = w.descendants(op.target); subtree.push_back(op.target); std::set<Id> gone(subtree.begin(), subtree.end());
          for (Id e : subtree) { T.ent(w, e); for (Id c : w.entity(e).components) T.comp(w, c); }
          for (auto& [rid, r] : w.relations()) if (gone.count(r.from) || gone.count(r.to)) T.rel(w, rid);
          for (auto& [bid, b] : w.behaviours()) if (gone.count(b.target)) T.beh(w, bid);
          for (auto& [kid, c] : w.constraints()) if (gone.count(c.entity_a) || (c.entity_b != kNoId && gone.count(c.entity_b))) T.con(w, kid);
          for (auto& [did, d] : w.dependencies()) if (gone.count(d.source_entity) || gone.count(d.dependent_entity)) T.dep(w, did);
          if (w.timelineReferences(gone) && !T.timeline) T.timeline = World::timelineToJson(w.timeline());
          for (Id id : w.removeEntityCascade(op.target)) { T.removedNote(id, gone.count(id) ? 'E' : 0); affected.insert(id); }
          ev(WorldEventKind::EntityRemoved, op.target); break;
        }
        case K::Rename: { if (!w.hasEntity(op.target)) return fail("TARGET_NOT_FOUND", "entity " + std::to_string(op.target)); T.ent(w, op.target); w.entity(op.target).name = op.name; affected.insert(op.target); ev(WorldEventKind::EntityChanged, op.target, "name"); break; }
        case K::Reparent: {
          if (!w.hasEntity(op.target) || (op.secondary != kNoId && !w.hasEntity(op.secondary))) return fail("TARGET_NOT_FOUND", "reparent");
          auto desc = w.descendants(op.target); if (op.secondary == op.target || std::find(desc.begin(), desc.end(), op.secondary) != desc.end()) return fail("INVALID_OP", "reparent would create a cycle");
          Id old = w.entity(op.target).parent; T.ent(w, op.target); if (old != kNoId) T.ent(w, old); if (op.secondary != kNoId) T.ent(w, op.secondary);
          if (old != kNoId) { auto& ch = w.entity(old).children; ch.erase(std::remove(ch.begin(), ch.end(), op.target), ch.end()); affected.insert(old); }
          w.entity(op.target).parent = op.secondary; if (op.secondary != kNoId) { w.entity(op.secondary).children.push_back(op.target); affected.insert(op.secondary); }
          affected.insert(op.target); ev(WorldEventKind::EntityChanged, op.target, "parent"); break;
        }
        case K::SetLocalTransform: {
          if (!w.hasEntity(op.target)) return fail("TARGET_NOT_FOUND", "entity " + std::to_string(op.target));
          T.ent(w, op.target); w.entity(op.target).local = op.transform; affected.insert(op.target); ev(WorldEventKind::EntityChanged, op.target, "frame");
          for (const char* f : {"frame.position.x", "frame.position.y", "frame.position.z", "frame.rotation_deg.x", "frame.rotation_deg.y", "frame.rotation_deg.z", "frame.scale.x", "frame.scale.y", "frame.scale.z"}) changedNumeric.push_back({op.target, f});
          break;
        }
        case K::SetState: {
          if (!w.hasEntity(op.target)) return fail("TARGET_NOT_FOUND", "entity " + std::to_string(op.target));
          T.ent(w, op.target); w.entity(op.target).state.set(op.key, op.value); affected.insert(op.target); ev(WorldEventKind::EntityChanged, op.target, "state." + op.key);
          double d; if (foundation::propertyNumber(op.value, d)) changedNumeric.push_back({op.target, "state." + op.key}); break;
        }
        case K::EraseState: { if (!w.hasEntity(op.target)) return fail("TARGET_NOT_FOUND", "entity " + std::to_string(op.target)); T.ent(w, op.target); w.entity(op.target).state.erase(op.key); affected.insert(op.target); ev(WorldEventKind::EntityChanged, op.target, "state." + op.key); break; }
        case K::AddComponent: {
          if (!w.hasEntity(op.target)) return fail("TARGET_NOT_FOUND", "entity " + std::to_string(op.target));
          T.ent(w, op.target); Id id = w.addComponent(op.target, op.type, op.props, op.extra); T.create('C', id); out.created_ids.push_back(id); affected.insert(id); affected.insert(op.target); ev(WorldEventKind::ComponentAdded, id, op.type); break;
        }
        case K::RemoveComponent: {
          if (!w.hasComponent(op.target)) return fail("TARGET_NOT_FOUND", "component " + std::to_string(op.target));
          Id owner = w.component(op.target).owner; T.comp(w, op.target); T.ent(w, owner); w.removeComponent(op.target); T.removedNote(op.target, 'C'); affected.insert(op.target); affected.insert(owner); ev(WorldEventKind::ComponentRemoved, op.target); break;
        }
        case K::SetComponentProperty: {
          if (!w.hasComponent(op.target)) return fail("TARGET_NOT_FOUND", "component " + std::to_string(op.target));
          T.comp(w, op.target); auto& c = w.component(op.target); c.props.set(op.key, op.value); affected.insert(op.target); affected.insert(c.owner); ev(WorldEventKind::ComponentChanged, op.target, op.key);
          double d; if (foundation::propertyNumber(op.value, d)) changedNumeric.push_back({c.owner, "component." + std::to_string(op.target) + "." + op.key}); break;
        }
        case K::SetComponentPropertyByType: {
          if (!w.hasEntity(op.target)) return fail("TARGET_NOT_FOUND", "entity " + std::to_string(op.target));
          auto found = w.componentsOf(op.target, op.type);
          if (found.empty()) return fail("COMPONENT_TYPE_NOT_FOUND", "entity " + std::to_string(op.target) + " has no component of type " + op.type);
          const Id cid = found.front();
          T.comp(w, cid); auto& c = w.component(cid); c.props.set(op.key, op.value); affected.insert(cid); affected.insert(c.owner); ev(WorldEventKind::ComponentChanged, cid, op.key);
          double d; if (foundation::propertyNumber(op.value, d)) changedNumeric.push_back({c.owner, "component." + std::to_string(cid) + "." + op.key}); break;
        }
        case K::EraseComponentPropertyByType: {
          if (!w.hasEntity(op.target)) return fail("TARGET_NOT_FOUND", "entity " + std::to_string(op.target));
          auto found = w.componentsOf(op.target, op.type);
          if (found.empty()) return fail("COMPONENT_TYPE_NOT_FOUND", "entity " + std::to_string(op.target) + " has no component of type " + op.type);
          const Id cid = found.front();
          if (!w.component(cid).props.has(op.key)) break;   // nothing to erase is not an error: the goal state is reached
          T.comp(w, cid); w.component(cid).props.erase(op.key); affected.insert(cid); affected.insert(op.target); ev(WorldEventKind::ComponentChanged, cid, op.key); break;
        }
        case K::RemoveComponentByType: {
          if (!w.hasEntity(op.target)) return fail("TARGET_NOT_FOUND", "entity " + std::to_string(op.target));
          auto found = w.componentsOf(op.target, op.type);
          if (found.empty()) return fail("COMPONENT_TYPE_NOT_FOUND", "entity " + std::to_string(op.target) + " has no component of type " + op.type);
          for (Id cid : found) {
            T.comp(w, cid); T.ent(w, op.target); w.removeComponent(cid); T.removedNote(cid, 'C');
            affected.insert(cid); ev(WorldEventKind::ComponentRemoved, cid);
          }
          affected.insert(op.target); break;
        }
        // ---- Phase 8: time is world content, so authoring it is a transaction like any other. The whole timeline is
        // recorded once per transaction as the before-image, which is what the removal path already does.
        case K::AddKeyframe: {
          if (!w.hasEntity(op.target)) return fail("TARGET_NOT_FOUND", "entity " + std::to_string(op.target));
          if (op.key.empty()) return fail("INVALID_OP", "a keyframe needs a variable name");
          if (!T.timeline) T.timeline = World::timelineToJson(w.timeline());
          if (op.number > w.timeline().duration_s) w.setDuration(op.number);   // the timeline grows to hold it
          w.addKeyframe(op.number, op.target, op.key, op.value);
          affected.insert(op.target); ev(WorldEventKind::EntityChanged, op.target, "keyframe:" + op.key); break;
        }
        case K::RemoveKeyframes: {
          if (!w.hasEntity(op.target)) return fail("TARGET_NOT_FOUND", "entity " + std::to_string(op.target));
          if (!T.timeline) T.timeline = World::timelineToJson(w.timeline());
          if (w.removeKeyframesFor(op.target, op.key) == 0) return fail("NOTHING_TO_REMOVE", "no keyframes for entity " + std::to_string(op.target));
          affected.insert(op.target); ev(WorldEventKind::EntityChanged, op.target, "keyframes-removed"); break;
        }
        case K::AddEvent: {
          if (op.target != kNoId && !w.hasEntity(op.target)) return fail("TARGET_NOT_FOUND", "entity " + std::to_string(op.target));
          if (op.type.empty()) return fail("INVALID_OP", "an event needs a type");
          if (!T.timeline) T.timeline = World::timelineToJson(w.timeline());
          if (op.number > w.timeline().duration_s) w.setDuration(op.number);
          w.addEvent(world::Event{op.number, op.type, op.target, op.extra});
          if (op.target != kNoId) affected.insert(op.target);
          ev(WorldEventKind::EntityChanged, op.target, "event:" + op.type); break;
        }
        case K::RemoveEventsAfter: {
          // the before-image of the whole timeline is kept, so undo gives every removed event back
          if (!T.timeline) T.timeline = World::timelineToJson(w.timeline());
          auto& events = w.timeline().events;
          events.erase(std::remove_if(events.begin(), events.end(), [&](const world::Event& e) { return e.t > op.number + 1e-9 && (op.type.empty() || e.type == op.type); }), events.end());
          break;
        }
        case K::SetTimelineDuration: {
          if (op.number < 0.0) return fail("INVALID_OP", "a duration cannot be negative");
          double latest = 0.0;
          for (const auto& k : w.timeline().keys) latest = std::max(latest, k.t);
          for (const auto& e : w.timeline().events) latest = std::max(latest, e.t);
          if (op.number < latest) return fail("INVALID_OP", "the duration would cut off content already placed in time");
          if (!T.timeline) T.timeline = World::timelineToJson(w.timeline());
          w.setDuration(op.number); break;
        }
        case K::SetBehaviourParam: {
          if (!w.hasBehaviour(op.target)) return fail("TARGET_NOT_FOUND", "behaviour " + std::to_string(op.target));
          if (op.key.empty()) return fail("INVALID_OP", "a behaviour parameter needs a name");
          T.beh(w, op.target); auto& b = w.behaviour(op.target); b.params[op.key] = op.number;
          affected.insert(op.target); affected.insert(b.target); ev(WorldEventKind::BehaviourAdded, op.target, op.key); break;
        }
        case K::SetBehaviourEnabled: {
          if (!w.hasBehaviour(op.target)) return fail("TARGET_NOT_FOUND", "behaviour " + std::to_string(op.target));
          T.beh(w, op.target); auto& b = w.behaviour(op.target); b.enabled = op.number != 0.0;
          affected.insert(op.target); affected.insert(b.target); ev(WorldEventKind::BehaviourAdded, op.target, "enabled"); break;
        }
        case K::AddRelation: {
          if (!w.hasEntity(op.target) || !w.hasEntity(op.secondary)) return fail("TARGET_NOT_FOUND", "relation endpoints");
          Id id = w.addRelation(op.relation_type, op.target, op.secondary, op.attrs); T.create('R', id); out.created_ids.push_back(id); affected.insert(id); ev(WorldEventKind::RelationAdded, id); break;
        }
        case K::RemoveRelation: { if (!w.relations().count(op.target)) return fail("TARGET_NOT_FOUND", "relation " + std::to_string(op.target)); T.rel(w, op.target); w.removeRelation(op.target); T.removedNote(op.target, 'R'); affected.insert(op.target); ev(WorldEventKind::RelationRemoved, op.target); break; }
        case K::AddBehaviour: {
          if (!w.hasEntity(op.target)) return fail("TARGET_NOT_FOUND", "entity " + std::to_string(op.target));
          Id id = w.addBehaviour(op.target, op.behaviour_type, op.key, op.params); T.create('B', id); out.created_ids.push_back(id); affected.insert(id); affected.insert(op.target); ev(WorldEventKind::BehaviourAdded, id); break;
        }
        case K::RemoveBehaviour: { if (!w.behaviours().count(op.target)) return fail("TARGET_NOT_FOUND", "behaviour " + std::to_string(op.target)); T.beh(w, op.target); w.removeBehaviour(op.target); T.removedNote(op.target, 'B'); affected.insert(op.target); ev(WorldEventKind::BehaviourRemoved, op.target); break; }
        case K::AddConstraint: {
          if (!w.hasEntity(op.constraint.entity_a)) return fail("TARGET_NOT_FOUND", "constraint entity");
          Id id = w.addConstraint(op.constraint); T.create('K', id); out.created_ids.push_back(id); affected.insert(id); ev(WorldEventKind::ConstraintAdded, id); break;
        }
        case K::RemoveConstraint: { if (!w.constraints().count(op.target)) return fail("TARGET_NOT_FOUND", "constraint " + std::to_string(op.target)); T.con(w, op.target); w.removeConstraint(op.target); T.removedNote(op.target, 'K'); affected.insert(op.target); ev(WorldEventKind::ConstraintRemoved, op.target); break; }
        case K::AddDependency: {
          if (!w.hasEntity(op.dependency.source_entity) || !w.hasEntity(op.dependency.dependent_entity)) return fail("TARGET_NOT_FOUND", "dependency entity");
          Id id = w.addDependency(op.dependency); T.create('D', id); out.created_ids.push_back(id); affected.insert(id); ev(WorldEventKind::DependencyAdded, id); break;
        }
        case K::RemoveDependency: { if (!w.dependencies().count(op.target)) return fail("TARGET_NOT_FOUND", "dependency " + std::to_string(op.target)); T.dep(w, op.target); w.removeDependency(op.target); T.removedNote(op.target, 'D'); affected.insert(op.target); ev(WorldEventKind::DependencyRemoved, op.target); break; }
        case K::SetNumber: {
          if (!w.hasEntity(op.target)) return fail("TARGET_NOT_FOUND", "entity " + std::to_string(op.target));
          touchPath(op.target, op.path);
          if (!w.writeNumber(op.target, op.path, op.number)) return fail("PATH_UNWRITABLE", op.path);
          affected.insert(op.target); ev(WorldEventKind::EntityChanged, op.target, op.path);
          auto np = w.normalizePath(op.target, op.path); changedNumeric.push_back({op.target, np ? *np : op.path}); break;
        }
      }
    }

    // ---- dependency propagation: each rule fires at most once per transaction; transitive through a worklist
    std::set<Id> usedRules;
    while (!changedNumeric.empty()) {
      auto [srcEntity, srcPath] = changedNumeric.front(); changedNumeric.pop_front();
      for (auto& [rid, rule] : w.dependencies()) {
        if (!rule.enabled || usedRules.count(rid) || rule.source_entity != srcEntity) continue;
        auto rulePath = w.normalizePath(rule.source_entity, rule.source_path); if (!rulePath || *rulePath != srcPath) continue;
        auto src = w.readNumber(rule.source_entity, rule.source_path); if (!src) continue;
        auto before = w.readNumber(rule.dependent_entity, rule.dependent_path);
        if (!before) return fail("DEPENDENCY_TARGET_UNREADABLE", rule.dependent_path);
        double after = rule.factor * *src + rule.offset;
        touchPath(rule.dependent_entity, rule.dependent_path);
        if (!w.writeNumber(rule.dependent_entity, rule.dependent_path, after)) return fail("DEPENDENCY_TARGET_UNWRITABLE", rule.dependent_path);
        usedRules.insert(rid); affected.insert(rule.dependent_entity);
        out.dependent_changes.push_back({rule.dependent_entity, rule.dependent_path, *before, after, rid});
        ev(WorldEventKind::DependentChanged, rule.dependent_entity, rule.dependent_path, "rule " + std::to_string(rid));
        auto depPath = w.normalizePath(rule.dependent_entity, rule.dependent_path); changedNumeric.push_back({rule.dependent_entity, depPath ? *depPath : rule.dependent_path});
      }
    }

    // ---- structural validation of touched + created records only (unknown component types are information, not errors)
    std::set<Id> toValidate = T.touchedIds(); bool depsTouched = !T.depBefore.empty(); for (auto& [k, id] : T.created) { toValidate.insert(id); if (k == 'D') depsTouched = true; }
    for (auto& p : w.validateSubset(toValidate, depsTouched)) if (p.code != "UNKNOWN_COMPONENT_TYPE") return fail(p.code, p.detail);

    // ---- constraints (Specification): any violation rejects the whole change set
    auto violations = constraints::evaluate(w);
    if (!violations.empty()) {
      std::string detail; for (auto& v : violations) { if (!detail.empty()) detail += "; "; detail += "constraint " + std::to_string(v.constraint) + ": " + v.detail; }
      for (auto& v : violations) if (sink) sink->publish(WorldEvent{0, WorldEventKind::ConstraintViolated, v.constraint, "", v.detail});
      return fail("CONSTRAINT_VIOLATION", detail);
    }

    // ---- commit
    Version v; v.description = cs.description; v.before = T.beforeFragment(); v.after = T.afterFragment(w); v.created = T.created; v.removed = T.removed;
    v.next_before = T.next_before; v.next_after = w.peekNextId();
    for (auto& [k, id] : T.created) if (k == 'E') { v.created_entities.push_back(id); out.created_entities.push_back(id); }
    for (auto& [k, id] : T.removed) { out.removed_ids.push_back(id); if (k == 'E') { v.removed_entities.push_back(id); out.removed_entities.push_back(id); } }
    for (auto& [id, j] : T.entBefore) v.touched_entities.push_back(id);
    w.meta().transaction_number += 1; v.number = w.meta().transaction_number;
    out.transaction_number = v.number; out.affected.assign(affected.begin(), affected.end());
    history_.push_back(std::move(v)); redo_.clear();
    pending.push_back(WorldEvent{0, WorldEventKind::TransactionApplied, kNoId, "", cs.description});
    for (auto& e : pending) out.events.push_back(sink ? sink->publish(e) : e);
    return Result<AppliedChange>::success(std::move(out));
  }

  std::optional<Reverted> undoDetailed(World& w, EventSink* sink = nullptr) {
    if (history_.empty()) return std::nullopt;
    Version v = history_.back(); history_.pop_back();
    for (auto it = v.created.rbegin(); it != v.created.rend(); ++it) eraseByKind(w, it->first, it->second);
    w.upsertFragment(v.before); w.setNextId(v.next_before); w.meta().transaction_number += 1;
    Reverted r; r.transaction_number = w.meta().transaction_number; r.entities_removed = v.created_entities; r.entities_added = v.removed_entities;
    std::set<Id> aff(v.touched_entities.begin(), v.touched_entities.end()); for (auto& [k, id] : v.created) aff.insert(id); for (auto& [k, id] : v.removed) aff.insert(id); r.affected.assign(aff.begin(), aff.end());
    if (sink) sink->publish(WorldEvent{0, WorldEventKind::TransactionUndone, kNoId, "", v.description});
    redo_.push_back(std::move(v)); return r;
  }
  std::optional<Reverted> redoDetailed(World& w, EventSink* sink = nullptr) {
    if (redo_.empty()) return std::nullopt;
    Version v = redo_.back(); redo_.pop_back();
    for (auto& [k, id] : v.removed) eraseByKind(w, k, id);
    w.upsertFragment(v.after); w.setNextId(v.next_after); w.meta().transaction_number += 1;
    Reverted r; r.transaction_number = w.meta().transaction_number; r.entities_added = v.created_entities; r.entities_removed = v.removed_entities;
    std::set<Id> aff(v.touched_entities.begin(), v.touched_entities.end()); for (auto& [k, id] : v.created) aff.insert(id); for (auto& [k, id] : v.removed) aff.insert(id); r.affected.assign(aff.begin(), aff.end());
    if (sink) sink->publish(WorldEvent{0, WorldEventKind::TransactionRedone, kNoId, "", v.description});
    history_.push_back(std::move(v)); return r;
  }
  bool undo(World& w, EventSink* sink = nullptr) { return undoDetailed(w, sink).has_value(); }
  bool redo(World& w, EventSink* sink = nullptr) { return redoDetailed(w, sink).has_value(); }
  std::size_t size() const { return history_.size(); }
  std::size_t redoSize() const { return redo_.size(); }
  const std::vector<Version>& history() const { return history_; }

  // ---- N8 step 3: one change made of several transactions, taken back and put back as one.
  /** The number of the newest transaction that can be undone; 0 when there is none. */
  std::uint64_t newest() const { return history_.empty() ? 0 : history_.back().number; }
  /** `numbers` (in the order they were applied) are exactly the newest transactions, so undoing them undoes nothing else. */
  bool onTop(const std::vector<std::uint64_t>& numbers) const {
    if (numbers.size() > history_.size()) return false;
    const std::size_t base = history_.size() - numbers.size();
    for (std::size_t i = 0; i < numbers.size(); ++i) if (history_[base + i].number != numbers[i]) return false;
    return true;
  }
  /** `numbers` (in the order they were applied) are exactly the next transactions to redo. */
  bool nextToRedo(const std::vector<std::uint64_t>& numbers) const {
    if (numbers.size() > redo_.size()) return false;
    for (std::size_t i = 0; i < numbers.size(); ++i) if (redo_[redo_.size() - 1 - i].number != numbers[i]) return false;
    return true;
  }
  /** Undoes `numbers` newest first - all of them, or none when they are not the newest (something was changed after
   *  them, and undoing them now would undo that too). Ids and content come back exactly, as with one undo. */
  std::optional<std::vector<Reverted>> undoGroup(World& w, const std::vector<std::uint64_t>& numbers, EventSink* sink = nullptr) {
    if (!onTop(numbers)) return std::nullopt;
    std::vector<Reverted> out; out.reserve(numbers.size());
    for (std::size_t i = 0; i < numbers.size(); ++i) out.push_back(*undoDetailed(w, sink));
    return out;
  }
  /** Redoes `numbers` in the order they were first applied - all of them, or none when they are not next to redo. */
  std::optional<std::vector<Reverted>> redoGroup(World& w, const std::vector<std::uint64_t>& numbers, EventSink* sink = nullptr) {
    if (!nextToRedo(numbers)) return std::nullopt;
    std::vector<Reverted> out; out.reserve(numbers.size());
    for (std::size_t i = 0; i < numbers.size(); ++i) out.push_back(*redoDetailed(w, sink));
    return out;
  }

 private:
  struct Touch {
    std::map<Id, Json> entBefore, compBefore, relBefore, behBefore, conBefore, depBefore; std::optional<Json> timeline;
    std::vector<std::pair<char, Id>> created; std::map<Id, char> createdKind;
    std::vector<std::pair<char, Id>> removed;
    Id next_before = kNoId;
    void ent(const World& w, Id id) { if (w.hasEntity(id) && !entBefore.count(id) && !createdKind.count(id)) entBefore[id] = World::entityToJson(w.entity(id)); }
    void comp(const World& w, Id id) { if (w.hasComponent(id) && !compBefore.count(id) && !createdKind.count(id)) compBefore[id] = World::componentToJson(w.component(id)); }
    void rel(const World& w, Id id) { auto it = w.relations().find(id); if (it != w.relations().end() && !relBefore.count(id) && !createdKind.count(id)) relBefore[id] = World::relationToJson(it->second); }
    void beh(const World& w, Id id) { auto it = w.behaviours().find(id); if (it != w.behaviours().end() && !behBefore.count(id) && !createdKind.count(id)) behBefore[id] = World::behaviourToJson(it->second); }
    void con(const World& w, Id id) { auto it = w.constraints().find(id); if (it != w.constraints().end() && !conBefore.count(id) && !createdKind.count(id)) conBefore[id] = World::constraintToJson(it->second); }
    void dep(const World& w, Id id) { auto it = w.dependencies().find(id); if (it != w.dependencies().end() && !depBefore.count(id) && !createdKind.count(id)) depBefore[id] = World::dependencyToJson(it->second); }
    void create(char k, Id id) { created.push_back({k, id}); createdKind[id] = k; }
    // a removed id: if created in this same transaction the net effect is nothing; otherwise classify by the before-record it came from
    void removedNote(Id id, char entityHint) {
      if (auto it = createdKind.find(id); it != createdKind.end()) { created.erase(std::remove_if(created.begin(), created.end(), [&](auto& p) { return p.second == id; }), created.end()); createdKind.erase(it); return; }
      char k = entityHint ? entityHint : (compBefore.count(id) ? 'C' : relBefore.count(id) ? 'R' : behBefore.count(id) ? 'B' : conBefore.count(id) ? 'K' : depBefore.count(id) ? 'D' : 'E');
      removed.push_back({k, id});
    }
    std::set<Id> touchedIds() const { std::set<Id> s; for (auto& m : {&entBefore, &compBefore, &relBefore, &behBefore, &conBefore, &depBefore}) for (auto& [id, j] : *m) s.insert(id); return s; }
    Json beforeFragment() const {
      Json f; f["entities"] = Json::array(); f["components"] = Json::array(); f["relations"] = Json::array(); f["behaviours"] = Json::array(); f["constraints"] = Json::array(); f["dependencies"] = Json::array();
      for (auto& [id, j] : entBefore) f["entities"].push_back(j);
      for (auto& [id, j] : compBefore) f["components"].push_back(j);
      for (auto& [id, j] : relBefore) f["relations"].push_back(j);
      for (auto& [id, j] : behBefore) f["behaviours"].push_back(j);
      for (auto& [id, j] : conBefore) f["constraints"].push_back(j);
      for (auto& [id, j] : depBefore) f["dependencies"].push_back(j);
      if (timeline) f["timeline"] = *timeline;
      return f;
    }
    Json afterFragment(const World& w) const {
      Json f; f["entities"] = Json::array(); f["components"] = Json::array(); f["relations"] = Json::array(); f["behaviours"] = Json::array(); f["constraints"] = Json::array(); f["dependencies"] = Json::array();
      auto addE = [&](Id id) { if (w.hasEntity(id)) f["entities"].push_back(World::entityToJson(w.entity(id))); };
      auto addC = [&](Id id) { if (w.hasComponent(id)) f["components"].push_back(World::componentToJson(w.component(id))); };
      auto addR = [&](Id id) { auto it = w.relations().find(id); if (it != w.relations().end()) f["relations"].push_back(World::relationToJson(it->second)); };
      auto addB = [&](Id id) { auto it = w.behaviours().find(id); if (it != w.behaviours().end()) f["behaviours"].push_back(World::behaviourToJson(it->second)); };
      auto addK = [&](Id id) { auto it = w.constraints().find(id); if (it != w.constraints().end()) f["constraints"].push_back(World::constraintToJson(it->second)); };
      auto addD = [&](Id id) { auto it = w.dependencies().find(id); if (it != w.dependencies().end()) f["dependencies"].push_back(World::dependencyToJson(it->second)); };
      for (auto& [id, j] : entBefore) addE(id);
      for (auto& [id, j] : compBefore) addC(id);
      for (auto& [id, j] : relBefore) addR(id);
      for (auto& [id, j] : behBefore) addB(id);
      for (auto& [id, j] : conBefore) addK(id);
      for (auto& [id, j] : depBefore) addD(id);
      for (auto& [k, id] : created) { switch (k) { case 'E': addE(id); break; case 'C': addC(id); break; case 'R': addR(id); break; case 'B': addB(id); break; case 'K': addK(id); break; default: addD(id); break; } }
      if (timeline) f["timeline"] = World::timelineToJson(w.timeline());
      return f;
    }
  };
  static void eraseByKind(World& w, char k, Id id) {
    switch (k) { case 'E': w.eraseEntityRecord(id); break; case 'C': w.eraseComponentRecord(id); break; case 'R': w.eraseRelationRecord(id); break; case 'B': w.eraseBehaviourRecord(id); break; case 'K': w.eraseConstraintRecord(id); break; default: w.eraseDependencyRecord(id); break; }
  }
  static void rollback(World& w, const Touch& T) {
    for (auto it = T.created.rbegin(); it != T.created.rend(); ++it) eraseByKind(w, it->first, it->second);
    w.upsertFragment(T.beforeFragment()); w.setNextId(T.next_before);
  }

  std::vector<Version> history_;
  std::vector<Version> redo_;
};

}  // namespace nexa::transactions
