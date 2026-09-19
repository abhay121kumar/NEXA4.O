// Phase 1A compatibility tests - v1 -> v2 migration preserves information; old saved worlds load (written before the implementation).
// Usage: migration_tests.exe <v1-fixtures-dir> <result.json>
#include "nexa/world/world.hpp"
#include "nexa/world/migration.hpp"
#include "../support/harness.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>

using namespace nexa::foundation;
using namespace nexa::world;

// Information projection of a v1 document: everything a v1 world can express, as canonical JSON.
static Json projectV1(const Json& v1) {
  Json p = Json::object(); p["name"] = v1.at("name");
  Json ents = Json::array();
  for (const Json& e : v1.at("entities")) {
    Json q; q["id"] = e.at("id"); q["name"] = e.at("name"); q["category"] = e.at("category"); q["parent"] = e.at("parent"); q["children"] = e.at("children");
    q["geometry_type"] = e.at("geometry").at("type"); q["geometry_dims"] = e.at("geometry").at("dims"); q["geometry_ref"] = e.at("geometry").at("ref");
    q["geometry_local"] = e.at("geometry").at("local");
    q["material"] = e.at("material"); q["transform"] = e.at("transform"); q["state"] = e.at("state"); q["tags"] = e.at("tags");
    ents.push_back(q);
  }
  p["entities"] = ents;
  Json rels = Json::array(); for (const Json& r : v1.at("relations")) { Json q; q["id"] = r.at("id"); q["type"] = r.at("type"); q["from"] = r.at("from"); q["to"] = r.at("to"); q["attrs"] = r.at("attrs"); rels.push_back(q); }
  p["relations"] = rels;
  Json behs = Json::array(); for (const Json& b : v1.at("behaviours")) { Json q; q["id"] = b.at("id"); q["target"] = b.at("target"); q["type"] = b.at("type"); q["state_var"] = b.at("state_var"); q["params"] = b.at("params"); q["enabled"] = b.at("enabled"); behs.push_back(q); }
  p["behaviours"] = behs;
  Json tl; tl["duration_s"] = v1.at("timeline").at("duration_s"); tl["keys"] = v1.at("timeline").at("keys"); p["timeline"] = tl;
  return p;
}

// The same projection computed from a migrated v2 World through its public API.
static Json projectV2(const World& w) {
  Json p = Json::object(); p["name"] = w.name();
  Json ents = Json::array();
  for (auto& [id, e] : w.entities()) {
    Json q; q["id"] = id; q["name"] = e.name; q["category"] = e.category; q["parent"] = e.parent; q["children"] = e.children;
    auto gs = w.componentsOf(id, "geometry");
    if (gs.empty()) { q["geometry_type"] = "None"; q["geometry_dims"] = Json::object(); q["geometry_ref"] = ""; q["geometry_local"] = transformToJson(Transform{}); }
    else {
      const Component& g = w.component(gs[0]);
      q["geometry_type"] = *g.props.get<std::string>("primitive"); q["geometry_ref"] = g.props.get<std::string>("ref") ? *g.props.get<std::string>("ref") : "";
      Json dims = Json::object(); for (auto& [k, v] : g.props.items()) if (auto* qt = std::get_if<Quantity>(&v)) dims[k] = qt->value;
      q["geometry_dims"] = dims;
      Transform local; if (auto* o = g.props.get<Vec3>("offset")) local.position = *o; if (auto* r = g.props.get<Vec3>("offset_rotation_deg")) local.rotation_deg = *r; if (auto* s = g.props.get<Vec3>("offset_scale")) local.scale = *s;
      q["geometry_local"] = transformToJson(local);
    }
    auto ms = w.componentsOf(id, "material");
    Json m; if (ms.empty()) { m["name"] = ""; m["r"] = 0.8; m["g"] = 0.8; m["b"] = 0.8; m["roughness"] = 0.5; m["metallic"] = 0.0; m["density_kg_m3"] = 0.0; }
    else { const Component& mc = w.component(ms[0]); m["name"] = *mc.props.get<std::string>("name"); Vec3 c = *mc.props.get<Vec3>("color"); m["r"] = c.x; m["g"] = c.y; m["b"] = c.z; m["roughness"] = *mc.props.get<double>("roughness"); m["metallic"] = *mc.props.get<double>("metallic"); m["density_kg_m3"] = mc.props.get<Quantity>("density")->value; }
    q["material"] = m; q["transform"] = transformToJson(e.local);
    Json st = Json::object(); for (auto& [k, v] : e.state.items()) { Json vj; std::string tag = propertyTag(v); vj["t"] = (tag == "int" ? "int" : tag); vj["v"] = propertyToJson(v).at("v"); st[k] = vj; }
    q["state"] = st; q["tags"] = e.tags;
    ents.push_back(q);
  }
  p["entities"] = ents;
  Json rels = Json::array(); for (auto& [id, r] : w.relations()) { Json q; q["id"] = id; q["type"] = relationTypeName(r.type); q["from"] = r.from; q["to"] = r.to; q["attrs"] = r.attrs; rels.push_back(q); }
  p["relations"] = rels;
  Json behs = Json::array(); for (auto& [id, b] : w.behaviours()) { Json q; q["id"] = id; q["target"] = b.target; q["type"] = behaviourTypeName(b.type); q["state_var"] = b.state_var; q["params"] = b.params; q["enabled"] = b.enabled; behs.push_back(q); }
  p["behaviours"] = behs;
  Json tl; tl["duration_s"] = w.timeline().duration_s; Json keys = Json::array();
  for (auto& k : w.timeline().keys) { Json kj; kj["t"] = k.t; kj["target"] = k.target; kj["var"] = k.var; Json vj; vj["t"] = propertyTag(k.value); vj["v"] = propertyToJson(k.value).at("v"); kj["value"] = vj; keys.push_back(kj); }
  tl["keys"] = keys; p["timeline"] = tl;
  return p;
}

