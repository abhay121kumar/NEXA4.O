// nexa: the command-line application. The same pipeline the desktop application runs, without a renderer.
//
//   nexa create  "<sentence>" <world.json>        make the thing described, write the world
//   nexa explain "<sentence>"                     say what was understood and what would be built
//   nexa inspect <world.json> [part name]         list the parts, or describe one in plain words
//   nexa play    <world.json>                     show the named states and how the parts stand at each
//   nexa modify  <world.json> "<sentence>" [out]  change the thing in ordinary words; writes back in place unless out is given
//   nexa migrate <old.json> <new.json>            load an older world file and write it in the current form
//   nexa understand "<sentence>" [graph.json]     ask the local model what the thing is made of, validate it,
//                                                 print the hierarchy, and save the understanding
//
// Exit codes: 0 done, 2 the request was refused (the reason is printed in plain words), 1 something went wrong.
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "nexa/application/sentence_reading.hpp"
#include "nexa/application/brief_reply.hpp"
#include "nexa/application/brief_programme.hpp"
#include "nexa/application/layout_learning.hpp"
#include "nexa/application/ask_decider.hpp"
#include "nexa/application/pending_ask.hpp"
#include "nexa/learning/training.hpp"
#include "nexa/application/answer_cache.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/assumptions_account.hpp"
#include "nexa/application/closed_reading.hpp"
#include "nexa/revision/change_by_diff.hpp"
#include "nexa/revision/cost_estimate.hpp"
#include "nexa/revision/outcome_contract.hpp"
#include "nexa/revision/proposal.hpp"
#include "nexa/revision/what_would_change.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/application/open_questions.hpp"
#include "nexa/application/revision_history.hpp"
#include "nexa/foundation/log_paths.hpp"
#include "nexa/foundation/logger.hpp"
#include "nexa/knowledge/adapters/bot_ontology.hpp"
#include "nexa/knowledge/adapters/wikidata_sparql.hpp"
#include "nexa/knowledge/claim_store.hpp"
#include "nexa/knowledge/knowledge_source.hpp"
#include "nexa/knowledge/pack_location.hpp"
#include "nexa/behaviour/evaluate.hpp"
#include "nexa/behaviour/states.hpp"
#include "nexa/creation/construction_schedule.hpp"
#include "nexa/behaviour/states.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/creation/change_impact.hpp"
#include "nexa/creation/mechanism/mechanism_planner.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/creation/templates/all.hpp"
#include "nexa/runtime/projector.hpp"
#include "nexa/intent/compiler.hpp"
#include "nexa/intent/interpreter.hpp"
#include "nexa/interaction/conversation.hpp"
#include "nexa/interaction/experience.hpp"
#include "nexa/models/llama_cpp_client.hpp"
#include "nexa/models/llama_cpp_config.hpp"
#include "nexa/models/llama_cpp_process.hpp"
#include "nexa/models/model_identity.hpp"
#include "nexa/planning/capability.hpp"
#include "nexa/transactions/transaction_log.hpp"
#include "nexa/world/world.hpp"

using nexa::foundation::Id;
using nexa::foundation::Json;
using nexa::world::World;

namespace {

struct LogSink final : nexa::revision::IRevisionWorld {
  World world{"nexa"};
  nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs); }
  // N8: a change applied as a difference reads what stands, to tell a component to change from one to add
  const World* view() const override { return &world; }
  // N8 step 3: a whole change undone or redone as one through the world's own log (the contract the Studio's kernel also meets)
  bool undoGroup(const std::vector<std::uint64_t>& numbers) override { return log.undoGroup(world, numbers).has_value(); }
  bool redoGroup(const std::vector<std::uint64_t>& numbers) override { return log.redoGroup(world, numbers).has_value(); }
  bool canRedoGroup(const std::vector<std::uint64_t>& numbers) const override { return log.nextToRedo(numbers); }
  std::uint64_t newestTransaction() const override { return log.newest(); }
};

// Every line the person sees is also written to the debug log with the call site that produced it (owner rule
// 2026-09-27, the company's log format). The screen text and the log text are the same words: one source, two surfaces.
void sayAt(const std::string& line, const char* file, const char* function, int lineNo) {
  std::fputs(line.c_str(), stdout); std::fputc('\n', stdout); std::fflush(stdout);
  nexa::foundation::Logger::instance().log(nexa::foundation::LogLevel::Info, file, function, lineNo, line.empty() ? std::string("(blank line)") : line);
}
#define say_line(line) sayAt((line), __FILE__, __func__, __LINE__)

// The CLI's composition root (checkpoint N1): the only place in this program that constructs a provider. The registry
// holds the templates and creation's standard construction and behaviour providers; the planning service asks it.
// The CLI draws nothing, so its projector is the null one.
/** The layout proposer for this run (L1): from NEXA_LAYOUT_MODEL and the model file; none when there is no model. The
 *  Studio makes the same choice in its composition, so both roots plan the same way. */
std::filesystem::path g_exe_dir;
std::shared_ptr<const nexa::planning::ILayoutProposer> layoutProposerForThisRun() {
  std::string said;
  auto proposer = nexa::application::layout_learning::proposerFromEnvironment(g_exe_dir, said);
  NEXA_LOG_INFO("Layout model : " + said);
  return proposer;
}
/** The size rules this run holds what it builds against (2026-10-22, plan step S4): the requirements pack the one rule
 *  finds (nexa/knowledge/pack_location.hpp; the Studio makes the same choice), said once in the log. */
const std::vector<nexa::knowledge::NormalizedClaim>& sizeRulesForThisRun() {
  static const std::vector<nexa::knowledge::NormalizedClaim> rules = [] {
    std::error_code ec;
    const auto choice = nexa::knowledge::chooseRequirementsPack(std::getenv("NEXA_REQUIREMENTS_PACK"), {g_exe_dir, std::filesystem::current_path(ec)});
    std::vector<nexa::knowledge::NormalizedClaim> out;
    std::unique_ptr<nexa::knowledge::LocalClaimStore> store;
    if (!choice.path.empty()) { store = std::make_unique<nexa::knowledge::LocalClaimStore>(choice.path); out = nexa::application::sizeRules(*store); }
    NEXA_LOG_INFO("Requirements : " + nexa::knowledge::describeRequirementsChoice(choice, store.get(), out.size()));
    return out;
  }();
  return rules;
}
/** The words a brief is read with in this run (G1, 2026-10-29): the shipped vocabulary, what published sources define a
 *  brief's words to mean (read first, 2026-10-30), and what NEXA learned on this machine - the Studio's same choice. */
struct BriefWords { nexa::application::brief::Vocabulary vocab; nexa::application::brief::LearnedWords words; };
const BriefWords& briefWordsForThisRun() {
  static const BriefWords w = [] {
    BriefWords out;
    std::error_code ec;
    const nexa::knowledge::PackChoice choice = nexa::knowledge::chooseVocabularyPack(std::getenv("NEXA_VOCABULARY_PACK"), {g_exe_dir, std::filesystem::current_path(ec)});
    if (!choice.path.empty()) {
      out.vocab = nexa::application::brief::Vocabulary::load(std::filesystem::path(choice.path) / nexa::knowledge::kBriefVocabularyFile);
      out.vocab.loadPlaces(std::filesystem::path(choice.path) / nexa::knowledge::kPlacesFile);   // checkpoint E: where it is built
      out.words.loadDefinitions(std::filesystem::path(choice.path) / nexa::knowledge::kBriefDefinitionsFile);
      // the finishes NEXA draws materials with, each with its source (2026-10-31), as the app loads them
      std::ifstream fin(std::filesystem::path(choice.path) / nexa::knowledge::kFinishesFile);
      if (fin) { try { nexa::creation::loadFinishes(Json::parse(fin)); } catch (const std::exception&) {} }
    }
    out.words.load(nexa::application::brief::LearnedWords::defaultFile(g_exe_dir));
    NEXA_LOG_INFO("Brief vocabulary : " + (out.vocab.loaded() ? out.vocab.file : std::string("not available")) + "; words defined by published sources: "
                  + std::to_string(out.words.defined.size()) + "; learned on this machine: " + std::to_string(out.words.words.size()));
    return out;
  }();
  return w;
}
/** How this run reads a brief into what the design holds (2026-10-30): brief_programme.hpp over the words above. */
std::function<nexa::knowledge::BriefRead(const std::string&)> briefReaderForThisRun() {
  return [](const std::string& sentence) { const BriefWords& w = briefWordsForThisRun(); return nexa::application::brief::briefRead(sentence, w.vocab, w.words); };
}
/** The rates a design is priced with (2026-10-30, the owner's budget-aware design): the same file the Studio reads, in the
 *  vocabulary folder; without it every estimate says it is not priced. */
const nexa::revision::RateBook& ratesForThisRun() {
  static const nexa::revision::RateBook book = [] {
    std::error_code ec;
    const nexa::knowledge::PackChoice choice = nexa::knowledge::chooseVocabularyPack(std::getenv("NEXA_VOCABULARY_PACK"), {g_exe_dir, std::filesystem::current_path(ec)});
    nexa::revision::RateBook b;
    if (!choice.path.empty()) b = nexa::revision::RateBook::load(std::filesystem::path(choice.path) / nexa::knowledge::kPlinthAreaRatesFile);
    NEXA_LOG_INFO("Rates : " + (b.loaded() ? b.publisher + ", " + b.dated + " (" + b.place + ")" : std::string("not available: nothing can be priced")));
    return b;
  }();
  return book;
}
/** What an estimate of this thing is for: a place people live in by the person's words, the structure NEXA assumes, and the
 *  money the brief says - the same reading as the Studio's (NexaProjectionSubsystem::EstimateContextNow). */
nexa::revision::EstimateContext estimateContextFor(const nexa::knowledge::PhysicalGraph& g) {
  nexa::revision::EstimateContext ctx;
  ctx.residential = nexa::planning::vocabulary::placeToLiveIn(g.source_prompt + " " + g.requested_subject);
  ctx.structure = "rcc_frame"; ctx.structure_why = "NEXA's assumption: nobody said what holds it up";
  const BriefWords& w = briefWordsForThisRun();
  if (!g.source_prompt.empty() && w.vocab.loaded()) {
    const nexa::application::brief::Brief said = nexa::application::brief::read(g.source_prompt, w.vocab, w.words);
    for (const auto& it : said.items) if (!it.currency.empty() && it.amount > 0.0) { ctx.budget = it.amount; ctx.budget_currency = it.currency; break; }
  }
  // where it is built, as the brief or the person's answer named it (checkpoint E): the rates apply only there
  ctx.place_name = g.brief.place.name; ctx.place_in = g.brief.place.in; ctx.place_said = g.brief.place.said;
  return ctx;
}
struct Composition {
  std::shared_ptr<nexa::planning::CapabilityRegistry> registry = nexa::creation::standardRegistry(layoutProposerForThisRun());
  nexa::application::WorldPlanningService planning{std::make_shared<nexa::application::SemanticPlanner>(), registry};
  nexa::runtime::NullProjector projector;
  Composition() { registry->add(nexa::creation::standardTemplates()); planning.useSizeRules(sizeRulesForThisRun()); planning.useBriefReader(briefReaderForThisRun()); }
};
Composition& compose() { static Composition c; return c; }

/** Where this executable lives (g_exe_dir, declared above the composition): set in main(). */

/**
 * Which knowledge pack this run uses (N7A.4): the one rule the Studio follows too, in nexa/knowledge/pack_location.hpp.
 * NEXA_KNOWLEDGE_PACK names a pack to use instead of the shipped one, NEXA_KNOWLEDGE_PACK=none turns knowledge off for
 * a comparison run, and otherwise the shipped pack is looked for above the executable, then above the working
 * directory, so a build tree, an install tree and a run from the repository root all find the same pack.
 * Until 2026-09-25 the CLI ignored the variable and a "no pack" run was silently a with-pack run; until 2026-09-30 the
 * CLI and the Studio kept separate copies of the pack's path, and the restructure broke the Studio's copy.
 */
nexa::knowledge::PackChoice knowledgePack() {
  std::error_code ec;
  return nexa::knowledge::choosePack(std::getenv("NEXA_KNOWLEDGE_PACK"), {g_exe_dir, std::filesystem::current_path(ec)});
}

bool readFile(const std::string& path, std::string& out) {
  std::ifstream in(path, std::ios::binary);
  if (!in) return false;
  std::stringstream buffer; buffer << in.rdbuf();
  out = buffer.str();
  return true;
}

