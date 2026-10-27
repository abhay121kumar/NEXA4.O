// nexa::application — the composition root, and the one place a sentence becomes an understanding.
//
// Before this existed, the Unreal subsystem built the interpreter, the registry and the synthesiser itself, and the
// CLI built them again. Composition belonged to whichever application happened to be running, and a model could not
// have been added without adding it twice. Now both applications hold one of these and ask it.
//
// understand(prompt) fixes what the sentence asked for (the request anchor), then asks the injected model a sequence of
// bounded questions, each under a contract that enumerates the ids the outline established:
//
//   A1  subject        the thing and its major systems - names only, shown within seconds
//   A2  parts          its essential parts, each under one of those systems
//   B1  hierarchy      for every part, the part it is mounted in or on
//   B2  relationships  how the parts connect and act on one another, and what NEXA would need to build them
//   C   behaviour      only if the sentence or the outline says the thing operates: motion and one cycle
//   B3  dimensions     sizes with provenance, materials, nearest shapes, and what could not be decided
//
// One 1600-token structure document used to carry B1, B2 and B3 together; a 14-part answer did not fit and the whole
// pass was lost, and its "id or empty" pattern was corrupted by the runtime's grammar. Each question is now small and
// cannot name a part that does not exist. After each answer the graph is validated against the anchor. A finding the
// model can act on is sent back as the smallest question that would fix it - the failing entries of one field, family
// by family - and a section is asked again whole only when it could not be read; at most twice per pass. After that
// the valid portion is kept and every removal is recorded, in the graph's uncertainties for the person and in the
// assessment as degradation. Nothing is renamed or invented on NEXA's side.
//
// The model returns knowledge, never geometry and never code. What comes out of here is a ValidatedPhysicalGraph with
// an Assessment: seven independent dimensions, each a fact shown to the person, none of them a reason to pretend.
#pragma once

#include <algorithm>
#include <cctype>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "nexa/application/derivations.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/relation_completion.hpp"
#include "nexa/application/request_anchor.hpp"
#include "nexa/foundation/cancellation.hpp"
#include "nexa/foundation/logger.hpp"
#include "nexa/foundation/serialization.hpp"
#include "nexa/intent/model_provider.hpp"
#include "nexa/knowledge/contracts.hpp"
#include "nexa/knowledge/graph.hpp"
#include "nexa/knowledge/knowledge_source.hpp"
#include "nexa/knowledge/materialization.hpp"
#include "nexa/knowledge/relations.hpp"
#include "nexa/knowledge/repair.hpp"
#include "nexa/knowledge/validator.hpp"

namespace nexa::application {

using nexa::foundation::Json;
using nexa::knowledge::Assessment;
using nexa::knowledge::Diagnostic;
using nexa::knowledge::Dimension;
using nexa::knowledge::KnowledgeClaim;
using nexa::knowledge::candidatesText;
using nexa::knowledge::Outcome;
using nexa::knowledge::PhysicalGraph;
using nexa::knowledge::ValidatedPhysicalGraph;

/** One step of the story a person is shown while the model works. New stages are appended; consumers index by value. */
struct Progress {
  enum class Stage { Understanding, OutlineReady, Structuring, StructureReady, Animating, BehaviourReady, Repairing, Finished, Failed, Sizing, SizesReady, SystemsReady };
  Stage stage = Stage::Understanding;
  std::string note;          // "11 parts in 3 systems", "asking again for parents: 8 problems (attempt 1 of 2)"
  double seconds = 0.0;      // since understand() began
  // At a milestone (systems, outline, structure, sizes, behaviour) the graph as it stands, validated the same way the
  // final answer is, so a window can show and build what has landed while the model works on the rest. Null otherwise.
  std::shared_ptr<const ValidatedPhysicalGraph> snapshot;
};
/** The stage's name for the debug log, so a reader can see which step a progress note belongs to. */
inline const char* progressStageName(Progress::Stage s) {
  switch (s) {
    case Progress::Stage::Understanding: return "understanding"; case Progress::Stage::SystemsReady: return "systems ready";
    case Progress::Stage::OutlineReady: return "outline ready"; case Progress::Stage::Structuring: return "structuring";
    case Progress::Stage::StructureReady: return "structure ready"; case Progress::Stage::Sizing: return "sizing";
    case Progress::Stage::SizesReady: return "sizes ready"; case Progress::Stage::Animating: return "animating";
    case Progress::Stage::BehaviourReady: return "behaviour ready"; case Progress::Stage::Repairing: return "repairing";
    case Progress::Stage::Finished: return "finished"; default: return "failed";
  }
}
using ProgressFn = std::function<void(const Progress&)>;

struct UnderstandingResult {
  bool ok = false;                       // false only when even the outline could not be had
  // Somebody stopped this request part-way (the window closed, a new prompt replaced it). Not a failure of the model
  // and not a result: a cancelled understanding must never reach a world. `detail` carries the reason in plain words.
  bool cancelled = false;
  ValidatedPhysicalGraph validated;
  RequestAnchor anchor;                  // what the sentence asked for, fixed before the model spoke
  std::string error_code, detail;        // when !ok, or the last pass that failed to land
  int repair_attempts = 0;               // rounds of any kind
  int field_repairs = 0, section_reasks = 0;
  int derived_relations = 0;             // relations NEXA inferred from the parts' roles and names after pass B3, provenance 'derived'
  double seconds_total = 0.0, seconds_to_outline = 0.0;   // to the full outline (subject, systems and parts)
  double seconds_to_first_response = 0.0;                 // to the subject and systems, the first thing shown
  int tokens_total = 0;
  Json model_identity = Json::object();  // recorded by the caller that knows the runtime; opaque here
  std::vector<std::string> narrative;    // what happened, in order, for the log and the screen
  std::string knowledge_source;          // the retrieval source consulted ("none" when there was none)
  std::string protocol_version;          // N7R.3: which model-instruction protocol produced this ("v1" for evidence before 2026-09-17, "v2" after)
  int knowledge_claims = 0;              // candidates it offered for this thing
  // N7R.2: the bounded relation-completion round - every open relation slot asked once, what came back, what stays open
  Json relation_completion = Json::object();
  int retrieved_kept = 0;                // parts, relationships and motions the model kept that a source had offered
  // N2: the typed, versioned capability requirements NEXA's planner derived from the understanding (never authored by
  // the model), and - once a composition root's registry has been asked - which provider was selected and why
  Json capability_requirements = Json::array();
  Json capability_selection = Json::object();
  nexa::planning::CompletenessGate construction_gate;   // N7: settled by the chosen capability after planning; never passed by default
  // N4: the evidence bundle the knowledge source produced for this understanding (store, kept claims, dropped, conflicts, sources)
  Json evidence = Json::object();
};

struct ApplicationConfig {
  std::vector<std::string> capabilities = {"box", "cylinder", "sphere", "cone", "torus", "disc", "tube", "plate", "rod"};
  int max_repair_attempts = nexa::knowledge::kMaxRepairAttempts;
  bool ask_for_behaviour = true;
  bool ask_for_dimensions = true;
  // Tokens each question may run to, measured on the 7B at ~3 tok/s. Every contract is bounded, so these are ceilings
  // a complete answer fits under, not budgets a model runs out of: a nine-part outline is ~90 tokens, a hierarchy is
  // ~12 per part, forty relationships are ~700, a behaviour with a cycle ~600, sizes and materials ~500.
  // Per-entry costs measured on the 7B: a relationship ~22 tokens, a size ~28, a material or shape ~16, a behaviour ~30,
  // a cycle stage ~20, an uncertainty ~35. Each question's ceiling is computed from its instantiated bounds.
  int subject_tokens = 120, parts_tokens = 420, hierarchy_tokens_per_part = 14, hierarchy_tokens_min = 120, field_repair_tokens = 400;
  // tokens_per_dimension 46, not 28, since 2026-10-19: the live cold run's sizes answer used the schema's full twelve
  // sizes and ran to 680 tokens, over the 520 allowed; it was cut off, asked again with double the room (209 s) and
  // repaired twice (41 s) - 385 s where one answer of 210 s would have done. A ceiling must cover what the schema admits.
  int tokens_per_relationship = 22, tokens_per_dimension = 46, tokens_per_material_or_shape = 16, tokens_per_behaviour = 30, tokens_per_stage = 20, tokens_per_uncertainty = 35;
  int list_overhead_tokens = 60;
  // N7R.2: after the passes, every relation slot the answer leaves open is asked as one bounded question (ids as enums,
  // unknown allowed), with at most one repair. A single relation is ~30 tokens; a chain of four is ~60.
  bool ask_relation_completion = true;
  int relation_completion_tokens = 160;
  int relation_completion_repairs = 1;
};

class NexaApplication {
 public:
  /**
   * The model is injected: this class does not know or care whether it is local, and it must never be a cloud. So is
   * the knowledge source: a licensed local corpus the owner chose, or none - never a template for a particular thing.
   */
  NexaApplication(std::shared_ptr<nexa::intent::IStructuredTextModel> model, ApplicationConfig config = {},
                  std::shared_ptr<nexa::knowledge::IKnowledgeSource> source = nullptr,
                  std::shared_ptr<const nexa::knowledge::Validator> validator = nullptr)
      : model_(std::move(model)), config_(std::move(config)),
        validator_(validator ? std::move(validator) : std::make_shared<const nexa::knowledge::Validator>(config_.capabilities)),
        source_(source ? std::move(source) : std::make_shared<nexa::knowledge::NullKnowledgeSource>()) {}

