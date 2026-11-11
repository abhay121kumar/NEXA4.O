// nexa::planning — the style catalogue: the architectural language a storeyed thing is built in, as data
// (backend/assets/knowledge/vocabulary/styles-v1.json; docs/roadmap/NEXA-FIVE-VIEWS-DESIGN-AND-EXPERIMENTS-2026-11-05.md
// section 6). A style changes only what nobody said: the roof's form and what stands on its edge, how far the upper
// storey projects, where a balcony is, how big the openings are, what the frames and surfaces are made of. A person's
// own numbers win over every entry. "usual" is what NEXA built before any style existed and is also the built-in
// fallback when the file is not loaded. A brief that names no style is built in the catalogue's "default" (2026-11-08, the
// owner: "the old ui don't make" - the house is built as the owner's reference, never the old one), else in "usual".
//
// Loaded once by the composition root and the command line (loadStyles), like the finishes; read by the storey planner
// (the plan's style id) and the envelope provider (the numbers). Nothing in code names a style: the brief's word does,
// through brief-word-definitions-v1.json (role "style").
#pragma once

#include <map>
#include <string>
#include <vector>

#include "nexa/foundation/serialization.hpp"

namespace nexa::planning {

using nexa::foundation::Json;

struct StyleOpening { double width_m = 0.0, height_m = 0.0, sill_m = 0.0; bool glass = false, sliding = false; };

/** A facade section a style builds on the front wall from one end (2026-11-05, the owner's reference 3, the corner inside the
 *  red frame): a stacked-stone bay through both storeys holding the tall window above and the door below, the wood cladding
 *  of the upper wall beside it, the dark band between the floors, and the ground-floor glass in two rows with dark frames.
 *  Every number comes from the catalogue file, read off the picture by eye, and is said so. `present` is false for a style
 *  with no such section. */
struct FacadeSection {
  bool present = false;
  int reference = 0;
  std::string wall = "front", from = "left", source_id, basis;
  std::string stone_material = "ledge stone";
  double stone_left_m = 0.55, stone_window_m = 1.0, stone_pier_m = 0.85, stone_proud_m = 0.15, stone_above_roof_m = 0.3;
  double tall_window_w_m = 1.0, tall_window_h_m = 1.2, tall_window_sill_m = 0.2, tall_window_transom_m = 0.0;
  // the frames' width and how far the glass stands back in its reveal (2026-11-06, the owner's review: flush glass read flat)
  double frame_width_m = 0.06, recess_m = 0.0;
  bool band_to_wall_end = false;   // the band runs from the bay to the wall's far end, not only along the clad wall
  std::string roof_edge_material;  // a band along the front wall at the roof's edge (reference 3's dark fascia), none when empty
  double roof_edge_height_m = 0.0, roof_edge_proud_m = 0.0;
  std::string cladding_material = "wood siding";
  double cladding_length_m = 2.75, board_m = 0.12, gap_m = 0.02, board_thickness_m = 0.02, cladding_above_band_m = 0.0;
  std::string band_material = "charcoal";
  double band_height_m = 0.33, band_below_floor_m = 0.2, band_proud_m = 0.05;
  double glazing_length_m = 2.75, panel_m = 0.9, lower_m = 1.85, rail_m = 0.25, upper_m = 0.5;
  std::string rail_material = "charcoal", frame_material = "charcoal";
  bool see_through = true;
  double width_m() const { return stone_left_m + stone_window_m + stone_pier_m + std::max(cladding_length_m, glazing_length_m); }
};

struct Style {
  std::string id = "usual", says, source_id, source_title, source_kind, by;
  std::vector<std::string> words;                       // the brief words that name it
  // the roof
  std::string roof_kind = "pitched";                    // "pitched" | "flat"
  std::string roof_material;                            // the deck's material when the style says one ("concrete", 2026-11-06); empty keeps the usual
  double roof_pitch_deg = 30.0, roof_overhang_m = 0.3, roof_thickness_m = 0.2, parapet_m = 0.0, parapet_thickness_m = 0.2, fascia_m = 0.0;
  // the upper storey's projection over the storey below, and the balcony cut into it
  double projection_depth_m = 0.0; std::string projection_side;
  double balcony_depth_m = 0.0, balcony_rail_height_m = 0.0; std::string balcony_rail, balcony_floor_material;
  // the openings nobody sized
  StyleOpening door{0.9, 2.1, 0.0}, ground_window{1.2, 1.2, 0.9}, upper_window{1.2, 1.2, 0.9};
  double full_height_m = 0.0, full_height_panel_m = 0.0; std::vector<std::string> full_height_sides;
  std::string frame_material; double opening_recess_m = 0.0;
  // the surfaces
  std::string upper_walls, upper_shade, ground_walls, cladding_material, pier_material, trim_material;
  std::vector<std::string> cladding_planes;
  double pier_width_m = 0.0, pier_proud_m = 0.0;
  // the facade section (2026-11-05, reference 3's corner), absent for the usual style
  FacadeSection facade;
  bool usual() const { return id == "usual"; }
};

inline std::map<std::string, Style>& styleCatalogue() { static std::map<std::string, Style> c; return c; }

/** The style with this id, else the usual one (a built-in copy of today's choices, so nothing depends on the file). */
inline const Style& styleOf(const std::string& id) {
  static const Style usual;
  const auto it = styleCatalogue().find(id);
  return it == styleCatalogue().end() ? usual : it->second;
}

/** The style a brief that names none is built in, and why in the catalogue's own words (its "default" entry, 2026-11-08);
 *  "usual" and no words when the file has none or names a style it does not hold. */
inline std::string& defaultStyleId() { static std::string d = "usual"; return d; }
inline std::string& defaultStyleWhy() { static std::string w; return w; }
/** The catalogue's own default, as the file says it; and a look a test of a mechanism written for another look sets, kept
 *  over every later reading of the file (the Studio reads the styles when its composition is first used, which can be after
 *  the test set the look; 2026-11-08). Empty: no test look. */
inline std::string& catalogueDefaultStyle() { static std::string c = "usual"; return c; }
inline std::string& defaultStyleForcedForTests() { static std::string f; return f; }

/** The style a brief word names, else empty: the catalogue's own word lists, so a word reaches a style only through data. */
inline std::string styleOfWord(const std::string& word) {
  for (const auto& [id, s] : styleCatalogue()) for (const auto& w : s.words) if (w == word) return id;
  return std::string();
}

namespace style_detail {
inline double num(const Json& o, const char* k, double d) { return o.is_object() && o.contains(k) && o.at(k).is_number() ? o.at(k).get<double>() : d; }
inline std::string str(const Json& o, const char* k, const std::string& d = {}) { return o.is_object() && o.contains(k) && o.at(k).is_string() ? o.at(k).get<std::string>() : d; }
inline bool flag(const Json& o, const char* k) { return o.is_object() && o.contains(k) && o.at(k).is_boolean() && o.at(k).get<bool>(); }
inline void strings(const Json& o, const char* k, std::vector<std::string>& out) { if (o.is_object() && o.contains(k) && o.at(k).is_array()) for (const auto& x : o.at(k)) if (x.is_string()) out.push_back(x.get<std::string>()); }
inline StyleOpening opening(const Json& o, const StyleOpening& d) {
  StyleOpening x = d;
  if (!o.is_object()) return x;
  x.width_m = num(o, "width_m", d.width_m); x.height_m = num(o, "height_m", d.height_m); x.sill_m = num(o, "sill_m", d.sill_m);
  x.glass = flag(o, "glass"); x.sliding = flag(o, "sliding");
  return x;
}
}  // namespace style_detail

/** Reads the catalogue; returns what went wrong, or empty. Every entry replaces the one of the same id. */
inline std::string loadStyles(const Json& doc) {
  using namespace style_detail;
  if (!doc.is_object() || !doc.contains("styles") || !doc.at("styles").is_array()) return "the styles file has no 'styles' list";
  const Json sources = doc.value("sources", Json::object());
  int loaded = 0;
  for (const auto& e : doc.at("styles")) {
    if (!e.is_object() || str(e, "id").empty()) continue;
    Style s; s.id = str(e, "id"); s.says = str(e, "says"); strings(e, "words", s.words);
    const Json roof = e.value("roof", Json::object()), proj = e.value("projection", Json::object()), bal = e.value("balcony", Json::object());
    const Json op = e.value("openings", Json::object()), sf = e.value("surfaces", Json::object());
    s.roof_kind = str(roof, "kind", s.roof_kind); s.roof_pitch_deg = num(roof, "pitch_deg", s.roof_pitch_deg); s.roof_overhang_m = num(roof, "overhang_m", s.roof_overhang_m);
    s.roof_material = str(roof, "material");
    s.roof_thickness_m = num(roof, "thickness_m", s.roof_thickness_m); s.parapet_m = num(roof, "parapet_m", 0.0); s.parapet_thickness_m = num(roof, "parapet_thickness_m", 0.2); s.fascia_m = num(roof, "fascia_m", 0.0);
    s.projection_depth_m = num(proj, "depth_m", 0.0); s.projection_side = str(proj, "side");
    s.balcony_depth_m = num(bal, "depth_m", 0.0); s.balcony_rail_height_m = num(bal, "rail_height_m", 0.0); s.balcony_rail = str(bal, "rail"); s.balcony_floor_material = str(bal, "floor_material");
    s.door = opening(op.value("door", Json::object()), s.door); s.ground_window = opening(op.value("ground_window", Json::object()), s.ground_window); s.upper_window = opening(op.value("upper_window", Json::object()), s.upper_window);
    const Json fh = op.value("full_height", Json::object());
    s.full_height_m = num(fh, "height_m", 0.0); s.full_height_panel_m = num(fh, "panel_m", 0.0); strings(op, "full_height_sides", s.full_height_sides);
    s.frame_material = str(op, "frame_material"); s.opening_recess_m = num(op, "recess_m", 0.0);
    s.upper_walls = str(sf, "upper_walls"); s.upper_shade = str(sf, "upper_shade"); s.ground_walls = str(sf, "ground_walls"); s.cladding_material = str(sf, "cladding_material");
    strings(sf, "cladding_planes", s.cladding_planes); s.pier_material = str(sf, "pier_material"); s.trim_material = str(sf, "trim_material");
    s.pier_width_m = num(sf, "pier_width_m", 0.0); s.pier_proud_m = num(sf, "pier_proud_m", 0.0);
    const Json fa = e.value("facade", Json::object());
    if (fa.is_object() && !fa.empty()) {
      FacadeSection& f = s.facade; f.present = true;
      f.reference = static_cast<int>(num(fa, "reference", 0.0)); f.wall = str(fa, "wall", f.wall); f.from = str(fa, "from", f.from);
      f.source_id = str(fa, "source"); f.basis = str(fa, "basis");
      const Json st = fa.value("stone", Json::object()), tw = fa.value("tall_window", Json::object()), cl = fa.value("cladding", Json::object());
      const Json bd = fa.value("band", Json::object()), gl = fa.value("glazing", Json::object());
      f.stone_material = str(st, "material", f.stone_material); f.stone_left_m = num(st, "left_m", f.stone_left_m); f.stone_window_m = num(st, "window_m", f.stone_window_m);
      f.stone_pier_m = num(st, "pier_m", f.stone_pier_m); f.stone_proud_m = num(st, "proud_m", f.stone_proud_m); f.stone_above_roof_m = num(st, "above_roof_m", f.stone_above_roof_m);
      f.tall_window_w_m = num(tw, "width_m", f.tall_window_w_m); f.tall_window_h_m = num(tw, "height_m", f.tall_window_h_m); f.tall_window_sill_m = num(tw, "sill_m", f.tall_window_sill_m);
      f.tall_window_transom_m = num(tw, "transom_m", 0.0);
      f.frame_width_m = num(fa, "frame_width_m", f.frame_width_m); f.recess_m = num(fa, "recess_m", 0.0);
      f.band_to_wall_end = flag(bd, "to_wall_end");
      const Json re = fa.value("roof_edge", Json::object());
      f.roof_edge_material = str(re, "material"); f.roof_edge_height_m = num(re, "height_m", 0.0); f.roof_edge_proud_m = num(re, "proud_m", 0.0);
      f.cladding_material = str(cl, "material", f.cladding_material); f.cladding_length_m = num(cl, "length_m", f.cladding_length_m); f.board_m = num(cl, "board_m", f.board_m);
      f.gap_m = num(cl, "gap_m", f.gap_m); f.board_thickness_m = num(cl, "thickness_m", f.board_thickness_m); f.cladding_above_band_m = num(cl, "above_band_m", f.cladding_above_band_m);
      f.band_material = str(bd, "material", f.band_material); f.band_height_m = num(bd, "height_m", f.band_height_m); f.band_below_floor_m = num(bd, "below_floor_m", f.band_below_floor_m); f.band_proud_m = num(bd, "proud_m", f.band_proud_m);
      f.glazing_length_m = num(gl, "length_m", f.glazing_length_m); f.panel_m = num(gl, "panel_m", f.panel_m); f.lower_m = num(gl, "lower_m", f.lower_m); f.rail_m = num(gl, "rail_m", f.rail_m);
      f.upper_m = num(gl, "upper_m", f.upper_m); f.rail_material = str(gl, "rail_material", f.rail_material); f.see_through = !gl.is_object() || !gl.contains("see_through") || flag(gl, "see_through");
      f.frame_material = str(fa, "frame_material", f.frame_material);
    }
    s.source_id = str(roof, "source");
    if (sources.contains(s.source_id) && sources.at(s.source_id).is_object()) { s.source_title = str(sources.at(s.source_id), "title"); s.source_kind = str(sources.at(s.source_id), "kind"); s.by = str(sources.at(s.source_id), "by"); }
    styleCatalogue()[s.id] = s; ++loaded;
  }
  // the default for a brief that names no style (2026-11-08): only a style the catalogue holds
  const Json dflt = doc.value("default", Json::object());
  if (const std::string d = str(dflt, "style"); !d.empty() && styleCatalogue().count(d)) { catalogueDefaultStyle() = d; defaultStyleId() = d; defaultStyleWhy() = str(dflt, "says"); }
  if (!defaultStyleForcedForTests().empty()) defaultStyleId() = defaultStyleForcedForTests();
  return loaded == 0 ? "the styles file names no style" : std::string();
}

}  // namespace nexa::planning
