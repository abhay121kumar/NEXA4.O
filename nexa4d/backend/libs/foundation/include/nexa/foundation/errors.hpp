// nexa::foundation — typed errors and a small Result<T>. A Result is either a value or an error, never both.
#pragma once
#include <optional>
#include <string>
#include <utility>

namespace nexa::foundation {

struct Error {
  std::string code;
  std::string detail;
};

template <class T>
class Result {
 public:
  static Result success(T v) { Result r; r.value_ = std::move(v); return r; }
  static Result failure(std::string code, std::string detail = {}) { Result r; r.error_ = Error{std::move(code), std::move(detail)}; return r; }
  bool ok() const { return !error_.has_value(); }
  explicit operator bool() const { return ok(); }
  T& value() { return value_; }
  const T& value() const { return value_; }
  const Error& error() const { static const Error none{"", ""}; return error_ ? *error_ : none; }

 private:
  T value_{};
  std::optional<Error> error_;
};

struct Unit_ {};  // empty payload for status-only results
using Status = Result<Unit_>;
inline Status okStatus() { return Status::success(Unit_{}); }

}  // namespace nexa::foundation
