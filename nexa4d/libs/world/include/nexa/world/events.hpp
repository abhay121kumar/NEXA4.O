// nexa::world — world events and a synchronous event sink (the runtime adds asynchronous dispatch later).
#pragma once
#include <cstdint>
#include <functional>
#include <map>
#include <string>

#include "nexa/foundation/ids.hpp"

namespace nexa::world {

using foundation::Id; using foundation::kNoId;

enum class WorldEventKind {
  EntityAdded, EntityRemoved, EntityChanged,
  ComponentAdded, ComponentRemoved, ComponentChanged,
  RelationAdded, RelationRemoved,
  BehaviourAdded, BehaviourRemoved,
  ConstraintAdded, ConstraintRemoved, ConstraintViolated,
  DependencyAdded, DependencyRemoved, DependentChanged,
  TransactionApplied, TransactionRejected, TransactionUndone, TransactionRedone
};

struct WorldEvent {
  std::uint64_t seq = 0;
  WorldEventKind kind = WorldEventKind::EntityChanged;
  Id target = kNoId;
  std::string path;
  std::string detail;
};

class EventSink {
 public:
  using Handler = std::function<void(const WorldEvent&)>;
  std::size_t subscribe(Handler h) { std::size_t k = ++nextHandler_; handlers_[k] = std::move(h); return k; }
  void unsubscribe(std::size_t k) { handlers_.erase(k); }
  WorldEvent publish(WorldEvent e) { e.seq = ++seq_; for (auto& [k, h] : handlers_) h(e); return e; }
  std::uint64_t sequence() const { return seq_; }

 private:
  std::map<std::size_t, Handler> handlers_;
  std::size_t nextHandler_ = 0;
  std::uint64_t seq_ = 0;
};

}  // namespace nexa::world
