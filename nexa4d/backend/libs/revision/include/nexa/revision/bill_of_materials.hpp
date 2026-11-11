// nexa::revision — the price list of everything a house is built from, each item bought where the deal is best (2026-11-08,
// the owner: "which ever store give better deal buy stuff product from that store for our house making. thinking like
// human being"; the owner's choice "Everything from stores": materials, fittings and furniture, plus labour;
// docs/roadmap/NEXA-STORE-PRICE-LIST-AND-REFERENCE-LOOK-2026-11-08.md).
//
// Three things, all data (backend/assets/knowledge/vocabulary/price-book-v1.json), nothing in this file is a price or a norm:
//   - works: how a quantity the plan measured (nexa/creation/procedural/quantities.hpp) becomes items and labour - the
//     official norms of materials and labour days per unit of work, each with its document;
//   - items: what is bought, each with the offers of Indian stores (store, product, price per unit, rating, link, date);
//   - wages: a day of each trade, from an official notification.
// For each item the best deal is the cheapest offer that shows decent quality (the book's own rule: a rating over its
// floor with enough ratings, or a certification mark the book names); an item no store offer prices is "not priced", never zero (mistakes
// 101, 102), and then what is left of the budget is not known.
//
// The reply when a house is done is these lines only, "item - Rs amount" (the owner, 2026-11-07: "key value pair only ...
// sofa - Rs5000 / 4window - Rs10k").
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "nexa/foundation/serialization.hpp"

namespace nexa::revision {

using nexa::foundation::Json;

struct StoreOffer {
  std::string store, product, brand, url, how_read, quality;
  double price = 0.0;              // for one unit of the item, in the book's currency
  double rating = -1.0;            // -1: none shown
  int ratings = 0;
};
struct ShopItem {
  std::string id, one, many, unit; // "bag of cement", "bags of cement", "bag of 50 kg"
  bool whole = true;               // bought in whole units (bags, pieces, coils); false: by measure (m3 of sand)
  std::vector<StoreOffer> offers;
};
/** A material a work needs: `per_unit` of the item for each unit of the work; or, when no document gives how much
 *  (steel in concrete depends on a structural design), `unknown_why` and no amount - listed as not priced, never guessed. */
struct WorkMaterial { std::string item; double per_unit = 0.0; std::string unknown_why; };
struct WorkLabour { std::string trade; double days_per_unit = 0.0; };
struct Work {
  std::string id, name, unit, source;
  std::vector<std::string> from;   // quantity paths, summed (see quantityAt)
  double factor = 1.0;             // a conversion the data states (e.g. both faces of a wall: 2)
  std::vector<WorkMaterial> materials;
  std::vector<WorkLabour> labour;
};
struct Wage { std::string trade, name, source; double per_day = 0.0; };

struct PriceBook {
  std::string currency = "INR", collected_on, place, choose_says;
  double min_rating = 4.0; int min_ratings = 20;
  // the certification marks that count as decent quality where no rating does ("ISI", "BIS", "IS ", "ISO"): a mark the
  // offer's quality words carry, case as written; a description ("sal wood", "washed") is not a mark (2026-11-08)
  std::vector<std::string> marks;
  std::vector<Work> works;
  std::map<std::string, ShopItem> items;
  std::map<std::string, Wage> wages;
  bool loaded() const { return !works.empty() && !items.empty(); }

