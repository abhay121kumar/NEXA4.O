// nexa::creation::procedural — what a planned house is made of, measured on its own plan (2026-11-08, the owner: a price
// list of everything bought, "which ever store give better deal"; docs/roadmap/NEXA-STORE-PRICE-LIST-AND-REFERENCE-LOOK-
// 2026-11-08.md section 2).
//
// Quantities only, never prices: the bill of materials (nexa/revision/bill_of_materials.hpp) turns them into materials,
// labour and money from data. Two kinds of measure, both from the plan's own numbers (mistake 169's rule: a quantity is
// computed in the backend from the plan, the view never defines one):
//   - as drawn: every planned piece's box, by its layer and its material - its volume and its largest face. Walls are
//     drawn split around their openings, so a wall's volume is already net of them.
//   - as planned: what the construction plan counts - the openings with their sizes, the fittings by kind, the pipe and
//     cable runs by system and bore with their lengths, the stairs.
// Generic: the layers, materials, kinds and systems are the plan's own words; nothing here names a house or a room.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <utility>

#include "nexa/foundation/serialization.hpp"
#include "nexa/planning/construction_plan.hpp"
#include "nexa/planning/plan.hpp"

namespace nexa::creation::procedural {

namespace quantities_detail {
inline double num(const nexa::foundation::Json& o, const char* k) { return o.is_object() && o.contains(k) && o.at(k).is_number() ? o.at(k).get<double>() : 0.0; }
inline double round3(double v) { return std::round(v * 1000.0) / 1000.0; }
inline std::string boreWords(double bore_m) { char b[32]; std::snprintf(b, sizeof b, "%.0f mm", bore_m * 1000.0); return b; }
}  // namespace quantities_detail

/**
 * The quantities of a plan, as JSON: {"drawn": {"<layer>|<material>": {"pieces", "volume_m3", "face_m2"}},
 * "openings": [{"kind", "width_m", "height_m", "count", "area_m2", "frame", "glass"}], "fittings": {"<kind>": n},
 * "runs": [{"system", "bore", "length_m", "pieces"}], "flights": [{"width_m", "run_m"}], "levels": n}.
 */
inline nexa::foundation::Json quantitiesOf(const nexa::planning::ConstructionPlan& cp, const nexa::planning::CreationPlan& plan) {
  using nexa::foundation::Json;
  using namespace quantities_detail;
  Json out = Json::object();
  // as drawn: every box, by layer and material
  std::map<std::string, std::pair<int, std::pair<double, double>>> drawn;
  for (const auto& e : plan.entities) {
    if (!e.components.is_object() || !e.components.contains("geometry") || !e.components.at("geometry").is_object()) continue;
    const Json& gm = e.components.at("geometry");
    if (gm.value("primitive", std::string()) != "box") continue;
    const std::string layer = e.components.contains("detail") && e.components.at("detail").is_object() ? e.components.at("detail").value("layer", std::string()) : std::string();
    const std::string material = e.components.contains("material") && e.components.at("material").is_object() ? e.components.at("material").value("name", std::string()) : std::string();
    if (layer.empty() && material.empty()) continue;
    const double x = num(gm, "x"), y = num(gm, "y"), z = num(gm, "z");
    auto& [pieces, measure] = drawn[layer + "|" + material];
    ++pieces; measure.first += x * y * z; measure.second += std::max({x * y, x * z, y * z});
  }
  Json d = Json::object();
  for (const auto& [key, v] : drawn) d[key] = Json{{"pieces", v.first}, {"volume_m3", round3(v.second.first)}, {"face_m2", round3(v.second.second)}};
  out["drawn"] = d;
  // as planned: openings of one kind and size together
  std::map<std::string, Json> openings;
  for (const auto& o : cp.openings) {
    char sameKind[160]; std::snprintf(sameKind, sizeof sameKind, "%s|%.2f|%.2f|%s|%d", o.kind.c_str(), o.width_m, o.height_m, o.frame_material.c_str(), o.see_through ? 1 : 0);
    Json& group = openings[sameKind];
    if (group.is_null()) group = Json{{"kind", o.kind}, {"width_m", o.width_m}, {"height_m", o.height_m}, {"frame", o.frame_material}, {"glass", o.see_through || o.kind == "window"}, {"count", 0}, {"area_m2", 0.0}};
    group["count"] = group["count"].get<int>() + 1;
    group["area_m2"] = round3(group["area_m2"].get<double>() + o.width_m * o.height_m);
  }
  Json op = Json::array(); for (const auto& entry : openings) op.push_back(entry.second);
  out["openings"] = op;
  std::map<std::string, int> fittings;
  for (const auto& f : cp.fittings) ++fittings[f.kind];
  out["fittings"] = fittings;
  std::map<std::string, std::pair<double, int>> runs;
  for (const auto& r : cp.runs) {
    const double dx = r.to.x - r.from.x, dy = r.to.y - r.from.y, dz = r.to.z - r.from.z;
    auto& [length, pieces] = runs[r.system_id + "|" + boreWords(r.bore_m)];
    length += std::sqrt(dx * dx + dy * dy + dz * dz); ++pieces;
  }
  Json rs = Json::array();
  for (const auto& [key, v] : runs) rs.push_back(Json{{"system", key.substr(0, key.find('|'))}, {"bore", key.substr(key.find('|') + 1)}, {"length_m", round3(v.first)}, {"pieces", v.second}});
  out["runs"] = rs;
  Json st = Json::array(); for (const auto& s : cp.stairs) st.push_back(Json{{"width_m", s.width_m}, {"run_m", s.run_m}});
  out["flights"] = st;
  out["levels"] = static_cast<int>(cp.levels.size());
  return out;
}

}  // namespace nexa::creation::procedural