  bool hasModel() const { return model_ != nullptr; }

  /**
   * `cancel` is this request's stop switch, checked before every model call and at every pass boundary. Passing none
   * means nothing can interrupt the run. Cancelling never produces a usable answer: `ok` stays false and `cancelled`
   * is set, so no caller can mistake a half-finished understanding for a result.
   */
  UnderstandingResult understand(const std::string& prompt, const ProgressFn& progress = {},
                                 nexa::foundation::CancellationTokenPtr cancel = nullptr) {
    using namespace nexa::knowledge;
    // understand() is single-flight by contract: a caller runs one request at a time (Studio refuses a second while
    // one is in the air; the CLI is sequential). The token is held here so the pass helpers can see it without
    // threading an extra argument through nine signatures.
    cancel_ = std::move(cancel);
    UnderstandingResult out;
    NEXA_LOG_SCOPE(understandScope, "Understanding the request \"" + prompt + "\"");
    const auto t0 = std::chrono::steady_clock::now();
    auto elapsed = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); };
    const PhysicalGraph* live = nullptr; const Expectations* liveExpect = nullptr;   // set once the graph exists
    auto tell = [&](Progress::Stage s, const std::string& note) {
      out.narrative.push_back(note);
      // the same note a person sees on screen, in the debug log with its stage
      if (s == Progress::Stage::Failed && nexa::foundation::stopRequested(cancel_)) NEXA_LOG_INFO(std::string("Progress [stopped by the person] : ") + note);
      else if (s == Progress::Stage::Failed) NEXA_LOG_ERROR(std::string("Progress [") + progressStageName(s) + "] : " + note);
      else if (s == Progress::Stage::Repairing) NEXA_LOG_WARNING(std::string("Progress [") + progressStageName(s) + "] : " + note);
      else NEXA_LOG_INFO(std::string("Progress [") + progressStageName(s) + "] : " + note);
      if (!progress) return;
      Progress p; p.stage = s; p.note = note; p.seconds = elapsed();
      const bool milestone = s == Progress::Stage::SystemsReady || s == Progress::Stage::OutlineReady || s == Progress::Stage::StructureReady
                          || s == Progress::Stage::SizesReady || s == Progress::Stage::BehaviourReady;
      if (milestone && live && liveExpect) p.snapshot = std::make_shared<ValidatedPhysicalGraph>(validator_->validate(*live, true, *liveExpect));
      progress(p);
    };
    // Checked at every pass boundary. Whoever cancelled is no longer waiting, so the run stops where it stands: the
    // remaining passes are not sent, nothing is derived from a partial answer, and `ok` stays false so no world can
    // be built from it. The stage that was abandoned is named, because a log that ends mid-run explains nothing.
    auto stopped = [&](const char* nextStep) {
      if (!nexa::foundation::stopRequested(cancel_)) return false;
      out.ok = false;
      out.cancelled = true;
      out.error_code = "CANCELLED";
      out.detail = nexa::foundation::stopReason(cancel_);
      out.seconds_total = elapsed();
      tell(Progress::Stage::Failed, std::string("Stopped before ") + nextStep + ": " + out.detail);
      return true;
    };

    if (stopped("anything was asked of the model")) return out;
    if (!model_) { out.error_code = "NO_MODEL"; out.detail = "No local model is connected, so NEXA can only make what it already knows how to make."; return out; }

    // ---- what was asked for, before anything is asked of the model
    out.anchor = anchorFor(prompt);
    Expectations expect = out.anchor.expectations();
    PhysicalGraph g;
    live = &g; liveExpect = &expect;
    g.source_prompt = prompt;
    g.requested_subject = out.anchor.requested_subject;
    g.subject = out.anchor.requested_subject;
    Degradation deg;

