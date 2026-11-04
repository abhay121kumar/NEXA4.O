// Reading any brief (checkpoint G1, docs/roadmap/NEXA-DESIGN-FROM-ANY-BRIEF-PLAN-2026-10-29.md): every number of a
// sentence with its unit and what it is about; words that bound the thing without a number; a word NEXA has not learned
// said as not understood, never guessed; what a word means learned through one closed question to the model and kept
// with its source. The vocabulary is the shipped data file; the meanings here are the test's own, given as a person
// teaching them would (the product learns them with its model - qa/tools/brief-exam.py measures that).
//
//   argv[1] result json   argv[2] the vocabulary file   argv[3] a scratch folder
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include <algorithm>

#include "nexa/application/brief.hpp"
#include "nexa/application/brief_programme.hpp"
#include "nexa/application/brief_reply.hpp"

namespace br = nexa::application::brief;
using nexa::foundation::Json;

namespace {

br::WordMeaning taught(const std::string& role, const std::string& kind = "", std::vector<std::string> also = {}, int count = 0, const std::string& unit = "none", const std::string& measure = "none") {
  br::WordMeaning m; m.role = role; m.kind = kind; m.also = std::move(also); m.count = count; m.unit = unit; m.measure = measure; m.by = "person"; m.source = "brief_tests";
  return m;
}
const br::Item* find(const br::Brief& b, const std::string& role, const std::string& kind = "") {
  for (const auto& i : b.items) if (i.role == role && (kind.empty() || i.kind == kind) && !i.from_also) return &i;
  return nullptr;
}
bool close(double a, double b) { return std::fabs(a - b) <= 1e-6 * std::max(1.0, std::fabs(b)); }
std::string dump(const br::Brief& b) { return b.toJson().dump(); }

/** A model that answers from a table, by the word the question names; anything else is not answered. */
struct TableModel final : nexa::intent::IStructuredTextModel {
  std::map<std::string, std::string> answers, written;
  int asked = 0, spelled = 0;
  std::string lastRoleQuestion;
  nexa::intent::ModelResponse completeJson(const std::string&, const std::string& user) override { return completeJson("", user, Json::object()); }
  nexa::intent::ModelResponse completeJson(const std::string&, const std::string& user, const Json& schema) override {
    const std::string key = "The word: \"";
    const auto at = user.find(key);
    if (at == std::string::npos) return {false, "", "NO_WORD", ""};
    const std::string word = user.substr(at + key.size(), user.find('"', at + key.size()) - at - key.size());
    if (schema.contains("properties") && schema.at("properties").contains("means")) {   // the first question: the word written out
      ++spelled;
      const auto w = written.find(word);
      return {true, Json{{"means", w == written.end() ? word : w->second}}.dump(), "", ""};
    }
    ++asked; lastRoleQuestion = user;
    const auto it = answers.find(word);
    if (it == answers.end()) return {false, "", "NOT_IN_TABLE", word};
    return {true, it->second, "", ""};
  }
};

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "brief-result.json";
  if (argc < 4) { h.check("arguments_given", false, "argv[2] the vocabulary file, argv[3] a scratch folder"); return h.finish(result); }
  const std::filesystem::path scratch = argv[3];
  std::filesystem::create_directories(scratch);

  // ---- A: the vocabulary is data with sources; the roles are the Building Topology Ontology's and NEXA's own
  const br::Vocabulary v = br::Vocabulary::load(argv[2]);
  h.check("A1_the_vocabulary_loads", v.loaded(), v.problems.empty() ? "" : v.problems.front());
  if (!v.loaded()) return h.finish(result);
  {
    bool everySourced = true;
    for (const auto& [w, u] : v.units) if (u.source.empty()) everySourced = false;
    for (const auto& r : v.roles) if (r.source.empty()) everySourced = false;
    const br::Role* site = v.role("site");
    h.check("A2_every_unit_and_role_names_its_source_and_the_building_roles_are_the_ontologys", everySourced && site && site->source == "bot-0.3.2");
  }

  br::LearnedWords w;   // what a person taught, for these checks
  w.words["plot"] = taught("site"); w.words["site"] = taught("site"); w.words["land"] = taught("site");
  w.words["budget"] = taught("money"); w.words["family"] = taught("people"); w.words["member"] = taught("people"); w.words["people"] = taught("people");
  w.words["floor"] = taught("storeys"); w.words["storey"] = taught("storeys"); w.words["g+1"] = taught("storeys", "", {}, 2);
  w.words["bhk"] = taught("space", "bedroom", {"hall", "kitchen"}); w.words["bedroom"] = taught("space"); w.words["bathroom"] = taught("space");
  w.words["facing"] = taught("facing"); w.words["road"] = taught("access"); w.words["house"] = taught("thing"); w.words["home"] = taught("thing");
  w.words["length"] = taught("size", "", {}, 0, "none", "length"); w.words["breadth"] = taught("size", "", {}, 0, "none", "width");
  w.words["make"] = taught("none"); w.words["want"] = taught("none"); w.words["create"] = taught("none"); w.words["small"] = taught("none");
  w.words["side"] = taught("none"); w.words["main"] = taught("none"); w.words["ground"] = taught("none"); w.words["first"] = taught("none");
  w.words["sq.ft"] = taught("unit", "", {}, 0, "square foot");

  // ---- B: numbers as people write them
  {
    const br::Brief b = br::read("budget Rs 64,00,000", v, w);
    const br::Item* m = find(b, "money");
    h.check("B1_indian_grouping_is_read", m && close(m->amount, 6400000) && m->currency == "INR" && m->currency_said, dump(b));
  }
  {
    const br::Brief b = br::read("a budget of 1.5 crore", v, w);
    const br::Item* m = find(b, "money");
    h.check("B2_a_decimal_with_a_scale_and_no_currency_is_rupees_said_as_taken", m && close(m->amount, 15000000) && m->currency == "INR" && !m->currency_said && !m->currency_basis.empty(), dump(b));
  }
  {
    const br::Brief b = br::read("budget twenty five lakh", v, w);
    const br::Item* m = find(b, "money");
    h.check("B3_number_words_and_a_scale", m && close(m->amount, 2500000), dump(b));
  }
  {
    const br::Brief b = br::read("budget 30lakh, 4 member family", v, w);
    const br::Item* m = find(b, "money"); const br::Item* p = find(b, "people");
    h.check("B4_a_number_written_onto_its_scale_and_a_count_before_its_noun", m && close(m->amount, 3000000) && p && p->count == 4, dump(b));
  }
  {
    const br::Brief b = br::read("make a house within 30 lakh", v, w);
    const br::Item* m = find(b, "money");
    h.check("B5_a_sum_with_nothing_it_is_about_is_money_by_its_scale_with_its_bound", m && close(m->amount, 3000000) && !m->about_said && m->bound == "at most", dump(b));
  }