bool writeFile(const std::string& path, const std::string& text) {
  const std::string temp = path + ".partial";
  {
    std::ofstream out(temp, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out << text;
    if (!out) return false;
  }
  std::error_code ec;
  std::filesystem::rename(temp, path, ec);
  if (ec) { std::filesystem::remove(temp, ec); return false; }
  return true;
}

struct Understood {
  bool ok = false;
  int exitCode = 1;
  nexa::intent::IntentDocument intent;
  nexa::planning::CreationPlan plan;
};

Understood understand(const std::string& sentence) {
  Understood u;
  nexa::intent::Interpreter interpreter;
  nexa::intent::IntentCompiler compiler(interpreter);
  auto compiled = compiler.compile(sentence);
  if (!compiled.ok) {
    say_line("I could not tell what to make from that.");
    for (const auto& l : compiled.document.limitations) say_line("  " + l + ".");
    for (const auto& e : compiled.errors) if (e == "MISSING_SUBJECT") say_line("  Say what the thing is, for example: make me a wooden stool.");
    u.exitCode = 2;
    return u;
  }
  u.intent = compiled.document;
  auto planned = compose().registry->createPlan(u.intent);
  if (!planned.ok) {
    say_line(planned.detail.empty() ? "I cannot make that yet." : planned.detail + ".");
    u.exitCode = 2;
    return u;
  }
  u.plan = planned.plan;
  u.ok = true; u.exitCode = 0;
  return u;
}

int cmdExplain(const std::string& sentence) {
  Understood u = understand(sentence);
  if (!u.ok) return u.exitCode;
  for (const auto& l : u.intent.explanation()) say_line(l);
  say_line("");
  for (const auto& l : u.plan.inspection()) say_line(l);
  return 0;
}

int cmdCreate(const std::string& sentence, const std::string& outPath) {
  Understood u = understand(sentence);
  if (!u.ok) return u.exitCode;
  LogSink sink;
  nexa::creation::UserEdits none;
  nexa::creation::SynthesisState state;
  nexa::creation::Synthesiser synth(u.plan, sink, none);
  for (const auto& o : synth.runAll(state)) {
    if (!o.ok) { say_line("Building stopped at the " + std::string(nexa::creation::stageName(o.stage)) + " step: " + o.detail); return 1; }
  }
  if (!writeFile(outPath, sink.world.dump())) { say_line("I could not write " + outPath); return 1; }
  for (const auto& l : u.intent.explanation()) say_line(l);
  for (const auto& a : u.plan.assumptions) say_line("I assumed: " + a + ".");
  for (const auto& l : u.plan.limitations) say_line("Not done: " + l + ".");
  say_line("Made " + std::to_string(sink.world.entities().size()) + " parts. Saved to " + outPath);
  return 0;
}

bool loadWorld(const std::string& path, World& world) {
  std::string text;
  if (!readFile(path, text)) { say_line("I could not read " + path); return false; }
  try { world = World::fromString(text); } catch (const std::exception& e) { say_line(std::string("That file is not a world I can read: ") + e.what()); return false; }
  return true;
}

// The world as a tree, each thing under the thing it belongs to, in creation order. A part with a shape says so.
void printTree(const World& world, Id under, const std::string& indent) {
  for (const auto& [id, e] : world.entities()) {
    if (e.parent != under) continue;
    if (under != nexa::foundation::kNoId || !world.hasEntity(e.parent))
      say_line(indent + e.name + (world.componentsOf(id, "geometry").empty() ? "" : "  [shape]"));
    printTree(world, id, indent + "  ");
  }
}

int cmdInspect(const std::string& path, const std::string& part) {
  World world("loaded");
  if (!loadWorld(path, world)) return 1;
  if (part.empty()) {
    for (const auto& row : nexa::interaction::inventory(world)) say_line(std::to_string(row.count) + " x " + row.kind);
    say_line("");
    printTree(world, nexa::foundation::kNoId, "");
    return 0;
  }
  auto hits = nexa::interaction::search(world, part, 1);
  if (hits.empty()) { say_line("Nothing here is called " + part + "."); return 2; }
  for (const auto& l : nexa::interaction::inspect(world, hits.front().entity).lines) say_line(l);
  return 0;
}

int cmdPlay(const std::string& path) {
  World world("loaded");
  if (!loadWorld(path, world)) return 1;
  const auto states = nexa::behaviour::namedStates(world);
  if (states.empty()) { say_line("This world has no named states; it stands still."); return 0; }
  for (const auto& s : states) {
    say_line(s.name + " (at " + std::to_string(s.t) + " s)");
    auto dyn = nexa::behaviour::dynamicStateAt(world, s.t);
    for (const auto& [id, bag] : dyn) {
      if (!world.hasEntity(id)) continue;
      std::string line = "  " + world.entity(id).name + ":";
      for (const auto& [key, value] : bag.items()) { double v = 0.0; if (nexa::foundation::propertyNumber(value, v)) line += " " + key + "=" + std::to_string(v); }
      say_line(line);
    }
  }
  return 0;
}

// One step back. Each change keeps the previous version of the file beside it, so "undo that" works here as well
// as in the application, which holds a full history in memory.
std::string previousVersionPath(const std::string& worldPath) { return worldPath + ".previous"; }

int cmdModify(const std::string& path, const std::string& sentence, const std::string& outPath) {
  World world("loaded");
  if (!loadWorld(path, world)) return 1;
  nexa::interaction::Conversation talk(world);
  auto out = talk.say(sentence);
  if (!out.understood) { say_line(out.problem + "."); return 2; }

  // a question: answered from what is there, nothing changes
  if (out.answer) { for (const auto& l : out.explanation) say_line(l); return 0; }

  if (!out.proposal.ok) { say_line(out.problem.empty() ? "I could not do that." : out.problem); return 2; }

  // taking a change back: the previous version of the file is put back
  if (out.proposal.history.present) {
    const std::string previous = previousVersionPath(path);
    if (out.proposal.history.redo) { say_line("Putting a change back is only possible in the application, which keeps the whole history. Here I keep one step back."); return 2; }
    std::string text;
    if (!readFile(previous, text)) { say_line("There is nothing to take back."); return 2; }
    std::string current;
    if (!readFile(path, current)) { say_line("I could not read " + path); return 1; }
    if (!writeFile(path, text)) { say_line("I could not write " + path); return 1; }
    if (!writeFile(previous, current)) { say_line("I could not write " + previous); return 1; }
    World back("loaded");
    if (loadWorld(path, back)) say_line("Taken back. " + std::to_string(back.entities().size()) + " parts.");
    else say_line("Taken back.");
    return 0;
  }

  for (const auto& l : out.explanation) say_line(l);
  if (!out.proposal.touchesTheWorld()) { say_line("That changes what is shown, not the thing itself; nothing to save."); return 0; }
  nexa::transactions::TransactionLog log;
  auto applied = log.apply(world, out.proposal.changes);
  if (!applied.ok()) { say_line("I could not make that change: " + applied.error().detail); return 1; }
  const std::string target = outPath.empty() ? path : outPath;
  std::string before;
  if (readFile(target, before)) writeFile(previousVersionPath(target), before);   // one step back, for "undo that"
  if (!writeFile(target, world.dump())) { say_line("I could not write " + target); return 1; }
  say_line("Done. Saved to " + target);
  return 0;
}

int cmdMigrate(const std::string& from, const std::string& to) {
  World world("loaded");
  if (!loadWorld(from, world)) return 1;
  if (!writeFile(to, world.dump())) { say_line("I could not write " + to); return 1; }
  say_line("Wrote " + to + " with " + std::to_string(world.entities().size()) + " parts.");
  return 0;
}


// The whole loop the product runs, without a window: start the local runtime, ask it what the thing is made of, check
// every reference, repair what can be repaired, print the hierarchy a person would recognise, and save the
// understanding as its own document. No stool template is consulted. If the runtime or the weights are not on this
// machine, that is said and nothing is pretended.
void printTree(const nexa::knowledge::PhysicalGraph& g) {
  say_line(g.subject);
  say_line("  " + g.purpose);
  auto children = [&](const std::string& parentId) {
    std::vector<const nexa::knowledge::PhysicalPart*> out;
    for (const auto& p : g.parts) if (p.parent == parentId) out.push_back(&p);
    return out;
  };
  std::function<void(const nexa::knowledge::PhysicalPart&, const std::string&)> printPart =
      [&](const nexa::knowledge::PhysicalPart& p, const std::string& indent) {
        std::string line = indent + p.name;
        if (p.count > 1) line += " x" + std::to_string(p.count);
        if (!p.material.empty()) line += "  (" + p.material + ")";
        say_line(line);
        for (const auto* c : children(p.id)) printPart(*c, indent + "    ");
      };
  for (const auto& sys : g.systems) {
    say_line("  " + sys.name);
    for (const auto& p : g.parts)
      if (p.system == sys.id && (p.parent.empty() || p.parent == sys.id || !g.part(p.parent))) printPart(p, "      ");
  }
  bool orphans = false;
  for (const auto& p : g.parts) if (!g.system(p.system) && p.parent.empty()) { if (!orphans) { say_line("  (no system)"); orphans = true; } printPart(p, "      "); }
  if (!g.relationships.empty()) {
    say_line("");
    say_line("  how it fits together");
    for (const auto& r : g.relationships) {
      const auto* a = g.part(r.from); const auto* b = g.part(r.to);
      say_line("      " + (a ? a->name : r.from) + "  " + std::string(nexa::knowledge::name(r.type)) + "  " + (b ? b->name : r.to));
    }
  }
  if (!g.behaviours.empty()) {
    say_line("");
    say_line("  how it moves");
    for (const auto& b : g.behaviours) {
      const auto* p = g.part(b.part);
      std::string line = "      " + (p ? p->name : b.part) + "  " + std::string(nexa::knowledge::name(b.kind));
      if (!b.driven_by.empty()) { const auto* d = g.part(b.driven_by); line += "  driven by " + (d ? d->name : b.driven_by); }
      say_line(line);
    }
  }
  if (g.cycle) {
    say_line("");
    say_line("  one cycle: " + g.cycle->name);
    for (const auto& st : g.cycle->stages) say_line("      " + st.name);
  }
  if (!g.dimensions.empty()) {
    say_line("");
    say_line("  estimated sizes (a model has measured nothing)");
    for (const auto& d : g.dimensions) {
      const auto* p = g.part(d.part);
      char buf[64]; std::snprintf(buf, sizeof buf, "%g %s", d.value, nexa::knowledge::name(d.unit));
      say_line("      " + (p ? p->name : d.part) + "  " + std::string(nexa::knowledge::name(d.measure)) + "  " + buf + "  [" + nexa::knowledge::name(d.provenance) + "]");
    }
  }
  if (!g.uncertainties.empty()) {
    say_line("");
    say_line("  what NEXA does not know");
    for (const auto& u : g.uncertainties) say_line("      " + u);
  }
}

int cmdUnderstand(const std::string& sentence, const std::string& outPath) {
  using namespace nexa::models;
  LlamaCppConfig cfg = LlamaCppConfig::resolve(g_exe_dir);   // nexa-model.json beside the executable; logs under <repo>/logs
  LlamaCppProcess runtime(cfg);
  const ModelIdentity id = identify(cfg.model_gguf, cfg.server_exe);
  say_line("Model: " + id.weights_file + " (" + id.licence + ") " + id.weights_fingerprint);

  auto client = std::make_shared<LlamaCppClient>(cfg);
  // one log folder (owner rule 2026-09-27): the runtime's own output and this run's raw transcripts, always recorded
  const std::filesystem::path runDir = nexa::foundation::logDir("runs", g_exe_dir) / nexa::foundation::runStamp();
  const std::string transcripts = (runDir / "transcripts").string();
  client->setTranscriptDir(transcripts);
  // N10: the runtime starts on the first question the answer cache cannot answer, not before (a remembered run never loads it)
  auto startRuntime = [&](std::string& error) {
    if (runtime.running()) return true;
    say_line("Starting the local model (" + cfg.model_gguf.filename().string() + ") ...");
    const ModelError started = runtime.start();
    if (!started.ok()) error = started.detail;
    return started.ok();
  };
  nexa::foundation::Logger::instance().beginRun(runDir / "nexa-run.txt");   // this run's own log, beside its transcripts
  say_line("Logs: this run       -> " + (runDir / "nexa-run.txt").string());
  say_line("Logs: model runtime -> " + (cfg.log_dir / "nexa-llama-server.log").string());
  say_line("Logs: transcripts   -> " + client->transcriptDirectory() + (std::getenv("NEXA_MODEL_TRANSCRIPT") ? " (NEXA_MODEL_TRANSCRIPT)" : ""));
  // The knowledge store (N4): NEXA_KNOWLEDGE_PACK (a versioned pack or a directory of packs), else the older one-document
  // NEXA_KNOWLEDGE_FILE, else none. A configured store that cannot be read stays configured, so the understanding
  // records an honest coverage failure rather than silence.
  std::shared_ptr<nexa::knowledge::IKnowledgeSource> source;
  // N7A.4: NEXA ships its own candidate pack and uses it. The pack proposes and can raise no expectation (N7A.2R), so
  // switching it on cannot make a gate pass; it only stops the model answering unaided. NEXA_KNOWLEDGE_PACK overrides
  // the shipped one, and NEXA_KNOWLEDGE_PACK=none turns knowledge off entirely for a comparison run.
  const nexa::knowledge::PackChoice packChoice = knowledgePack();
  const bool off = packChoice.basis == nexa::knowledge::PackChoice::Basis::SwitchedOff;
  std::shared_ptr<nexa::knowledge::KnowledgePackSource> pack;
  if (!packChoice.path.empty()) pack = std::make_shared<nexa::knowledge::KnowledgePackSource>(packChoice.path);
  const std::string packLine = "Knowledge: " + nexa::knowledge::describePackChoice(packChoice, pack.get());
  if (pack && pack->available()) say_line(packLine);
  else if (pack) say_line(packLine + "; this run will record an honest coverage failure");
  else say_line(packLine + "; this run answers unaided");
  source = pack;
  if (!source && !off) if (const char* kf = std::getenv("NEXA_KNOWLEDGE_FILE")) if (*kf) {
    auto file = std::make_shared<nexa::knowledge::FileKnowledgeSource>(kf);
    if (file->loaded()) say_line("Knowledge: " + file->name() + " (" + file->licence() + "), " + std::to_string(file->entries()) + " entries");
    else say_line("Knowledge: " + file->problem() + "; this run will record an honest coverage failure");
    source = file;
  }
  const std::string sourceName = source ? source->name() : std::string("none");
  auto cached = std::make_shared<nexa::application::CachedModel>(client,
      nexa::application::answerCacheConfig(g_exe_dir, id.weights_file + ":" + std::to_string(id.weights_bytes), sourceName, transcripts), startRuntime);
  say_line(std::string("Answer cache: ") + (cached->config().enabled ? cached->config().dir.string() : std::string("off")));
  nexa::application::NexaApplication app(cached, {}, source);
  // NEXA's own name at the start is how the person speaks to it, not part of the thing asked for (2026-10-23 14:19)
  auto result = app.understand(nexa::application::withoutAddress(sentence), [](const nexa::application::Progress& p) {
    char buf[32]; std::snprintf(buf, sizeof buf, "[%5.0fs] ", p.seconds);
    say_line(buf + p.note);
  });
  result.model_identity = id.toJson();
  say_line("Answers: " + std::to_string(cached->hits()) + " from the cache, " + std::to_string(cached->misses()) + " from the model; the model runtime "
           + (cached->runtimeStarted() ? "was started" : "was not started"));
  say_line("Answer cache: " + cached->stats().line());
  if (!result.ok) { say_line(result.detail); return 2; }

  say_line("");
  printTree(result.validated.graph);
  say_line("");
  say_line("Assessment:");
  for (int i = 0; i < nexa::knowledge::kDimensions; ++i) {
    const auto dim = static_cast<nexa::knowledge::Dimension>(i);
    say_line(std::string("  ") + nexa::knowledge::name(dim) + ": " + nexa::knowledge::name(result.validated.assessment.of(dim)));
  }
  say_line(std::string("  generation_status: ") + nexa::knowledge::name(result.validated.assessment.generation_status));
  if (result.validated.assessment.degraded) say_line("  degraded: information was removed to make the rest hold together");
  if (result.repair_attempts) say_line("  repairs: " + std::to_string(result.field_repairs) + " by field, " + std::to_string(result.section_reasks) + " bounded questions asked again");
  for (const auto& d : result.validated.diagnostics) say_line("  " + d.code + " [" + nexa::knowledge::name(d.dimension) + "]: " + d.detail);
  for (const auto& x : result.validated.removed_information) say_line("  removed: " + x);
  { char buf[96]; std::snprintf(buf, sizeof buf, "First response %.0f s, outline %.0f s, total %.0f s", result.seconds_to_first_response, result.seconds_to_outline, result.seconds_total); say_line(buf); }
  say_line("Knowledge source: " + result.knowledge_source + " (" + std::to_string(result.knowledge_claims) + " candidates, " + std::to_string(result.retrieved_kept) + " kept with provenance)");
  if (result.evidence.is_object()) {
    say_line("  evidence: store " + result.evidence.value("store", std::string("none")) + (result.evidence.value("store_available", false) ? ", available" : ", not available")
        + ", kept " + std::to_string(result.evidence.value("kept", 0)) + ", dropped " + std::to_string(result.evidence.contains("dropped") ? result.evidence["dropped"].size() : 0)
        + ", conflicts " + std::to_string(result.evidence.contains("conflicts") ? result.evidence["conflicts"].size() : 0));
    const std::string why = result.evidence.value("unchecked_reason", std::string());
    if (!why.empty()) say_line("  nothing external could be checked: " + why);
    if (result.evidence.contains("external_components")) { std::string list; for (const auto& c : result.evidence["external_components"]) { if (!list.empty()) list += ", "; list += c.get<std::string>(); } if (!list.empty()) say_line("  the store lets NEXA expect these parts: " + list); }
  }
  say_line("Derived by NEXA from the parts' roles and names: " + std::to_string(result.derived_relations) + " relation(s), marked 'derived'");
  say_line("Capability requirements derived from the structure (" + std::to_string(result.capability_requirements.size()) + ", typed and versioned; never authored by the model):");
  for (const auto& req : result.capability_requirements) say_line("  " + req.value("id", std::string()) + (req.value("hard", true) ? "" : " (soft)") + " - " + req.value("because", std::string()));
  if (!result.validated.graph.ignored_operations.empty()) { std::string list; for (const auto& o : result.validated.graph.ignored_operations) { if (!list.empty()) list += ", "; list += o; } say_line("  the model offered build operations (" + list + "); ignored"); }
  say_line("Concept structure - geometry not yet constructed.");
  if (!outPath.empty()) {
    if (nexa::application::NexaApplication::save(result, outPath)) say_line("Saved: " + outPath);
    else { say_line("Could not save to " + outPath); nexa::foundation::Logger::instance().endRun(); return 1; }
  }
  nexa::foundation::Logger::instance().endRun();
  return 0;
}

// A saved understanding becomes a coarse world: every part a primitive placed by hierarchy and relationships, every
// motion a behaviour, the cycle a timeline. Nothing here needs a model; it is the same plan the Studio builds.
int buildLoaded(nexa::application::UnderstandingResult& u, const std::string& understandingPath, const std::string& outPath) {
  // N7A.4: fill what the chosen capability needs, from the strongest evidence there is, then plan the completed
  // understanding. The candidates come from the shipped pack when one is configured; without it, whatever the model
  // itself said is still recovered.
  std::vector<nexa::knowledge::KnowledgeClaim> candidates;
  { const nexa::knowledge::PackChoice packChoice = knowledgePack();
    if (packChoice.path.empty()) say_line("Knowledge: " + nexa::knowledge::describePackChoice(packChoice, nullptr) + "; completion will have no retrieved candidates.");
    else { nexa::knowledge::KnowledgePackSource src(packChoice.path);
           candidates = src.lookup(u.anchor.head.empty() ? u.validated.graph.requested_subject : u.anchor.head, u.validated.graph.source_prompt);
           if (src.available()) say_line("Knowledge: " + nexa::knowledge::describePackChoice(packChoice, &src) + ", offering " + std::to_string(candidates.size()) + " candidates for this thing");
           else say_line("Knowledge: " + nexa::knowledge::describePackChoice(packChoice, &src) + "; completion will have no retrieved candidates."); } }
  nexa::application::CompletionReport completion;
  nexa::application::PlanOutcome outcome =
      compose().planning.planWithCompletion(u.validated, candidates, nexa::planning::vocabulary::wordsOf(u.validated.graph.source_prompt.empty() ? u.validated.graph.requested_subject : u.validated.graph.source_prompt), completion);
  for (const auto& l : outcome.explanation()) say_line(l);
  if (!completion.outcomes.empty()) {
    say_line("completion: " + std::to_string(completion.added) + " filled from the request, the answer or a source; "
        + std::to_string(completion.assumed) + " assumed by the capability; " + std::to_string(completion.unresolved) + " left open");
    for (const auto& o : completion.outcomes) say_line("  " + o.slot_id + ": " + o.how);
  }
  const auto admission = nexa::application::admitConstruction(u.validated, outcome);
  nexa::application::NexaApplication::recordSelection(u, outcome);
  say_line("construction gate (" + outcome.gate.scope + "): " + (outcome.gate.passed ? "PASSED" : "NOT PASSED"));
  for (const auto& p : outcome.gate.present) say_line("  present: " + p);
  for (const auto& m : outcome.gate.missing) say_line("  missing: " + m);
  // the DESIGN verdict beside the EVIDENCE verdict, on every run - a refused one most of all, because that is when the
  // difference between "nobody said it" and "the design does not work" is the thing a person needs to know
  for (const auto& d : outcome.design.decisions) {
    std::string alts; for (const auto& a : d.alternatives) { if (!alts.empty()) alts += ", "; alts += a; }
    say_line("Design decision: " + d.decision + " - " + d.provider_id + "/" + d.provider_version + ", revision " + std::to_string(d.generation_revision)
        + (alts.empty() ? "" : "; alternatives: " + alts));
  }
  if (!outcome.design.empty()) {
    const auto& f = outcome.feasibility;
    say_line(std::string("Provisional design: ") + (f.holds_under_decisions ? "holds" : "does NOT hold") + " under " + std::to_string(f.depends_on_decisions.size())
        + " provider decision(s) and " + std::to_string(f.depends_on_assumptions.size()) + " provider assumption(s). This is not evidence-backed constructability: the evidence gate is "
        + (outcome.gate.passed ? "passed" : "NOT passed") + ".");
    for (const auto& x : f.satisfied_under_decisions) say_line("  true only under the provider's choices: " + x);
    for (const auto& x : f.unresolved) say_line("  open even under the provider's choices: " + x);
  }
  say_line(nexa::application::NexaApplication::statusLine(u));
  // what NEXA asks, the same questions the Studio's card shows (OPEN-QUESTIONS-INTERFACE-v2): each with the sentence that settles it
  for (const auto& q : nexa::application::openQuestions(u.validated, outcome, admission))
    say_line("NEXA asks: " + q.ask + (q.example.empty() ? std::string(" (one sentence cannot settle this yet)") : " Say: " + q.example));
  // the selection and the coverage it settles, kept beside the world (the understanding file itself is not rewritten)
  writeFile(outPath + ".selection.json", Json{{"understanding", understandingPath}, {"capability_requirements", u.capability_requirements}, {"capability_selection", u.capability_selection},
                                              {"unsupported_requirements", u.validated.unsupported_requirements}, {"assessment", u.validated.assessment.toJson()}, {"admission", admission.toJson()}}.dump(1));
  say_line("capability_coverage: " + std::string(nexa::knowledge::name(u.validated.assessment.of(nexa::knowledge::Dimension::CapabilityCoverage))) + " (settled by the registry's selection; recorded in " + outPath + ".selection.json)");
  // N5: the universal plan the providers read, and its mechanism translation when anything moves or is jointed, kept beside the world
  writeFile(outPath + ".system.json", outcome.system.toJson().dump(1));
  say_line("physical system plan " + outcome.system.schema + ": " + std::to_string(outcome.system.parts.size()) + " parts, " + std::to_string(outcome.system.assemblies.size()) + " assemblies, "
      + std::to_string(outcome.system.interfaces.size()) + " interfaces; containment " + std::to_string(outcome.system.containment.edges.size()) + ", support " + std::to_string(outcome.system.support.edges.size())
      + ", flow " + std::to_string(outcome.system.flow.edges.size()) + ", kinematic " + std::to_string(outcome.system.kinematic.edges.size()) + " edges; " + std::to_string(outcome.system.spatial_constraints.size())
      + " spatial constraints, " + std::to_string(outcome.system.state_variables.size()) + " state variables, " + std::to_string(outcome.system.unresolved.size()) + " unresolved -> " + outPath + ".system.json");
  for (const auto& q : outcome.system.unresolved) say_line("  unresolved: " + q);
  if (outcome.plan.solver_report.is_object() && outcome.plan.solver_report.contains("constraints")) {
    int hardN = 0, softN = 0, unsat = 0; for (const auto& c : outcome.plan.solver_report["constraints"]) { (c.value("hard", true) ? hardN : softN)++; if (!c.value("satisfied", false)) ++unsat; }
    say_line("solver: " + std::to_string(hardN) + " hard and " + std::to_string(softN) + " soft constraints, " + std::to_string(unsat) + " unsatisfied (soft only), " + std::to_string(outcome.plan.solver_report.value("iterations", 0)) + " round(s), "
        + (outcome.plan.solver_report.value("complete", true) ? "complete" : "INCOMPLETE") + "; trade-offs " + std::to_string(outcome.plan.solver_report["trade_offs"].size()));
    for (const auto& c : outcome.plan.solver_report["constraints"]) say_line(std::string("  ") + (c.value("satisfied", false) ? "ok   " : "FAIL ") + (c.value("hard", true) ? "hard " : "soft ") + c.value("name", std::string()) + ": " + c.value("explanation", std::string()) + (c.value("repair", std::string()).empty() ? "" : " [repaired: " + c.value("repair", std::string()) + "]"));
  }
  const auto mechanism = nexa::creation::mechanism::planMechanism(outcome.system);
  if (mechanism.hasMechanism()) {
    writeFile(outPath + ".mechanism.json", mechanism.toJson().dump(1));
    say_line("mechanism plan: " + std::to_string(mechanism.links.size()) + " links, " + std::to_string(mechanism.joints.size()) + " joints, " + std::to_string(mechanism.drivers.size()) + " drivers -> " + outPath + ".mechanism.json (no capability builds it yet)");
  }
  if (!admission.accepted) { say_line(admission.message()); return 1; }
  for (const auto& n : admission.notes) say_line(n);   // built, with something the person must hear (what was left out)
  const auto& plan = outcome.plan;
  LogSink sink;
  nexa::creation::UserEdits none;
  nexa::creation::SynthesisState state;
  nexa::creation::Synthesiser synth(plan, sink, none);
  for (const auto& o : synth.runAll(state))
    if (!o.ok) { say_line("Building stopped at the " + std::string(nexa::creation::stageName(o.stage)) + " step: " + o.detail); return 1; }
  if (!writeFile(outPath, sink.world.dump())) { say_line("I could not write " + outPath); return 1; }
  // the understanding this world was built from - after NEXA's own reasoning and completion - beside it, so a world is
  // always judged against what it was made of (2026-10-02: the world evaluator was given the file from before NEXA had
  // corrected the floor order, and found the order "not honoured")
  if (nexa::application::NexaApplication::save(u, outPath + ".understanding.json")) say_line("Built from: " + outPath + ".understanding.json");
  printTree(sink.world, nexa::foundation::kNoId, "");
  for (const auto& a : plan.assumptions) say_line("Assumed: " + a);
  for (const auto& l : plan.limitations) say_line("Not done: " + l);
  say_line("Built " + std::to_string(sink.world.entities().size()) + " entities from the understanding, " + std::to_string(sink.world.behaviours().size()) + " behaviours. Saved to " + outPath);
  say_line(std::string("Construction ") + nexa::planning::ProviderSelection::name(outcome.construction.kind) + " by " + outcome.construction.provider_id
      + (outcome.construction.kind == nexa::planning::ProviderSelection::Kind::Partial ? " - " + outcome.construction.degraded_output_kind : std::string()) + ". Nothing measured.");
  // what NEXA assumed and why, point-wise, the same account the Studio gives (owner's process of 2026-10-22)
  if (const std::string account = nexa::application::assumptionsAccount(u.validated.graph, plan.assumed, nexa::application::builtSizesOf(plan)); !account.empty()) say_line(account);
  return 0;
}

int cmdBuild(const std::string& understandingPath, const std::string& outPath) {
  nexa::application::NexaApplication app(nullptr);
  nexa::application::UnderstandingResult u;
  if (!app.load(understandingPath, u)) { say_line("That is not an understanding NEXA can read: " + understandingPath); return 1; }
  return buildLoaded(u, understandingPath, outPath);
}

// An ordinary sentence changes what is KNOWN, with the person recorded as its source, and the thing is planned again
// from the changed understanding (vertical slice, 2026-09-25). Nothing is patched on a world: the world that follows,
// when one is asked for, is whatever the amended understanding now builds - or the refusal it now earns. The amended
// understanding is saved as its own file; the original is not rewritten.
// How the loaded understanding builds today, read from its plan: the sizes a relative change starts from when the
// understanding holds none, and what an answer about a part's size says (2026-10-02, the Studio does the same with the
// plan it built). Planned on a copy, with the same knowledge the build uses, so nothing loaded changes here.
/** The plan NEXA builds from `u`, completing `u` itself as the Studio does: what completion and NEXA's own reasoning
 *  add (the staircase it works out and joins to the floors) stays in `u`, so the understanding a plan is judged against
 *  is the one it was made from. */
/** How this process plans an understanding: knowledge looked up by the request's anchor, then planned with completion.
 *  Handed to the shared change path (nexa::revision) as a function, so the CLI plans exactly as it always did. */
nexa::revision::Planner plannerFor(const nexa::application::UnderstandingResult& u) {
  const std::string head = u.anchor.head.empty() ? u.validated.graph.requested_subject : u.anchor.head;
  return [head](nexa::knowledge::ValidatedPhysicalGraph& v, int revision) {
    std::vector<nexa::knowledge::KnowledgeClaim> candidates;
    { const nexa::knowledge::PackChoice packChoice = knowledgePack();
      if (!packChoice.path.empty()) {
        nexa::knowledge::KnowledgePackSource src(packChoice.path);
        candidates = src.lookup(head, v.graph.source_prompt);
      } }
    nexa::application::CompletionReport completion;
    return compose().planning.planWithCompletion(v, candidates, nexa::planning::vocabulary::wordsOf(v.graph.source_prompt.empty() ? v.graph.requested_subject : v.graph.source_prompt), completion, revision);
  };
}
nexa::application::PlanOutcome planCompleting(nexa::application::UnderstandingResult& u, int revision = 1) { return plannerFor(u)(u.validated, revision); }
/** The plan NEXA would build from this understanding now, on a copy: nothing loaded changes. */
nexa::application::PlanOutcome planFor(const nexa::application::UnderstandingResult& loaded, int revision = 1) {
  nexa::application::UnderstandingResult u = loaded;
  return planCompleting(u, revision);
}
nexa::application::BuiltSizes builtSizesFor(const nexa::application::UnderstandingResult& loaded) {
  const nexa::application::PlanOutcome outcome = planFor(loaded);
  return outcome.ok ? nexa::application::builtSizesOf(outcome.plan) : nexa::application::BuiltSizes{};
}

int cmdAmend(const std::string& understandingPath, const std::string& sentence, const std::string& outPath, const std::string& worldPath) {
  nexa::application::NexaApplication app(nullptr);
  nexa::application::UnderstandingResult u;
  if (!app.load(understandingPath, u)) { say_line("That is not an understanding NEXA can read: " + understandingPath); return 1; }
  const nexa::application::PlanOutcome planBefore = planFor(u);
  const nexa::application::BuiltSizes built = planBefore.ok ? nexa::application::builtSizesOf(planBefore.plan) : nexa::application::BuiltSizes{};
  const auto a = nexa::application::amendUnderstanding(u.validated.graph, sentence, &built);
  // a question or a part's name is answered, and nothing changes (exit 3: answered, not applied, not refused)
  if (!a.answer.empty()) { say_line(a.answer); return 3; }
  if (!a.understood || !a.applied) { say_line((a.problem.empty() ? std::string("I could not change that") : a.problem) + "."); return 2; }
  for (const auto& l : a.explanation) say_line(l);
  say_line("NEXA plans the thing again from this.");
  // a size is a number in metres; an addition, a count, a place or what a part is are not (2026-10-02: "chimney.count = 0 m")
  const bool aSize = a.measure == "length" || a.measure == "width" || a.measure == "height" || a.measure == "diameter" || a.measure == "thickness" || a.measure == "radius";
  if (aSize) say_line("  " + a.part_id + "." + a.measure + " = " + std::to_string(a.value_m) + " m, provenance " + a.provenance);
  else say_line("  " + a.part_id + ": " + a.measure + (a.relation.empty() ? std::string() : " (" + a.relation + ")") + ", provenance " + a.provenance);
  {
    const auto before = u.validated;
    u.validated = nexa::application::WorldPlanningService::revalidate(before);
    if (before.assessment.degraded) u.validated.markDegraded(before.original_diagnostics, before.removed_information);
  }
  u.narrative.push_back("amended: " + sentence);
  // N8 step 1: the difference the sentence makes to what is built, before anything is built
  if (planBefore.ok) {
    const nexa::application::PlanOutcome planAfter = planFor(u, 2);
    if (planAfter.ok) {
      say_line(nexa::creation::impactOf(nexa::creation::diffPlans(planBefore.plan, planAfter.plan), planBefore.plan, planAfter.plan).words());
      // what the change leaves the thing without, the same words the Studio and `converse` say (2026-10-23)
      if (const std::string lost = nexa::revision::lostNeedsWords(planBefore.plan, planAfter.plan, nexa::application::amendment_detail::thingWord(u.validated.graph)); !lost.empty()) say_line(lost);
    }
  }
  for (const auto& d : u.validated.diagnostics) say_line("  " + d.code + " [" + nexa::knowledge::name(d.dimension) + "]: " + d.detail);
  if (!nexa::application::NexaApplication::save(u, outPath)) { say_line("Could not save to " + outPath); return 1; }
  say_line("Saved the amended understanding: " + outPath);
  if (worldPath.empty()) return 0;
  return buildLoaded(u, outPath, worldPath);
}

// N8 step 3: a whole conversation on ONE standing home, in one process, the way the Studio holds it: the home is built
// once, every sentence that changes it reaches it as the difference between plans, and "take that back" / "put that
// back" undo or redo that change's transactions as one through the world's own log - so the world after taking a change
// back has the content hash it had before it, ids included. Each turn prints one line and the whole record is written
// to <out-dir>/converse.json (what was said, applied or not, the reply, the world's hash and size, the diff's counts).
int cmdConverse(const std::string& understandingPath, const std::string& outDir, const std::vector<std::string>& sentences) {
  using nexa::application::UnderstandingResult;
  nexa::application::NexaApplication app(nullptr);
  UnderstandingResult u;
  if (!app.load(understandingPath, u)) { say_line("That is not an understanding NEXA can read: " + understandingPath); return 1; }
  std::error_code ec; std::filesystem::create_directories(outDir, ec);
  int revision = 1;
  nexa::application::PlanOutcome first = planCompleting(u, revision);
  nexa::application::NexaApplication::recordSelection(u, first);
  const auto admitted = nexa::application::admitConstruction(u.validated, first);
  if (!first.ok || !admitted.accepted) { say_line(first.ok ? admitted.message() : "No plan: " + first.detail); return 1; }
  // proposals (2026-10-30, the owner's budget-aware design and the ruling of 20:30): every design - the first one too - is
  // priced and proposed, and built only on "approve"; the same functions as the Studio's. A scripted run about the change
  // path itself sets NEXA_APPROVE_EVERY_PROPOSAL=1: the first design is built at once and every change as said, as before
  const char* everyEnv = std::getenv("NEXA_APPROVE_EVERY_PROPOSAL");
  const bool approveEvery = everyEnv && std::string(everyEnv) == "1";
  LogSink sink; nexa::creation::UserEdits none; nexa::creation::SynthesisState state;
  nexa::application::RevisionHistory<nexa::creation::SynthesisState> revisions;
  // a design built for real, and made the active one: the first revision of the history
  auto buildFirst = [&](const UnderstandingResult& understood, const nexa::planning::CreationPlan& plan) -> bool {
    state = {};
    nexa::creation::Synthesiser synth(plan, sink, none);
    for (const auto& o : synth.runAll(state)) if (!o.ok) { say_line("Building stopped at the " + std::string(nexa::creation::stageName(o.stage)) + " step: " + o.detail); return false; }
    revisions.start({"", understood, plan, state, {}, sink.log.newest()});
    return true;
  };
  if (approveEvery && !buildFirst(u, first.plan)) return 1;
  // N8 step 5: the local model, for words the rules do not read - started only when such a sentence comes
  const nexa::models::LlamaCppConfig modelConfig = nexa::models::LlamaCppConfig::resolve(g_exe_dir);
  std::unique_ptr<nexa::models::LlamaCppProcess> modelRuntime;
  std::shared_ptr<nexa::application::CachedModel> modelClient;
  nexa::application::PendingAsk pending;   // ASK-NOT-GUESS: the question NEXA asked last, answered by the next sentence
  nexa::application::PendingAsk assumedLast;   // 2026-10-22: what NEXA assumed in the last change instead of asking
  std::optional<nexa::revision::Proposal> open;
  std::uint64_t nextProposalId = 1;
  const nexa::revision::Proposal* turnProposal = nullptr;   // the proposal this turn made, changed, approved or dropped
  // the learned decider's parameters, when the machine has them; the record of every add with what followed (4b)
  nexa::application::AskDecider::instance().load(nexa::application::AskDecider::defaultParameters(g_exe_dir));
  const std::string learningRecord = nexa::application::AskDecider::defaultRecord(g_exe_dir).string();
  struct AddSeen { std::string sentence; nexa::application::AddReading reading; nexa::application::Decision decided; bool settled = false; };
  std::vector<AddSeen> adds;
  // phrases a person taught ("take back means undo"), kept on this machine; a script's run neither reads nor writes them
  nexa::application::TaughtWords taught;
  const std::filesystem::path taughtFile = nexa::application::TaughtWords::defaultFile(g_exe_dir);
  if (!nexa::application::AskDecider::recordingOff()) taught.load(taughtFile);
  std::string readNote;   // "Read as ..." when the sentence read is not the one said (2026-10-19)
  bool pricedAnswer = false;   // this turn's answer prices the design again (checkpoint E: where it is built was said)
  auto recordAdd = [&](AddSeen& seen, nexa::application::Decision outcome, const std::string& followed) {
    if (seen.settled) return; seen.settled = true;
    if (nexa::application::AskDecider::recordingOff()) return;   // a script's run is not a person's
    nexa::learning::Examples::appendLine(learningRecord, nexa::application::AskDecider::exampleOf(seen.reading, outcome, "nexa converse " + nexa::foundation::runStamp(), seen.sentence + " -> " + followed));
  };
  Json record = Json::array();
  // The outcome contract (2026-10-28): every turn's reply is Requested / Assumed / Verified / Now, composed from what the
  // turn's path produced and what the world shows - the one function the Studio calls too (nexa/revision/
  // outcome_contract.hpp). What stands is fingerprinted before each turn; the record keeps the whole contract; one line
  // per turn goes to the ledger under logs/outcomes, with the six measures beside it.
  nexa::revision::OutcomeLedger ledger("cli", std::filesystem::path(), g_exe_dir);
  nexa::revision::OutcomeContract last;
  nexa::application::brief::ReplyPart briefPart;   // G1: filled before the first build's reply (below)
  using Kind = nexa::revision::OutcomeContract::Result;
  nexa::planning::CreationPlan planBefore; nexa::revision::Fingerprints fpBefore; std::vector<nexa::revision::StatedFact> statedBefore;
  std::chrono::steady_clock::time_point turnStart = std::chrono::steady_clock::now();
  std::map<std::size_t, std::uint64_t> hashAtRevision; hashAtRevision[0] = sink.world.contentHash();
  auto turnBegin = [&]() {
    const auto& now = revisions.current();
    planBefore = now.plan; fpBefore = nexa::revision::fingerprintsOf(sink.world, now.built); statedBefore = nexa::revision::statedFactsOf(now.understanding.validated.graph);
    turnStart = std::chrono::steady_clock::now();
    turnProposal = nullptr;
  };
  auto finish = [&](std::size_t turn, const std::string& said, Kind kind, const std::string& oldReply, const nexa::application::Amendment* a, const nexa::revision::ChangeOutcome* change,
                    const nexa::application::PendingAsk* chose, const nexa::application::PendingAsk* asked, std::uint64_t hashExpected) {
    const auto& now = revisions.current();
    nexa::revision::OutcomeInputs in;
    std::string note = readNote; while (!note.empty() && note.back() == ' ') note.pop_back();
    in.said = said; in.read_note = note; in.old_reply = oldReply; in.result = kind;
    in.graph = &now.understanding.validated.graph; in.gate = &now.understanding.construction_gate; in.assessment = &now.understanding.validated.assessment;
    in.plan_before = &planBefore; in.plan = &now.plan; in.amendment = a; in.change = change; in.chose = chose; in.asked = asked;
    in.limitations = now.plan.limitations; if (change) in.notes = change->admission.notes;
    in.world = &sink.world; in.built = &now.built; in.before = fpBefore; in.after = nexa::revision::fingerprintsOf(sink.world, now.built);
    in.stated_before = statedBefore; in.built_sizes = nexa::application::builtSizesOf(now.plan); in.hash_expected = hashExpected;
    in.seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - turnStart).count();
    if (kind == Kind::Built || kind == Kind::NotBuilt) { in.brief_lines = briefPart.lines; in.brief_unread = briefPart.unread; in.brief_site_m = briefPart.site_m; }
    // the budget-aware design (2026-10-30): the proposal of this turn, what the design built costs, the version standing
    in.proposal = turnProposal;
    in.estimate_context = estimateContextFor(now.understanding.validated.graph);
    in.design_version = now.version;
    if (kind == Kind::Built || kind == Kind::Dropped || (kind == Kind::Answered && pricedAnswer)) in.estimate = nexa::revision::estimateCost(now.plan, ratesForThisRun(), in.estimate_context);
    pricedAnswer = false;
    last = nexa::revision::composeOutcome(in);
    ledger.append(last);
    const bool applied = last.applied();
    const std::uint64_t hash = sink.world.contentHash();
    Json r{{"turn", turn}, {"say", said}, {"applied", applied}, {"reply", last.reply()}, {"hash", std::to_string(hash)}, {"pieces", sink.world.entities().size()}, {"outcome", last.toJson()}, {"version", now.version}};
    if (turnProposal)
      r["proposal"] = Json{{"id", turnProposal->id}, {"status", nexa::revision::name(turnProposal->status)}, {"base_version", turnProposal->base_version},
                           {"added", turnProposal->diff.added.size()}, {"changed", turnProposal->diff.changed.size()}, {"removed", turnProposal->diff.removed.size()},
                           {"before", turnProposal->before.toJson()}, {"after", turnProposal->after.toJson()}};
    if (change && change->applied()) { const auto& d = change->regeneration.diff; r["diff"] = Json{{"changed", d.changed.size()}, {"added", d.added.size()}, {"removed", d.removed.size()}, {"unchanged", d.unchanged.size()}}; }
    record.push_back(r);
    say_line("TURN " + std::to_string(turn) + (applied ? " applied" : " not applied") + " | hash " + std::to_string(hash) + " | " + std::to_string(sink.world.entities().size()) + " pieces | " + last.reply());
  };
  // G1 (2026-10-29): the brief's part of the first build's reply, read with the shipped vocabulary and the words learned
  // on this machine - the one function the Studio calls too (nexa/application/brief_reply.hpp)
  {
    const BriefWords& w = briefWordsForThisRun();   // the same words the planning service read the brief with (2026-10-30)
    briefPart = nexa::application::brief::replyPart(u.validated.graph, w.vocab, w.words);
  }
  std::size_t startAt = 0;   // the first sentence the conversation on an approved design reads
  if (approveEvery) {   // the first build's contract: what was asked, what NEXA assumed with its level, what stands verified, what stands;
      // the older account (owner's process of 2026-10-22) is its detail and is kept beside the record
    turnBegin();
    const std::string account = nexa::application::assumptionsAccount(u.validated.graph, first.plan.assumed, nexa::application::builtSizesOf(first.plan));
    finish(0, "(built)", Kind::Built, "Built " + std::to_string(sink.world.entities().size()) + " pieces." + (account.empty() ? std::string() : "\n" + account), nullptr, nullptr, nullptr, nullptr, 0);
    const auto points = nexa::application::assumptionsOf(u.validated.graph, first.plan.assumed, nexa::application::builtSizesOf(first.plan));
    Json assumed = Json::array(); for (const auto& p : points) assumed.push_back(p.line());
    record.back()["assumed"] = assumed;
  } else {
    // The first design is a PROPOSAL (2026-10-30, checkpoint C of the owner's ruling): planned and admitted above, built
    // apart from the world for its checks, priced, and NOT built; the world stays empty. Words change it (planned and
    // checked again), "approve" builds it and makes it the active design, "reject" drops it - the Studio's functions.
    nexa::revision::EstimateContext ctx0 = estimateContextFor(u.validated.graph);   // priced again when the place is said (checkpoint E)
    const nexa::creation::SynthesisState emptyState;
    const nexa::revision::Fingerprints nothingBuilt = nexa::revision::fingerprintsOf(sink.world, emptyState);
    auto composeDesign = [&](std::size_t turn, const std::string& said, Kind kind, const std::string& oldReply) {
      nexa::revision::OutcomeInputs in;
      in.said = said; in.old_reply = oldReply; in.result = kind;
      if (open) {
        in.proposal = &*open;
        in.graph = &open->proposed.validated.graph; in.gate = &open->proposed.construction_gate; in.assessment = &open->proposed.validated.assessment;
        in.plan = &open->plan; in.built_sizes = nexa::application::builtSizesOf(open->plan); in.limitations = open->plan.limitations;
        if (open->trial) { in.world = &open->trial->world; in.built = &open->trial->state; in.planned_only = true; }
      }
      in.before = nothingBuilt; in.after = nexa::revision::fingerprintsOf(sink.world, emptyState);
      in.brief_lines = briefPart.lines; in.brief_unread = briefPart.unread; in.brief_site_m = briefPart.site_m;
      in.estimate_context = ctx0; in.design_version = 0;
      last = nexa::revision::composeOutcome(in);
      ledger.append(last);
      Json r{{"turn", turn}, {"say", said}, {"applied", false}, {"reply", last.reply()}, {"hash", std::to_string(sink.world.contentHash())}, {"pieces", sink.world.entities().size()}, {"outcome", last.toJson()}, {"version", 0}};
      if (open) r["proposal"] = Json{{"id", open->id}, {"status", nexa::revision::name(open->status)}, {"base_version", open->base_version}, {"new_design", true},
                                     {"planned_pieces", open->trial ? open->trial->state.ids.size() : 0}, {"after", open->after.toJson()}};
      record.push_back(r);
      say_line("TURN " + std::to_string(turn) + " not applied | hash " + std::to_string(sink.world.contentHash()) + " | " + std::to_string(sink.world.entities().size()) + " pieces | " + last.reply());
    };
    {
      const nexa::revision::ProposeOutcome made = nexa::revision::proposeDesign(u.validated.graph.source_prompt, u, first, admitted, revisions, sink.world.contentHash(),
                                                                                nullptr, nullptr, nextProposalId, ratesForThisRun(), ctx0);
      if (made.result != nexa::revision::ProposeOutcome::Result::Proposed) { say_line(made.reply); return 1; }
      ++nextProposalId; open = made.proposal;
      composeDesign(0, u.validated.graph.source_prompt, Kind::Proposed, made.reply);
    }
    bool approved = false;
    for (; startAt < sentences.size() && !approved; ++startAt) {
      const std::string s = nexa::application::withoutAddress(sentences[startAt]);
      const std::size_t turn = startAt + 1;
      if (nexa::revision::asksForDetail(s)) {
        const std::string whole = last.explain();
        record.push_back(Json{{"turn", turn}, {"say", s}, {"applied", false}, {"reply", whole}, {"hash", std::to_string(sink.world.contentHash())}, {"pieces", sink.world.entities().size()}});
        say_line("TURN " + std::to_string(turn) + " not applied | hash " + std::to_string(sink.world.contentHash()) + " | " + std::to_string(sink.world.entities().size()) + " pieces | " + whole);
        continue;
      }
      const bool isOpen = open && open->open();
      const nexa::revision::ProposalWord word = isOpen ? nexa::revision::proposalWordOrAssent(s) : nexa::revision::proposalWord(s);
      if (word == nexa::revision::ProposalWord::Reject && isOpen) {
        open->status = nexa::revision::Proposal::Status::Rejected;
        composeDesign(turn, s, Kind::Dropped, "Rejected: \"" + open->sentence() + "\". Nothing was built; nothing stands.");
        continue;
      }
      if ((word == nexa::revision::ProposalWord::Approve || word == nexa::revision::ProposalWord::ApproveOverBudget) && isOpen) {
        const std::string blocked = nexa::revision::approvalBlocked(*open, revisions, sink.world.contentHash(), ctx0, word == nexa::revision::ProposalWord::ApproveOverBudget);
        if (!blocked.empty()) { composeDesign(turn, s, Kind::Refused, blocked); continue; }
        // checked again before anything is built (checkpoint H): the understanding validated anew, the plan still whole
        if (const std::string again = nexa::revision::revalidationBlocked(*open); !again.empty()) {
          open->status = nexa::revision::Proposal::Status::Failed;
          composeDesign(turn, s, Kind::Refused, again);
          continue;
        }
        // built for real from the plan its checks were made on, and made the active design
        if (!buildFirst(open->proposed, open->plan)) { open->status = nexa::revision::Proposal::Status::Failed; composeDesign(turn, s, Kind::Refused, "NEXA could not build it, so nothing was built."); continue; }
        open->status = nexa::revision::Proposal::Status::Approved;
        u = open->proposed;
        hashAtRevision.clear(); hashAtRevision[0] = sink.world.contentHash();
        planBefore = {}; fpBefore = nothingBuilt; statedBefore = {}; turnStart = std::chrono::steady_clock::now();
        turnProposal = &*open;
        finish(turn, s, Kind::Built, "Approved and built " + std::to_string(sink.world.entities().size()) + " pieces.", nullptr, nullptr, nullptr, nullptr, 0);
        turnProposal = nullptr;
        approved = true;
        continue;
      }
      if (word != nexa::revision::ProposalWord::None || !isOpen) {
        composeDesign(turn, s, Kind::Refused, isOpen ? "Say \"approve\", \"reject\", or what to change in the proposal."
                                                     : "Nothing is proposed or built now: the proposal was " + std::string(open ? nexa::revision::name(open->status) : "not made") + ".");
        continue;
      }
      // where it is built, answering NEXA's question (checkpoint E): a sentence that names a listed place and asks for no change
      // sets the place, and the proposal is planned and priced again for it - its rates and its rules; nothing is built
      {
        const nexa::application::BuiltSizes placeSizes = nexa::application::builtSizesOf(open->plan);
        const nexa::knowledge::BriefPlace where = nexa::application::brief::placeAnswer(s, open->proposed.validated.graph, briefWordsForThisRun().vocab, &placeSizes);
        if (!where.empty()) {
          UnderstandingResult placed = open->proposed;
          placed.validated.graph.brief.place = where;
          placed.narrative.push_back("where it is built: " + where.name + " (" + s + ")");
          ctx0 = estimateContextFor(placed.validated.graph);
          nexa::application::PlanOutcome replacedPlan = plannerFor(placed)(placed.validated, ++revision);
          nexa::application::NexaApplication::recordSelection(placed, replacedPlan);
          const auto placedAdmission = nexa::application::admitConstruction(placed.validated, replacedPlan);
          nexa::revision::ProposeOutcome placedMade = nexa::revision::proposeDesign(s, placed, replacedPlan, placedAdmission, revisions, sink.world.contentHash(), &*open, nullptr, nextProposalId, ratesForThisRun(), ctx0);
          if (placedMade.result != nexa::revision::ProposeOutcome::Result::Proposed) { composeDesign(turn, s, Kind::Refused, placedMade.reply + " The proposal before stays open."); continue; }
          // the step it records is the place set, not a design made anew
          nexa::revision::ProposedOperation& step = placedMade.proposal.operations.back();
          step.verb = "set"; step.part = "where it is built"; step.measure = "place"; step.said = s;
          ++nextProposalId; open = placedMade.proposal;
          composeDesign(turn, s, Kind::Proposed, "Where it is built: " + where.name + (where.in.empty() ? std::string() : ", " + where.in) + ". " + placedMade.reply);
          continue;
        }
      }
      // words said to the open design change it: its understanding is amended, planned and checked again; nothing is built
      UnderstandingResult trial = open->proposed;
      const nexa::application::BuiltSizes bs = nexa::application::builtSizesOf(open->plan);
      const nexa::application::Amendment a = nexa::application::amendUnderstanding(trial.validated.graph, s, &bs);
      if (!a.applied) { composeDesign(turn, s, Kind::Refused, !a.answer.empty() ? a.answer : a.problem.empty() ? std::string("I could not change that.") : a.problem); continue; }
      nexa::revision::revalidateAmended(trial.validated);
      trial.narrative.push_back("amended: " + s);
      nexa::application::PlanOutcome replanned = plannerFor(trial)(trial.validated, ++revision);
      nexa::application::NexaApplication::recordSelection(trial, replanned);
      const auto readmitted = nexa::application::admitConstruction(trial.validated, replanned);
      const nexa::revision::ProposeOutcome made = nexa::revision::proposeDesign(s, trial, replanned, readmitted, revisions, sink.world.contentHash(), &*open, &a, nextProposalId, ratesForThisRun(), ctx0);
      if (made.result != nexa::revision::ProposeOutcome::Result::Proposed) { composeDesign(turn, s, Kind::Refused, made.reply + " The proposal before stays open."); continue; }
      ++nextProposalId; open = made.proposal;
      composeDesign(turn, s, Kind::Proposed, made.reply);
    }
    if (!approved) {
      writeFile((std::filesystem::path(outDir) / "converse.json").string(), Json{{"understanding", understandingPath}, {"turns", record}}.dump(1));
      writeFile((std::filesystem::path(outDir) / "converse.world.json").string(), sink.world.dump());
      return 0;
    }
  }
  for (std::size_t i = startAt; i < sentences.size(); ++i) {
    // NEXA's own name at the start is how the person speaks to it (2026-10-23 14:19; the one function the Studio calls too)
    std::string s = nexa::application::withoutAddress(sentences[i]);
    readNote.clear();
    turnBegin();
    // "explain", "I did not understand": the whole account of the last reply; nothing changes
    if (nexa::revision::asksForDetail(s)) {
      const std::string whole = last.explain();
      record.push_back(Json{{"turn", i + 1}, {"say", s}, {"applied", false}, {"reply", whole}, {"hash", std::to_string(sink.world.contentHash())}, {"pieces", sink.world.entities().size()}});
      say_line("TURN " + std::to_string(i + 1) + " not applied | hash " + std::to_string(sink.world.contentHash()) + " | " + std::to_string(sink.world.entities().size()) + " pieces | " + whole);
      continue;
    }
    // a proposal is open (2026-10-30): "approve" (or yes) builds it through the one change path while the version it was
    // priced on still stands, "approve over budget" past the person's budget, "reject" (or no) drops it - read before every
    // other meaning of yes; the same words and checks as the Studio's
    if (!approveEvery) {
      const bool proposalOpen = open && open->open();
      const nexa::revision::ProposalWord word = proposalOpen ? nexa::revision::proposalWordOrAssent(s) : nexa::revision::proposalWord(s);
      if (word != nexa::revision::ProposalWord::None) {
        if (!proposalOpen) { finish(i + 1, s, Kind::Refused, "There is no proposal to approve or reject right now. Say what to change, and NEXA prices it before anything is built.", nullptr, nullptr, nullptr, nullptr, 0); continue; }
        assumedLast = {};
        const std::string thing = nexa::application::amendment_detail::thingWord(revisions.current().understanding.validated.graph);
        const std::uint64_t versionBefore = revisions.current().version;
        turnProposal = &*open;
        if (word == nexa::revision::ProposalWord::Reject) {
          open->status = nexa::revision::Proposal::Status::Rejected;
          finish(i + 1, s, Kind::Dropped, "Rejected: \"" + open->sentence() + "\". Nothing was built; the " + thing + " stands as it was (version " + std::to_string(versionBefore) + ").", nullptr, nullptr, nullptr, nullptr, 0);
          continue;
        }
        const std::string blocked = nexa::revision::approvalBlocked(*open, revisions, sink.world.contentHash(), estimateContextFor(revisions.current().understanding.validated.graph), word == nexa::revision::ProposalWord::ApproveOverBudget);
        if (!blocked.empty()) {
          const bool stale = nexa::revision::isStale(*open, revisions, sink.world.contentHash());
          if (stale) open->status = nexa::revision::Proposal::Status::Stale;
          finish(i + 1, s, stale ? Kind::Dropped : Kind::Refused, blocked, nullptr, nullptr, nullptr, nullptr, 0);
          continue;
        }
        UnderstandingResult approved = open->proposed;
        approved.narrative.push_back("approved: " + open->sentence());
        const nexa::revision::ChangeOutcome change = nexa::revision::changeByDiff(open->sentence(), approved, ++revision, plannerFor(approved), revisions, sink, none);
        if (!change.applied()) {
          open->status = nexa::revision::Proposal::Status::Failed;
          finish(i + 1, s, Kind::Refused, "NEXA could not build it, so nothing was built: " + (change.planRefused() ? change.refusal : change.message) + " The " + thing + " stands as it was (version " + std::to_string(versionBefore) + ").",
                 &open->reading, &change, nullptr, nullptr, 0);
          continue;
        }
        open->status = nexa::revision::Proposal::Status::Approved;
        u = approved;
        hashAtRevision[revisions.cursor()] = sink.world.contentHash();
        finish(i + 1, s, Kind::Changed, change.words + " Approved and built: version " + std::to_string(versionBefore) + " became version " + std::to_string(revisions.current().version) + ".",
               &open->reading, &change, nullptr, nullptr, 0);
        continue;
      }
    }
    // where it is built, said after a design was approved (checkpoint E): a fact about the thing, written into every version
    // and priced again, when the place's rules size nothing that stands differently; when they would, NEXA says so and sets
    // nothing - a standing design is changed only through a proposal the person approves
    if (!approveEvery) {
      const auto& now = revisions.current();
      const nexa::application::BuiltSizes placeSizes = nexa::application::builtSizesOf(now.plan);
      const nexa::knowledge::BriefPlace where = nexa::application::brief::placeAnswer(s, now.understanding.validated.graph, briefWordsForThisRun().vocab, &placeSizes);
      if (!where.empty()) {
        UnderstandingResult placed = now.understanding;
        placed.validated.graph.brief.place = where;
        const nexa::application::PlanOutcome withRules = plannerFor(placed)(placed.validated, revision + 1);
        const std::string named = where.name + (where.in.empty() ? std::string() : ", " + where.in);
        if (!withRules.ok || !nexa::creation::diffPlans(now.plan, withRules.plan).empty()) {
          finish(i + 1, s, Kind::Refused, "Where it is built: " + named + ". Its building rules would change the design that stands, and NEXA changes a standing design only through a proposal; "
                 "the place is not set yet.", nullptr, nullptr, nullptr, nullptr, 0);
          continue;
        }
        revisions.noteOnEvery([&](UnderstandingResult& r) { r.validated.graph.brief.place = where; });
        u.validated.graph.brief.place = where;
        pricedAnswer = true;
        finish(i + 1, s, Kind::Answered, "Where it is built: " + named + ". Nothing in the design changes; it is priced again for that place.", nullptr, nullptr, nullptr, nullptr, 0);
        continue;
      }
    }
    // what NEXA assumed in the last change instead of asking (owner's process of 2026-10-22), changed by these words: the
    // change is taken back and made again with them; "yes" keeps it; anything else is a sentence of its own. With proposals
    // (2026-10-30) the choice was made in a proposal, not built: that proposal is replaced by one made the way they said
    if (assumedLast.open()) {
      const nexa::application::PendingAsk was = assumedLast;
      assumedLast = {};
      if (nexa::application::asking::isAssent(nexa::application::asking::wordsOf(nexa::application::asking::foldWords(s)))) { finish(i + 1, s, Kind::Answered, "Kept as NEXA made it.", nullptr, nullptr, nullptr, nullptr, 0); continue; }
      std::string found;
      const std::string again = nexa::application::answerAsk(was, s, &found);
      if (!again.empty() && !approveEvery && open && open->open()) {
        open->status = nexa::revision::Proposal::Status::Rejected;
        say_line("(\"" + s + "\" read as \"" + again + "\" - " + found + " - in place of the proposal NEXA made for \"" + was.sentence + "\")");
        s = again;
      } else if (!again.empty()) {
        const nexa::application::RevisionMove back = nexa::application::undoRevision(revisions, sink);
        if (back.moved()) {
          u = revisions.current().understanding;
          say_line("(\"" + s + "\" read as \"" + again + "\" - " + found + " - instead of what NEXA assumed for \"" + was.sentence + "\")");
          s = again;
        }
      }
    }
    // ASK-NOT-GUESS: NEXA asked which floor and which side; these words are read as that answer first
    if (pending.open()) {
      std::string found;
      const std::string completed = nexa::application::answerAsk(pending, s, &found);
      const std::string askedFor = pending.sentence;
      pending = {};
      // what followed the question is the example: answered, the ask was right; dropped for another sentence, it was not
      // answered: the ask was right; dropped for another sentence: nothing is known of what the person wanted, so no example
      for (auto& seen : adds) if (seen.sentence == askedFor) { if (completed.empty()) seen.settled = true; else recordAdd(seen, nexa::application::Decision::Ask, "answered"); }
      if (!completed.empty()) { say_line("(\"" + s + "\" read as \"" + completed + "\" - " + found + " - for \"" + askedFor + "\")"); s = completed; }
    }
    // a phrase being taught, a taught phrase, or the instruction inside a longer sentence (2026-10-19, owner's run
    // 18:51) - decided before anything is read, by the one function the Studio also calls
    {
      const auto& now = revisions.current();
      const nexa::application::BuiltSizes built = nexa::application::builtSizesOf(now.plan);
      const nexa::application::SentenceToRead r = nexa::application::sentenceToRead(now.understanding.validated.graph, s, taught, &built);
      if (r.teaching.is_teaching) {
        if (r.teaching.learned && !nexa::application::AskDecider::recordingOff()) taught.save(taughtFile);
        finish(i + 1, s, Kind::Nothing, r.teaching.reply, nullptr, nullptr, nullptr, nullptr, 0);
        record.back()["taught"] = Json{{"phrase", r.teaching.phrase}, {"meaning", r.teaching.meaning}, {"learned", r.teaching.learned}};
        continue;
      }
      if (r.sentence != s) { say_line("(\"" + s + "\" " + r.note + ")"); readNote = r.note + " "; s = r.sentence; }
    }
    // "what would change if ...": answered from a copy; nothing changes (step 4; the same function as the Studio)
    if (const std::string asked = nexa::intent::hypotheticalChange(s); !asked.empty()) {
      const auto& now = revisions.current();
      const nexa::revision::WhatWouldChange w = nexa::revision::whatWouldChange(asked, now.understanding, now.plan, nexa::application::builtSizesOf(now.plan), revision + 1, plannerFor(now.understanding));
      finish(i + 1, s, Kind::Answered, w.reply, nullptr, nullptr, nullptr, nullptr, 0);
      if (w.wouldApply()) record.back()["diff"] = Json{{"changed", w.diff.changed.size()}, {"added", w.diff.added.size()}, {"removed", w.diff.removed.size()}, {"unchanged", w.diff.unchanged.size()}};
      continue;
    }
    const nexa::intent::ModificationIntent intent = nexa::intent::ModificationInterpreter::read(s);
    if (intent.understood && (intent.verb == "undo" || intent.verb == "redo")) {
      // the same function as the Studio's Take back / Put back: the world moves through its own log, all or none
      const bool back = intent.verb == "undo";
      const nexa::application::RevisionMove moved = back ? nexa::application::undoRevision(revisions, sink) : nexa::application::redoRevision(revisions, sink);
      if (moved.moved()) {
        u = revisions.current().understanding; if (back) for (auto& seen : adds) if (seen.sentence == moved.sentence) recordAdd(seen, nexa::application::Decision::Ask, "taken back");
        const auto expected = hashAtRevision.find(revisions.cursor());
        finish(i + 1, s, back ? Kind::TakenBack : Kind::PutBack, back ? nexa::application::takenBackWords(moved.sentence) : nexa::application::putBackWords(moved.sentence), nullptr, nullptr, nullptr, nullptr, expected == hashAtRevision.end() ? 0 : expected->second);
        continue;
      }
      if (moved.result != nexa::application::RevisionMove::Result::NothingToMove) { finish(i + 1, s, Kind::Refused, "NEXA could not take that back: something newer was changed after it.", nullptr, nullptr, nullptr, nullptr, 0); continue; }
      finish(i + 1, s, Kind::Refused, back ? "There is nothing to take back." : "There is nothing to put back.", nullptr, nullptr, nullptr, nullptr, 0);
      continue;
    }
    const auto& now = revisions.current();
    // with a proposal open (2026-10-30), the words change the PROPOSAL: its understanding is the one amended, from the sizes
    // it would build at; the design that stands is not touched
    const bool onProposal = !approveEvery && open && open->open();
    const nexa::application::BuiltSizes built = nexa::application::builtSizesOf(onProposal ? open->plan : now.plan);
    UnderstandingResult trial = onProposal ? open->proposed : now.understanding;
    const auto a = nexa::application::amendUnderstanding(trial.validated.graph, s, &built);
    if (!a.answer.empty()) { finish(i + 1, s, Kind::Answered, a.answer, &a, nullptr, nullptr, nullptr, 0); continue; }
    // the rules did not read it at all: the local model is asked what it means, in a closed form, and its reading is
    // checked by the rules and offered - never applied (step 5)
    if (!a.understood) {
      // a sentence that asks for nothing and names nothing of the home holds nothing the model could find: said plainly,
      // and the model is not started for it (owner's run of 2026-10-21; the same function as the Studio)
      if (!nexa::application::worthAskingTheModel(now.understanding.validated.graph, s)) {
        finish(i + 1, s, Kind::Refused, nexa::application::nothingToAskAbout(now.understanding.validated.graph, s), &a, nullptr, nullptr, nullptr, 0);
        continue;
      }
      if (!std::filesystem::exists(modelConfig.server_exe) || !std::filesystem::exists(modelConfig.model_gguf)) {
        finish(i + 1, s, Kind::Refused, (a.problem.empty() ? std::string("I did not understand that.") : a.problem) + " No local model is set up here to ask what it means.", &a, nullptr, nullptr, nullptr, 0);
        continue;
      }
      if (!modelClient) {
        modelRuntime = std::make_unique<nexa::models::LlamaCppProcess>(modelConfig);
        const nexa::models::ModelIdentity mid = nexa::models::identify(modelConfig.model_gguf, modelConfig.server_exe);
        auto raw = std::make_shared<nexa::models::LlamaCppClient>(modelConfig);
        // N10: through the answer cache; the runtime starts on the first reading the cache does not hold
        modelClient = std::make_shared<nexa::application::CachedModel>(raw,
            nexa::application::answerCacheConfig(g_exe_dir, mid.weights_file + ":" + std::to_string(mid.weights_bytes), u.knowledge_source.empty() ? std::string("none") : u.knowledge_source),
            [&](std::string& error) { if (modelRuntime->running()) return true; const auto started = modelRuntime->start(); if (!started.ok()) error = started.detail; return started.ok(); });
      }
      const nexa::application::ClosedReading reading = nexa::application::askClosed(*modelClient, now.understanding.validated.graph, s);
      const nexa::application::ReadingOffer offer = nexa::application::offerReading(s, reading, now.understanding.validated.graph, &built, "say it");
      finish(i + 1, s, Kind::Answered, offer.reply, &a, nullptr, nullptr, nullptr, 0);
      record.back()["model"] = Json{{"seconds", reading.seconds}, {"tokens", reading.tokens}, {"answer", reading.raw}, {"reading", reading.sentence}, {"offered", offer.offered}};
      continue;
    }
    if (!a.applied) {
      finish(i + 1, s, Kind::Refused, a.problem.empty() ? "I could not change that." : a.problem, &a, nullptr, nullptr, a.ask.open() ? &a.ask : nullptr, 0);
      if (!a.suggestion.empty()) record.back()["offered"] = a.suggestion;
      if (a.ask.open()) { pending = a.ask; record.back()["asked"] = Json{{"needs", a.ask.what()}, {"example", a.ask.example}}; if (a.has_reading) adds.push_back({s, a.reading, a.decision.decision, false}); }
      if (a.has_reading) record.back()["decided"] = Json{{"decision", nexa::application::name(a.decision.decision)}, {"ask_score", a.decision.ask_score}, {"from_model", a.decision.from_model}};
      continue;
    }
    if (a.has_reading) { adds.push_back({s, a.reading, a.decision.decision, false}); record.back()["decided"] = Json{{"decision", nexa::application::name(a.decision.decision)}, {"ask_score", a.decision.ask_score}, {"from_model", a.decision.from_model}}; }
    nexa::revision::revalidateAmended(trial.validated);
    trial.narrative.push_back("amended: " + s);
    // the owner's requirement of 2026-10-30: the change is a priced PROPOSAL on the design that stands; nothing is built
    // until "approve" (above). The same function as the Studio's.
    if (!approveEvery) {
      const nexa::revision::ProposeOutcome made = nexa::revision::proposeChange(s, a, trial, revisions, sink.world.contentHash(), onProposal ? &*open : nullptr, nextProposalId, revision + 1,
                                                                               plannerFor(trial), ratesForThisRun(), estimateContextFor(now.understanding.validated.graph));
      if (made.result == nexa::revision::ProposeOutcome::Result::Proposed) {
        ++nextProposalId; open = made.proposal; turnProposal = &*open;
        finish(i + 1, s, Kind::Proposed, made.reply, &a, nullptr, a.assumed.open() ? &a.assumed : nullptr, nullptr, 0);
        if (a.assumed.open()) assumedLast = a.assumed;
        continue;
      }
      if (made.result == nexa::revision::ProposeOutcome::Result::NothingChanges) {
        // not a question: a change with nothing to do, said as not done with the reason (as the Studio, 2026-10-30)
        if (onProposal) open->status = nexa::revision::Proposal::Status::Rejected;
        finish(i + 1, s, Kind::Refused, made.reply, &a, nullptr, nullptr, nullptr, 0);
        continue;
      }
      finish(i + 1, s, Kind::Refused, made.reply, &a, nullptr, nullptr, nullptr, 0);
      if (!made.fits.sentence.empty()) record.back()["offered"] = made.fits.sentence;
      continue;
    }
    std::string reply; for (const auto& l : a.explanation) reply += l + " ";
    // the change reaches the standing home as a difference, through the one function the Studio also calls: planned,
    // admitted, regenerated in place (a failure part-way is undone as one), said in words, kept as a revision
    const nexa::revision::ChangeOutcome change = nexa::revision::changeByDiff(s, trial, ++revision, plannerFor(trial), revisions, sink, none);
    if (change.result == nexa::revision::ChangeOutcome::Result::Refused) {
      // nothing was built, so the add says nothing about asking or acting: no example is kept of it (2026-10-21)
      for (auto it = adds.rbegin(); it != adds.rend(); ++it) if (it->sentence == s && !it->settled) { it->settled = true; break; }   // this turn's own add only
      // a part taken away that the home cannot stand without: said as that, never "Took away ... Nothing was changed"
      if (a.measure == "removed" || a.measure == "taken") { finish(i + 1, s, Kind::Refused, "NEXA cannot take that away: " + change.message + " Nothing has changed.", &a, &change, nullptr, nullptr, 0); continue; }
      // a plan refused (it does not fit, it cannot stand): why, in plain words, and how many of what was added would fit,
      // offered - never "Added 50 windows ... No plan: construction refused: openings_non_overlapping ..." (2026-10-21)
      if (change.planRefused()) {
        finish(i + 1, s, Kind::Refused, change.refusal, &a, &change, nullptr, nullptr, 0);
        if (!change.fits.sentence.empty()) record.back()["offered"] = change.fits.sentence;
        if (change.fits.found()) record.back()["fits"] = Json{{"asked", change.fits.asked}, {"fits", change.fits.fits}};
        continue;
      }
      finish(i + 1, s, Kind::Refused, reply + change.message + " Nothing was changed.", &a, &change, nullptr, nullptr, 0); continue;
    }
    if (!change.applied()) { finish(i + 1, s, Kind::NotApplied, "NEXA could not apply that: " + change.message + (change.rolled_back ? " What it had started was undone; the home is as it was." : ""), &a, &change, nullptr, nullptr, 0); continue; }
    u = trial;
    hashAtRevision[revisions.cursor()] = sink.world.contentHash();   // what "take that back" must give back, checked by the contract
    finish(i + 1, s, Kind::Changed, reply + change.words, &a, &change, a.assumed.open() ? &a.assumed : nullptr, nullptr, 0);
    if (a.assumed.open()) { assumedLast = a.assumed; record.back()["assumed_place"] = Json{{"chose", a.assumed.what()}}; }
  }
  if (modelRuntime) modelRuntime->stop();
  for (auto& seen : adds) if (!seen.settled && seen.decided == nexa::application::Decision::Act) recordAdd(seen, nexa::application::Decision::Act, "stood to the end");
  writeFile((std::filesystem::path(outDir) / "converse.json").string(), Json{{"understanding", understandingPath}, {"turns", record}}.dump(1));
  writeFile((std::filesystem::path(outDir) / "converse.world.json").string(), sink.world.dump());
  nexa::application::NexaApplication::save(u, (std::filesystem::path(outDir) / "converse.understanding.json").string());
  return 0;
}


