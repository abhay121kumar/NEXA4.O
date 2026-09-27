// N7R.1: relation semantics. Every fixture here is a REAL model answer, copied unaltered from its evidence folder:
//   7b-home-diag-b2-response.json     the diagnostic run of 2026-09-13 22:02, pass B2, 27 relations as the 7B wrote them
//   7b-home-run{1,2,3}-b2-response.json  the three N7 baseline runs, pass B2
//   7b-home-diag-understanding.json   the diagnostic's saved understanding, for parts and roles
//   3b-home-understanding.json        the 3B's saved understanding of 2026-09-12
//
// What the tests hold, in the owner's words for N7R.1:
//   direction documented once · model wording cannot change graph meaning · no evaluator names in product code ·
//   existing valid relations remain unchanged · contradictory inverse pairs are rejected · the existing response's
//   foundation/frame/floor chain is interpreted consistently, without inventing structural members.
#include <algorithm>
#include <fstream>
#include <set>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/knowledge/relations.hpp"

using namespace nexa::knowledge;
using nexa::foundation::Json;

namespace {

/** The relationships exactly as the model wrote them in a saved B2 response, plus the words it used. */
struct RawB2 { std::vector<PhysicalRelation> relations; std::vector<std::string> words; };
RawB2 rawB2(const std::string& path) {
  std::ifstream in(path); Json rec = Json::parse(in);
  Json body = Json::parse(rec.at("raw").get<std::string>());
  Json content = Json::parse(body["choices"][0]["message"]["content"].get<std::string>());
  RawB2 out;
  for (const auto& x : content["relationships"]) {
    PhysicalRelation r; r.from = x.value("from", ""); r.to = x.value("to", "");
    if (auto t = relationFrom(x.value("type", ""))) r.type = *t;
    out.relations.push_back(r); out.words.push_back(x.value("type", ""));
  }
  return out;
}
PhysicalGraph understanding(const std::string& path) {
  std::ifstream in(path); PhysicalGraph g; fromJson(Json::parse(in), g); return g;
}
bool sameEdges(const std::vector<PhysicalRelation>& a, const std::vector<PhysicalRelation>& b) {
  if (a.size() != b.size()) return false;
  for (std::size_t i = 0; i < a.size(); ++i) if (a[i].from != b[i].from || a[i].to != b[i].to || a[i].type != b[i].type) return false;
  return true;
}
PhysicalRelation rel(const char* from, RelationType t, const char* to) { PhysicalRelation r; r.from = from; r.to = to; r.type = t; return r; }
std::string join(const std::vector<std::string>& v) { std::string s; for (const auto& x : v) { if (!s.empty()) s += ","; s += x; } return s; }

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "relations-result.json";
  const std::string dir = argc > 2 ? argv[2] : "qa/tests/fixtures/relations";

  // ---- R1/R2: one table, one direction
  {
    const auto names = storedRelationNames();
    std::set<std::string> unique(names.begin(), names.end());
    bool roundTrip = true;
    for (const auto& n : names) { auto t = relationFrom(n); if (!t || std::string(name(*t)) != n || std::string(specOf(*t).stored) != n) roundTrip = false; }
    bool everyAliasLands = true, storedSelfMap = true;
    for (const auto& a : relationAliases()) { if (!specNamed(specOf(a.type).stored)) everyAliasLands = false; }
    for (const auto& n : names) { auto c = canonicalRelation(n); if (!c || std::string(specOf(c->first).stored) != n || c->second) storedSelfMap = false; }
    // Seventeen since realized_by was added: a spatial region is realised by a structural part. It is the predicate
    // that stops a storey being treated as a load-bearing thing, which is what asking "what supports level_1" did.
    h.check("R1_seventeen_stored_names_each_round_trip_and_alias_to_themselves_without_a_swap",
            names.size() == 17 && unique.size() == 17 && roundTrip && everyAliasLands && storedSelfMap, std::to_string(names.size()));
    h.check("R1b_realized_by_separates_a_spatial_region_from_the_structure_that_carries_it",
            std::string(specOf(RelationType::RealizedBy).subject_role) == "spatial region"
            && std::string(specOf(RelationType::RealizedBy).object_role) == "structural assembly"
            && specOf(RelationType::RealizedBy).one_way && !specOf(RelationType::RealizedBy).symmetric);
    h.check("R2_direction_is_documented_once_supporter_first_opening_first",
            std::string(specOf(RelationType::Supports).subject_role) == "supporter" && std::string(specOf(RelationType::Supports).object_role) == "supported"
            && std::string(specOf(RelationType::OpensThrough).subject_role) == "opening" && std::string(specOf(RelationType::OpensThrough).object_role) == "host"
            && specOf(RelationType::Supports).one_way && specOf(RelationType::OpensThrough).one_way && specOf(RelationType::AttachedTo).symmetric && specOf(RelationType::Intersects).symmetric);
  }