  // ---- C: sizes of the land
  {
    const br::Brief b = br::read("make a house on a 60 by 30 feet plot", v, w);
    const br::Item* s = find(b, "site");
    h.check("C1_an_extent_in_feet_on_the_plot", s && s->measure == "extent" && s->values_si.size() == 2 && close(s->values_si[0], 60 * 0.3048) && close(s->values_si[1], 30 * 0.3048), dump(b));
  }
  {
    const br::Brief b = br::read("on a plot of 117 x 90 ft", v, w);
    const br::Item* s = find(b, "site");
    h.check("C2_the_plot_of_an_extent", s && s->measure == "extent" && s->values_said.size() == 2, dump(b));
  }
  {
    const br::Brief b = br::read("on a 2350 sq ft plot", v, w);
    const br::Item* s = find(b, "site");
    h.check("C3_an_area_in_square_feet", s && s->measure == "area" && s->values_si.size() == 1 && close(s->values_si[0], 2350 * 0.09290304), dump(b));
  }
  {
    const br::Brief b = br::read("plot of 2350 sq.ft", v, w);
    const br::Item* s = find(b, "site");
    h.check("C4_a_learned_way_to_write_a_unit_is_that_unit", s && s->measure == "area" && s->values_si.size() == 1 && close(s->values_si[0], 2350 * 0.09290304), dump(b));
  }
  {
    const br::Brief b = br::read("budget 30lakh and length 60 and breadth 30, 4 memeber family at road side", v, w);
    bool extent = false;
    for (const auto& i : b.items) if (i.measure == "extent" && !i.about_said && i.unit_missing && i.values_said.size() == 2) extent = true;
    const br::Item* p = find(b, "people"); const br::Item* r = find(b, "access");
    h.check("C5_the_owners_own_brief_length_and_breadth_with_no_unit_and_of_what_not_said",
            extent && p && p->count == 4 && r && find(b, "money"), dump(b));
  }
  {
    const br::Brief b = br::read("for 4 memebers", v, w);
    const br::Item* p = find(b, "people");
    h.check("C6_a_slip_of_a_learned_word_is_read_as_that_word_and_says_so", p && p->count == 4 && p->read_as == "member", dump(b));
  }

  // ---- D: counts, kinds and words that bring others
  {
    const br::Brief b = br::read("build a 3 bhk house with 2 floors", v, w);
    const br::Item* bed = find(b, "space", "bedroom"); const br::Item* st = find(b, "storeys");
    int also = 0; for (const auto& i : b.items) if (i.from_also) ++also;
    h.check("D1_a_word_that_names_bedrooms_and_brings_a_hall_and_a_kitchen", bed && bed->count == 3 && also == 2 && st && st->count == 2, dump(b));
  }
  {
    const br::Brief b = br::read("a g+1 home with 5 bedrooms and 3 bathrooms", v, w);
    const br::Item* st = find(b, "storeys"); const br::Item* bed = find(b, "space", "bedroom"); const br::Item* bath = find(b, "space", "bathroom");
    h.check("D2_a_code_that_says_how_many_storeys_and_two_counted_kinds", st && st->count == 2 && bed && bed->count == 5 && bath && bath->count == 3, dump(b));
  }
  {
    const br::Brief b = br::read("Create a small two-storey family home with a ground floor and a first floor.", v, w);
    const br::Item* st = find(b, "storeys");
    bool other = false; for (const auto& i : b.items) if (i.role != "storeys") other = true;
    h.check("D3_the_frozen_sentence_reads_two_storeys_and_nothing_else", st && st->count == 2 && !other, dump(b));
  }

  // ---- D4/D5 (the development exam, 2026-10-29): a word read with a number is used once; a number written in a word
  //      whose learned meaning gives no count is said, not dropped
  {
    br::LearnedWords counted = w; counted.words["member"] = taught("people", "", {}, 4);   // a count that came from another sentence
    const br::Brief b = br::read("a home for a 2 member family", v, counted);
    int people = 0; for (const auto& i : b.items) if (i.role == "people") ++people;
    h.check("D4_a_word_read_with_a_number_is_not_read_again_on_its_own", people == 1 && find(b, "people")->count == 2, dump(b));
    br::LearnedWords coded = w; coded.words["g+2"] = taught("storeys");
    const br::Brief c = br::read("a g+2 house", v, coded);
    h.check("D5_a_number_written_in_a_word_whose_meaning_gives_no_count_is_said_not_understood", !find(c, "storeys") && c.not_understood.size() == 1, dump(c));
  }

  // ---- N: what the held-out exam found (2026-10-29), each fixed in general
  {
    br::LearnedWords held = w; held.words["cost"] = taught("money"); held.words["cross"] = taught("none"); held.words["total"] = taught("size");
    const br::Brief b = br::read("cost should not cross 30L, around 2 cr total", v, held);
    int money = 0; for (const auto& i : b.items) if (i.role == "money") ++money;
    bool sizeItem = false; for (const auto& i : b.items) if (i.role == "size") sizeItem = true;
    const br::Item* m = find(b, "money");
    h.check("N1_the_indian_notations_L_and_cr_are_the_vocabularys_and_a_sum_with_a_scale_is_money_never_a_size",
            money == 2 && !sizeItem && m && close(m->amount, 3000000) && m->currency == "INR", dump(b));
    br::LearnedWords total = w; total.words["total"] = taught("size"); total.words["g"] = taught("storeys");
    const br::Brief c = br::read("around 30 lakh total, G + 1", v, total);
    const br::Item* mc = find(c, "money");
    h.check("N2_a_size_word_does_not_take_a_sum_of_money_and_a_number_across_an_unknown_mark_is_not_a_count_of_the_word_before_it",
            mc && close(mc->amount, 3000000) && !find(c, "size") && !find(c, "storeys") && c.not_understood.size() == 1, dump(c));
    const br::Brief d = br::read("a 60' x 30' site", v, w);
    const br::Item* s = find(d, "site");
    h.check("N3_feet_written_with_the_prime", s && s->measure == "extent" && s->values_si.size() == 2 && close(s->values_si[0], 60 * 0.3048), dump(d));
    h.check("N4_an_abbreviation_is_its_letters_in_order", br::detail::abbreviates("sft", "square feet") && br::detail::abbreviates("cr", "crores") && br::detail::abbreviates("sq.ft", "square feet")
            && !br::detail::abbreviates("l", "rupees") && !br::detail::abbreviates("bhk", "bedrooms"));
    // the review of 2026-10-29: letters in order alone are not a short form - at least two, the first letter first
    h.check("N4b_a_learned_short_form_needs_two_letters_and_the_first_letter_of_what_it_stands_for",
            !br::detail::abbreviates("s", "square feet") && !br::detail::abbreviates("ft", "square feet") && br::detail::abbreviates("sqft", "square feet"));
    TableModel units;
    units.written["sft"] = "square feet"; units.written["zz"] = "rupees"; units.written["duplex"] = "two-unit dwelling";
    units.answers["duplex"] = R"({"role":"storeys","sort":"","together":[],"unit":"none","value":2,"which_size":"none"})";
    br::LearnedWords learnt = w; learnt.file = scratch / "brief-words-units-test.json"; std::filesystem::remove(learnt.file);
    const br::LearnOutcome o = br::learn(units, {"sft", "zz", "duplex"}, "a 1200 sft plot, zz, duplex", v, learnt, "test-model");
    const br::WordMeaning* sft = learnt.find("sft"); const br::WordMeaning* duplex = learnt.find("duplex");
    h.check("N5_written_out_as_a_unit_it_abbreviates_the_word_is_that_unit_by_nexas_own_check_a_hyphenated_two_is_a_count",
            sft && sft->role == "unit" && sft->unit == "square foot" && !learnt.find("zz") && duplex && duplex->count == 2 && units.asked == 2,
            std::to_string(o.learned.size()) + " learned, " + std::to_string(units.asked) + " asked");
    const br::Brief e = br::read("plot of 1200 sft", v, learnt);
    h.check("N6_the_learned_unit_reads", find(e, "site") && find(e, "site")->measure == "area" && close(find(e, "site")->values_si[0], 1200 * 0.09290304), dump(e));
  }

