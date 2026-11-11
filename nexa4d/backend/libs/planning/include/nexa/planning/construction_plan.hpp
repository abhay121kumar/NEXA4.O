// nexa::planning — the construction plan: generic construction concepts between an understanding and geometry.
//
// A semantic graph says what a thing is made of and how the parts relate. Geometry needs more: where each level sits,
// how big the footprint is, which runs the walls follow, which wall each opening passes through, where a stair joins
// two levels, what covers the top. This contract carries exactly that, in metres, with every number either taken from
// the understanding or recorded as an assumption. Nothing here names a category: levels, walls, openings, stairs and
// a roof are how any storeyed construction is described - a home, a school, a barn, a hospital wing.
//
// The application's spatial planner fills it from a validated physical graph; a construction capability provider in
// the creation module turns it into a CreationPlan. planning owns the contract; neither side sees the other.
#pragma once

#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "nexa/foundation/serialization.hpp"

namespace nexa::planning {

using nexa::foundation::Json;

struct Footprint { double x_m = 0.0, y_m = 0.0; };                 // outer size of the envelope, centred on the origin

struct Level {
  std::string part_id, name;       // the graph part this level is (role: level)
  int index = 0;                   // 0 = lowest
  double elevation_m = 0.0;        // finished-floor height above the ground plane
  double height_m = 2.7;           // floor to the next floor (or to the roof)
  // The structural part that REALISES this level, when the plan states one (level --realized_by--> part). A level is
  // a spatial identity and owns no solid; the slab is that part's geometry. Empty when nothing is stated, and the
  // provider then raises a slab as its own explicit assumption, never as the level itself.
  std::string realized_by;
  bool realized_by_design = false;   // true when the realiser came from the provider's own design, not from a stated edge
  // The storey's own plan size (N8 step 2): its stated length and width when it states usable ones; else zero, which
  // means the envelope's footprint - every storey the same size, the convention a person expects unless they say
  // otherwise ("make the ground floor bigger" sizes that storey alone).
  Footprint footprint;
};

struct WallRun {
  std::string id;                  // plan key: "<part>/<side>_<level>" - unique, stable, traceable
  std::string part_id;             // the graph part these runs belong to: a wall part, or the level when no wall part exists
  int level = 0;
  std::string side;                // "south", "east", "north", "west" or a free name for interior runs
  double x0 = 0, y0 = 0, x1 = 0, y1 = 0;   // the run on the plan, metres
  double height_m = 2.7, thickness_m = 0.25;
};

struct Opening {
  std::string part_id;             // the graph part (role: opening); copies beyond the first are keyed "<part>#2", "#3", ...
  std::string kind;                // "door" | "window" | "opening" - construction vocabulary, not a category
  std::string wall_id;             // the WallRun it passes through
  double offset_m = 0.0;           // along the run from (x0, y0) to the opening's left edge
  double width_m = 0.9, height_m = 2.1, sill_m = 0.0;
  // A person said which storey and side this copy goes on ("add 2 windows on the first floor at the front"): a repair
  // may spread it along its run but never moves it to another side; when the run cannot hold it the plan is refused
  // (2026-10-21: two of four front windows went to the back and the left while NEXA said "at the front"). Not written
  // to the plan's JSON: where it stands is.
  bool placed_by_person = false;
  // The facade section (2026-11-05, reference 3): the frame's material when the section says one (else the usual teak or
  // white), and whether the pane is seen through in every view (the section's glass shows the lit room behind it).
  std::string frame_material;
  bool see_through = false;
  // placed by the style's facade section (2026-11-06): side by side, or one above another, by design; the solver neither
  // spreads nor moves an opening that keeps its place, and a run holding one is left as the section laid it out
  bool keeps_place = false;
  // the frame's width when the section says one (0: the usual 60 mm), how far the glass and its frame stand back from the
  // face, and a transom bar's height above the sill (0: none) - 2026-11-06, the owner's review
  double frame_width_m = 0.0, recess_m = 0.0, transom_m = 0.0;
};

/** A zone of a wall run (2026-11-05, the style's facade section): the run's pieces whose middle lies in it wear this material
 *  and stand this far proud of the face - the stone bay, the dark rail between the two rows of glass. */
struct FacadeZone { std::string wall_id, material; double from_m = 0.0, to_m = 0.0, z0_m = 0.0, z1_m = 1e9, proud_m = 0.0; };
/** A piece of the facade section of its own - the stone bay's top above the roof, the band between the floors, one cladding
 *  board - a box in plan coordinates (its centre, its size along the run, out of the face and up, turned with the run), keyed
 *  under the wall part so a person finds it with the walls. */
struct FacadePiece {
  std::string key, name, parent, material;
  double x_m = 0.0, y_m = 0.0, z_m = 0.0, sx_m = 0.1, sy_m = 0.1, sz_m = 0.1, yaw_deg = 0.0, outward_x = 0.0, outward_y = 0.0;
};

struct Stair {
  std::string part_id;             // the graph part (role: circulation)
  int from_level = 0, to_level = 1;
  double x_m = 0.0, y_m = 0.0;     // where the lower end stands on the plan
  double width_m = 1.0, run_m = 3.0;
};

struct Roof {
  std::string part_id;
  std::string kind = "pitched";    // "pitched" | "flat"
  double pitch_deg = 30.0, overhang_m = 0.3, thickness_m = 0.2;
  std::string material = "tile";   // the deck's or the slopes' material when nothing names one (a style may say "concrete", 2026-11-06)
};

/** A part the plan could not lay out: it is placed inside its level so it exists and can be found, and the plan says so. */
struct PlacedInside { std::string part_id; int level = 0; std::string reason; };

/** A surface on a host (flooring on a storey, roofing on the roof, cladding on the walls) or a member under one (joists
 *  under a storey, trusses under the roof). host_kind: "level" | "roof" | "walls"; host: the level part id for a level. */
struct Attached { std::string part_id, host_kind, host; };

/** A point on the plan, metres: x and y as the wall runs use them, z above the ground plane. */
struct PlanPoint { double x = 0.0, y = 0.0, z = 0.0; };

/**
 * A system that runs through the construction (inside the home, 2026-10-27): what it carries, from where, in what.
 * One shape for water, drains and wiring - a source, a carrier, a colour a person reads it by - so a view, a schedule
 * and a sentence need no word for any one of them. `source` is where the carrier enters: "underground" (below the
 * ground at `source_side`), "overhead" (above the ground at that side), "roof". `basis` says where the carrier's size
 * came from, so a size nobody said is never presented as a fact.
 */
struct ServiceSystem {
  std::string id;                  // "water_supply" | "drainage" | "electricity" - the plan's own word, stable
  std::string name;                // what a person reads: "Water supply"
  std::string medium;              // "water" | "waste" | "electricity"
  std::string carrier;             // "pipe" | "cable"
  std::string material;            // the carrier's material word, for the colour it is drawn in
  std::string source;              // "underground" | "overhead" | "roof" for a system that flows IN; "outfall" for one that flows OUT (drains)
  std::string source_side;         // "south" | "north" | ...: the side of the plan the source (or the outfall) lies beyond
  PlanPoint source_at;             // where every path starts, for a system that flows in; where they all end, for one that flows out
  double main_bore_m = 0.0;        // the carrier from the source
  double branch_bore_m = 0.0;      // the carrier to one fitting
  std::string basis, source_note;  // "convention" with the standard the table follows; "sourced" only for a document NEXA read
};

/**
 * One straight piece of a carrier: from one point to the next, this thick, this far along its PATH. A path begins at
 * the system's source for a system that flows in (water, electricity) and at a fitting's outlet for one that flows
 * out (drains); where paths join, the joined piece begins at the largest step reaching it. The view draws the flow
 * by this step, so it moves from the mains to the taps and from the taps to the sewer.
 */
struct ServiceRun {
  std::string id;                  // plan key: "assumed <system>/<n>"
  std::string system_id;
  PlanPoint from, to;
  double bore_m = 0.0;
  double step_m = 0.0;             // distance along the path to `from`: see above
  std::string feeds;               // the fitting this run ends at, or "" for a trunk
  std::string where;               // "ground" | "under slab" | "in wall" | "in ceiling": for the words and the schedule
  int level = 0;                   // the storey this piece SERVES (a riser to the first floor serves the first floor, whatever it passes): what a change names
};

/**
 * Something fixed or placed in a room (or on a storey when there are no rooms): a tap, a basin, a light, a fan, a
 * socket, a sofa, a bed, a person. `kind` is construction vocabulary (never a category); `systems` names the systems
 * it is served by; `mount` says what it is fixed to, which decides how it is drawn and which stage builds it.
 */
struct Fitting {
  std::string id;                  // plan key: "<room or level>/assumed <kind>"
  std::string kind;                // "sink" | "basin" | "wc" | "shower" | "light" | "fan" | "switch" | "socket" | "meter" | "sofa" | "bed" | "table" | "person" | "chamber" | "board"
  std::string name;                // what a person reads
  std::string room_id;             // the region it stands in, or "" for a storey without rooms
  int level = 0;
  PlanPoint at;                    // its centre on the plan
  double length_m = 0.0, width_m = 0.0, height_m = 0.0;
  double yaw_deg = 0.0;            // turned on the plan, so a bed lies along its wall
  std::string mount;               // "floor" | "wall" | "ceiling" | "ground"
  std::string material;
  std::vector<std::string> systems;
  std::string basis, source_note;  // where its size came from
};

struct ConstructionPlan {
  std::string subject, subject_type;         // "small two-storey family home", "understood.small_two_storey_family_home"
  std::map<std::string, std::string> names;  // part id -> the name a person reads, for every part the plan mentions
  std::map<std::string, std::string> materials;   // part id -> material the understanding gave, where it did
  std::map<std::string, std::string> provenance;  // part id -> where the part came from (user_stated, model_inferred, derived, ...), for the origin records (N3)
  std::map<std::string, std::string> claim_ids;   // part id -> the retrieved claim it came from, when it did (N4)
  Footprint footprint;
  std::vector<Level> levels;                 // ordered by index
  std::vector<WallRun> walls;
  std::vector<Opening> openings;
  std::vector<Stair> stairs;
  std::optional<Roof> roof;
  std::string foundation_part_id;            // empty when the understanding names no foundation
  std::vector<PlacedInside> placed;
  // Parts the roof carries or that are fixed to it (a chimney "on the roof"): they stand on the roof, never inside a
  // storey. Added 2026-10-02, when a person could first add such a part and it appeared as a block on the ground floor.
  std::vector<std::string> on_roof;
  // Parts that are the answer's own name for a group of its rooms ("Interior Spaces" over the bedrooms and the kitchen,
  // 2026-10-30): their rooms are laid out, and each is raised as a part with nothing of its own drawn - never one more room.
  std::vector<std::string> groups;
  // What the person took away (2026-10-19): the envelope then builds without it and invents no assumed one in its place
  bool roof_taken_away = false, openings_taken_away = false;
  // The architectural language the thing is built in (2026-11-05): a style id of the catalogue (nexa/planning/styles.hpp),
  // "usual" when the brief names none. It decides only what nobody sized or named; the envelope reads its numbers.
  std::string style_id = "usual";
  // why that style, in words the assumptions use (2026-11-08): "the brief says modern", or the catalogue's own words for its
  // default when the brief names none; empty keeps the older wording. Not written to the plan's JSON.
  std::string style_why;
  // the style's facade section as planned on this thing (2026-11-05): empty for the usual style
  std::vector<FacadeZone> facade_zones;
  std::vector<FacadePiece> facade_pieces;
  std::vector<Attached> layers, members;
  // Inside the home (2026-10-27): the systems that run through it, their straight pieces, and what is fixed or placed
  // in its rooms. Filled by the services planner after the rooms are laid out; empty for a plan that has no storey.
  std::vector<ServiceSystem> services;
  std::vector<ServiceRun> runs;
  std::vector<Fitting> fittings;
  std::vector<std::string> assumptions, limitations;
  // What the understanding states for each part's own size (part id -> measure -> metres, the largest when said more
  // than once), so a provider builds a part at the size it was given - a chimney "1 m wide", a foundation "0.5 m tall" -
  // and uses its own default only where nothing was said (2026-10-02: the card said "Foundation height about 0.5 m"
  // beside a foundation built 0.3 m tall).
  std::map<std::string, std::map<std::string, double>> stated_sizes;
  // How well sourced each of those sizes is (part id -> measure -> rank): 4 the person's, 3 a document's, 2 NEXA's own
  // working, 1 a provider's default, 0 the model's estimate. A provider that may read one extent under several measures
  // (a slab's thickness said as its height) takes the best-sourced one first (statedFirstOf, 2026-10-22).
  std::map<std::string, std::map<std::string, int>> stated_rank;
  static int rankOf(const std::string& provenance) {
    return provenance == "user_stated" ? 4 : provenance == "retrieved_reference" ? 3 : provenance == "derived" ? 2 : provenance == "provider_default" ? 1 : 0;
  }
  // How many of a part there are, for every part counted more than once (part id -> count): a provider building copies
  // of something other than an opening or a stair reads it here (2026-10-21: "add one more chimini on the roof" counted
  // two chiminis and the roof stood with one).
  std::map<std::string, int> counts;
  // What cannot be built as it was asked, in plain words (a person's count beyond what this provider builds): the
  // provider refuses the plan with these rather than build fewer without a word (2026-10-21).
  std::vector<std::string> refusals;
  // Every value this provider chose that nobody said, as a layer the person can change (owner's process of 2026-10-22:
  // assume, build, then say point-wise what was assumed and why): [{"about" part id or "" for the whole thing,
  // "about_name", "what", "value", "why", "basis": "sourced" | "calculated" | "convention", "source", "change"}].
  // `assumptions` above stays the engineering record; this is what the person is told.
  Json assumed = Json::array();
  void assume(const std::string& about, const std::string& what, const std::string& value, const std::string& why, const std::string& basis,
              const std::string& change, const std::string& source = "") {
    assumed.push_back(Json{{"about", about}, {"about_name", about.empty() ? subject : nameOf(about)}, {"what", what}, {"value", value}, {"why", why},
                           {"basis", basis}, {"source", source}, {"change", change}});
  }

