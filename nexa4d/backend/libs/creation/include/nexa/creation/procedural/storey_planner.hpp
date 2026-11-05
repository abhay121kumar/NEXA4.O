// nexa::creation::procedural — the storey planner: from a physical system plan to a construction plan.
//
// This is the building capability's own layout step (N5: the ConstructionPlan stays inside the building capability).
// The plan knows roles (level, opening, circulation, structural element), relations (above, supports, opens_through,
// connects, contains) and the few sizes a model estimated. This turns that into levels with elevations, a footprint,
// wall runs, hosted openings, stairs between levels and a roof - generic construction concepts - using only what the
// plan says, and writing down every default it had to assume. It never looks at what the thing is called: the same
// code plans a home, a school or a barn, and yields no envelope at all for an engine, because nothing in an engine has
// the role 'level'.
//
// Rules:
//   - a level is a part with role level; levels are ordered by 'above'/'below' relations, else by the ordinals in
//     their names, else by the answer's order (recorded as an assumption); storey height comes from the level's stated
//     height when it is one, else a default
//   - the footprint comes from the largest stated length and width among levels, foundation and walls, else a default
//   - the foundation is the structural element below the lowest level, else the one named as one, else the bottom of
//     the 'supports' chain that carries a storey
//   - the roof is the element 'above' the top level that is not itself a level, else the one named as one
//   - wall parts are the structural elements something 'opens_through' or that 'support' a level; without one, the
//     envelope's walls belong to their level
//   - an opening's kind (door, window) is construction vocabulary read from its name; its host is the wall it opens
//     through, else the wall it is attached to, else the first wall run of its level
//   - a stair joins the two levels it 'connects'; failing that, the two lowest; a counted one is one flight per copy
//   - what the roof carries, or what is fixed to it, stands on the roof
//   - everything else is placed inside its level, and the plan says which parts those were and why
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "nexa/planning/opening_copies.hpp"
#include "nexa/planning/construction_plan.hpp"
#include "nexa/planning/physical_system_plan.hpp"
#include "nexa/planning/vocabulary.hpp"

