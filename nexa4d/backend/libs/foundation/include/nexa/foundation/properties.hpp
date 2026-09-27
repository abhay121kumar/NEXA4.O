// nexa::foundation — typed properties. A Property is one of a closed set of typed values plus an open
// "json" alternative that preserves anything a future schema may add. Tagged JSON encoding {"t":..,"v":..}.
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <variant>
#include <vector>

#include "nexa/foundation/ids.hpp"
#include "nexa/foundation/math.hpp"
#include "nexa/foundation/serialization.hpp"
#include "nexa/foundation/units.hpp"

namespace nexa::foundation {

using Property = std::variant<bool, std::int64_t, double, std::string, Vec3, Quantity, std::vector<Id>, Json>;

inline std::string propertyTag(const Property& p) {
  switch (p.index()) {
    case 0: return "bool"; case 1: return "int"; case 2: return "double"; case 3: return "string";
    case 4: return "vec3"; case 5: return "quantity"; case 6: return "ids"; default: return "json";
  }
}

inline Json propertyToJson(const Property& p) {
  Json j; j["t"] = propertyTag(p);
  switch (p.index()) {
    case 0: j["v"] = std::get<bool>(p); break;
    case 1: j["v"] = std::get<std::int64_t>(p); break;
    case 2: j["v"] = std::get<double>(p); break;
    case 3: j["v"] = std::get<std::string>(p); break;
    case 4: j["v"] = vec3ToJson(std::get<Vec3>(p)); break;
    case 5: j["v"] = quantityToJson(std::get<Quantity>(p)); break;
    case 6: j["v"] = std::get<std::vector<Id>>(p); break;
    default: j["v"] = std::get<Json>(p); break;
  }
  return j;
}

inline Property propertyFromJson(const Json& j) {
  const std::string t = j.at("t").get<std::string>();
  const Json& v = j.at("v");
  if (t == "bool") return Property{v.get<bool>()};
  if (t == "int") return Property{v.get<std::int64_t>()};
  if (t == "double") return Property{v.get<double>()};
  if (t == "string") return Property{v.get<std::string>()};
  if (t == "vec3") return Property{vec3FromJson(v)};
  if (t == "quantity") return Property{quantityFromJson(v)};
  if (t == "ids") return Property{v.get<std::vector<Id>>()};
  return Property{v};   // "json" and any unknown tag: preserved verbatim
}

// numeric view of a property (double, int, quantity value); nullopt otherwise
inline bool propertyNumber(const Property& p, double& out) {
  if (auto* d = std::get_if<double>(&p)) { out = *d; return true; }
  if (auto* i = std::get_if<std::int64_t>(&p)) { out = static_cast<double>(*i); return true; }
  if (auto* q = std::get_if<Quantity>(&p)) { out = q->value; return true; }
  return false;
}

class PropertyBag {
 public:
  void set(const std::string& key, Property value) { items_[key] = std::move(value); }
  template <class T> const T* get(const std::string& key) const {
    auto it = items_.find(key); if (it == items_.end()) return nullptr; return std::get_if<T>(&it->second);
  }
  const Property* find(const std::string& key) const { auto it = items_.find(key); return it == items_.end() ? nullptr : &it->second; }
  Property* find(const std::string& key) { auto it = items_.find(key); return it == items_.end() ? nullptr : &it->second; }
  bool has(const std::string& key) const { return items_.count(key) != 0; }
  bool erase(const std::string& key) { return items_.erase(key) != 0; }
  bool empty() const { return items_.empty(); }
  std::size_t size() const { return items_.size(); }
  const std::map<std::string, Property>& items() const { return items_; }

  Json toJson() const { Json j = Json::object(); for (auto& [k, v] : items_) j[k] = propertyToJson(v); return j; }
  static PropertyBag fromJson(const Json& j) { PropertyBag b; for (auto it = j.begin(); it != j.end(); ++it) b.items_[it.key()] = propertyFromJson(it.value()); return b; }

 private:
  std::map<std::string, Property> items_;
};

}  // namespace nexa::foundation
