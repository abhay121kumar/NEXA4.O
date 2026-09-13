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
#include "nexa/application/request_anchor.hpp"
#include "nexa/foundation/serialization.hpp"
#include "nexa/intent/model_provider.hpp"
#include "nexa/knowledge/contracts.hpp"
#include "nexa/knowledge/graph.hpp"
#include "nexa/knowledge/knowledge_source.hpp"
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
using ProgressFn = std::function<void(const Progress&)>;

struct UnderstandingResult {
  bool ok = false;                       // false only when even the outline could not be had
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
  int knowledge_claims = 0;              // candidates it offered for this thing
  int retrieved_kept = 0;                // parts, relationships and motions the model kept that a source had offered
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
  int tokens_per_relationship = 22, tokens_per_dimension = 28, tokens_per_material_or_shape = 16, tokens_per_behaviour = 30, tokens_per_stage = 20, tokens_per_uncertainty = 35;
  int list_overhead_tokens = 60;
};

class NexaApplication {
 public:
  /**
   * The model is injected: this class does not know or care whether it is local, and it must never be a cloud. So is
   * the knowledge source: a licensed local corpus the owner chose, or none - never a template for a particular thing.
   */
  NexaApplication(std::shared_ptr<nexa::intent::IStructuredTextModel> model, ApplicationConfig config = {},
                  std::shared_ptr<nexa::knowledge::IKnowledgeSource> source = nullptr)
      : model_(std::move(model)), config_(std::move(config)), validator_(config_.capabilities),
        source_(source ? std::move(source) : std::make_shared<nexa::knowledge::NullKnowledgeSource>()) {}

  bool hasModel() const { return model_ != nullptr; }

