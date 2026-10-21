// nexa::transactions — WorldChangeSet: the ONLY way world content changes. Typed operations, validated on apply.
#pragma once
#include <map>
#include <string>
#include <vector>

#include "nexa/foundation/ids.hpp"
#include "nexa/foundation/math.hpp"
#include "nexa/foundation/properties.hpp"
#include "nexa/world/behaviour_data.hpp"
#include "nexa/world/constraint_data.hpp"
#include "nexa/world/dependency_data.hpp"
#include "nexa/world/relation.hpp"

namespace nexa::transactions {

using foundation::Id; using foundation::kNoId; using foundation::Property; using foundation::PropertyBag; using foundation::Transform; using foundation::Json;

struct ChangeOp {
  enum class Kind {
    AddEntity, RemoveEntity, Rename, Reparent, SetLocalTransform, SetState, EraseState,
    AddComponent, RemoveComponent, SetComponentProperty, SetComponentPropertyByType, RemoveComponentByType, EraseComponentPropertyByType,
    AddRelation, RemoveRelation, AddBehaviour, RemoveBehaviour, AddConstraint, RemoveConstraint, AddDependency, RemoveDependency,
    SetNumber,
    // Phase 8: authoring time itself. Keyframes and events make state transitions and operational sequences
    // expressible as world content, and behaviour parameters make a modification able to change future motion.
    AddKeyframe, RemoveKeyframes, AddEvent, SetTimelineDuration, SetBehaviourParam, SetBehaviourEnabled,
    // 2026-10-19: events of one type after a time (a build's stage names when its later stages are taken away)
    RemoveEventsAfter
  };
  Kind kind = Kind::SetNumber;
  Id target = kNoId;          // entity / component / relation / ... depending on kind
  Id secondary = kNoId;       // parent (AddEntity/Reparent), relation 'to'
  std::string name, category, key, path, type;
  Property value;
  double number = 0.0;
  Transform transform{};
  PropertyBag props;
  Json extra = Json::object();
  world::RelationType relation_type = world::RelationType::Custom;
  std::map<std::string, std::string> attrs;
  world::BehaviourType behaviour_type = world::BehaviourType::Rotate;
  std::map<std::string, double> params;
  world::Constraint constraint;
  world::DependencyRule dependency;
  std::vector<std::pair<std::string, PropertyBag>> components;   // AddEntity only: components created with the entity in the same op
};

struct WorldChangeSet {
  std::string description;
  std::vector<ChangeOp> ops;
};

namespace ops {
inline ChangeOp addEntity(std::string name, std::string category, Id parent = kNoId) { ChangeOp o; o.kind = ChangeOp::Kind::AddEntity; o.name = std::move(name); o.category = std::move(category); o.secondary = parent; return o; }
inline ChangeOp addEntityWith(std::string name, std::string category, Id parent, std::vector<std::pair<std::string, PropertyBag>> components) { ChangeOp o = addEntity(std::move(name), std::move(category), parent); o.components = std::move(components); return o; }
inline ChangeOp removeEntity(Id entity) { ChangeOp o; o.kind = ChangeOp::Kind::RemoveEntity; o.target = entity; return o; }
inline ChangeOp rename(Id entity, std::string name) { ChangeOp o; o.kind = ChangeOp::Kind::Rename; o.target = entity; o.name = std::move(name); return o; }
inline ChangeOp reparent(Id entity, Id newParent) { ChangeOp o; o.kind = ChangeOp::Kind::Reparent; o.target = entity; o.secondary = newParent; return o; }
inline ChangeOp setLocalTransform(Id entity, Transform t) { ChangeOp o; o.kind = ChangeOp::Kind::SetLocalTransform; o.target = entity; o.transform = t; return o; }
inline ChangeOp setState(Id entity, std::string key, Property v) { ChangeOp o; o.kind = ChangeOp::Kind::SetState; o.target = entity; o.key = std::move(key); o.value = std::move(v); return o; }
inline ChangeOp eraseState(Id entity, std::string key) { ChangeOp o; o.kind = ChangeOp::Kind::EraseState; o.target = entity; o.key = std::move(key); return o; }
inline ChangeOp addComponent(Id owner, std::string type, PropertyBag props, Json extra = Json::object()) { ChangeOp o; o.kind = ChangeOp::Kind::AddComponent; o.target = owner; o.type = std::move(type); o.props = std::move(props); o.extra = std::move(extra); return o; }
inline ChangeOp removeComponent(Id component) { ChangeOp o; o.kind = ChangeOp::Kind::RemoveComponent; o.target = component; return o; }
inline ChangeOp setComponentProperty(Id component, std::string key, Property v) { ChangeOp o; o.kind = ChangeOp::Kind::SetComponentProperty; o.target = component; o.key = std::move(key); o.value = std::move(v); return o; }
// Refine a property of an entity's component named by type, for callers that hold plan keys rather than component
// ids. Rejected if the entity has no component of that type: it refines what exists and never quietly creates one.
inline ChangeOp setComponentPropertyByType(Id entity, std::string type, std::string key, Property v) { ChangeOp o; o.kind = ChangeOp::Kind::SetComponentPropertyByType; o.target = entity; o.type = std::move(type); o.key = std::move(key); o.value = std::move(v); return o; }
// Retire an entity's component of a given type. A container's coarse stand-in has to go once its contents exist,
// or the stand-in hides what it stands for.
inline ChangeOp removeComponentByType(Id entity, std::string type) { ChangeOp o; o.kind = ChangeOp::Kind::RemoveComponentByType; o.target = entity; o.type = std::move(type); return o; }
// Erase one property from an entity's component of a given type. Refining a coarse box into a cylinder must not leave
// the box's width, depth and height behind.
inline ChangeOp eraseComponentPropertyByType(Id entity, std::string type, std::string key) { ChangeOp o; o.kind = ChangeOp::Kind::EraseComponentPropertyByType; o.target = entity; o.type = std::move(type); o.key = std::move(key); return o; }
inline ChangeOp addRelation(world::RelationType type, Id from, Id to, std::map<std::string, std::string> attrs = {}) { ChangeOp o; o.kind = ChangeOp::Kind::AddRelation; o.relation_type = type; o.target = from; o.secondary = to; o.attrs = std::move(attrs); return o; }
inline ChangeOp removeRelation(Id relation) { ChangeOp o; o.kind = ChangeOp::Kind::RemoveRelation; o.target = relation; return o; }
inline ChangeOp addBehaviour(Id target, world::BehaviourType type, std::string state_var, std::map<std::string, double> params) { ChangeOp o; o.kind = ChangeOp::Kind::AddBehaviour; o.target = target; o.behaviour_type = type; o.key = std::move(state_var); o.params = std::move(params); return o; }
inline ChangeOp removeBehaviour(Id behaviour) { ChangeOp o; o.kind = ChangeOp::Kind::RemoveBehaviour; o.target = behaviour; return o; }
inline ChangeOp addConstraint(world::Constraint c) { ChangeOp o; o.kind = ChangeOp::Kind::AddConstraint; o.constraint = std::move(c); return o; }
inline ChangeOp removeConstraint(Id constraint) { ChangeOp o; o.kind = ChangeOp::Kind::RemoveConstraint; o.target = constraint; return o; }
inline ChangeOp addDependency(world::DependencyRule r) { ChangeOp o; o.kind = ChangeOp::Kind::AddDependency; o.dependency = std::move(r); return o; }
inline ChangeOp removeDependency(Id rule) { ChangeOp o; o.kind = ChangeOp::Kind::RemoveDependency; o.target = rule; return o; }
inline ChangeOp setNumber(Id entity, std::string path, double value) { ChangeOp o; o.kind = ChangeOp::Kind::SetNumber; o.target = entity; o.path = std::move(path); o.number = value; return o; }
inline ChangeOp addKeyframe(Id target, double t, std::string var, Property v) { ChangeOp o; o.kind = ChangeOp::Kind::AddKeyframe; o.target = target; o.number = t; o.key = std::move(var); o.value = std::move(v); return o; }
inline ChangeOp removeKeyframes(Id target, std::string var = {}) { ChangeOp o; o.kind = ChangeOp::Kind::RemoveKeyframes; o.target = target; o.key = std::move(var); return o; }
inline ChangeOp addEvent(double t, std::string type, Id target = kNoId, Json payload = Json::object()) { ChangeOp o; o.kind = ChangeOp::Kind::AddEvent; o.number = t; o.type = std::move(type); o.target = target; o.extra = std::move(payload); return o; }
// A named state is an event at a time: "foundation", "frame", "finished". Generic, and it needs no schema change.
inline ChangeOp removeEventsAfter(double t, std::string type) { ChangeOp o; o.kind = ChangeOp::Kind::RemoveEventsAfter; o.number = t; o.type = std::move(type); return o; }
inline ChangeOp addNamedState(double t, std::string name, Id target = kNoId) { return addEvent(t, "state", target, Json{{"name", std::move(name)}}); }
inline ChangeOp setTimelineDuration(double seconds) { ChangeOp o; o.kind = ChangeOp::Kind::SetTimelineDuration; o.number = seconds; return o; }
inline ChangeOp setBehaviourParam(Id behaviour, std::string param, double value) { ChangeOp o; o.kind = ChangeOp::Kind::SetBehaviourParam; o.target = behaviour; o.key = std::move(param); o.number = value; return o; }
inline ChangeOp setBehaviourEnabled(Id behaviour, bool on) { ChangeOp o; o.kind = ChangeOp::Kind::SetBehaviourEnabled; o.target = behaviour; o.number = on ? 1.0 : 0.0; return o; }
}  // namespace ops

}  // namespace nexa::transactions