static std::string slurp(const std::filesystem::path& p) { std::ifstream in(p, std::ios::binary); std::stringstream ss; ss << in.rdbuf(); return ss.str(); }

// RUN 1 (2026-09-06) FAILED migrate.handwritten_v1_loads: a hand-typed v1 document writes integers (1, 0) where generated
// documents write doubles (1.0, 0.0). The information is identical; the projection compared JSON text. Correction of the
// measuring instrument, not of the criterion: numbers are normalised to double on BOTH sides before comparison.
static Json normalizeNumbers(const Json& j) {
  if (j.is_number_integer() || j.is_number_unsigned()) return Json(static_cast<double>(j.get<double>()));
  if (j.is_array()) { Json a = Json::array(); for (const Json& x : j) a.push_back(normalizeNumbers(x)); return a; }
  if (j.is_object()) { Json o = Json::object(); for (auto it = j.begin(); it != j.end(); ++it) o[it.key()] = normalizeNumbers(it.value()); return o; }
  return j;
}
static bool sameInformation(const Json& v1, const World& w) { return canonicalDump(normalizeNumbers(projectV1(v1))) == canonicalDump(normalizeNumbers(projectV2(w))); }

int main(int argc, char** argv) {
  nexa::test::Harness H;
  if (argc < 3) { std::fprintf(stderr, "usage: migration_tests <v1-dir> <result.json>\n"); return 2; }
  std::filesystem::path dir = argv[1]; const std::string result = argv[2];
  const char* files[] = {"stool.json", "room.json", "piston_assembly.json", "skeleton.json"};

  for (const char* f : files) {
    std::string tag = std::string("migrate.") + f;
    std::string text = slurp(dir / f);
    H.check(tag + ".v1_fixture_present", !text.empty(), (dir / f).string());
    if (text.empty()) continue;
    Json v1 = Json::parse(text);
    H.check(tag + ".detected_as_v1", migration::detectVersion(v1) == 1);
    World w = World::fromJson(v1);   // auto-migrates
    H.check(tag + ".loads_and_validates", w.validate().empty(), [&] { std::string s; for (auto& p : w.validate()) s += p.code + " "; return s; }());
    H.check(tag + ".information_preserved", sameInformation(v1, w));
    H.check(tag + ".now_v3_and_round_trips", World::fromString(w.dump()).canonicalDump() == w.canonicalDump() && w.dump().find("nexa-world-v3") != std::string::npos);
    // N3: a world from before origins exist carries legacy_unknown on every entity - never a fabricated origin
    H.check(tag + ".every_migrated_entity_has_a_legacy_unknown_origin", [&] { for (auto& [id, e] : w.entities()) { auto cs = w.componentsOf(id, "origin"); if (cs.size() != 1) return false; const auto* k = w.component(cs[0]).props.get<std::string>("origin_kind"); if (!k || *k != "legacy_unknown") return false; } return true; }());
    H.check(tag + ".ids_preserved", [&] { for (const Json& e : v1["entities"]) if (!w.hasEntity(e["id"].get<Id>())) return false; return w.peekNextId() >= v1["next_id"].get<Id>(); }());
  }

  // detection control: a v1 document with one material name dropped must NOT pass information preservation
  { Json v1 = Json::parse(slurp(dir / "stool.json")); Json tampered = v1; tampered["entities"][1]["material"]["name"] = "";
    World w = World::fromJson(tampered);
    H.control("migrate.control_dropped_field_detected", !sameInformation(v1, w)); }

  // a hand-written minimal v1 document (an "old saved world" not produced by our code) migrates too
  { Json minimal = Json::parse(R"({"format":"nexa-world-v1","name":"old","next_id":3,
      "entities":[{"id":1,"name":"thing","category":"x","parent":0,"children":[2],"geometry":{"type":"None","dims":{},"ref":"","local":{"position":{"x":0,"y":0,"z":0},"rotation_deg":{"x":0,"y":0,"z":0},"scale":{"x":1,"y":1,"z":1}}},"material":{"name":"","r":0.8,"g":0.8,"b":0.8,"roughness":0.5,"metallic":0.0,"density_kg_m3":0.0},"transform":{"position":{"x":0,"y":0,"z":0},"rotation_deg":{"x":0,"y":0,"z":0},"scale":{"x":1,"y":1,"z":1}},"state":{"n":{"t":"int","v":4}},"tags":["a"]},
                  {"id":2,"name":"part","category":"x.p","parent":1,"children":[],"geometry":{"type":"Box","dims":{"x":1,"y":2,"z":3},"ref":"","local":{"position":{"x":0,"y":0,"z":0},"rotation_deg":{"x":0,"y":0,"z":0},"scale":{"x":1,"y":1,"z":1}}},"material":{"name":"m","r":0.1,"g":0.2,"b":0.3,"roughness":0.4,"metallic":0.5,"density_kg_m3":6.0},"transform":{"position":{"x":0,"y":0,"z":0},"rotation_deg":{"x":0,"y":0,"z":0},"scale":{"x":1,"y":1,"z":1}},"state":{},"tags":[]}],
      "relations":[],"behaviours":[],"timeline":{"duration_s":0.0,"keys":[]}})");
    World w = World::fromJson(minimal);
    H.check("migrate.handwritten_v1_loads", w.entities().size() == 2 && w.validate().empty() && sameInformation(minimal, w));
    H.check("migrate.unknown_format_rejected", [&] { try { Json x = minimal; x["format"] = "nexa-world-v9"; World::fromJson(x); return false; } catch (const std::exception&) { return true; } }()); }

  return H.finish(result);
}
