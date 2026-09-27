#pragma once

#include <string>

#include "nexa/foundation/serialization.hpp"

namespace nexa::intent {

struct ProviderResult {
  bool ok = false;
  nexa::foundation::Json structured;
  std::string error_code;
  std::string detail;
};

class IIntentProvider {
 public:
  virtual ~IIntentProvider() = default;
  virtual ProviderResult interpret(const std::string& ordinary_language_prompt) = 0;
};

}  // namespace nexa::intent
