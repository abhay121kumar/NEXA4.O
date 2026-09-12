// nexa::creation::procedural — the storey-envelope provider: a construction plan becomes a recognisable coarse building.
//
// This is a construction capability, chosen by the contents of a ConstructionPlan and never by what the thing is
// called. Given levels with elevations, a footprint, wall runs, hosted openings, stairs and a roof, it raises:
//
//   - a foundation slab under the lowest storey, when the plan names one
//   - one floor slab per storey at its elevation
//   - wall runs per storey, each split into pieces around its openings so a door or a window is a real gap with the
//     opening's panel standing in it (no CSG: a run with an opening is left piece, right piece, head piece, sill piece)
//   - a stair as a sloped flight from one storey's floor to the next
//   - a pitched roof as two sloped slabs over the top storey (or one flat slab)
//   - every part the plan could not lay out as a small block inside its storey, so it exists, can be found and changed
//
// Every entity traces to a graph part: a part's own entity carries its id as the plan key; derived pieces (a wall run,
// a run's segments, a roof's two halves) are children of that part's entity with keys "<part>/<piece>". Nothing here
// is measured: sizes are the plan's, and the plan says which were assumed.
#pragma once

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

#include "nexa/creation/templates.hpp"
#include "nexa/planning/capability.hpp"
#include "nexa/planning/construction_plan.hpp"

namespace nexa::creation::procedural {

using nexa::foundation::Json;
using nexa::planning::ConstructionPlan;
using nexa::planning::CreationPlan;
using nexa::planning::PlannedEntity;

class StoreyEnvelopeProvider final : public nexa::planning::IConstructionCapabilityProvider {
 public:
  nexa::planning::CapabilityDescriptor describe() const override {
    return {"storey-envelope", "1", {"levels", "slabs", "wall-runs", "openings", "stairs", "roof", "placed-inside"}, false, false};
  }
  double suitability(const ConstructionPlan& cp) const override { return cp.hasEnvelope() ? 1.0 : 0.0; }