  // ---- P: what the probe of the held-out templates found (2026-10-29): which word a number names
  {
    br::LearnedWords p = w;
    p.words["duplex"] = taught("storeys"); p.words["ground"] = taught("storeys"); p.words["street"] = taught("access");
    p.words["land"] = taught("site"); p.words["measuring"] = taught("size"); p.words["mtr"] = taught("unit", "", {}, 0, "metre");
    const br::Brief a = br::read("on a 17 x 95 plot duplex west facing", v, p);
    const br::Item* s = find(a, "site");
    h.check("P1_two_joined_numbers_are_a_length_so_the_plot_takes_them_not_the_word_after_it", s && s->measure == "extent" && s->unit_missing && !find(a, "storeys") && find(a, "facing"), dump(a));
    const br::Brief c = br::read("one bedroom ground plus 2", v, p);
    h.check("P2_a_number_names_the_first_word_after_it_that_can_take_it", find(c, "space", "bedroom") && find(c, "space", "bedroom")->count == 1 && !find(c, "storeys") && c.not_understood.size() == 1, dump(c));
    const br::Brief d = br::read("next to the street one floor front towards east", v, p);
    h.check("P3_a_side_across_other_words_is_not_the_roads", find(d, "access") && find(d, "access")->side.empty() && find(d, "storeys") && find(d, "storeys")->count == 1, dump(d));
    const br::Brief e = br::read("ground plus 3 length 44 and breadth 106", v, p);
    int sizes = 0; for (const auto& i : e.items) if (i.role == "size") ++sizes;
    h.check("P4_a_size_word_owns_the_number_after_it_not_the_one_before", sizes == 1 && find(e, "size")->measure == "extent" && find(e, "size")->values_said == std::vector<double>{44.0, 106.0} && e.not_understood.size() == 1, dump(e));
    const br::Brief f = br::read("family of two land measuring 11 by 27 mtr", v, p);
    const br::Item* fs = find(f, "site");
    h.check("P5_of_binds_the_number_to_the_word_before_it", find(f, "people") && find(f, "people")->count == 2 && fs && fs->values_si.size() == 2 && close(fs->values_si[0], 11.0), dump(f));
    const br::Brief g = br::read("a 2 storey family home", v, p);
    h.check("P6_the_first_word_that_takes_the_number_wins_over_a_later_one", find(g, "storeys") && find(g, "storeys")->count == 2 && !find(g, "people"), dump(g));
    p.words["total"] = taught("size", "", {}, 0, "none", "area");   // as the model learned it: "total area"
    const br::Brief i = br::read("around 96l total one bedroom, roadside", v, p);
    h.check("P7_a_size_word_already_read_with_the_sum_before_it_does_not_own_the_number_after_it",
            find(i, "money") && close(find(i, "money")->amount, 9600000) && find(i, "space", "bedroom") && find(i, "space", "bedroom")->count == 1 && !find(i, "size"), dump(i));
    // the second probe (2026-10-29)
    p.words["floor"] = taught("storeys");
    const br::Brief j = br::read("a house plot size 57x99 feet, for a family of 3", v, p);
    h.check("Q1_before_a_number_the_nearest_noun_that_takes_it_is_its", find(j, "site") && find(j, "site")->measure == "extent" && !find(j, "thing") && find(j, "people") && find(j, "people")->count == 3, dump(j));
    const br::Brief k = br::read("a house two floor length 99 and breadth 32", v, p);
    int sz = 0; for (const auto& x : k.items) if (x.role == "size") ++sz;
    h.check("Q2_a_number_does_not_reach_back_over_a_word_another_number_read", find(k, "storeys") && find(k, "storeys")->count == 2 && sz == 1 && find(k, "size")->values_said == std::vector<double>{99.0, 32.0}, dump(k));
    const br::Brief l = br::read("next to the street front towards south, family of eight", v, p);
    h.check("Q3_a_side_joined_to_a_direction_is_the_way_the_thing_faces_not_the_roads_side",
            find(l, "access") && find(l, "access")->side.empty() && find(l, "facing") && find(l, "facing")->direction == "south" && find(l, "people") && find(l, "people")->count == 8, dump(l));
    const br::Brief n = br::read("front towards west with next to the street", v, p);
    h.check("Q4_the_same_the_other_way_round", find(n, "access") && find(n, "access")->side.empty() && find(n, "facing") && find(n, "facing")->direction == "west", dump(n));
    // the second probe again, after the orientation rule (2026-10-29)
    const br::Brief o = br::read("a house road on back front towards east and plot of 5700 sq ft", v, p);
    h.check("Q5_a_side_word_between_breaks_the_link_so_the_road_keeps_its_own_side", find(o, "access") && find(o, "access")->side == "back" && find(o, "facing") && find(o, "facing")->direction == "east" && find(o, "site"), dump(o));
    const br::Brief q = br::read("a building two floor road on right with north facing and budget inr 5400000", v, p);
    h.check("Q6_a_facing_word_claims_its_direction_before_a_side_can_be_joined_to_it", find(q, "access") && find(q, "access")->side == "right" && find(q, "facing") && find(q, "facing")->direction == "north" && find(q, "money"), dump(q));
    p.words["measuring"] = taught("size", "", {}, 0, "none", "length");   // as the model learned it
    const br::Brief r = br::read("land measuring 32 by 25 mtr with 2 bhk", v, p);
    h.check("Q7_a_measure_word_before_the_number_brings_the_noun_before_it", find(r, "site") && find(r, "site")->measure == "extent" && !find(r, "size"), dump(r));
    const br::Brief u = br::read("max 95 lac land measuring 16 by 10 metre", v, p);
    h.check("Q8_a_word_the_number_cannot_take_is_left_for_the_next_number", find(u, "money") && close(find(u, "money")->amount, 9500000) && find(u, "site") && find(u, "site")->measure == "extent" && !find(u, "size"), dump(u));
  }

  // ---- S: a word read through the words NEXA's model wrote it out as (the held-out exam, 2026-10-29: "roadside",
  //      learned as the land and written out "next to the road", missed the road and nothing was said)
  {
    br::LearnedWords s = w;
    s.words["roadside"] = taught("site"); s.words["roadside"].written_out = "next to the road"; s.words["roadside"].by = "model";
    const br::Brief a = br::read("a house on a roadside plot of 30 by 40 feet", v, s);
    const br::Item* road = find(a, "access");
    std::string all; for (const auto& l : br::lines(a, v)) all += l + " | ";
    h.check("S1_a_word_whose_written_out_words_name_a_road_says_a_road_with_its_side_not_said",
            road && road->side.empty() && road->about == "road" && road->written_out_of == "roadside" && road->meaning_by == "model"
            && find(a, "site") && find(a, "site")->measure == "extent" && all.find(v.word("side_not_said")) != std::string::npos, dump(a) + " " + all);
    const br::Brief c = br::read("a roadside plot with a road on the back side", v, s);
    int roads = 0; for (const auto& i : c.items) if (i.role == "access") ++roads;
    h.check("S2_the_persons_own_road_wins_over_one_read_through_written_out_words", roads == 1 && find(c, "access")->side == "back" && find(c, "access")->written_out_of.empty(), dump(c));
    br::LearnedWords counted = s; counted.words["duplex"] = taught("thing"); counted.words["duplex"].written_out = "two floors facing the road";
    const br::Brief d = br::read("a duplex", v, counted);
    h.check("S3_no_number_and_no_complaint_is_taken_from_the_models_written_out_words", find(d, "access") && !find(d, "storeys") && d.not_understood.empty(), dump(d));
    br::LearnedWords loop = s; loop.words["roadside"].written_out = "a roadside";
    const br::Brief e = br::read("a roadside plot", v, loop);
    h.check("S4_written_out_words_are_read_once_never_through_their_own_written_out_words", !find(e, "access"), dump(e));
    br::LearnedWords none = s; none.words["roadside"].written_out.clear();
    const br::Brief f = br::read("a house on a roadside plot of 30 by 40 feet", v, none);
    h.control("S5_without_the_written_out_words_the_road_is_missed", !find(f, "access"), dump(f));
    // a word whose meaning holds a number but was learned with no count ("duplex", written out "two unit dwelling") is
    // said plainly as not understood, and the number is not taken from the model's words
    br::LearnedWords dup = w; dup.words["duplex"] = taught("storeys"); dup.words["duplex"].written_out = "two unit dwelling";
    const br::Brief g = br::read("a duplex house for 4 people", v, dup);
    h.check("S6_a_word_whose_meaning_holds_a_number_it_was_not_learned_with_is_said_not_understood",
            !find(g, "storeys") && g.not_understood.size() == 1 && g.not_understood.front().find(v.word("no_count_meant")) != std::string::npos && find(g, "people"), dump(g));
    br::LearnedWords plainDup = dup; plainDup.words["duplex"].written_out.clear();
    const br::Brief p7 = br::read("a duplex house for 4 people", v, plainDup);
    h.control("S7_without_its_written_out_words_the_same_word_is_missed_with_nothing_said", p7.not_understood.empty() && !find(p7, "storeys"), dump(p7));
  }

