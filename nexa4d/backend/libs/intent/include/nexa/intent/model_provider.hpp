#pragma once

#include <string>

#include "nexa/intent/provider.hpp"

namespace nexa::intent {

struct ModelResponse {
  bool ok = false;
  std::string text;
  std::string error_code;
  std::string detail;
};

class IStructuredTextModel {
 public:
  virtual ~IStructuredTextModel() = default;
  virtual ModelResponse completeJson(const std::string& instruction, const std::string& user_prompt) = 0;
  // With a JSON schema the runtime is asked to constrain generation to it, so the text that comes back is valid
  // against the schema or does not come back at all. Adapters that cannot constrain fall back to the plain call and
  // leave validation to the caller, which must then treat the text as untrusted.
  virtual ModelResponse completeJson(const std::string& instruction, const std::string& user_prompt,
                                     const nexa::foundation::Json& schema) {
    (void)schema;
    return completeJson(instruction, user_prompt);
  }
  // How long the last call took and how many tokens it produced, for the progress a person is shown. Zero if unknown.
  // How much the next answer may run to. A pass that needs 400 tokens must not be allowed 3000: at three tokens a
  // second the difference is fourteen minutes of a person waiting for a document that ends up truncated anyway.
  virtual void setMaxTokens(int) {}
  virtual int maxTokens() const { return 0; }
  virtual double lastSeconds() const { return 0.0; }
  virtual int lastTokens() const { return 0; }
};

inline const std::string& intentInstruction() {
  static const std::string value = R"NEXA(
Return exactly one JSON object for schema nexa.intent.v1. Do not return prose or markdown.
Required fields: schema, subject, purpose, scale, requested_parts, relationships, behaviours,
temporal_expectations, assumptions, missing_information, limitations, confidence.
All collection fields are arrays of strings. confidence is a number from 0 to 1.
Preserve uncertainty in missing_information. Put unavailable capabilities in limitations.
Never invent measurements, site conditions, materials, safety, performance, or compliance facts.
)NEXA";
  return value;
}

class ModelIntentProvider final : public IIntentProvider {
 public:
  explicit ModelIntentProvider(IStructuredTextModel& model) : model_(model) {}

  ProviderResult interpret(const std::string& prompt) override {
    ModelResponse r = model_.completeJson(intentInstruction(), prompt);
    if (!r.ok) return {false, {}, r.error_code.empty() ? "MODEL_PROVIDER_FAILED" : r.error_code, r.detail};
    try {
      auto j = nexa::foundation::Json::parse(r.text);
      if (!j.is_object()) return {false, {}, "MODEL_OUTPUT_NOT_OBJECT", "top-level JSON must be an object"};
      return {true, std::move(j), {}, {}};
    } catch (const std::exception& e) {
      return {false, {}, "MODEL_OUTPUT_INVALID_JSON", e.what()};
    }
  }

 private:
  IStructuredTextModel& model_;
};

}  // namespace nexa::intent
