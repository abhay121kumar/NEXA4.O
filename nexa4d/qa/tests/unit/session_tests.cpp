// Phase 11 — production hardening, the parts that live in the core. Frozen before the run.
//
// Checkpoints this file serves: old world versions migrate (the compatibility suite carries that), provider
// outages do not corrupt projects, and the pieces that make crash recovery, autosave, telemetry consent and
// minimum-capability mode real rather than claimed.
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

#include "nexa/creation/synthesis.hpp"
#include "nexa/runtime/kernel.hpp"
#include "nexa/runtime/session.hpp"
#include "../support/harness.hpp"

using nexa::foundation::Id;
using nexa::foundation::Json;
using nexa::foundation::metres;
using nexa::foundation::PropertyBag;
using namespace nexa::runtime;
using nexa::world::World;

static World smallWorld(const char* name) {
  World w(name);
  const Id root = w.addEntity("thing", "physical.assembly");
  const Id part = w.addEntity("part", "physical.part", root);
  PropertyBag g; g.set("primitive", std::string("box")); g.set("x", metres(0.4)); g.set("y", metres(0.3)); g.set("z", metres(0.2));
  w.addComponent(part, "geometry", g);
  w.entity(root).state.set("rpm", 120.0);
  return w;
}

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::filesystem::path scratch = argc > 2 ? std::filesystem::path(argv[2]) : std::filesystem::path("session-scratch");
  std::error_code ec;
  std::filesystem::remove_all(scratch, ec);
  std::filesystem::create_directories(scratch, ec);

  // ---- 1. autosave is atomic, kept to a limit, and on a policy
  {
    const auto dir = scratch / "autosave";
    AutosavePolicy policy; policy.interval_s = 0.0; policy.keep = 3;
    SessionJournal journal(dir, "s1", policy);
    h.check("P11_1_a_session_can_be_opened", journal.begin().ok() && std::filesystem::exists(dir / "session.json"));
    World w = smallWorld("autosave");
    bool allSaved = true;
    for (int i = 0; i < 5; ++i) if (!journal.autosave(w, static_cast<std::uint64_t>(i + 1)).ok()) allSaved = false;
    h.check("P11_2_autosaves_are_written", allSaved);
    std::size_t files = 0;
    for (const auto& entry : std::filesystem::directory_iterator(dir))
      if (entry.path().filename().string().rfind("autosave-", 0) == 0) files++;
    h.check("P11_3_only_the_agreed_number_of_autosaves_is_kept", files == policy.keep,
            "kept " + std::to_string(files));
    bool noPartials = true;
    for (const auto& entry : std::filesystem::directory_iterator(dir))
      if (entry.path().extension() == ".partial") noPartials = false;
    h.check("P11_4_no_half_written_file_is_left_behind", noPartials);

    AutosavePolicy slow; slow.interval_s = 3600.0;
    SessionJournal patient(scratch / "patient", "s2", slow);
    patient.begin();
    h.check("P11_5_the_first_autosave_happens_at_once", patient.autosave(w, 1).ok());
    h.control("F11_1_autosaves_do_not_run_more_often_than_agreed", !patient.autosave(w, 2).ok());
    h.check("P11_6_but_an_autosave_can_be_forced_when_it_matters", patient.autosave(w, 3, true).ok());
  }

  // ---- 2. a session that is killed is recoverable; one that is closed properly is not offered back
  {
    const auto dir = scratch / "crash";
    AutosavePolicy policy; policy.interval_s = 0.0;
    World w = smallWorld("crash");
    const auto hashBefore = w.contentHash();
    {
      SessionJournal journal(dir, "killed", policy);
      journal.begin();
      journal.autosave(w, 7);
      // and now the process dies: endCleanly is never called
    }
    Recovery found = SessionJournal::findRecoverable(dir);
    h.check("P11_7_a_killed_session_is_detected", found.available && found.generation == 7 && !found.reason.empty());
    h.check("P11_8_the_offer_is_made_in_ordinary_words",
            found.reason.find("stopped unexpectedly") != std::string::npos);
    auto recovered = SessionJournal::recover(found);
    h.check("P11_9_the_work_comes_back_exactly",
            recovered.ok() && recovered.value().contentHash() == hashBefore);

    const auto clean = scratch / "clean";
    {
      SessionJournal journal(clean, "closed", policy);
      journal.begin();
      journal.autosave(w, 3);
      journal.endCleanly();
    }
    Recovery none = SessionJournal::findRecoverable(clean);
    h.control("F11_2_a_properly_closed_session_is_not_offered_back",
              !none.available && none.reason.find("closed properly") != std::string::npos);
    Recovery nothing = SessionJournal::findRecoverable(scratch / "never-used");
    h.control("F11_3_a_directory_with_no_session_offers_nothing", !nothing.available);

    const auto lost = scratch / "lost";
    {
      SessionJournal journal(lost, "lost", policy);
      journal.begin();
      journal.autosave(w, 4);
      for (const auto& entry : std::filesystem::directory_iterator(lost))
        if (entry.path().filename().string().rfind("autosave-", 0) == 0) std::filesystem::remove(entry.path());
    }
    Recovery gone = SessionJournal::findRecoverable(lost);
    h.control("F11_4_a_missing_autosave_is_reported_not_pretended",
              !gone.available && gone.reason.find("missing") != std::string::npos);
  }

  // ---- 3. a provider outage part way through building must not corrupt anything
  {
    struct FailingSink final : nexa::creation::IWorldSink {
      WorldKernel& kernel;
      int fail_after = -1, calls = 0;
      explicit FailingSink(WorldKernel& k) : kernel(k) {}
      nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override {
        if (fail_after >= 0 && calls >= fail_after) { calls++; return nexa::foundation::Result<nexa::transactions::AppliedChange>::failure("PROVIDER_OUTAGE", "the provider stopped answering"); }
        calls++;
        return kernel.submit(cs);
      }
    };
    nexa::planning::CreationPlan plan;
    plan.purpose = "hold things"; plan.strategy = "parametric-assembly"; plan.provider_id = "p";
    plan.entities.push_back({"root", "thing", "physical.assembly", "", Json{{"bounding", {{"x", 1.0}, {"y", 1.0}, {"z", 1.0}}}}});
    for (int i = 0; i < 4; ++i)
      plan.entities.push_back({"part_" + std::to_string(i), "part " + std::to_string(i), "physical.part", "root",
                               Json{{"geometry", {{"primitive", "box"}, {"x", 0.2}, {"y", 0.2}, {"z", 0.2}}}}});

    const auto dir = scratch / "outage";
    AutosavePolicy policy; policy.interval_s = 0.0;
    World empty("outage");
    WorldKernel kernel(std::move(empty), 1);
    SessionJournal journal(dir, "outage", policy);
    journal.begin();
    FailingSink sink(kernel);
    nexa::creation::UserEdits noEdits;
    nexa::creation::SynthesisState state;
    nexa::creation::Synthesiser synth(plan, sink, noEdits);
    synth.runNext(state);                                  // the top-level thing lands
    journal.autosave(kernel.view(), kernel.generation());
    const auto hashAfterFirst = kernel.view().contentHash();
    const std::size_t entitiesAfterFirst = kernel.view().entities().size();
    sink.fail_after = sink.calls;                          // the provider goes down
    auto failed = synth.runNext(state);
    h.control("F11_5_a_provider_outage_is_reported_with_its_cause",
              !failed.ok && failed.error_code == "PROVIDER_OUTAGE" && state.failed);
    h.check("P11_10_nothing_already_built_is_damaged_by_an_outage",
            kernel.view().contentHash() == hashAfterFirst && kernel.view().entities().size() == entitiesAfterFirst &&
            kernel.view().validate().empty());
    const Json carried = state.toJson();
    h.check("P11_11_where_it_got_to_can_be_written_down",
            journal.autosave(kernel.view(), kernel.generation(), true).ok() && !carried.empty());
    sink.fail_after = -1;                                  // the provider comes back
    nexa::creation::SynthesisState resumed = nexa::creation::SynthesisState::fromJson(carried);
    nexa::creation::Synthesiser again(plan, sink, noEdits);
    again.runAll(resumed);
    h.check("P11_12_building_resumes_and_finishes_after_the_provider_returns",
            resumed.done() && kernel.view().entities().size() == plan.entities.size() &&
            kernel.view().validate().empty());
    journal.endCleanly();
    h.check("P11_13_the_project_is_still_openable_afterwards",
            !SessionJournal::findRecoverable(dir).available);
  }

  // ---- 4. telemetry is off until it is turned on, and says what it records
  {
    Telemetry telemetry;
    telemetry.count("world.opened");
    telemetry.measure("tick", 12.5);
    h.control("F11_6_nothing_is_recorded_while_telemetry_is_off",
              !telemetry.enabled() && telemetry.counter("world.opened") == 0 && telemetry.measurements() == 0);
    const auto file = scratch / "telemetry" / "telemetry.json";
    h.control("F11_7_and_nothing_is_written_while_it_is_off",
              !telemetry.write(file).ok() && !std::filesystem::exists(file));
    telemetry.enable();
    telemetry.count("world.opened");
    telemetry.count("edit.applied", 3);
    telemetry.measure("tick", 12.5);
    telemetry.measure("tick", 7.5);
    h.check("P11_14_once_turned_on_it_counts_and_measures",
            telemetry.counter("world.opened") == 1 && telemetry.counter("edit.applied") == 3 && telemetry.measurements() == 1);
    h.check("P11_15_it_says_exactly_what_it_records",
            telemetry.whatIsRecorded().size() >= 3 &&
            telemetry.toJson().at("local_only").get<bool>() == true);
    h.check("P11_16_it_writes_where_it_is_told", telemetry.write(file).ok() && std::filesystem::exists(file));
    Json written;
    { std::ifstream in(file); in >> written; }
    const std::string dump = written.dump();
    static const char* kMustNotAppear[] = {"prompt", "source_prompt", "entity_name", "user"};
    bool leaked = false;
    for (const char* term : kMustNotAppear) if (dump.find(term) != std::string::npos) leaked = true;
    h.check("P11_17_what_is_written_carries_no_content_and_no_identity", !leaked);
    h.check("P11_18_the_mean_is_computed_for_each_measurement",
            std::abs(written.at("timings").at("tick").at("mean_ms").get<double>() - 10.0) < 1e-9);
    telemetry.disable();
    h.control("F11_8_turning_it_off_forgets_what_it_had",
              !telemetry.enabled() && telemetry.counter("edit.applied") == 0);
  }

  // ---- 5. minimum capability: with nothing but storage, the product still works and says what is missing
  {
    Environment bare;
    bare.writable_storage = true;
    h.check("P11_19_with_nothing_configured_the_product_still_works", canStillWork(bare));
    const auto lines = capabilityLines(bare);
    std::string all;
    for (const auto& l : lines) all += l + "\n";
    h.check("P11_20_it_says_what_still_works",
            all.find("yes: look at and inspect a world") != std::string::npos &&
            all.find("yes: change a world") != std::string::npos &&
            all.find("yes: move through time") != std::string::npos);
    h.check("P11_21_and_says_plainly_what_does_not_and_why",
            all.find("no: understand ordinary words - No language model is configured.") != std::string::npos &&
            all.find("no: make something new from a description") != std::string::npos &&
            all.find("no: show it in three dimensions") != std::string::npos);
    Environment full;
    full.language_model = true; full.planning_providers = 2; full.renderer = true;
    std::string every;
    for (const auto& l : capabilityLines(full)) every += l + "\n";
    h.check("P11_22_a_full_installation_reports_everything_available", every.find("no: ") == std::string::npos);
    Environment nowhere;
    nowhere.writable_storage = false;
    h.control("F11_9_with_nowhere_to_write_it_says_so_rather_than_pretending", !canStillWork(nowhere));
  }

  // ---- 6. a long session does not drift: the same world, ticked hard, stays itself
  {
    World w = smallWorld("soak");
    const Id root = w.roots()[0];
    WorldKernel kernel(std::move(w), 2);
    const auto startHash = kernel.view().contentHash();
    const std::size_t startEntities = kernel.view().entities().size();
    nexa::test::Stopwatch watch;
    std::size_t cycles = 0;
    // add and take back the same work many times: any leak in the log, the delta record or the id counter shows up
    while (watch.ms() < 4000.0) {
      nexa::transactions::WorldChangeSet cs;
      cs.description = "soak";
      PropertyBag g; g.set("primitive", std::string("box")); g.set("x", metres(0.05));
      for (int i = 0; i < 20; ++i)
        cs.ops.push_back(nexa::transactions::ops::addEntityWith("soak_" + std::to_string(cycles) + "_" + std::to_string(i), "physical.part", root, {{"geometry", g}}));
      if (!kernel.submit(cs).ok()) break;
      kernel.tick(4.0);
      if (!kernel.undo()) break;
      kernel.tick(4.0);
      cycles++;
    }
    h.timing("soak_ms", watch.ms());
    h.check("P11_23_a_long_session_completes_many_cycles", cycles >= 50, "cycles " + std::to_string(cycles));
    h.check("P11_24_the_world_is_exactly_itself_after_a_long_session",
            kernel.view().contentHash() == startHash && kernel.view().entities().size() == startEntities,
            "entities " + std::to_string(kernel.view().entities().size()));
    h.check("P11_25_and_it_is_still_internally_consistent", kernel.view().validate().empty());
    h.check("P11_26_and_still_saves_and_reloads_identically",
            kernel.save(scratch / "soak.json").ok() &&
            World::fromString([&] { std::ifstream in(scratch / "soak.json"); std::stringstream b; b << in.rdbuf(); return b.str(); }()).contentHash() == startHash);
  }

  return h.finish(argc > 1 ? argv[1] : "session-result.json");
}
