#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

#include "nexa/intent/compiler.hpp"
#include "nexa/intent/model_provider.hpp"
#include "../support/harness.hpp"

using nexa::foundation::Json;
using namespace nexa::intent;

struct FixedProvider final : IIntentProvider {
  Json output;
  bool fail = false;
  explicit FixedProvider(Json value) : output(std::move(value)) {}
  ProviderResult interpret(const std::string&) override {
    if (fail) return {false, {}, "PROVIDER_UNAVAILABLE", "injected"};
    return {true, output, {}, {}};
  }
};

struct CapturingModel final : IStructuredTextModel {
  ModelResponse response;
  std::string instruction, prompt;
  ModelResponse completeJson(const std::string& i, const std::string& p) override {
    instruction = i; prompt = p; return response;
  }
};

static Json schoolIntent() {
  return Json{{"schema", "nexa.intent.v1"}, {"subject", "school"},
    {"purpose", "educate 300 children"}, {"scale", "300 occupants"},
    {"requested_parts", {"classrooms", "library", "sanitation", "circulation"}},
    {"relationships", {"library accessible from circulation"}},
    {"behaviours", {"occupied during school hours"}},
    {"temporal_expectations", {"show construction and operating states"}},
    {"assumptions", {"single site"}}, {"missing_information", {"site", "climate"}},
    {"limitations", Json::array()}, {"confidence", 0.82}};
}