  // ---- R3: wording cannot change meaning - inverse words land on the same stored edge
  {
    std::vector<PhysicalRelation> rs = {rel("first_floor", RelationType::Supports, "walls_2"), rel("walls_2", RelationType::OpensThrough, "doors"),
                                        rel("first_floor", RelationType::Supports, "walls_2"), rel("walls_2", RelationType::AttachedTo, "roof_2")};
    const std::vector<std::string> words = {"supported_by", "hosts", "rests_on", "mounted_on"};
    const auto rep = normalizeRelations(rs, words);
    bool a = rs.size() == 3 && rs[0].type == RelationType::Supports && rs[0].from == "walls_2" && rs[0].to == "first_floor";   // supported_by swapped
    bool b = rs[1].type == RelationType::OpensThrough && rs[1].from == "doors" && rs[1].to == "walls_2";                        // hosts swapped
    bool c = rs[2].type == RelationType::AttachedTo && rs[2].from == "walls_2" && rs[2].to == "roof_2";                        // symmetric: mapped, not swapped
    // four words were mapped (mounted_on -> attached_to counts: the word changed even though the edge is symmetric), one edge was said twice
    h.check("R3_supported_by_and_hosts_land_on_the_stored_edge_with_the_stored_direction", a && b && c && rep.aliased.size() == 4 && rep.duplicates.size() == 1,
            join(rep.aliased) + " | dup=" + join(rep.duplicates));
    std::vector<PhysicalRelation> odd = {rel("a", RelationType::AttachedTo, "b")};
    const auto rep2 = normalizeRelations(odd, {"is_somehow_near"});
    h.check("R3_an_unknown_word_is_dropped_and_named_never_guessed", odd.empty() && rep2.unknown_words.size() == 1 && rep2.unknown_words[0].find("dropped rather than guessed") != std::string::npos);
  }

  // ---- R4: existing valid relations remain unchanged - the diagnostic's 27, byte for byte
  const auto diag = rawB2(dir + "/7b-home-diag-b2-response.json");
  {
    auto rs = diag.relations; const auto rep = normalizeRelations(rs, diag.words);
    h.check("R4_the_diagnostics_27_stored_relations_come_out_identical_and_in_order", diag.relations.size() == 27 && sameEdges(rs, diag.relations) && rep.clean() && rep.unchanged == 27,
            "kept=" + std::to_string(rs.size()) + " aliased=" + std::to_string(rep.aliased.size()) + " contradictions=" + std::to_string(rep.contradictions.size()));
    auto twice = rs; normalizeRelations(twice);
    h.check("R4_normalising_twice_changes_nothing", sameEdges(twice, rs));
  }

  // ---- R5/R6: contradictory inverse pairs are rejected as a pair, and named
  {
    auto rs = diag.relations; rs.push_back(rel("walls_2", RelationType::Supports, "structural_frame_2"));   // the frame is already said to support the walls
    const auto rep = normalizeRelations(rs);
    bool frameWallGone = std::none_of(rs.begin(), rs.end(), [](const PhysicalRelation& r) { return r.type == RelationType::Supports && ((r.from == "structural_frame_2" && r.to == "walls_2") || (r.from == "walls_2" && r.to == "structural_frame_2")); });
    h.check("R5_supports_stated_both_ways_rejects_both_and_says_why", rs.size() == 26 && frameWallGone && rep.contradictions.size() == 1 && rep.rejected.size() == 2
            && rep.contradictions[0].find("one-way") != std::string::npos, join(rep.contradictions));
    auto rs2 = diag.relations; rs2.push_back(rel("roof_2", RelationType::Below, "walls_2"));   // roof_2 above walls_2 is already stated
    const auto rep2 = normalizeRelations(rs2);
    h.check("R6_above_and_below_between_the_same_two_parts_is_the_same_contradiction", rs2.size() == 26 && rep2.contradictions.size() == 1, join(rep2.contradictions));
    auto rs3 = diag.relations; rs3.push_back(rel("walls_2", RelationType::Below, "roof_2"));   // the same edge said the other way round
    const auto rep3 = normalizeRelations(rs3);
    h.check("R6_walls_below_roof_is_roof_above_walls_said_again_a_duplicate_not_a_contradiction", rs3.size() == 27 && rep3.duplicates.size() == 1 && rep3.contradictions.empty());
    std::vector<PhysicalRelation> sym = {rel("a", RelationType::AttachedTo, "b"), rel("b", RelationType::AttachedTo, "a")};
    const auto rep4 = normalizeRelations(sym);
    h.check("R6_a_symmetric_relation_said_both_ways_is_one_edge", sym.size() == 1 && rep4.duplicates.size() == 1 && rep4.contradictions.empty());
  }