// ---- the pre-N11 learning checkpoint L1: the layout model (plan docs/roadmap/PRE-N11-LEARNING-CHECKPOINT-PLAN-2026-10-19.md)
namespace ll = nexa::application::layout_learning;

/** --key value pairs after the positional arguments; a flag with no value is "1". */
std::map<std::string, std::string> layoutFlags(int argc, char** argv, int from, std::vector<std::string>& positional) {
  std::map<std::string, std::string> f;
  for (int i = from; i < argc; ++i) {
    const std::string a = argv[i];
    if (a.rfind("--", 0) == 0) { const std::string k = a.substr(2); if (i + 1 < argc && std::string(argv[i + 1]).rfind("--", 0) != 0) f[k] = argv[++i]; else f[k] = "1"; }
    else positional.push_back(a);
  }
  return f;
}
std::vector<double> numbersOf(const std::string& csv, bool& ok) {
  std::vector<double> v; ok = true; std::stringstream ss(csv);
  for (std::string item; std::getline(ss, item, ',');) { try { std::size_t used = 0; const double d = std::stod(item, &used); if (used != item.size() || !std::isfinite(d)) ok = false; v.push_back(d); } catch (...) { ok = false; } }
  return v;
}
/** Plans `u` as this process always does, with a layout planner that asks `proposer` (none: nullptr). */
nexa::application::PlanOutcome planWithLayoutProposer(nexa::application::UnderstandingResult& u, std::shared_ptr<const nexa::planning::ILayoutProposer> proposer, int revision = 1) {
  auto registry = nexa::creation::standardRegistry(std::move(proposer));
  registry->add(nexa::creation::standardTemplates());
  nexa::application::WorldPlanningService planning{std::make_shared<nexa::application::SemanticPlanner>(), registry};
  planning.useSizeRules(sizeRulesForThisRun());
  planning.useBriefReader(briefReaderForThisRun());
  const std::string head = u.anchor.head.empty() ? u.validated.graph.requested_subject : u.anchor.head;
  std::vector<nexa::knowledge::KnowledgeClaim> candidates;
  { const nexa::knowledge::PackChoice packChoice = knowledgePack();
    if (!packChoice.path.empty()) { nexa::knowledge::KnowledgePackSource src(packChoice.path); candidates = src.lookup(head, u.validated.graph.source_prompt); } }
  nexa::application::CompletionReport completion;
  return planning.planWithCompletion(u.validated, candidates, nexa::planning::vocabulary::wordsOf(u.validated.graph.source_prompt.empty() ? u.validated.graph.requested_subject : u.validated.graph.source_prompt), completion, revision);
}
/** The group a home's bands belong to: the same home is one group, never split across training and test. */
std::string homeGroup(const nexa::application::UnderstandingResult& u) {
  char b[24]; std::snprintf(b, sizeof b, "%016llx", static_cast<unsigned long long>(nexa::foundation::fnv1a64(u.validated.graph.subject + "|" + u.validated.graph.source_prompt)));
  return std::string("home-") + b;
}

