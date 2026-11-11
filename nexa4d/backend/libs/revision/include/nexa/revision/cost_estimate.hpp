// nexa::revision — what a design costs, from the rates of a named, dated document (2026-10-30, the owner's requirement:
// an ongoing, budget-aware design conversation).
//
// A rough cost estimate by plinth area, as the source itself calls it: each storey's plinth area is measured on the
// design's own pieces - the outside faces of its walls - and multiplied by the source's rate for that storey's place in
// the building (the ground storey by how many storeys the building has, the others by their height in it); the tax the
// source says is extra is added at the rate a named document gives. What the source does not price is said as not
// priced and the estimate is then incomplete: never a number made up to fill it. The rates are data
// (backend/assets/knowledge/vocabulary/plinth-area-rates-v1.json), each with its document, page, date and place;
// nothing in this file is a price.
//
// It reads a plan, never a world: a proposal that is not built is priced exactly as the house that stands.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "nexa/application/place.hpp"
#include "nexa/creation/plan_diff.hpp"
#include "nexa/foundation/math.hpp"
#include "nexa/foundation/serialization.hpp"
#include "nexa/planning/plan.hpp"
#include "nexa/planning/vocabulary.hpp"

namespace nexa::revision {

using nexa::foundation::Json;

/** One kind of building's rates in a document, as printed. */
struct RateTable {
  std::string structure, use;              // the data's ids ("rcc_frame", "residential")
  std::map<int, double> ground;            // the storey people enter, by how many storeys the building has
  std::vector<double> upper;               // the first storey above it, the second, ...
};

/** The rates of one document, with what it says of them. Empty when the file could not be read. */
struct RateBook {
  std::string source_id, publisher, title, dated, place, url, currency, per;
  std::vector<std::pair<int, std::string>> quotes;            // page, the document's own words
  double max_storey_height_m = 0.0;                           // the storey height the rates are for (0: not said)
  std::map<int, std::string> ground_rows;                     // the document's names for its rows
  std::vector<std::string> upper_rows;
  std::map<std::string, std::string> structure_names, use_names;
  std::vector<RateTable> tables;
  std::vector<std::pair<std::string, std::string>> not_priced;   // what the document leaves out, and why
  std::vector<std::string> not_priced_kinds;                     // the category each of those belongs to (checkpoint F)
  double tax_rate = 0.0;
  std::string tax_name, tax_from, tax_says;
  std::string tax_place;                                          // where the tax rate's own source is the rule (checkpoint F)
  std::string tax_category, tax_rates_say;                        // the part of a price the tax is; what the rates themselves say of it
  std::string prices_category;                                    // the part of a price the rates price (checkpoint F, data)
  // the parts a price is made of, as the owner named them (checkpoint F, data): id, name, why it is not priced when no source does
  struct Category { std::string id, name, means, why_not; };
  std::vector<Category> categories;
  std::string categories_source;

  bool loaded() const { return !tables.empty(); }
  const RateTable* table(const std::string& structure, const std::string& use) const {
    for (const auto& t : tables) if (t.structure == structure && t.use == use) return &t;
    return nullptr;
  }
  /** The document's words for one kind of building ("Building with RCC frame structure, Residential"). */
  std::string kindWords(const std::string& structure, const std::string& use) const {
    const auto s = structure_names.find(structure), u = use_names.find(use);
    return (s == structure_names.end() ? structure : s->second) + ", " + (u == use_names.end() ? use : u->second);
  }