int main(int argc, char** argv) {
  nexa::test::Harness h;
  FixedProvider provider{schoolIntent()}; IntentCompiler compiler(provider);
  auto a = compiler.compile("Build a small modern school for 300 children");
  h.check("P4_1_ordinary_prompt_becomes_typed_intent", a.ok && a.document.subject == "school");
  h.check("P4_2_purpose_scale_parts_relationships_present", a.ok && !a.document.purpose.empty() &&
    !a.document.scale.empty() && !a.document.requested_parts.empty() && !a.document.relationships.empty());
  h.check("P4_3_behaviour_time_assumptions_uncertainty_present", a.ok && !a.document.behaviours.empty() &&
    !a.document.temporal_expectations.empty() && !a.document.assumptions.empty() && !a.document.missing_information.empty());
  auto b = compiler.compile("Create a contemporary 300-pupil school");
  h.check("P4_4_provider_equivalent_paraphrases_have_equal_semantics", b.ok && a.document.semanticCanonical() == b.document.semanticCanonical());
  h.check("P4_5_source_wording_is_preserved", a.document.source_prompt != b.document.source_prompt);

  auto invalid = schoolIntent(); invalid["subject"] = ""; provider.output = invalid;
  auto c = compiler.compile("build something");
  h.control("F4_1_missing_subject_rejected", !c.ok);
  invalid = schoolIntent(); invalid["confidence"] = 1.5; provider.output = invalid;
  h.control("F4_2_invalid_confidence_rejected", !compiler.compile("build something").ok);
  h.control("F4_3_empty_prompt_never_reaches_provider", !compiler.compile("  ").ok);
  provider.fail = true;
  auto failed = compiler.compile("build a school");
  h.control("F4_4_provider_failure_is_structured", !failed.ok && failed.errors[0] == "PROVIDER_UNAVAILABLE");
  provider.fail = false; provider.output = Json{{"schema", "nexa.intent.v1"}, {"subject", 42}};
  h.control("F4_5_malformed_provider_output_rejected", !compiler.compile("build a school").ok);

  CapturingModel model; model.response = {true, schoolIntent().dump(), {}, {}};
  ModelIntentProvider modelProvider(model); IntentCompiler modelCompiler(modelProvider);
  auto liveBoundary = modelCompiler.compile("Build what I described in ordinary words");
  h.check("P4_6_model_adapter_requests_strict_schema", liveBoundary.ok &&
    model.instruction.find("nexa.intent.v1") != std::string::npos &&
    model.instruction.find("Do not return prose") != std::string::npos);
  h.check("P4_7_model_adapter_preserves_user_prompt", model.prompt == "Build what I described in ordinary words");
  model.response = {true, "```json\n{}\n```", {}, {}};
  h.control("F4_6_markdown_wrapped_model_output_rejected", !modelCompiler.compile("build it").ok);
  model.response = {false, {}, "MODEL_TIMEOUT", "injected"};
  auto timeout = modelCompiler.compile("build it");
  h.control("F4_7_model_transport_failure_is_structured", !timeout.ok && timeout.errors[0] == "MODEL_TIMEOUT");

  // ---- paraphrase equivalence must survive wording, order, case and confidence, and nothing else
  provider.fail = false; provider.output = schoolIntent(); IntentCompiler c1(provider);
  auto plain = c1.compile("Build a small modern school for 300 children");
  Json reworded = schoolIntent();
  reworded["requested_parts"] = {"Circulation", "  library ", "SANITATION", "classrooms"};
  reworded["subject"] = "  School  "; reworded["purpose"] = "Educate 300 Children"; reworded["confidence"] = 0.41;
  provider.output = reworded;
  auto shuffled = c1.compile("Create a contemporary 300-pupil school");
  h.check("P4_8_equivalence_ignores_order_case_spacing_and_confidence",
          plain.ok && shuffled.ok && plain.document.equivalentTo(shuffled.document));
  Json different = schoolIntent(); different["requested_parts"] = {"classrooms", "library", "sanitation", "swimming pool"};
  provider.output = different;
  auto extraPart = c1.compile("Build a school with a swimming pool");
  h.control("F4_8_a_different_request_is_not_equivalent",
            extraPart.ok && !plain.document.equivalentTo(extraPart.document));

  // ---- the application can explain itself in ordinary words
  provider.output = schoolIntent();
  auto explained = c1.compile("Build a small modern school for 300 children");
  const std::string text = explained.document.explanationText();
  h.check("P4_9_explanation_states_subject_purpose_assumptions_and_gaps",
          text.find("school") != std::string::npos && text.find("educate 300 children") != std::string::npos &&
          text.find("single site") != std::string::npos && text.find("climate") != std::string::npos);
  // Retry of P4_10. The first run compared jargon as substrings, which matched "struct" inside the ordinary word
  // "construction" and failed a correct explanation. The preserved failed run is
  // docs/results/PHASE4-FAILED-RUN-20260907-P4_10-substring-jargon-check.json. The check now compares whole words,
  // and separately rejects punctuation that only appears in machine formats.
  static const char* kJargon[] = {"schema", "json", "provider", "entity", "entities", "component", "components",
                                  "changeset", "transaction", "kernel", "struct", "null", "api", "field", "array",
                                  "string", "boolean", "parameter", "serialise", "serialize"};
  static const char* kMachinePunctuation[] = {"{", "}", "[", "]", "_", "\"", "::"};
  std::string lower = text;
  for (auto& ch : lower) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  std::vector<std::string> words; std::string word;
  for (unsigned char c : lower) {
    if (std::isalpha(c)) word += static_cast<char>(c);
    else if (!word.empty()) { words.push_back(word); word.clear(); }
  }
  if (!word.empty()) words.push_back(word);
  bool jargonFree = true; std::string found;
  for (const char* term : kJargon)
    if (std::find(words.begin(), words.end(), std::string(term)) != words.end()) { jargonFree = false; found = term; break; }
  for (const char* p : kMachinePunctuation)
    if (jargonFree && lower.find(p) != std::string::npos) { jargonFree = false; found = p; break; }
  h.check("P4_10_explanation_uses_no_engineering_terminology", jargonFree, "found: " + found);
  IntentDocument silent;
  h.control("F4_9_nothing_understood_explains_nothing", silent.explanation().empty());

  return h.finish(argc > 1 ? argv[1] : "intent-result.json");
}