//   nexa layout synth <out.jsonl> [scenarios] [seed]
int cmdLayoutSynth(const std::string& out, int scenarios, std::uint64_t seed) {
  const auto examples = ll::synthesise(scenarios, seed);
  std::error_code ec; std::filesystem::create_directories(std::filesystem::path(out).parent_path(), ec);
  std::filesystem::remove(out, ec);
  for (const auto& e : examples) ll::appendRecord(out, e);
  say_line("Synthetic examples: " + std::to_string(examples.size()) + " bands from " + std::to_string(scenarios) + " scenarios (seed " + std::to_string(seed) + "), provenance "
           + ll::kSolverSynthetic + " - the planner's own answers, for testing the mechanism only, never evidence -> " + out);
  return 0;
}

//   nexa layout capture <understanding.json> accept|reject|correct [--level L --band B --widths a,b,c] [--source S] [--group G] [--record R]
int cmdLayoutCapture(const std::string& understandingPath, const std::string& decision, const std::map<std::string, std::string>& f) {
  if (decision != "accept" && decision != "reject" && decision != "correct") { say_line("Say accept, reject or correct."); return 1; }
  const bool explicitRecord = f.count("record") != 0;
  if (!explicitRecord && nexa::application::AskDecider::recordingOff()) { say_line("NEXA_LEARNING_RECORD=off: a script's run is not a person's review; nothing is recorded. Give --record to write elsewhere."); return 2; }
  const std::filesystem::path record = explicitRecord ? std::filesystem::path(f.at("record")) : ll::defaultRecord(g_exe_dir);
  nexa::application::NexaApplication app(nullptr);
  nexa::application::UnderstandingResult u;
  if (!app.load(understandingPath, u)) { say_line("That is not an understanding NEXA can read: " + understandingPath); return 1; }
  const auto outcome = planWithLayoutProposer(u, std::make_shared<ll::ObservingProposer>());
  if (!outcome.ok) { say_line("This home cannot be planned now: " + outcome.detail); return 1; }
  if (outcome.plan.layout_proposals.empty()) { say_line("This home has no rooms laid out, so there is no layout to review."); return 2; }
  const std::string group = f.count("group") ? f.at("group") : homeGroup(u);
  const std::string source = f.count("source") ? f.at("source") : "nexa layout capture " + understandingPath + " " + nexa::foundation::runStamp();
  int written = 0;
  for (const auto& r : outcome.plan.layout_proposals) {
    ll::LayoutExample e; std::string why;
    if (!nexa::planning::BandCase::fromJson(r.at("case"), e.band, why)) { say_line("A band could not be read: " + why); continue; }
    e.widths = r.at("built_widths").get<std::vector<double>>();
    if (decision == "correct") {
      if (!f.count("level") || !f.count("band") || !f.count("widths")) { say_line("To correct, say which band and its widths: --level L --band B --widths a,b,c"); return 1; }
      if (std::to_string(e.band.level) != f.at("level") || std::to_string(e.band.band) != f.at("band")) continue;
      bool ok = false; e.widths = numbersOf(f.at("widths"), ok);
      if (!ok) { say_line("The widths are not numbers: " + f.at("widths")); return 1; }
      const auto failures = nexa::planning::validateBandWidths(e.band, e.widths, nexa::planning::LayoutOptions{});
      if (!failures.empty()) { say_line("NEXA's hard checks refuse these widths, so they are not recorded: " + failures.front()); return 2; }
    }
    e.decision = decision == "reject" ? "rejected" : "accepted";
    e.provenance = ll::kOwnerConfirmed; e.group = group; e.source = source; e.recorded_at = nexa::foundation::runStamp();
    e.note = decision == "correct" ? "corrected by the person" : decision == "reject" ? "the layout as built, rejected by the person" : "the layout as built, accepted by the person";
    if (ll::appendRecord(record, e)) ++written;
    say_line("Level " + std::to_string(e.band.level) + " band " + std::to_string(e.band.band) + ": " + e.decision + " (" + std::to_string(e.band.spaces.size()) + " spaces)");
  }
  say_line(std::to_string(written) + " example(s) recorded as " + ll::kOwnerConfirmed + " in " + record.string() + " (group " + group + ")");
  return written > 0 ? 0 : 2;
}

