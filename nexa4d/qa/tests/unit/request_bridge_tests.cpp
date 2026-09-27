#include <deque>
#include "../support/harness.hpp"
#include "nexa/application/nexa_application.hpp"

using namespace nexa::application;
namespace kn = nexa::knowledge;
using nexa::foundation::Json;

struct RecordingModel final : nexa::intent::IStructuredTextModel {
  std::deque<std::string> answers;
  std::vector<std::string> prompts;
  nexa::intent::ModelResponse completeJson(const std::string&, const std::string& prompt) override {
    prompts.push_back(prompt);
    if (answers.empty()) return {false, {}, "REQUEST_FAILED", "recording finished"};
    auto answer = answers.front(); answers.pop_front(); return {true, answer, {}, {}};
  }
};
struct RecordingSource final : kn::IKnowledgeSource {
  mutable std::string phrase;
  std::string name() const override { return "recording"; }
  std::vector<kn::KnowledgeClaim> lookup(const std::string&, const std::string& p) const override { phrase = p; return {}; }
};

int main(int argc, char** argv) {
  nexa::test::Harness h;
  h.check("storeys_bind_to_the_adjacent_number_not_room_count", anchorFor("Create a two-storey home with one kitchen").level_count == 2);
  h.check("digit_storeys_are_preserved", anchorFor("Create a 3-storey home with two kitchens").level_count == 3);
  h.check("room_count_does_not_supply_an_unspecified_storey_count", !anchorFor("Create a home with storeys and two bedrooms").level_count);
  auto model = std::make_shared<RecordingModel>(); auto source = std::make_shared<RecordingSource>();
  model->answers = {R"({"subject":"home","systems":["Interior"]})",
                    R"({"parts":[{"system":"interior","name":"kitchen"},{"system":"interior","name":"bedroom"}]})",
                    R"({"parents":{"kitchen":"","bedroom":"kitchen"}})",
                    R"({"relationships":[{"from":"bedroom","to":"kitchen","type":"attached_to"}]})"};
  ApplicationConfig config; config.ask_for_dimensions = false; config.ask_for_behaviour = false; config.max_repair_attempts = 0;
  const std::string prompt = "Create a home with a kitchen and two bedrooms";
  auto result = NexaApplication(model, config, source).understand(prompt);
  h.check("retrieval_receives_the_full_request", source->phrase == prompt);
  bool carried = model->prompts.size() >= 4;
  for (const auto& p : model->prompts) carried = carried && p.find(prompt) != std::string::npos;
  h.check("every_model_pass_retains_the_original_request", carried);
  // Recorded multiplicity may be one aggregate with count=2 or two distinct entities; both mean two bedrooms.
  kn::PhysicalGraph g = result.validated.graph;
  for (auto& p : g.parts) if (p.name == "bedroom") p.count = 3;
  auto v = kn::Validator().validate(g, true, anchorFor(prompt).expectations());
  bool mismatch = false; for (const auto& d : v.diagnostics) mismatch |= d.code == "REQUESTED_COUNT_MISMATCH";
  h.check("three_bedrooms_cannot_pass_a_request_for_two", mismatch);
  return h.finish(argc > 1 ? argv[1] : "request-bridge-result.json");
}
