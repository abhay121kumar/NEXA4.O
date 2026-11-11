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
#include "nexa/planning/styles.hpp"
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
  // the architectural language the brief named (2026-11-05): a style id of the catalogue; "usual" when none, and when
  // the word names a style the catalogue does not hold, which is said
  // a brief that names no style, or one the catalogue does not hold, is built in the catalogue's default (2026-11-08, the
  // owner: "the old ui don't make" - the house as the owner's reference, never the old one); "usual" only when the
  // catalogue names no default
  const std::string defaultStyle = nexa::planning::defaultStyleId();
  const bool defaultHeld = defaultStyle != "usual" && nexa::planning::styleOf(defaultStyle).id == defaultStyle;
  if (!g.request.style.empty() && nexa::planning::styleOf(g.request.style).id == g.request.style) { cp.style_id = g.request.style; cp.style_why = "the brief says " + g.request.style; }
  else {
    if (!g.request.style.empty())
      cp.limitations.push_back("the brief names the style '" + g.request.style + "', which NEXA's style catalogue does not hold; built " + (defaultHeld ? "in NEXA's default look" : "as usual"));
    if (defaultHeld) {
      cp.style_id = defaultStyle;
      cp.style_why = nexa::planning::defaultStyleWhy().empty() ? "NEXA builds the " + defaultStyle + " style when the brief names none" : nexa::planning::defaultStyleWhy();
    }
  }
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
    // a roof whose shape is a plate is flat (a person saying "make the roof flat" states exactly that); else the style the
    // brief names decides (2026-11-05: "modern" builds a flat roof); any other shape, or none, keeps the pitched default -
    // a default the assumptions already name
    const nexa::planning::Style& style = nexa::planning::styleOf(cp.style_id);
    if (const auto* rp = g.part(roof); rp && rp->shape == "plate") {
      R.kind = "flat"; cp.assumptions.push_back("'" + cp.nameOf(roof) + "' is built flat: its shape is a plate");
      // in a flat-roofed style, the person's flat roof is the style's own (2026-11-08: "make roof flat" on a house in the
      // reference look built a different flat roof and said it was "now flat")
      if (!style.usual() && style.roof_kind == "flat") { R.pitch_deg = 0.0; R.overhang_m = style.roof_overhang_m; R.thickness_m = style.roof_thickness_m; if (!style.roof_material.empty()) R.material = style.roof_material; }
    }
    else if (!style.usual() && style.roof_kind == "flat") {
      R.kind = "flat"; R.pitch_deg = 0.0; R.overhang_m = style.roof_overhang_m; R.thickness_m = style.roof_thickness_m;
      if (!style.roof_material.empty()) R.material = style.roof_material;   // a flat deck in concrete, never tiled (2026-11-06)
      const std::string roofWhy = cp.style_why.empty() ? "the brief says " + style.id : cp.style_why;
      cp.assumptions.push_back("'" + cp.nameOf(roof) + "' is built flat: the " + style.id + " style (" + roofWhy + ")");
      cp.assume(roof, "shape", "flat, " + num(R.thickness_m) + " m thick, because " + roofWhy,
                "nobody said the roof's shape, and the " + style.id + " style builds a flat roof", style.by == "person" ? "owner's reference" : "convention",
                std::string(), style.source_title);   // no sentence offered: "make the roof pitched" is not read yet (2026-11-08)
    }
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

  // ---- the facade section the style builds (2026-11-05, the owner's reference 3, the corner inside the red frame): on the
  //      front wall from its left end, a stacked-stone bay through both storeys with the tall window above and the door
  //      below, the wood cladding of the upper wall beside it, the dark band between the floors, and the ground-floor glass
  //      in two rows with dark frames. The openings already on the two front runs are moved to where the section puts them
  //      (the door into the bay, the windows past it); nothing else of the house moves. Every number is the catalogue's,
  //      read off the picture, and the assumption says so.
  {
    const nexa::planning::Style& style = nexa::planning::styleOf(cp.style_id);
    const nexa::planning::FacadeSection& fa = style.facade;
    if (fa.present && cp.levels.size() >= 2) {
      const std::string frontSide = sideOfWord("front");   // where the door is: the south run
      nexa::planning::WallRun* ground = nullptr; nexa::planning::WallRun* upper = nullptr;
      for (auto& w : cp.walls) { if (w.side != frontSide) continue; if (w.level == cp.levels[0].index) ground = &w; else if (w.level == cp.levels[1].index) upper = &w; }
      // each storey's front run measures from its own end: the two storeys' runs differ when one storey was made bigger
      // (2026-11-08: "make the ground floor bigger" was refused on every home in the reference look - the upper openings
      // were placed by the ground run's length and fell outside the shorter upper run)
      const double lenG = ground ? std::hypot(ground->x1 - ground->x0, ground->y1 - ground->y0) : 0.0;
      const double lenU = upper ? std::hypot(upper->x1 - upper->x0, upper->y1 - upper->y0) : 0.0;
      const double bayW = fa.stone_left_m + fa.stone_window_m + fa.stone_pier_m, sectionLen = fa.width_m();
      // where along the run: distances are measured from the section's outer end inward (the narrow stone strip at 0, then
      // the tall window, the pier, the clad wall). "left" means the left of the Studio's own picture of the front, which is
      // the run's END: the Studio's pictures show the plan mirrored (a left-handed engine), so facing the front the plan's
      // east end, where the run ends, appears on the left (checked on the pictures of 2026-11-06 00:01); "right" is the start
      const bool mirrored = fa.from != "right";
      auto runFrom = [mirrored](double runLen, double dist) { return mirrored ? runLen - dist : dist; };
      auto spanG = [&](double d0, double d1, double& s0, double& s1) { s0 = std::min(runFrom(lenG, d0), runFrom(lenG, d1)); s1 = std::max(runFrom(lenG, d0), runFrom(lenG, d1)); };
      auto spanU = [&](double d0, double d1, double& s0, double& s1) { s0 = std::min(runFrom(lenU, d0), runFrom(lenU, d1)); s1 = std::max(runFrom(lenU, d0), runFrom(lenU, d1)); };
      if (!ground || !upper) cp.limitations.push_back("the style's facade section needs a front wall on two storeys; built without it");
      else if (sectionLen + 0.3 > std::min(lenG, lenU)) cp.limitations.push_back("the style's facade section is " + num(sectionLen) + " m wide and the front wall only " + num(std::min(lenG, lenU)) + " m; built without it");
      else {
        // the openings already on the front runs: the door into the bay's slot under the tall window; the ground-floor window
        // past the section; the upper window at the clad wall's end (the boards leave room for it)
        double upperWindowFrom = -1.0, upperWindowTo = -1.0;
        std::vector<nexa::planning::Opening*> groundWindows, upperWindows;
        for (auto& o : cp.openings) {
          if (o.wall_id == ground->id) {
            if (o.kind == "door") {
              o.width_m = std::min(o.width_m, fa.stone_window_m);
              const double d0 = fa.stone_left_m + (fa.stone_window_m - o.width_m) / 2.0;
              double s0, s1; spanG(d0, d0 + o.width_m, s0, s1); o.offset_m = s0; o.frame_material = fa.frame_material; o.keeps_place = true;
              o.frame_width_m = fa.frame_width_m; o.recess_m = fa.recess_m;
            } else groundWindows.push_back(&o);
          } else if (o.wall_id == upper->id) {
            // past the section, like the ground-floor windows: the reference's clad wall is unbroken (2026-11-06; until then the
            // window stood at the clad wall's end and the boards stopped at it)
            o.frame_material = fa.frame_material; upperWindows.push_back(&o);
          }
        }
        // every window of a run past the section, spread evenly along the free stretch in their order (2026-11-08: each was put
        // at the same one place, so "add 2 windows" stacked two windows on the one already there and nothing showed)
        auto placePast = [&](std::vector<nexa::planning::Opening*>& pastWindows, double runLen, bool onGround) {
          double pastWidths = 0.0; for (const auto* pw : pastWindows) pastWidths += pw->width_m;
          const double pastFrom = sectionLen + 0.3, pastTo = runLen - 0.1;
          const double pastGap = std::max(0.1, (pastTo - pastFrom - pastWidths) / static_cast<double>(pastWindows.size() + 1));
          double pastAt = pastFrom + pastGap;
          for (auto* pw : pastWindows) {
            double s0, s1;
            if (onGround) spanG(pastAt, pastAt + pw->width_m, s0, s1); else spanU(pastAt, pastAt + pw->width_m, s0, s1);
            pw->offset_m = std::clamp(s0, 0.1, std::max(0.1, runLen - pw->width_m - 0.1)); pw->keeps_place = true;
            pastAt += pw->width_m + pastGap;
          }
        };
        placePast(groundWindows, lenG, true);
        placePast(upperWindows, lenU, false);
        // the tall window in the stone bay, on the first floor
        { nexa::planning::Opening t; t.part_id = upper->id + "/facade tall window"; t.kind = "window"; t.wall_id = upper->id;
          double s0, s1; spanU(fa.stone_left_m, fa.stone_left_m + fa.tall_window_w_m, s0, s1); t.offset_m = s0;
          t.width_m = fa.tall_window_w_m; t.sill_m = fa.tall_window_sill_m; t.height_m = std::min(fa.tall_window_h_m, upper->height_m - t.sill_m - 0.1);
          t.frame_material = fa.frame_material; t.see_through = fa.see_through; t.keeps_place = true;
          t.frame_width_m = fa.frame_width_m; t.recess_m = fa.recess_m; t.transom_m = fa.tall_window_transom_m; cp.openings.push_back(t); }
        // the ground-floor glass: a lower row to the floor, a dark rail, a row of small panes above it
        const int panels = std::max(1, static_cast<int>(std::floor(fa.glazing_length_m / fa.panel_m + 1e-6)));
        const double panelW = fa.glazing_length_m / panels;
        const double lowerH = std::min(fa.lower_m, ground->height_m - 0.6), railTop = lowerH + fa.rail_m;
        const double upperH = std::min(fa.upper_m, ground->height_m - railTop - 0.1);
        for (int k = 0; k < panels; ++k) {
          nexa::planning::Opening lo; lo.part_id = ground->id + "/facade glass " + std::to_string(k + 1); lo.kind = "window"; lo.wall_id = ground->id;
          { double s0, s1; spanG(bayW + k * panelW, bayW + (k + 1) * panelW, s0, s1); lo.offset_m = s0; }
          lo.width_m = panelW; lo.height_m = lowerH; lo.sill_m = 0.0; lo.frame_material = fa.frame_material; lo.see_through = fa.see_through; lo.keeps_place = true;
          lo.frame_width_m = fa.frame_width_m; lo.recess_m = fa.recess_m;
          cp.openings.push_back(lo);
          if (upperH > 0.2) { nexa::planning::Opening hi = lo; hi.part_id = ground->id + "/facade clerestory " + std::to_string(k + 1); hi.sill_m = railTop; hi.height_m = upperH; cp.openings.push_back(hi); }
        }
        // the zones: the stone bay on both storeys, proud of the face; the dark rail between the two rows of glass
        { double b0, b1, u0, u1, g0, g1; spanG(0.0, bayW, b0, b1); spanU(0.0, bayW, u0, u1); spanG(bayW, bayW + fa.glazing_length_m, g0, g1);
          cp.facade_zones.push_back({ground->id, fa.stone_material, b0, b1, 0.0, 1e9, fa.stone_proud_m});
          cp.facade_zones.push_back({upper->id, fa.stone_material, u0, u1, 0.0, 1e9, fa.stone_proud_m});
          cp.facade_zones.push_back({ground->id, fa.rail_material, g0, g1, lowerH - 0.01, railTop + 0.01, fa.band_proud_m}); }
        // the pieces of its own, in plan coordinates along the upper storey's front run (each of them stands on or above the
        // upper storey: the stone bay's top above the roof, the band under the upper floor, the roof's edge, the boards)
        const double dx = (upper->x1 - upper->x0) / lenU, dy = (upper->y1 - upper->y0) / lenU, nx = dy, ny = -dx;   // along the run; outward
        const double yawDeg = std::atan2(dy, dx) * 180.0 / 3.14159265358979323846;
        const nexa::planning::Level& L1 = cp.levels[1];
        double topZ = 0.0; for (const auto& L : cp.levels) topZ = std::max(topZ, L.elevation_m + L.height_m);
        const double roofT = cp.roof ? (cp.roof->kind == "flat" ? cp.roof->thickness_m : 0.0) : (style.roof_kind == "flat" ? style.roof_thickness_m : 0.0);
        const double face = upper->thickness_m / 2.0;   // the outer face, out from the run's line
        auto piece = [&](const std::string& key, const std::string& name, const std::string& mat, double s0, double s1, double out0, double out1, double z0, double z1) {
          nexa::planning::FacadePiece p; p.key = ground->part_id + "/facade/" + key; p.name = name; p.parent = ground->part_id; p.material = mat;
          const double s = (s0 + s1) / 2.0, out = (out0 + out1) / 2.0;
          p.x_m = upper->x0 + dx * s + nx * out; p.y_m = upper->y0 + dy * s + ny * out; p.z_m = (z0 + z1) / 2.0;
          p.sx_m = s1 - s0; p.sy_m = out1 - out0; p.sz_m = z1 - z0; p.yaw_deg = yawDeg; p.outward_x = nx; p.outward_y = ny;
          cp.facade_pieces.push_back(p);
        };
        { double s0, s1; spanU(0.0, bayW, s0, s1);
          if (fa.stone_above_roof_m > 0.0) piece("stone top", "stone bay, above the roof", fa.stone_material, s0, s1, -face, face + fa.stone_proud_m, topZ, topZ + roofT + fa.stone_above_roof_m); }
        const double bandZ0 = L1.elevation_m - fa.band_below_floor_m, bandZ1 = bandZ0 + fa.band_height_m;
        // the band: from the bay to the clad wall's end, or to the wall's far end when the section says so (2026-11-06, the
        // owner's review: a short strip read as a separate piece; the picture's band runs on under the whole upper floor)
        { double s0, s1; spanU(bayW, fa.band_to_wall_end ? lenU : sectionLen, s0, s1); piece("band", "dark band between the floors", fa.band_material, s0, s1, face, face + fa.band_proud_m, bandZ0, bandZ1); }
        // the roof's edge along the front, a dark band like the picture's fascia, over the whole wall (2026-11-06)
        if (!fa.roof_edge_material.empty() && fa.roof_edge_height_m > 0.0)
          piece("roof edge", "dark band at the roof's edge", fa.roof_edge_material, 0.0, lenU, face, face + fa.roof_edge_proud_m, topZ + roofT - fa.roof_edge_height_m, topZ + roofT + 0.01);
        const double boardZ0 = bandZ1 + fa.cladding_above_band_m, boardZ1 = topZ - 0.02, pitch = fa.board_m + fa.gap_m;
        // a dark backing behind the boards, so the gaps between them read as shadow, not as the wall's own colour (2026-11-06)
        { double s0, s1; spanU(bayW, bayW + fa.cladding_length_m, s0, s1); piece("backing", "dark backing behind the cladding", fa.band_material, s0, s1, face + 0.002, face + 0.006, boardZ0, boardZ1); }
        const int boards = std::max(1, static_cast<int>(std::floor((fa.cladding_length_m + fa.gap_m) / pitch + 1e-6)));
        int placedBoards = 0;
        for (int k = 0; k < boards; ++k) {
          double s0, s1; spanU(bayW + k * pitch, bayW + k * pitch + fa.board_m, s0, s1);
          if (upperWindowFrom >= 0.0 && s1 > upperWindowFrom - 0.03 && s0 < upperWindowTo + 0.03) continue;   // the upper window keeps its place in the clad wall
          piece("board " + std::to_string(++placedBoards), "cladding board " + std::to_string(placedBoards), fa.cladding_material, s0, s1, face + 0.005, face + 0.005 + fa.board_thickness_m, boardZ0, boardZ1);
        }
        cp.assume("", "front-left corner", "reference 3's corner section: a " + num(bayW) + " m stacked-stone bay through both floors with the tall window above and the door below, " + std::to_string(placedBoards) + " vertical wood boards on the upper wall, a " + num(fa.band_height_m) + " m dark band between the floors, and " + std::to_string(panels) + " glass panels in two rows on the ground floor, all with dark frames",
                  (cp.style_why.empty() ? "the brief says " + style.id : cp.style_why) + ", and the owner chose this corner of reference 3 to be built as it is; every size is read off the picture by eye", "owner's reference", "", style.source_title);
      }
    }
  }

  // ---- the style's cladding all round (2026-11-08, the owner's ruling: "the whole house not only part ... each and every
  //      part same" - reference 3's upper floor is clad all round in vertical dark wood boards over a dark backing, with a dark
  //      band at the floor line): on every exterior run of every upper storey, past the facade section's own stretch, the
  //      boards stopping at every opening and going on below its sill and above its head. The material is the style's
  //      upper-wall surface (data); nothing here names a house.
  {
    const nexa::planning::Style& cladStyle = nexa::planning::styleOf(cp.style_id);
    const nexa::planning::FacadeSection& cladFa = cladStyle.facade;
    const bool cladded = !cladStyle.upper_walls.empty() && cladStyle.upper_walls != "plaster" && cp.levels.size() >= 2;
    if (cladded) {
      static const char* const compassSides[] = {"south", "east", "north", "west"};
      const std::string cladFront = sideOfWord("front");
      const bool sectionBuilt = !cp.facade_pieces.empty();
      const double cladSection = cladFa.present ? cladFa.width_m() : 0.0;
      const double boardT = cladFa.present ? cladFa.board_thickness_m : 0.02;   // how far the cladding stands off the wall
      const std::string backingMat = cladFa.present ? cladFa.band_material : (cladStyle.trim_material.empty() ? "charcoal" : cladStyle.trim_material);
      const nexa::planning::Level& firstUpper = cp.levels[1];
      const double bandBelow = cladFa.present ? cladFa.band_below_floor_m : 0.25, bandH = cladFa.present ? cladFa.band_height_m : 0.35, bandProud = cladFa.present ? cladFa.band_proud_m : 0.1;
      int cladBoards = 0, cladRuns = 0;
      for (const auto& run : cp.walls) {
        if (std::find(std::begin(compassSides), std::end(compassSides), run.side) == std::end(compassSides)) continue;   // exterior runs only
        const auto lvl = std::find_if(cp.levels.begin(), cp.levels.end(), [&](const nexa::planning::Level& L) { return L.index == run.level; });
        if (lvl == cp.levels.end() || lvl->index == cp.levels.front().index) continue;   // the upper storeys
        const double runLen = std::hypot(run.x1 - run.x0, run.y1 - run.y0);
        if (runLen < 0.3) continue;
        const double ux = (run.x1 - run.x0) / runLen, uy = (run.y1 - run.y0) / runLen, ox = uy, oy = -ux;   // along; outward
        const double runYaw = std::atan2(uy, ux) * 180.0 / 3.14159265358979323846, cladFace = run.thickness_m / 2.0;
        // the stretch the facade section already dresses (front run, measured from the run's end when mirrored)
        double skip0 = -1.0, skip1 = -1.0;
        if (sectionBuilt && run.side == cladFront && lvl->index == firstUpper.index) {
          if (cladFa.from != "right") { skip0 = runLen - cladSection; skip1 = runLen; } else { skip0 = 0.0; skip1 = cladSection; }
        }
        const double z0 = lvl->index == firstUpper.index ? firstUpper.elevation_m - bandBelow + bandH : lvl->elevation_m, z1 = lvl->elevation_m + lvl->height_m - 0.02;
        auto cladPiece = [&](const std::string& key, const std::string& name, const std::string& mat, double s0, double s1, double out0, double out1, double pz0, double pz1) {
          if (s1 - s0 <= 0.01 || pz1 - pz0 <= 0.01) return;
          nexa::planning::FacadePiece p; p.key = run.id + "/cladding/" + key; p.name = name; p.parent = run.part_id; p.material = mat;
          const double s = (s0 + s1) / 2.0, out = (out0 + out1) / 2.0;
          p.x_m = run.x0 + ux * s + ox * out; p.y_m = run.y0 + uy * s + oy * out; p.z_m = (pz0 + pz1) / 2.0;
          p.sx_m = s1 - s0; p.sy_m = out1 - out0; p.sz_m = pz1 - pz0; p.yaw_deg = runYaw; p.outward_x = ox; p.outward_y = oy;
          cp.facade_pieces.push_back(p);
        };
        // the openings of this run, as spans along it with their heights above the storey's floor
        struct CladGap { double s0, s1, zLo, zHi; };
        std::vector<CladGap> cladGaps;
        for (const auto& op : cp.openings) if (op.wall_id == run.id) cladGaps.push_back({op.offset_m - 0.03, op.offset_m + op.width_m + 0.03, lvl->elevation_m + op.sill_m - 0.03, lvl->elevation_m + op.sill_m + op.height_m + 0.03});
        // the band at the floor line, on every upper run but the one the section dresses
        if (lvl->index == firstUpper.index && !(sectionBuilt && run.side == cladFront))
          cladPiece("band", "dark band between the floors", backingMat, 0.0, runLen, cladFace, cladFace + bandProud, firstUpper.elevation_m - bandBelow, firstUpper.elevation_m - bandBelow + bandH);
        // the cladding as panels of the boards' textured material (its texture is laid by real size, so its boards read at
        // their width): one panel per stretch between openings, the storey's height; over an opening's span, below its sill
        // and above its head (2026-11-08: a piece per board and per backing doubled the house's pieces, 547 to 1161, and two
        // in-engine timing tests failed; the reference-3 corner keeps its own boards)
        std::vector<double> cuts{0.0, runLen};
        if (skip0 >= 0.0) { cuts.push_back(std::clamp(skip0, 0.0, runLen)); cuts.push_back(std::clamp(skip1, 0.0, runLen)); }
        for (const auto& gp : cladGaps) { cuts.push_back(std::clamp(gp.s0, 0.0, runLen)); cuts.push_back(std::clamp(gp.s1, 0.0, runLen)); }
        std::sort(cuts.begin(), cuts.end());
        cuts.erase(std::unique(cuts.begin(), cuts.end(), [](double x, double y) { return std::fabs(x - y) < 1e-6; }), cuts.end());
        int k = 0;
        for (std::size_t c = 0; c + 1 < cuts.size(); ++c) {
          const double b0 = cuts[c], b1 = cuts[c + 1], mid = (b0 + b1) / 2.0;
          if (b1 - b0 < 0.02 || (skip0 >= 0.0 && mid > skip0 && mid < skip1)) continue;
          std::vector<std::pair<double, double>> spans{{z0, z1}};
          for (const auto& gp : cladGaps) {
            if (!(mid > gp.s0 && mid < gp.s1)) continue;
            std::vector<std::pair<double, double>> cut;
            for (const auto& [a, b] : spans) { if (gp.zLo > a) cut.push_back({a, std::min(b, gp.zLo)}); if (gp.zHi < b) cut.push_back({std::max(a, gp.zHi), b}); }
            spans = cut;
          }
          for (const auto& [a, b] : spans) {
            if (b - a < 0.05) continue;
            cladPiece("panel " + std::to_string(++k), "wood cladding", cladStyle.upper_walls, b0, b1, cladFace + 0.002, cladFace + 0.002 + boardT, a, b);
            ++cladBoards;
          }
        }
        ++cladRuns;
      }
      if (cladBoards > 0)
        cp.assume("", "upper walls", "vertical " + cladStyle.upper_walls + " boards on " + std::to_string(cladRuns) + " outer walls of the upper floors (" + std::to_string(cladBoards) + " stretches between the openings), with a dark band at the floor line",
                  (cp.style_why.empty() ? "the brief says " + cladStyle.id : cp.style_why) + ": reference 3's upper floor is clad all round in vertical dark wood boards", "owner's reference", "", cladStyle.source_title);
    }
  }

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