//   nexa layout example --run R --depth D --areas a,b,c --widths x,y,z --source "where it was measured" [--group G] [--record R]
int cmdLayoutExample(const std::map<std::string, std::string>& f) {
  for (const char* k : {"run", "depth", "areas", "widths", "source"}) if (!f.count(k)) { say_line(std::string("Give --") + k + ". A measured example needs its band, its spaces, their widths and where it came from."); return 1; }
  const bool explicitRecord = f.count("record") != 0;
  if (!explicitRecord && nexa::application::AskDecider::recordingOff()) { say_line("NEXA_LEARNING_RECORD=off: nothing is recorded. Give --record to write elsewhere."); return 2; }
  bool ok1 = false, ok2 = false, ok3 = false, ok4 = false;
  const auto run = numbersOf(f.at("run"), ok1), depth = numbersOf(f.at("depth"), ok2), areas = numbersOf(f.at("areas"), ok3), widths = numbersOf(f.at("widths"), ok4);
  if (!ok1 || !ok2 || !ok3 || !ok4 || run.size() != 1 || depth.size() != 1) { say_line("--run and --depth are one number each; --areas and --widths are numbers separated by commas."); return 1; }
  ll::LayoutExample e;
  nexa::planning::BandCase& c = e.band;
  c.level = 0; c.band = 0; c.level_name = "measured"; c.spine_along_x = true;
  c.along_from = -run[0] / 2; c.along_to = run[0] / 2; c.band_lo = 0.6; c.band_hi = 0.6 + depth[0]; c.spine_edge = 0.6;
  c.interior_x0 = -run[0] / 2; c.interior_y0 = -(0.6 + depth[0]); c.interior_x1 = run[0] / 2; c.interior_y1 = 0.6 + depth[0];
  for (std::size_t i = 0; i < areas.size(); ++i) c.spaces.push_back({"space" + std::to_string(i + 1) + "#1", "space" + std::to_string(i + 1), "space " + std::to_string(i + 1), areas[i], areas[i] > 0.0});
  e.widths = widths;
  std::string why; std::vector<double> y, w;
  if (!ll::target(c, widths, y, w, why)) { say_line("Not recorded: " + why); return 2; }
  const auto failures = nexa::planning::validateBandWidths(c, widths, nexa::planning::LayoutOptions{});
  if (!failures.empty()) { say_line("Not recorded: NEXA's hard checks refuse these widths (" + failures.front() + "); a model must never learn to propose what would be refused."); return 2; }
  e.decision = "accepted"; e.provenance = ll::kReferenceMeasured; e.source = f.at("source");
  e.group = f.count("group") ? f.at("group") : "reference-" + f.at("source"); e.recorded_at = nexa::foundation::runStamp(); e.note = "measured from a real plan";
  const std::filesystem::path record = explicitRecord ? std::filesystem::path(f.at("record")) : ll::defaultRecord(g_exe_dir);
  if (!ll::appendRecord(record, e)) { say_line("Could not write " + record.string()); return 1; }
  say_line("Recorded one " + std::string(ll::kReferenceMeasured) + " example (group " + e.group + ") in " + record.string());
  return 0;
}