    // ---- what a licensed local source knows about this kind of thing: candidates the model may use, correct or ignore
    const std::vector<KnowledgeClaim> claims = source_->lookup(out.anchor.head, prompt);
    out.knowledge_source = source_->name();
    out.knowledge_claims = static_cast<int>(claims.size());
    out.evidence = source_->evidence();
    // N4: what the source lets the validator expect - parts from any source fit for part-whole knowledge, relations only
    //     from one fit for structure - and whether a configured store was there at all
    if (source_->configured()) {
      expect.external_source_available = source_->available();
      expect.external_unchecked_reason = source_->uncheckedReason();
      if (source_->available()) { expect.external_components = source_->externalComponents(); expect.external_relations = source_->externalRelations(); }
    }
    for (const auto& note : source_->conflictNotes()) g.uncertainties.push_back("sources disagree: " + note);
    if (!claims.empty()) tell(Progress::Stage::Understanding, std::to_string(claims.size()) + " candidates from " + source_->name());
    else if (source_->configured() && !source_->available()) tell(Progress::Stage::Understanding, "the knowledge store is not available: " + source_->uncheckedReason());

    // ---- A1. the subject and its systems: the first thing shown, in seconds
    tell(Progress::Stage::Understanding, "Understanding the request");
    model_->setMaxTokens(config_.subject_tokens);
    if (!runPass(contracts::subjectInstruction(), prompt, contracts::subjectSchema(), Pass::Systems, g, out, tell, expect, deg)) {
      out.ok = false; return out;
    }
    out.protocol_version = nexa::knowledge::contracts::kModelProtocolVersion;
    out.seconds_to_first_response = elapsed();
    tell(Progress::Stage::SystemsReady, g.subject + ": " + std::to_string(g.systems.size()) + " systems");
    if (stopped("listing the parts")) return out;

    // ---- A2. the essential parts, under those systems
    model_->setMaxTokens(config_.parts_tokens);
    const std::string requestText = "Original user request (preserve its counts, requirements and uncertainties):\n" + prompt + "\n";
    std::string systemsText = requestText + "The thing: " + g.subject + ". Its systems, by id:\n";
    for (const auto& sys : g.systems) systemsText += "  " + sys.id + " (" + sys.name + ")\n";
    if (!runPass(contracts::partsInstruction(), systemsText + candidatesText(claims, KnowledgeClaim::Kind::Component), contracts::partsSchema(g), Pass::Outline, g, out, tell, expect, deg)) {
      out.ok = false; return out;
    }
    out.seconds_to_outline = elapsed();
    out.ok = true;
    stampRequested(g, out.anchor.requested_phrases);   // the person's own words first: they are never overwritten by a source
    stampParts(g, claims, out);
    tell(Progress::Stage::OutlineReady, std::to_string(g.parts.size()) + " parts in " + std::to_string(g.systems.size()) + " systems");
    if (stopped("working out how the parts nest")) return out;
    const std::string partsText = requestText + "The thing: " + g.subject + ". Its systems and parts, by id:\n" + idList(g);
    const std::string relationCandidates = candidatesText(claims, KnowledgeClaim::Kind::Relation) + candidatesText(claims, KnowledgeClaim::Kind::Function);
    const std::string motionCandidates = candidatesText(claims, KnowledgeClaim::Kind::Motion);

    // ---- B1. hierarchy
    tell(Progress::Stage::Structuring, "Working out how the parts nest");
    model_->setMaxTokens(std::max(config_.hierarchy_tokens_min, config_.hierarchy_tokens_per_part * static_cast<int>(g.parts.size())));
    const bool nested = runPass(contracts::hierarchyInstruction(), partsText, contracts::hierarchySchema(g), Pass::Hierarchy, g, out, tell, expect, deg);

    if (stopped("working out how the parts connect")) return out;

    // ---- B2. relationships
    tell(Progress::Stage::Structuring, "Working out how the parts connect");
    const Json relSchema = contracts::relationshipsSchema(g);
    model_->setMaxTokens(config_.list_overhead_tokens + config_.tokens_per_relationship * contracts::listBound(relSchema, "relationships") + 12 * 15);
    const bool connected = runPass(contracts::relationshipsInstruction(), partsText + relationCandidates, relSchema, Pass::Relationships, g, out, tell, expect, deg);
    if (connected) stampRelations(g, claims, out);
    if (nested || connected) {
      int parented = 0; for (const auto& p : g.parts) if (!p.parent.empty() && g.part(p.parent)) ++parented;
      tell(Progress::Stage::StructureReady, std::to_string(parented) + " parts mounted on others, " + std::to_string(g.relationships.size()) + " connections");
    }

    if (stopped("the remaining passes")) return out;

    // ---- C. behaviour, only for a thing that operates
    expect.operates = config_.ask_for_behaviour && (out.anchor.operates || looksLikeItOperates(g));
    if (expect.operates) {
      tell(Progress::Stage::Animating, "Working out how it moves");
      const Json behSchema = contracts::behaviourSchema(g);
      model_->setMaxTokens(config_.list_overhead_tokens * 2 + config_.tokens_per_behaviour * contracts::listBound(behSchema, "behaviours") + config_.tokens_per_stage * 12 + 12 * 8);
      if (runPass(contracts::behaviourInstruction(), partsText + motionCandidates, behSchema, Pass::Behaviour, g, out, tell, expect, deg)) {
        stampBehaviours(g, claims, out);
        tell(Progress::Stage::BehaviourReady, std::to_string(g.behaviours.size()) + " moving parts" + (g.cycle ? ", a " + std::to_string(g.cycle->stages.size()) + "-stage cycle" : ""));
      }
    }