  nexa::planning::PlanResult build(const ConstructionPlan& cp) override {
    nexa::planning::PlanResult r;
    if (!cp.hasEnvelope()) { r.error_code = "NO_ENVELOPE"; r.detail = "the construction plan has no storey or no footprint"; return r; }
    CreationPlan plan;
    plan.purpose = "a coarse constructed envelope of " + cp.subject;
    plan.strategy = "storeyed envelope: foundation, floor slabs, wall runs split around their openings, stairs, roof; parts without a layout placed inside their storey";
    plan.provider_id = describe().provider_id;
    const double X = cp.footprint.x_m, Y = cp.footprint.y_m;
    const double slabT = 0.25;
    double topZ = 0.0; for (const auto& L : cp.levels) topZ = std::max(topZ, L.elevation_m + L.height_m);
    std::map<std::string, Vec> worldOf;   // entity key -> its world position (unrotated parents), for local placement

    auto add = [&](const std::string& key, const std::string& name, const std::string& type, const std::string& parent, Json components, Vec world) {
      PlannedEntity e; e.key = key; e.name = name; e.semantic_type = type; e.parent_key = parent; e.components = std::move(components);
      const Vec p = parent.empty() ? Vec{} : worldOf[parent];
      if (!e.components.contains("placement")) e.components["placement"] = placement(world.x - p.x, world.y - p.y, world.z - p.z);
      else { e.components["placement"]["x"] = world.x - p.x; e.components["placement"]["y"] = world.y - p.y; e.components["placement"]["z"] = world.z - p.z; }
      worldOf[key] = world;
      plan.entities.push_back(std::move(e));
    };

    // ---- the thing itself
    add("root", cp.subject, cp.subject_type, "", Json{{"bounding", {{"x", X + 1.0}, {"y", Y + 1.0}, {"z", topZ + 2.0}}}, {"state", Json::object()}}, Vec{0, 0, topZ / 2.0});

    // ---- the foundation under the lowest storey
    if (!cp.foundation_part_id.empty())
      add(cp.foundation_part_id, cp.nameOf(cp.foundation_part_id), "understood.part", "root",
          Json{{"geometry", box(X + 0.4, Y + 0.4, 0.3)}, {"material", material(cp.materialOf(cp.foundation_part_id, "concrete"))}, {"state", Json::object()}},
          Vec{0, 0, -slabT - 0.15});

    // ---- one slab per storey
    std::map<int, std::string> levelKey;
    for (const auto& L : cp.levels) {
      levelKey[L.index] = L.part_id;
      add(L.part_id, L.name, "understood.part", "root",
          Json{{"geometry", box(X, Y, slabT)}, {"material", material(cp.materialOf(L.part_id, "concrete"))}, {"state", Json{{"elevation_m", L.elevation_m}, {"storey_height_m", L.height_m}}}},
          Vec{0, 0, L.elevation_m - slabT / 2.0});
    }

    // ---- wall parts (containers), their runs, and the openings in them
    std::map<std::string, std::vector<const nexa::planning::Opening*>> openingsOf;
    for (const auto& o : cp.openings) openingsOf[o.wall_id].push_back(&o);
    for (const auto& w : cp.walls) {
      // the run belongs to a wall part (one container entity) or to its storey (the slab)
      const bool ownedByLevel = std::any_of(cp.levels.begin(), cp.levels.end(), [&](const nexa::planning::Level& L) { return L.part_id == w.part_id; });
      if (!ownedByLevel && !worldOf.count(w.part_id))
        add(w.part_id, cp.nameOf(w.part_id), "understood.part", "root", Json{{"bounding", {{"x", X}, {"y", Y}, {"z", topZ}}}, {"state", Json::object()}}, Vec{0, 0, topZ / 2.0});
      const double dx = w.x1 - w.x0, dy = w.y1 - w.y0, len = std::hypot(dx, dy);
      const double yawDeg = std::atan2(dy, dx) * 180.0 / kPi;
      const nexa::planning::Level& L = cp.levels[static_cast<std::size_t>(std::clamp(w.level, 0, static_cast<int>(cp.levels.size()) - 1))];
      const Vec centre{(w.x0 + w.x1) / 2.0, (w.y0 + w.y1) / 2.0, L.elevation_m + w.height_m / 2.0};
      const std::string wallMaterial = cp.materialOf(w.part_id, "plaster");
      auto runIt = openingsOf.find(w.id);
      if (runIt == openingsOf.end() || runIt->second.empty()) {
        Json c{{"geometry", box(len, w.thickness_m, w.height_m)}, {"material", material(wallMaterial)}, {"state", Json::object()}, {"placement", placement(0, 0, 0, 0, 0, yawDeg)}};
        add(w.id, w.side + " wall, storey " + std::to_string(w.level + 1), "understood.piece", w.part_id, c, centre);
        continue;
      }
      // a run with openings: a container turned along the run, its pieces and panels placed along its own x axis
      add(w.id, w.side + " wall, storey " + std::to_string(w.level + 1), "understood.piece", w.part_id,
          Json{{"bounding", {{"x", len}, {"y", w.thickness_m}, {"z", w.height_m}}}, {"state", Json::object()}, {"placement", placement(0, 0, 0, 0, 0, yawDeg)}}, centre);
      std::vector<const nexa::planning::Opening*> list = runIt->second;
      std::sort(list.begin(), list.end(), [](const nexa::planning::Opening* a, const nexa::planning::Opening* b) { return a->offset_m < b->offset_m; });
      double cursor = 0.0; int k = 0;
      auto piece = [&](const std::string& suffix, double x0, double x1, double z0, double z1) {
        if (x1 - x0 <= 0.01 || z1 - z0 <= 0.01) return;
        PlannedEntity e; e.key = w.id + "/" + suffix; e.name = suffix + " of the " + w.side + " wall"; e.semantic_type = "understood.piece"; e.parent_key = w.id;
        e.components = Json{{"geometry", box(x1 - x0, w.thickness_m, z1 - z0)}, {"material", material(wallMaterial)}, {"state", Json::object()},
                            {"placement", placement((x0 + x1) / 2.0 - len / 2.0, 0.0, (z0 + z1) / 2.0 - w.height_m / 2.0)}};
        plan.entities.push_back(std::move(e));
      };
      for (const auto* o : list) {
        const double x0 = std::clamp(o->offset_m, 0.0, len), x1 = std::clamp(o->offset_m + o->width_m, 0.0, len);
        const double z0 = std::clamp(o->sill_m, 0.0, w.height_m), z1 = std::clamp(o->sill_m + o->height_m, 0.0, w.height_m);
        piece("segment " + std::to_string(++k), cursor, x0, 0.0, w.height_m);
        piece("head " + std::to_string(k), x0, x1, z1, w.height_m);
        piece("sill " + std::to_string(k), x0, x1, 0.0, z0);
        // the opening's own panel stands in the gap: a door leaf or a window pane, keyed by the graph part
        PlannedEntity p; p.key = o->part_id; p.name = cp.nameOf(o->part_id.substr(0, o->part_id.find('#'))); p.semantic_type = "understood.part"; p.parent_key = w.id;
        if (o->part_id.find('#') != std::string::npos) p.name += " " + o->part_id.substr(o->part_id.find('#') + 1);
        const std::string panelMaterial = o->kind == "door" ? "wood" : o->kind == "window" ? "glass" : "plain";
        p.components = Json{{"geometry", box(std::max(0.05, x1 - x0 - 0.05), w.thickness_m * 0.3, std::max(0.05, z1 - z0 - 0.05))}, {"material", material(cp.materialOf(p.key, panelMaterial))},
                            {"state", Json{{"kind", o->kind}, {"open_deg", 0.0}}}, {"placement", placement((x0 + x1) / 2.0 - len / 2.0, 0.0, (z0 + z1) / 2.0 - w.height_m / 2.0)}};
        plan.entities.push_back(std::move(p));
        cursor = x1;
      }
      piece("segment " + std::to_string(++k), cursor, len, 0.0, w.height_m);
    }

    // ---- stairs: a sloped flight from one floor to the next
    for (const auto& s : cp.stairs) {
      const auto lower = std::find_if(cp.levels.begin(), cp.levels.end(), [&](const nexa::planning::Level& L) { return L.index == s.from_level; });
      const auto upper = std::find_if(cp.levels.begin(), cp.levels.end(), [&](const nexa::planning::Level& L) { return L.index == s.to_level; });
      if (lower == cp.levels.end() || upper == cp.levels.end()) continue;
      const double rise = upper->elevation_m - lower->elevation_m, run = std::max(0.5, s.run_m);
      const double length = std::hypot(run, rise), pitchDeg = -std::atan2(rise, run) * 180.0 / kPi;
      Json c{{"geometry", box(length, s.width_m, 0.2)}, {"material", material(cp.materialOf(s.part_id, "wood"))}, {"state", Json{{"rise_m", rise}, {"run_m", run}}},
             {"placement", placement(0, 0, 0, 0, pitchDeg, 0)}};
      add(s.part_id, cp.nameOf(s.part_id), "understood.part", "root", c, Vec{s.x_m + run / 2.0, s.y_m, lower->elevation_m + rise / 2.0});
    }

    // ---- the roof over the top storey
    if (cp.roof) {
      const auto& R = *cp.roof;
      add(R.part_id, cp.nameOf(R.part_id), "understood.part", "root", Json{{"bounding", {{"x", X + 2 * R.overhang_m}, {"y", Y + 2 * R.overhang_m}, {"z", 1.0}}}, {"state", Json{{"pitch_deg", R.pitch_deg}}}}, Vec{0, 0, topZ});
      const std::string tile = cp.materialOf(R.part_id, "tile");
      if (R.kind == "flat") {
        PlannedEntity e; e.key = R.part_id + "/deck"; e.name = "roof deck"; e.semantic_type = "understood.piece"; e.parent_key = R.part_id;
        e.components = Json{{"geometry", box(X + 2 * R.overhang_m, Y + 2 * R.overhang_m, R.thickness_m)}, {"material", material(tile)}, {"state", Json::object()}, {"placement", placement(0, 0, R.thickness_m / 2.0)}};
        plan.entities.push_back(std::move(e));
      } else {
        const double half = X / 2.0 + R.overhang_m, pitch = R.pitch_deg * kPi / 180.0;
        const double rise = half * std::tan(pitch), slope = half / std::cos(pitch);
        for (int side = -1; side <= 1; side += 2) {
          PlannedEntity e; e.key = R.part_id + (side < 0 ? "/west slope" : "/east slope"); e.name = std::string(side < 0 ? "west" : "east") + " slope of the roof";
          e.semantic_type = "understood.piece"; e.parent_key = R.part_id;
          e.components = Json{{"geometry", box(slope, Y + 2 * R.overhang_m, R.thickness_m)}, {"material", material(tile)}, {"state", Json::object()},
                              {"placement", placement(side * half / 2.0, 0.0, rise / 2.0, 0.0, side * R.pitch_deg, 0.0)}};
          plan.entities.push_back(std::move(e));
        }
      }
    }

    // ---- parts with no layout of their own: small blocks inside their storey, in a row
    std::map<int, int> slot;
    for (const auto& p : cp.placed) {
      const auto L = std::find_if(cp.levels.begin(), cp.levels.end(), [&](const nexa::planning::Level& l) { return l.index == p.level; });
      const nexa::planning::Level& level = L == cp.levels.end() ? cp.levels.front() : *L;
      const int n = slot[level.index]++;
      const double x = -X / 2.0 + 1.0 + (n % std::max(1, static_cast<int>(X - 1.5))) * 1.0, y = -Y / 2.0 + 1.0 + (n / std::max(1, static_cast<int>(X - 1.5))) * 1.0;
      add(p.part_id, cp.nameOf(p.part_id), "understood.part", level.part_id,
          Json{{"geometry", box(0.4, 0.4, 0.4)}, {"material", material(cp.materialOf(p.part_id, "plain"))}, {"state", Json{{"placed_inside", true}}}},
          Vec{std::min(x, X / 2.0 - 0.5), std::min(y, Y / 2.0 - 0.5), level.elevation_m + 0.2});
    }

    plan.assumptions = cp.assumptions;
    plan.assumptions.insert(plan.assumptions.begin(), "This is a coarse constructed envelope: slabs, wall runs with openings, stairs and a roof from the understanding's roles and relations. Nothing here was measured.");
    plan.limitations = cp.limitations;
    plan.timeline = Json{{"duration_s", 1.0}, {"states", Json::array({namedState("as understood", 0.0)})}};
    r.ok = true; r.plan = std::move(plan);
    return r;
  }

 private:
  struct Vec { double x = 0, y = 0, z = 0; };
};

}  // namespace nexa::creation::procedural