//   nexa learn layout [--record R] [--synthetic S.jsonl --with-synthetic] [--out DIR] [--members N] [--epochs N] [--seed N]
int cmdLearnLayout(const std::map<std::string, std::string>& f) {
  const std::filesystem::path record = f.count("record") ? std::filesystem::path(f.at("record")) : ll::defaultRecord(g_exe_dir);
  const std::filesystem::path out = f.count("out") ? std::filesystem::path(f.at("out")) : ll::defaultModel(g_exe_dir).parent_path();
  std::vector<std::string> problems;
  std::vector<ll::LayoutExample> examples = ll::loadRecord(record, &problems);
  say_line("Reviewed examples: " + std::to_string(examples.size()) + " from " + record.string() + (problems.empty() ? std::string() : "; " + std::to_string(problems.size()) + " line(s) refused"));
  for (const auto& p : problems) say_line("  refused " + p);
  ll::TrainOptions o;
  o.with_synthetic = f.count("with-synthetic") != 0;
  if (f.count("synthetic")) {
    std::vector<std::string> sp; const auto syn = ll::loadRecord(f.at("synthetic"), &sp);
    say_line("Synthetic examples: " + std::to_string(syn.size()) + " from " + f.at("synthetic") + (o.with_synthetic ? " (used to train: they test the mechanism only)" : " (not used: give --with-synthetic)"));
    examples.insert(examples.end(), syn.begin(), syn.end());
  }
  try { if (f.count("members")) o.members = std::stoi(f.at("members")); if (f.count("epochs")) o.epochs = std::stoi(f.at("epochs")); if (f.count("seed")) o.seed = static_cast<std::uint32_t>(std::stoul(f.at("seed"))); }
  catch (...) { say_line("--members, --epochs and --seed are whole numbers."); return 1; }
  const auto t = ll::trainLayout(examples, o);
  std::error_code ec; std::filesystem::create_directories(out, ec);
  writeFile((out / "layout-manifest.json").string(), t.manifest.dump(1));
  if (!t.ok) { say_line("Not trained: " + t.why); say_line("Manifest: " + (out / "layout-manifest.json").string()); return 2; }
  const std::filesystem::path modelFile = out / "layout-model.json";
  if (!ll::saveModel(t.model, modelFile)) { say_line("Could not write " + modelFile.string()); return 1; }
  writeFile((out / "layout-report.json").string(), t.report.dump(1));
  say_line("Counts (provenance -> split -> examples used): " + t.manifest.at("counts").dump());
  for (const char* k : {"train", "validation", "test_independent", "test_synthetic"}) say_line(std::string("  ") + k + ": " + t.report.at("scores").at(k).dump());
  say_line("Model " + t.model.id() + ", data " + t.model.dataId() + " -> " + modelFile.string());
  say_line("Verdict: " + t.verdict);
  const nexa::foundation::Json learnedRecord{{"model", t.model.id()}, {"data", t.model.dataId()}, {"verdict", t.verdict}, {"out", out.string()}};
  say_line("RECORD " + learnedRecord.dump());
  return 0;
}

//   nexa layout predict <understanding.json> [--model M] [--mode shadow|use] [--manifest F] [--out DIR]
int cmdLayoutPredict(const std::string& understandingPath, const std::map<std::string, std::string>& f) {
  const std::filesystem::path modelFile = f.count("model") ? std::filesystem::path(f.at("model")) : ll::defaultModel(g_exe_dir);
  const std::string mode = f.count("mode") ? f.at("mode") : "shadow";
  if (mode != "shadow" && mode != "use") { say_line("--mode is shadow or use."); return 1; }
  ll::LayoutModel model; std::string why;
  if (!ll::LayoutModel::load(modelFile, model, why)) { say_line("The layout model is refused: " + why); return 1; }
  std::set<std::string> seen;   // the cases the model was trained or tested on, from its manifest
  const std::filesystem::path manifestFile = f.count("manifest") ? std::filesystem::path(f.at("manifest")) : modelFile.parent_path() / "layout-manifest.json";
  std::string manifestText; const bool haveManifest = readFile(manifestFile.string(), manifestText);
  if (haveManifest) { try { for (const auto& e : nexa::foundation::Json::parse(manifestText).at("examples")) seen.insert(e.value("case_id", std::string())); } catch (...) {} }
  nexa::application::NexaApplication app(nullptr);
  nexa::application::UnderstandingResult u;
  if (!app.load(understandingPath, u)) { say_line("That is not an understanding NEXA can read: " + understandingPath); return 1; }
  auto proposer = std::make_shared<ll::LearnedLayoutProposer>(model, mode == "use");
  nexa::application::UnderstandingResult first = u;
  auto outcome = planWithLayoutProposer(first, proposer);
  if (!outcome.ok) { say_line("This home cannot be planned: " + outcome.detail); return 1; }
  const auto admitted = nexa::application::admitConstruction(first.validated, outcome);
  say_line("Model " + model.id() + " (data " + model.dataId() + "), mode " + mode + "; the home " + (admitted.accepted ? "is admitted" : "is NOT admitted: " + admitted.message()));
  if (outcome.plan.layout_proposals.empty()) { say_line("This home has no rooms laid out, so nothing was proposed."); return 2; }
  int fresh = 0, total = 0;
  for (const auto& r : outcome.plan.layout_proposals) {
    nexa::planning::BandCase c; std::string w; const bool readable = nexa::planning::BandCase::fromJson(r.at("case"), c, w);
    const bool isFresh = readable && !seen.count(ll::caseId(c));
    ++total; if (isFresh) ++fresh;
    std::string line = "level " + std::to_string(r.value("level", 0)) + " band " + std::to_string(r.value("band", 0)) + (isFresh ? " (a case the model never saw)" : " (a case in its data)") + ": ";
    line += "inputs " + r.at("inputs").dump() + "; widths " + r.at("widths").dump() + " m, spread " + r.at("spread").dump() + " m; planner " + r.at("baseline_widths").dump() + " m; ";
    line += r.value("valid", false) ? "passes every hard check" : "REFUSED: " + (r.at("failures").empty() ? std::string("?") : r.at("failures")[0].get<std::string>());
    line += r.value("used", false) ? "; built" : "; not built";
    say_line(line);
  }
  // saved and read back: the same understanding plans the same, with the same proposals
  std::filesystem::path out = f.count("out") ? std::filesystem::path(f.at("out")) : std::filesystem::path(understandingPath).parent_path();
  std::error_code ec; std::filesystem::create_directories(out, ec);
  const std::string saved = (out / "predict-understanding.json").string();
  nexa::application::NexaApplication::save(first, saved);
  nexa::application::UnderstandingResult again;
  bool same = app.load(saved, again);
  if (same) { auto o2 = planWithLayoutProposer(again, proposer); same = o2.ok && o2.plan.toJsonWithProposals().dump() == outcome.plan.toJsonWithProposals().dump(); }
  say_line(std::string("Saved and read back, the same plan and the same proposals: ") + (same ? "yes" : "NO"));
  say_line(std::to_string(fresh) + " of " + std::to_string(total) + " band(s) are cases the model never saw" + (haveManifest ? "" : " (no manifest found: every case counted as unseen)"));
  writeFile((out / "predict.json").string(), nexa::foundation::Json{{"understanding", understandingPath}, {"model", model.id()}, {"data", model.dataId()}, {"mode", mode},
                                                                    {"admitted", admitted.accepted}, {"proposals", outcome.plan.layout_proposals}, {"same_after_reload", same},
                                                                    {"fresh_cases", fresh}, {"cases", total}}.dump(1));
  return admitted.accepted && same ? 0 : 3;
}

