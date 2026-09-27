// N7R.2: bounded relation completion, on the diagnostic run's real answer (tests/fixtures/relations). The "model" here is
// a lambda that answers the bounded questions; what is under test is the question NEXA asks, the enumeration it
// permits, and what it does with each kind of answer.
//
// The owner's exit gate: valid completion · invalid endpoint rejection · inverse normalisation · contradiction
// rejection · honest unresolved output. Plus the rules: no free-form ids, no new parts, one attempt then at most one
// repair, the original answer preserved, provenance on every accepted relation, unknown allowed, attached_to and
// intersects never silently converted.
#include <algorithm>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/relation_completion.hpp"

using namespace nexa::knowledge;
using nexa::application::BoundedRelationRequest;
using nexa::application::RelationCompletionReport;
using nexa::foundation::Json;

namespace {

std::vector<PhysicalRelation> rawB2(const std::string& path) {
  std::ifstream in(path); Json rec = Json::parse(in);
  Json body = Json::parse(rec.at("raw").get<std::string>());
  Json content = Json::parse(body["choices"][0]["message"]["content"].get<std::string>());
  std::vector<PhysicalRelation> out;
  for (const auto& x : content["relationships"]) { PhysicalRelation r; r.from = x.value("from", ""); r.to = x.value("to", ""); if (auto t = relationFrom(x.value("type", ""))) r.type = *t; out.push_back(r); }
  return out;
}
PhysicalGraph diagnostic(const std::string& dir) {
  std::ifstream in(dir + "/7b-home-diag-understanding.json"); PhysicalGraph g; fromJson(Json::parse(in), g);
  g.relationships = rawB2(dir + "/7b-home-diag-b2-response.json");   // the model's own 27, before any derivation
  return g;
}
bool hasEdge(const PhysicalGraph& g, const char* from, RelationType t, const char* to) {
  return std::any_of(g.relationships.begin(), g.relationships.end(), [&](const PhysicalRelation& r) { return r.from == from && r.to == to && r.type == t; });
}
std::string join(const std::vector<std::string>& v) { std::string s; for (const auto& x : v) { if (!s.empty()) s += ","; s += x; } return s; }
/** The outcome record for a subject, or an empty object: a missing record must fail a check, never crash the suite. */
Json recordFor(const RelationCompletionReport& rep, const std::string& subject) {
  for (const auto& o : rep.outcomes) if (o.value("subject", "") == subject) return o;
  return Json::object();
}
std::string firstProblemOf(const Json& record) {
  if (!record.contains("attempts") || record["attempts"].empty()) return "(no record for this subject)";
  const Json& a = record["attempts"][0];
  if (!a.contains("problems") || a["problems"].empty()) return "";
  return a["problems"][0].get<std::string>();
}

/** A scripted answerer: per subject, the answers in order; records every request it saw. */
struct Answerer {
  std::map<std::string, std::vector<Json>> script;
  std::vector<BoundedRelationRequest> seen;
  std::optional<Json> operator()(const BoundedRelationRequest& r) {
    seen.push_back(r);
    auto it = script.find(r.question.subject);
    if (it == script.end() || it->second.empty()) return std::nullopt;
    Json a = it->second.front(); it->second.erase(it->second.begin());
    return a;
  }
};

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "relation-completion-result.json";
  const std::string dir = argc > 2 ? argv[2] : "qa/tests/fixtures/relations";

  // ---- the questions themselves: enumerations from the accepted graph, no free-form ids, unknown allowed, no example
  {
    PhysicalGraph g = diagnostic(dir);
    const auto qs = openRelationQuestions(g);
    const RelationQuestion* doors = nullptr; const RelationQuestion* first = nullptr;
    for (const auto& q : qs) { if (q.subject == "doors") doors = &q; if (q.subject == "first_floor" && q.kind == RelationQuestion::Kind::LoadPath) first = &q; }
    const auto hq = nexa::application::composeRelationQuestion(g, *doors);
    const auto lq = nexa::application::composeRelationQuestion(g, *first);
    const Json hostEnum = hq.schema["properties"]["host"]["enum"], relEnum = hq.schema["properties"]["relation"]["enum"], chainEnum = lq.schema["properties"]["chain"]["items"]["enum"];
    bool hostsBounded = hostEnum == Json::array({"walls_2", "unknown"}) && relEnum == Json::array({"opens_through", "mounted_on", "unknown"});
    bool chainBounded = std::find(chainEnum.begin(), chainEnum.end(), Json("unknown")) != chainEnum.end() && std::find(chainEnum.begin(), chainEnum.end(), Json("first_floor")) == chainEnum.end()
                        && std::find(chainEnum.begin(), chainEnum.end(), Json("foundation_2")) == chainEnum.end() && std::find(chainEnum.begin(), chainEnum.end(), Json("floors_2")) != chainEnum.end();
    h.check("Q1_the_hosting_question_offers_only_the_wall_the_doors_touch_and_unknown", doors && hostsBounded, hostEnum.dump());
    h.check("Q1_the_load_path_question_offers_the_intermediates_and_unknown_never_the_source_or_the_bottom", first && chainBounded && lq.schema["properties"]["chain"]["maxItems"] == static_cast<int>(first->allowed_ids.size()), chainEnum.dump());
    // domain-neutral: the instruction carries no kind of thing and no building word
    std::string both = hq.instruction + " " + lq.instruction; for (auto& c : both) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    bool neutral = true; for (const char* w : {"door", "window", "wall", "stair", "floor", "roof", "house", "home", "building", "foundation"}) if (both.find(w) != std::string::npos) neutral = false;
    h.check("Q1_the_instructions_name_no_kind_of_thing_and_carry_no_building_example", neutral, both);
  }

