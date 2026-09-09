#pragma once

#include <string>
#include <utility>
#include <vector>

#include "nexa/intent/document.hpp"
#include "nexa/intent/provider.hpp"

namespace nexa::intent {

struct CompileResult {
  bool ok = false;
  IntentDocument document;
  std::vector<std::string> errors;
};

class IntentCompiler {
 public:
  explicit IntentCompiler(IIntentProvider& provider) : provider_(provider) {}

  CompileResult compile(const std::string& prompt) {
    CompileResult out;
    if (prompt.find_first_not_of(" \t\r\n") == std::string::npos) {
      out.errors.push_back("EMPTY_SOURCE_PROMPT");
      return out;
    }
    ProviderResult p = provider_.interpret(prompt);
    if (!p.ok) {
      out.errors.push_back(p.error_code.empty() ? "INTENT_PROVIDER_FAILED" : p.error_code);
      return out;
    }
    try {
      out.document = IntentDocument::fromJson(p.structured, prompt);
      out.errors = out.document.validate();
      out.ok = out.errors.empty();
    } catch (const std::exception&) {
      out.errors.push_back("INVALID_STRUCTURED_INTENT");
    }
    return out;
  }

 private:
  IIntentProvider& provider_;
};

}  // namespace nexa::intent