  /** Enough to raise an envelope: at least one level and a footprint with area. */
  bool hasEnvelope() const { return !levels.empty() && footprint.x_m > 0.0 && footprint.y_m > 0.0; }
  /** One storey's plan size: its own when it states one, else the envelope's. */
  Footprint footprintOf(int level) const {
    for (const auto& L : levels) if (L.index == level) return L.footprint.x_m > 0.0 && L.footprint.y_m > 0.0 ? L.footprint : footprint;
    return footprint;
  }
  /** The plan two storeys share: what joins them (a stair) stands within both. */
  Footprint footprintWithin(int a, int b) const { const Footprint fa = footprintOf(a), fb = footprintOf(b); return {std::min(fa.x_m, fb.x_m), std::min(fa.y_m, fb.y_m)}; }
  /** The size the understanding states for `part_id`'s `measure`, when it lies in [lo, hi]; else `fallback`. */
  double statedOr(const std::string& part_id, const std::string& measure, double fallback, double lo, double hi) const {
    auto p = stated_sizes.find(part_id); if (p == stated_sizes.end()) return fallback;
    auto m = p->second.find(measure); if (m == p->second.end()) return fallback;
    return m->second >= lo && m->second <= hi ? m->second : fallback;
  }
  /** The first of `measures` stated for the part within [lo, hi], the best-sourced first and, among equals, in the order
   *  given; `fallback` when none is. `used` names the measure read (empty for the fallback). */
  double statedFirstOf(const std::string& part_id, const std::vector<std::string>& measures, double fallback, double lo, double hi, std::string* used = nullptr) const {
    int best = -1; double value = fallback; if (used) used->clear();
    const auto p = stated_sizes.find(part_id);
    if (p == stated_sizes.end()) return fallback;
    const auto r = stated_rank.find(part_id);
    for (const auto& m : measures) {
      const auto v = p->second.find(m);
      if (v == p->second.end() || v->second < lo || v->second > hi) continue;
      const int rank = r == stated_rank.end() || !r->second.count(m) ? 0 : r->second.at(m);
      if (rank > best) { best = rank; value = v->second; if (used) *used = m; }
    }
    return value;
  }
  std::string nameOf(const std::string& part_id) const { auto it = names.find(part_id); return it == names.end() ? part_id : it->second; }
  int countOf(const std::string& part_id) const { auto it = counts.find(part_id); return it == counts.end() ? 1 : std::max(1, it->second); }
  std::string materialOf(const std::string& part_id, const std::string& fallback) const { auto it = materials.find(part_id); return it == materials.end() || it->second.empty() ? fallback : it->second; }

