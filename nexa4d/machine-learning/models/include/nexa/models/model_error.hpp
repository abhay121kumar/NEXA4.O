// nexa::models — what can go wrong between NEXA and a local model, named.
//
// Every failure here is one a person may be shown, so each has a stable code for the log and a sentence for the
// screen. None of them fall back to anything: there is no cloud, no second provider, no retry that pretends the
// first attempt did not happen. A model that is not there is reported as not there.
#pragma once

#include <string>

namespace nexa::models {

struct ModelError {
  std::string code;     // RUNTIME_MISSING, MODEL_MISSING, START_FAILED, NOT_READY, REQUEST_FAILED, BAD_RESPONSE, TIMEOUT
  std::string detail;   // a sentence a person can read
  bool ok() const { return code.empty(); }
  static ModelError none() { return {}; }
};

}  // namespace nexa::models
