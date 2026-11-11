// The price list of a finished house (2026-11-08, the owner: the reply when a house is done is only "item - Rs amount"
// lines - "sofa - Rs5000 / 4window - Rs10k" - and every item is bought "which ever store give better deal"; the owner's
// choice "Everything from stores"). Checks, on the owner's own two-floor answer planned by the product's own path:
//   BM1  the plan carries what it is made of, measured on its own numbers: drawn concrete and walls, the openings with
//        their sizes, the fittings by kind and the runs by system, each count equal to the plan's own
//   BM2  the best deal is the cheapest offer that shows decent quality, never a cheaper one without; with none decent, the
//        cheapest, said so
//   BM3  the bill: each material's need is the work's quantity times its norm, bought in whole units where the item is
//        whole; an item no store prices is "not priced", never zero, and the bill is then not complete
//   BM4  the reply lines: "<n> <items> - Rs <amount> (<store>)", the labour, the total, the budget, and what is left only
//        when every line is priced
//   BM5  rupees as a person in India reads them
//   BM6  a material whose amount no document gives (steel in concrete) is "not priced", with why, never an amount
// A test book is written here, so nothing depends on the day's store prices.
//   argv[1] the result file   argv[2] the fixture folder qa/tests/fixtures/owner-20261023-two-floor-house
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <string>

#include "../support/harness.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/revision/bill_of_materials.hpp"

using nexa::application::CompletionReport;
using nexa::application::NexaApplication;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::UnderstandingResult;
using nexa::application::WorldPlanningService;
using nexa::foundation::Json;
namespace rv = nexa::revision;

namespace {

bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

/** A small book: concrete by its drawn volume, one fitting kind, the windows by their area; one item has no offer. */
rv::PriceBook TestBook(const std::filesystem::path& file) {
  const Json book = {
      {"currency", "INR"}, {"collected_on", "test"},
      {"choose", {{"min_rating", 4.0}, {"min_ratings", 20}, {"says", "test rule"}, {"marks", Json::array({"ISI", "BIS"})}}},
      {"works", Json::array({
          {{"id", "concrete"}, {"name", "slabs"}, {"unit", "m3"}, {"from", Json::array({"drawn.slab|concrete.volume_m3"})},
           {"materials", Json::array({{{"item", "cement"}, {"per_unit", 8.0}}, {{"item", "sand"}, {"per_unit", 0.45}}})},
           {"labour", Json::array({{{"trade", "mason"}, {"days_per_unit", 0.5}}, {{"trade", "diver"}, {"days_per_unit", 0.1}}})}},
          {{"id", "lights"}, {"name", "lights"}, {"unit", "piece"}, {"from", Json::array({"fittings.light"})},
           {"materials", Json::array({{{"item", "lamp"}, {"per_unit", 1.0}}})}},
          {{"id", "windows"}, {"name", "windows"}, {"unit", "m2"}, {"from", Json::array({"openings.window.area_m2"})},
           {"materials", Json::array({{{"item", "window"}, {"per_unit", 10.764}}})}}})},
      {"items", Json::array({
          {{"id", "cement"}, {"one", "bag of cement"}, {"many", "bags of cement"}, {"unit", "bag"}, {"whole", true},
           {"offers", Json::array({{{"store", "Cheap Unrated"}, {"price_inr", 300}, {"quality_marks", "premium grade"}}, {{"store", "Good Store"}, {"price_inr", 380}, {"rating", 4.4}, {"ratings_count", 500}},
                                   {{"store", "Dear Store"}, {"price_inr", 420}, {"rating", 4.6}, {"ratings_count", 900}}})}},
          {{"id", "sand"}, {"one", "m3 of sand"}, {"many", "m3 of sand"}, {"unit", "m3"}, {"whole", false},
           {"offers", Json::array({{{"store", "Sand Depot"}, {"price_inr", 2000}, {"quality_marks", "IS 383 zone II, BIS"}}})}},
          {{"id", "lamp"}, {"one", "light"}, {"many", "lights"}, {"unit", "piece"}, {"whole", true},
           {"offers", Json::array({{{"store", "Only Unrated"}, {"price_inr", 150}, {"rating", 3.1}, {"ratings_count", 4}}})}},
          {{"id", "window"}, {"one", "sq ft of window"}, {"many", "sq ft of window"}, {"unit", "sq ft"}, {"whole", true}, {"offers", Json::array()}}})},
      {"wages", Json::array({{{"trade", "mason"}, {"name", "mason"}, {"inr_per_day", 600}}})}};
  std::ofstream(file) << book.dump(1);
  return rv::PriceBook::load(file);
}

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "bill-of-materials-result.json";
  if (argc < 3) { h.check("arguments_given", false, "argv[2] the fixture folder"); return h.finish(result); }
  const std::filesystem::path fixture = argv[2];