  // ---- T: what the review of 2026-10-29 found in the reader, each fixed in general: a number of several parts, a count
  //      that is not whole, a lakh sum named by a word that counts, the plot carried to the build's reply
  {
    const br::Brief a = br::read("budget one lakh thirty thousand", v, w);
    h.check("T1_a_number_in_words_with_two_scales_is_one_number", find(a, "money") && close(find(a, "money")->amount, 130000) && a.not_understood.empty(), dump(a));
    const br::Brief c = br::read("budget 2 crore 50 lakh", v, w);
    h.check("T2_digits_with_falling_scales_are_one_number", find(c, "money") && close(find(c, "money")->amount, 25000000) && c.not_understood.empty(), dump(c));
    const br::Brief d = br::read("a house for one hundred twenty five people", v, w);
    h.check("T3_the_hundreds_in_words_are_part_of_the_number", find(d, "people") && find(d, "people")->count == 125 && d.not_understood.empty(), dump(d));
    const br::Brief e = br::read("a two thousand five hundred sq.ft plot", v, w);
    const br::Item* es = find(e, "site");
    h.check("T4_thousands_and_hundreds_in_words_before_a_unit", es && es->measure == "area" && es->values_si.size() == 1 && close(es->values_si[0], 2500 * 0.09290304), dump(e));
    const br::Brief f = br::read("budget 30 lakh, 3 bedroom and 2 bathroom", v, w);
    h.check("T5_numbers_of_different_things_stay_apart", find(f, "money") && close(find(f, "money")->amount, 3000000) && find(f, "space", "bedroom") && find(f, "space", "bedroom")->count == 3
            && find(f, "space", "bathroom") && find(f, "space", "bathroom")->count == 2, dump(f));
    const br::Brief g = br::read("budget 1 lakh 30", v, w);
    h.check("T6_digits_after_a_scale_with_no_scale_of_their_own_are_not_joined_and_are_said", find(g, "money") && close(find(g, "money")->amount, 100000) && g.not_understood.size() == 1, dump(g));
    const br::Brief k = br::read("a house for 4.4 people", v, w);
    h.check("T7_a_count_that_is_not_whole_is_said_never_rounded", !find(k, "people") && k.not_understood.size() == 1 && k.not_understood.front().find(v.word("not_whole")) != std::string::npos, dump(k));
    br::LearnedWords res = w; res.words["residents"] = taught("people"); res.words["duplex"] = taught("storeys");
    const br::Brief r1 = br::read("for 30 lakh residents", v, res);
    h.check("T8_a_lakh_sum_named_right_after_by_a_word_that_counts_is_said_never_read_as_money",
            !find(r1, "money") && !find(r1, "people") && r1.not_understood.size() == 1 && r1.not_understood.front().find(v.word("money_or_count")) != std::string::npos, dump(r1));
    const br::Brief r2 = br::read("under 30l duplex", v, res);
    h.check("T9_a_bound_before_the_sum_keeps_it_money", find(r2, "money") && close(find(r2, "money")->amount, 3000000) && !find(r2, "storeys") && r2.not_understood.empty(), dump(r2));
    // the first form of that rule took a family that owns its own number as what the sum counts (the held-out totals,
    // 23:05): a word for money just before the sum, or "of" and a number after the counting word, keeps the sum money
    const br::Brief r3 = br::read("budget 45 lakh family of four", v, res);
    h.check("T9b_a_word_for_money_just_before_the_sum_keeps_it_money", find(r3, "money") && close(find(r3, "money")->amount, 4500000) && find(r3, "people") && find(r3, "people")->count == 4
            && r3.not_understood.empty(), dump(r3));
    const br::Brief r4 = br::read("45 lakh family of 4", v, res);
    h.check("T9c_a_counting_word_that_owns_its_own_number_is_not_what_the_sum_counts", find(r4, "money") && close(find(r4, "money")->amount, 4500000) && find(r4, "people") && find(r4, "people")->count == 4
            && r4.not_understood.empty(), dump(r4));
    const br::ReplyPart rp = br::replyPart("make a house on a 60 by 30 feet plot", v, w);
    h.check("T10_the_plot_the_person_gave_is_carried_to_the_builds_reply_in_metres", rp.site_m.size() == 2 && close(rp.site_m[0], 60 * 0.3048) && close(rp.site_m[1], 30 * 0.3048),
            std::to_string(rp.site_m.size()));
  }

  // ---- E: words with no number that bound the thing
  {
    const br::Brief b = br::read("an east facing house beside the road", v, w);
    const br::Item* f = find(b, "facing"); const br::Item* r = find(b, "access");
    h.check("E1_which_way_it_faces_and_a_road_with_its_side_not_said", f && f->direction == "east" && r && r->side.empty(), dump(b));
    const std::vector<std::string> l = br::lines(b, v);
    std::string all; for (const auto& s : l) all += s + " | ";
    h.check("E1b_the_reply_says_the_side_is_not_said", all.find(v.word("side_not_said")) != std::string::npos, all);
  }
  {
    const br::Brief b = br::read("with a road on the back side", v, w);
    const br::Item* r = find(b, "access");
    h.check("E2_the_side_of_the_road", r && r->side == "back", dump(b));
  }
  {
    const br::Brief b = br::read("a facing house", v, w);
    h.check("E3_facing_with_no_way_said_is_said_not_read", !find(b, "facing") && !b.not_understood.empty(), dump(b));
  }

  // ---- F: a word not learned is said, never guessed
  {
    const br::Brief b = br::read("a house for 6 inmates", v, w);
    bool listed = std::find(b.unknown_words.begin(), b.unknown_words.end(), "inmates") != b.unknown_words.end();
    h.check("F1_a_number_whose_noun_is_not_learned_is_not_read_and_the_word_is_listed_to_learn", !find(b, "people") && listed && !b.not_understood.empty(), dump(b));
    // the control: were the reader to read a number into a word it does not know, this would hold an item
    br::LearnedWords guess = w; guess.words["inmate"] = taught("people");
    const br::Brief g = br::read("a house for 6 inmates", v, guess);
    h.control("F2_once_the_word_is_learned_the_same_sentence_is_read", find(g, "people") && find(g, "people")->count == 6, dump(g));
  }

  // ---- G: the reply's lines come from the vocabulary's words
  {
    const br::Brief b = br::read("make a house on a 60 by 30 feet plot, budget 30 lakh", v, w);
    const std::vector<std::string> l = br::lines(b, v);
    std::string all; for (const auto& s : l) all += s + " | ";
    h.check("G1_the_lines_say_each_thing_read_with_its_unit_and_what_was_taken", l.size() == 2 && all.find("60 by 30 feet") != std::string::npos && all.find("INR 3,000,000") != std::string::npos && all.find(v.word("currency_assumed")) != std::string::npos, all);
  }

