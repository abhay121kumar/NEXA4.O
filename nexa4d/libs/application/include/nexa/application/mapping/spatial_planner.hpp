// nexa::application::mapping — the spatial planner: from a validated physical graph to a construction plan.
//
// The graph knows roles (level, opening, circulation, structural element), relations (above, supports, opens_through,
// connects, contains) and the few sizes a model estimated. This planner turns that into levels with elevations, a
// footprint, wall runs, hosted openings, stairs between levels and a roof - generic construction concepts - using only
// what the graph says, and writing down every default it had to assume. It never looks at what the thing is called:
// the same code plans a home, a school or a barn, and yields no envelope at all for an engine, because nothing in an
// engine has the role 'level'.
//
// Rules:
//   - a level is a part with role level; levels are ordered by 'above'/'below' relations, else by the answer's order
//     (recorded as an assumption); storey height comes from the level's stated height when it is one, else a default
//   - the footprint comes from the largest stated length and width among levels, foundation and walls, else a default
//   - the foundation is the structural element at the bottom of the 'supports' chain, or 'below' the lowest level
//   - the roof is the element 'above' the top level that is not itself a level
//   - wall parts are the structural elements something 'opens_through' or that 'support' a level; without one, the
//     envelope's walls belong to their level
//   - an opening's kind (door, window) is construction vocabulary read from its name; its host is the wall it opens
//     through, else the wall it is attached to, else the first wall run of its level
//   - a stair joins the two levels it 'connects'; failing that, the two lowest
//   - everything else is placed inside its level, and the plan says which parts those were and why
#pragma once

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "nexa/application/derivations.hpp"
#include "nexa/knowledge/graph.hpp"
#include "nexa/knowledge/validator.hpp"
#include "nexa/planning/construction_plan.hpp"