  static RateBook load(const std::filesystem::path& file) {
    RateBook b;
    std::ifstream in(file, std::ios::binary);
    if (!in) return b;
    std::stringstream ss; ss << in.rdbuf();
    try {
      const Json j = Json::parse(ss.str());
      if (!j.contains("rate_tables") || !j.at("rate_tables").is_array() || j.at("rate_tables").empty()) return b;
      const Json& t = j.at("rate_tables").at(0);
      b.source_id = t.value("source", std::string());
      std::map<std::string, Json> sources;
      if (j.contains("sources") && j.at("sources").is_array()) for (const auto& s : j.at("sources")) sources[s.value("id", std::string())] = s;
      if (const auto it = sources.find(b.source_id); it != sources.end()) {
        const Json& s = it->second;
        b.publisher = s.value("publisher", std::string()); b.title = s.value("title", std::string());
        b.dated = s.value("dated", std::string()); b.place = s.value("place", std::string()); b.url = s.value("url", std::string());
        if (s.contains("quotes") && s.at("quotes").is_array())
          for (const auto& q : s.at("quotes")) b.quotes.push_back({q.value("page", 0), q.value("text", std::string())});
      }
      b.currency = t.value("currency", std::string()); b.per = t.value("per", std::string()); b.prices_category = t.value("prices", std::string());
      b.max_storey_height_m = t.value("max_storey_height_m", 0.0);
      if (t.contains("ground_row_names") && t.at("ground_row_names").is_object())
        for (auto it = t.at("ground_row_names").begin(); it != t.at("ground_row_names").end(); ++it) b.ground_rows[std::stoi(it.key())] = it.value().get<std::string>();
      if (t.contains("upper_row_names") && t.at("upper_row_names").is_array()) for (const auto& n : t.at("upper_row_names")) b.upper_rows.push_back(n.get<std::string>());
      for (const char* key : {"structure_names", "use_names"})
        if (t.contains(key) && t.at(key).is_object())
          for (auto it = t.at(key).begin(); it != t.at(key).end(); ++it) (std::string(key) == "structure_names" ? b.structure_names : b.use_names)[it.key()] = it.value().get<std::string>();
      if (t.contains("not_priced") && t.at("not_priced").is_array())
        for (const auto& n : t.at("not_priced")) { b.not_priced.push_back({n.value("what", std::string()), n.value("why", std::string())}); b.not_priced_kinds.push_back(n.value("kind", std::string())); }
      if (j.contains("categories") && j.at("categories").is_object()) {
        b.categories_source = j.at("categories").value("source", std::string());
        if (j.at("categories").contains("list") && j.at("categories").at("list").is_array())
          for (const auto& c : j.at("categories").at("list"))
            b.categories.push_back({c.value("id", std::string()), c.value("name", std::string()), c.value("means", std::string()), c.value("why_not", std::string())});
      }
      if (t.contains("structures") && t.at("structures").is_array())
        for (const auto& s : t.at("structures")) {
          RateTable r; r.structure = s.value("structure", std::string()); r.use = s.value("use", std::string());
          if (s.contains("ground_by_storeys_carried") && s.at("ground_by_storeys_carried").is_object())
            for (auto it = s.at("ground_by_storeys_carried").begin(); it != s.at("ground_by_storeys_carried").end(); ++it) r.ground[std::stoi(it.key())] = it.value().get<double>();
          if (s.contains("upper_from_first_floor") && s.at("upper_from_first_floor").is_array())
            for (const auto& v : s.at("upper_from_first_floor")) r.upper.push_back(v.get<double>());
          b.tables.push_back(std::move(r));
        }
      if (j.contains("tax") && j.at("tax").is_object()) {
        const Json& x = j.at("tax");
        b.tax_rate = x.value("rate", 0.0); b.tax_name = x.value("name", std::string()); b.tax_says = x.value("says", std::string());
        b.tax_category = x.value("category", std::string()); b.tax_rates_say = x.value("rates_say", std::string());
        if (const auto it = sources.find(x.value("source", std::string())); it != sources.end()) {
          b.tax_from = it->second.value("publisher", std::string()) + ", " + it->second.value("title", std::string()) + ", " + it->second.value("dated", std::string());
          const std::string where = it->second.value("place", std::string());
          b.tax_place = where.substr(0, where.find(", "));
        }
      }
    } catch (...) { return RateBook{}; }
    return b;
  }
};

/** One storey's plinth area, measured on a plan. */
struct StoreyArea {
  std::string key, name;      // the storey's plan key and name
  double elevation_m = 0.0, height_m = 0.0;
  double plinth_m2 = 0.0;     // the outside of its walls, measured on the plan's own pieces
  bool on_walls = false;      // false: no wall stands on it, so its plan as built
};

namespace cost_detail {
inline double field(const Json& o, const char* k) { return o.is_object() && o.contains(k) && o.at(k).is_number() ? o.at(k).get<double>() : 0.0; }
/** At most two decimals, trailing zeros dropped: 3.6, 2.75, 115.03. */
inline std::string num(double v) {
  char b[48]; std::snprintf(b, sizeof b, "%.2f", v);
  std::string s = b;
  while (s.find('.') != std::string::npos && (s.back() == '0' || s.back() == '.')) { const bool dot = s.back() == '.'; s.pop_back(); if (dot) break; }
  return s;
}
}  // namespace cost_detail

/** Each storey of a plan, lowest first, with its plinth area measured on the outside faces of the walls standing on it. */
inline std::vector<StoreyArea> storeyAreas(const nexa::planning::CreationPlan& plan) {
  using nexa::foundation::Vec3;
  std::vector<StoreyArea> out;
  std::map<std::string, const nexa::planning::PlannedEntity*> byKey;
  for (const auto& e : plan.entities) byKey[e.key] = &e;
  for (const auto& e : plan.entities) {
    if (!e.components.is_object() || !e.components.contains("state") || !e.components.at("state").is_object()) continue;
    const Json& st = e.components.at("state");
    if (!st.contains("storey_height_m")) continue;
    StoreyArea s; s.key = e.key; s.name = e.name; s.elevation_m = cost_detail::field(st, "elevation_m"); s.height_m = cost_detail::field(st, "storey_height_m");
    out.push_back(s);
  }
  std::sort(out.begin(), out.end(), [](const StoreyArea& a, const StoreyArea& b) { return a.elevation_m < b.elevation_m; });
  for (auto& s : out) {
    double x0 = std::numeric_limits<double>::max(), y0 = x0, x1 = -x0, y1 = -x0;
    for (const auto& e : plan.entities) {
      if (!e.components.is_object() || e.components.value("on_storey", std::string()) != s.key) continue;
      if (!e.components.contains("detail") || !e.components.at("detail").is_object() || e.components.at("detail").value("layer", std::string()) != "wall") continue;
      if (!e.components.contains("geometry") || !e.components.at("geometry").is_object()) continue;
      const Json& gm = e.components.at("geometry");
      if (gm.value("primitive", std::string()) != "box") continue;
      const nexa::foundation::Transform w = nexa::creation::plan_diff_detail::worldOf(byKey, e.key);
      const double hx = cost_detail::field(gm, "x") / 2.0, hy = cost_detail::field(gm, "y") / 2.0, hz = cost_detail::field(gm, "z") / 2.0;
      for (int k = 0; k < 8; ++k) {
        const Vec3 p = w.apply(Vec3{(k & 1) ? hx : -hx, (k & 2) ? hy : -hy, (k & 4) ? hz : -hz});
        x0 = std::min(x0, p.x); x1 = std::max(x1, p.x); y0 = std::min(y0, p.y); y1 = std::max(y1, p.y);
      }
    }
    if (x1 > x0 && y1 > y0) { s.plinth_m2 = (x1 - x0) * (y1 - y0); s.on_walls = true; continue; }
    // no wall stands on this storey: its plan as built (the storey's own size)
    if (const auto it = byKey.find(s.key); it != byKey.end() && it->second->components.contains("built_size")) {
      const Json& b = it->second->components.at("built_size");
      s.plinth_m2 = cost_detail::field(b, "length") * cost_detail::field(b, "width");
    }
  }
  return out;
}

/** What the estimate is for: read by the caller from the request and the brief. */
struct EstimateContext {
  bool residential = true;                 // people live in it, by the person's words
  std::string structure = "rcc_frame";     // the structure it is priced as
  std::string structure_why;               // why that one, said with the estimate
  std::optional<double> budget;            // the person's money, in the book's currency
  std::string budget_currency;             // the currency it was read in
  std::string place_said;                  // the place the person named, when they named one
  // where it is built, as a listed place and the country it is in (checkpoint E): the rates apply only there
  std::string place_name, place_in;
};

/** One storey priced (or not). */
struct CostLine {
  std::string storey;
  double area_m2 = 0.0, rate = 0.0, amount = 0.0;
  std::string row;            // the document's own row the rate comes from
  bool priced = false;
  std::string why_not;        // when not priced
};

/** One part of a price as the owner named them (checkpoint F): priced from a named source, or not priced and why. */
struct CostPart {
  std::string id, name;
  double amount = 0.0;
  bool priced = false;
  std::string what;           // what was priced in it, or what is left out of it
  std::string why;            // why it is not priced
};

struct CostEstimate {
  bool available = false;     // there were rates, and something was priced
  bool complete = false;      // every storey priced, nothing the document leaves out, every storey within its rates
  double area_m2 = 0.0, civil = 0.0, tax = 0.0, total = 0.0;
  std::string currency;
  std::vector<CostLine> lines;
  std::vector<std::string> not_priced;   // "what: why"
  std::vector<std::string> basis;        // the document, its date and place, the kind of building, the tax
  std::string source_short;              // "Government of Odisha, Works Department, 2024-01-30 (Odisha, India)"
  std::string tax_words;                 // "GST at 18%"
  bool place_said = false;               // the person named where it is built
  // the rates are the official rates of where it is built (checkpoint E); when not, the estimate is a draft, never complete
  bool local = false;
  std::string local_words;               // why they are not, in plain words
  // checkpoint F: the parts of the price, each priced or not; and the quantities taken off the plan for a bill of quantities
  std::vector<CostPart> parts;
  std::vector<std::string> quantities;
  Json toJson() const {
    Json l = Json::array();
    for (const auto& c : lines) l.push_back(Json{{"storey", c.storey}, {"area_m2", c.area_m2}, {"rate", c.rate}, {"amount", c.amount}, {"row", c.row}, {"priced", c.priced}, {"why_not", c.why_not}});
    return Json{{"available", available}, {"complete", complete}, {"area_m2", area_m2}, {"civil", civil}, {"tax", tax}, {"total", total},
                {"currency", currency}, {"lines", l}, {"not_priced", not_priced}, {"basis", basis}};
  }
};

/** A sum as a person in India reads it: "INR 3,125,000 (31.25 lakh)"; whole rupees, at most two decimals in the words. */
inline std::string moneyWords(double v, const std::string& currency = "INR") {
  const double r = std::round(std::fabs(v));
  char digits[48]; std::snprintf(digits, sizeof digits, "%.0f", r);
  std::string s = digits, grouped;
  for (std::size_t i = 0; i < s.size(); ++i) { if (i > 0 && (s.size() - i) % 3 == 0) grouped += ','; grouped += s[i]; }
  std::string words = (v < 0 ? "-" : "") + currency + " " + grouped;
  char scale[48];
  if (r >= 1e7) { std::snprintf(scale, sizeof scale, "%.2f", r / 1e7); words += std::string(" (") + scale + " crore)"; }
  else if (r >= 1e5) { std::snprintf(scale, sizeof scale, "%.2f", r / 1e5); words += std::string(" (") + scale + " lakh)"; }
  return words;
}

/** The quantities a bill of quantities is made from, taken off the plan's own pieces (checkpoint F): for each layer the plan
 *  names its pieces with, how many pieces and their volume as drawn (boxes, in cubic metres). Generic: the layers are the
 *  plan's own names. */
inline std::vector<std::string> quantityTakeoff(const nexa::planning::CreationPlan& plan) {
  std::map<std::string, std::pair<int, double>> byLayer;
  for (const auto& e : plan.entities) {
    if (!e.components.is_object() || !e.components.contains("detail") || !e.components.at("detail").is_object()) continue;
    const std::string layer = e.components.at("detail").value("layer", std::string());
    if (layer.empty()) continue;
    double volume = 0.0;
    if (e.components.contains("geometry") && e.components.at("geometry").is_object() && e.components.at("geometry").value("primitive", std::string()) == "box") {
      const Json& gm = e.components.at("geometry");
      volume = cost_detail::field(gm, "x") * cost_detail::field(gm, "y") * cost_detail::field(gm, "z");
    }
    auto& [pieces, cubic] = byLayer[layer];
    ++pieces; cubic += volume;
  }
  std::vector<std::string> out;
  for (const auto& [layer, total] : byLayer)
    out.push_back(layer + ": " + std::to_string(total.first) + (total.first == 1 ? " piece" : " pieces") + (total.second > 0.0 ? ", " + cost_detail::num(total.second) + " m3 as drawn" : std::string()));
  return out;
}

/** The plan priced by the book: every storey by its place in the building, the tax added, what is left out said. */
inline CostEstimate estimateCost(const nexa::planning::CreationPlan& plan, const RateBook& book, const EstimateContext& ctx) {
  CostEstimate e; e.currency = book.currency;
  if (!book.loaded()) { e.not_priced.push_back("everything: no rates are on this machine"); return e; }
  const std::string use = ctx.residential ? "residential" : "non_residential";
  const RateTable* t = book.table(ctx.structure, use);
  if (!t) { e.not_priced.push_back("everything: the rates on this machine have none for a " + book.kindWords(ctx.structure, use)); return e; }
  const std::vector<StoreyArea> storeys = storeyAreas(plan);
  const int n = static_cast<int>(storeys.size());
  bool allPriced = n > 0, withinHeight = true;
  for (int k = 0; k < n; ++k) {
    const StoreyArea& s = storeys[static_cast<std::size_t>(k)];
    CostLine c; c.storey = s.name; c.area_m2 = std::round(s.plinth_m2 * 100.0) / 100.0;
    if (k == 0) {
      const auto it = t->ground.find(n);
      if (it != t->ground.end()) { c.rate = it->second; c.priced = true; const auto rn = book.ground_rows.find(n); c.row = rn == book.ground_rows.end() ? std::string() : rn->second; }
      else c.why_not = "the document gives this one's rate for a building of at most " + std::to_string(t->ground.empty() ? 0 : t->ground.rbegin()->first) + " "
                     + nexa::planning::vocabulary::plainRoleNoun("level", true) + ", and this one has " + std::to_string(n);
    } else if (static_cast<std::size_t>(k - 1) < t->upper.size()) {
      c.rate = t->upper[static_cast<std::size_t>(k - 1)]; c.priced = true;
      c.row = static_cast<std::size_t>(k - 1) < book.upper_rows.size() ? book.upper_rows[static_cast<std::size_t>(k - 1)] : std::string();
    } else c.why_not = "the document's rates stop " + std::to_string(t->upper.size()) + " " + nexa::planning::vocabulary::plainRoleNoun("level", true) + " above the ground";
    if (c.priced) {
      c.amount = std::round(c.area_m2 * c.rate);
      e.civil += c.amount; e.area_m2 += c.area_m2;
      if (book.max_storey_height_m > 0.0 && s.height_m > book.max_storey_height_m + 1e-9) {
        withinHeight = false;
        c.why_not = "it is " + cost_detail::num(s.height_m) + " m tall, more than the " + cost_detail::num(book.max_storey_height_m) + " m the rates are for; priced at the printed rate, which the document says may be raised";
      }
    } else allPriced = false;
    e.lines.push_back(c);
  }
  e.available = e.civil > 0.0;
  // the tax only where its own source is the rule (checkpoint F, the owner's ruling: "Do not apply a tax rate from another
  // jurisdiction as universal"); elsewhere not priced, with what the rates themselves say of it
  const nexa::application::place::Applicability taxHere = nexa::application::place::applies(book.tax_place, ctx.place_name, ctx.place_in);
  const bool taxApplies = book.tax_rate > 0.0 && taxHere.fit == nexa::application::place::Fit::Applies;
  const std::string percent = std::to_string(static_cast<int>(std::round(book.tax_rate * 100.0))) + "%";
  const std::string taxWhy = book.tax_rate <= 0.0 ? std::string()
      : (book.tax_rates_say.empty() ? std::string() : "the rates say \"" + book.tax_rates_say + "\"; ") + "the only " + book.tax_name + " rate NEXA has, " + percent + ", is from "
        + book.tax_from + " - " + taxHere.why + "; the tax on your own contract depends on it";
  e.tax = taxApplies ? std::round(e.civil * book.tax_rate) : 0.0;
  e.total = e.civil + e.tax;
  e.quantities = quantityTakeoff(plan);
  if (book.categories.empty()) {
    for (const auto& [what, why] : book.not_priced) e.not_priced.push_back(what + ": " + why);
    if (book.tax_rate > 0.0 && !taxApplies) e.not_priced.push_back(book.tax_name + ": " + taxWhy);
  } else
    // the parts of the price as the owner named them, each priced from a named source or said as not priced, and why
    for (const auto& cat : book.categories) {
      CostPart part; part.id = cat.id; part.name = cat.name;
      std::vector<std::string> left, why;
      for (std::size_t k = 0; k < book.not_priced.size(); ++k)
        if (k < book.not_priced_kinds.size() && book.not_priced_kinds[k] == cat.id) { left.push_back(book.not_priced[k].first); why.push_back(book.not_priced[k].second); }
      if (cat.id == book.prices_category && e.available) { part.priced = true; part.amount = e.civil; part.what = "by the plinth area"; }
      else if (cat.id == book.tax_category && taxApplies) { part.priced = true; part.amount = e.tax; part.what = book.tax_name + " at " + percent; }
      if (!part.priced) {
        for (const auto& l : left) part.what += (part.what.empty() ? "" : ", ") + l;
        if (cat.id == book.tax_category && !book.tax_name.empty()) part.what = book.tax_name;
        std::string because;
        for (const auto& w : why) if (because.find(w) == std::string::npos) because += (because.empty() ? "" : "; ") + w;
        if (cat.id == book.tax_category && book.tax_rate > 0.0) because = taxWhy;
        if (!cat.why_not.empty()) because += (because.empty() ? "" : "; ") + cat.why_not;
        part.why = because;
        e.not_priced.push_back(part.name + (part.what.empty() ? std::string() : " (" + part.what + ")") + ": " + part.why);
      }
      e.parts.push_back(part);
    }
  // whose rates these are, against where it is built (checkpoint E, the owner's answer 2: "Do not assume Odisha, Delhi or
  // another city for my house ... mark local price ... unresolved"): the book's place is its first part ("Odisha, India")
  const std::string bookPlace = book.place.substr(0, book.place.find(", "));
  const nexa::application::place::Applicability rates = nexa::application::place::applies(bookPlace, ctx.place_name, ctx.place_in);
  e.local = rates.fit == nexa::application::place::Fit::Applies;
  if (!e.local)
    e.local_words = ctx.place_name.empty()
        ? "local price unresolved: you did not say where it is built, and these are the only official rates NEXA has - " + bookPlace + "'s - used as a draft"
        : "local price unresolved: these are " + bookPlace + "'s rates, not " + ctx.place_name + "'s, and NEXA has no official rates of " + ctx.place_name + "; a draft";
  e.complete = e.available && allPriced && withinHeight && book.not_priced.empty() && e.local;
  e.source_short = book.publisher + ", " + book.dated + " (" + book.place + ")";
  if (taxApplies) e.tax_words = book.tax_name + " at " + percent;
  e.place_said = !ctx.place_said.empty();
  e.basis.push_back(book.publisher + ", " + book.title + ", " + book.dated + ": rates of " + book.place + ", per " + book.per + ", for rough cost estimates; not brought to today's prices");
  e.basis.push_back("priced as \"" + book.kindWords(ctx.structure, use) + "\"" + (ctx.structure_why.empty() ? std::string() : " (" + ctx.structure_why + ")"));
  if (taxApplies) e.basis.push_back(book.tax_name + " added at " + percent + ": " + book.tax_says + " (" + book.tax_from + ")");
  if (!book.categories_source.empty()) e.basis.push_back("the parts of the price: " + book.categories_source);
  e.basis.push_back(e.local ? "the rates of " + bookPlace + ", where it is built (\"" + ctx.place_said + "\")" : e.local_words);
  return e;
}

/** What is left out, by name only ("electrical installation (E.I.), ..."): the short form of `not_priced`. */
inline std::string notPricedNames(const CostEstimate& e) {
  std::string s;
  for (const auto& n : e.not_priced) s += (s.empty() ? "" : ", ") + n.substr(0, n.find(": "));
  return s;
}

/** The kinds of work not priced, by their short names only ("services, equipment, tax, fees and contingency"): the parts of
 *  the price that are not priced, or, with no parts, the head of each line left out. */
inline std::string notPricedShort(const CostEstimate& e, std::size_t* count = nullptr) {
  std::vector<std::string> names;
  for (const auto& p : e.parts) if (!p.priced) names.push_back(p.name);
  if (e.parts.empty())
    for (const auto& n : e.not_priced) names.push_back(n.substr(0, std::min(n.find(": "), n.find(" ("))));
  if (count) *count = names.size();
  std::string s;
  for (std::size_t k = 0; k < names.size(); ++k) s += (k == 0 ? "" : k + 1 == names.size() ? " and " : ", ") + names[k];
  return s;
}

/** Where the rates come from, in one line: the document, its date and place, and what that means for this estimate. */
inline std::string ratesLine(const CostEstimate& e) {
  return "rates: " + e.source_short + "; rates of that date, not brought to today's prices";
}

/** One storey's row of the estimate (the owner's review of 2026-11-07, checkpoint 3: "measured quantity, rate and source,
 *  subtotal"): its plinth area measured on the plan, the rate and the document's row it comes from, what it comes to. */
inline std::string storeyLine(const CostLine& c, const std::string& currency) {
  return c.storey + ": " + cost_detail::num(c.area_m2) + " m2 of plinth area"
       + (c.priced ? " x " + moneyWords(c.rate, currency) + " a m2 (row \"" + c.row + "\") = " + moneyWords(c.amount, currency) : " - not priced")
       + (c.why_not.empty() ? std::string() : " (" + c.why_not + ")");
}

/** The estimate in the few lines a person reads first: the total and what it is made of, what is left out, the rates. */
inline std::vector<std::string> estimateLines(const CostEstimate& e) {
  std::vector<std::string> out;
  if (!e.available) { out.push_back("not priced: " + (e.not_priced.empty() ? std::string("no rates") : e.not_priced.front())); return out; }
  // a complete total and a partial estimate are told apart in the line itself (2026-11-07, checkpoint 3)
  const std::string whole = e.complete ? " - the whole price by these rates" : " - a partial estimate, not the whole price";
  out.push_back(e.tax_words.empty()
      ? "estimated " + moneyWords(e.total, e.currency) + ", the base work alone, by the plinth area of " + cost_detail::num(e.area_m2) + " m2" + whole
      : "estimated " + moneyWords(e.total, e.currency) + ": " + moneyWords(e.civil, e.currency) + " by the plinth area of " + cost_detail::num(e.area_m2)
            + " m2, and " + e.tax_words + " " + moneyWords(e.tax, e.currency) + whole);
  if (!e.not_priced.empty()) out.push_back("incomplete: not priced - " + notPricedNames(e));
  if (!e.local) out.push_back(e.local_words);   // checkpoint E: whose rates these are, when not the place's own
  out.push_back(ratesLine(e));
  return out;
}

/** The whole estimate, for "explain": every line priced or not, what is left out and why, every basis. */
inline std::vector<std::string> estimateDetail(const CostEstimate& e) {
  std::vector<std::string> out;
  for (const auto& c : e.lines) out.push_back(storeyLine(c, e.currency));
  for (const auto& n : e.not_priced) out.push_back("not priced: " + n);
  // checkpoint F: each part of the price, and the quantities a bill of quantities would price
  for (const auto& p : e.parts) if (p.priced) out.push_back(p.name + ": " + moneyWords(p.amount, e.currency) + " (" + p.what + ")");
  if (!e.quantities.empty()) {
    std::string q; for (const auto& x : e.quantities) q += (q.empty() ? "" : "; ") + x;
    out.push_back("quantities taken off the plan, for a bill of quantities: " + q
                  + " - a bill of quantities is priced with the place's own schedule of rates, item by item, and NEXA has none on this machine, so the price above is a rough estimate by plinth area");
  }
  for (const auto& b : e.basis) out.push_back(b);
  return out;
}

/** The estimate against the person's money: within it and by how much, or over it and by how much; and the plinth area the
 *  money would cover at the estimate's own average rate, so the budget bounds what can still be added. Empty when no
 *  budget was given or it cannot be compared. */
inline std::string budgetWords(const CostEstimate& e, const EstimateContext& ctx) {
  if (!ctx.budget || !e.available) return {};
  if (!ctx.budget_currency.empty() && ctx.budget_currency != e.currency)
    return "your budget is in " + ctx.budget_currency + " and the rates are in " + e.currency + ", so they are not compared";
  const double b = *ctx.budget;
  std::string w = "your budget " + moneyWords(b, e.currency) + ": ";
  // a price that leaves kinds of work out is never "within" the budget (the owner's ruling of 2026-10-30, answer 2: "Never
  // call a partial estimate 'within budget'"), and what is left of it is unknown until everything is priced (the owner's
  // review of 2026-11-07, checkpoint 3: "show the remaining budget as unknown, not as money available to spend" - the
  // line said "INR 14.62 lakh under it")
  if (!e.complete) {
    if (e.total <= b) {
      std::size_t n = 0;
      const std::string unpriced = notPricedShort(e, &n);
      std::string why = unpriced.empty() ? std::string() : unpriced + (n == 1 ? " is" : " are") + " not priced yet";
      if (!e.local) why += (why.empty() ? "" : ", and ") + std::string("the rates are not the place's own");
      if (why.empty()) why = "not every part is within the rates";
      w += "remaining unknown - the parts priced come to " + moneyWords(e.total, e.currency) + ", a preliminary estimate; " + why
         + ", so what is left to spend is not known";
    }
    else w += "the parts priced alone come to " + moneyWords(e.total, e.currency) + ", over it by " + moneyWords(e.total - b, e.currency) + ", and more is not priced yet";
  }
  else if (e.total <= b) w += "within it, " + moneyWords(b - e.total, e.currency) + " left";
  else w += "over it by " + moneyWords(e.total - b, e.currency);
  // the area the money would cover, at the price's own average rate: said of a whole price, or of one already over the money
  // (a partial price under it would present the unpriced work as room to grow)
  if (e.area_m2 > 0.0 && e.total > 0.0 && (e.complete || e.total > b)) {
    char area[48]; std::snprintf(area, sizeof area, "%.0f", b / (e.total / e.area_m2));
    w += std::string("; at this design's average rate it covers about ") + area + " m2 of plinth area";
  }
  return w;
}

/** The estimate as the short table a person reads (the owner's review of 2026-11-07, checkpoint 3: "a concise table with
 *  item/category, measured quantity, rate and source, subtotal, priced total, unpriced items, and budget. Distinguish a
 *  complete total from a partial estimate"): the priced total, whole or partial; each storey's measured plinth area x its
 *  rate (the document's row) = its subtotal; what is not priced; whose rates when not the place's; the budget against it;
 *  the document. Every row is the estimate's own data. */
inline std::vector<std::string> costTable(const CostEstimate& e, const EstimateContext& ctx) {
  std::vector<std::string> out = estimateLines(e);
  if (!e.available) return out;
  std::vector<std::string> rows;
  for (const auto& c : e.lines) rows.push_back(storeyLine(c, e.currency));
  out.insert(out.begin() + 1, rows.begin(), rows.end());
  if (const std::string b = budgetWords(e, ctx); !b.empty()) out.insert(out.end() - 1, b);
  return out;
}

}  // namespace nexa::revision
