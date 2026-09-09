// nexa: the command-line application. The same pipeline the desktop application runs, without a renderer.
//
//   nexa create  "<sentence>" <world.json>        make the thing described, write the world
//   nexa explain "<sentence>"                     say what was understood and what would be built
//   nexa inspect <world.json> [part name]         list the parts, or describe one in plain words
//   nexa play    <world.json>                     show the named states and how the parts stand at each
//   nexa modify  <world.json> "<sentence>" [out]  change the thing in ordinary words; writes back in place unless out is given
//   nexa migrate <old.json> <new.json>            load an older world file and write it in the current form
//
// Exit codes: 0 done, 2 the request was refused (the reason is printed in plain words), 1 something went wrong.
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "nexa/behaviour/evaluate.hpp"
#include "nexa/behaviour/states.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/creation/templates/all.hpp"
#include "nexa/intent/compiler.hpp"
#include "nexa/intent/interpreter.hpp"
#include "nexa/interaction/conversation.hpp"
#include "nexa/interaction/experience.hpp"
#include "nexa/planning/capability.hpp"
#include "nexa/transactions/transaction_log.hpp"
#include "nexa/world/world.hpp"

using nexa::foundation::Id;
using nexa::foundation::Json;
using nexa::world::World;

namespace {

struct LogSink final : nexa::creation::IWorldSink {
  World world{"nexa"};
  nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs); }
};

void say(const std::string& line) { std::fputs(line.c_str(), stdout); std::fputc('\n', stdout); }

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
    say("I could not tell what to make from that.");
    for (const auto& l : compiled.document.limitations) say("  " + l + ".");
    for (const auto& e : compiled.errors) if (e == "MISSING_SUBJECT") say("  Say what the thing is, for example: make me a wooden stool.");
    u.exitCode = 2;
    return u;
  }
  u.intent = compiled.document;
  nexa::planning::CapabilityRegistry registry;
  registry.add(nexa::creation::standardTemplates());
  auto planned = registry.createPlan(u.intent);
  if (!planned.ok) {
    say(planned.detail.empty() ? "I cannot make that yet." : planned.detail + ".");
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
  for (const auto& l : u.intent.explanation()) say(l);
  say("");
  for (const auto& l : u.plan.inspection()) say(l);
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
    if (!o.ok) { say("Building stopped at the " + std::string(nexa::creation::stageName(o.stage)) + " step: " + o.detail); return 1; }
  }
  if (!writeFile(outPath, sink.world.dump())) { say("I could not write " + outPath); return 1; }
  for (const auto& l : u.intent.explanation()) say(l);
  for (const auto& a : u.plan.assumptions) say("I assumed: " + a + ".");
  for (const auto& l : u.plan.limitations) say("Not done: " + l + ".");
  say("Made " + std::to_string(sink.world.entities().size()) + " parts. Saved to " + outPath);
  return 0;
}

bool loadWorld(const std::string& path, World& world) {
  std::string text;
  if (!readFile(path, text)) { say("I could not read " + path); return false; }
  try { world = World::fromString(text); } catch (const std::exception& e) { say(std::string("That file is not a world I can read: ") + e.what()); return false; }
  return true;
}

int cmdInspect(const std::string& path, const std::string& part) {
  World world("loaded");
  if (!loadWorld(path, world)) return 1;
  if (part.empty()) {
    for (const auto& row : nexa::interaction::inventory(world)) say(std::to_string(row.count) + " x " + row.kind);
    say("");
    for (const auto& [id, e] : world.entities()) {
      std::string indent;
      for (Id p = e.parent; p != nexa::foundation::kNoId && world.hasEntity(p); p = world.entity(p).parent) indent += "  ";
      say(indent + e.name);
    }
    return 0;
  }
  auto hits = nexa::interaction::search(world, part, 1);
  if (hits.empty()) { say("Nothing here is called " + part + "."); return 2; }
  for (const auto& l : nexa::interaction::inspect(world, hits.front().entity).lines) say(l);
  return 0;
}

