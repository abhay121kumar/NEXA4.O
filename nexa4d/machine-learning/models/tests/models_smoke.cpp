// Does this machine's local runtime answer NEXA, through NEXA's own adapter?
//
// Not a unit test. It starts the real llama-server on the real weights if they are where the config says, asks for a
// one-part outline against the real contract, and stops what it started. If the runtime or the weights are absent it
// says so and passes with a SKIPPED row, because a missing file is a fact about this machine, not a fault in the code.
#include <cstdio>
#include <string>

#include "../../../qa/tests/support/harness.hpp"
#include "nexa/knowledge/contracts.hpp"
#include "nexa/knowledge/graph.hpp"
#include "nexa/models/llama_cpp_client.hpp"
#include "nexa/models/llama_cpp_config.hpp"
#include "nexa/models/llama_cpp_process.hpp"
#include "nexa/models/model_identity.hpp"

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "models-smoke.json";
  using namespace nexa::models;

  LlamaCppConfig cfg = LlamaCppConfig::resolve();
  cfg.port = 8098;                                       // not the bench's port, so the two never fight
  std::printf("runtime %s\nweights %s\nresolved via %s\n", cfg.server_exe.string().c_str(), cfg.model_gguf.string().c_str(), cfg.how_resolved.c_str());

  const bool present = std::filesystem::exists(cfg.server_exe) && std::filesystem::exists(cfg.model_gguf);
  if (!present) {
    std::printf("SKIPPED: runtime or weights not on this machine\n");
    h.check("M0_skipped_no_local_model_on_this_machine", true);
    return h.finish(result);
  }

  const ModelIdentity id = identify(cfg.model_gguf, cfg.server_exe);
  h.check("M1_identity_fingerprints_the_weights", id.weights_bytes > 0 && id.weights_fingerprint.rfind("fnv1a64:", 0) == 0, id.weights_fingerprint);
  std::printf("model %s (%s) %s\n", id.weights_file.c_str(), id.licence.c_str(), id.weights_fingerprint.c_str());

  LlamaCppProcess proc(cfg);
  nexa::test::Stopwatch load;
  const ModelError started = proc.start();
  h.timing("model_ready_ms", load.ms());
  h.check("M2_runtime_starts_and_reports_ready", started.ok(), started.detail);
  if (!started.ok()) return h.finish(result);

  LlamaCppClient client(cfg);
  client.setMaxTokens(600);
  nexa::test::Stopwatch ask;
  auto r = client.completeJson(nexa::knowledge::contracts::subjectInstruction(), "Decompose: a door with a handle and two hinges",
                               nexa::knowledge::contracts::subjectSchema());
  h.timing("outline_ms", ask.ms());
  h.check("M3_outline_call_returns", r.ok, r.error_code + ": " + r.detail);
  if (r.ok) {
    nexa::knowledge::PhysicalGraph g;
    auto rd = nexa::knowledge::readSubject(nexa::foundation::Json::parse(r.text), g);
    h.check("M4_outline_is_readable_and_names_parts", rd.ok && !g.systems.empty(),
            rd.problems.empty() ? std::to_string(g.parts.size()) + " parts" : rd.problems[0]);
    std::printf("%s: %zu systems, %zu parts, %d tokens in %.0f s\n", g.subject.c_str(), g.systems.size(), g.parts.size(), client.lastTokens(), client.lastSeconds());
  }
  proc.stop();
  h.check("M5_stops_only_what_it_started", !proc.running() && !proc.alreadyServing());
  return h.finish(result);
}
