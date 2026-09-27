// nexa::runtime — job scheduler: background jobs produce WorldChangeSets on worker threads; results are drained
// and integrated on the kernel thread. Jobs never touch the world directly.
#pragma once
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "nexa/foundation/errors.hpp"
#include "nexa/transactions/changeset.hpp"

namespace nexa::runtime {

class JobScheduler {
 public:
  using CancelFlag = std::atomic<bool>;
  using JobFn = std::function<transactions::WorldChangeSet(const CancelFlag&)>;
  struct Completed { std::string name; foundation::Result<transactions::WorldChangeSet> outcome; double duration_ms = 0.0; };

  explicit JobScheduler(unsigned workers = 0) {
    unsigned n = workers ? workers : std::max(1u, std::thread::hardware_concurrency() > 1 ? std::thread::hardware_concurrency() - 1 : 1u);
    for (unsigned i = 0; i < n; ++i) threads_.emplace_back([this] { loop(); });
  }
  ~JobScheduler() { { std::lock_guard<std::mutex> lk(m_); stop_ = true; } cv_.notify_all(); for (auto& t : threads_) t.join(); }
  JobScheduler(const JobScheduler&) = delete; JobScheduler& operator=(const JobScheduler&) = delete;

  void submit(std::string name, JobFn fn) { { std::lock_guard<std::mutex> lk(m_); pending_++; queue_.push_back({std::move(name), std::move(fn)}); } cv_.notify_one(); }
  std::vector<Completed> drainCompleted() { std::lock_guard<std::mutex> lk(m_); std::vector<Completed> out; out.swap(completed_); return out; }
  std::size_t pending() const { return pending_.load(); }
  // Results that have finished but have not been drained into the kernel yet. Without this a caller that loops
  // "while there is work pending, tick" can stop while finished results are still sitting here, and they are then
  // never integrated. Counted separately from pending() because the work itself is done.
  std::size_t completedWaiting() const { std::lock_guard<std::mutex> lk(m_); return completed_.size(); }
  unsigned workers() const { return static_cast<unsigned>(threads_.size()); }
  void cancelAll() { cancel_ = true; }

 private:
  struct Job { std::string name; JobFn fn; };
  void loop() {
    while (true) {
      Job job;
      { std::unique_lock<std::mutex> lk(m_); cv_.wait(lk, [&] { return stop_ || !queue_.empty(); }); if (stop_ && queue_.empty()) return; job = std::move(queue_.front()); queue_.pop_front(); }
      auto t0 = std::chrono::steady_clock::now(); Completed c; c.name = job.name;
      try { c.outcome = foundation::Result<transactions::WorldChangeSet>::success(job.fn(cancel_)); }
      catch (const std::exception& ex) { c.outcome = foundation::Result<transactions::WorldChangeSet>::failure("JOB_FAILED", ex.what()); }
      catch (...) { c.outcome = foundation::Result<transactions::WorldChangeSet>::failure("JOB_FAILED", "unknown exception"); }
      c.duration_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
      { std::lock_guard<std::mutex> lk(m_); completed_.push_back(std::move(c)); pending_--; }
    }
  }
  std::vector<std::thread> threads_;
  std::deque<Job> queue_;
  std::vector<Completed> completed_;
  mutable std::mutex m_;
  std::condition_variable cv_;
  bool stop_ = false;
  std::atomic<bool> cancel_{false};
  std::atomic<std::size_t> pending_{0};
};

}  // namespace nexa::runtime