  Json toJson() const {
    Json j{{"subject", subject}, {"subject_type", subject_type}, {"style", style_id}, {"footprint", {{"x_m", footprint.x_m}, {"y_m", footprint.y_m}}},
           {"foundation_part_id", foundation_part_id}, {"assumptions", assumptions}, {"limitations", limitations}, {"names", names},
           {"levels", Json::array()}, {"walls", Json::array()}, {"openings", Json::array()}, {"stairs", Json::array()}, {"placed", Json::array()}, {"on_roof", on_roof}};
    for (const auto& l : levels) j["levels"].push_back({{"part_id", l.part_id}, {"name", l.name}, {"index", l.index}, {"elevation_m", l.elevation_m}, {"height_m", l.height_m}, {"footprint", {{"x_m", l.footprint.x_m}, {"y_m", l.footprint.y_m}}}});
    for (const auto& w : walls) j["walls"].push_back({{"id", w.id}, {"part_id", w.part_id}, {"level", w.level}, {"side", w.side}, {"x0", w.x0}, {"y0", w.y0}, {"x1", w.x1}, {"y1", w.y1}, {"height_m", w.height_m}, {"thickness_m", w.thickness_m}});
    for (const auto& o : openings) j["openings"].push_back({{"part_id", o.part_id}, {"kind", o.kind}, {"wall_id", o.wall_id}, {"offset_m", o.offset_m}, {"width_m", o.width_m}, {"height_m", o.height_m}, {"sill_m", o.sill_m}});
    for (const auto& s : stairs) j["stairs"].push_back({{"part_id", s.part_id}, {"from_level", s.from_level}, {"to_level", s.to_level}, {"x_m", s.x_m}, {"y_m", s.y_m}, {"width_m", s.width_m}, {"run_m", s.run_m}});
    for (const auto& p : placed) j["placed"].push_back({{"part_id", p.part_id}, {"level", p.level}, {"reason", p.reason}});
    if (roof) j["roof"] = {{"part_id", roof->part_id}, {"kind", roof->kind}, {"pitch_deg", roof->pitch_deg}, {"overhang_m", roof->overhang_m}, {"thickness_m", roof->thickness_m}};
    if (!facade_pieces.empty() || !facade_zones.empty()) j["facade"] = {{"zones", static_cast<int>(facade_zones.size())}, {"pieces", static_cast<int>(facade_pieces.size())}};
    auto pt = [](const PlanPoint& p) { return Json{{"x", p.x}, {"y", p.y}, {"z", p.z}}; };
    if (!services.empty()) { j["services"] = Json::array(); for (const auto& s : services) j["services"].push_back({{"id", s.id}, {"name", s.name}, {"medium", s.medium}, {"carrier", s.carrier}, {"material", s.material}, {"source", s.source}, {"source_side", s.source_side}, {"source_at", pt(s.source_at)}, {"main_bore_m", s.main_bore_m}, {"branch_bore_m", s.branch_bore_m}, {"basis", s.basis}, {"source_note", s.source_note}}); }
    if (!runs.empty()) { j["runs"] = Json::array(); for (const auto& r : runs) j["runs"].push_back({{"id", r.id}, {"system_id", r.system_id}, {"from", pt(r.from)}, {"to", pt(r.to)}, {"bore_m", r.bore_m}, {"step_m", r.step_m}, {"feeds", r.feeds}, {"where", r.where}, {"level", r.level}}); }
    if (!fittings.empty()) { j["fittings"] = Json::array(); for (const auto& f : fittings) j["fittings"].push_back({{"id", f.id}, {"kind", f.kind}, {"name", f.name}, {"room_id", f.room_id}, {"level", f.level}, {"at", pt(f.at)}, {"length_m", f.length_m}, {"width_m", f.width_m}, {"height_m", f.height_m}, {"yaw_deg", f.yaw_deg}, {"mount", f.mount}, {"material", f.material}, {"systems", f.systems}, {"basis", f.basis}, {"source_note", f.source_note}}); }
    return j;
  }
};

}  // namespace nexa::planning