// ASK-NOT-GUESS 4b: the ask decider learns its parameters from examples - the owner's rulings (the seed, written to the
// examples file when it is missing) and the running record of adds with what followed - and the report says how it did
// on examples it never saw. The parameters are written where the Studio and the CLI load them at start.
//   nexa learn ask-decider [<examples.json> [<record.jsonl> [<parameters.json>]]]
int cmdLearnAskDecider(std::string examplesPath, std::string recordPath, std::string outPath) {
  using namespace nexa::learning;
  using nexa::application::AskDecider;
  if (examplesPath.empty()) examplesPath = AskDecider::defaultExamples(g_exe_dir).string();
  if (recordPath.empty()) recordPath = AskDecider::defaultRecord(g_exe_dir).string();
  if (outPath.empty()) outPath = AskDecider::defaultParameters(g_exe_dir).string();
  Examples data;
  if (!Examples::load(examplesPath, data)) {
    data = AskDecider::seed();
    std::error_code ec; std::filesystem::create_directories(std::filesystem::path(examplesPath).parent_path(), ec);
    say_line(std::string("Examples: none at ") + examplesPath + "; the seed (the owner's rulings) is written there: " + (data.save(examplesPath) ? "yes" : "NO"));
  }
  const std::size_t seedCount = data.items.size();
  const auto recorded = Examples::loadLines(recordPath);
  for (const auto& e : recorded) if (e.x.size() == data.input_names.size() && e.y.size() == data.output_names.size()) data.items.push_back(e);
  say_line("Examples: " + std::to_string(seedCount) + " from " + examplesPath + ", " + std::to_string(recorded.size()) + " from the record " + recordPath);
  TrainingConfig cfg; cfg.hidden = {8}; cfg.epochs = 800; cfg.rate = 0.03; cfg.holdout = data.items.size() >= 10 ? 0.2 : 0.0; cfg.output = Output::Classes;
  TrainingReport report; Network n = train(data, cfg, report);
  say_line("Training: " + report.line());
  // the model must at least give the owner's rulings back; a model that does not is not written
  std::size_t agree = 0; for (std::size_t i = 0; i < seedCount; ++i) if (right(n, data.items[i])) ++agree;
  say_line("The owner's rulings: " + std::to_string(agree) + " of " + std::to_string(seedCount) + " given back by the learned parameters");
  if (agree < seedCount) {
    TrainingConfig full = cfg; full.holdout = 0.0; full.epochs = 1500;
    n = train(data, full, report); agree = 0; for (std::size_t i = 0; i < seedCount; ++i) if (right(n, data.items[i])) ++agree;
    say_line("Trained again on every example: " + report.line() + "; the rulings given back: " + std::to_string(agree) + " of " + std::to_string(seedCount));
    if (agree < seedCount) { say_line("The parameters are NOT written: they would contradict the owner's rulings."); return 2; }
  }
  std::error_code ec; std::filesystem::create_directories(std::filesystem::path(outPath).parent_path(), ec);
  say_line("Parameters: " + outPath + " (" + std::to_string(n.parameters()) + " parameters, " + (n.save(outPath) ? "written" : "NOT written") + ")");
  const Json learned{{"examples", data.items.size()}, {"seed", seedCount}, {"recorded", recorded.size()}, {"report", report.toJson()}, {"parameters", outPath}, {"rulings_given_back", agree}};
  say_line("RECORD " + learned.dump());
  return 0;
}

// N10: what an answer cache folder holds, and how far under its cap it is.
//   nexa cache-stats [<cache-dir>]
int cmdCacheStats(const std::string& dir) {
  const nexa::application::AnswerCacheConfig c = nexa::application::answerCacheConfig(g_exe_dir, "-", "-");
  const std::filesystem::path path = dir.empty() ? c.dir : std::filesystem::path(dir);
  std::size_t entries = 0; std::uintmax_t bytes = 0;
  nexa::application::CachedModel::diskSize(path, entries, bytes);
  say_line("Answer cache " + path.string() + ": " + std::to_string(entries) + " answer(s), " + std::to_string(bytes / 1024) + " KB of a " + std::to_string(c.max_bytes / (1024 * 1024)) + " MB cap"
           + (c.enabled ? "" : " (switched off by NEXA_ANSWER_CACHE=off)"));
  return 0;
}

// N10: a run's transcripts (every request body and raw response) written into an answer cache, with the one key function
// the cache itself uses. The recorded fixture for the engineering loop: the owner's own run replays with no model.
//   nexa cache-from-transcripts <transcripts-dir> <cache-dir> [<model identity> [<knowledge source>]]
// The identity defaults to "<weights file>:<bytes>" read from the transcript's weights path when that file is on this
// machine; the knowledge source defaults to what the run's own log says, else "none".
int cmdCacheFromTranscripts(const std::string& transcriptsDir, const std::string& cacheDir, std::string identity, std::string source) {
  namespace fs = std::filesystem;
  std::vector<fs::path> requests;
  for (const auto& e : fs::directory_iterator(transcriptsDir)) if (e.path().filename().string().find("-request.json") != std::string::npos) requests.push_back(e.path());
  std::sort(requests.begin(), requests.end());
  if (requests.empty()) { say_line("No transcripts under " + transcriptsDir); return 1; }
  if (source.empty()) {
    source = "none";
    std::ifstream run(fs::path(transcriptsDir).parent_path() / "nexa-run.txt");
    for (std::string l; std::getline(run, l);) {
      const auto p = l.find("candidates from ");
      if (p == std::string::npos) continue;
      source = l.substr(p + 16);
      while (!source.empty() && (source.back() == '\r' || source.back() == ' ')) source.pop_back();
      break;
    }
  }
  int stored = 0, skipped = 0;
  for (const auto& rq : requests) {
    Json req, res;
    const std::string stem = rq.string().substr(0, rq.string().size() - std::string("-request.json").size());
    try { std::ifstream a(rq); a >> req; std::ifstream b(stem + "-response.json"); b >> res; }
    catch (const std::exception& e) { say_line("skipped " + rq.filename().string() + ": " + e.what()); ++skipped; continue; }
    if (identity.empty()) {
      const fs::path weights = req.value("weights", std::string());
      std::error_code ec; const std::uintmax_t bytes = fs::exists(weights, ec) ? fs::file_size(weights, ec) : 0;
      identity = weights.filename().string() + ":" + std::to_string(bytes);
      say_line("Model identity: " + identity + (bytes == 0 ? " (weights not on this machine: give the identity yourself)" : ""));
    }
    if (res.value("http_status", 0) != 200) { ++skipped; continue; }
    std::string text; int tokens = 0;
    try {
      const Json raw = Json::parse(res.value("raw", std::string()));
      if (raw.at("choices").at(0).value("finish_reason", std::string()) == "length") { ++skipped; continue; }   // a cut-off document is not an answer
      text = raw.at("choices").at(0).at("message").at("content").get<std::string>();
      if (raw.contains("usage")) tokens = raw["usage"].value("completion_tokens", 0);
    } catch (const std::exception& e) { say_line("skipped " + rq.filename().string() + ": " + e.what()); ++skipped; continue; }
    const Json& body = req.at("body");
    const std::string instruction = body.at("messages").at(0).value("content", std::string()), user = body.at("messages").at(1).value("content", std::string());
    Json schema = Json::object();
    if (body.contains("response_format") && body["response_format"].contains("json_schema")) schema = body["response_format"]["json_schema"].value("schema", Json::object());
    nexa::application::AnswerCacheConfig c; c.model_identity = identity; c.knowledge_source = source; c.temperature = body.value("temperature", 0.2);
    const std::string canonical = nexa::application::CachedModel::canonicalRequest(c, instruction, user, schema);
    if (nexa::application::CachedModel::store(cacheDir, canonical, text, tokens, res.value("seconds", 0.0), body.value("max_tokens", 0))) ++stored; else ++skipped;
  }
  // what a test or a person needs to replay this fixture: the identity and the source the keys were made with
  { std::ofstream o(fs::path(cacheDir) / "fixture.json", std::ios::binary | std::ios::trunc);
    if (o) o << Json{{"model_identity", identity}, {"knowledge_source", source}, {"stored", stored}, {"skipped", skipped}, {"from", transcriptsDir}, {"written_utc", nexa::application::CachedModel::nowUtc()}}.dump(1); }
  say_line("Stored " + std::to_string(stored) + " answer(s) in " + cacheDir + ", skipped " + std::to_string(skipped) + "; identity " + identity + ", source " + source);
  return stored > 0 ? 0 : 1;
}

// N9: the construction story of an understanding, built the way the Studio builds it: the stages with their spans and
// pieces, and how many pieces stand at each time asked for. Exit 1 when the world has no story over time (the 4D gate).
int cmdTimeline(const std::string& understandingPath, const std::vector<std::string>& times) {
  using nexa::application::UnderstandingResult;
  nexa::application::NexaApplication app(nullptr);
  UnderstandingResult u;
  if (!app.load(understandingPath, u)) { say_line("That is not an understanding NEXA can read: " + understandingPath); return 1; }
  nexa::application::PlanOutcome first = planCompleting(u, 1);
  nexa::application::NexaApplication::recordSelection(u, first);
  const auto admitted = nexa::application::admitConstruction(u.validated, first);
  if (!first.ok || !admitted.accepted) { say_line(first.ok ? admitted.message() : "No plan: " + first.detail); return 1; }
  LogSink sink; nexa::creation::UserEdits none; nexa::creation::SynthesisState state;
  { nexa::creation::Synthesiser synth(first.plan, sink, none);
    for (const auto& o : synth.runAll(state)) if (!o.ok) { say_line("Building stopped at the " + std::string(nexa::creation::stageName(o.stage)) + " step: " + o.detail); return 1; } }
  const nexa::world::World& w = sink.world;
  if (!nexa::creation::hasConstructionStory(w)) { say_line("This has no story over time: nothing in it moves, and it is not built in stages."); return 1; }
  auto fmt = [](double v) { char b[32]; std::snprintf(b, sizeof b, "%.2f", v); return std::string(b); };
  const auto states = nexa::behaviour::namedStates(w);
  const std::uint64_t hashBefore = w.contentHash();
  std::size_t drawn = 0; for (const auto& e : first.plan.entities) if (nexa::creation::schedule_detail::drawn(e)) ++drawn;
  Json record{{"understanding", understandingPath}, {"duration_s", w.timeline().duration_s}, {"pieces", drawn}, {"hash", std::to_string(w.contentHash())}, {"stages", Json::array()}, {"at", Json::array()}};
  for (std::size_t i = 0; i < states.size(); ++i) {
    const double end = i + 1 < states.size() ? states[i + 1].t : w.timeline().duration_s;
    std::size_t pieces = 0;
    for (const auto& e : first.plan.entities) if (e.components.contains("construction") && e.components.at("construction").value("stage", -1) == static_cast<int>(i)) ++pieces;
    say_line("STAGE " + std::to_string(i) + " | " + states[i].name + " | " + fmt(states[i].t) + " s to " + fmt(end) + " s | " + std::to_string(pieces) + " pieces");
    record["stages"].push_back(Json{{"index", i}, {"name", states[i].name}, {"start_s", states[i].t}, {"end_s", end}, {"pieces", pieces}});
  }
  for (const auto& ts : times) {
    const double t = std::atof(ts.c_str());
    std::size_t up = 0, rising = 0;
    const auto snap = nexa::behaviour::stateAt(w, t);
    for (const auto& [id, bag] : snap.states) { const auto* v = bag.find("built"); double x = 0.0; if (v && nexa::foundation::propertyNumber(*v, x)) { if (x >= 1.0 - 1e-9) ++up; else if (x > 1e-9) ++rising; } }
    std::string stage; for (const auto& s : states) if (s.t <= t + 1e-9) stage = s.name;
    say_line("AT " + fmt(t) + " s | " + stage + " | " + std::to_string(up) + " of " + std::to_string(drawn) + " pieces stand, " + std::to_string(rising) + " rising");
    record["at"].push_back(Json{{"t", t}, {"stage", stage}, {"standing", up}, {"rising", rising}});
  }
  say_line("Hash " + std::to_string(w.contentHash()) + " before and after reading every time: " + (w.contentHash() == hashBefore ? "the same" : "DIFFERENT"));
  say_line("RECORD " + record.dump());
  return 0;
}

// ---- N7A.3: an alias records that one word names the same kind of thing as another, WITH the source that says so.
//      The frozen home prompt says "home"; Wikidata's item Q3947 is "house" and its CC0 aliases are only
//      "accommodation" and "living house", so a request for a home reaches nothing. An alias is therefore a separate,
//      recorded, auditable act: the caller must state where it comes from, and that text is written into the pack next
//      to the aliases. When the source is NEXA itself, the pack says so, and nobody can later mistake it for Wikidata's.
int cmdPackAlias(const std::string& packPath, const std::string& subject, const std::string& sourceText, const std::vector<std::string>& aliases) {
  using namespace nexa::knowledge;
  if (sourceText.empty()) { say_line("State where the alias comes from: nexa pack-alias <pack.json> house \"wikidata Q3947 also-known-as (CC0)\" accommodation. An alias without a source is refused."); return 2; }
  std::string text; if (!readFile(packPath, text)) { say_line("I could not read " + packPath); return 1; }
  Json j; try { j = Json::parse(text); } catch (...) { say_line(packPath + " is not JSON"); return 1; }
  KnowledgePack pack = KnowledgePack::fromJson(j, packPath);
  if (pack.pack_id.empty()) { for (const auto& p : pack.problems) say_line("  " + p); say_line("That is not a knowledge pack."); return 1; }
  bool known = false; for (const auto& c : pack.claims) if (c.subject == subject) known = true;
  if (!known) { say_line("The pack holds no claim about '" + subject + "', so an alias to it would point at nothing. Nothing was written."); return 1; }
  for (const auto& a : aliases) {
    auto& list = pack.subject_aliases[subject];
    if (std::find(list.begin(), list.end(), a) == list.end()) list.push_back(a);
  }
  const std::string was = pack.alias_sources.count(subject) ? pack.alias_sources.at(subject) : "";
  pack.alias_sources[subject] = was.empty() ? sourceText : was + " | " + sourceText;
  if (!writeFile(packPath, pack.toJson().dump(1))) { say_line("I could not write " + packPath); return 1; }
  std::string all; for (const auto& a : pack.subject_aliases[subject]) { if (!all.empty()) all += ", "; all += a; }
  say_line("'" + subject + "' is now also reached by: " + all);
  say_line("  source of these aliases, as stated by the caller and recorded in the pack: " + pack.alias_sources[subject]);
  return 0;
}

// ---- N7A.3: the BOT vocabulary on disk -> a pack of predicate definitions. Version and licence are read out of the
//      document itself, and nothing is ingested if either is absent.
int cmdPackBuildBot(const std::string& dir, const std::string& outPath, const std::string& retrievedUtc) {
  using namespace nexa::knowledge;
  std::string ttlPath = dir, text;
  if (std::filesystem::is_directory(dir)) {
    ttlPath.clear();
    for (const auto& e : std::filesystem::directory_iterator(dir)) if (e.is_regular_file() && e.path().extension() == ".ttl") { ttlPath = e.path().string(); break; }
    if (ttlPath.empty()) { say_line("No .ttl document in " + dir); return 1; }
  }
  if (!readFile(ttlPath, text)) { say_line("I could not read " + ttlPath); return 1; }
  if (retrievedUtc.empty()) { say_line("State when the document was retrieved: nexa pack-build bot <dir> <pack.json> 2026-09-13T13:19:41Z. A claim without its retrieved date is refused, so no pack was written."); return 2; }
  char hashBuf[32]; std::snprintf(hashBuf, sizeof hashBuf, "fnv1a64:%016llx", static_cast<unsigned long long>(nexa::foundation::fnv1a64(text)));
  adapters::BotOntologyAdapter adapter(hashBuf, retrievedUtc);
  std::vector<std::string> problems;
  const auto raw = adapter.readTurtle(text, problems);
  if (raw.empty()) { for (const auto& p : problems) say_line("  " + p); say_line("Nothing was ingested."); return 1; }
  const auto d = adapter.descriptor();
  const std::time_t now = std::time(nullptr); char nowBuf[32]; std::strftime(nowBuf, sizeof nowBuf, "%Y-%m-%dT%H:%M:%SZ", std::gmtime(&now));
  KnowledgePack pack; pack.pack_id = "bot-" + adapter.declaredVersion(); pack.version = "1"; pack.built_utc = nowBuf;
  pack.built_from = {std::filesystem::path(ttlPath).filename().string()};
  pack.sources = {d};
  for (const auto& r : raw) pack.claims.push_back(normalize(r, d));
  for (const auto& p : problems) pack.problems.push_back(p);
  if (!writeFile(outPath, pack.toJson().dump(1))) { say_line("I could not write " + outPath); return 1; }
  say_line("Pack " + pack.pack_id + " v" + pack.version + ": " + std::to_string(pack.claims.size()) + " predicate definitions; source bot (" + d.licence + ") version " + d.version + ", " + hashBuf);
  say_line("  BOT is a VOCABULARY: every claim is a predicate definition, which can neither propose a part nor fail an answer.");
  for (const auto& p : pack.problems) say_line("  note: " + p);
  say_line("Saved: " + outPath + ".");
  return 0;
}