  // ---- C1: valid completion, with provenance, preserving the original answer
  {
    PhysicalGraph g = diagnostic(dir); const std::size_t before = g.relationships.size();
    Answerer a; a.script["doors"] = {Json{{"host", "walls_2"}, {"relation", "opens_through"}}}; a.script["windows"] = {Json{{"host", "walls_2"}, {"relation", "opens_through"}}};
    a.script["first_floor"] = {Json{{"chain", Json::array({"floors_2", "structural_frame_2"})}}};
    a.script["ground_floor"] = {Json{{"chain", Json::array({"floors_2", "structural_frame_2"})}}};
    const auto rep = nexa::application::completeRelations(g, std::ref(a));
    const bool doorsHosted = hostsOf(g, "doors") == std::vector<std::string>{"walls_2"} && hostsOf(g, "windows") == std::vector<std::string>{"walls_2"};
    const auto chain = supportChain(g, "first_floor");
    bool provenance = true; std::size_t stamped = 0;
    for (const auto& r : g.relationships) if (r.source.rfind("bounded relation completion", 0) == 0) { ++stamped; if (r.provenance != Provenance::ModelInferred || r.note.empty()) provenance = false; }
    h.check("C1_doors_and_windows_are_hosted_by_the_models_own_bounded_answer", doorsHosted && rep.accepted >= 2, join(hostsOf(g, "doors")));
    h.check("C1_the_first_floor_now_reaches_the_foundation_through_the_chain_the_model_gave", chain.reaches("foundation_2") && chain.path == std::vector<std::string>{"first_floor", "floors_2", "structural_frame_2", "foundation_2"}, join(chain.path));
    h.check("C1_every_accepted_relation_carries_its_provenance_and_the_question_that_produced_it", stamped >= 4 && provenance, std::to_string(stamped) + " stamped");
    h.check("C1_the_original_answer_is_preserved_intersects_stays_and_nothing_was_removed",
            g.relationships.size() >= before && hasEdge(g, "doors", RelationType::Intersects, "walls_2") && hasEdge(g, "windows", RelationType::Intersects, "walls_2") && hasEdge(g, "entrance", RelationType::AttachedTo, "walls_2"),
            std::to_string(before) + " -> " + std::to_string(g.relationships.size()));
    h.check("C1_one_attempt_each_when_the_first_answer_is_accepted", rep.repaired == 0 && a.seen.size() == static_cast<std::size_t>(rep.asked), std::to_string(a.seen.size()) + " requests for " + std::to_string(rep.asked) + " questions");
  }

  // ---- C2: an invalid endpoint is rejected and named; one repair; then accepted
  {
    PhysicalGraph g = diagnostic(dir);
    Answerer a; a.script["doors"] = {Json{{"host", "attic"}, {"relation", "opens_through"}}, Json{{"host", "walls_2"}, {"relation", "opens_through"}}};
    const auto rep = nexa::application::completeRelations(g, std::ref(a));
    const BoundedRelationRequest* second = nullptr; for (const auto& r : a.seen) if (r.question.subject == "doors" && r.attempt == 2) second = &r;
    h.check("C2_an_id_outside_the_enumeration_is_refused_the_repair_names_it_and_the_second_answer_is_accepted",
            hostsOf(g, "doors") == std::vector<std::string>{"walls_2"} && rep.repaired == 1 && second && second->user_message.find("'attic' is not one of the parts") != std::string::npos
            && !hasEdge(g, "doors", RelationType::OpensThrough, "attic"),
            second ? second->user_message.substr(0, 160) : "no second attempt");
  }

