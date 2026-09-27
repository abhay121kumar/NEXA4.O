// Phase 9 — generic breadth proof. Frozen before the run.
//
// One application, one pipeline, eight unrelated categories, read from a frozen prompt file this program never
// names in code. For each case it runs the whole loop and measures it:
//
//   prompt -> intent -> plan -> progressive synthesis -> modification -> time
//
// Measured separately, per the roadmap: intent accuracy, structural completeness, semantic part coverage, edit
// success, time and behaviour coverage, latency, stability, and recovery from unsupported requests. Frame
// performance is the renderer's, measured by the Unreal run and gated separately.
//
// Nothing in this file may mention a category, a subject or a part name. It reads them.
#include <chrono>
#include <cmath>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "nexa/behaviour/states.hpp"
#include "nexa/creation/placeholder_provider.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/interaction/modification.hpp"
#include "nexa/intent/compiler.hpp"
#include "nexa/planning/capability.hpp"
#include "nexa/runtime/kernel.hpp"
#include "../support/harness.hpp"

using nexa::foundation::Id;
using nexa::foundation::Json;
using nexa::world::World;

// The model is substituted: the frozen file carries the structured intent a model is required to return.
struct FrozenProvider final : nexa::intent::IIntentProvider {
  Json structured;
  nexa::intent::ProviderResult interpret(const std::string&) override { return {true, structured, {}, {}}; }
};

// Synthesis writes through this, which is the kernel.
struct KernelSink final : nexa::creation::IWorldSink {
  nexa::runtime::WorldKernel& kernel;
  explicit KernelSink(nexa::runtime::WorldKernel& k) : kernel(k) {}
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override {
    return kernel.submit(cs);
  }
};