namespace nexa::creation::procedural {

struct SpatialDefaults {
  double footprint_x_m = 8.0, footprint_y_m = 6.0;   // a modest storeyed building when nothing was sized
  double storey_height_m = 2.7, wall_thickness_m = 0.25, slab_thickness_m = 0.25;
  double min_storey_m = 2.0, max_storey_m = 6.0;     // a stated "height" outside this is not a storey height
  double min_plan_m = 2.0, max_plan_m = 100.0;
  // a counted part beyond this is a runaway answer, not a home: four sides, a few storeys, a few windows to a side
  int max_opening_copies = 24;
  int max_stair_copies = 4;
  // A flight's steps: a riser of at most 190 mm and a tread of at least 250 mm, the limits NBC 2016 sets for a residence as
  // the guides that quote it report them (studiomatrx.org, infralens.in; the code's own text was not read). The run a stair
  // is given when nobody says how long is the one these steps need between the floors it joins (2026-11-05: a flat 3 m gave
  // a 2.5 m storey treads of 231 mm).
  double stair_max_riser_m = 0.19, stair_min_tread_m = 0.25;
};

/** How many risers a flight needs to climb `rise` metres with none taller than `maxRiser`: never fewer than two. */
inline int stairRisers(double rise, double maxRiser) { return std::max(2, static_cast<int>(std::ceil(rise / std::max(0.05, maxRiser) - 1e-9))); }

namespace storey_detail {
using nexa::planning::PhysicalSystemPlan;
using nexa::planning::SemanticPart;
using nexa::planning::SemanticRole;
namespace voc = nexa::planning::vocabulary;
inline bool hasWord(const SemanticPart& p, std::initializer_list<const char*> words) { return voc::hasWord(p.name + " " + p.id, words); }

/** An opening's construction kind, read from its name: construction vocabulary, not a category. */
inline std::string openingKindOf(const SemanticPart& p) { return nexa::planning::openingKindOfName(p.name + " " + p.id); }

/**
 * How many of an opening this provider builds when nobody said how many: a window on each side of each storey - the
 * layout the sketch draws when the understanding names no opening at all - and one of anything else. One rule for the
 * sketch and the build (2026-10-02: the owner's sketch had a window on every side, the finished home one window).
 */
inline int conventionalCount(const std::string& kind, std::size_t levels) { return nexa::planning::conventionalCount(kind, levels); }   // one rule (planning/opening_copies.hpp)

/**
 * Openings along one wall run: doors first, then the rest in the order given, spread evenly, each kept inside the run
 * and below its top. The openings the understanding names and the ones this provider assumes go through this one rule,
 * so a sketch and a build of the same thing put them in the same places.
 */
inline void spreadAlong(const nexa::planning::WallRun& run, std::vector<nexa::planning::Opening>& list) {
  std::stable_sort(list.begin(), list.end(), [](const nexa::planning::Opening& a, const nexa::planning::Opening& b) { return (a.kind == "door") > (b.kind == "door"); });
  const double len = std::hypot(run.x1 - run.x0, run.y1 - run.y0);
  const std::size_t n = list.size();
  for (std::size_t k = 0; k < n; ++k) {
    list[k].width_m = std::min(list[k].width_m, std::max(0.3, len - 0.2));
    list[k].offset_m = len * static_cast<double>(k + 1) / static_cast<double>(n + 1) - list[k].width_m / 2.0;
    list[k].offset_m = std::clamp(list[k].offset_m, 0.1, std::max(0.1, len - list[k].width_m - 0.1));
    list[k].height_m = std::min(list[k].height_m, run.height_m - list[k].sill_m - 0.1);
  }
}

/**
 * The run a person means by a side (N8 step 5). This envelope's front is where its door is, the south run; the back is
 * the north run; left and right are as seen from the front. A compass point is itself. Empty for anything else.
 */
inline std::string sideOfWord(const std::string& word) { return nexa::planning::sideOfWord(word); }   // one rule (planning/opening_copies.hpp)
/** A number as a person reads it: "9.6", "8". */
inline std::string num(double v) { char b[32]; std::snprintf(b, sizeof b, "%g", v); return b; }
/** A size the understanding states for a part, in range; else the fallback (a size outside the range is not this part's). */
inline double statedOr(const PhysicalSystemPlan& g, const std::string& id, const char* measure, double fallback, double lo, double hi) {
  const double v = g.largestOf(id, measure);
  return v >= lo && v <= hi ? v : fallback;
}
}  // namespace storey_detail

inline nexa::planning::ConstructionPlan planConstruction(const nexa::planning::PhysicalSystemPlan& g, const SpatialDefaults& d = {},
                                                          const std::vector<nexa::planning::SemanticRelation>& proposed = {}) {
  using namespace storey_detail;
  using nexa::planning::ConstructionPlan;
  ConstructionPlan cp;
  cp.subject = g.subject;
  cp.subject_type = g.subject_type.empty() ? "understood." + voc::slugify(cp.subject.empty() ? "thing" : cp.subject) : g.subject_type;
  for (const auto& p : g.parts) {
    cp.names[p.id] = p.name; if (!p.material.empty()) cp.materials[p.id] = p.material; cp.provenance[p.id] = p.provenance; if (!p.claim_id.empty()) cp.claim_ids[p.id] = p.claim_id;
    if (p.count > 1) cp.counts[p.id] = p.count;
    for (const auto& s : p.sizes) if (std::isfinite(s.si) && s.si > 0.0) {
      // the best-sourced size of a measure is the one kept; among equally sourced ones, the largest (as before)
      const int rank = nexa::planning::ConstructionPlan::rankOf(s.provenance);
      auto& sizes = cp.stated_sizes[p.id]; auto& ranks = cp.stated_rank[p.id];
      if (!sizes.count(s.measure) || rank > ranks[s.measure]) { sizes[s.measure] = s.si; ranks[s.measure] = rank; }
      else if (rank == ranks[s.measure]) sizes[s.measure] = std::max(sizes[s.measure], s.si);
    }
  }

  // ---- levels, lowest first
  std::vector<const SemanticPart*> levelParts;
  for (const auto& p : g.parts) if (p.role == SemanticRole::Level) levelParts.push_back(&p);
  if (levelParts.empty()) {
    cp.limitations.push_back("no part has the role 'level', so no storeyed envelope can be raised from this understanding");
    return cp;
  }
  std::set<std::string> levelIds; for (const auto* p : levelParts) levelIds.insert(p->id);
  auto isAbove = [&](const std::string& a, const std::string& b) { return g.related(a, "above", b) || g.related(b, "below", a); };
  std::vector<const SemanticPart*> ordered; bool anyOrder = false;
  {
    std::vector<const SemanticPart*> remaining = levelParts;
    while (!remaining.empty()) {
      // the lowest remaining level is one that is above none of the others
      auto it = std::find_if(remaining.begin(), remaining.end(), [&](const SemanticPart* a) {
        return std::none_of(remaining.begin(), remaining.end(), [&](const SemanticPart* b) { return a != b && isAbove(a->id, b->id); }); });
      if (it == remaining.end()) it = remaining.begin();   // a contradiction in the relations: keep the answer's order
      ordered.push_back(*it); remaining.erase(it);
    }
    for (const auto* a : levelParts) for (const auto* b : levelParts) if (a != b && isAbove(a->id, b->id)) anyOrder = true;
  }
  if (!anyOrder && levelParts.size() > 1) {
    // ordinal names (basement, ground, first, second, ..., top) order the storeys when the relations did not
    std::vector<std::pair<double, const SemanticPart*>> byName;
    for (const auto* p : ordered) if (auto o = voc::storeyOrdinal(p->name)) byName.push_back({*o, p});
    if (byName.size() >= 2) {
      std::stable_sort(byName.begin(), byName.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
      std::vector<const SemanticPart*> named; for (const auto& [o, p] : byName) named.push_back(p);
      std::vector<const SemanticPart*> rest; for (const auto* p : ordered) if (std::find(named.begin(), named.end(), p) == named.end()) rest.push_back(p);
      ordered = named; ordered.insert(ordered.end(), rest.begin(), rest.end());
      cp.assumptions.push_back("the storeys are stacked by the ordinals in their names (ground, first, ...); no 'above' relation ordered them");
    } else {
      cp.assumptions.push_back("the storeys are stacked in the order the answer listed them; no 'above' relation ordered them");
    }
  }
  double z = 0.0; bool defaultHeight = false;
  for (std::size_t i = 0; i < ordered.size(); ++i) {
    nexa::planning::Level L; L.part_id = ordered[i]->id; L.name = ordered[i]->name; L.index = static_cast<int>(i); L.elevation_m = z;
    const double h = g.largestOf(L.part_id, "height");
    if (h >= d.min_storey_m && h <= d.max_storey_m) L.height_m = h;
    else {
      L.height_m = d.storey_height_m; defaultHeight = true;
      cp.assume(L.part_id, "height", num(d.storey_height_m) + " m", "nobody said how tall it is; NEXA gives a storey " + num(d.storey_height_m) + " m when none is said",
                "convention", "make the " + L.name + " 3 m tall");
    }
    z += L.height_m;
    cp.levels.push_back(L);
  }
  // ---- what realises each level. Only a STATED edge counts (level --realized_by--> part): nothing is chosen here.
  // The target must be a structural element the plan has, and one part realises at most one level. Where the edge
  // came from travels with it in the note, because a realisation the person stated and one a design step proposed
  // are different kinds of fact and must stay tellable apart.
  // A stated edge first; the provider's own proposed edge only where nothing is stated. One part may realise several
  // levels (the answer's "Floors" is one part standing for every floor slab) - it then gets one slab per level. The
  // note says where the edge came from, so a realisation the answer stated and one this provider chose stay apart.
  {
    auto honour = [&](nexa::planning::Level& L, const nexa::planning::SemanticRelation& r, bool design) {
      const auto* target = g.part(r.to);
      if (!target || target->role != nexa::planning::SemanticRole::StructuralElement) return false;
      L.realized_by = r.to; L.realized_by_design = design;
      // a STATED realisation is noted here; a design one is already a DesignDecision in the provisional design and is
      // not written again as if it were an assumption - a choice among existing parts adds no matter
      if (!design) cp.assumptions.push_back("'" + L.name + "' is realised by '" + target->name + "' (" + r.provenance + "): the slab is that part's geometry; the level owns no solid");
      return true;
    };
    for (auto& L : cp.levels) {
      bool done = false;
      for (const auto& r : g.relations) if (r.type == "realized_by" && r.from == L.part_id && honour(L, r, false)) { done = true; break; }
      if (!done) for (const auto& r : proposed) if (r.type == "realized_by" && r.from == L.part_id && honour(L, r, true)) break;
    }
  }
  if (defaultHeight) cp.assumptions.push_back("storey height " + std::to_string(d.storey_height_m).substr(0, 3) + " m where the understanding stated none");

  // ---- the foundation and the roof: by relations first, then by the construction words in the names. Words like
  //      foundation, footing, roof, truss are construction vocabulary, not a category, and which rule decided is written
  //      into the assumptions.
  auto isStructureLike = [&](const SemanticPart& p) { return p.role == SemanticRole::StructuralElement || p.role == SemanticRole::Unknown; };
  auto notEnvelopeRole = [&](const SemanticPart& p) { return p.role == SemanticRole::Level || p.role == SemanticRole::Opening || p.role == SemanticRole::Circulation; };
  std::string foundation, roof, how;
  for (const auto& p : g.parts) {   // 1. what is below the lowest storey
    if (notEnvelopeRole(p)) continue;
    if (g.related(p.id, "below", ordered.front()->id) || g.related(ordered.front()->id, "above", p.id)) { foundation = p.id; how = "below the lowest storey"; break; }
  }
  if (foundation.empty()) for (const auto& p : g.parts) {   // 2. named as one
    if (notEnvelopeRole(p) || !isStructureLike(p)) continue;
    if (hasWord(p, {"foundation", "foundations", "footing", "footings", "plinth"})) { foundation = p.id; how = "named as the foundation"; break; }
  }
  if (foundation.empty()) for (const auto& p : g.parts) {   // 3. the bottom of a supports chain that carries a storey
    if (notEnvelopeRole(p) || !isStructureLike(p)) continue;
    bool carriesAStorey = false; for (const auto& t : g.targetsOf(p.id, "supports")) if (levelIds.count(t)) carriesAStorey = true;
    if (carriesAStorey && g.sourcesOf(p.id, "supports").empty()) { foundation = p.id; how = "at the bottom of the supports chain"; break; }
  }
  if (!foundation.empty() && how != "below the lowest storey") cp.assumptions.push_back("'" + cp.nameOf(foundation) + "' is taken as the foundation: " + how);
  // what can be a roof: never a storey, a room, an opening, a way between floors or equipment. A room above the top floor
  // (the person said "the Second Floor is a room", 2026-10-02) was taken as the roof and keyed twice in the plan.
  auto canCover = [&](const SemanticPart& p) { return p.role != SemanticRole::Level && p.role != SemanticRole::Space && p.role != SemanticRole::Opening && p.role != SemanticRole::Circulation && p.role != SemanticRole::Equipment; };
  for (const auto& p : g.parts) {   // the roof: above the top storey, else named as one (structure first, then a covering)
    if (!canCover(p) || p.id == foundation) continue;
    if (g.related(p.id, "above", ordered.back()->id) || g.related(ordered.back()->id, "below", p.id)) { roof = p.id; break; }
  }
  if (roof.empty()) {
    for (const auto& p : g.parts) if (p.id != foundation && isStructureLike(p) && hasWord(p, {"roof", "roofs", "truss", "trusses", "rafter", "rafters"})) { roof = p.id; break; }
    if (roof.empty()) for (const auto& p : g.parts) if (p.id != foundation && canCover(p) && hasWord(p, {"roof", "roofing", "shingle", "shingles"})) { roof = p.id; break; }
    if (!roof.empty()) cp.assumptions.push_back("'" + cp.nameOf(roof) + "' is taken as the roof by its name; the understanding did not place it above the top storey");
  }
  cp.foundation_part_id = foundation;
  // a roof the person took away ("remove the roof", 2026-10-19) is found among the parts taken away by the same two
  // tests; the top storey then stands open, and no assumed roof is put in its place
  if (roof.empty())
    for (const auto& p : g.taken_parts) {
      if (!canCover(p)) continue;
      bool above = false;
      for (const auto& r : g.taken_relations) if ((r.from == p.id && r.type == "above" && r.to == ordered.back()->id) || (r.to == p.id && r.type == "below" && r.from == ordered.back()->id)) above = true;
      if (above || hasWord(p, {"roof", "roofs", "roofing"})) { cp.roof_taken_away = true; break; }
    }
  if (roof.empty() && cp.roof_taken_away) cp.limitations.push_back("the person took the roof away; the top storey is open to the sky");
  else if (roof.empty()) cp.limitations.push_back("the understanding names no roof; the envelope is given an assumed one");
  else {
    nexa::planning::Roof R; R.part_id = roof;
    // a roof whose shape is a plate is flat (a person saying "make the roof flat" states exactly that); any other
    // shape, or none, keeps the pitched default - a default the assumptions already name
    if (const auto* rp = g.part(roof); rp && rp->shape == "plate") { R.kind = "flat"; cp.assumptions.push_back("'" + cp.nameOf(roof) + "' is built flat: its shape is a plate"); }
    else cp.assume(roof, "shape", "pitched at " + num(R.pitch_deg) + " degrees, reaching " + num(R.overhang_m) + " m past the walls",
                   "nobody said its shape; NEXA builds a pitched roof when none is said", "convention", "make the " + cp.nameOf(roof) + " flat");
    cp.roof = R;
  }

  // ---- the walls: what openings pass through or are attached to; else the part named as the walls; else what carries
  //      a storey - but never a member (joists, beams, trusses carry storeys and are not walls)
  auto isMember = [&](const SemanticPart& p) { return hasWord(p, {"joist", "joists", "beam", "beams", "truss", "trusses", "rafter", "rafters", "stud", "studs", "purlin", "purlins", "column", "columns", "post", "posts"}); };
  auto wallCandidate = [&](const SemanticPart& p) { return (p.role == SemanticRole::StructuralElement || p.role == SemanticRole::Unknown) && p.id != foundation && p.id != roof && p.role != SemanticRole::Level && !isMember(p); };
  std::vector<std::string> wallParts;
  for (const auto& p : g.parts) {
    if (!wallCandidate(p)) continue;
    bool hostsAnOpening = !g.sourcesOf(p.id, "opens_through").empty();
    for (const auto& from : g.sourcesOf(p.id, "attached_to")) { const auto* o = g.part(from); if (o && o->role == SemanticRole::Opening) hostsAnOpening = true; }
    if (hostsAnOpening) wallParts.push_back(p.id);
  }
  if (wallParts.empty()) for (const auto& p : g.parts) if (wallCandidate(p) && hasWord(p, {"wall", "walls"})) { wallParts.push_back(p.id); cp.assumptions.push_back("'" + p.name + "' is taken as the walls by its name"); break; }
  if (wallParts.empty()) for (const auto& p : g.parts) {
    if (!wallCandidate(p)) continue;
    bool supportsALevel = false; for (const auto& t : g.targetsOf(p.id, "supports")) if (levelIds.count(t)) supportsALevel = true;
    if (supportsALevel) { wallParts.push_back(p.id); cp.assumptions.push_back("'" + p.name + "' is taken as the walls because it carries a storey"); break; }
  }
  // ---- the footprint: the largest stated plan sizes among levels, foundation and walls; else a default
  double fx = 0.0, fy = 0.0;
  std::vector<std::string> sized; for (const auto* l : levelParts) sized.push_back(l->id); if (!foundation.empty()) sized.push_back(foundation); for (const auto& w : wallParts) sized.push_back(w);
  for (const auto& id : sized) { fx = std::max(fx, g.largestOf(id, "length")); fy = std::max(fy, g.largestOf(id, "width")); }
  if (fx < d.min_plan_m || fx > d.max_plan_m || fy < d.min_plan_m || fy > d.max_plan_m) {
    fx = d.footprint_x_m; fy = d.footprint_y_m;
    cp.assumptions.push_back("footprint " + std::to_string(static_cast<int>(fx)) + " m by " + std::to_string(static_cast<int>(fy)) + " m: the understanding stated no usable plan size");
    cp.assume("", "floor plan", num(fx) + " m by " + num(fy) + " m", "nobody said how big it is; NEXA's size for a small storeyed building when none is said",
              "convention", wallParts.empty() ? std::string() : "make the " + cp.nameOf(wallParts.front()) + " 10 m long");
  }
  cp.footprint = {fx, fy};
  // ---- each storey's own plan size (N8 step 2): a storey stating a usable length and width is built at it; one
  //      stating none is as big as the envelope. Until 2026-10-03 every storey was built at the envelope, so "make the
  //      ground floor bigger" grew both floors.
  for (auto& L : cp.levels) {
    const double lx = g.largestOf(L.part_id, "length"), ly = g.largestOf(L.part_id, "width");
    const bool own = lx >= d.min_plan_m && lx <= d.max_plan_m && ly >= d.min_plan_m && ly <= d.max_plan_m;
    L.footprint = own ? nexa::planning::Footprint{lx, ly} : nexa::planning::Footprint{};
    if (own && (std::abs(lx - fx) > 1e-9 || std::abs(ly - fy) > 1e-9))
      cp.assumptions.push_back("'" + L.name + "' is built " + storey_detail::num(lx) + " m by " + storey_detail::num(ly) + " m, its own stated plan size; the envelope is " + storey_detail::num(fx) + " m by " + storey_detail::num(fy) + " m");
  }

  // ---- wall runs: four sides per storey, belonging to a wall part when one exists, else to the storey
  if (wallParts.empty()) cp.limitations.push_back("no part is a wall that something opens through or that supports a storey; the envelope's walls belong to their storeys");
  for (const auto& L : cp.levels) {
    const nexa::planning::Footprint F = cp.footprintOf(L.index);
    const double hx = F.x_m / 2.0, hy = F.y_m / 2.0;
    const std::string owner = wallParts.empty() ? L.part_id : wallParts.front();
    struct Side { const char* name; double x0, y0, x1, y1; } sides[] = {{"south", -hx, -hy, hx, -hy}, {"east", hx, -hy, hx, hy}, {"north", hx, hy, -hx, hy}, {"west", -hx, hy, -hx, -hy}};
    for (const auto& s : sides) {
      nexa::planning::WallRun w; w.id = owner + "/" + s.name + "_" + std::to_string(L.index); w.part_id = owner; w.level = L.index; w.side = s.name;
      // as thick as the understanding says the wall part is (a person's or a document's size first), else this provider's
      // default, said as an assumption below (2026-10-22: the walls were 0.25 m whatever was known)
      w.x0 = s.x0; w.y0 = s.y0; w.x1 = s.x1; w.y1 = s.y1; w.height_m = L.height_m;
      w.thickness_m = wallParts.empty() ? d.wall_thickness_m : cp.statedFirstOf(owner, {"thickness"}, d.wall_thickness_m, 0.05, 1.0);   // a floor's thickness is its slab's, never its walls' 
      cp.walls.push_back(w);
    }
  }
  if (!cp.levels.empty() && (wallParts.empty() || cp.statedFirstOf(wallParts.front(), {"thickness"}, -1.0, 0.05, 1.0) < 0.0))
    cp.assume(wallParts.empty() ? std::string() : wallParts.front(), "thickness", num(d.wall_thickness_m) + " m",
              "nobody said how thick the walls are; NEXA's usual wall when none is said", "convention",
              wallParts.empty() ? std::string() : "make the " + cp.nameOf(wallParts.front()) + " 0.3 m thick");

  // ---- openings: kind from construction vocabulary, host from the plan's relations, spread along the runs. A size the
  //      understanding states for the opening is the size it is built at (2026-10-02: "make the windows bigger" changed
  //      what NEXA knew and nothing on screen, because every window was 1.2 m whatever was said)
  std::map<std::string, std::vector<nexa::planning::Opening>> perRun;
  // where each copy stands is the planning layer's one rule (nexa::planning::placeOpeningCopies), which the amendment
  // reader also asks (2026-10-19: "remove 1 window in front of house ground floor" must name the copy built there)
  std::vector<nexa::planning::OpeningCopies> openingParts;
  std::map<std::string, nexa::planning::Opening> baseOf;
  for (const auto& p : g.parts) {
    if (p.role != SemanticRole::Opening) continue;
    nexa::planning::Opening o; o.part_id = p.id; o.kind = openingKindOf(p);
    if (o.kind == "door") { o.width_m = 0.9; o.height_m = 2.1; o.sill_m = 0.0; }
    else if (o.kind == "window") { o.width_m = 1.2; o.height_m = 1.2; o.sill_m = 0.9; }
    else { o.width_m = 1.0; o.height_m = 1.0; o.sill_m = 0.6; }
    const double saidWidth = g.largestOf(p.id, "width"), saidHeight = g.largestOf(p.id, "height");
    o.width_m = statedOr(g, p.id, "width", o.width_m, 0.3, 6.0);
    o.height_m = statedOr(g, p.id, "height", o.height_m, 0.3, 5.0);
    if (!(saidWidth >= 0.3 && saidWidth <= 6.0) || !(saidHeight >= 0.3 && saidHeight <= 5.0))
      cp.assume(p.id, "size", num(o.width_m) + " m wide and " + num(o.height_m) + " m tall" + (o.sill_m > 0.0 ? ", " + num(o.sill_m) + " m above the floor" : std::string()),
                "nobody said how big; NEXA's usual " + o.kind + " size when none is said", "convention", "make the " + p.name + " 1.5 m wide");
    // how many: what someone said, else this provider's convention - the same one the sketch's assumed windows follow.
    // A count above one is always someone's (the model listing a part twice, a person's number, or this convention
    // written into the understanding); only a count of one can be nobody's.
    const bool byConvention = !p.count_stated && p.count <= 1;
    const int wanted = byConvention ? conventionalCount(o.kind, cp.levels.size()) : p.count;
    const int copies = std::clamp(wanted, 1, d.max_opening_copies);
    // the cap stops a runaway answer; a number a person gave or placed is theirs, and building fewer of it would drop
    // NEXA's own copies first without a word (2026-10-21: "add 50 windows" left 24, every one of them at the front)
    if (wanted > d.max_opening_copies && (!p.placed.empty() || p.provenance == "user_stated"))
      cp.refusals.push_back("the most NEXA builds of the " + p.name + " is " + std::to_string(d.max_opening_copies) + ", and " + std::to_string(wanted) + " were asked for");
    if (byConvention && copies > 1)
      cp.assumptions.push_back(std::to_string(copies) + " of '" + p.name + "', one on each side of each storey: nobody said how many");
    // said whenever nobody said how many - also when completion has already written the convention's number into the
    // understanding (2026-10-22: the 8 windows were built and never mentioned, because a count above one read as said)
    if (!p.count_stated && p.placed.empty() && p.taken.empty()) {
      const bool conventional = copies == conventionalCount(o.kind, cp.levels.size());
      const std::string where = copies <= 1 ? "at the front of the " + cp.levels.front().name : conventional ? "one on each side of each floor" : "spread along the walls";
      cp.assume(p.id, "number and place", std::to_string(copies) + ", " + where, "nobody said how many or where; " + where + " is NEXA's convention",
                "convention", std::string(!p.name.empty() && (p.name.back() == 's' || p.name.back() == 'S') ? "add 1 " : "add a ") + p.name + " on the " + cp.levels.back().name + " at the back");
    }
    // the copies a person placed ("add 2 windows on the first floor at the back", N8 step 5) are the LAST ones, where they
    // said; the ones before them follow the convention exactly as they did before, so placing two moves no other window.
    // Copies a person took away keep their turn and are left out (2026-10-19), so taking one moves no other window either.
    nexa::planning::OpeningCopies oc; oc.part_id = p.id; oc.kind = o.kind; oc.copies = copies; oc.placed = p.placed; oc.taken = p.taken;
    openingParts.push_back(oc);
    baseOf[p.id] = o;
  }
  std::vector<std::string> levelOrder; for (const auto& L : cp.levels) levelOrder.push_back(L.part_id);
  for (const auto& at : nexa::planning::placeOpeningCopies(openingParts, levelOrder)) {
    const nexa::planning::Opening& o = baseOf[at.part_id];
    nexa::planning::Opening copy = o; if (at.copy > 0) copy.part_id = at.part_id + "#" + std::to_string(at.copy + 1);
    copy.placed_by_person = at.placed;
    const int level = std::clamp(at.level, 0, static_cast<int>(cp.levels.size()) - 1);
    // the host: what it opens through or is attached to, when that is a wall part; else the storey's run on that side
    std::string host;
    for (const auto& t : g.targetsOf(at.part_id, "opens_through")) if (std::find(wallParts.begin(), wallParts.end(), t) != wallParts.end()) host = t;
    if (host.empty()) for (const auto& t : g.targetsOf(at.part_id, "attached_to")) if (std::find(wallParts.begin(), wallParts.end(), t) != wallParts.end()) host = t;
    const std::string owner = host.empty() ? (wallParts.empty() ? cp.levels[static_cast<std::size_t>(level)].part_id : wallParts.front()) : host;
    copy.wall_id = owner + "/" + at.side + "_" + std::to_string(level);
    perRun[copy.wall_id].push_back(copy);
  }
  for (auto& [runId, list] : perRun) {
    const auto it = std::find_if(cp.walls.begin(), cp.walls.end(), [&](const nexa::planning::WallRun& w) { return w.id == runId; });
    if (it == cp.walls.end()) continue;
    spreadAlong(*it, list);
    for (const auto& o : list) cp.openings.push_back(o);
  }
  // no opening stands because the person took them away (2026-10-19): the envelope invents none in their place
  if (cp.openings.empty())
    for (const auto& p : g.taken_parts) if (p.role == SemanticRole::Opening) cp.openings_taken_away = true;

  // ---- stairs: between the two levels a circulation part connects, else the two lowest. A part counted more than once
  //      ("add another staircase" makes the staircase's count 2) is one flight per copy, keyed "<part>#2" like openings.
  int stairTurn = 0;
  for (const auto& p : g.parts) {
    if (p.role != SemanticRole::Circulation) continue;
    if (cp.levels.size() < 2) { cp.placed.push_back({p.id, 0, "a single storey has nothing for a stair to join"}); continue; }
    nexa::planning::Stair s; s.part_id = p.id;
    std::vector<int> joined;
    for (const auto& t : g.targetsOf(p.id, "connects")) for (const auto& L : cp.levels) if (L.part_id == t) joined.push_back(L.index);
    for (const auto& f : g.sourcesOf(p.id, "connects")) for (const auto& L : cp.levels) if (L.part_id == f) joined.push_back(L.index);
    std::sort(joined.begin(), joined.end()); joined.erase(std::unique(joined.begin(), joined.end()), joined.end());
    if (joined.size() >= 2) { s.from_level = joined.front(); s.to_level = joined[1]; }
    else { s.from_level = 0; s.to_level = 1; cp.assumptions.push_back("'" + p.name + "' joins the two lowest storeys; the understanding did not say which it connects"); }
    // it stands within BOTH storeys it joins (N8 step 2: one storey made bigger on its own leaves the stair where it was);
    // a stated width or length (the run along the floor) is honoured; how high it climbs is the floors' to say
    const nexa::planning::Footprint W = cp.footprintWithin(s.from_level, s.to_level);
    const double hx = W.x_m / 2.0, hy = W.y_m / 2.0;
    // the run its steps need between the two floors (see SpatialDefaults), within the plan as before
    double rise = 0.0;
    for (const auto& L : cp.levels) { if (L.index == s.from_level) rise -= L.elevation_m; if (L.index == s.to_level) rise += L.elevation_m; }
    const double needed = rise > 0.0 ? (stairRisers(rise, d.stair_max_riser_m) - 1) * d.stair_min_tread_m : 3.0;
    s.y_m = hy - 1.5; s.width_m = statedOr(g, p.id, "width", 1.0, 0.5, 4.0); s.run_m = statedOr(g, p.id, "length", std::min(needed, W.x_m - 2.5), 1.0, std::max(1.0, W.x_m - 1.0));
    if (!(g.largestOf(p.id, "width") >= 0.5 && g.largestOf(p.id, "width") <= 4.0) || !(g.largestOf(p.id, "length") >= 1.0))
      cp.assume(p.id, "size", num(s.width_m) + " m wide, running " + num(s.run_m) + " m along the floor", "nobody said how big; NEXA's usual stair when none is said: as long as its steps need, risers of at most 190 mm and treads of at least 250 mm (NBC 2016's limits for a residence)",
                "convention", "make the " + p.name + " 1.2 m wide");
    const int copies = std::clamp(p.count, 1, d.max_stair_copies);
    for (int c = 0; c < copies; ++c) {
      nexa::planning::Stair copy = s; if (c > 0) copy.part_id = p.id + "#" + std::to_string(c + 1);
      // side by side across the plan (each flight is 1.0 m wide); the first stands where a single stair always stood.
      // Until 2026-10-02 a second circulation part was shifted 1.5 m along the run, overlapping the first.
      copy.x_m = -hx + 1.0; copy.y_m = hy - 1.5 - stairTurn * (s.width_m + 0.3); ++stairTurn;
      cp.stairs.push_back(copy);
    }
  }

  // ---- surfaces on their hosts, members under their hosts: flooring on a storey, roofing on the roof, cladding on the
  //      walls, joists under a storey, trusses under the roof. Host from relations (attached_to / supports / parent),
  //      else from the words; a surface with no host at all is placed inside.
  auto hostLevelOf = [&](const SemanticPart& p) -> std::string {
    for (const auto& t : g.targetsOf(p.id, "attached_to")) if (levelIds.count(t)) return t;
    for (const auto& t : g.targetsOf(p.id, "supports")) if (levelIds.count(t)) return t;
    if (levelIds.count(p.parent)) return p.parent;
    return "";
  };
  auto touches = [&](const SemanticPart& p, const std::string& other) {
    return !other.empty() && (g.related(p.id, "attached_to", other) || g.related(other, "attached_to", p.id) || g.related(other, "supports", p.id) || g.related(p.id, "supports", other) || p.parent == other);
  };
  std::set<std::string> attachedIds;
  for (const auto& p : g.parts) {
    if (p.role == SemanticRole::Level || p.role == SemanticRole::Opening || p.role == SemanticRole::Circulation || p.id == foundation || p.id == roof) continue;
    if (std::find(wallParts.begin(), wallParts.end(), p.id) != wallParts.end()) continue;
    const bool surface = p.role == SemanticRole::Surface;
    const bool member = p.role == SemanticRole::StructuralElement && hasWord(p, {"joist", "joists", "beam", "beams", "truss", "trusses", "rafter", "rafters", "stud", "studs", "purlin", "purlins"});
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
  for (const auto& L : cp.levels) if (!L.realized_by.empty()) consumed.insert(L.realized_by);   // it IS the slab, not a loose block
  for (const auto& id : attachedIds) consumed.insert(id);
  for (const auto& o : cp.openings) consumed.insert(o.part_id.substr(0, o.part_id.find('#')));
  for (const auto& s : cp.stairs) consumed.insert(s.part_id.substr(0, s.part_id.find('#')));
  for (const auto& pl : cp.placed) consumed.insert(pl.part_id);
  auto levelOf = [&](const SemanticPart& p) {
    // the storey that contains it, or that its parent chain reaches; else the lowest
    for (const auto& L : cp.levels) if (g.related(L.part_id, "contains", p.id) || g.related(p.id, "attached_to", L.part_id)) return L.index;
    std::string cur = p.parent; int guard = 0;
    while (!cur.empty() && guard++ < 32) { for (const auto& L : cp.levels) if (L.part_id == cur) return L.index; const auto* pp = g.part(cur); cur = pp ? pp->parent : ""; }
    return 0;
  };
  for (const auto& p : g.parts) {
    if (consumed.count(p.id)) continue;
    // what the roof carries, what is fixed to it or above it, what is mounted in it: on the roof, not inside a storey. A
    // room never stands on the roof - the roof is over it - and the space layout gives it its place (the owner's run of
    // 2026-10-24 17:44: the model said the Roof supports a "Ceiling" it called a room, and a block stood on the flat roof)
    if (!roof.empty() && p.role != SemanticRole::Space && (g.related(roof, "supports", p.id) || g.related(roof, "contains", p.id) || g.related(p.id, "attached_to", roof) || g.related(p.id, "above", roof) || g.related(roof, "below", p.id) || p.parent == roof)) {
      cp.on_roof.push_back(p.id);
      continue;
    }
    const char* why = p.role == SemanticRole::Space ? "a room; rooms are not laid out yet" : p.role == SemanticRole::Equipment ? "equipment; services are not routed yet"
                    : p.role == SemanticRole::Surface ? "a surface; finishes are not applied yet" : p.role == SemanticRole::Unknown ? "its role is unknown" : "not part of the envelope";
    cp.placed.push_back({p.id, levelOf(p), why});
  }
  if (!cp.placed.empty()) {
    std::string list; for (const auto& pl : cp.placed) { if (!list.empty()) list += ", "; list += cp.nameOf(pl.part_id); }
    cp.assumptions.push_back(std::to_string(cp.placed.size()) + " part(s) are placed inside their storey without a layout of their own: " + list);
  }
  if (!cp.on_roof.empty()) {
    std::string list; for (const auto& id : cp.on_roof) { if (!list.empty()) list += ", "; list += cp.nameOf(id); }
    cp.assumptions.push_back(std::to_string(cp.on_roof.size()) + " part(s) stand on the roof as blocks, 0.6 m by 0.6 m and 1.5 m tall where no size was said (a size this provider assumed): " + list);
  }
  return cp;
}

}  // namespace nexa::creation::procedural