    // ---- B3. Asked last, and asked as two documents (protocol v4).
    //
    // B3a is what must exist before anything can be built: each part's role - which is what makes the planner
    // require a capability at all - its size, and the precision the thing needs. The world is raised the moment it
    // lands. B3b is what the thing is made of, which refines a world that already stands.
    //
    // Measured on 2026-09-20: asked as one document this pass was given 1260 tokens and was still generating after
    // 305 s, two thirds of the entire run, with nothing on screen until it finished.
    if (stopped("estimating sizes and materials")) return out;
    if (config_.ask_for_dimensions) {
      tell(Progress::Stage::Sizing, "Working out what each part is and how big");
      const Json sizeSchema = contracts::sizesSchema(g);
      model_->setMaxTokens(config_.list_overhead_tokens + config_.tokens_per_dimension * contracts::listBound(sizeSchema, "dimensions")
                           + config_.tokens_per_material_or_shape * static_cast<int>(g.parts.size()) + 12);
      const bool sized = runPass(contracts::sizesInstruction(), partsText, sizeSchema, Pass::Dimensions, g, out, tell, expect, deg);
      // what the roles make certain: ordinal storeys stand in order; a part named as a storey is a storey. Derived here,
      // the moment the roles land, so the sizes milestone below carries everything the final answer will carry but the
      // materials - and a window can build for real at that milestone (N10 step 4). Materials play no part in it.
      out.derived_relations = deriveFromRoles(g);
      if (out.derived_relations > 0) tell(Progress::Stage::Sizing, std::to_string(out.derived_relations) + " relation" + (out.derived_relations == 1 ? "" : "s") + " derived from the parts' roles and names");
      if (sized) tell(Progress::Stage::SizesReady, std::to_string(g.dimensions.size()) + " estimated sizes, every part's role settled");

      // Materials and shapes refine what already stands. A stop here leaves a complete, buildable answer behind.
      if (sized && !stopped("the materials")) {
        tell(Progress::Stage::Sizing, "Estimating materials and shapes");
        const Json matSchema = contracts::materialsSchema(g);
        model_->setMaxTokens(config_.list_overhead_tokens + config_.tokens_per_material_or_shape * (contracts::listBound(matSchema, "materials") + contracts::listBound(matSchema, "shapes") + static_cast<int>(g.parts.size()))
                             + config_.tokens_per_uncertainty * contracts::listBound(matSchema, "uncertainties"));
        if (runPass(contracts::materialsInstruction(), partsText, matSchema, Pass::Dimensions, g, out, tell, expect, deg)) {
          int named = 0; for (const auto& part : g.parts) if (!part.material.empty()) ++named;
          tell(Progress::Stage::SizesReady, std::to_string(named) + " of " + std::to_string(g.parts.size()) + " parts given a material");
        }
        else
          out.narrative.push_back("the materials did not land; the world stands on its sizes and roles, with provider defaults for what it is made of");
      }

      // N7R.2: what the answer leaves OPEN is asked, one bounded question per slot, never guessed. Tokens are counted
      // only for answers that came back; a model that cannot answer leaves the question open and says so.
      // The 2026-09-20 run sent this question 4.2 s after the engine had begun shutting down. It is the last thing
      // that talks to the model, so it is the last thing that must be stopped.
      if (config_.ask_relation_completion && !stopped("asking the open relation questions")) {
        auto ask = [&](const BoundedRelationRequest& req) -> std::optional<Json> {
          model_->setMaxTokens(config_.relation_completion_tokens);
          const auto resp = askModel(req.instruction, req.user_message, req.schema, out);
          if (!resp.ok) return std::nullopt;
          try { return Json::parse(resp.text); } catch (const std::exception&) { return std::nullopt; }
        };
        const RelationCompletionReport rc = completeRelations(g, ask, config_.relation_completion_repairs);
        out.relation_completion = rc.toJson();
        if (rc.asked > 0) tell(Progress::Stage::StructureReady, std::to_string(rc.asked) + " open relation" + (rc.asked == 1 ? "" : "s") + " asked as bounded questions: "
                                                                + std::to_string(rc.accepted) + " answered, " + std::to_string(rc.unresolved + rc.unanswered) + " left open");
      }
    }

    // What each system turned out to be. A model may name a physical aggregate ("Walls") where the contract expects a
    // grouping, and pass A2 then forbids it from becoming a part; this records which systems are things NEXA has not
    // got, so the gap is named instead of lost. It reads the answer only: no part is added, removed or renamed here.
    { std::vector<std::string> candidateNames;
      for (const auto& c : claims) if (c.kind == KnowledgeClaim::Kind::Component) candidateNames.push_back(c.a);
      nexa::knowledge::classifySystems(g, candidateNames);
      for (const auto* s : nexa::knowledge::unmaterializedSystems(g))
        g.uncertainties.push_back("'" + s->name + "' is named as a system of this thing, and " + s->note + ".");
    }