  // ---- BM1: the plan's own quantities
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  NexaApplication app(nullptr);
  UnderstandingResult u; const bool loaded = app.load((fixture / "understanding.json").string(), u);
  h.check("BM1_the_owners_answer_loads", loaded);
  if (!loaded) return h.finish(result);
  CompletionReport r; const PlanOutcome outcome = service.planWithCompletion(u.validated, {}, {}, r, 1);
  const Json& q = outcome.plan.quantities;
  h.check("BM1_the_plan_carries_its_quantities", outcome.ok && q.is_object() && q.contains("drawn") && q.contains("openings") && q.contains("fittings") && q.contains("runs"), q.dump().substr(0, 300));
  const double slab = rv::quantityAt(q, "drawn.slab|concrete.volume_m3"), walls = rv::quantityAt(q, "drawn.wall|plaster.volume_m3");
  h.check("BM1_concrete_and_walls_are_measured_as_drawn", slab > 1.0 && walls > 1.0, std::to_string(slab) + " m3 slab, " + std::to_string(walls) + " m3 wall");
  // the counts are the plan's own: the drawn lights (one piece each) and the windows planned
  int lightsDrawn = 0;
  for (const auto& e : outcome.plan.entities) if (e.key.size() >= 14 && e.key.compare(e.key.size() - 14, 14, "/assumed light") == 0) ++lightsDrawn;
  const double windows = rv::quantityAt(q, "openings.window.count"), lights = rv::quantityAt(q, "fittings.light");
  h.check("BM1_the_fittings_are_counted_by_kind_as_planned", lights >= 1.0 && static_cast<int>(lights) == lightsDrawn, std::to_string(lights) + " lights counted, " + std::to_string(lightsDrawn) + " drawn");
  h.check("BM1_the_openings_carry_their_count_and_area", windows >= 1.0 && rv::quantityAt(q, "openings.window.area_m2") > windows * 0.5, std::to_string(windows) + " windows");
  h.check("BM1_the_runs_carry_their_length_by_system", rv::quantityAt(q, "runs.water_supply.length_m") > 1.0 && rv::quantityAt(q, "runs.electricity.length_m") > 1.0,
          q.contains("runs") ? q.at("runs").dump().substr(0, 300) : std::string());
  h.check("BM1_a_path_the_plan_does_not_have_is_zero", rv::quantityAt(q, "fittings.spaceship") == 0.0 && rv::quantityAt(q, "drawn.nothing|none.volume_m3") == 0.0);

  // ---- BM2: the best deal
  const std::filesystem::path bookFile = std::filesystem::path(result).parent_path() / "bill-of-materials-test-book.json";
  const rv::PriceBook book = TestBook(bookFile);
  h.check("BM2_the_test_book_loads", book.loaded() && book.items.size() == 4 && book.works.size() == 3 && book.wages.size() == 1);
  bool shown = false;
  const rv::StoreOffer* cement = rv::bestOffer(book.items.at("cement"), book, &shown);
  h.check("BM2_the_cheapest_offer_with_decent_quality_wins_never_a_cheaper_one_with_only_a_description",
          cement && cement->store == "Good Store" && shown && book.marks.size() == 2, cement ? cement->store : "none");
  const rv::StoreOffer* sand = rv::bestOffer(book.items.at("sand"), book, &shown);
  h.check("BM2_a_certification_mark_the_book_names_is_decent_quality", sand && sand->store == "Sand Depot" && shown);
  const rv::StoreOffer* lamp = rv::bestOffer(book.items.at("lamp"), book, &shown);
  h.check("BM2_with_none_decent_the_cheapest_is_taken_and_said_so", lamp && lamp->store == "Only Unrated" && !shown);
  h.check("BM2_no_offer_is_no_deal", rv::bestOffer(book.items.at("window"), book) == nullptr);

