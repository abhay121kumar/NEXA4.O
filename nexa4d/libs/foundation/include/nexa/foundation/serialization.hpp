// nexa::foundation — canonical JSON serialization helpers and a fast content hash.
// Canonical form: nlohmann::json (sorted object keys) dumped compactly; numbers use shortest round-trip text.
#pragma once
#include <cstdint>
#include <string>
#include <string_view>

#include "json.hpp"
#include "nexa/foundation/math.hpp"
#include "nexa/foundation/units.hpp"

namespace nexa::foundation {

using Json = nlohmann::json;

inline std::string canonicalDump(const Json& j) { return j.dump(); }

inline std::uint64_t fnv1a64(std::string_view s) {
  std::uint64_t h = 1469598103934665603ULL;
  for (unsigned char c : s) { h ^= c; h *= 1099511628211ULL; }
  return h;
}

inline Json vec3ToJson(const Vec3& v) { return Json{{"x", v.x}, {"y", v.y}, {"z", v.z}}; }
inline Vec3 vec3FromJson(const Json& j) { return Vec3{j.at("x").get<double>(), j.at("y").get<double>(), j.at("z").get<double>()}; }

inline Json quantityToJson(const Quantity& q) { return Json{{"value", q.value}, {"unit", unitName(q.unit)}}; }
inline Quantity quantityFromJson(const Json& j) { return Quantity{j.at("value").get<double>(), unitFromName(j.at("unit").get<std::string>())}; }

inline Json transformToJson(const Transform& t) { return Json{{"position", vec3ToJson(t.position)}, {"rotation_deg", vec3ToJson(t.rotation_deg)}, {"scale", vec3ToJson(t.scale)}}; }
inline Transform transformFromJson(const Json& j) { return Transform{vec3FromJson(j.at("position")), vec3FromJson(j.at("rotation_deg")), vec3FromJson(j.at("scale"))}; }

}  // namespace nexa::foundation