  // ---- H: learning a word: one closed question, every answer from the vocabulary's lists, kept with its source
  {
    const br::WordQuestion q = br::question("plot", "make a house on a 60 by 30 feet plot", v);
    const auto& roles = q.schema.at("properties").at("role").at("enum");
    h.check("H1_the_question_offers_only_the_vocabularys_roles_and_units", roles.size() == v.roles.size() && q.user.find("\"plot\"") != std::string::npos && q.instruction == v.closed.instruction, q.user.substr(0, 120));
    // the runtime makes the model write the keys in the order the schema holds them, which is alphabetical: the role first
    std::vector<std::string> keys; for (auto it = q.schema.at("properties").begin(); it != q.schema.at("properties").end(); ++it) keys.push_back(it.key());
    h.check("H1b_the_model_writes_the_role_first", !keys.empty() && keys.front() == "role", keys.empty() ? "" : keys.front());
    std::string why;
    h.check("H2_an_answer_outside_the_lists_is_refused", !br::answer(R"({"role":"garden","sort":"","together":[],"unit":"none","value":0,"which_size":"none"})", v, why)
                                                        && !br::answer(R"({"role":"site","sort":"","together":[],"unit":"furlong","value":0,"which_size":"none"})", v, why), why);
    const auto ok = br::answer(R"({"role":"space","sort":"Bedroom!","together":["hall","kitchen","bedroom"],"unit":"none","value":999,"which_size":"none"})", v, why);
    h.check("H3_an_answer_in_the_lists_is_kept_cleaned_and_bounded", ok && ok->kind == "bedroom" && ok->also.size() == 2 && ok->count == v.closed.count_max, why);

    TableModel model;
    model.answers["inmates"] = R"({"role":"people","sort":"","together":[],"unit":"none","value":0,"which_size":"none"})";
    model.answers["nonsense"] = R"({"role":"not a role","sort":"","together":[],"unit":"none","value":0,"which_size":"none"})";
    model.written["inmates"] = "the persons who live there";
    br::LearnedWords into = w; into.file = scratch / "brief-words-test.json";
    std::filesystem::remove(into.file);
    const br::LearnOutcome o = br::learn(model, {"inmates", "nonsense", "plot"}, "a house for 6 inmates", v, into, "test-model");
    br::LearnedWords again; again.load(into.file);
    const br::WordMeaning* m = again.find("inmates");
    h.check("H4_a_word_is_learned_by_the_model_kept_with_its_source_and_a_refused_answer_is_not_kept",
            o.learned.size() == 1 && o.failed.size() == 1 && model.asked == 2 && model.spelled == 2 && m && m->by == "model" && m->source == "test-model" && m->from_sentence == "a house for 6 inmates" && !again.find("nonsense"),
            std::to_string(o.learned.size()) + " learned, " + std::to_string(o.failed.size()) + " failed, " + std::to_string(model.asked) + " asked, " + std::to_string(model.spelled) + " written out");
    h.check("H6_the_word_is_first_written_out_and_the_role_is_chosen_for_what_it_says",
            m && m->written_out == "the persons who live there" && model.lastRoleQuestion.find(v.closed.written_out) == std::string::npos
            && br::question("inmates", "a house for 6 inmates", v, "the persons who live there").user.find(v.closed.written_out + " \"the persons who live there\"") != std::string::npos,
            m ? m->written_out : "not learned");
    const br::Brief b = br::read("a house for 6 inmates", v, again);
    h.check("H5_after_learning_the_sentence_reads", find(b, "people") && find(b, "people")->count == 6 && find(b, "people")->meaning_by == "model", dump(b));

    // a count is kept only when the model's own written-out words state it
    TableModel counting;
    counting.answers["g+1"] = R"({"role":"storeys","sort":"","together":[],"unit":"none","value":1,"which_size":"none"})";
    counting.answers["duplex"] = R"({"role":"storeys","sort":"","together":[],"unit":"none","value":2,"which_size":"none"})";
    counting.written["g+1"] = "ground";
    counting.written["duplex"] = "two storey house";
    br::LearnedWords kept; kept.file = scratch / "brief-words-count-test.json"; std::filesystem::remove(kept.file);
    br::learn(counting, {"g+1", "duplex"}, "a g+1 duplex", v, kept, "test-model");
    h.check("H7_a_count_the_models_own_words_do_not_state_is_not_kept_one_they_state_is",
            kept.find("g+1") && kept.find("g+1")->count == 0 && kept.find("duplex") && kept.find("duplex")->count == 2,
            std::to_string(kept.find("g+1") ? kept.find("g+1")->count : -1) + " / " + std::to_string(kept.find("duplex") ? kept.find("duplex")->count : -1));
  }

  // ---- R: the brief's part of the reply says each thing once, beside what the request's own reader says
  {
    const std::string frozen = "Create a small two-storey family home with a ground floor and a first floor.";
    const br::ReplyPart withWords = br::replyPart(frozen, v, w);
    const br::ReplyPart without = br::replyPart(frozen, v, br::LearnedWords{});
    h.check("R1_the_frozen_sentence_adds_nothing_whether_its_words_are_learned_or_not", !withWords.any() && !without.any(),
            std::to_string(withWords.lines.size()) + "/" + std::to_string(withWords.unread.size()) + " and " + std::to_string(without.lines.size()) + "/" + std::to_string(without.unread.size()));
    const br::ReplyPart owner = br::replyPart("make a house for a family of 4 on a 60 by 30 feet plot beside the road, budget 30 lakh", v, w);
    std::string all; for (const auto& l : owner.lines) all += l + " | ";
    h.check("R2_a_brief_says_its_site_money_people_and_road", owner.lines.size() == 4 && owner.unread.empty() && all.find("60 by 30 feet") != std::string::npos && all.find("for 4 people") != std::string::npos, all);
    nexa::knowledge::PhysicalGraph plain; plain.source_prompt = "make a house for 6 inmates";
    const br::ReplyPart unknown = br::replyPart(plain, v, w);
    h.check("R3_a_number_nothing_read_is_said_as_not_understood_once_the_understanding_has_had_its_say", unknown.lines.empty() && unknown.unread.size() == 1, unknown.unread.empty() ? "" : unknown.unread.front());
    // the audit of 2026-10-29: a number the understanding read is never said as not understood; nothing is said as not
    // understood for a sentence NEXA is only starting on
    nexa::knowledge::PhysicalGraph g; g.source_prompt = "make a house with 3.2 m tall rooms for 6 inmates";
    nexa::knowledge::PhysicalDimension d; d.part = "rooms"; d.value = 3.2; d.unit = nexa::knowledge::Unit::M; g.dimensions.push_back(d);
    const br::ReplyPart understood = br::replyPart(g, v, w);
    h.check("R4_a_size_the_understanding_stated_is_not_said_as_not_understood_an_unread_count_still_is",
            understood.unread.size() == 1 && understood.unread.front().find("6 inmates") != std::string::npos, std::to_string(understood.unread.size()) + (understood.unread.empty() ? "" : " " + understood.unread.front()));
    const br::ReplyPart starting = br::replyPart("make a house with 3.2 m tall rooms for 6 inmates", v, w);
    h.check("R5_a_sentence_being_started_on_says_nothing_as_not_understood", starting.unread.empty(), starting.unread.empty() ? "" : starting.unread.front());
  }