  // ---- R7: the three baseline answers - kept whole, self-relations left for the validator, nothing invented
  for (int k = 1; k <= 3; ++k) {
    const auto run = rawB2(dir + "/7b-home-run" + std::to_string(k) + "-b2-response.json");
    auto rs = run.relations; const auto rep = normalizeRelations(rs, run.words);
    const std::size_t selfEdges = std::count_if(run.relations.begin(), run.relations.end(), [](const PhysicalRelation& r) { return r.from == r.to; });
    h.check("R7_baseline_run" + std::to_string(k) + "_keeps_every_stored_relation_and_rejects_no_contradiction", rs.size() == run.relations.size() && rep.contradictions.empty() && rep.aliased.empty(),
            "n=" + std::to_string(run.relations.size()) + " self=" + std::to_string(selfEdges));
  }

  // ---- R8: the foundation/frame/floor chain, interpreted consistently, without inventing a member
  {
    PhysicalGraph g = understanding(dir + "/7b-home-diag-understanding.json"); g.relationships = diag.relations;
    const auto fromFloors = supportChain(g, "floors_2");
    const auto fromFirst = supportChain(g, "first_floor");
    std::set<std::string> ids; for (const auto& p : g.parts) ids.insert(p.id);
    bool onlyRealParts = std::all_of(fromFloors.path.begin(), fromFloors.path.end(), [&](const std::string& x) { return ids.count(x) > 0; });
    h.check("R8_from_the_floors_the_chain_is_floors_frame_foundation_and_stops_at_the_foundation",
            fromFloors.path == std::vector<std::string>{"floors_2", "structural_frame_2", "foundation_2"} && fromFloors.frontier == std::vector<std::string>{"foundation_2"} && fromFloors.reaches("foundation_2") && onlyRealParts,
            join(fromFloors.path) + " | frontier " + join(fromFloors.frontier));
    h.check("R8_from_the_first_floor_the_chain_honestly_stops_at_the_first_floor_itself",
            fromFirst.path == std::vector<std::string>{"first_floor"} && fromFirst.frontier == std::vector<std::string>{"first_floor"} && !fromFirst.reaches("foundation_2"),
            join(fromFirst.path));
    const auto run1 = rawB2(dir + "/7b-home-run1-b2-response.json");
    PhysicalGraph g1; for (const auto& r : run1.relations) { for (const char* id : {r.from.c_str(), r.to.c_str()}) if (!g1.part(id)) { PhysicalPart p; p.id = id; p.name = id; g1.parts.push_back(p); } }
    g1.relationships = run1.relations;
    const auto chain1 = supportChain(g1, "first_floor");
    h.check("R8_baseline_run1_chain_is_first_floor_then_joists_and_stops_there_no_member_invented",
            chain1.path == std::vector<std::string>{"first_floor", "floor_joists"} && chain1.frontier == std::vector<std::string>{"floor_joists"} && !chain1.reaches("foundation_2"),
            join(chain1.path));
  }

  // ---- R9: hosting is read from the stored form, and touching is not hosting
  {
    PhysicalGraph g = understanding(dir + "/7b-home-diag-understanding.json"); g.relationships = diag.relations;
    h.check("R9_doors_and_windows_have_no_host_in_the_raw_answer_intersects_is_not_hosting", hostsOf(g, "doors").empty() && hostsOf(g, "windows").empty());
    h.check("R9_entrance_is_hosted_by_what_the_model_actually_said_odd_as_it_is", hostsOf(g, "entrance") == std::vector<std::string>{"ground_floor"});
    const auto questions = openRelationQuestions(g);
    const RelationQuestion* doors = nullptr; const RelationQuestion* windows = nullptr; const RelationQuestion* first = nullptr; const RelationQuestion* entrance = nullptr;
    for (const auto& q : questions) {
      if (q.kind == RelationQuestion::Kind::Hosting && q.subject == "doors") doors = &q;
      if (q.kind == RelationQuestion::Kind::Hosting && q.subject == "windows") windows = &q;
      if (q.kind == RelationQuestion::Kind::Hosting && q.subject == "entrance") entrance = &q;
      if (q.kind == RelationQuestion::Kind::LoadPath && q.subject == "first_floor") first = &q;
    }
    h.check("R9_the_open_hosting_questions_offer_exactly_the_wall_the_openings_touch", doors && windows && !entrance
            && doors->allowed_ids == std::vector<std::string>{"walls_2"} && windows->allowed_ids == std::vector<std::string>{"walls_2"},
            doors ? join(doors->allowed_ids) : "no doors question");
    bool intermediates = first && std::count(first->allowed_ids.begin(), first->allowed_ids.end(), "floors_2") && std::count(first->allowed_ids.begin(), first->allowed_ids.end(), "structural_frame_2")
                         && std::count(first->allowed_ids.begin(), first->allowed_ids.end(), "walls_2") && !std::count(first->allowed_ids.begin(), first->allowed_ids.end(), "first_floor")
                         && !std::count(first->allowed_ids.begin(), first->allowed_ids.end(), "foundation_2");
    h.check("R9_the_open_load_path_question_runs_from_the_first_floor_to_the_foundation_through_ids_the_answer_has", first && first->required_destination == "foundation_2" && intermediates,
            first ? join(first->allowed_ids) : "no load-path question");
  }

