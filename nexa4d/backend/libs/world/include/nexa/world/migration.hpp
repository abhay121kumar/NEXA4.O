// nexa::world — schema versions and migrations. v1 = Phase 1 single-header format; v2 = Phase 1A component model;
// v3 (checkpoint N3) = every entity carries an origin component. A v2 entity is migrated to `legacy_unknown`, never to
// a fabricated origin.
#pragma once
#include <cstdint>
#include <set>
#include <stdexcept>
#include <string>

#include "nexa/foundation/serialization.hpp"

namespace nexa::world::migration {

using foundation::Json;

inline std::uint32_t detectVersion(const Json& doc) {
  const std::string f = doc.value("format", std::string{});
  if (f == "nexa-world-v1") return 1;
  if (f == "nexa-world-v2") return 2;
  if (f == "nexa-world-v3") return 3;
  throw std::invalid_argument("unsupported world format: " + f);
}

// v1 -> v2: geometry and material become components; state values keep their tags; ids are preserved;
// new component ids are allocated from the document's own next_id so no id is ever reused.
inline Json migrateV1ToV2(const Json& v1) {
  Json out;
  out["format"] = "nexa-world-v2"; out["schema_version"] = 2; out["name"] = v1.at("name");
  std::uint64_t nextId = v1.at("next_id").get<std::uint64_t>();
  Json entities = Json::array(), components = Json::array();
  auto isIdentity = [](const Json& t) {
    return t.at("position").at("x").get<double>() == 0 && t.at("position").at("y").get<double>() == 0 && t.at("position").at("z").get<double>() == 0 &&
           t.at("rotation_deg").at("x").get<double>() == 0 && t.at("rotation_deg").at("y").get<double>() == 0 && t.at("rotation_deg").at("z").get<double>() == 0 &&
           t.at("scale").at("x").get<double>() == 1 && t.at("scale").at("y").get<double>() == 1 && t.at("scale").at("z").get<double>() == 1;
  };
  for (const Json& e : v1.at("entities")) {
    Json ne; ne["id"] = e.at("id"); ne["name"] = e.at("name"); ne["category"] = e.at("category"); ne["parent"] = e.at("parent"); ne["children"] = e.at("children");
    ne["local"] = e.at("transform"); ne["state"] = e.at("state"); ne["tags"] = e.at("tags");
    Json comps = Json::array();
    const Json& g = e.at("geometry");
    bool hasGeom = g.at("type").get<std::string>() != "None" || !g.at("dims").empty() || !g.at("ref").get<std::string>().empty() || !isIdentity(g.at("local"));
    if (hasGeom) {
      Json c; c["id"] = nextId++; c["owner"] = e.at("id"); c["type"] = "geometry"; c["schema_version"] = 1;
      Json props = Json::object();
      props["primitive"] = Json{{"t", "string"}, {"v", g.at("type")}};
      props["ref"] = Json{{"t", "string"}, {"v", g.at("ref")}};
      for (auto it = g.at("dims").begin(); it != g.at("dims").end(); ++it) props[it.key()] = Json{{"t", "quantity"}, {"v", Json{{"value", it.value()}, {"unit", "m"}}}};
      props["offset"] = Json{{"t", "vec3"}, {"v", g.at("local").at("position")}};
      props["offset_rotation_deg"] = Json{{"t", "vec3"}, {"v", g.at("local").at("rotation_deg")}};
      props["offset_scale"] = Json{{"t", "vec3"}, {"v", g.at("local").at("scale")}};
      c["props"] = props; c["extra"] = Json::object();
      components.push_back(c); comps.push_back(c["id"]);
    }
    const Json& m = e.at("material");
    bool defaultMat = m.at("name").get<std::string>().empty() && m.at("r").get<double>() == 0.8 && m.at("g").get<double>() == 0.8 && m.at("b").get<double>() == 0.8 &&
                      m.at("roughness").get<double>() == 0.5 && m.at("metallic").get<double>() == 0.0 && m.at("density_kg_m3").get<double>() == 0.0;
    if (!defaultMat) {
      Json c; c["id"] = nextId++; c["owner"] = e.at("id"); c["type"] = "material"; c["schema_version"] = 1;
      Json props = Json::object();
      props["name"] = Json{{"t", "string"}, {"v", m.at("name")}};
      props["color"] = Json{{"t", "vec3"}, {"v", Json{{"x", m.at("r")}, {"y", m.at("g")}, {"z", m.at("b")}}}};
      props["roughness"] = Json{{"t", "double"}, {"v", m.at("roughness")}};
      props["metallic"] = Json{{"t", "double"}, {"v", m.at("metallic")}};
      props["density"] = Json{{"t", "quantity"}, {"v", Json{{"value", m.at("density_kg_m3")}, {"unit", "kg/m3"}}}};
      c["props"] = props; c["extra"] = Json::object();
      components.push_back(c); comps.push_back(c["id"]);
    }
    ne["components"] = comps;
    entities.push_back(ne);
  }
  out["entities"] = entities; out["components"] = components;
  Json rels = Json::array();
  for (const Json& r : v1.at("relations")) { Json nr = r; nr["custom_type"] = ""; rels.push_back(nr); }
  out["relations"] = rels;
  out["behaviours"] = v1.at("behaviours");
  out["constraints"] = Json::array(); out["dependencies"] = Json::array();
  Json tl = v1.at("timeline"); tl["events"] = Json::array(); out["timeline"] = tl;
  out["next_id"] = nextId;
  out["meta"] = Json{{"transaction_number", 0}};
  return out;
}

// v2 -> v3: an origin component for every entity that has none, of kind legacy_unknown with no provider, no semantic
// entity and confidence 0. Nothing else changes; ids are preserved; new component ids come from next_id.
inline Json migrateV2ToV3(const Json& v2) {
  Json out = v2;
  out["format"] = "nexa-world-v3"; out["schema_version"] = 3;
  std::uint64_t nextId = v2.at("next_id").get<std::uint64_t>();
  std::set<std::uint64_t> haveOrigin;
  for (const Json& c : v2.value("components", Json::array())) if (c.value("type", std::string()) == "origin") haveOrigin.insert(c.at("owner").get<std::uint64_t>());
  auto str = [](const std::string& v) { return Json{{"t", "string"}, {"v", v}}; };
  for (Json& e : out["entities"]) {
    const std::uint64_t id = e.at("id").get<std::uint64_t>();
    if (haveOrigin.count(id)) continue;
    Json c; c["id"] = nextId++; c["owner"] = id; c["type"] = "origin"; c["schema_version"] = 1; c["extra"] = Json::object();
    Json props;
    props["origin_id"] = str("legacy/" + std::to_string(id)); props["origin_kind"] = str("legacy_unknown"); props["semantic_entity_id"] = str("");
    props["source_claim_ids"] = Json{{"t", "json"}, {"v", Json::array()}};
    props["provider_id"] = str(""); props["provider_version"] = str(""); props["assumption_id"] = str("");
    props["confidence"] = Json{{"t", "double"}, {"v", 0.0}}; props["generation_revision"] = Json{{"t", "int"}, {"v", 0}};
    c["props"] = props;
    out["components"].push_back(c);
    if (!e.contains("components") || !e["components"].is_array()) e["components"] = Json::array();
    e["components"].push_back(c["id"]);
  }
  out["next_id"] = nextId;
  return out;
}

inline Json migrateToCurrent(const Json& doc) {
  std::uint32_t v = detectVersion(doc);
  Json cur = doc;
  if (v == 1) { cur = migrateV1ToV2(cur); v = 2; }
  if (v == 2) { cur = migrateV2ToV3(cur); v = 3; }
  return cur;
}

}  // namespace nexa::world::migration