    if (stopped("settling the answer")) return out;
    out.validated = validator_->validate(g, true, expect);
    if (!deg.original.empty() || !deg.removed.empty()) out.validated.markDegraded(deg.original, deg.removed);
    // N2: what NEXA must be able to build, derived from the structure - typed, versioned, with the element that caused each
    out.capability_requirements = WorldPlanningService::requirementsJson(SemanticPlanner().plan(out.validated));
    out.seconds_total = elapsed();
    tell(Progress::Stage::Finished, "Assessment: " + out.validated.assessment.summary());
    return out;
  }

  /** After a composition root's planning service has asked its registry: the selection and the coverage it settles. */
  static void recordSelection(UnderstandingResult& r, const PlanOutcome& outcome) {
    r.capability_selection = outcome.selectionJson();
    r.capability_requirements = WorldPlanningService::requirementsJson(outcome.system);
    r.validated.unsupported_requirements = outcome.unsupported_requirements;
    r.validated.assessment.of(nexa::knowledge::Dimension::CapabilityCoverage) = outcome.assessment.of(nexa::knowledge::Dimension::CapabilityCoverage);
    // N7: the construction gate settles completeness for the chosen capability's scope, and whether anything may be called built
    r.validated.assessment.of(nexa::knowledge::Dimension::PhysicalSystemCompleteness) = outcome.assessment.of(nexa::knowledge::Dimension::PhysicalSystemCompleteness);
    r.validated.assessment.generation_status = outcome.assessment.generation_status;
    r.construction_gate = outcome.gate;
  }
  /** Ordinary words for the result's status: "built" only when the construction gate passed. */
  static std::string statusLine(const UnderstandingResult& r) {
    const std::string thing = r.validated.graph.subject.empty() ? std::string("thing") : r.validated.graph.subject;
    const auto level = r.validated.assessment.generation_status;
    if (r.construction_gate.passed && level >= nexa::knowledge::Generation::GeometryGenerated)
      return "Your " + thing + " reached " + nexa::knowledge::name(level) + ": the construction gate for a "
           + r.construction_gate.scope + " passed and geometry was raised. It is not simulated, not checked against a reference and not engineering-verified.";
    std::string missing; for (const auto& m : r.construction_gate.missing) { if (!missing.empty()) missing += "; "; missing += m; }
    // plain words (owner ruling 2026-10-02): no "coarse", no "concept"; what NEXA did, what it could not, what is missing
    return "NEXA understood the " + thing + " but could not build it yet" + (missing.empty() ? "." : ". Missing: " + missing + ".");
  }

  // ---- persistence: the understanding is saved as its own document, never as a world
  static bool save(const UnderstandingResult& r, const std::string& path) {
    Json j = nexa::knowledge::toJson(r.validated.graph);
    j["assessment"] = r.validated.assessment.toJson();
    auto diagnostics = [](const std::vector<Diagnostic>& ds) {
      Json a = Json::array();
      for (const auto& d : ds) a.push_back({{"code", d.code}, {"where", d.where}, {"detail", d.detail}, {"dimension", nexa::knowledge::name(d.dimension)}, {"repairable", d.repairable}});
      return a;
    };
    j["diagnostics"] = diagnostics(r.validated.diagnostics);
    j["original_diagnostics"] = diagnostics(r.validated.original_diagnostics);
    j["removed_information"] = r.validated.removed_information;
    j["unsupported_requirements"] = r.validated.unsupported_requirements;
    j["capability_requirements"] = r.capability_requirements; j["capability_selection"] = r.capability_selection;
    j["evidence"] = r.evidence;
    j["repair_attempts"] = r.repair_attempts; j["field_repairs"] = r.field_repairs; j["section_reasks"] = r.section_reasks;
    j["seconds_total"] = r.seconds_total; j["seconds_to_outline"] = r.seconds_to_outline; j["seconds_to_first_response"] = r.seconds_to_first_response; j["tokens_total"] = r.tokens_total;
    j["model_identity"] = r.model_identity;
    j["narrative"] = r.narrative;
    j["knowledge_source"] = r.knowledge_source; j["knowledge_claims"] = r.knowledge_claims; j["retrieved_kept"] = r.retrieved_kept;
    j["derived_relations"] = r.derived_relations;
    j["relation_completion"] = r.relation_completion;
    j["protocol_version"] = r.protocol_version;
    if (!r.error_code.empty()) { j["last_error_code"] = r.error_code; j["last_error_detail"] = r.detail; }
    const std::string temp = path + ".partial";
    { std::ofstream o(temp, std::ios::binary | std::ios::trunc); if (!o) return false; o << j.dump(1); if (!o) return false; }
    std::error_code ec; std::filesystem::rename(temp, path, ec);
    if (ec) { std::filesystem::remove(path, ec); std::filesystem::rename(temp, path, ec); }
    return !ec;
  }

  /**
   * Reads a saved understanding back and re-assesses it against the same anchor, so a file that was edited by hand
   * earns its dimensions afresh. Degradation is history and is restored from the file: a graph that lost data when it
   * was made still says so after a restart.
   */
  bool load(const std::string& path, UnderstandingResult& r) const {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    Json j;
    try { j = Json::parse(in); } catch (...) { return false; }
    PhysicalGraph g;
    auto rd = nexa::knowledge::fromJson(j, g);
    if (!rd.ok) return false;
    r = UnderstandingResult{};
    r.ok = true;
    if (!g.source_prompt.empty()) r.anchor = anchorFor(g);   // with the number of floors the person said since (2026-10-23)
    if (!g.requested_subject.empty()) r.anchor.requested_subject = g.requested_subject;
    nexa::knowledge::Expectations expect = r.anchor.expectations();
    expect.operates = expect.operates && g.has(nexa::knowledge::Pass::Behaviour);
    r.validated = validator_->validate(g, true, expect);
    std::vector<Diagnostic> original; std::vector<std::string> removed;
    if (j.contains("original_diagnostics") && j.at("original_diagnostics").is_array())
      for (const Json& d : j.at("original_diagnostics")) {
        Diagnostic x; x.code = d.value("code", ""); x.where = d.value("where", ""); x.detail = d.value("detail", ""); x.repairable = d.value("repairable", true);
        if (auto dim = nexa::knowledge::dimensionFrom(d.value("dimension", ""))) x.dimension = *dim;
        original.push_back(x);
      }
    if (j.contains("removed_information") && j.at("removed_information").is_array())
      for (const Json& s : j.at("removed_information")) if (s.is_string()) removed.push_back(s.get<std::string>());
    const Assessment saved = Assessment::fromJson(j.value("assessment", Json::object()));
    // degraded when something was lost: a removal, or a value that could not be read. A file saved before 2026-10-02 may
    // say degraded with nothing removed (unresolved findings were recorded as degradation then); its findings are
    // still in the graph and the validation above reports them again, so they are kept for the record and the answer
    // is not marked as having lost what it never lost.
    const bool lost = !removed.empty() || std::any_of(original.begin(), original.end(), [](const Diagnostic& d) { return d.code == "UNREADABLE_FIELD"; });
    if (lost) r.validated.markDegraded(original, removed);
    else if (saved.degraded || !original.empty()) r.validated.original_diagnostics = original;
    r.model_identity = j.value("model_identity", Json::object());
    r.repair_attempts = j.value("repair_attempts", 0);
    r.field_repairs = j.value("field_repairs", 0);
    r.section_reasks = j.value("section_reasks", j.value("document_repairs", 0));
    r.seconds_total = j.value("seconds_total", 0.0);
    r.seconds_to_outline = j.value("seconds_to_outline", 0.0);
    r.seconds_to_first_response = j.value("seconds_to_first_response", 0.0);
    r.tokens_total = j.value("tokens_total", 0);
    r.knowledge_source = j.value("knowledge_source", std::string("none")); r.knowledge_claims = j.value("knowledge_claims", 0); r.retrieved_kept = j.value("retrieved_kept", 0);
    if (j.contains("evidence") && j.at("evidence").is_object()) r.evidence = j.at("evidence");
    r.derived_relations = j.value("derived_relations", 0);
    if (j.contains("relation_completion") && j.at("relation_completion").is_object()) r.relation_completion = j.at("relation_completion");
    r.protocol_version = j.value("protocol_version", std::string("v1 (saved before the protocol was versioned)"));
    if (j.contains("narrative") && j.at("narrative").is_array()) for (const Json& s : j.at("narrative")) if (s.is_string()) r.narrative.push_back(s.get<std::string>());
    // N2: requirements are re-derived from the graph (never trusted from the file); a recorded selection is history
    r.capability_requirements = WorldPlanningService::requirementsJson(SemanticPlanner().plan(r.validated));
    if (j.contains("capability_selection") && j.at("capability_selection").is_object()) {
      r.capability_selection = j.at("capability_selection");
      if (r.capability_selection.contains("gate") && r.capability_selection["gate"].is_object()) {
        const Json& gj = r.capability_selection["gate"]; r.construction_gate.passed = gj.value("passed", false); r.construction_gate.scope = gj.value("scope", std::string());
        if (gj.contains("present")) for (const auto& s : gj["present"]) if (s.is_string()) r.construction_gate.present.push_back(s.get<std::string>());
        if (gj.contains("missing")) for (const auto& s : gj["missing"]) if (s.is_string()) r.construction_gate.missing.push_back(s.get<std::string>());
        if (saved.of(nexa::knowledge::Dimension::PhysicalSystemCompleteness) != nexa::knowledge::Outcome::NotChecked) r.validated.assessment.of(nexa::knowledge::Dimension::PhysicalSystemCompleteness) = saved.of(nexa::knowledge::Dimension::PhysicalSystemCompleteness);
        r.validated.assessment.generation_status = saved.generation_status;
      }
      if (j.contains("unsupported_requirements") && j.at("unsupported_requirements").is_array()) for (const Json& s : j.at("unsupported_requirements")) if (s.is_string()) r.validated.unsupported_requirements.push_back(s.get<std::string>());
      if (saved.of(nexa::knowledge::Dimension::CapabilityCoverage) != nexa::knowledge::Outcome::NotChecked) r.validated.assessment.of(nexa::knowledge::Dimension::CapabilityCoverage) = saved.of(nexa::knowledge::Dimension::CapabilityCoverage);
    }
    // N4: the external coverage a source settled when the understanding was made is history; a reload without the
    // source keeps it (and the diagnostics that explain it) rather than pretending nothing was ever checked
    if (saved.of(nexa::knowledge::Dimension::ExternalKnowledgeCoverage) != nexa::knowledge::Outcome::NotChecked) {
      r.validated.assessment.of(nexa::knowledge::Dimension::ExternalKnowledgeCoverage) = saved.of(nexa::knowledge::Dimension::ExternalKnowledgeCoverage);
      if (j.contains("diagnostics") && j.at("diagnostics").is_array())
        for (const Json& d : j.at("diagnostics")) if (d.value("dimension", "") == "external_knowledge_coverage") {
          Diagnostic x; x.code = d.value("code", ""); x.where = d.value("where", ""); x.detail = d.value("detail", ""); x.repairable = false; x.dimension = nexa::knowledge::Dimension::ExternalKnowledgeCoverage;
          r.validated.diagnostics.push_back(x);
        }
    }
    return true;
  }

  const nexa::knowledge::Validator& validator() const { return *validator_; }

 private:
  using Pass = nexa::knowledge::Pass;
  using Tell = std::function<void(Progress::Stage, const std::string&)>;
  /** What was lost on the way, across passes. */
  struct Degradation { std::vector<Diagnostic> original; std::vector<std::string> removed; };

  static std::string idList(const PhysicalGraph& g) {
    std::string s;
    for (const auto& sys : g.systems) {
      s += "system " + sys.id + " (" + sys.name + ")\n";
      for (const auto& p : g.parts) if (p.system == sys.id) s += "  part " + p.id + " (" + p.name + ")\n";
    }
    for (const auto& p : g.parts) if (!g.system(p.system)) s += "part " + p.id + " (" + p.name + ")\n";
    return s;
  }

  /** Which findings a pass can act on. A fault an earlier pass gave up on is not a later pass's to fix. */
  static bool inScope(Pass pass, const Diagnostic& d) {
    using nexa::knowledge::RepairFamily;
    const RepairFamily f = nexa::knowledge::familyOf(d.code);
    const bool cycleLevel = d.code == "CYCLE_STAGE_ORDER" || d.where == "cycle";
    switch (pass) {
      case Pass::Systems: return f == RepairFamily::Subject || d.code == "DUPLICATE_ID";
      case Pass::Outline: return f == RepairFamily::Parts || d.code == "SYSTEM_AS_PART" || d.code == "MISSING_SYSTEM" || d.code == "DUPLICATE_ID";
      case Pass::Hierarchy: return f == RepairFamily::Parents;
      case Pass::Relationships: return f == RepairFamily::Relationships;
      case Pass::Dimensions: return f == RepairFamily::Dimensions || d.code == "OPENING_WITHOUT_HOST";   // the role arrives here; the host is one relationships question
      case Pass::Behaviour: return f == RepairFamily::Behaviours || f == RepairFamily::Relationships || cycleLevel;
    }
    return false;
  }

  // ---- provenance: what a source offered and the model kept is RetrievedReference; the rest is the model's alone.
  //      Matching is by words, plural-tolerant, the same way the evaluator matches a part name.
  static std::vector<std::string> wordsOf(const std::string& s) {
    std::vector<std::string> out; std::string cur;
    for (unsigned char c : s) { if (std::isalnum(c)) cur += static_cast<char>(std::tolower(c)); else if (!cur.empty()) { out.push_back(cur); cur.clear(); } }
    if (!cur.empty()) out.push_back(cur);
    return out;
  }
  static bool sameWord(const std::string& a, const std::string& b) { return a == b || a + "s" == b || a == b + "s" || a + "es" == b || a == b + "es"; }
  static bool namesIt(const std::string& partName, const std::string& partId, const std::string& claimed) {
    const auto have = wordsOf(partName + " " + partId);
    for (const auto& w : wordsOf(claimed)) if (std::none_of(have.begin(), have.end(), [&](const std::string& h) { return sameWord(h, w); })) return false;
    return !claimed.empty();
  }
  static void stampParts(PhysicalGraph& g, const std::vector<nexa::knowledge::KnowledgeClaim>& claims, UnderstandingResult& out) {
    for (auto& p : g.parts) {
      if (p.provenance == nexa::knowledge::Provenance::UserStated) continue;   // "first floor" is the person's; a source's "floor" is not its origin
      for (const auto& c : claims)
        if (c.kind == nexa::knowledge::KnowledgeClaim::Kind::Component && namesIt(p.name, p.id, c.a)) { p.provenance = nexa::knowledge::Provenance::RetrievedReference; p.source = c.source; p.claim_id = c.claim_id; ++out.retrieved_kept; break; }
    }
  }
  // a part the sentence itself named is the person's own statement, whatever the model said about it
  static void stampRequested(PhysicalGraph& g, const std::vector<RequestedPhrase>& phrases) {
    for (auto& p : g.parts)
      for (const auto& ph : phrases) {
        if (ph.kind != RequestedPhrase::Kind::Component || !nexa::knowledge::detail::answersTo(p, ph.text)) continue;
        // a floor the person named ("a ground floor") is that floor, not "Ground Floor Rooms" (2026-10-02, head-word rule)
        if (nexa::planning::vocabulary::isStoreyName(ph.text) && !nexa::planning::vocabulary::isStoreyName(p.name)) continue;
        p.provenance = nexa::knowledge::Provenance::UserStated; p.source = "the request";
        if (ph.count > 1 && p.count == 1) p.count = ph.count;   // "two hinges": the person's count stands over the model's default
        if (ph.count_explicit) p.count_stated = true;            // "two hinges", "one window": how many was said
        break;
      }
  }
  static void stampRelations(PhysicalGraph& g, const std::vector<nexa::knowledge::KnowledgeClaim>& claims, UnderstandingResult& out) {
    for (auto& r : g.relationships) {
      const auto* a = g.part(r.from); const auto* b = g.part(r.to);
      if (!a || !b) continue;
      for (const auto& c : claims)
        if (c.kind == nexa::knowledge::KnowledgeClaim::Kind::Relation && c.relation == nexa::knowledge::name(r.type) && namesIt(a->name, a->id, c.a) && namesIt(b->name, b->id, c.b)) {
          r.provenance = nexa::knowledge::Provenance::RetrievedReference; r.source = c.source; r.claim_id = c.claim_id; ++out.retrieved_kept; break;
        }
    }
  }
  static void stampBehaviours(PhysicalGraph& g, const std::vector<nexa::knowledge::KnowledgeClaim>& claims, UnderstandingResult& out) {
    for (auto& b : g.behaviours) {
      const auto* p = g.part(b.part);
      if (!p) continue;
      for (const auto& c : claims)
        if (c.kind == nexa::knowledge::KnowledgeClaim::Kind::Motion && c.relation == nexa::knowledge::name(b.kind) && namesIt(p->name, p->id, c.a)) {
          b.provenance = nexa::knowledge::Provenance::RetrievedReference; b.source = c.source; b.claim_id = c.claim_id; ++out.retrieved_kept; break;
        }
    }
  }

  /** The outline itself may say the thing operates even when the sentence did not: "engine", "pump", "hinge". */
  static bool looksLikeItOperates(const PhysicalGraph& g) { return anchor_detail::asksToSeeItWork(g.subject + " " + g.purpose); }

  bool apply(Pass pass, const Json& doc, PhysicalGraph& g, std::vector<std::string>& problems) {
    nexa::knowledge::ReadOutcome rd;
    PhysicalGraph trial = g;    // read into a copy so a rejected pass leaves the shown graph untouched
    switch (pass) {
      case Pass::Systems: rd = nexa::knowledge::readSubject(doc, trial); break;
      case Pass::Outline: rd = nexa::knowledge::readParts(doc, trial); break;
      case Pass::Hierarchy: rd = nexa::knowledge::readHierarchy(doc, trial); break;
      case Pass::Relationships: {
        rd = nexa::knowledge::readRelationships(doc, trial);
        // N7R.1: the stored form is canonical. A one-way predicate stated both ways is rejected as a pair and named
        // as a problem the model can be asked about; a duplicate is one edge. Nothing is flipped on a guess.
        const auto rep = nexa::knowledge::normalizeRelations(trial.relationships);
        for (const auto& c : rep.contradictions) { rd.problems.push_back("contradictory relations: " + c); trial.uncertainties.push_back("rejected as contradictory: " + c); }
        for (const auto& u : rep.unknown_words) rd.problems.push_back(u);
        break; }
      case Pass::Dimensions: rd = nexa::knowledge::readDimensions(doc, trial); break;
      case Pass::Behaviour: rd = nexa::knowledge::readBehaviour(doc, trial); break;
    }
    problems = rd.problems;
    if (!rd.ok) return false;
    g = std::move(trial);
    return true;
  }

  /** The largest single family among the findings, so a mixed set is repaired family by family, cheapest question first. */
  static nexa::knowledge::RepairFamily largestFamily(const std::vector<Diagnostic>& findings, std::vector<Diagnostic>& chosen) {
    using nexa::knowledge::RepairFamily;
    std::map<RepairFamily, std::vector<Diagnostic>> byFamily;
    for (const auto& d : findings) {
      if (d.code == "CYCLE_STAGE_ORDER" || d.where == "cycle") continue;      // the cycle needs its whole section
      const RepairFamily f = nexa::knowledge::familyOf(d.code);
      if (f != RepairFamily::Mixed) byFamily[f].push_back(d);
    }
    RepairFamily best = RepairFamily::Mixed; std::size_t most = 0;
    for (const auto& [f, ds] : byFamily) if (ds.size() > most) { most = ds.size(); best = f; }
    if (best != RepairFamily::Mixed) chosen = byFamily[best];
    return best;
  }

  /**
   * Every question NEXA asks the model goes through here, so there is exactly one place that can refuse to ask one.
   * A cancelled request returns without touching the runtime: the answer would be thrown away, and on this machine
   * asking anyway costs minutes of CPU that the person has already walked away from.
   *
   * Tokens are added for whatever came back, including a failed call (which reports zero), so the count matches the
   * number of calls actually made.
   */
  nexa::intent::ModelResponse askModel(const std::string& instruction, const std::string& user_prompt,
                                       const Json& schema, UnderstandingResult& out) {
    if (nexa::foundation::stopRequested(cancel_)) {
      nexa::intent::ModelResponse stop;
      stop.ok = false;
      stop.error_code = "CANCELLED";
      stop.detail = nexa::foundation::stopReason(cancel_);
      return stop;
    }
    auto response = model_->completeJson(instruction, user_prompt, schema);
    out.tokens_total += model_->lastTokens();
    if (!response.ok) {
      if (nexa::foundation::stopRequested(cancel_)) NEXA_LOG_INFO("The answer in flight was dropped because the request was stopped : " + nexa::foundation::stopReason(cancel_));
      else if (response.error_code == "BAD_RESPONSE" && response.detail.find("ran out of room") != std::string::npos) NEXA_LOG_WARNING("The model ran out of room : " + response.detail + " - it is asked once more with more room");
      else NEXA_LOG_ERROR("The model did not give a usable answer : " + response.error_code + " - " + response.detail);
    }
    return response;
  }

  /** One bounded question, with bounded repair. Returns true when the pass landed in `g` (possibly reduced to its valid portion). */
  bool runPass(const char* instruction, const std::string& userMessage, const Json& schema, Pass pass, PhysicalGraph& g,
               UnderstandingResult& out, const Tell& tell, const nexa::knowledge::Expectations& expect, Degradation& deg) {
    using namespace nexa::knowledge;
    auto secs = [](double v) { char b[32]; std::snprintf(b, sizeof b, "%.1f", v); return std::string(b); };
    NEXA_LOG_INFO(std::string("Pass ") + name(pass) + " begin : up to " + std::to_string(model_->maxTokens()) + " tokens allowed, "
                  + std::to_string(userMessage.size()) + " characters of context sent");
    auto response = askModel(instruction, userMessage, schema, out);
    NEXA_LOG_INFO(std::string("Pass ") + name(pass) + " : the model answered in " + secs(model_->lastSeconds()) + " s with " + std::to_string(model_->lastTokens())
                  + " tokens" + (response.ok ? std::string(" (usable)") : " (" + response.error_code + ")"));
    if (!response.ok && response.error_code == "BAD_RESPONSE" && response.detail.find("ran out of room") != std::string::npos) {
      // A cut-off document is not a document. Once, with double the room: the 3B filled every slot of an eight-part
      // relationships contract and stopped mid-word at 800 tokens; the whole pass was lost for want of a second try.
      out.repair_attempts++; out.section_reasks++;
      tell(Progress::Stage::Repairing, "The answer was cut off; asking once more with more room");
      model_->setMaxTokens(2 * std::max(1, model_->maxTokens()));
      response = askModel(instruction, userMessage, schema, out);
    }
    if (!response.ok) { out.error_code = response.error_code; out.detail = response.detail; tell(Progress::Stage::Failed, response.detail); return false; }
    Json doc;
    try { doc = Json::parse(response.text); } catch (const std::exception& e) {
      out.error_code = "MODEL_OUTPUT_INVALID_JSON"; out.detail = e.what(); tell(Progress::Stage::Failed, "The model's answer was not readable JSON."); return false;
    }

    for (int attempt = 0; ; ++attempt) {
      std::vector<std::string> readProblems;
      PhysicalGraph candidate = g;
      const bool readable = apply(pass, doc, candidate, readProblems);
      ValidatedPhysicalGraph v = validator_->validate(candidate, readable, expect);
      // findings this pass can act on: unreadable values and every repairable diagnostic within its reach
      std::vector<Diagnostic> findings;
      for (const auto& p : readProblems) findings.push_back({"UNREADABLE_FIELD", "document", p, Dimension::SchemaIntegrity, true});
      for (const auto& d : v.diagnostics) if (d.repairable && inScope(pass, d)) findings.push_back(d);

      if (findings.empty()) { g = std::move(candidate); return true; }

      if (attempt >= config_.max_repair_attempts) {
        // last resort: keep what holds together, say what did not, and remember that it was said
        if (readable) {
          Kept kept = keepTheValidPortion(candidate, findings);
          g = std::move(kept.graph);
          // Degraded means something was LOST: a removal, or a value that could not be read (owner ruling 2026-09-10: a
          // graph that lost data never reads as clean). When nothing was lost - the answer is whole and only contradicts
          // something, such as three floors for a two-storey request - the findings stay in the graph, the validator
          // reports them again on every check, and admission refuses until NEXA or the person settles them. Until
          // 2026-10-02 they were recorded as degradation here too, which refused the home for good, with the untrue
          // reason "required information was removed" (live acceptance, round 2 run 1).
          const bool lost = !kept.removed.empty() || std::any_of(findings.begin(), findings.end(), [](const Diagnostic& d) { return d.code == "UNREADABLE_FIELD"; });
          if (lost) {
            deg.original.insert(deg.original.end(), findings.begin(), findings.end());
            deg.removed.insert(deg.removed.end(), kept.removed.begin(), kept.removed.end());
            tell(Progress::Stage::Repairing, std::to_string(kept.removed.size()) + " part" + (kept.removed.size() == 1 ? "" : "s") +
                                                 " of the answer could not be made to hold together and " + (kept.removed.size() == 1 ? "was" : "were") + " left out");
          } else {
            tell(Progress::Stage::Repairing, std::to_string(findings.size()) + " problem" + (findings.size() == 1 ? "" : "s") +
                                                 " could not be settled by asking again; nothing was left out, and NEXA will settle or ask");
          }
          return true;
        }
        out.error_code = "UNREPAIRABLE"; out.detail = findings.front().detail;
        tell(Progress::Stage::Failed, "The model's answer could not be repaired: " + findings.front().detail);
        return pass != Pass::Outline && pass != Pass::Systems;     // a failed enrichment leaves the outline standing; a failed outline is a failure
      }

      out.repair_attempts++;
      const std::string attemptText = " (attempt " + std::to_string(attempt + 1) + " of " + std::to_string(config_.max_repair_attempts) + ")";
      std::vector<Diagnostic> chosen;
      const RepairFamily family = readable ? largestFamily(findings, chosen) : RepairFamily::Mixed;
      if (family != RepairFamily::Mixed) {
        // the failing entries of one field, and nothing the model already had right
        out.field_repairs++;
        model_->setMaxTokens(config_.field_repair_tokens);
        tell(Progress::Stage::Repairing, "Asking again for " + std::string(name(family)) + ": " + std::to_string(chosen.size()) + " problem" + (chosen.size() == 1 ? "" : "s") + attemptText);
        const RepairRequest req = composeFieldRepair(family, chosen, candidate, attempt + 1);
        auto again = askModel(req.instruction, req.user_message, req.schema, out);
        if (!again.ok) return repairCallFailed(again, pass, readable, candidate, findings, g, out, tell, deg);
        try {
          const Json reply = Json::parse(again.text);
          // an unusable reply leaves things as they were; the loop runs out
          if (family == RepairFamily::Relationships && pass == Pass::Behaviour) applyRelationshipRepairToGraph(reply, chosen, g);
          else applyFieldRepair(family, reply, chosen, candidate, doc);
        } catch (...) { /* not JSON: same */ }
      } else {
        // the answer could not be read, or only cycle-level faults remain: the same bounded question, once more
        out.section_reasks++;
        tell(Progress::Stage::Repairing, "Asking the question again: " + std::to_string(findings.size()) + " problem" + (findings.size() == 1 ? "" : "s") + attemptText);
        const RepairRequest req = composeSectionRepair(readable ? doc : Json::object(), findings, candidate, attempt + 1);
        auto again = askModel(req.instruction, req.user_message, schema, out);
        if (!again.ok) return repairCallFailed(again, pass, readable, candidate, findings, g, out, tell, deg);
        try { doc = Json::parse(again.text); } catch (...) { /* keep the previous document; the loop will run out of attempts */ }
      }
    }
  }

  /** The runtime died mid-repair: what was read stands, reduced to its valid portion and marked as such. */
  bool repairCallFailed(const nexa::intent::ModelResponse& again, Pass pass, bool readable, PhysicalGraph& candidate,
                        const std::vector<Diagnostic>& findings, PhysicalGraph& g, UnderstandingResult& out, const Tell& tell, Degradation& deg) {
    out.error_code = again.error_code; out.detail = again.detail;
    tell(Progress::Stage::Failed, again.detail);
    if (readable && pass != Pass::Outline && pass != Pass::Systems) {
      nexa::knowledge::Kept kept = nexa::knowledge::keepTheValidPortion(candidate, findings);
      g = std::move(kept.graph);
      // degraded only when something was lost (as in the repair loop above); otherwise the findings stay live
      const bool lost = !kept.removed.empty() || std::any_of(findings.begin(), findings.end(), [](const Diagnostic& d) { return d.code == "UNREADABLE_FIELD"; });
      if (lost) {
        deg.original.insert(deg.original.end(), findings.begin(), findings.end());
        deg.removed.insert(deg.removed.end(), kept.removed.begin(), kept.removed.end());
      }
    }
    return pass != Pass::Outline && pass != Pass::Systems;
  }

  std::shared_ptr<nexa::intent::IStructuredTextModel> model_;
  // This request's stop switch, set by understand() and read by askModel(). Null when nothing can interrupt.
  nexa::foundation::CancellationTokenPtr cancel_;
  ApplicationConfig config_;
  std::shared_ptr<const nexa::knowledge::Validator> validator_;   // owned by the composition root when it hands one in (N1); else made here from the config
  std::shared_ptr<nexa::knowledge::IKnowledgeSource> source_;
};

}  // namespace nexa::application
