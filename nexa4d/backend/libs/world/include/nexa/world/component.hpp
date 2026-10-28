// nexa::world — components: typed, schema-described, extensible. Unknown component types are preserved verbatim.
#pragma once
#include <cstdint>
#include <map>
#include <string>

#include "nexa/foundation/ids.hpp"
#include "nexa/foundation/properties.hpp"

namespace nexa::world {

using foundation::Id; using foundation::kNoId; using foundation::Json; using foundation::PropertyBag;

struct ComponentSchema {
  std::string type;
  std::uint32_t version = 1;
  std::map<std::string, std::string> required;   // property key -> property tag ("string","double","quantity","vec3","int","bool","ids","json")
};

class ComponentSchemaRegistry {
 public:
  void add(ComponentSchema s) { schemas_[s.type] = std::move(s); }
  const ComponentSchema* find(const std::string& type) const { auto it = schemas_.find(type); return it == schemas_.end() ? nullptr : &it->second; }
  const std::map<std::string, ComponentSchema>& all() const { return schemas_; }

  static const ComponentSchemaRegistry& builtin() {
    static const ComponentSchemaRegistry r = [] {
      ComponentSchemaRegistry x;
      x.add({"geometry", 1, {{"primitive", "string"}}});   // dimensions are quantities; offset*, ref optional
      x.add({"material", 1, {{"name", "string"}}});
      x.add({"asset_ref", 1, {{"uri", "string"}}});
      x.add({"origin", 1, {{"origin_kind", "string"}}});   // N3: where the entity came from (see origin.hpp)
      // the synthesiser's detail stage has written this since the templates ("finish"); the view reads it since 2026-10-27
      // (the layer a piece belongs to, the flow step of a service piece, the pivot a blade turns on). No key is required.
      x.add({"detail", 1, {}});
      return x;
    }();
    return r;
  }

 private:
  std::map<std::string, ComponentSchema> schemas_;
};

struct Component {
  Id id = kNoId;
  Id owner = kNoId;
  std::string type;
  std::uint32_t schema_version = 1;
  PropertyBag props;
  Json extra = Json::object();            // opaque payload for producers/adapters; preserved verbatim
  Json unknown_fields = Json::object();   // top-level keys this version does not know; re-emitted on save
};

}  // namespace nexa::world