  // ---- R9b: an answer that states no load chain at all has no bottom, so no load-path question is invented
  {
    PhysicalGraph g; for (const char* id : {"walls", "front_door", "first_floor", "ground_floor"}) { PhysicalPart p; p.id = id; p.name = id; g.parts.push_back(p); }
    for (auto& p : g.parts) { if (p.id == "front_door") p.role = PartRole::Opening; if (p.id == "walls") p.role = PartRole::StructuralElement; if (p.id.find("floor") != std::string::npos) p.role = PartRole::Level; }
    g.relationships = {rel("front_door", RelationType::AttachedTo, "walls"), rel("first_floor", RelationType::Above, "ground_floor")};
    const auto qs = openRelationQuestions(g);
    // No load-path question, and the door's hosting IS asked. The two storeys also raise realisation questions (which
    // thing is each one's floor) - those are independent of load and are meant to be here; the old "only hosting"
    // assertion was broader than this check's name and would have forbidden them.
    bool loadPathAsked = false, hostingAsked = false;
    for (const auto& q : qs) { if (q.kind == RelationQuestion::Kind::LoadPath) loadPathAsked = true; if (q.kind == RelationQuestion::Kind::Hosting && q.subject == "front_door") hostingAsked = true; }
    h.check("R9b_with_no_supports_edge_there_is_no_bottom_and_no_load_path_question_is_invented", !loadPathAsked && hostingAsked, std::to_string(qs.size()) + " questions");
  }

  // ---- R9c: a stray relation that makes a level carry something must not make it the bottom of the structure
  {
    PhysicalGraph g = understanding(dir + "/7b-home-diag-understanding.json"); g.relationships = diag.relations;
    g.relationships.push_back(rel("first_floor", RelationType::Supports, "floors_2"));
    const auto qs = openRelationQuestions(g);
    const RelationQuestion* first = nullptr; for (const auto& q : qs) if (q.kind == RelationQuestion::Kind::LoadPath && q.subject == "first_floor") first = &q;
    h.check("R9c_the_bottom_is_what_carries_the_most_so_the_foundation_stays_the_bottom_and_the_first_floor_is_still_asked_about",
            first && first->required_destination == "foundation_2", first ? first->required_destination : "no question for first_floor");
  }

  // ---- R10: the 3B's answer of 2026-09-12: symmetric duplicates collapse, nothing else moves
  {
    PhysicalGraph g3 = understanding(dir + "/3b-home-understanding.json");
    const std::size_t before = g3.relationships.size();
    const auto rep = normalizeRelations(g3.relationships);
    bool connectsOnce = std::count_if(g3.relationships.begin(), g3.relationships.end(), [](const PhysicalRelation& r) { return r.type == RelationType::Connects; }) == 1;
    h.check("R10_the_3b_answers_connects_said_both_ways_becomes_one_edge_and_nothing_else_changes", before == 9 && g3.relationships.size() == 8 && connectsOnce && rep.contradictions.empty() && rep.aliased.empty(),
            "before=" + std::to_string(before) + " after=" + std::to_string(g3.relationships.size()));
  }

  // ---- controls
  h.control("F_a_word_no_alias_covers_is_never_mapped", !canonicalRelation("teleports_into").has_value());
  h.control("F_a_one_way_pair_is_never_kept", [] { std::vector<PhysicalRelation> rs = {rel("a", RelationType::Contains, "b"), rel("b", RelationType::Contains, "a")}; normalizeRelations(rs); return rs.empty(); }());
  h.control("F_no_evaluator_criterion_name_appears_in_the_vocabulary", [] {
    for (const auto& s : relationSpecs()) { std::string m = s.meaning; if (m.find("relation_") != std::string::npos || m.find("criterion") != std::string::npos || m.find("evaluator") != std::string::npos) return false; }
    return true; }());
  return h.finish(result);
}
