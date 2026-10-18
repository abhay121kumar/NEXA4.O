// nexa::runtime — WorldKernel: owns the authoritative world. The ONLY write path is submit(WorldChangeSet)
// on the kernel thread; consumers get a const view, immutable snapshots, incremental deltas and events.
// Background jobs and asset loads produce change sets that are integrated inside tick() within a time budget.
#pragma once
#include <chrono>
#include <deque>
#include <filesystem>
#include <fstream>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "nexa/behaviour/evaluate.hpp"
#include "nexa/foundation/errors.hpp"
#include "nexa/runtime/clock.hpp"
#include "nexa/runtime/dispatcher.hpp"
#include "nexa/runtime/scheduler.hpp"
#include "nexa/transactions/transaction_log.hpp"
#include "nexa/world/world.hpp"

namespace nexa::runtime {

using foundation::Id; using foundation::kNoId; using foundation::Status; using foundation::PropertyBag;
using world::World; using world::WorldEvent; using world::WorldEventKind;
using transactions::WorldChangeSet; using transactions::AppliedChange;

struct DeltaEntry { Id id = kNoId; enum class Kind { Added, Changed, Removed } kind = Kind::Changed; };
struct Delta { std::uint64_t from_generation = 0, to_generation = 0; std::vector<DeltaEntry> entries; bool complete = true; };
struct TickStats { double duration_ms = 0.0; std::size_t jobs_integrated = 0; std::size_t events_dispatched = 0; bool over_budget = false; };

class WorldKernel {
 public:
  explicit WorldKernel(World initial = World("kernel"), unsigned workers = 0) : world_(std::move(initial)), scheduler_(workers) {
    sink_.subscribe([this](const WorldEvent& e) { dispatcher_.enqueue(e); });
    clock_.setDuration(world_.timeline().duration_s);
  }

  // ---- read side
  const World& view() const { return world_; }
  std::shared_ptr<const World> snapshot() const { return std::make_shared<const World>(world_); }
  std::uint64_t generation() const { return generation_; }
  Delta deltaSince(std::uint64_t gen) const {
    Delta d; d.from_generation = gen; d.to_generation = generation_;
    if (gen < baseGeneration_) { d.complete = false; return d; }
    for (auto& [g, entries] : dirty_) if (g > gen) d.entries.insert(d.entries.end(), entries.begin(), entries.end());
    return d;
  }
  std::map<Id, PropertyBag> dynamicStateAt(double t) const { return behaviour::dynamicStateAt(world_, t); }
  TimelineClock& clock() { return clock_; }
  const TimelineClock& clock() const { return clock_; }
  EventDispatcher& events() { return dispatcher_; }
  // Every place a job's work can be waiting: queued or running, finished but not yet drained, or drained but not yet
  // integrated. Missing the middle one made "tick until no work is pending" stop early and drop finished results.
  std::size_t pendingJobs() const { return scheduler_.pending() + scheduler_.completedWaiting() + integration_.size(); }

  // ---- write side (kernel thread only)
  foundation::Result<AppliedChange> submit(const WorldChangeSet& cs) {
    auto r = log_.apply(world_, cs, &sink_);
    if (r.ok()) {
      const AppliedChange& a = r.value(); std::vector<DeltaEntry> entries;
      std::set<Id> created(a.created_entities.begin(), a.created_entities.end()), removed(a.removed_entities.begin(), a.removed_entities.end());
      for (Id id : a.affected) {
        if (created.count(id)) entries.push_back({id, DeltaEntry::Kind::Added});
        else if (removed.count(id)) entries.push_back({id, DeltaEntry::Kind::Removed});
        else if (world_.hasEntity(id)) entries.push_back({id, DeltaEntry::Kind::Changed});
      }
      recordGeneration(std::move(entries));
    }
    return r;
  }
  bool undo() { auto rv = log_.undoDetailed(world_, &sink_); if (!rv) return false; recordRevert(*rv); return true; }
  bool redo() { auto rv = log_.redoDetailed(world_, &sink_); if (!rv) return false; recordRevert(*rv); return true; }
  // N8 step 3: a change of several transactions taken back or put back as one - all of them or, when they are not the
  // newest (or not next to redo), none; every revert is recorded so the projection follows it
  bool undoGroup(const std::vector<std::uint64_t>& numbers) { auto rv = log_.undoGroup(world_, numbers, &sink_); if (!rv) return false; for (const auto& r : *rv) recordRevert(r); return true; }
  bool redoGroup(const std::vector<std::uint64_t>& numbers) { auto rv = log_.redoGroup(world_, numbers, &sink_); if (!rv) return false; for (const auto& r : *rv) recordRevert(r); return true; }
  bool canRedoGroup(const std::vector<std::uint64_t>& numbers) const { return log_.nextToRedo(numbers); }
  std::uint64_t newestTransaction() const { return log_.newest(); }