  // ---- W: what published sources define a word to mean (2026-10-30, the owner's direction of 12:10: gather, then
  //      decide): read before the model's meaning, never asked of the model, never saved with the learned words, and
  //      kept by what the design takes from a brief (brief_programme.hpp)
  {
    const std::filesystem::path defs = std::filesystem::path(argv[2]).parent_path() / "brief-word-definitions-v1.json";
    br::LearnedWords d = w;
    d.words["duplex"] = taught("storeys");   // as the model learned it on this machine: no number (written out "two unit dwelling")
    const bool loaded = d.loadDefinitions(defs);
    const br::WordMeaning* duplex = d.find("duplex");
    h.check("W1_the_definitions_load_each_by_its_source_and_a_definition_comes_before_a_learned_meaning",
            loaded && d.defined.size() >= 3 && duplex && duplex->by == "document" && duplex->count == 2 && duplex->source.find("https://") != std::string::npos
                && !duplex->quote.empty() && !duplex->other_meaning.empty() && duplex->other_source.find("\"") != std::string::npos,
            duplex ? duplex->by + " " + std::to_string(duplex->count) + " " + duplex->source : std::string("not found"));
    const std::string second = "I want a 3 BHK duplex house facing east on a roadside 30 by 40 feet plot for 5 people, budget 45 lakh";
    const nexa::knowledge::BriefRead r = br::briefRead(second, v, d);
    auto kind = [&](const std::string& k) -> const nexa::knowledge::BriefSpace* { for (const auto& s : r.spaces) if (s.kind == k) return &s; return nullptr; };
    const auto* bedroom = kind("bedroom"); const auto* hall = kind("hall"); const auto* kitchen = kind("kitchen");
    h.check("W2_3_bhk_is_three_of_one_kind_and_one_each_of_two_more_by_the_documents_meaning",
            r.spaces.size() == 3 && bedroom && bedroom->count == 3 && bedroom->meaning_by == "document" && bedroom->word == "bhk" && !bedroom->quote.empty()
                && hall && hall->count == 1 && std::find(hall->names.begin(), hall->names.end(), "living room") != hall->names.end() && kitchen && kitchen->count == 1,
            std::to_string(r.spaces.size()) + " kinds");
    h.check("W3_duplex_is_two_storeys_by_the_documents_meaning_with_its_other_meaning_kept",
            r.level_count == 2 && r.level_by == "document" && r.level_word == "duplex" && !r.level_other.empty() && !r.level_quote.empty(), std::to_string(r.level_count) + " " + r.level_by);
    TableModel never;
    br::LearnedWords into = d; into.file = scratch / "brief-words-defined-test.json"; std::filesystem::remove(into.file);
    br::learn(never, {"bhk", "duplex", "hall"}, second, v, into, "test-model");
    h.check("W4_a_word_a_source_defines_is_never_asked_of_the_model", never.asked == 0 && never.spelled == 0, std::to_string(never.asked) + " asked");
    into.words["inmates"] = taught("people"); into.save();
    br::LearnedWords back; back.load(into.file);
    h.check("W5_the_definitions_are_never_saved_with_the_learned_words", back.words.count("inmates") == 1 && back.words.count("hall") == 0 && back.defined.empty());
    const nexa::knowledge::BriefRead none = br::briefRead("make a house for a family of 4 on a 60 by 30 feet plot beside the road, budget 30 lakh", v, d);
    h.check("W6_a_brief_that_names_no_kind_of_space_and_no_storeys_holds_nothing_for_the_design", none.empty(), std::to_string(none.spaces.size()) + " / " + std::to_string(none.level_count));
    // control: without the definitions, the model's meaning of "duplex" (no number) gives no number of storeys
    const nexa::knowledge::BriefRead learnedOnly = br::briefRead(second, v, [&] { br::LearnedWords x = w; x.words["duplex"] = taught("storeys"); return x; }());
    h.check("W7_without_the_definitions_the_models_meaning_gives_no_number", learnedOnly.level_count == 0, std::to_string(learnedOnly.level_count));
  }

