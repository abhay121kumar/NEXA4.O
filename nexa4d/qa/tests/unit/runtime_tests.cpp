// Phase 2 unit/integration tests - real-time world kernel (written before the implementation; assertions frozen).
// Usage: runtime_tests.exe <result.json> <scratch-dir> <fixtures-dir>
#include "nexa/runtime/kernel.hpp"
#include "nexa/behaviour/evaluate.hpp"
#include "../support/harness.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <map>
#include <set>
#include <thread>

using namespace nexa::foundation;
using namespace nexa::world;
using namespace nexa::transactions;
using namespace nexa::runtime;

static WorldChangeSet chunk(Id parent, int chunkIndex, int count) {
  WorldChangeSet cs; cs.description = "chunk " + std::to_string(chunkIndex);
  for (int i = 0; i < count; ++i) cs.ops.push_back(ops::addEntity("part_" + std::to_string(chunkIndex) + "_" + std::to_string(i), "generated.part", parent));
  return cs;
}
static double percentile(std::vector<double> v, double p) { if (v.empty()) return 0; std::sort(v.begin(), v.end()); size_t k = std::min(v.size() - 1, (size_t)std::llround(p * (v.size() - 1))); return v[k]; }

int main(int argc, char** argv) {
  nexa::test::Harness H;
  const std::string result = argc > 1 ? argv[1] : "runtime-result.json";
  const std::filesystem::path scratch = argc > 2 ? argv[2] : ".";
  const std::filesystem::path fixtures = argc > 3 ? argv[3] : ".";
  std::filesystem::create_directories(scratch);

  // ---- K1 submit marks dirty; deltas are incremental and generation increases
  { WorldKernel k(World("k1"), 1);
    WorldChangeSet cs; cs.ops.push_back(ops::addEntity("root", "t"));
    auto r = k.submit(cs);
    Id root = r.ok() ? r.value().created_ids[0] : kNoId;
    std::uint64_t g1 = k.generation();
    WorldChangeSet cs2; cs2.ops.push_back(ops::setState(root, "level", Property{0.5}));
    k.submit(cs2);
    Delta d = k.deltaSince(0), d2 = k.deltaSince(g1);
    H.check("kernel.generation_increments", r.ok() && g1 == 1 && k.generation() == 2);
    H.check("kernel.delta_since_zero_lists_added_then_changed", d.complete && d.entries.size() == 2 && d.entries[0].kind == DeltaEntry::Kind::Added && d.entries[1].kind == DeltaEntry::Kind::Changed && d.entries[1].id == root);
    H.check("kernel.delta_since_generation_is_incremental", d2.complete && d2.entries.size() == 1 && d2.entries[0].kind == DeltaEntry::Kind::Changed); }

  // ---- K2 a consumer mirror updated ONLY from deltas equals the authoritative state (thousands of entities, incremental)
  { WorldKernel k(World("k2"), 1);
    WorldChangeSet cs; cs.ops.push_back(ops::addEntity("root", "t")); Id root = k.submit(cs).value().created_ids[0];
    std::map<Id, std::string> mirror; std::uint64_t seen = 0; std::size_t pulls = 0;
    auto sync = [&] { Delta d = k.deltaSince(seen); for (auto& e : d.entries) { if (e.kind == DeltaEntry::Kind::Removed) mirror.erase(e.id); else { mirror[e.id] = k.view().entityCanonical(e.id); ++pulls; } } seen = d.to_generation; };
    sync();
    for (int c = 0; c < 50; ++c) { k.submit(chunk(root, c, 100)); sync(); }
    WorldChangeSet rm; rm.ops.push_back(ops::removeEntity(k.view().descendants(root)[10])); k.submit(rm); sync();
    bool equal = mirror.size() == k.view().entities().size();
    for (auto& [id, e] : k.view().entities()) if (!mirror.count(id) || mirror[id] != k.view().entityCanonical(id)) equal = false;
    H.check("kernel.thousands_of_entities_update_incrementally", equal && k.view().entities().size() == 5000 && pulls <= 5001 + 60, "entities=" + std::to_string(k.view().entities().size()) + " pulls=" + std::to_string(pulls));
    H.control("kernel.control_consumer_ignoring_deltas_is_stale", [&] { std::map<Id, std::string> stale = mirror; WorldChangeSet x; x.ops.push_back(ops::setState(root, "v", Property{1.0})); k.submit(x); return stale[root] != k.view().entityCanonical(root); }()); }

  // ---- K3 consumers cannot corrupt authoritative state: snapshots are immutable copies, reads race-free
  { WorldKernel k(World("k3"), 1);
    WorldChangeSet cs; cs.ops.push_back(ops::addEntity("root", "t")); Id root = k.submit(cs).value().created_ids[0];
    std::shared_ptr<const World> snap = k.snapshot(); std::uint64_t h = snap->contentHash();
    std::atomic<bool> stop{false}; std::atomic<int> mismatches{0};
    std::thread reader([&] { while (!stop) { if (snap->contentHash() != h) mismatches++; } });
    for (int i = 0; i < 100; ++i) { WorldChangeSet x; x.ops.push_back(ops::setState(root, "v", Property{double(i)})); k.submit(x); }
    stop = true; reader.join();
    H.check("kernel.snapshot_immutable_under_concurrent_writes", mismatches == 0 && snap->contentHash() == h && k.view().contentHash() != h);
    H.check("kernel.only_write_path_is_submit", std::is_const_v<std::remove_reference_t<decltype(k.view())>> && std::is_same_v<decltype(k.snapshot()), std::shared_ptr<const World>>); }

  // ---- K4 timeline clock + dynamic state; deterministic playback
  { World w("k4"); Id root = w.addEntity("root", "t"); Id a = w.addEntity("a", "t.p", root);
    w.addBehaviour(a, BehaviourType::Rotate, "angle_deg", {{"rate_deg_per_s", 90.0}}); w.setDuration(4.0); w.addKeyframe(2.0, root, "phase", Property{std::int64_t{1}}); w.entity(root).state.set("phase", std::int64_t{0});
    WorldKernel k(w, 1);
    k.clock().seek(1.0);
    auto s = k.dynamicStateAt(k.clock().time());
    const double* ang = s.count(a) ? s[a].get<double>("angle_deg") : nullptr;
    H.check("clock.seek_and_dynamic_state", ang && std::fabs(*ang - 90.0) < 1e-9 && s.count(root) == 0);
    auto s3 = k.dynamicStateAt(3.0); const std::int64_t* ph = s3.count(root) ? s3[root].get<std::int64_t>("phase") : nullptr;
    H.check("clock.keyframe_visible_in_dynamic_state", ph && *ph == 1);
    auto full = nexa::behaviour::stateAt(k.view(), 3.0);
    H.check("clock.dynamic_state_matches_full_state", canonicalDump(full.states[a].toJson()) == canonicalDump(nexa::behaviour::stateAt(k.view(), 3.0).states[a].toJson()) && std::fabs(*full.states[a].get<double>("angle_deg") - *s3[a].get<double>("angle_deg")) < 1e-12);
    k.clock().seek(0.0); k.clock().play(); k.clock().setRate(2.0); k.clock().advance(0.5);
    H.check("clock.play_rate_advance", std::fabs(k.clock().time() - 1.0) < 1e-12 && k.clock().playing());
    k.clock().advance(10.0);
    H.check("clock.clamps_to_duration", std::fabs(k.clock().time() - 4.0) < 1e-12);
    auto d1 = k.dynamicStateAt(2.5), d2 = k.dynamicStateAt(2.5);
    H.check("clock.deterministic_playback", canonicalDump(d1[a].toJson()) == canonicalDump(d2[a].toJson())); }

  // ---- K5 background job integrated on tick; events dispatched on the calling thread
  { WorldKernel k(World("k5"), 2);
    WorldChangeSet cs; cs.ops.push_back(ops::addEntity("root", "t")); Id root = k.submit(cs).value().created_ids[0];
    std::thread::id mainId = std::this_thread::get_id(); std::thread::id handlerId; int applied = 0;
    k.events().subscribe([&](const WorldEvent& e) { if (e.kind == WorldEventKind::TransactionApplied) { handlerId = std::this_thread::get_id(); applied++; } });
    k.tick(8.0);   // flush the events of the first submit
    applied = 0;
    k.scheduleJob("gen", [root](const std::atomic<bool>&) { std::this_thread::sleep_for(std::chrono::milliseconds(20)); return chunk(root, 0, 10); });
    int ticks = 0; while (k.pendingJobs() > 0 && ticks < 500) { k.tick(8.0); std::this_thread::sleep_for(std::chrono::milliseconds(2)); ++ticks; }
    k.tick(8.0);
    H.check("kernel.background_job_integrated", k.view().entities().size() == 11 && applied == 1);
    H.check("kernel.events_dispatched_on_tick_thread", handlerId == mainId);
    // a failing job produces a structured failure event and leaves the world unchanged
    std::uint64_t before = k.view().contentHash(); std::string failDetail;
    k.events().subscribe([&](const WorldEvent& e) { if (e.kind == WorldEventKind::TransactionRejected) failDetail = e.detail; });
    k.scheduleJob("boom", [](const std::atomic<bool>&) -> WorldChangeSet { throw std::runtime_error("provider exploded"); });
    ticks = 0; while (k.pendingJobs() > 0 && ticks < 500) { k.tick(8.0); std::this_thread::sleep_for(std::chrono::milliseconds(2)); ++ticks; }
    k.tick(8.0);
    H.control("kernel.control_failing_job_reported_not_applied", k.view().contentHash() == before && failDetail.find("JOB_FAILED") != std::string::npos && failDetail.find("boom") != std::string::npos); }

  // ---- K6 responsiveness: main thread stays under budget while a T3 world (5,000 parts) generates in the background
  { WorldKernel k(World("k6"), 0);
    WorldChangeSet cs; cs.ops.push_back(ops::addEntity("root", "t")); Id root = k.submit(cs).value().created_ids[0];
    for (int c = 0; c < 50; ++c) k.scheduleJob("gen" + std::to_string(c), [root, c](const std::atomic<bool>&) { std::this_thread::sleep_for(std::chrono::milliseconds(3)); return chunk(root, c, 100); });
    // RUN 1 (2026-09-06) FAILED kernel.ticks_sampled with 96 ticks: a fixed 3 s window at a 16.7 ms cadence assumed
    // sub-millisecond sleep granularity; Windows timers tick at ~15.6 ms, halving the sample count. The loop now runs
    // until the sample count itself is sufficient (>= 120 ticks) AND the window has elapsed AND no jobs are pending.
    // The measured criteria (RT-3 max stall, p95 budget) are unchanged.
    std::vector<double> tickMs; auto start = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - start < std::chrono::seconds(3) || k.pendingJobs() > 0 || tickMs.size() < 120) {
      auto t0 = std::chrono::steady_clock::now(); k.tick(8.0);
      double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); tickMs.push_back(ms);
      std::this_thread::sleep_until(t0 + std::chrono::microseconds(16667));
      if (std::chrono::steady_clock::now() - start > std::chrono::seconds(30)) break;
    }
    k.tick(50.0);
    double p95 = percentile(tickMs, 0.95), mx = *std::max_element(tickMs.begin(), tickMs.end());
    H.timing("k6_tick_p95_ms", p95); H.timing("k6_tick_max_ms", mx);
    H.check("kernel.RT3_no_main_thread_stall_over_100ms_during_generation", mx <= 100.0, "max=" + std::to_string(mx));
    H.check("kernel.tick_p95_within_interactive_frame_budget_33ms", p95 <= 33.3, "p95=" + std::to_string(p95));
    H.check("kernel.all_background_chunks_integrated", k.view().entities().size() == 5001 && k.pendingJobs() == 0, std::to_string(k.view().entities().size()));
    H.check("kernel.ticks_sampled", tickMs.size() >= 100, std::to_string(tickMs.size()));
    H.control("kernel.control_stall_detector_reports_slow_consumer", [&] { WorldKernel k2(World("k6b"), 1); k2.events().subscribe([](const WorldEvent&) { std::this_thread::sleep_for(std::chrono::milliseconds(60)); }); WorldChangeSet x; x.ops.push_back(ops::addEntity("r", "t")); k2.submit(x); TickStats st = k2.tick(8.0); return st.over_budget && st.duration_ms >= 50.0; }()); }

  // ---- K7 save/load lifecycle: atomic write, identical hash, no temp file left, deltas resync after load
  { WorldKernel k(World("k7"), 1);
    WorldChangeSet cs; cs.ops.push_back(ops::addEntity("root", "t")); Id root = k.submit(cs).value().created_ids[0]; k.submit(chunk(root, 0, 20));
    std::filesystem::path file = scratch / "k7.nexaworld.json";
    auto s = k.save(file);
    WorldKernel k2(World("empty"), 1); auto l = k2.load(file);
    bool noTmp = true; for (auto& p : std::filesystem::directory_iterator(scratch)) if (p.path().string().find(".tmp") != std::string::npos) noTmp = false;
    H.check("kernel.save_load_round_trip_identical", s.ok() && l.ok() && k2.view().contentHash() == k.view().contentHash() && k2.view().entities().size() == 21);
    H.check("kernel.save_is_atomic_no_temp_left", noTmp && std::filesystem::exists(file));
    Delta d = k2.deltaSince(0);
    H.check("kernel.load_requires_full_resync", !d.complete);
    auto bad = k2.load(scratch / "does-not-exist.json");
    H.check("kernel.load_missing_file_is_structured_failure", !bad.ok() && bad.error().code == "FILE_NOT_FOUND" && k2.view().entities().size() == 21); }

  // ---- K8 asset streaming: background read completes into the world through a change set; missing asset is a structured failure
  { WorldKernel k(World("k8"), 2);
    WorldChangeSet cs; cs.ops.push_back(ops::addEntity("root", "t")); Id root = k.submit(cs).value().created_ids[0];
    PropertyBag ar; ar.set("uri", std::string("fixtures/v1/stool.json")); WorldChangeSet c2; c2.ops.push_back(ops::addComponent(root, "asset_ref", ar)); Id comp = k.submit(c2).value().created_ids[0];
    k.requestAsset(comp, fixtures / "stool.json");
    int ticks = 0; while (k.pendingJobs() > 0 && ticks < 1000) { k.tick(8.0); std::this_thread::sleep_for(std::chrono::milliseconds(2)); ++ticks; }
    k.tick(8.0);
    const Component& c = k.view().component(comp);
    const bool* loaded = c.props.get<bool>("loaded"); const std::int64_t* bytes = c.props.get<std::int64_t>("bytes");
    H.check("streaming.asset_loaded_via_changeset", loaded && *loaded && bytes && *bytes == (std::int64_t)std::filesystem::file_size(fixtures / "stool.json"));
    std::string failDetail; k.events().subscribe([&](const WorldEvent& e) { if (e.kind == WorldEventKind::TransactionRejected) failDetail = e.detail; });
    std::uint64_t before = k.view().contentHash();
    k.requestAsset(comp, fixtures / "missing-asset.bin");
    ticks = 0; while (k.pendingJobs() > 0 && ticks < 1000) { k.tick(8.0); std::this_thread::sleep_for(std::chrono::milliseconds(2)); ++ticks; }
    k.tick(8.0);
    H.check("streaming.missing_asset_structured_failure", failDetail.find("ASSET_NOT_FOUND") != std::string::npos && k.view().contentHash() == before); }

  // ---- K9 undo/redo through the kernel produce correct deltas
  { WorldKernel k(World("k9"), 1);
    WorldChangeSet cs; cs.ops.push_back(ops::addEntity("root", "t")); Id root = k.submit(cs).value().created_ids[0];
    k.submit(chunk(root, 0, 5)); std::uint64_t g = k.generation(); std::uint64_t h = k.view().contentHash();
    bool u = k.undo(); Delta du = k.deltaSince(g);
    int removed = 0; for (auto& e : du.entries) if (e.kind == DeltaEntry::Kind::Removed) removed++;
    bool r = k.redo();
    H.check("kernel.undo_redo_emit_deltas_and_restore", u && r && removed == 5 && k.view().contentHash() == h && k.view().entities().size() == 6); }

  // ---- R9 "tick until nothing is pending" must integrate every job (added in Phase 7, where results were dropped)
  { World w("drain"); Id root = w.addEntity("r", "t");
    WorldKernel k(w, 2);
    for (int i = 0; i < 8; ++i)
      k.scheduleJob("gen", [root, i](const std::atomic<bool>&) {
        WorldChangeSet cs;
        for (int n = 0; n < 20; ++n) cs.ops.push_back(ops::addEntity("j_" + std::to_string(i) + "_" + std::to_string(n), "t.p", root));
        return cs;
      });
    // wait until no worker is still running, so every result is finished and only waiting to be drained
    int spin = 0; while (k.pendingJobs() > 0 && spin++ < 200000) { if (spin % 1000 == 0) std::this_thread::sleep_for(std::chrono::milliseconds(1)); if (spin > 2000) k.tick(8.0); }
    H.check("kernel.tick_until_idle_integrates_every_job", k.view().entities().size() == 161,
            "expected 161 entities, found " + std::to_string(k.view().entities().size()));
    H.check("kernel.no_work_is_pending_once_everything_is_integrated", k.pendingJobs() == 0); }

  // added 2026-09-07 after the running application could not play a thing it had just made: a timeline written into
  // an already-made world left the clock at a duration of zero, so nothing moved and time could not be scrubbed.
  { WorldKernel k(World("clock"), 0);
    H.check("kernel.a_world_with_no_timeline_has_no_length", k.clock().duration() == 0.0);
    WorldChangeSet cs; cs.description = "a timeline arrives after the world was made";
    cs.ops.push_back(ops::setTimelineDuration(6.0));
    H.check("kernel.the_clock_follows_a_timeline_written_later", k.submit(cs).ok() && k.clock().duration() == 6.0);
    k.clock().seek(6.0);
    WorldChangeSet shorter; shorter.ops.push_back(ops::setTimelineDuration(2.0));
    H.check("kernel.a_shorter_timeline_brings_the_clock_back_inside_it",
            k.submit(shorter).ok() && k.clock().duration() == 2.0 && k.clock().time() == 2.0);
    H.check("kernel.taking_the_timeline_back_takes_its_length_back", k.undo() && k.clock().duration() == 6.0); }

  return H.finish(result);
}
