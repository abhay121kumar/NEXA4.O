// Cancellation, proved with a controllable fake runtime rather than by killing a process.
//
// The failing case this pins comes from the owner's run of 2026-09-20
// (builds/ue/logs/run-nexa-app-20260920-184832.log):
//
//   13.30.35:897  Window 'NexaStudio' being destroyed
//   13.30.36:142  PreExit Game
//   13.30.36:265  NexaPass: 297.8s | The model runtime did not answer: no response (12030)
//   13.30.36:266  NexaPass: 297.8s | 5 relations derived from the parts' roles and names
//   13.30.40:359  NexaPass: 301.9s | 2 open relations asked as bounded questions
//
// Four point two seconds of work after the engine began shutting down, and one more question asked of a runtime that
// was already being torn down. Stopping the model process is not cancellation - the pipeline never learned that
// nobody was waiting. What must be true is counted here: after the stop, the number of questions asked stops rising.
#include <deque>
#include "../support/harness.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/foundation/cancellation.hpp"

using namespace nexa::application;
using nexa::foundation::CancellationToken;

/**
 * A runtime that answers instantly and can be told to stop the request while a given call is "in flight". That is the
 * real race: the window closes during pass N, so pass N still returns an answer and passes N+1 onward must not run.
 */
struct CountingModel final : nexa::intent::IStructuredTextModel {
  std::deque<std::string> answers;
  int calls = 0;
  int cancel_on_call = 0;                       // 0 = never
  std::shared_ptr<CancellationToken> token;
  std::string reason = "the window was closed";

  nexa::intent::ModelResponse completeJson(const std::string&, const std::string&) override {
    ++calls;
    if (token && cancel_on_call == calls) token->cancel(reason);
    if (answers.empty()) return {false, {}, "REQUEST_FAILED", "the fake runtime has no answer left"};
    auto answer = answers.front(); answers.pop_front();
    return {true, answer, {}, {}};
  }
};

static std::deque<std::string> FourPasses() {
  return {R"({"subject":"home","systems":["Interior"]})",
          R"({"parts":[{"system":"interior","name":"kitchen"},{"system":"interior","name":"bedroom"}]})",
          R"({"parents":{"kitchen":"","bedroom":"kitchen"}})",
          R"({"relationships":[{"from":"bedroom","to":"kitchen","type":"attached_to"}]})"};
}

static ApplicationConfig OutlineOnlyConfig() {
  ApplicationConfig config;
  config.ask_for_dimensions = false;
  config.ask_for_behaviour = false;
  config.max_repair_attempts = 0;
  return config;
}

/** Run the same four-pass request, stopping it while call `cancel_on_call` is in flight. 0 means never stop it. */
static UnderstandingResult RunStoppingAt(int cancel_on_call, int& calls_made,
                                         const std::shared_ptr<CancellationToken>& token) {
  auto model = std::make_shared<CountingModel>();
  model->answers = FourPasses();
  model->token = token;
  model->cancel_on_call = cancel_on_call;
  auto result = NexaApplication(model, OutlineOnlyConfig()).understand("Create a home with a kitchen and a bedroom", {}, token);
  calls_made = model->calls;
  return result;
}

int main(int argc, char** argv) {
  nexa::test::Harness h;

  // ---- the token itself
  {
    auto token = std::make_shared<CancellationToken>();
    h.check("a_fresh_token_is_not_cancelled", !token->cancelled() && token->reason().empty());
    token->cancel("the window was closed");
    h.check("cancelling_raises_the_flag", token->cancelled());
    h.check("cancelling_records_the_reason", token->reason() == "the window was closed");
    token->cancel("something vaguer later");
    h.check("the_first_reason_wins", token->reason() == "the window was closed");
    h.check("no_token_means_nothing_was_cancelled", !nexa::foundation::stopRequested(nullptr));
    h.check("stop_reason_of_no_token_is_empty", nexa::foundation::stopReason(nullptr).empty());
  }

  // ---- the baseline: nothing cancels, so every pass runs
  int calls = 0;
  auto whole = RunStoppingAt(0, calls, nullptr);
  h.check("an_uncancelled_request_asks_all_four_passes", calls == 4);
  h.check("an_uncancelled_request_is_not_marked_cancelled", !whole.cancelled);
  h.check("an_uncancelled_request_succeeds", whole.ok);

  // ---- stopped before a single question is asked
  {
    auto token = std::make_shared<CancellationToken>();
    token->cancel("the window was closed");
    int asked = 0;
    auto result = RunStoppingAt(0, asked, token);
    h.check("a_request_stopped_before_it_began_asks_nothing", asked == 0);
    h.check("a_request_stopped_before_it_began_is_cancelled", result.cancelled);
    h.check("a_request_stopped_before_it_began_is_not_ok", !result.ok);
    h.check("a_stopped_request_reports_CANCELLED", result.error_code == "CANCELLED");
    h.check("a_stopped_request_carries_the_reason", result.detail == "the window was closed");
  }

  // ---- stopped while a pass is in flight: that pass finishes, nothing after it is asked
  for (int stop_at = 1; stop_at <= 4; ++stop_at) {
    auto token = std::make_shared<CancellationToken>();
    int asked = 0;
    auto result = RunStoppingAt(stop_at, asked, token);
    h.check("stopping_during_pass_" + std::to_string(stop_at) + "_asks_no_further_question", asked == stop_at);
    h.check("stopping_during_pass_" + std::to_string(stop_at) + "_yields_a_cancelled_result", result.cancelled);
    h.check("stopping_during_pass_" + std::to_string(stop_at) + "_is_not_ok", !result.ok);
  }

  // ---- a stopped request may never be admitted, however good the plan looks
  {
    auto token = std::make_shared<CancellationToken>();
    token->cancel("the window was closed");
    nexa::knowledge::ValidatedPhysicalGraph understanding;
    PlanOutcome outcome;
    outcome.ok = true;                       // pretend everything else passed
    outcome.gate.passed = true;
    auto admission = admitConstruction(understanding, outcome, token);
    h.check("admission_refuses_a_stopped_request", !admission.accepted);
    h.check("admission_gives_exactly_one_reason_for_a_stop", admission.reasons.size() == 1);
    h.check("admission_names_the_stop_in_plain_words",
            !admission.reasons.empty() && admission.reasons[0].find("stopped") != std::string::npos
                                       && admission.reasons[0].find("the window was closed") != std::string::npos);
    h.check("admission_does_not_leave_a_stopped_request_looking_built",
            outcome.assessment.generation_status == nexa::knowledge::Generation::SemanticOutline);
  }

  // ---- and the same plan is admitted differently when nothing was cancelled, so the stop is what refused it
  {
    nexa::knowledge::ValidatedPhysicalGraph understanding;
    PlanOutcome outcome;
    outcome.ok = true;
    outcome.gate.passed = true;
    auto admission = admitConstruction(understanding, outcome, nullptr);
    bool mentions_a_stop = false;
    for (const auto& reason : admission.reasons) mentions_a_stop |= reason.find("stopped") != std::string::npos;
    h.check("without_a_stop_admission_never_blames_a_stop", !mentions_a_stop);
  }

  return h.finish(argc > 1 ? argv[1] : "cancellation-result.json");
}
