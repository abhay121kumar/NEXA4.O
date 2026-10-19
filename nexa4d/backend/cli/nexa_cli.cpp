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
#include <cstdio>
#include <cstring>
#include <ctime>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

#include "nexa/application/answer_cache.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/closed_reading.hpp"
#include "nexa/revision/change_by_diff.hpp"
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
struct Composition {
  std::shared_ptr<nexa::planning::CapabilityRegistry> registry = nexa::creation::standardRegistry();
  nexa::application::WorldPlanningService planning{std::make_shared<nexa::application::SemanticPlanner>(), registry};
  nexa::runtime::NullProjector projector;
  Composition() { registry->add(nexa::creation::standardTemplates()); }
};
Composition& compose() { static Composition c; return c; }

/** Where this executable lives, so shipped assets are found however the program was launched. Set in main(). */
std::filesystem::path g_exe_dir;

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
  auto result = app.understand(sentence, [](const nexa::application::Progress& p) {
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
    if (planAfter.ok) say_line(nexa::creation::impactOf(nexa::creation::diffPlans(planBefore.plan, planAfter.plan), planBefore.plan, planAfter.plan).words());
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
  LogSink sink; nexa::creation::UserEdits none; nexa::creation::SynthesisState state;
  { nexa::creation::Synthesiser synth(first.plan, sink, none);
    for (const auto& o : synth.runAll(state)) if (!o.ok) { say_line("Building stopped at the " + std::string(nexa::creation::stageName(o.stage)) + " step: " + o.detail); return 1; } }
  nexa::application::RevisionHistory<nexa::creation::SynthesisState> revisions;
  revisions.start({"", u, first.plan, state, {}, sink.log.newest()});
  // N8 step 5: the local model, for words the rules do not read - started only when such a sentence comes
  const nexa::models::LlamaCppConfig modelConfig = nexa::models::LlamaCppConfig::resolve(g_exe_dir);
  std::unique_ptr<nexa::models::LlamaCppProcess> modelRuntime;
  std::shared_ptr<nexa::application::CachedModel> modelClient;
  Json record = Json::array();
  auto line = [&](std::size_t turn, const std::string& said, bool applied, const std::string& reply, const nexa::creation::PlanDiff* d) {
    const std::uint64_t hash = sink.world.contentHash();
    Json r{{"turn", turn}, {"say", said}, {"applied", applied}, {"reply", reply}, {"hash", std::to_string(hash)}, {"pieces", sink.world.entities().size()}};
    if (d) r["diff"] = Json{{"changed", d->changed.size()}, {"added", d->added.size()}, {"removed", d->removed.size()}, {"unchanged", d->unchanged.size()}};
    record.push_back(r);
    say_line("TURN " + std::to_string(turn) + (applied ? " applied" : " not applied") + " | hash " + std::to_string(hash) + " | " + std::to_string(sink.world.entities().size()) + " pieces | " + reply);
  };
  line(0, "(built)", true, "Built " + std::to_string(sink.world.entities().size()) + " pieces.", nullptr);
  for (std::size_t i = 0; i < sentences.size(); ++i) {
    const std::string& s = sentences[i];
    // "what would change if ...": answered from a copy; nothing changes (step 4; the same function as the Studio)
    if (const std::string asked = nexa::intent::hypotheticalChange(s); !asked.empty()) {
      const auto& now = revisions.current();
      const nexa::revision::WhatWouldChange w = nexa::revision::whatWouldChange(asked, now.understanding, now.plan, nexa::application::builtSizesOf(now.plan), revision + 1, plannerFor(now.understanding));
      line(i + 1, s, false, w.reply, w.wouldApply() ? &w.diff : nullptr);
      continue;
    }
    const nexa::intent::ModificationIntent intent = nexa::intent::ModificationInterpreter::read(s);
    if (intent.understood && (intent.verb == "undo" || intent.verb == "redo")) {
      // the same function as the Studio's Take back / Put back: the world moves through its own log, all or none
      const bool back = intent.verb == "undo";
      const nexa::application::RevisionMove moved = back ? nexa::application::undoRevision(revisions, sink) : nexa::application::redoRevision(revisions, sink);
      if (moved.moved()) { u = revisions.current().understanding; line(i + 1, s, true, back ? nexa::application::takenBackWords(moved.sentence) : nexa::application::putBackWords(moved.sentence), nullptr); continue; }
      if (moved.result != nexa::application::RevisionMove::Result::NothingToMove) { line(i + 1, s, false, "NEXA could not take that back: something newer was changed after it.", nullptr); continue; }
      line(i + 1, s, false, back ? "There is nothing to take back." : "There is nothing to put back.", nullptr);
      continue;
    }
    const auto& now = revisions.current();
    const nexa::application::BuiltSizes built = nexa::application::builtSizesOf(now.plan);
    UnderstandingResult trial = now.understanding;
    const auto a = nexa::application::amendUnderstanding(trial.validated.graph, s, &built);
    if (!a.answer.empty()) { line(i + 1, s, false, a.answer, nullptr); continue; }
    // the rules did not read it at all: the local model is asked what it means, in a closed form, and its reading is
    // checked by the rules and offered - never applied (step 5)
    if (!a.understood) {
      if (!std::filesystem::exists(modelConfig.server_exe) || !std::filesystem::exists(modelConfig.model_gguf)) {
        line(i + 1, s, false, (a.problem.empty() ? std::string("I did not understand that.") : a.problem) + " No local model is set up here to ask what it means.", nullptr);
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
      line(i + 1, s, false, offer.reply, nullptr);
      record.back()["model"] = Json{{"seconds", reading.seconds}, {"tokens", reading.tokens}, {"answer", reading.raw}, {"reading", reading.sentence}, {"offered", offer.offered}};
      continue;
    }
    if (!a.applied) { line(i + 1, s, false, a.problem.empty() ? "I could not change that." : a.problem, nullptr); continue; }
    nexa::revision::revalidateAmended(trial.validated);
    trial.narrative.push_back("amended: " + s);
    std::string reply; for (const auto& l : a.explanation) reply += l + " ";
    // the change reaches the standing home as a difference, through the one function the Studio also calls: planned,
    // admitted, regenerated in place (a failure part-way is undone as one), said in words, kept as a revision
    const nexa::revision::ChangeOutcome change = nexa::revision::changeByDiff(s, trial, ++revision, plannerFor(trial), revisions, sink, none);
    if (change.result == nexa::revision::ChangeOutcome::Result::Refused) { line(i + 1, s, false, reply + change.message + " Nothing was changed.", nullptr); continue; }
    if (!change.applied()) { line(i + 1, s, false, "NEXA could not apply that: " + change.message + (change.rolled_back ? " What it had started was undone; the home is as it was." : ""), nullptr); continue; }
    u = trial;
    line(i + 1, s, true, reply + change.words, &change.regeneration.diff);
  }
  if (modelRuntime) modelRuntime->stop();
  writeFile((std::filesystem::path(outDir) / "converse.json").string(), Json{{"understanding", understandingPath}, {"turns", record}}.dump(1));
  writeFile((std::filesystem::path(outDir) / "converse.world.json").string(), sink.world.dump());
  nexa::application::NexaApplication::save(u, (std::filesystem::path(outDir) / "converse.understanding.json").string());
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
  say_line("nexa cache-stats [<cache-dir>]   (N10: what the answer cache holds and its cap)");
  say_line("nexa cache-from-transcripts <transcripts-dir> <cache-dir> [identity [source]]   (N10: a run's recorded answers become an answer cache; a remembered run never loads the model)");
  say_line("nexa timeline <graph.json> [t_s]...   (N9: the build story - stages, spans, pieces; what stands at each time asked; exit 1 when there is no story over time)");
  say_line("nexa pack-build wikidata <probe-dir> <pack.json> [retrieved-utc]   (N4: documents on disk -> a knowledge pack; nothing is fetched)");
  say_line("nexa pack-build bot      <dir|bot.ttl> <pack.json> <retrieved-utc>  (N7A.3: the BOT vocabulary -> predicate definitions)");
  say_line("nexa pack-show  <pack.json|dir> [head]                           (what a store holds and what it may let NEXA expect)");
  say_line("nexa pack-alias <pack.json> <subject> \"<where it comes from>\" <alias>...  (N7A.3: one word reaches another, with its source recorded)");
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
  if (cmd == "cache-stats") return cmdCacheStats(argc >= 3 ? argv[2] : "");
  if (cmd == "cache-from-transcripts" && argc >= 4) return cmdCacheFromTranscripts(argv[2], argv[3], argc >= 5 ? argv[4] : "", argc >= 6 ? argv[5] : "");
  if (cmd == "timeline" && argc >= 3) { std::vector<std::string> ts; for (int i = 3; i < argc; ++i) ts.push_back(argv[i]); return cmdTimeline(argv[2], ts); }
  if (cmd == "converse" && argc >= 4) { std::vector<std::string> said; for (int i = 4; i < argc; ++i) said.push_back(argv[i]); return cmdConverse(argv[2], argv[3], said); }
  if (cmd == "pack-build" && argc >= 5) return cmdPackBuild(argv[2], argv[3], argv[4], argc >= 6 ? argv[5] : "");
  if (cmd == "pack-show" && argc >= 3) return cmdPackShow(argv[2], argc >= 4 ? argv[3] : "");
  if (cmd == "pack-alias" && argc >= 6) { std::vector<std::string> aliases; for (int i = 5; i < argc; ++i) aliases.push_back(argv[i]); return cmdPackAlias(argv[2], argv[3], argv[4], aliases); }
  return usage();
}
