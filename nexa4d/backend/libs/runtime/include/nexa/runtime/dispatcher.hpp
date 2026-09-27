// nexa::runtime — event dispatcher: thread-safe enqueue from anywhere, delivery only on the thread that calls dispatch().
#pragma once
#include <deque>
#include <functional>
#include <map>
#include <mutex>

#include "nexa/world/events.hpp"

namespace nexa::runtime {

class EventDispatcher {
 public:
  using Handler = std::function<void(const world::WorldEvent&)>;
  std::size_t subscribe(Handler h) { std::size_t k = ++next_; handlers_[k] = std::move(h); return k; }
  void unsubscribe(std::size_t k) { handlers_.erase(k); }
  void enqueue(world::WorldEvent e) { std::lock_guard<std::mutex> lk(m_); queue_.push_back(std::move(e)); }
  std::size_t dispatch() {
    std::deque<world::WorldEvent> batch; { std::lock_guard<std::mutex> lk(m_); batch.swap(queue_); }
    for (auto& e : batch) for (auto& [k, h] : handlers_) h(e);
    return batch.size();
  }
  std::size_t queued() const { std::lock_guard<std::mutex> lk(m_); return queue_.size(); }

 private:
  std::map<std::size_t, Handler> handlers_;
  std::size_t next_ = 0;
  std::deque<world::WorldEvent> queue_;
  mutable std::mutex m_;
};

}  // namespace nexa::runtime