  // ---- X: the owner's exact example (checkpoint D of the ruling of 2026-10-30, 20:30, docs/baseline/OWNER-RULING-2026-10-
  //      30-2030-WORD-FOR-WORD.md): every fact typed with the person's words and who gave the meaning - who it is for, the
  //      money, the plot, each kind of room and how many, the toilet a room of its own, the store beside the kitchen - and
  //      nothing said that was not (no road, no facing). Read with the shipped vocabulary and definitions; the words a
  //      machine's model learns (people, budget, plot, bedrooms) taught as a person would; "storey" as this machine learned
  //      it, one letter off "store". `factsLost` names every fact lost or changed, so a mutation of the sentence that drops
  //      or changes one is caught (the controls below).
  {
    const std::string exact = "House for 4 people, budget 30 lakh, plot 60 by 30 feet, 1 kitchen, 1 hall, 3 bedrooms, separate toilet, store beside kitchen";
    const std::filesystem::path defs = std::filesystem::path(argv[2]).parent_path() / "brief-word-definitions-v1.json";
    br::LearnedWords x = w; x.words["storey"] = taught("storeys");
    const bool loaded = x.loadDefinitions(defs);
    h.check("X0_the_definitions_hold_kitchen_store_and_toilet_with_their_sources",
            loaded && x.find("kitchen") && x.find("kitchen")->by == "document" && x.find("kitchen")->source.find("Model Building Bye-Laws 2016") != std::string::npos
                && x.find("kitchen")->source.find("PDF page 70") != std::string::npos && !x.find("kitchen")->quote.empty()
                && x.find("store") && x.find("store")->kind == "store" && x.find("store")->by == "document"
                && x.find("toilet") && x.find("toilet")->by == "person" && x.find("toilet")->source.find("the owner") == 0 && x.find("toilet")->source.find("answer 6") != std::string::npos,
            x.find("toilet") ? x.find("toilet")->by + " | " + x.find("toilet")->source : std::string("toilet not defined"));

    auto factsLost = [&](const std::string& sentence, const br::LearnedWords& with) {
      std::vector<std::string> lost;
      const nexa::knowledge::BriefRead r = br::briefRead(sentence, v, with);
      const br::Brief b = br::read(sentence, v, with);
      auto fact = [&](const std::string& role) -> const nexa::knowledge::BriefFact* { for (const auto& f : r.facts) if (f.role == role) return &f; return nullptr; };
      auto space = [&](const std::string& kind) -> const nexa::knowledge::BriefSpace* { for (const auto& s : r.spaces) if (s.kind == kind) return &s; return nullptr; };
      const auto* people = fact("people");
      if (!people || people->count != 4 || people->said != "4 people" || people->meaning_by.empty()) lost.push_back("occupants: 4 people");
      const auto* money = fact("money");
      if (!money || !close(money->amount, 3000000) || money->currency != "INR" || money->currency_said || money->currency_basis.empty() || money->said != "budget 30 lakh") lost.push_back("budget: 30 lakh, currency taken as INR and said so");
      const auto* plot = fact("site");
      if (!plot || plot->measure != "extent" || plot->values_said != std::vector<double>{60.0, 30.0} || plot->unit_said != "feet" || plot->values_si.size() != 2
          || !close(plot->values_si[0], 60 * 0.3048) || !close(plot->values_si[1], 30 * 0.3048)) lost.push_back("plot: 60 by 30 feet (18.288 m by 9.144 m)");
      struct Want { const char* kind; int count; const char* said; bool named; };
      for (const Want& want : {Want{"kitchen", 1, "1 kitchen", false}, Want{"hall", 1, "1 hall", false}, Want{"bedroom", 3, "3 bedrooms", false},
                               Want{"toilet", 1, "separate toilet", true}, Want{"store", 1, "store beside kitchen", true}}) {
        const auto* s = space(want.kind);
        if (!s || s->count != want.count || s->said != want.said || s->count_basis.empty() != !want.named || s->meaning_by.empty())
          lost.push_back(std::string("rooms: ") + std::to_string(want.count) + " " + want.kind + " from \"" + want.said + "\"");
      }
      if (r.spaces.size() != 5) lost.push_back("rooms: five kinds, no more (" + std::to_string(r.spaces.size()) + " read)");
      bool separate = false, beside = false;
      for (const auto& rel : r.relations) {
        if (rel.denied && rel.predicate == "contains" && rel.to == "toilet" && rel.from.empty() && rel.words == "separate" && rel.said == "separate toilet") separate = true;
        if (!rel.denied && rel.predicate == "adjacent_to" && rel.from == "store" && rel.to == "kitchen" && !rel.shares_wall && rel.words == "beside" && rel.said == "store beside kitchen") beside = true;
      }
      if (!separate) lost.push_back("toilet separation: a room of its own (separate)");
      if (!beside) lost.push_back("store adjacency: beside the kitchen, near, a shared wall not asked");
      if (r.relations.size() != 2) lost.push_back("relations: two, no more (" + std::to_string(r.relations.size()) + " read)");
      if (fact("access") || fact("facing")) lost.push_back("road and facing: not said, so none read");
      if (r.level_count != 0) lost.push_back("storeys: none said (\"store\" read as \"storey\"?)");
      if (!b.not_understood.empty() || !b.unknown_words.empty()) lost.push_back("everything understood: " + (b.not_understood.empty() ? b.unknown_words.front() : b.not_understood.front()));
      return lost;
    };
    const std::vector<std::string> lost = factsLost(exact, x);
    std::string all; for (const auto& l : lost) all += l + " | ";
    h.check("X1_every_fact_of_the_exact_example_is_read_typed_with_the_persons_words_and_nothing_else_is", lost.empty(), all);

    const nexa::knowledge::BriefRead r = br::briefRead(exact, v, x);
    const br::Brief b = br::read(exact, v, x);
    std::string said; for (const auto& l : br::lines(b, v)) said += l + " | ";
    h.check("X2_the_reply_says_the_rooms_named_without_a_number_and_how_they_stand",
            said.find("1 toilet (" + v.word("named_once") + ")") != std::string::npos && said.find("1 store (" + v.word("named_once") + ")") != std::string::npos
                && said.find("the store beside the kitchen") != std::string::npos && said.find("the toilet as a room of its own, which no other room holds") != std::string::npos
                && said.find("1 kitchen") != std::string::npos && said.find("3 bedrooms") != std::string::npos, said);
    const nexa::knowledge::BriefSpace* toilet = nullptr; for (const auto& s : r.spaces) if (s.kind == "toilet") toilet = &s;
    const nexa::knowledge::BriefRelation* besideRel = nullptr; for (const auto& rel : r.relations) if (rel.predicate == "adjacent_to") besideRel = &rel;
    h.check("X3_who_gave_each_meaning_is_kept_the_owners_ruling_for_toilet_and_beside",
            toilet && toilet->meaning_by == "person" && !toilet->quote.empty() && besideRel && besideRel->source.find("owner's ruling") != std::string::npos
                && besideRel->basis.find("answer 7") != std::string::npos && besideRel->says == "the store beside the kitchen (near it; a shared wall not asked)",
            besideRel ? besideRel->source + " | " + besideRel->says : std::string("no relation"));
    // the typed record survives the design's own record: saved with the understanding and read back, nothing lost
    nexa::knowledge::PhysicalGraph g; g.source_prompt = exact; g.brief = r;
    nexa::knowledge::PhysicalGraph back; nexa::knowledge::fromJson(nexa::knowledge::toJson(g), back);
    h.check("X4_the_typed_facts_survive_the_saved_understanding",
            nexa::knowledge::toJson(back).at("brief") == nexa::knowledge::toJson(g).at("brief") && back.brief.facts.size() == r.facts.size() && back.brief.relations.size() == 2
                && back.brief.spaces.size() == 5 && !back.brief.empty(),
            std::to_string(back.brief.facts.size()) + " facts, " + std::to_string(back.brief.relations.size()) + " relations, " + std::to_string(back.brief.spaces.size()) + " kinds");

    // the controls: a sentence that loses or changes one fact, or a reader without the definitions, is caught (the names are
    // plain words: the harness writes them into its result file as they are)
    struct Mutation { const char* name; std::string sentence; bool definitions; };
    const std::vector<Mutation> mutations = {
      {"definitions_not_loaded", exact, false},
      {"one_kitchen_dropped_so_the_kitchen_is_only_named_in_passing", "House for 4 people, budget 30 lakh, plot 60 by 30 feet, 1 hall, 3 bedrooms, separate toilet, store beside kitchen", true},
      {"separate_dropped", "House for 4 people, budget 30 lakh, plot 60 by 30 feet, 1 kitchen, 1 hall, 3 bedrooms, toilet, store beside kitchen", true},
      {"beside_changed_to_inside", "House for 4 people, budget 30 lakh, plot 60 by 30 feet, 1 kitchen, 1 hall, 3 bedrooms, separate toilet, store inside kitchen", true},
      {"shares_a_wall_with_for_beside", "House for 4 people, budget 30 lakh, plot 60 by 30 feet, 1 kitchen, 1 hall, 3 bedrooms, separate toilet, store shares a wall with kitchen", true},
      {"two_bedrooms_for_three", "House for 4 people, budget 30 lakh, plot 60 by 30 feet, 1 kitchen, 1 hall, 2 bedrooms, separate toilet, store beside kitchen", true},
      {"budget_with_no_scale", "House for 4 people, budget 30, plot 60 by 30 feet, 1 kitchen, 1 hall, 3 bedrooms, separate toilet, store beside kitchen", true},
      {"metres_for_feet", "House for 4 people, budget 30 lakh, plot 60 by 30 metres, 1 kitchen, 1 hall, 3 bedrooms, separate toilet, store beside kitchen", true},
      {"five_people_for_four", "House for 5 people, budget 30 lakh, plot 60 by 30 feet, 1 kitchen, 1 hall, 3 bedrooms, separate toilet, store beside kitchen", true},
      {"a_road_said", "House for 4 people, budget 30 lakh, plot 60 by 30 feet, 1 kitchen, 1 hall, 3 bedrooms, separate toilet, store beside kitchen, road on the back side", true},
    };
    for (const auto& m : mutations) {
      br::LearnedWords with = w; with.words["storey"] = taught("storeys");
      if (m.definitions) with.loadDefinitions(defs);
      const std::vector<std::string> caught = factsLost(m.sentence, with);
      h.control(std::string("X5_control_") + m.name, !caught.empty(), caught.empty() ? std::string("NOT CAUGHT") : caught.front());
    }
    // "store" was read as the learned "storey" before it was defined (one letter off): such a reading is said, never silent
    br::LearnedWords slip = w; slip.words["storey"] = taught("storeys"); slip.words["bedroom"] = taught("space");
    const br::Brief s = br::read("a house with 2 bedrom", v, slip);
    std::string slipSaid; for (const auto& l : br::lines(s, v)) slipSaid += l + " | ";
    h.check("X6_a_word_read_as_another_it_is_one_letter_off_is_said", slipSaid.find("\"bedrom\" " + v.word("read_as") + " \"bedroom\"") != std::string::npos, slipSaid);
  }