  static PriceBook load(const std::filesystem::path& file) {
    PriceBook b;
    std::ifstream in(file, std::ios::binary);
    if (!in) return b;
    std::stringstream ss; ss << in.rdbuf();
    try {
      const Json j = Json::parse(ss.str());
      b.currency = j.value("currency", b.currency); b.collected_on = j.value("collected_on", std::string()); b.place = j.value("place", std::string());
      const Json ch = j.value("choose", Json::object());
      b.min_rating = ch.value("min_rating", b.min_rating); b.min_ratings = ch.value("min_ratings", b.min_ratings); b.choose_says = ch.value("says", std::string());
      for (const auto& m : ch.value("marks", Json::array())) if (m.is_string() && !m.get<std::string>().empty()) b.marks.push_back(m.get<std::string>());
      for (const auto& w : j.value("works", Json::array())) {
        Work x; x.id = w.value("id", std::string()); x.name = w.value("name", std::string()); x.unit = w.value("unit", std::string());
        x.source = w.value("source", std::string()); x.factor = w.value("factor", 1.0);
        for (const auto& p : w.value("from", Json::array())) if (p.is_string()) x.from.push_back(p.get<std::string>());
        for (const auto& m : w.value("materials", Json::array()))
          x.materials.push_back({m.value("item", std::string()), m.contains("per_unit") && m.at("per_unit").is_number() ? m.at("per_unit").get<double>() : 0.0, m.value("unknown_why", std::string())});
        for (const auto& l : w.value("labour", Json::array())) x.labour.push_back({l.value("trade", std::string()), l.value("days_per_unit", 0.0)});
        if (!x.id.empty()) b.works.push_back(x);
      }
      for (const auto& i : j.value("items", Json::array())) {
        ShopItem x; x.id = i.value("id", std::string()); x.one = i.value("one", x.id); x.many = i.value("many", x.one);
        x.unit = i.value("unit", std::string()); x.whole = i.value("whole", true);
        for (const auto& o : i.value("offers", Json::array())) {
          StoreOffer s; s.store = o.value("store", std::string()); s.product = o.value("product", std::string()); s.brand = o.value("brand", std::string());
          s.url = o.value("url", std::string()); s.how_read = o.value("how_read", std::string()); s.quality = o.value("quality_marks", std::string());
          s.price = o.value("price_inr", 0.0);
          s.rating = o.contains("rating") && o.at("rating").is_number() ? o.at("rating").get<double>() : -1.0;
          s.ratings = o.contains("ratings_count") && o.at("ratings_count").is_number() ? o.at("ratings_count").get<int>() : 0;
          if (s.price > 0.0) x.offers.push_back(s);
        }
        if (!x.id.empty()) b.items[x.id] = x;
      }
      for (const auto& w : j.value("wages", Json::array())) {
        Wage x; x.trade = w.value("trade", std::string()); x.name = w.value("name", x.trade); x.source = w.value("source", std::string()); x.per_day = w.value("inr_per_day", 0.0);
        if (!x.trade.empty() && x.per_day > 0.0) b.wages[x.trade] = x;
      }
    } catch (...) { return PriceBook{}; }
    return b;
  }
};

/** The best deal for an item: the cheapest offer showing decent quality by the book's rule; else the cheapest at all, said
 *  so by `quality_shown`; null when no store offers it. */
inline const StoreOffer* bestOffer(const ShopItem& it, const PriceBook& book, bool* quality_shown = nullptr) {
  const StoreOffer* best = nullptr; const StoreOffer* any = nullptr;
  for (const auto& o : it.offers) {
    if (!any || o.price < any->price) any = &o;
    const bool marked = std::any_of(book.marks.begin(), book.marks.end(), [&o](const std::string& m) { return o.quality.find(m) != std::string::npos; });
    const bool decent = (o.rating >= book.min_rating && o.ratings >= book.min_ratings) || marked;
    if (decent && (!best || o.price < best->price)) best = &o;
  }
  if (quality_shown) *quality_shown = best != nullptr;
  return best ? best : any;
}

/**
 * One quantity the plan measured, by path: "drawn.<layer>|<material>.<volume_m3|face_m2|pieces>", "fittings.<kind>",
 * "openings.<kind>.<count|area_m2>", "runs.<system>.length_m" (every bore) or "runs.<system>|<bore>.length_m",
 * "flights.count", "levels". Zero when the plan has none.
 */
inline double quantityAt(const Json& q, const std::string& path) {
  if (!q.is_object()) return 0.0;
  const auto dot = path.find('.');
  const std::string head = path.substr(0, dot), rest = dot == std::string::npos ? std::string() : path.substr(dot + 1);
  auto number = [](const Json& o, const std::string& k) { return o.is_object() && o.contains(k) && o.at(k).is_number() ? o.at(k).get<double>() : 0.0; };
  if (head == "levels") return number(q, "levels");
  if (head == "drawn") {
    const auto last = rest.rfind('.');
    if (last == std::string::npos || !q.contains("drawn")) return 0.0;
    const Json& d = q.at("drawn"); const std::string key = rest.substr(0, last);
    return d.contains(key) ? number(d.at(key), rest.substr(last + 1)) : 0.0;
  }
  if (head == "fittings") return q.contains("fittings") ? number(q.at("fittings"), rest) : 0.0;
  if (head == "flights") return q.contains("flights") && q.at("flights").is_array() ? static_cast<double>(q.at("flights").size()) : 0.0;
  if (head == "openings" || head == "runs") {
    const auto last = rest.rfind('.');
    if (last == std::string::npos || !q.contains(head) || !q.at(head).is_array()) return 0.0;
    const std::string which = rest.substr(0, last), field = rest.substr(last + 1);
    const std::string kind = which.substr(0, which.find('|')), bore = which.find('|') == std::string::npos ? std::string() : which.substr(which.find('|') + 1);
    double sum = 0.0;
    for (const auto& x : q.at(head)) {
      if (head == "openings" && x.value("kind", std::string()) != kind) continue;
      if (head == "runs" && (x.value("system", std::string()) != kind || (!bore.empty() && x.value("bore", std::string()) != bore))) continue;
      sum += number(x, field);
    }
    return sum;
  }
  return 0.0;
}

struct BillLine {
  std::string item, words, store, product, url;
  double quantity = 0.0, amount = 0.0;
  bool priced = false, quality_shown = false;
  std::string unknown_why;   // needed, but no document gives how much: no quantity, not priced
};
struct Bill {
  std::vector<BillLine> lines;      // one per item bought, in the book's order of works
  double materials = 0.0, labour = 0.0, total = 0.0;
  std::map<std::string, double> labour_days;   // trade -> days
  std::vector<std::string> labour_unpriced;    // trades with no wage in the book
  bool complete = false;            // every item and every trade priced
  bool available = false;           // a book and a plan's quantities were there
};

/** The bill of a plan's quantities by the book. */
inline Bill billOf(const Json& quantities, const PriceBook& book) {
  Bill bill;
  if (!book.loaded() || !quantities.is_object() || quantities.empty()) return bill;
  bill.available = true;
  std::vector<std::string> order; std::map<std::string, double> need; std::map<std::string, std::string> unknown;
  for (const auto& w : book.works) {
    double q = 0.0;
    for (const auto& p : w.from) q += quantityAt(quantities, p);
    q *= w.factor;
    if (q <= 0.0) continue;
    for (const auto& m : w.materials) {
      if (!book.items.count(m.item)) continue;
      if (!m.unknown_why.empty()) { if (!need.count(m.item) && !unknown.count(m.item)) order.push_back(m.item); unknown[m.item] = m.unknown_why; continue; }
      if (m.per_unit <= 0.0) continue;
      if (!need.count(m.item) && !unknown.count(m.item)) order.push_back(m.item);
      need[m.item] += q * m.per_unit;
    }
    for (const auto& l : w.labour) if (l.days_per_unit > 0.0) bill.labour_days[l.trade] += q * l.days_per_unit;
  }
  bool all = !order.empty();
  for (const auto& id : order) {
    const ShopItem& it = book.items.at(id);
    BillLine line; line.item = id;
    if (unknown.count(id) && !need.count(id)) { line.unknown_why = unknown.at(id); all = false; bill.lines.push_back(line); continue; }
    line.quantity = it.whole ? std::ceil(need[id] - 1e-9) : need[id];
    if (const StoreOffer* o = bestOffer(it, book, &line.quality_shown)) {
      line.priced = true; line.amount = std::round(line.quantity * o->price); line.store = o->store; line.product = o->product; line.url = o->url;
      bill.materials += line.amount;
    } else all = false;
    bill.lines.push_back(line);
  }
  for (const auto& [trade, days] : bill.labour_days) {
    const auto w = book.wages.find(trade);
    if (w == book.wages.end()) { bill.labour_unpriced.push_back(trade); all = false; continue; }
    bill.labour += std::round(std::ceil(days - 1e-9) * w->second.per_day);
  }
  bill.total = bill.materials + bill.labour;
  bill.complete = all;
  return bill;
}

/** A sum as a person in India reads it, in rupees: "Rs 5,000", "Rs 2.05 lakh", "Rs 1.2 crore". */
inline std::string rupees(double v) {
  const double r = std::round(std::fabs(v));
  char b[48];
  if (r >= 1e7) { std::snprintf(b, sizeof b, "%.2f", r / 1e7); std::string s = b; while (s.back() == '0') s.pop_back(); if (s.back() == '.') s.pop_back(); return std::string(v < 0 ? "-" : "") + "Rs " + s + " crore"; }
  if (r >= 1e5) { std::snprintf(b, sizeof b, "%.2f", r / 1e5); std::string s = b; while (s.back() == '0') s.pop_back(); if (s.back() == '.') s.pop_back(); return std::string(v < 0 ? "-" : "") + "Rs " + s + " lakh"; }
  std::snprintf(b, sizeof b, "%.0f", r);
  std::string digits = b, grouped;
  for (std::size_t i = 0; i < digits.size(); ++i) { if (i > 0 && (digits.size() - i) % 3 == 0) grouped += ','; grouped += digits[i]; }
  return std::string(v < 0 ? "-" : "") + "Rs " + grouped;
}

namespace bill_detail {
inline std::string count(double q) {
  char b[32];
  if (std::fabs(q - std::round(q)) < 1e-9) std::snprintf(b, sizeof b, "%.0f", q); else std::snprintf(b, sizeof b, "%.2f", q);
  std::string s = b;
  if (s.find('.') != std::string::npos) { while (s.back() == '0') s.pop_back(); if (s.back() == '.') s.pop_back(); }
  return s;
}
}  // namespace bill_detail

/**
 * The reply: "item - Rs amount" lines only (the owner's format), the store after each price; then the labour, the total,
 * the budget and what is left - what is left only when every line is priced, else "not known".
 */
inline std::vector<std::string> billLines(const Bill& bill, const PriceBook& book, const std::optional<double>& budget) {
  std::vector<std::string> out;
  if (!bill.available) return out;
  for (const auto& l : bill.lines) {
    const ShopItem& it = book.items.at(l.item);
    if (!l.unknown_why.empty()) { out.push_back(it.many + " - not priced (" + l.unknown_why + ")"); continue; }
    const std::string what = bill_detail::count(l.quantity) + " " + (std::fabs(l.quantity - 1.0) < 1e-9 ? it.one : it.many);
    // the store after the price; where no offer showed decent quality, the cheapest was taken and the line says so
    out.push_back(what + " - " + (l.priced ? rupees(l.amount) + " (" + l.store + (l.quality_shown ? "" : ", no well-rated offer") + ")" : std::string("not priced")));
  }
  if (!bill.labour_days.empty()) {
    std::string days;
    for (const auto& [trade, d] : bill.labour_days) {
      const auto w = book.wages.find(trade);
      days += (days.empty() ? "" : ", ") + (w == book.wages.end() ? trade : w->second.name) + " " + bill_detail::count(std::ceil(d - 1e-9)) + " days";
    }
    out.push_back("Labour (" + days + ") - " + (bill.labour_unpriced.empty() ? rupees(bill.labour) : std::string("not priced in full")));
  }
  out.push_back(std::string("Total") + (bill.complete ? "" : " of what is priced") + " - " + rupees(bill.total));
  if (budget) {
    out.push_back("Budget - " + rupees(*budget));
    out.push_back("Left - " + (bill.complete ? rupees(*budget - bill.total) : std::string("not known until every line is priced")));
  }
  return out;
}

}  // namespace nexa::revision