  // ---- background work
  void scheduleJob(std::string name, JobScheduler::JobFn fn) { scheduler_.submit(std::move(name), std::move(fn)); }
  void requestAsset(Id component, std::filesystem::path file) {
    scheduleJob("asset:" + file.filename().string(), [component, file](const JobScheduler::CancelFlag&) {
      if (!std::filesystem::exists(file)) throw std::runtime_error("ASSET_NOT_FOUND: " + file.string());
      std::ifstream in(file, std::ios::binary); std::stringstream ss; ss << in.rdbuf(); std::string bytes = ss.str();
      WorldChangeSet cs; cs.description = "asset load " + file.filename().string();
      cs.ops.push_back(transactions::ops::setComponentProperty(component, "loaded", foundation::Property{true}));
      cs.ops.push_back(transactions::ops::setComponentProperty(component, "bytes", foundation::Property{static_cast<std::int64_t>(bytes.size())}));
      cs.ops.push_back(transactions::ops::setComponentProperty(component, "content_hash", foundation::Property{static_cast<std::int64_t>(foundation::fnv1a64(bytes) & 0x7fffffffffffffffULL)}));
      return cs;
    });
  }

  // integrate completed jobs within the budget, advance the clock, dispatch events
  TickStats tick(double budget_ms) {
    auto t0 = std::chrono::steady_clock::now(); TickStats st;
    auto elapsed = [&] { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); };
    for (auto& c : scheduler_.drainCompleted()) integration_.push_back(std::move(c));
    while (!integration_.empty() && elapsed() < budget_ms) {
      JobScheduler::Completed c = std::move(integration_.front()); integration_.pop_front();
      if (c.outcome.ok()) {
        auto a = submit(c.outcome.value());
        if (!a.ok()) dispatcher_.enqueue(WorldEvent{0, WorldEventKind::TransactionRejected, kNoId, "", "JOB_REJECTED " + c.name + ": " + a.error().code + " " + a.error().detail});
      } else {
        dispatcher_.enqueue(WorldEvent{0, WorldEventKind::TransactionRejected, kNoId, "", "JOB_FAILED " + c.name + ": " + c.outcome.error().detail});
      }
      st.jobs_integrated++;
    }
    auto now = std::chrono::steady_clock::now();
    if (hasLastTick_) clock_.advance(std::chrono::duration<double>(now - lastTick_).count());
    lastTick_ = now; hasLastTick_ = true;
    st.events_dispatched = dispatcher_.dispatch();
    st.duration_ms = elapsed(); st.over_budget = st.duration_ms > budget_ms;
    return st;
  }

  // ---- persistence (atomic write: temp file then rename)
  Status save(const std::filesystem::path& file) const {
    try {
      std::filesystem::create_directories(file.parent_path());
      std::filesystem::path tmp = file; tmp += ".tmp";
      { std::ofstream out(tmp, std::ios::binary | std::ios::trunc); if (!out) return Status::failure("WRITE_FAILED", tmp.string()); out << world_.dump(); }
      std::error_code ec; if (std::filesystem::exists(file)) std::filesystem::remove(file, ec);
      std::filesystem::rename(tmp, file, ec); if (ec) return Status::failure("RENAME_FAILED", ec.message());
      return foundation::okStatus();
    } catch (const std::exception& ex) { return Status::failure("SAVE_FAILED", ex.what()); }
  }
  Status load(const std::filesystem::path& file) {
    if (!std::filesystem::exists(file)) return Status::failure("FILE_NOT_FOUND", file.string());
    try {
      std::ifstream in(file, std::ios::binary); std::stringstream ss; ss << in.rdbuf();
      World w = World::fromString(ss.str());
      world_ = std::move(w); log_ = transactions::TransactionLog{}; integration_.clear(); dirty_.clear();
      generation_++; baseGeneration_ = generation_;   // consumers must resync
      clock_.setDuration(world_.timeline().duration_s);
      return foundation::okStatus();
    } catch (const std::exception& ex) { return Status::failure("PARSE_ERROR", ex.what()); }
  }

 private:
  // the world's timeline may be written or rewritten by any change; the clock follows it
  void syncClock() { if (clock_.duration() != world_.timeline().duration_s) clock_.setDuration(world_.timeline().duration_s); }

  void recordGeneration(std::vector<DeltaEntry> entries) {
    syncClock();
    generation_++; dirty_.push_back({generation_, std::move(entries)});
    if (dirty_.size() > kMaxGenerations) { baseGeneration_ = dirty_.front().first; dirty_.pop_front(); }
  }
  void recordRevert(const transactions::Reverted& rv) {
    syncClock();
    std::vector<DeltaEntry> entries; std::set<Id> added(rv.entities_added.begin(), rv.entities_added.end()), removed(rv.entities_removed.begin(), rv.entities_removed.end());
    for (Id id : rv.affected) {
      if (removed.count(id)) entries.push_back({id, DeltaEntry::Kind::Removed});
      else if (added.count(id)) entries.push_back({id, DeltaEntry::Kind::Added});
      else if (world_.hasEntity(id)) entries.push_back({id, DeltaEntry::Kind::Changed});
    }
    recordGeneration(std::move(entries));
  }

  static constexpr std::size_t kMaxGenerations = 10000;
  World world_;
  transactions::TransactionLog log_;
  world::EventSink sink_;
  EventDispatcher dispatcher_;
  JobScheduler scheduler_;
  TimelineClock clock_;
  std::deque<JobScheduler::Completed> integration_;
  std::deque<std::pair<std::uint64_t, std::vector<DeltaEntry>>> dirty_;
  std::uint64_t generation_ = 0, baseGeneration_ = 0;
  std::chrono::steady_clock::time_point lastTick_{}; bool hasLastTick_ = false;
};

}  // namespace nexa::runtime