static std::string fold(const std::string& in) {
  std::string out;
  for (unsigned char c : in) if (std::isalnum(c)) out += static_cast<char>(std::tolower(c)); else out += ' ';
  return out;
}

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string resultPath = argc > 1 ? argv[1] : "breadth-result.json";
  const std::string promptPath = argc > 2 ? argv[2] : "PHASE9-FROZEN-PROMPTS-v1.json";
  const std::string reportPath = argc > 3 ? argv[3] : "breadth-report.json";
  const std::string worldDir = argc > 4 ? argv[4] : ".";

  std::ifstream in(promptPath);
  if (!in) { std::printf("FAIL cannot read frozen prompts at %s\n", promptPath.c_str()); return 1; }
  Json frozen; in >> frozen;
  const Json& cases = frozen.at("cases");

  Json report = Json::object();
  report["schema"] = "nexa.breadth-report.v1";
  report["prompt_file"] = promptPath;
  report["prompt_file_frozen_utc"] = frozen.value("frozen_utc", std::string{});
  report["cases"] = Json::array();

  std::size_t intentOk = 0, planOk = 0, structureComplete = 0, editOk = 0, timeCovered = 0, motionCovered = 0,
              stable = 0, recovered = 0, total = 0;
  double worstFirstPreviewMs = 0.0, worstTotalMs = 0.0;
  std::size_t partsRequestedAll = 0, partsCreatedAll = 0, namedPartsMatched = 0;

  for (const Json& c : cases) {
    total++;
    Json row = Json::object();
    row["category"] = c.at("category");
    const std::string prompt = c.at("prompt").get<std::string>();
    row["prompt"] = prompt;

    const auto t0 = std::chrono::steady_clock::now();
    auto ms = [&t0] { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); };

    // ---- intent
    FrozenProvider provider; provider.structured = c.at("intent");
    nexa::intent::IntentCompiler compiler(provider);
    auto compiled = compiler.compile(prompt);
    row["intent_ok"] = compiled.ok;
    row["intent_errors"] = compiled.errors;
    if (!compiled.ok) { report["cases"].push_back(row); continue; }
    intentOk++;
    const auto& intent = compiled.document;
    row["explanation"] = intent.explanation();

    // ---- plan, through a registry that is told nothing about the subject
    //
    // Read this carefully before believing any number below. This registry is built here, in the test. It is NOT
    // the registry the product builds: the application and the CLI both register standardTemplates(), which holds
    // one hand-written Stool. So what follows measures that the pipeline carries a subject and its named parts
    // without knowing what they are - and nothing whatever about what the product can make. Asked for any of these
    // eight, the shipped application refuses.
    nexa::planning::CapabilityRegistry registry;
    registry.add(std::make_shared<nexa::creation::PlaceholderAssemblyProvider>());
    auto planned = registry.createPlan(intent);
    row["plan_ok"] = planned.ok;
    row["plan_error"] = planned.error_code;
    if (!planned.ok) { report["cases"].push_back(row); continue; }
    planOk++;
    row["provider"] = planned.plan.provider_id;
    row["planned_parts"] = planned.plan.entities.size();
    row["plan_limitations"] = planned.plan.limitations;

    // ---- progressive synthesis into a live kernel
    World empty(intent.subject);
    nexa::runtime::WorldKernel kernel(std::move(empty), 1);
    KernelSink sink(kernel);
    nexa::creation::UserEdits noEdits;
    nexa::creation::SynthesisState state;
    nexa::creation::Synthesiser synth(planned.plan, sink, noEdits);
    const auto previewStart = std::chrono::steady_clock::now();
    auto first = synth.runNext(state);
    const double firstMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - previewStart).count();
    const auto rest = synth.runAll(state);
    bool everyStage = first.ok;
    for (const auto& o : rest) if (!o.ok) everyStage = false;
    row["first_preview_ms"] = firstMs;
    row["all_stages_ok"] = everyStage;
    row["entities_created"] = kernel.view().entities().size();
    worstFirstPreviewMs = std::max(worstFirstPreviewMs, firstMs);

    // structural completeness: every requested part exists as its own thing
    const std::size_t requested = intent.requested_parts.size();
    std::size_t matched = 0;
    for (const auto& part : intent.requested_parts) {
      const std::string want = fold(part);
      for (const auto& [id, e] : kernel.view().entities()) {
        (void)id;
        if (fold(e.name) == want) { matched++; break; }
      }
    }
    partsRequestedAll += requested; partsCreatedAll += matched;
    namedPartsMatched += matched;
    row["parts_requested"] = requested;
    row["parts_present_by_name"] = matched;
    const bool complete = requested > 0 && matched == requested;
    row["structurally_complete"] = complete;
    if (complete) structureComplete++;

    // ---- time and behaviour coverage, measured against what the request asked for
    const auto states = nexa::behaviour::namedStates(kernel.view());
    row["named_states"] = states.size();
    row["states_requested"] = intent.states.size();
    const bool statesOk = intent.states.empty() ? true : states.size() == intent.states.size();
    if (statesOk && !intent.states.empty()) timeCovered++;
    row["states_covered"] = statesOk;
    const std::size_t motionsRequested = intent.motions.is_array() ? intent.motions.size() : 0;
    row["motions_requested"] = motionsRequested;
    row["motions_present"] = kernel.view().behaviours().size();
    const bool motionOk = motionsRequested == kernel.view().behaviours().size();
    if (motionOk && motionsRequested > 0) motionCovered++;
    row["motions_covered"] = motionOk;
    // a world with motion must actually differ between two instants
    bool movesInTime = true;
    if (kernel.view().behaviours().size() > 0) {
      const auto a = nexa::behaviour::dynamicStateAt(kernel.view(), 0.0);
      const auto b = nexa::behaviour::dynamicStateAt(kernel.view(), 0.013);
      movesInTime = false;
      for (const auto& [id, bag] : a) {
        auto other = b.find(id);
        if (other == b.end()) continue;
        for (const auto& [key, value] : bag.items()) {
          double x = 0.0, y = 0.0;
          const auto* p = other->second.find(key);
          if (!p) continue;
          if (nexa::foundation::propertyNumber(value, x) && nexa::foundation::propertyNumber(*p, y) && std::fabs(x - y) > 1e-9) movesInTime = true;
        }
      }
    }
    row["moves_through_time"] = movesInTime;

    // ---- one conversational edit, taken from the frozen file
    const Json& editSpec = c.at("edit");
    nexa::interaction::ModificationEngine engine(kernel.view());
    Json editWithSchema = editSpec;
    editWithSchema["schema"] = "nexa.modification.v1";
    auto request = nexa::interaction::ModificationRequest::fromJson(editWithSchema);
    auto proposal = engine.propose(request);
    bool editApplied = false;
    if (proposal.ok) {
      if (proposal.touchesTheWorld()) editApplied = kernel.submit(proposal.changes).ok();
      else editApplied = proposal.view.present;     // showing and hiding are edits that do not change world content
    }
    row["edit_action"] = editSpec.value("action", std::string{});
    row["edit_ok"] = editApplied;
    row["edit_error"] = proposal.error_code;
    row["edit_explanation"] = proposal.explanation;
    if (editApplied) editOk++;

    // ---- stability: after everything, the world must still be internally consistent and saveable
    const bool consistent = kernel.view().validate().empty();
    std::ostringstream path; path << worldDir << "/breadth-" << c.at("category").get<std::string>() << ".json";
    const bool saved = kernel.save(std::filesystem::path(path.str())).ok();
    World reloaded("check");
    bool reloadedOk = false;
    try {
      std::ifstream saved_in(path.str());
      std::stringstream buffer; buffer << saved_in.rdbuf();
      reloaded = World::fromString(buffer.str());
      reloadedOk = reloaded.contentHash() == kernel.view().contentHash();
    } catch (const std::exception&) { reloadedOk = false; }
    row["world_consistent"] = consistent;
    row["saved"] = saved;
    row["reload_matches"] = reloadedOk;
    row["world_file"] = path.str();
    if (consistent && saved && reloadedOk) stable++;

    // ---- recovery: an impossible instruction must be refused precisely and leave the world untouched
    const auto hashBefore = kernel.view().contentHash();
    auto impossible = nexa::interaction::ModificationRequest::fromJson(Json{
        {"schema", "nexa.modification.v1"}, {"action", "set-number"}, {"target", "a thing that was never made"},
        {"path", "component:geometry.x"}, {"number", 1.0}});
    auto refusal = engine.propose(impossible);
    const bool recoveredOk = !refusal.ok && !refusal.error_code.empty() && kernel.view().contentHash() == hashBefore;
    row["unsupported_request_refused"] = !refusal.ok;
    row["unsupported_request_error"] = refusal.error_code;
    row["world_untouched_after_refusal"] = kernel.view().contentHash() == hashBefore;
    if (recoveredOk) recovered++;

    row["total_ms"] = ms();
    worstTotalMs = std::max(worstTotalMs, ms());
    report["cases"].push_back(row);
  }

  Json summary = Json::object();
  summary["categories"] = total;
  summary["intent_accepted"] = intentOk;
  summary["planned"] = planOk;
  summary["structurally_complete"] = structureComplete;
  summary["semantic_parts_requested"] = partsRequestedAll;
  summary["semantic_parts_present"] = partsCreatedAll;
  summary["semantic_part_coverage"] = partsRequestedAll ? static_cast<double>(partsCreatedAll) / static_cast<double>(partsRequestedAll) : 0.0;
  summary["edits_applied"] = editOk;
  summary["time_states_covered"] = timeCovered;
  summary["motion_covered"] = motionCovered;
  summary["stable"] = stable;
  summary["unsupported_requests_recovered"] = recovered;
  summary["worst_first_preview_ms"] = worstFirstPreviewMs;
  summary["worst_case_total_ms"] = worstTotalMs;
  report["summary"] = summary;
  {
    std::ofstream out(reportPath);
    out << report.dump(2) << "\n";
  }

  // ---- the checks the gate reads
  h.check("P9_1_every_category_produced_typed_intent", intentOk == total, std::to_string(intentOk) + "/" + std::to_string(total));
  h.check("P9_2_one_registry_planned_every_category", planOk == total, std::to_string(planOk) + "/" + std::to_string(total));
  h.check("P9_3_every_requested_part_exists_in_every_category", partsCreatedAll == partsRequestedAll,
          std::to_string(partsCreatedAll) + "/" + std::to_string(partsRequestedAll) + " parts present by name");
  h.check("P9_4_every_category_was_structurally_complete", structureComplete == total,
          std::to_string(structureComplete) + "/" + std::to_string(total));
  h.check("P9_5_one_conversational_edit_succeeded_in_every_category", editOk == total,
          std::to_string(editOk) + "/" + std::to_string(total));
  h.check("P9_6_every_world_is_consistent_saveable_and_reloads_identically", stable == total,
          std::to_string(stable) + "/" + std::to_string(total));
  h.control("F9_1_an_impossible_instruction_is_refused_and_changes_nothing", recovered == total,
            std::to_string(recovered) + "/" + std::to_string(total));
  h.check("P9_7_the_first_preview_is_within_the_tightest_tier_limit", worstFirstPreviewMs <= 2000.0,
          "worst " + std::to_string(worstFirstPreviewMs) + " ms");
  h.timing("worst_first_preview_ms", worstFirstPreviewMs);
  h.timing("worst_case_whole_loop_ms", worstTotalMs);

  // time and behaviour are measured only where the request asked for them
  std::size_t askedStates = 0, askedMotion = 0;
  for (const Json& c : cases) {
    const Json& i = c.at("intent");
    if (i.contains("states") && !i.at("states").empty()) askedStates++;
    if (i.contains("motions") && !i.at("motions").empty()) askedMotion++;
  }
  h.check("P9_8_named_states_were_created_wherever_the_request_asked_for_them", timeCovered == askedStates,
          std::to_string(timeCovered) + "/" + std::to_string(askedStates));
  h.check("P9_9_motion_was_created_wherever_the_request_asked_for_it", motionCovered == askedMotion,
          std::to_string(motionCovered) + "/" + std::to_string(askedMotion));

  return h.finish(resultPath);
}
