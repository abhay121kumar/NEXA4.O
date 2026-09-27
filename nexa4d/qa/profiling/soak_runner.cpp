// Phase 11 long-duration test. Not part of the unit suite: it is meant to run for minutes, not milliseconds.
//
// It drives a kernel the way a long session does: background generation, edits, undo and redo, time sampling, and
// periodic saves and reloads. Every ten seconds it records the process working set, the entity count and the
// content hash. What it is looking for is drift: memory that only goes up, a world that stops being itself, or a
// save that stops round-tripping.
//
// Usage: soak_runner.exe <report.json> <scratch-dir> [seconds]
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include <windows.h>
#include <psapi.h>

#include "nexa/behaviour/evaluate.hpp"
#include "nexa/runtime/kernel.hpp"
#include "nexa/runtime/session.hpp"

using nexa::foundation::Id;
using nexa::foundation::Json;
using nexa::foundation::metres;
using nexa::foundation::PropertyBag;
using nexa::world::World;
namespace ops = nexa::transactions::ops;

static double workingSetMb() {
  PROCESS_MEMORY_COUNTERS pmc{};
  if (!GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) return -1.0;
  return static_cast<double>(pmc.WorkingSetSize) / (1024.0 * 1024.0);
}

int main(int argc, char** argv) {
  const std::string reportPath = argc > 1 ? argv[1] : "soak-report.json";
  const std::filesystem::path scratch = argc > 2 ? std::filesystem::path(argv[2]) : std::filesystem::path("soak-scratch");
  const double seconds = argc > 3 ? std::atof(argv[3]) : 300.0;
  std::error_code ec;
  std::filesystem::create_directories(scratch, ec);

  World world("soak");
  const Id root = world.addEntity("thing", "physical.assembly");
  const Id driver = world.addEntity("driver", "physical.part", root);
  PropertyBag g; g.set("primitive", std::string("cylinder")); g.set("radius", metres(0.05)); g.set("height", metres(0.4));
  world.addComponent(driver, "geometry", g);
  world.entity(driver).state.set("angle_deg", 0.0);
  world.addBehaviour(driver, nexa::world::BehaviourType::Rotate, "angle_deg", {{"rate_deg_per_s", 360.0}});
  world.setDuration(10.0);

  const std::uint64_t baseHash = world.contentHash();
  const std::size_t baseEntities = world.entities().size();

  nexa::runtime::WorldKernel kernel(std::move(world), 2);
  nexa::runtime::AutosavePolicy policy; policy.interval_s = 20.0; policy.keep = 3;
  nexa::runtime::SessionJournal journal(scratch / "journal", "soak", policy);
  journal.begin();
  nexa::runtime::Telemetry telemetry;
  telemetry.enable();

  Json report;
  report["schema"] = "nexa.soak-report.v1";
  report["requested_seconds"] = seconds;
  report["samples"] = Json::array();

  const auto started = std::chrono::steady_clock::now();
  auto elapsed = [&started] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count(); };
  double nextSample = 0.0;
  std::size_t cycles = 0, undone = 0, saves = 0, reloads = 0, rejected = 0;
  double worstTickMs = 0.0, worstReloadMs = 0.0;
  bool hashStable = true, reloadStable = true, everConsistent = true;
  double firstMb = -1.0, lastMb = -1.0, peakMb = -1.0;

  while (elapsed() < seconds) {
    // background generation, the way a real session gets its content
    for (int c = 0; c < 2; ++c)
      kernel.scheduleJob("gen", [root, cycles, c](const std::atomic<bool>&) {
        nexa::transactions::WorldChangeSet cs;
        cs.description = "soak generation";
        PropertyBag gg; gg.set("primitive", std::string("box")); gg.set("x", metres(0.05)); gg.set("y", metres(0.05)); gg.set("z", metres(0.05));
        for (int i = 0; i < 40; ++i)
          cs.ops.push_back(ops::addEntityWith("g_" + std::to_string(cycles) + "_" + std::to_string(c) + "_" + std::to_string(i),
                                              "physical.part", root, {{"geometry", gg}}));
        return cs;
      });
    int guard = 0;
    while (kernel.pendingJobs() > 0 && guard++ < 4000) {
      const auto t0 = std::chrono::steady_clock::now();
      kernel.tick(8.0);
      const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
      worstTickMs = std::max(worstTickMs, ms);
      telemetry.measure("tick", ms);
    }

    // an edit, and time inspected while it stands
    nexa::transactions::WorldChangeSet edit;
    edit.ops.push_back(ops::setNumber(kernel.view().entities().begin()->first, "state.angle_deg", 45.0));
    if (!kernel.submit(edit).ok()) rejected++;
    for (double t = 0.0; t < 1.0; t += 0.25) (void)kernel.dynamicStateAt(t);
    telemetry.count("edit");

    // save and reload, so any drift in serialisation shows up
    const std::filesystem::path file = scratch / "soak-world.json";
    if (kernel.save(file).ok()) {
      saves++;
      const auto t0 = std::chrono::steady_clock::now();
      try {
        std::ifstream in(file);
        std::stringstream buffer; buffer << in.rdbuf();
        World reloaded = World::fromString(buffer.str());
        if (reloaded.contentHash() != kernel.view().contentHash()) reloadStable = false;
        if (!reloaded.validate().empty()) everConsistent = false;
        reloads++;
      } catch (const std::exception&) { reloadStable = false; }
      worstReloadMs = std::max(worstReloadMs, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
    }
    journal.autosave(kernel.view(), kernel.generation());

    // and everything added in this cycle is taken back, so the world must return to exactly what it was
    while (kernel.undo()) { undone++; kernel.tick(4.0); }
    if (kernel.view().contentHash() != baseHash) hashStable = false;
    if (!kernel.view().validate().empty()) everConsistent = false;
    cycles++;

    if (elapsed() >= nextSample) {
      const double mb = workingSetMb();
      if (firstMb < 0.0) firstMb = mb;
      lastMb = mb;
      peakMb = std::max(peakMb, mb);
      Json sample{{"at_s", elapsed()}, {"working_set_mb", mb}, {"cycles", cycles},
                  {"entities", kernel.view().entities().size()}, {"content_hash", kernel.view().contentHash()},
                  {"hash_is_the_starting_hash", kernel.view().contentHash() == baseHash}};
      report["samples"].push_back(sample);
      std::printf("t=%6.1fs mem=%7.1f MB cycles=%zu entities=%zu hash_stable=%s\n", elapsed(), mb, cycles,
                  kernel.view().entities().size(), kernel.view().contentHash() == baseHash ? "yes" : "NO");
      std::fflush(stdout);
      nextSample = elapsed() + 10.0;
    }
  }
  journal.endCleanly();

  report["ran_seconds"] = elapsed();
  report["cycles"] = cycles;
  report["undos"] = undone;
  report["saves"] = saves;
  report["reloads"] = reloads;
  report["rejected_edits"] = rejected;
  report["worst_tick_ms"] = worstTickMs;
  report["worst_reload_ms"] = worstReloadMs;
  report["entities_at_end"] = kernel.view().entities().size();
  report["entities_at_start"] = baseEntities;
  report["world_returned_to_itself_every_cycle"] = hashStable;
  report["save_and_reload_matched_every_time"] = reloadStable;
  report["world_always_internally_consistent"] = everConsistent;
  report["working_set_first_mb"] = firstMb;
  report["working_set_last_mb"] = lastMb;
  report["working_set_peak_mb"] = peakMb;
  report["working_set_growth_mb"] = (firstMb >= 0.0 && lastMb >= 0.0) ? lastMb - firstMb : -1.0;
  report["telemetry"] = telemetry.toJson();
  {
    std::ofstream out(reportPath);
    out << report.dump(2) << "\n";
  }
  std::printf("soak: cycles=%zu hash_stable=%s reload_stable=%s consistent=%s growth=%.1f MB worst_tick=%.2f ms\n",
              cycles, hashStable ? "yes" : "NO", reloadStable ? "yes" : "NO", everConsistent ? "yes" : "NO",
              report["working_set_growth_mb"].get<double>(), worstTickMs);
  const bool ok = hashStable && reloadStable && everConsistent && cycles > 0;
  return ok ? 0 : 1;
}