// ---- N4: the mechanical part of building a knowledge pack from documents already on disk. Deciding to use the result
//      at run time (NEXA_KNOWLEDGE_PACK) is the owner's; nothing here fetches anything.
int cmdPackBuild(const std::string& adapterName, const std::string& dir, const std::string& outPath, const std::string& retrievedUtc) {
  using namespace nexa::knowledge;
  if (adapterName == "bot") return cmdPackBuildBot(dir, outPath, retrievedUtc);
  if (adapterName != "wikidata") { say_line("Known adapters: wikidata (SPARQL result documents saved by the coverage probe), bot (the Building Topology Ontology Turtle file)."); return 2; }
  std::vector<std::pair<std::string, Json>> documents; std::string all;
  std::vector<std::filesystem::path> files;
  for (const auto& e : std::filesystem::directory_iterator(dir)) if (e.is_regular_file() && e.path().extension() == ".json" && e.path().filename().string().rfind("wikidata-", 0) == 0) files.push_back(e.path());
  std::sort(files.begin(), files.end());
  for (const auto& f : files) { std::string text; if (!readFile(f.string(), text)) continue; all += f.filename().string() + "\n" + text + "\n"; try { documents.push_back({f.filename().string(), Json::parse(text)}); } catch (...) { say_line("not JSON, skipped: " + f.string()); } }
  if (documents.empty()) { say_line("No wikidata-*.json documents in " + dir); return 1; }
  const std::string stamp = std::filesystem::path(dir).filename().string();
  char hashBuf[32]; std::snprintf(hashBuf, sizeof hashBuf, "fnv1a64:%016llx", static_cast<unsigned long long>(nexa::foundation::fnv1a64(all)));
  // the probe's folder stamp is local time (UTC+05:30 on this machine); the caller may state the UTC instant instead
  std::string retrieved = retrievedUtc;
  if (retrieved.empty() && stamp.size() == 15 && std::isdigit(static_cast<unsigned char>(stamp[0]))) retrieved = stamp.substr(0, 4) + "-" + stamp.substr(4, 2) + "-" + stamp.substr(6, 2) + "T" + stamp.substr(9, 2) + ":" + stamp.substr(11, 2) + ":" + stamp.substr(13, 2) + "+05:30";
  if (retrieved.empty()) { say_line("The folder name carries no retrieval stamp: state when the documents were retrieved, e.g. nexa pack-build wikidata <dir> <out> 2026-09-12T13:38:49Z. A claim without its retrieved date is refused, so no pack was written."); return 2; }
  adapters::WikidataSparqlAdapter adapter("coverage probe " + stamp, hashBuf, retrieved);
  const std::time_t now = std::time(nullptr); char nowBuf[32]; std::strftime(nowBuf, sizeof nowBuf, "%Y-%m-%dT%H:%M:%SZ", std::gmtime(&now));
  KnowledgePack pack = buildPack(adapter, documents, "wikidata-" + stamp, "1", nowBuf);
  if (!writeFile(outPath, pack.toJson().dump(1))) { say_line("I could not write " + outPath); return 1; }
  say_line("Pack " + pack.pack_id + " v" + pack.version + ": " + std::to_string(pack.claims.size()) + " claims from " + std::to_string(documents.size()) + " documents; source " + adapter.descriptor().name + " (" + adapter.descriptor().licence + "), " + hashBuf);
  std::string caps; for (auto c : adapter.descriptor().capabilities) { if (!caps.empty()) caps += ", "; caps += nexa::knowledge::name(c); }
  say_line("  declared fit for: " + caps + " - it can raise part expectations and NO structural gate");
  for (const auto& p : pack.problems) say_line("  note: " + p);
  say_line("Saved: " + outPath + ". This pack is NOT used at run time until NEXA_KNOWLEDGE_PACK names it; that is the owner's decision.");
  return 0;
}

int cmdPackShow(const std::string& path, const std::string& head) {
  using namespace nexa::knowledge;
  LocalClaimStore store(path);
  say_line("Store: " + store.describe() + (store.available() ? " (available)" : " (NOT available)") + ", " + std::to_string(store.claimCount()) + " claims");
  for (const auto& p : store.problems()) say_line("  problem: " + p);
  for (const auto& s : store.sources()) { std::string caps; for (auto c : s.capabilities) { if (!caps.empty()) caps += ", "; caps += nexa::knowledge::name(c); } say_line("  source " + s.name + " | " + s.licence + " | " + s.version + " | " + s.hash + " | retrieved " + s.retrieved_utc + " | fit for: " + caps); }
  if (!head.empty()) {
    RequestContext ctx; ctx.head = head; ctx.phrase = head;
    const EvidenceBundle b = gatherEvidence(store, ctx);
    say_line("About '" + head + "': kept " + std::to_string(b.kept.size()) + ", dropped " + std::to_string(b.dropped.size()) + ", conflicts " + std::to_string(b.conflicts.size()) + (b.unchecked_reason.empty() ? "" : "; " + b.unchecked_reason));
    for (const auto& c : b.kept) say_line("  " + c.claim_id + "  " + c.subject + " " + c.predicate + " " + c.object + "  [" + c.scope + ", " + std::to_string(c.confidence).substr(0, 4) + "]");
    std::string parts; for (const auto& p : b.externalComponents()) { if (!parts.empty()) parts += ", "; parts += p; } say_line("  part expectations it may raise: " + (parts.empty() ? std::string("none") : parts));
    say_line("  structural relation expectations it may raise: " + std::to_string(b.externalRelations().size()) + (b.externalRelations().empty() ? " (a parts-only source raises none)" : ""));
  }
  return store.available() ? 0 : 1;
}

/**
 * G1 (docs/roadmap/NEXA-DESIGN-FROM-ANY-BRIEF-PLAN-2026-10-29.md): what a brief says, read with the shipped vocabulary
 * and the words NEXA has learned on this machine. --learn asks NEXA's model one closed question for every word it has
 * not learned (through the answer cache; the runtime starts on the first question the cache cannot answer) and keeps
 * the meanings with their source; --file reads JSON lines {"id","sentence"} and writes one reading a line to --out;
 * --words names the learned words file (else builds/learning/brief-words.json, or NEXA_BRIEF_WORDS).
 */
int usage();
int cmdBrief(int argc, char** argv) {
  namespace br = nexa::application::brief;
  std::string sentence, file, outPath, wordsPath; bool learnWords = false;
  for (int i = 2; i < argc; ++i) {
    const std::string a = argv[i];
    if (a == "--learn") learnWords = true;
    else if (a == "--file" && i + 1 < argc) file = argv[++i];
    else if (a == "--out" && i + 1 < argc) outPath = argv[++i];
    else if (a == "--words" && i + 1 < argc) wordsPath = argv[++i];
    else if (sentence.empty()) sentence = a;
  }
  if (sentence.empty() && (file.empty() || outPath.empty())) return usage();
  std::error_code ec;
  const nexa::knowledge::PackChoice choice = nexa::knowledge::chooseVocabularyPack(std::getenv("NEXA_VOCABULARY_PACK"), {g_exe_dir, std::filesystem::current_path(ec)});
  br::Vocabulary vocab = br::Vocabulary::load(std::filesystem::path(choice.path) / nexa::knowledge::kBriefVocabularyFile);
  if (!vocab.loaded()) { say_line("The brief vocabulary could not be read: " + (vocab.problems.empty() ? choice.path : vocab.problems.front())); return 1; }
  vocab.loadPlaces(std::filesystem::path(choice.path) / nexa::knowledge::kPlacesFile);   // checkpoint E: where it is built
  say_line("Vocabulary: " + vocab.file + " (version " + vocab.version + ")");
  br::LearnedWords words;
  const std::filesystem::path wordsFile = wordsPath.empty() ? br::LearnedWords::defaultFile(g_exe_dir) : std::filesystem::path(wordsPath);
  words.load(wordsFile);
  // what published sources define a brief's words to mean, read before the learned words (2026-10-30), as the build reads them
  words.loadDefinitions(std::filesystem::path(choice.path) / nexa::knowledge::kBriefDefinitionsFile);
  say_line("Learned words: " + wordsFile.string() + " (" + std::to_string(words.words.size()) + " words); defined by published sources: " + std::to_string(words.defined.size()));

  // the model, through the answer cache; started on the first question the cache cannot answer (N10)
  const nexa::models::LlamaCppConfig modelConfig = nexa::models::LlamaCppConfig::resolve(g_exe_dir);
  std::unique_ptr<nexa::models::LlamaCppProcess> runtime;
  std::shared_ptr<nexa::application::CachedModel> model;
  std::string identity;
  int learnedCount = 0, failedCount = 0; double modelSeconds = 0.0;
  auto readOne = [&](const std::string& s) {
    br::Brief b = br::read(s, vocab, words);
    if (!learnWords || b.unknown_words.empty()) return b;
    if (!model) {
      if (!std::filesystem::exists(modelConfig.server_exe) || !std::filesystem::exists(modelConfig.model_gguf)) { say_line("No local model is set up here to learn words with."); learnWords = false; return b; }
      runtime = std::make_unique<nexa::models::LlamaCppProcess>(modelConfig);
      const nexa::models::ModelIdentity mid = nexa::models::identify(modelConfig.model_gguf, modelConfig.server_exe);
      identity = mid.weights_file + ":" + std::to_string(mid.weights_bytes);
      model = std::make_shared<nexa::application::CachedModel>(std::make_shared<nexa::models::LlamaCppClient>(modelConfig),
          nexa::application::answerCacheConfig(g_exe_dir, identity, "brief-vocabulary"),
          [&](std::string& error) { if (runtime->running()) return true; say_line("Starting the local model (" + modelConfig.model_gguf.filename().string() + ") ..."); const auto started = runtime->start(); if (!started.ok()) error = started.detail; return started.ok(); });
    }
    const br::LearnOutcome o = br::learn(*model, b.unknown_words, s, vocab, words, identity);
    learnedCount += static_cast<int>(o.learned.size()); failedCount += static_cast<int>(o.failed.size()); modelSeconds += o.seconds;
    for (const auto& w : o.learned) { const br::WordMeaning& m = words.words[w]; say_line("  learned \"" + w + "\": " + m.role + (m.kind.empty() ? "" : ", " + m.kind) + (m.count ? ", " + std::to_string(m.count) : "") + (m.unit.empty() || m.unit == "none" ? "" : ", the unit " + m.unit)); }
    for (const auto& f : o.failed) say_line("  not learned: " + f);
    return br::read(s, vocab, words);
  };

  if (!file.empty()) {
    std::ifstream in(file, std::ios::binary);
    if (!in) { say_line("Cannot read " + file); return 1; }
    std::filesystem::create_directories(std::filesystem::path(outPath).parent_path(), ec);
    std::ofstream out(outPath, std::ios::binary | std::ios::trunc);
    int n = 0, withUnknown = 0;
    for (std::string line; std::getline(in, line);) {
      if (line.empty()) continue;
      Json j; try { j = Json::parse(line); } catch (...) { continue; }
      const br::Brief b = readOne(j.value("sentence", std::string()));
      Json r = b.toJson(); r["id"] = j.value("id", std::string());
      out << r.dump() << "\n";
      ++n; if (!b.unknown_words.empty()) ++withUnknown;
    }
    say_line(std::to_string(n) + " briefs read into " + outPath + "; " + std::to_string(withUnknown) + " still hold a word not learned; "
             + std::to_string(learnedCount) + " words learned, " + std::to_string(failedCount) + " not; the model took " + std::to_string(static_cast<int>(modelSeconds)) + " s");
    return 0;
  }
  const br::Brief b = readOne(sentence);
  for (const auto& l : br::lines(b, vocab)) say_line("  " + l);
  for (const auto& n : b.not_understood) say_line("  not understood: " + n);
  for (const auto& u : b.unknown_words) say_line("  not learned yet: " + u);
  say_line(b.toJson().dump(1));
  return 0;
}

int usage() {
  say_line("nexa create  \"<sentence>\" <world.json>");
  say_line("nexa explain \"<sentence>\"");
  say_line("nexa inspect <world.json> [part]");
  say_line("nexa play    <world.json>");
  say_line("nexa modify  <world.json> \"<sentence>\" [out.json]");
  say_line("nexa migrate <old.json> <new.json>");
  say_line("nexa understand \"<sentence>\" [graph.json]");
  say_line("nexa build   <graph.json> <world.json>");
  say_line("nexa amend   <graph.json> \"<sentence>\" <graph-out.json> [world.json]   (a sentence changes what is KNOWN, with you as its source; then planned again)");
  say_line("nexa converse <graph.json> <out-dir> \"<sentence>\"...   (N8: one standing home, every sentence applied as a difference; take that back / put that back)");
  say_line("nexa learn ask-decider [<examples.json> [<record.jsonl> [<parameters.json>]]]   (ask or act, learned from the owner's rulings and the record of adds)");
  say_line("nexa layout synth <out.jsonl> [scenarios] [seed]                       (the planner's own answers, labelled synthetic: mechanism tests only)");
  say_line("nexa layout capture <understanding.json> accept|reject|correct [--level L --band B --widths a,b,c] [--source S] [--record R]   (a reviewed layout)");
  say_line("nexa layout example --run R --depth D --areas a,b,c --widths x,y,z --source S [--record R]   (a measured layout from a real plan)");
  say_line("nexa learn layout [--record R] [--synthetic S --with-synthetic] [--out DIR]   (train the layout model; split by group; verdict against the planner)");
  say_line("nexa layout predict <understanding.json> [--model M] [--mode shadow|use] [--out DIR]   (the model proposes, the hard checks decide)");
  say_line("nexa cache-stats [<cache-dir>]   (N10: what the answer cache holds and its cap)");
  say_line("nexa cache-from-transcripts <transcripts-dir> <cache-dir> [identity [source]]   (N10: a run's recorded answers become an answer cache; a remembered run never loads the model)");
  say_line("nexa timeline <graph.json> [t_s]...   (N9: the build story - stages, spans, pieces; what stands at each time asked; exit 1 when there is no story over time)");
  say_line("nexa pack-build wikidata <probe-dir> <pack.json> [retrieved-utc]   (N4: documents on disk -> a knowledge pack; nothing is fetched)");
  say_line("nexa pack-build bot      <dir|bot.ttl> <pack.json> <retrieved-utc>  (N7A.3: the BOT vocabulary -> predicate definitions)");
  say_line("nexa pack-show  <pack.json|dir> [head]                           (what a store holds and what it may let NEXA expect)");
  say_line("nexa pack-alias <pack.json> <subject> \"<where it comes from>\" <alias>...  (N7A.3: one word reaches another, with its source recorded)");
  say_line("nexa brief \"<sentence>\" [--learn] [--words W] | --file <briefs.jsonl> --out <readings.jsonl> [--learn] [--words W]   (G1: what a brief says; --learn: NEXA's model learns the words it does not know)");
  return 1;
}

}  // namespace

int run(int argc, char** argv);

int main(int argc, char** argv) {
  { std::error_code ec; g_exe_dir = std::filesystem::absolute(std::filesystem::path(argv[0]), ec).parent_path(); }
  // the debug log: one file per day for this process, the company's line format, opened before anything is printed
  auto& log = nexa::foundation::Logger::instance();
  const auto logFile = log.openDaily(nexa::foundation::logDir("cli", g_exe_dir), "nexa-cli");
  NEXA_LOG_INFO("Executing main function : nexa command line, log file " + logFile.string());
  NEXA_LOG_DEBUG("Command line argument count : " + std::to_string(argc));
  for (int a = 0; a < argc; ++a) NEXA_LOG_DEBUG("Command line argument " + std::to_string(a) + " : " + std::string(argv[a]));
  int code = 0;
  {
    NEXA_LOG_SCOPE(command, std::string("Command '") + (argc >= 2 ? argv[1] : "(none)") + "'");
    code = run(argc, argv);
    command.note("exit code " + std::to_string(code));
  }
  log.close();
  return code;
}

int run(int argc, char** argv) {
  if (argc < 2) return usage();
  const std::string cmd = argv[1];
  if (cmd == "create" && argc >= 4) return cmdCreate(argv[2], argv[3]);
  if (cmd == "explain" && argc >= 3) return cmdExplain(argv[2]);
  if (cmd == "inspect" && argc >= 3) return cmdInspect(argv[2], argc >= 4 ? argv[3] : "");
  if (cmd == "play" && argc >= 3) return cmdPlay(argv[2]);
  if (cmd == "modify" && argc >= 4) return cmdModify(argv[2], argv[3], argc >= 5 ? argv[4] : "");
  if (cmd == "migrate" && argc >= 4) return cmdMigrate(argv[2], argv[3]);
  if (cmd == "understand" && argc >= 3) return cmdUnderstand(argv[2], argc >= 4 ? argv[3] : "");
  if (cmd == "build" && argc >= 4) return cmdBuild(argv[2], argv[3]);
  if (cmd == "amend" && argc >= 5) return cmdAmend(argv[2], argv[3], argv[4], argc >= 6 ? argv[5] : "");
  if (cmd == "learn" && argc >= 3 && std::string(argv[2]) == "layout") { std::vector<std::string> pos; const auto f = layoutFlags(argc, argv, 3, pos); return cmdLearnLayout(f); }
  if (cmd == "layout" && argc >= 3) {
    const std::string sub = argv[2]; std::vector<std::string> pos; const auto f = layoutFlags(argc, argv, 3, pos);
    if (sub == "synth" && !pos.empty()) { try { return cmdLayoutSynth(pos[0], pos.size() > 1 ? std::stoi(pos[1]) : 600, pos.size() > 2 ? std::stoull(pos[2]) : 2026); } catch (...) { return usage(); } }
    if (sub == "capture" && pos.size() >= 2) return cmdLayoutCapture(pos[0], pos[1], f);
    if (sub == "example") return cmdLayoutExample(f);
    if (sub == "predict" && !pos.empty()) return cmdLayoutPredict(pos[0], f);
    return usage();
  }
  if (cmd == "learn" && argc >= 3 && std::string(argv[2]) == "ask-decider") return cmdLearnAskDecider(argc >= 4 ? argv[3] : "", argc >= 5 ? argv[4] : "", argc >= 6 ? argv[5] : "");
  if (cmd == "cache-stats") return cmdCacheStats(argc >= 3 ? argv[2] : "");
  if (cmd == "cache-from-transcripts" && argc >= 4) return cmdCacheFromTranscripts(argv[2], argv[3], argc >= 5 ? argv[4] : "", argc >= 6 ? argv[5] : "");
  if (cmd == "timeline" && argc >= 3) { std::vector<std::string> ts; for (int i = 3; i < argc; ++i) ts.push_back(argv[i]); return cmdTimeline(argv[2], ts); }
  if (cmd == "converse" && argc >= 4) { std::vector<std::string> said; for (int i = 4; i < argc; ++i) said.push_back(argv[i]); return cmdConverse(argv[2], argv[3], said); }
  if (cmd == "pack-build" && argc >= 5) return cmdPackBuild(argv[2], argv[3], argv[4], argc >= 6 ? argv[5] : "");
  if (cmd == "pack-show" && argc >= 3) return cmdPackShow(argv[2], argc >= 4 ? argv[3] : "");
  if (cmd == "pack-alias" && argc >= 6) { std::vector<std::string> aliases; for (int i = 5; i < argc; ++i) aliases.push_back(argv[i]); return cmdPackAlias(argv[2], argv[3], argv[4], aliases); }
  if (cmd == "brief" && argc >= 3) return cmdBrief(argc, argv);
  return usage();
}