  UnderstandingResult understand(const std::string& prompt, const ProgressFn& progress = {}) {
    using namespace nexa::knowledge;
    UnderstandingResult out;
    const auto t0 = std::chrono::steady_clock::now();
    auto elapsed = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); };
    const PhysicalGraph* live = nullptr; const Expectations* liveExpect = nullptr;   // set once the graph exists
    auto tell = [&](Progress::Stage s, const std::string& note) {
      out.narrative.push_back(note);
      if (!progress) return;
      Progress p; p.stage = s; p.note = note; p.seconds = elapsed();
      const bool milestone = s == Progress::Stage::SystemsReady || s == Progress::Stage::OutlineReady || s == Progress::Stage::StructureReady
                          || s == Progress::Stage::SizesReady || s == Progress::Stage::BehaviourReady;
      if (milestone && live && liveExpect) p.snapshot = std::make_shared<ValidatedPhysicalGraph>(validator_.validate(*live, true, *liveExpect));
      progress(p);
    };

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
    const std::vector<KnowledgeClaim> claims = source_->lookup(out.anchor.head, out.anchor.requested_subject);
    out.knowledge_source = source_->name();
    out.knowledge_claims = static_cast<int>(claims.size());
    if (!claims.empty()) tell(Progress::Stage::Understanding, std::to_string(claims.size()) + " candidates from " + source_->name());

    // ---- A1. the subject and its systems: the first thing shown, in seconds
    tell(Progress::Stage::Understanding, "Understanding the request");
    model_->setMaxTokens(config_.subject_tokens);
    if (!runPass(contracts::subjectInstruction(), prompt, contracts::subjectSchema(), Pass::Systems, g, out, tell, expect, deg)) {
      out.ok = false; return out;
    }
    out.seconds_to_first_response = elapsed();
    tell(Progress::Stage::SystemsReady, g.subject + ": " + std::to_string(g.systems.size()) + " systems");

    // ---- A2. the essential parts, under those systems
    model_->setMaxTokens(config_.parts_tokens);
    std::string systemsText = "The thing: " + g.subject + ". Its systems, by id:\n";
    for (const auto& sys : g.systems) systemsText += "  " + sys.id + " (" + sys.name + ")\n";
    if (!runPass(contracts::partsInstruction(), systemsText + candidatesText(claims, KnowledgeClaim::Kind::Component), contracts::partsSchema(g), Pass::Outline, g, out, tell, expect, deg)) {
      out.ok = false; return out;
    }
    out.seconds_to_outline = elapsed();
    out.ok = true;
    stampParts(g, claims, out);
    stampRequested(g, out.anchor.requested_phrases);
    tell(Progress::Stage::OutlineReady, std::to_string(g.parts.size()) + " parts in " + std::to_string(g.systems.size()) + " systems");
    const std::string partsText = "The thing: " + g.subject + ". Its systems and parts, by id:\n" + idList(g);
    const std::string relationCandidates = candidatesText(claims, KnowledgeClaim::Kind::Relation) + candidatesText(claims, KnowledgeClaim::Kind::Function);
    const std::string motionCandidates = candidatesText(claims, KnowledgeClaim::Kind::Motion);

    // ---- B1. hierarchy
    tell(Progress::Stage::Structuring, "Working out how the parts nest");
    model_->setMaxTokens(std::max(config_.hierarchy_tokens_min, config_.hierarchy_tokens_per_part * static_cast<int>(g.parts.size())));
    const bool nested = runPass(contracts::hierarchyInstruction(), partsText, contracts::hierarchySchema(g), Pass::Hierarchy, g, out, tell, expect, deg);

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

    // ---- B3. sizes, materials and shapes, last: a person can look at a structure without sizes
    if (config_.ask_for_dimensions) {
      tell(Progress::Stage::Sizing, "Estimating sizes and materials");
      const Json dimSchema = contracts::dimensionsSchema(g);
      model_->setMaxTokens(config_.list_overhead_tokens * 2 + config_.tokens_per_dimension * contracts::listBound(dimSchema, "dimensions")
                           + config_.tokens_per_material_or_shape * (contracts::listBound(dimSchema, "materials") + contracts::listBound(dimSchema, "shapes") + static_cast<int>(g.parts.size()))
                           + config_.tokens_per_uncertainty * contracts::listBound(dimSchema, "uncertainties"));
      if (runPass(contracts::dimensionsInstruction(), partsText, dimSchema, Pass::Dimensions, g, out, tell, expect, deg))
        tell(Progress::Stage::SizesReady, std::to_string(g.dimensions.size()) + " estimated sizes");
      // what the roles make certain: an opening attached to a structural element passes through it; ordinal storeys stand in order
      out.derived_relations = deriveFromRoles(g);
      if (out.derived_relations > 0) tell(Progress::Stage::SizesReady, std::to_string(out.derived_relations) + " relation" + (out.derived_relations == 1 ? "" : "s") + " derived from the parts' roles and names");
    }

    out.validated = validator_.validate(g, true, expect);
    if (!deg.original.empty() || !deg.removed.empty()) out.validated.markDegraded(deg.original, deg.removed);
    out.seconds_total = elapsed();
    tell(Progress::Stage::Finished, "Assessment: " + out.validated.assessment.summary());
    return out;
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
    j["unsupported_capabilities"] = r.validated.unsupported_capabilities;
    j["repair_attempts"] = r.repair_attempts; j["field_repairs"] = r.field_repairs; j["section_reasks"] = r.section_reasks;
    j["seconds_total"] = r.seconds_total; j["seconds_to_outline"] = r.seconds_to_outline; j["seconds_to_first_response"] = r.seconds_to_first_response; j["tokens_total"] = r.tokens_total;
    j["model_identity"] = r.model_identity;
    j["narrative"] = r.narrative;
    j["knowledge_source"] = r.knowledge_source; j["knowledge_claims"] = r.knowledge_claims; j["retrieved_kept"] = r.retrieved_kept;
    j["derived_relations"] = r.derived_relations;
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
    if (!g.source_prompt.empty()) r.anchor = anchorFor(g.source_prompt);
    if (!g.requested_subject.empty()) r.anchor.requested_subject = g.requested_subject;
    nexa::knowledge::Expectations expect = r.anchor.expectations();
    expect.operates = expect.operates && g.has(nexa::knowledge::Pass::Behaviour);
    r.validated = validator_.validate(g, true, expect);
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
    if (saved.degraded || !original.empty() || !removed.empty()) r.validated.markDegraded(original, removed);
    r.model_identity = j.value("model_identity", Json::object());
    r.repair_attempts = j.value("repair_attempts", 0);
    r.field_repairs = j.value("field_repairs", 0);
    r.section_reasks = j.value("section_reasks", j.value("document_repairs", 0));
    r.seconds_total = j.value("seconds_total", 0.0);
    r.seconds_to_outline = j.value("seconds_to_outline", 0.0);
    r.seconds_to_first_response = j.value("seconds_to_first_response", 0.0);
    r.tokens_total = j.value("tokens_total", 0);
    r.knowledge_source = j.value("knowledge_source", std::string("none")); r.knowledge_claims = j.value("knowledge_claims", 0); r.retrieved_kept = j.value("retrieved_kept", 0);
    r.derived_relations = j.value("derived_relations", 0);
    if (j.contains("narrative") && j.at("narrative").is_array()) for (const Json& s : j.at("narrative")) if (s.is_string()) r.narrative.push_back(s.get<std::string>());
    return true;
  }

  const nexa::knowledge::Validator& validator() const { return validator_; }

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
    for (auto& p : g.parts)
      for (const auto& c : claims)
        if (c.kind == nexa::knowledge::KnowledgeClaim::Kind::Component && namesIt(p.name, p.id, c.a)) { p.provenance = nexa::knowledge::Provenance::RetrievedReference; p.source = c.source; ++out.retrieved_kept; break; }
  }
  // a part the sentence itself named is the person's own statement, whatever the model said about it
  static void stampRequested(PhysicalGraph& g, const std::vector<RequestedPhrase>& phrases) {
    for (auto& p : g.parts)
      for (const auto& ph : phrases) {
        if (ph.kind != RequestedPhrase::Kind::Component || !nexa::knowledge::detail::answersTo(p, ph.text)) continue;
        p.provenance = nexa::knowledge::Provenance::UserStated; p.source = "the request";
        if (ph.count > 1 && p.count == 1) p.count = ph.count;   // "two hinges": the person's count stands over the model's default
        break;
      }
  }
  static void stampRelations(PhysicalGraph& g, const std::vector<nexa::knowledge::KnowledgeClaim>& claims, UnderstandingResult& out) {
    for (auto& r : g.relationships) {
      const auto* a = g.part(r.from); const auto* b = g.part(r.to);
      if (!a || !b) continue;
      for (const auto& c : claims)
        if (c.kind == nexa::knowledge::KnowledgeClaim::Kind::Relation && c.relation == nexa::knowledge::name(r.type) && namesIt(a->name, a->id, c.a) && namesIt(b->name, b->id, c.b)) {
          r.provenance = nexa::knowledge::Provenance::RetrievedReference; r.source = c.source; ++out.retrieved_kept; break;
        }
    }
  }
  static void stampBehaviours(PhysicalGraph& g, const std::vector<nexa::knowledge::KnowledgeClaim>& claims, UnderstandingResult& out) {
    for (auto& b : g.behaviours) {
      const auto* p = g.part(b.part);
      if (!p) continue;
      for (const auto& c : claims)
        if (c.kind == nexa::knowledge::KnowledgeClaim::Kind::Motion && c.relation == nexa::knowledge::name(b.kind) && namesIt(p->name, p->id, c.a)) {
          b.provenance = nexa::knowledge::Provenance::RetrievedReference; b.source = c.source; ++out.retrieved_kept; break;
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
      case Pass::Relationships: rd = nexa::knowledge::readRelationships(doc, trial); break;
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

  /** One bounded question, with bounded repair. Returns true when the pass landed in `g` (possibly reduced to its valid portion). */
  bool runPass(const char* instruction, const std::string& userMessage, const Json& schema, Pass pass, PhysicalGraph& g,
               UnderstandingResult& out, const Tell& tell, const nexa::knowledge::Expectations& expect, Degradation& deg) {
    using namespace nexa::knowledge;
    auto response = model_->completeJson(instruction, userMessage, schema);
    out.tokens_total += model_->lastTokens();
    if (!response.ok && response.error_code == "BAD_RESPONSE" && response.detail.find("ran out of room") != std::string::npos) {
      // A cut-off document is not a document. Once, with double the room: the 3B filled every slot of an eight-part
      // relationships contract and stopped mid-word at 800 tokens; the whole pass was lost for want of a second try.
      out.repair_attempts++; out.section_reasks++;
      tell(Progress::Stage::Repairing, "The answer was cut off; asking once more with more room");
      model_->setMaxTokens(2 * std::max(1, model_->maxTokens()));
      response = model_->completeJson(instruction, userMessage, schema);
      out.tokens_total += model_->lastTokens();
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
      ValidatedPhysicalGraph v = validator_.validate(candidate, readable, expect);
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
          deg.original.insert(deg.original.end(), findings.begin(), findings.end());
          deg.removed.insert(deg.removed.end(), kept.removed.begin(), kept.removed.end());
          tell(Progress::Stage::Repairing, std::to_string(kept.removed.size()) + " part" + (kept.removed.size() == 1 ? "" : "s") +
                                               " of the answer could not be made to hold together and " + (kept.removed.size() == 1 ? "was" : "were") + " left out");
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
        auto again = model_->completeJson(req.instruction, req.user_message, req.schema);
        out.tokens_total += model_->lastTokens();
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
        auto again = model_->completeJson(req.instruction, req.user_message, schema);
        out.tokens_total += model_->lastTokens();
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
      deg.original.insert(deg.original.end(), findings.begin(), findings.end());
      deg.removed.insert(deg.removed.end(), kept.removed.begin(), kept.removed.end());
    }
    return pass != Pass::Outline && pass != Pass::Systems;
  }

  std::shared_ptr<nexa::intent::IStructuredTextModel> model_;
  ApplicationConfig config_;
  nexa::knowledge::Validator validator_;
  std::shared_ptr<nexa::knowledge::IKnowledgeSource> source_;
};

}  // namespace nexa::application