namespace nexa::application::mapping {

struct SpatialDefaults {
  double footprint_x_m = 8.0, footprint_y_m = 6.0;   // a modest storeyed building when nothing was sized
  double storey_height_m = 2.7, wall_thickness_m = 0.25, slab_thickness_m = 0.25;
  double min_storey_m = 2.0, max_storey_m = 6.0;     // a stated "height" outside this is not a storey height
  double min_plan_m = 2.0, max_plan_m = 100.0;
  int max_opening_copies = 8;
};

namespace spatial_detail {
using nexa::knowledge::Measure;
using nexa::knowledge::PartRole;
using nexa::knowledge::PhysicalGraph;
using nexa::knowledge::PhysicalPart;
using nexa::knowledge::PhysicalRelation;
using nexa::knowledge::RelationType;

inline bool hasWord(const PhysicalPart& p, std::initializer_list<const char*> words) {
  const auto have = nexa::knowledge::detail::wordsOf(p.name + " " + p.id);
  for (const char* w : words) for (const auto& h : have) if (nexa::knowledge::detail::sameWord(w, h)) return true;
  return false;
}
inline double stated(const PhysicalGraph& g, const std::string& id, Measure m) {
  double best = 0.0;
  for (const auto& d : g.dimensions) if (d.part == id && d.measure == m && std::isfinite(d.si()) && d.si() > best) best = d.si();
  return best;
}
inline bool related(const PhysicalGraph& g, const std::string& from, RelationType t, const std::string& to) {
  for (const auto& r : g.relationships) if (r.from == from && r.to == to && r.type == t) return true;
  return false;
}
inline std::vector<std::string> targetsOf(const PhysicalGraph& g, const std::string& from, RelationType t) {
  std::vector<std::string> out; for (const auto& r : g.relationships) if (r.from == from && r.type == t) out.push_back(r.to); return out;
}
inline std::vector<std::string> sourcesOf(const PhysicalGraph& g, const std::string& to, RelationType t) {
  std::vector<std::string> out; for (const auto& r : g.relationships) if (r.to == to && r.type == t) out.push_back(r.from); return out;
}
}  // namespace spatial_detail

inline nexa::planning::ConstructionPlan planConstruction(const nexa::knowledge::ValidatedPhysicalGraph& understanding, const SpatialDefaults& d = {}) {
  using namespace spatial_detail;
  using nexa::planning::ConstructionPlan;
  const PhysicalGraph& g = understanding.graph;
  ConstructionPlan cp;
  cp.subject = g.subject.empty() ? g.requested_subject : g.subject;
  cp.subject_type = "understood." + nexa::knowledge::detail::slugify(cp.subject.empty() ? "thing" : cp.subject);
  for (const auto& p : g.parts) { cp.names[p.id] = p.name; if (!p.material.empty()) cp.materials[p.id] = p.material; }

  // ---- levels, lowest first
  std::vector<const PhysicalPart*> levelParts;   // by role, or by a storey name in a file saved before the derivation existed
  for (const auto& p : g.parts) if (p.role == PartRole::Level || derive_detail::isStoreyByName(p)) levelParts.push_back(&p);
  if (levelParts.empty()) {
    cp.limitations.push_back("no part has the role 'level', so no storeyed envelope can be raised from this understanding");
    return cp;
  }
  std::set<std::string> levelIds; for (const auto* p : levelParts) levelIds.insert(p->id);
  auto isAbove = [&](const std::string& a, const std::string& b) { return related(g, a, RelationType::Above, b) || related(g, b, RelationType::Below, a); };
  std::vector<const PhysicalPart*> ordered; bool anyOrder = false;
  {
    std::vector<const PhysicalPart*> remaining = levelParts;
    while (!remaining.empty()) {
      // the lowest remaining level is one that is above none of the others
      auto it = std::find_if(remaining.begin(), remaining.end(), [&](const PhysicalPart* a) {
        return std::none_of(remaining.begin(), remaining.end(), [&](const PhysicalPart* b) { return a != b && isAbove(a->id, b->id); }); });
      if (it == remaining.end()) it = remaining.begin();   // a contradiction in the relations: keep the answer's order
      ordered.push_back(*it); remaining.erase(it);
    }
    for (const auto* a : levelParts) for (const auto* b : levelParts) if (a != b && isAbove(a->id, b->id)) anyOrder = true;
  }
  if (!anyOrder && levelParts.size() > 1) {
    // ordinal names (basement, ground, first, second, ..., top) order the storeys when the relations did not
    std::vector<std::pair<double, const PhysicalPart*>> byName;
    for (const auto* p : ordered) if (auto o = derive_detail::storeyOrdinal(p->name)) byName.push_back({*o, p});
    if (byName.size() >= 2) {
      std::stable_sort(byName.begin(), byName.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
      std::vector<const PhysicalPart*> named; for (const auto& [o, p] : byName) named.push_back(p);
      std::vector<const PhysicalPart*> rest; for (const auto* p : ordered) if (std::find(named.begin(), named.end(), p) == named.end()) rest.push_back(p);
      ordered = named; ordered.insert(ordered.end(), rest.begin(), rest.end());
      cp.assumptions.push_back("the storeys are stacked by the ordinals in their names (ground, first, ...); no 'above' relation ordered them");
    } else {
      cp.assumptions.push_back("the storeys are stacked in the order the answer listed them; no 'above' relation ordered them");
    }
  }
  double z = 0.0; bool defaultHeight = false;
  for (std::size_t i = 0; i < ordered.size(); ++i) {
    nexa::planning::Level L; L.part_id = ordered[i]->id; L.name = ordered[i]->name; L.index = static_cast<int>(i); L.elevation_m = z;
    const double h = stated(g, L.part_id, Measure::Height);
    if (h >= d.min_storey_m && h <= d.max_storey_m) L.height_m = h; else { L.height_m = d.storey_height_m; defaultHeight = true; }
    z += L.height_m;
    cp.levels.push_back(L);
  }
  if (defaultHeight) cp.assumptions.push_back("storey height " + std::to_string(d.storey_height_m).substr(0, 3) + " m where the understanding stated none");

  // ---- the foundation and the roof: by relations first, then by the construction words in the names. The owner's run
  //      of 22:47 had "foundation" with no relations and floor joists at the bottom of the supports chain; relations
  //      alone made the joists the foundation. Words like foundation, footing, roof, truss are construction vocabulary,
  //      not a category, and which rule decided is written into the assumptions.
  auto isStructureLike = [&](const PhysicalPart& p) { return p.role == PartRole::StructuralElement || p.role == PartRole::Unknown; };
  auto notEnvelopeRole = [&](const PhysicalPart& p) { return p.role == PartRole::Level || p.role == PartRole::Opening || p.role == PartRole::Circulation; };
  std::string foundation, roof, how;
  for (const auto& p : g.parts) {   // 1. what is below the lowest storey
    if (notEnvelopeRole(p)) continue;
    if (related(g, p.id, RelationType::Below, ordered.front()->id) || related(g, ordered.front()->id, RelationType::Above, p.id)) { foundation = p.id; how = "below the lowest storey"; break; }
  }
  if (foundation.empty()) for (const auto& p : g.parts) {   // 2. named as one
    if (notEnvelopeRole(p) || !isStructureLike(p)) continue;
    if (hasWord(p, {"foundation", "foundations", "footing", "footings", "plinth"})) { foundation = p.id; how = "named as the foundation"; break; }
  }
  if (foundation.empty()) for (const auto& p : g.parts) {   // 3. the bottom of a supports chain that carries a storey
    if (notEnvelopeRole(p) || !isStructureLike(p)) continue;
    bool carriesAStorey = false; for (const auto& t : targetsOf(g, p.id, RelationType::Supports)) if (levelIds.count(t)) carriesAStorey = true;
    if (carriesAStorey && sourcesOf(g, p.id, RelationType::Supports).empty()) { foundation = p.id; how = "at the bottom of the supports chain"; break; }
  }
  if (!foundation.empty() && how != "below the lowest storey") cp.assumptions.push_back("'" + cp.nameOf(foundation) + "' is taken as the foundation: " + how);
  for (const auto& p : g.parts) {   // the roof: above the top storey, else named as one (structure first, then a covering)
    if (p.role == PartRole::Level || p.id == foundation) continue;
    if (related(g, p.id, RelationType::Above, ordered.back()->id) || related(g, ordered.back()->id, RelationType::Below, p.id)) { roof = p.id; break; }
  }
  if (roof.empty()) {
    for (const auto& p : g.parts) if (p.id != foundation && isStructureLike(p) && hasWord(p, {"roof", "roofs", "truss", "trusses", "rafter", "rafters"})) { roof = p.id; break; }
    if (roof.empty()) for (const auto& p : g.parts) if (p.id != foundation && p.role != PartRole::Level && hasWord(p, {"roof", "roofing", "shingle", "shingles"})) { roof = p.id; break; }
    if (!roof.empty()) cp.assumptions.push_back("'" + cp.nameOf(roof) + "' is taken as the roof by its name; the understanding did not place it above the top storey");
  }
  cp.foundation_part_id = foundation;
  if (roof.empty()) cp.limitations.push_back("the understanding names no roof; the envelope is given an assumed one");
  else { nexa::planning::Roof R; R.part_id = roof; cp.roof = R; }

  // ---- the footprint: the largest stated plan sizes among levels, foundation and walls; else a default
  // ---- the walls: what openings pass through or are attached to; else the part named as the walls; else what carries
  //      a storey - but never a member (joists, beams, trusses carry storeys and are not walls: the run of 22:47 hung
  //      every wall run under "floor joists" by that rule)
  auto isMember = [&](const PhysicalPart& p) { return hasWord(p, {"joist", "joists", "beam", "beams", "truss", "trusses", "rafter", "rafters", "stud", "studs", "purlin", "purlins", "column", "columns", "post", "posts"}); };
  auto wallCandidate = [&](const PhysicalPart& p) { return (p.role == PartRole::StructuralElement || p.role == PartRole::Unknown) && p.id != foundation && p.id != roof && p.role != PartRole::Level && !isMember(p); };
  std::vector<std::string> wallParts;
  for (const auto& p : g.parts) {
    if (!wallCandidate(p)) continue;
    bool hostsAnOpening = !sourcesOf(g, p.id, RelationType::OpensThrough).empty();
    for (const auto& from : sourcesOf(g, p.id, RelationType::AttachedTo)) { const auto* o = g.part(from); if (o && o->role == PartRole::Opening) hostsAnOpening = true; }
    if (hostsAnOpening) wallParts.push_back(p.id);
  }
  if (wallParts.empty()) for (const auto& p : g.parts) if (wallCandidate(p) && hasWord(p, {"wall", "walls"})) { wallParts.push_back(p.id); cp.assumptions.push_back("'" + p.name + "' is taken as the walls by its name"); break; }
  if (wallParts.empty()) for (const auto& p : g.parts) {
    if (!wallCandidate(p)) continue;
    bool supportsALevel = false; for (const auto& t : targetsOf(g, p.id, RelationType::Supports)) if (levelIds.count(t)) supportsALevel = true;
    if (supportsALevel) { wallParts.push_back(p.id); cp.assumptions.push_back("'" + p.name + "' is taken as the walls because it carries a storey"); break; }
  }
  double fx = 0.0, fy = 0.0;
  std::vector<std::string> sized; for (const auto* l : levelParts) sized.push_back(l->id); if (!foundation.empty()) sized.push_back(foundation); for (const auto& w : wallParts) sized.push_back(w);
  for (const auto& id : sized) { fx = std::max(fx, stated(g, id, Measure::Length)); fy = std::max(fy, stated(g, id, Measure::Width)); }
  if (fx < d.min_plan_m || fx > d.max_plan_m || fy < d.min_plan_m || fy > d.max_plan_m) {
    fx = d.footprint_x_m; fy = d.footprint_y_m;
    cp.assumptions.push_back("footprint " + std::to_string(static_cast<int>(fx)) + " m by " + std::to_string(static_cast<int>(fy)) + " m: the understanding stated no usable plan size");
  }
  cp.footprint = {fx, fy};

  // ---- wall runs: four sides per storey, belonging to a wall part when one exists, else to the storey
  if (wallParts.empty()) cp.limitations.push_back("no part is a wall that something opens through or that supports a storey; the envelope's walls belong to their storeys");
  const double hx = fx / 2.0, hy = fy / 2.0;
  for (const auto& L : cp.levels) {
    const std::string owner = wallParts.empty() ? L.part_id : wallParts.front();
    struct Side { const char* name; double x0, y0, x1, y1; } sides[] = {{"south", -hx, -hy, hx, -hy}, {"east", hx, -hy, hx, hy}, {"north", hx, hy, -hx, hy}, {"west", -hx, hy, -hx, -hy}};
    for (const auto& s : sides) {
      nexa::planning::WallRun w; w.id = owner + "/" + s.name + "_" + std::to_string(L.index); w.part_id = owner; w.level = L.index; w.side = s.name;
      w.x0 = s.x0; w.y0 = s.y0; w.x1 = s.x1; w.y1 = s.y1; w.height_m = L.height_m; w.thickness_m = d.wall_thickness_m;
      cp.walls.push_back(w);
    }
  }
  auto runsOf = [&](int level) { std::vector<nexa::planning::WallRun*> out; for (auto& w : cp.walls) if (w.level == level) out.push_back(&w); return out; };

  // ---- openings: kind from construction vocabulary, host from the graph, spread along the runs
  std::map<std::string, std::vector<nexa::planning::Opening>> perRun;
  int windowTurn = 0;
  for (const auto& p : g.parts) {
    if (p.role != PartRole::Opening) continue;
    nexa::planning::Opening o; o.part_id = p.id;
    if (hasWord(p, {"door", "doors", "gate", "hatch", "entrance"})) { o.kind = "door"; o.width_m = 0.9; o.height_m = 2.1; o.sill_m = 0.0; }
    else if (hasWord(p, {"window", "windows", "skylight", "glazing"})) { o.kind = "window"; o.width_m = 1.2; o.height_m = 1.2; o.sill_m = 0.9; }
    else { o.kind = "opening"; o.width_m = 1.0; o.height_m = 1.0; o.sill_m = 0.6; }
    const int copies = std::clamp(p.count, 1, d.max_opening_copies);
    for (int c = 0; c < copies; ++c) {
      nexa::planning::Opening copy = o; if (c > 0) copy.part_id = p.id + "#" + std::to_string(c + 1);
      // the level: a door stands on the lowest storey; windows take the storeys and sides in turn
      int level = 0; std::string side = "south";
      if (copy.kind != "door") { const int n = static_cast<int>(cp.levels.size()); level = (windowTurn / 3) % std::max(1, n); const char* sides[] = {"east", "north", "west"}; side = sides[windowTurn % 3]; ++windowTurn; }
      // the host: what it opens through or is attached to, when that is a wall part; else the storey's run on that side
      std::string host;
      for (const auto& t : targetsOf(g, p.id, RelationType::OpensThrough)) if (std::find(wallParts.begin(), wallParts.end(), t) != wallParts.end()) host = t;
      if (host.empty()) for (const auto& t : targetsOf(g, p.id, RelationType::AttachedTo)) if (std::find(wallParts.begin(), wallParts.end(), t) != wallParts.end()) host = t;
      const std::string owner = host.empty() ? (wallParts.empty() ? cp.levels[level].part_id : wallParts.front()) : host;
      copy.wall_id = owner + "/" + side + "_" + std::to_string(level);
      perRun[copy.wall_id].push_back(copy);
    }
  }
  for (auto& [runId, list] : perRun) {
    const auto it = std::find_if(cp.walls.begin(), cp.walls.end(), [&](const nexa::planning::WallRun& w) { return w.id == runId; });
    if (it == cp.walls.end()) continue;
    const double len = std::hypot(it->x1 - it->x0, it->y1 - it->y0);
    const std::size_t n = list.size();
    for (std::size_t k = 0; k < n; ++k) {
      list[k].offset_m = len * (k + 1) / (n + 1) - list[k].width_m / 2.0;
      list[k].offset_m = std::clamp(list[k].offset_m, 0.1, std::max(0.1, len - list[k].width_m - 0.1));
      list[k].height_m = std::min(list[k].height_m, it->height_m - list[k].sill_m - 0.1);
      cp.openings.push_back(list[k]);
    }
  }

  // ---- stairs: between the two levels a circulation part connects, else the two lowest
  int stairTurn = 0;
  for (const auto& p : g.parts) {
    if (p.role != PartRole::Circulation) continue;
    if (cp.levels.size() < 2) { cp.placed.push_back({p.id, 0, "a single storey has nothing for a stair to join"}); continue; }
    nexa::planning::Stair s; s.part_id = p.id;
    std::vector<int> joined;
    for (const auto& t : targetsOf(g, p.id, RelationType::Connects)) for (const auto& L : cp.levels) if (L.part_id == t) joined.push_back(L.index);
    for (const auto& f : sourcesOf(g, p.id, RelationType::Connects)) for (const auto& L : cp.levels) if (L.part_id == f) joined.push_back(L.index);
    std::sort(joined.begin(), joined.end()); joined.erase(std::unique(joined.begin(), joined.end()), joined.end());
    if (joined.size() >= 2) { s.from_level = joined.front(); s.to_level = joined[1]; }
    else { s.from_level = 0; s.to_level = 1; cp.assumptions.push_back("'" + p.name + "' joins the two lowest storeys; the understanding did not say which it connects"); }
    s.x_m = -hx + 1.0 + stairTurn * 1.5; s.y_m = hy - 1.5; s.width_m = 1.0; s.run_m = std::min(3.0, fx - 2.5); ++stairTurn;
    cp.stairs.push_back(s);
  }

  // ---- surfaces on their hosts, members under their hosts: flooring on a storey, roofing on the roof, cladding on the
  //      walls, joists under a storey, trusses under the roof. Host from relations (attached_to / supports / parent),
  //      else from the words; a surface with no host at all is placed inside.
  auto hostLevelOf = [&](const PhysicalPart& p) -> std::string {
    for (const auto& t : targetsOf(g, p.id, RelationType::AttachedTo)) if (levelIds.count(t)) return t;
    for (const auto& t : targetsOf(g, p.id, RelationType::Supports)) if (levelIds.count(t)) return t;
    if (levelIds.count(p.parent)) return p.parent;
    return "";
  };
  auto touches = [&](const PhysicalPart& p, const std::string& other) {
    return !other.empty() && (related(g, p.id, RelationType::AttachedTo, other) || related(g, other, RelationType::AttachedTo, p.id) || related(g, other, RelationType::Supports, p.id) || related(g, p.id, RelationType::Supports, other) || p.parent == other);
  };
  std::set<std::string> attachedIds;
  for (const auto& p : g.parts) {
    if (p.role == PartRole::Level || p.role == PartRole::Opening || p.role == PartRole::Circulation || p.id == foundation || p.id == roof) continue;
    if (std::find(wallParts.begin(), wallParts.end(), p.id) != wallParts.end()) continue;
    const bool surface = p.role == PartRole::Surface;
    const bool member = p.role == PartRole::StructuralElement && hasWord(p, {"joist", "joists", "beam", "beams", "truss", "trusses", "rafter", "rafters", "stud", "studs", "purlin", "purlins"});
    if (!surface && !member) continue;
    nexa::planning::Attached a; a.part_id = p.id;
    // the construction word decides the host first (siding is on the walls even when the model attached it to the
    // trusses); the relations decide when the name says nothing
    if (hasWord(p, {"roofing", "shingle", "shingles", "truss", "trusses", "rafter", "rafters", "purlin", "purlins"})) { a.host_kind = "roof"; a.host = roof; }
    else if (hasWord(p, {"siding", "cladding", "facade", "render", "stud", "studs"})) { a.host_kind = "walls"; a.host = wallParts.empty() ? "" : wallParts.front(); }
    else if (hasWord(p, {"floor", "flooring", "floorboard", "floorboards", "joist", "joists", "beam", "beams", "screed", "carpet"})) { const std::string L = hostLevelOf(p); a.host_kind = "level"; a.host = L.empty() ? ordered.front()->id : L; }
    else if (touches(p, roof)) { a.host_kind = "roof"; a.host = roof; }
    else if (!wallParts.empty() && touches(p, wallParts.front())) { a.host_kind = "walls"; a.host = wallParts.front(); }
    else { const std::string L = hostLevelOf(p); if (L.empty()) continue; a.host_kind = "level"; a.host = L; }
    if (a.host_kind == "roof" && roof.empty()) continue;   // nothing to lay it on yet; placed inside below
    (surface ? cp.layers : cp.members).push_back(a); attachedIds.insert(p.id);
  }

  // ---- everything else is placed inside its storey
  std::set<std::string> consumed(levelIds); for (const auto& w : wallParts) consumed.insert(w); if (!foundation.empty()) consumed.insert(foundation); if (!roof.empty()) consumed.insert(roof);
  for (const auto& id : attachedIds) consumed.insert(id);
  for (const auto& o : cp.openings) consumed.insert(o.part_id.substr(0, o.part_id.find('#')));
  for (const auto& s : cp.stairs) consumed.insert(s.part_id);
  for (const auto& pl : cp.placed) consumed.insert(pl.part_id);
  auto levelOf = [&](const PhysicalPart& p) {
    // the storey that contains it, or that its parent chain reaches; else the lowest
    for (const auto& L : cp.levels) if (related(g, L.part_id, RelationType::Contains, p.id) || related(g, p.id, RelationType::AttachedTo, L.part_id)) return L.index;
    std::string cur = p.parent; int guard = 0;
    while (!cur.empty() && guard++ < 32) { for (const auto& L : cp.levels) if (L.part_id == cur) return L.index; const auto* pp = g.part(cur); cur = pp ? pp->parent : ""; }
    return 0;
  };
  for (const auto& p : g.parts) {
    if (consumed.count(p.id)) continue;
    const char* why = p.role == PartRole::Space ? "a room; rooms are not laid out yet" : p.role == PartRole::Equipment ? "equipment; services are not routed yet"
                    : p.role == PartRole::Surface ? "a surface; finishes are not applied yet" : p.role == PartRole::Unknown ? "its role is unknown" : "not part of the envelope";
    cp.placed.push_back({p.id, levelOf(p), why});
  }
  if (!cp.placed.empty()) {
    std::string list; for (const auto& pl : cp.placed) { if (!list.empty()) list += ", "; list += cp.nameOf(pl.part_id); }
    cp.assumptions.push_back(std::to_string(cp.placed.size()) + " part(s) are placed inside their storey without a layout of their own: " + list);
  }
  return cp;
}

}  // namespace nexa::application::mapping