int cmdPlay(const std::string& path) {
  World world("loaded");
  if (!loadWorld(path, world)) return 1;
  const auto states = nexa::behaviour::namedStates(world);
  if (states.empty()) { say("This world has no named states; it stands still."); return 0; }
  for (const auto& s : states) {
    say(s.name + " (at " + std::to_string(s.t) + " s)");
    auto dyn = nexa::behaviour::dynamicStateAt(world, s.t);
    for (const auto& [id, bag] : dyn) {
      if (!world.hasEntity(id)) continue;
      std::string line = "  " + world.entity(id).name + ":";
      for (const auto& [key, value] : bag.items()) { double v = 0.0; if (nexa::foundation::propertyNumber(value, v)) line += " " + key + "=" + std::to_string(v); }
      say(line);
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
  if (!out.understood) { say(out.problem + "."); return 2; }

  // a question: answered from what is there, nothing changes
  if (out.answer) { for (const auto& l : out.explanation) say(l); return 0; }

  if (!out.proposal.ok) { say(out.problem.empty() ? "I could not do that." : out.problem); return 2; }

  // taking a change back: the previous version of the file is put back
  if (out.proposal.history.present) {
    const std::string previous = previousVersionPath(path);
    if (out.proposal.history.redo) { say("Putting a change back is only possible in the application, which keeps the whole history. Here I keep one step back."); return 2; }
    std::string text;
    if (!readFile(previous, text)) { say("There is nothing to take back."); return 2; }
    std::string current;
    if (!readFile(path, current)) { say("I could not read " + path); return 1; }
    if (!writeFile(path, text)) { say("I could not write " + path); return 1; }
    if (!writeFile(previous, current)) { say("I could not write " + previous); return 1; }
    World back("loaded");
    if (loadWorld(path, back)) say("Taken back. " + std::to_string(back.entities().size()) + " parts.");
    else say("Taken back.");
    return 0;
  }

  for (const auto& l : out.explanation) say(l);
  if (!out.proposal.touchesTheWorld()) { say("That changes what is shown, not the thing itself; nothing to save."); return 0; }
  nexa::transactions::TransactionLog log;
  auto applied = log.apply(world, out.proposal.changes);
  if (!applied.ok()) { say("I could not make that change: " + applied.error().detail); return 1; }
  const std::string target = outPath.empty() ? path : outPath;
  std::string before;
  if (readFile(target, before)) writeFile(previousVersionPath(target), before);   // one step back, for "undo that"
  if (!writeFile(target, world.dump())) { say("I could not write " + target); return 1; }
  say("Done. Saved to " + target);
  return 0;
}

int cmdMigrate(const std::string& from, const std::string& to) {
  World world("loaded");
  if (!loadWorld(from, world)) return 1;
  if (!writeFile(to, world.dump())) { say("I could not write " + to); return 1; }
  say("Wrote " + to + " with " + std::to_string(world.entities().size()) + " parts.");
  return 0;
}

int usage() {
  say("nexa create  \"<sentence>\" <world.json>");
  say("nexa explain \"<sentence>\"");
  say("nexa inspect <world.json> [part]");
  say("nexa play    <world.json>");
  say("nexa modify  <world.json> \"<sentence>\" [out.json]");
  say("nexa migrate <old.json> <new.json>");
  return 1;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) return usage();
  const std::string cmd = argv[1];
  if (cmd == "create" && argc >= 4) return cmdCreate(argv[2], argv[3]);
  if (cmd == "explain" && argc >= 3) return cmdExplain(argv[2]);
  if (cmd == "inspect" && argc >= 3) return cmdInspect(argv[2], argc >= 4 ? argv[3] : "");
  if (cmd == "play" && argc >= 3) return cmdPlay(argv[2]);
  if (cmd == "modify" && argc >= 4) return cmdModify(argv[2], argv[3], argc >= 5 ? argv[4] : "");
  if (cmd == "migrate" && argc >= 4) return cmdMigrate(argv[2], argv[3]);
  return usage();
}