  // ---- BM3: the bill
  const rv::Bill bill = rv::billOf(q, book);
  auto lineOf = [&](const std::string& id) -> const rv::BillLine* { for (const auto& l : bill.lines) if (l.item == id) return &l; return nullptr; };
  const rv::BillLine* c = lineOf("cement");
  const rv::BillLine* s = lineOf("sand");
  const rv::BillLine* w = lineOf("window");
  h.check("BM3_a_whole_item_is_bought_in_whole_units_of_the_norm_times_the_quantity", c && c->quantity == std::ceil(slab * 8.0 - 1e-9) && c->amount == c->quantity * 380.0 && c->store == "Good Store",
          c ? std::to_string(c->quantity) + " bags, " + std::to_string(c->amount) : std::string("no cement line"));
  h.check("BM3_a_measured_item_is_bought_by_measure", s && std::fabs(s->quantity - slab * 0.45) < 1e-6 && std::fabs(s->amount - std::round(s->quantity * 2000.0)) < 1e-6);
  h.check("BM3_an_item_no_store_prices_is_not_priced_never_zero", w && !w->priced && w->amount == 0.0 && !bill.complete);
  h.check("BM3_labour_is_days_times_the_wage_and_a_trade_with_no_wage_is_unpriced",
          std::fabs(bill.labour - std::ceil(slab * 0.5 - 1e-9) * 600.0) < 1e-6 && bill.labour_unpriced.size() == 1 && bill.labour_unpriced.front() == "diver",
          std::to_string(bill.labour));
  h.check("BM3_the_total_is_what_is_priced", std::fabs(bill.total - (bill.materials + bill.labour)) < 1e-6 && bill.materials > 0.0);

  // ---- BM4: the reply lines
  const auto lines = rv::billLines(bill, book, 4600000.0);
  std::string all; for (const auto& l : lines) all += l + "\n";
  h.check("BM4_each_item_is_one_line_count_items_dash_rupees_store", c && has(all, rv::bill_detail::count(c->quantity) + " bags of cement - " + rv::rupees(c->amount) + " (Good Store)"), all);
  h.check("BM4_an_unpriced_item_says_not_priced", has(all, "sq ft of window - not priced") && !has(all, "Rs 0 "), all);
  h.check("BM4_a_line_whose_store_showed_no_decent_quality_says_so", has(all, "(Only Unrated, no well-rated offer)") && has(all, "(Good Store)") && !has(all, "(Good Store, no well-rated"), all);
  h.check("BM4_labour_total_budget_and_left_not_known_while_a_line_is_unpriced",
          has(all, "Labour (") && has(all, "Total of what is priced - ") && has(all, "Budget - Rs 46 lakh") && has(all, "Left - not known until every line is priced"), all);
  rv::PriceBook full = book; full.items.at("window").offers.push_back({"Window Mart", "aluminium window", "", "", "", "ISI", 600.0, -1.0, 0}); full.wages["diver"] = {"diver", "diver", "", 900.0};
  const rv::Bill whole = rv::billOf(q, full);
  std::string allWhole; for (const auto& l : rv::billLines(whole, full, 4600000.0)) allWhole += l + "\n";
  h.check("BM4_when_every_line_is_priced_the_total_is_whole_and_what_is_left_is_said",
          whole.complete && has(allWhole, "Total - " + rv::rupees(whole.total)) && has(allWhole, "Left - " + rv::rupees(4600000.0 - whole.total)), allWhole);

  // ---- BM6: a material a work needs whose amount no document gives (steel in concrete) is listed as not priced, with
  //      why, never given an amount; the bill is then not complete
  rv::PriceBook withSteel = full;
  withSteel.items["steel"] = rv::ShopItem{"steel", "kg of steel bars", "steel bars", "kg", true, {{"Steel Shop", "TMT", "", "", "", "ISI", 52.0, 4.5, 100}}};
  withSteel.works.front().materials.push_back({"steel", 0.0, "how much steel depends on a structural design"});
  const rv::Bill steelBill = rv::billOf(q, withSteel);
  std::string allSteel; for (const auto& l : rv::billLines(steelBill, withSteel, 4600000.0)) allSteel += l + "\n";
  h.check("BM6_a_material_whose_amount_no_document_gives_is_not_priced_with_why_and_never_an_amount",
          !steelBill.complete && has(allSteel, "steel bars - not priced (how much steel depends on a structural design)") && !has(allSteel, "kg of steel bars") && has(allSteel, "Left - not known"), allSteel);

  // ---- BM5: rupees
  h.check("BM5_rupees_as_read_in_india", rv::rupees(5000) == "Rs 5,000" && rv::rupees(10000) == "Rs 10,000" && rv::rupees(205400) == "Rs 2.05 lakh" && rv::rupees(4600000) == "Rs 46 lakh" && rv::rupees(12000000) == "Rs 1.2 crore",
          rv::rupees(5000) + " / " + rv::rupees(205400) + " / " + rv::rupees(4600000) + " / " + rv::rupees(12000000));
  return h.finish(result);
}