  // ---- C3: inverse normalisation - an inverted word is refused, never flipped; a swapped chain direction is by construction
  {
    PhysicalGraph g = diagnostic(dir);
    Answerer a; a.script["doors"] = {Json{{"host", "walls_2"}, {"relation", "hosts"}}, Json{{"host", "walls_2"}, {"relation", "hosted_by"}}};
    const auto rep = nexa::application::completeRelations(g, std::ref(a));
    const Json doorsRecord = recordFor(rep, "doors");
    const std::string firstProblem = firstProblemOf(doorsRecord);
    h.check("C3_hosts_is_inverted_for_an_aperture_and_is_refused_not_flipped_then_hosted_by_lands_as_opens_through",
            firstProblem.find("inverted") != std::string::npos && hostsOf(g, "doors") == std::vector<std::string>{"walls_2"} && !hasEdge(g, "walls_2", RelationType::OpensThrough, "doors"),
            firstProblem);
  }

  // ---- C4: a chain that contradicts what the answer already says is refused whole; the repair may then be accepted
  {
    PhysicalGraph g = diagnostic(dir);
    PhysicalRelation stated; stated.from = "first_floor"; stated.to = "floors_2"; stated.type = RelationType::Supports; g.relationships.push_back(stated);   // the answer says the first floor carries the floors
    Answerer a; a.script["first_floor"] = {Json{{"chain", Json::array({"floors_2"})}}, Json{{"chain", Json::array({"structural_frame_2"})}}};
    const auto rep = nexa::application::completeRelations(g, std::ref(a));
    const Json rec = recordFor(rep, "first_floor");
    const std::string firstProblem = firstProblemOf(rec);
    h.check("C4_a_chain_that_would_contradict_a_stated_relation_is_refused_whole_and_the_stated_relation_survives",
            firstProblem.find("contradicts") != std::string::npos && hasEdge(g, "first_floor", RelationType::Supports, "floors_2") && !hasEdge(g, "floors_2", RelationType::Supports, "first_floor"),
            firstProblem);
    h.check("C4_the_repaired_chain_through_the_frame_is_accepted", hasEdge(g, "structural_frame_2", RelationType::Supports, "first_floor") && supportChain(g, "first_floor").reaches("foundation_2") && rep.repaired >= 1);
  }

  // ---- C5: honest unresolved output - unknown, mounted_on, and a model that gives no answer
  {
    PhysicalGraph g = diagnostic(dir); const std::size_t before = g.relationships.size();
    Answerer a; a.script["doors"] = {Json{{"host", "unknown"}, {"relation", "unknown"}}}; a.script["windows"] = {Json{{"host", "walls_2"}, {"relation", "mounted_on"}}};
    // first_floor, ground_floor, basement, attic: no script -> the model gives no answer
    const auto rep = nexa::application::completeRelations(g, std::ref(a));
    bool doorsOpen = hostsOf(g, "doors").empty(), windowsOpen = hostsOf(g, "windows").empty();
    bool windowsMounted = hasEdge(g, "windows", RelationType::AttachedTo, "walls_2");
    int openNotes = 0; for (const auto& u : g.uncertainties) if (u.rfind("open question", 0) == 0) ++openNotes;
    h.check("C5_unknown_leaves_the_hosting_open_mounted_on_adds_an_attachment_and_still_leaves_it_open", doorsOpen && windowsOpen && windowsMounted && rep.unresolved >= 2, std::to_string(rep.unresolved) + " unresolved");
    h.check("C5_a_model_that_gives_no_answer_leaves_the_question_open_and_says_so", rep.unanswered >= 1 && openNotes >= 3 && !supportChain(g, "first_floor").reaches("foundation_2"), std::to_string(openNotes) + " open notes");
    h.check("C5_nothing_is_ever_converted_the_intersects_edges_are_untouched_and_no_part_was_added",
            hasEdge(g, "doors", RelationType::Intersects, "walls_2") && g.parts.size() == diagnostic(dir).parts.size() && g.relationships.size() == before + 1);
  }

  // ---- controls
  h.control("F_with_no_open_question_nothing_is_asked", [&] {
    PhysicalGraph g; PhysicalPart p; p.id = "a"; p.name = "a"; g.parts.push_back(p); int calls = 0;
    const auto rep = nexa::application::completeRelations(g, [&](const BoundedRelationRequest&) { ++calls; return std::optional<Json>(Json::object()); });
    return calls == 0 && rep.asked == 0; }());
  h.control("F_an_answer_naming_a_part_not_in_the_graph_never_enters_it", [&] {
    PhysicalGraph g = diagnostic(dir); Answerer a; a.script["doors"] = {Json{{"host", "portcullis"}, {"relation", "opens_through"}}, Json{{"host", "portcullis"}, {"relation", "opens_through"}}};
    nexa::application::completeRelations(g, std::ref(a));
    return !g.part("portcullis") && hostsOf(g, "doors").empty(); }());
  return h.finish(result);
}