  // ---- Y: kinds named without a number and the relation words, beyond the exact example (checkpoint D): one of a kind
  //      named in the singular; how many is never guessed for a plural; a kind named again is the same one; a name of
  //      several words a definition gives is one name; words between two kinds that are no relation are said; a relation
  //      word with no two kinds to join, and one about the land and the road, are left alone
  {
    const std::filesystem::path defs = std::filesystem::path(argv[2]).parent_path() / "brief-word-definitions-v1.json";
    br::LearnedWords y = w; y.loadDefinitions(defs); y.words["close"] = taught("none");
    auto kinds = [&](const br::Brief& b, const std::string& kind) { int n = 0; for (const auto& i : b.items) if (i.role == "space" && i.kind == kind) n += i.count; return n; };
    const br::Brief a = br::read("a house with a kitchen and toilets", v, y);
    h.check("Y1_a_plural_with_no_number_is_said_never_counted", kinds(a, "kitchen") == 1 && kinds(a, "toilet") == 0 && a.not_understood.size() == 1
            && a.not_understood.front().find(v.word("how_many_not_said")) != std::string::npos, dump(a));
    const br::Brief c = br::read("2 kitchens, store room next to the kitchen", v, y);
    h.check("Y2_a_kind_named_again_is_the_same_one_and_a_name_of_two_words_is_one_name",
            kinds(c, "kitchen") == 2 && kinds(c, "store") == 1 && c.relations.size() == 1 && c.relations.front().predicate == "adjacent_to" && c.relations.front().words == "next to"
            && c.unknown_words.empty(), dump(c));
    const br::Brief d = br::read("1 bedroom, toilet inside bedroom", v, y);
    h.check("Y3_inside_is_the_stored_contains_with_the_room_that_holds_the_other_first",
            d.relations.size() == 1 && d.relations.front().predicate == "contains" && d.relations.front().from == "bedroom" && d.relations.front().to == "toilet", dump(d));
    const br::Brief e = br::read("1 kitchen, store close to the kitchen", v, y);
    h.check("Y4_other_words_between_two_kinds_are_said_as_not_understood_never_read_as_a_relation",
            e.relations.empty() && e.not_understood.size() == 1 && e.not_understood.front().find(v.word("not_a_relation")) != std::string::npos, dump(e));
    const br::Brief f = br::read("a plot adjacent to the road, 1 kitchen, attached toilet", v, y);
    h.check("Y5_a_relation_word_with_no_two_rooms_is_said_and_one_about_the_land_is_left_alone",
            f.relations.empty() && f.not_understood.size() == 1 && f.not_understood.front().find(v.word("no_pair")) != std::string::npos
            && f.not_understood.front().find("attached toilet") != std::string::npos && find(f, "access"), dump(f));
    const br::Brief g2 = br::read("2 separate toilets", v, y);
    h.check("Y6_a_number_reaches_its_kind_across_a_word_said_of_it", kinds(g2, "toilet") == 2 && g2.relations.size() == 1 && g2.relations.front().denied && g2.not_understood.empty(), dump(g2));
    const br::Brief k = br::read("a kitchen with a store", v, y);
    h.check("Y7_grammar_alone_between_two_kinds_says_nothing_of_them", kinds(k, "kitchen") == 1 && kinds(k, "store") == 1 && k.relations.empty() && k.not_understood.empty(), dump(k));
    // the vocabulary refuses a relation the knowledge layer does not store
    Json bad = Json::parse(R"({"roles":[{"id":"r","accepts":[]}],"units":[],"scales":[],"number_words":{"ones":{},"tens":{}},"grammar":{"extent_joins":[],"range_joins":[],"of":[],"and":[],"function_words":[],"bounds":{}},
                               "sides":{"words":{}},"directions":{"words":{}},"said":{},"dimensions":{},"measures":[],"closed_question":{},
                               "relations":{"between":[{"words":["hugs"],"means":"hugs"}]}})");
    const br::Vocabulary refused = br::Vocabulary::fromJson(bad);
    h.check("Y8_a_relation_the_knowledge_layer_does_not_store_refuses_the_vocabulary", !refused.loaded() && !refused.problems.empty(), refused.problems.empty() ? "" : refused.problems.front());
  }

  // ---- Z: where it is built (checkpoint E of the owner's ruling of 2026-10-30, answers 2 and 3): the places NEXA recognises
  //      are data - India's official list of states and union territories, and the places NEXA's documents say they are
  //      for; a place said is read with its country, a town said with it kept in the words; nothing is assumed when none is
  //      said; whether a source applies is its own jurisdiction's question
  {
    namespace pl = nexa::application::place;
    br::Vocabulary vp = v;
    const bool placesLoaded = vp.loadPlaces(std::filesystem::path(argv[2]).parent_path() / "places-v1.json");
    int india = 0; for (const auto& p : vp.places.places) if (p.in == "India") ++india;
    h.check("Z1_the_places_load_the_36_of_indias_official_list_each_with_its_source", placesLoaded && india == 36 && vp.places.places.size() == 37
            && vp.places.source_titles.count("india-web-directory") == 1 && vp.places.source_titles.at("india-web-directory").find("National Informatics Centre") != std::string::npos,
            std::to_string(india) + " in India");
    const br::Brief a = br::read("House for 4 people in Bhubaneswar, Odisha, budget 30 lakh", vp, w);
    h.check("Z2_a_listed_place_is_read_with_its_country_and_is_no_word_to_learn",
            a.place.name == "Odisha" && a.place.in == "India" && a.place.said == "Odisha"
                && std::find(a.unknown_words.begin(), a.unknown_words.end(), "odisha") == a.unknown_words.end() && find(a, "money") && find(a, "people"),
            dump(a));
    const br::Brief b2 = br::read("Bhubaneswar, Odisha", vp, w);
    h.check("Z3_a_town_said_with_the_place_is_kept_in_the_words_said", b2.place.name == "Odisha" && b2.place.said == "Bhubaneswar, Odisha", b2.place.said);
    const br::Brief c = br::read("a house in Tamil Nadu with 2 bedrooms", vp, w);
    h.check("Z4_a_place_of_several_words_is_read_whole", c.place.name == "Tamil Nadu" && c.place.in == "India", c.place.name);
    const std::string exact = "House for 4 people, budget 30 lakh, plot 60 by 30 feet, 1 kitchen, 1 hall, 3 bedrooms, separate toilet, store beside kitchen";
    const br::Brief d = br::read(exact, vp, w);
    const nexa::knowledge::BriefRead dr = br::briefRead(exact, vp, w);
    h.check("Z5_no_place_said_none_is_assumed", d.place.empty() && dr.place.empty(), d.place.name);
    std::string said; for (const auto& l : br::lines(a, vp)) said += l + " | ";
    const nexa::knowledge::BriefRead ar = br::briefRead("House for 4 people in Bhubaneswar, Odisha, budget 30 lakh", vp, w);
    h.check("Z6_the_reply_says_where_and_the_typed_record_keeps_it_with_its_source",
            said.find(vp.word("built_in") + " Odisha, India") != std::string::npos && ar.place.name == "Odisha" && ar.place.in == "India"
                && ar.place.source.find("National Informatics Centre") != std::string::npos && ar.anything(), said);
    h.check("Z7_a_documents_jurisdiction_is_read_from_its_own_notes",
            pl::jurisdictionOf({"UK Government (DCLG), for use in England", "jurisdiction: England"}) == "England" && pl::jurisdictionOf({"jurisdiction: none"}).empty());
    const pl::Applicability uk = pl::applies("England", "Odisha", "India"), home = pl::applies("England", "England", "United Kingdom");
    const pl::Applicability model = pl::applies("India (a model for state bye-laws)", "Odisha", "India"), nowhere = pl::applies("Odisha", "", "");
    const pl::Applicability state = pl::applies("Odisha", "Odisha", "India"), other = pl::applies("Odisha", "Kerala", "India");
    h.check("Z8_a_source_applies_only_where_it_is_the_rule_a_model_is_reference_and_nothing_applies_where_nothing_is_said",
            uk.fit == pl::Fit::NotHere && home.fit == pl::Fit::Applies && model.fit == pl::Fit::Reference && nowhere.fit == pl::Fit::Unknown
                && state.fit == pl::Fit::Applies && other.fit == pl::Fit::NotHere && other.why.find("not of Kerala") != std::string::npos,
            uk.why + " | " + model.why + " | " + nowhere.why);
  }
  return h.finish(result);
}
