// nexa::foundation — identity. Ids are allocated once, monotonically, and never reused.
#pragma once
#include <cstdint>

namespace nexa::foundation {

using Id = std::uint64_t;
inline constexpr Id kNoId = 0;

struct IdGenerator {
  Id next = 1;
  Id allocate() { return next++; }
};

}  // namespace nexa::foundation
