// The owner's run of 2026-10-20 07:17 ("create two floors house"), frozen as it came from the model: one part "Floors"
// with the role level for the two floors asked for, and Windows and Doors mounted in the Walls yet asked "Is it in
// the Walls?". The two derivations that repair it (derivations.hpp rules 0e and 1b), on the frozen answer and on the
// cases they must leave alone.
//
//   argv[1] result json      argv[2] qa/tests/fixtures/owner-20261020-two-floors/understanding.json
#include <algorithm>
#include <filesystem>
#include <set>
#include <string>

#include "../support/harness.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/derivations.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/open_questions.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/creation/standard_providers.hpp"

using namespace nexa::knowledge;
using nexa::application::NexaApplication;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::UnderstandingResult;
using nexa::application::WorldPlanningService;

namespace {
std::vector<std::string> levelNames(const PhysicalGraph& g) { std::vector<std::string> v; for (const auto& p : g.parts) if (p.role == PartRole::Level) v.push_back(p.name); return v; }
bool has(const std::string& s, const char* what) { return s.find(what) != std::string::npos; }
bool hosted(const PhysicalGraph& g, const std::string& opening, const std::string& host) {
  for (const auto& r : g.relationships) if (r.type == RelationType::OpensThrough && r.from == opening && r.to == host) return true;
  return false;
}
PhysicalPart part(const std::string& id, const std::string& name, PartRole role, const std::string& parent = {}) {
  PhysicalPart p; p.id = id; p.name = name; p.role = role; p.parent = parent; p.system = "s"; return p;
}
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "derivation-result.json";
  if (argc < 3) { h.check("fixture_given", false, "argv[2] must be the frozen understanding"); return h.finish(result); }
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  NexaApplication app(nullptr);
  UnderstandingResult u; const bool loaded = app.load(argv[2], u);
  h.check("F0_the_owners_answer_loads_as_it_came_from_the_model", loaded && levelNames(u.validated.graph) == std::vector<std::string>{"Floors"}
          && u.validated.graph.part("windows") && u.validated.graph.part("windows")->parent == "walls_2" && !hosted(u.validated.graph, "windows", "walls_2"));
  if (!loaded) return h.finish(result);

  // ---- F1: the two derivations on the frozen answer
  { PhysicalGraph g = u.validated.graph;
    const int changed = nexa::application::deriveFromRoles(g);
    const auto names = levelNames(g);
    h.check("F1_the_one_part_Floors_becomes_the_two_floors_asked_for", changed > 0 && names.size() == 2 && names[0] == "Ground Floor" && names[1] == "First Floor"
            && g.part("floors_2") && g.part("floors_2")->name == "Ground Floor" && g.part("first_floor") && g.part("first_floor")->provenance == Provenance::Derived,
            std::to_string(names.size()) + " levels: " + (names.empty() ? "" : names[0]));
    h.check("F1_what_the_answer_put_on_the_floors_stays_on_the_ground_floor", g.part("kitchen") && g.part("kitchen")->parent == "floors_2" && g.part("bedrooms") && g.part("bedrooms")->parent == "floors_2");
    bool above = false; for (const auto& r : g.relationships) if (r.type == RelationType::Above && r.from == "first_floor" && r.to == "floors_2") above = true;
    h.check("F1_the_first_floor_stands_above_the_ground_floor", above);
    h.check("F1_the_windows_and_doors_open_through_the_walls_the_answer_put_them_in", hosted(g, "windows", "walls_2") && hosted(g, "doors", "walls_2"));
    bool said = false; for (const auto& n : g.uncertainties) if (has(n, "one part 'Floors' for the 2 floors you asked for") && has(n, "Ground Floor and First Floor")) said = true;
    h.check("F1_the_derivation_is_said_in_plain_words", said);
    h.check("F1_derived_twice_changes_nothing_more", nexa::application::deriveFromRoles(g) == 0 && levelNames(g).size() == 2);
    // which structural part realises a storey stays an open relation the provider's design settles, never a question
    // to the person; what must be gone is the hosting question the owner was asked
    { std::string whys; std::size_t hosting = 0;
      for (const auto& q : openRelationQuestions(g)) if (q.kind == RelationQuestion::Kind::Hosting) { ++hosting; whys += q.why + " | "; }
      h.check("F1_no_hosting_question_is_left", hosting == 0, whys); }
  }
  // ---- F2: through the planning service: built, admitted, two storeys, nothing asked
  { UnderstandingResult v = u;
    nexa::application::CompletionReport r; PlanOutcome o = service.planWithCompletion(v.validated, {}, {}, r, 1);
    const auto admitted = nexa::application::admitConstruction(v.validated, o);
    bool twoStoreys = false; for (const auto& p : o.gate.present) if (has(p, "2 storeys")) twoStoreys = true;
    h.check("F2_the_home_is_built_with_two_storeys_and_admitted", o.ok && o.gate.passed && admitted.accepted && twoStoreys, o.ok ? o.gate.toJson().dump() : o.detail);
    h.check("F2_no_question_is_asked_of_the_person", nexa::application::openQuestions(v.validated, o, admitted).empty());
    h.check("F2_the_floor_count_is_no_longer_missing", levelNames(v.validated.graph).size() == 2);
    // the owner's own question, after the fix: a true answer about the floors
    const auto a = nexa::application::amendUnderstanding(v.validated.graph, "i said two floors but you make 1 floor onyl why?");
    h.check("F2_asked_about_the_floors_NEXA_says_there_are_two", !a.applied && !a.answer.empty() && has(a.answer, "2") && has(a.answer, "Ground Floor") && has(a.answer, "First Floor"), a.answer + a.problem);
  }
  // ---- F3: what the rules must leave alone
  { PhysicalGraph g; g.source_prompt = "create two floors house";
    g.parts.push_back(part("floors", "Floors", PartRole::Level)); g.parts.back().count = 1; g.parts.back().count_stated = true;
    nexa::application::deriveFromRoles(g);
    h.check("F3_a_floor_part_whose_count_someone_stated_is_not_split", levelNames(g) == std::vector<std::string>{"Floors"});
    PhysicalGraph g2; g2.source_prompt = "create a house";
    g2.parts.push_back(part("floors", "Floors", PartRole::Level));
    nexa::application::deriveFromRoles(g2);
    h.check("F3_with_no_count_in_the_request_nothing_is_made", levelNames(g2) == std::vector<std::string>{"Floors"});
    PhysicalGraph g3; g3.source_prompt = "create two floors house";
    g3.parts.push_back(part("floors", "Floors", PartRole::Level)); g3.parts.push_back(part("first_floor", "First Floor", PartRole::Level));
    nexa::application::deriveFromRoles(g3);
    h.check("F3_with_two_floors_already_nothing_is_made", levelNames(g3).size() == 2 && levelNames(g3)[0] == "Floors");
    PhysicalGraph g4; g4.source_prompt = "create a car";
    g4.parts.push_back(part("body", "Body", PartRole::StructuralElement)); g4.parts.push_back(part("doors", "Doors", PartRole::Opening, "body"));
    nexa::application::deriveFromRoles(g4);
    h.check("F4_an_opening_in_a_solid_part_opens_through_it_whatever_the_thing_is", hosted(g4, "doors", "body"));
    PhysicalGraph g5; g5.source_prompt = "create two floors house";
    g5.parts.push_back(part("ground_floor", "Ground Floor", PartRole::Level)); g5.parts.push_back(part("first_floor", "First Floor", PartRole::Level));
    g5.parts.push_back(part("windows", "Windows", PartRole::Opening, "first_floor"));
    nexa::application::deriveFromRoles(g5);
    h.check("F4_an_opening_the_answer_put_in_a_storey_is_not_hosted_by_it", !hosted(g5, "windows", "first_floor") && g5.relationships.size() == 1);
    PhysicalGraph g6; g6.source_prompt = "create a house";
    g6.parts.push_back(part("floor_slabs", "Floor Slabs", PartRole::StructuralElement)); g6.parts.push_back(part("windows", "Windows", PartRole::Opening, "floor_slabs"));
    nexa::application::deriveFromRoles(g6);
    h.check("F4_an_opening_the_answer_put_in_the_floor_structure_is_not_hosted_by_it", !hosted(g6, "windows", "floor_slabs"));
    PhysicalGraph g7; g7.source_prompt = "create a house";
    g7.parts.push_back(part("walls", "Walls", PartRole::StructuralElement)); g7.parts.push_back(part("window", "Window", PartRole::Opening));
    PhysicalRelation at; at.from = "window"; at.to = "walls"; at.type = RelationType::AttachedTo; g7.relationships.push_back(at);
    nexa::application::deriveFromRoles(g7);
    h.check("F4_attachment_alone_is_still_not_rewritten_as_hosting_N7R1", !hosted(g7, "window", "walls"));
    // ---- F5 (2026-10-31, checkpoint I): an opening the answer put in a solid part, and said to open through rooms only,
    //      opens through that part; the rooms stay as said. One already through a solid part is left as it is.
    PhysicalGraph g8; g8.source_prompt = "create a house";
    g8.parts.push_back(part("wall", "Wall", PartRole::StructuralElement)); g8.parts.push_back(part("kitchen", "Kitchen", PartRole::Space));
    g8.parts.push_back(part("door", "Door", PartRole::Opening, "wall"));
    PhysicalRelation onto; onto.from = "door"; onto.to = "kitchen"; onto.type = RelationType::OpensThrough; g8.relationships.push_back(onto);
    nexa::application::deriveFromRoles(g8);
    h.check("F5_an_opening_in_the_wall_said_to_open_through_a_room_opens_through_the_wall", hosted(g8, "door", "wall") && hosted(g8, "door", "kitchen"));
    PhysicalGraph g9 = g8; g9.parts.push_back(part("wall_b", "Back Wall", PartRole::StructuralElement));
    g9.relationships.clear(); PhysicalRelation solidHost; solidHost.from = "door"; solidHost.to = "wall_b"; solidHost.type = RelationType::OpensThrough; g9.relationships.push_back(solidHost);
    nexa::application::deriveFromRoles(g9);
    h.check("F5b_an_opening_already_through_a_solid_part_is_left_as_it_is", hosted(g9, "door", "wall_b") && !hosted(g9, "door", "wall"));
  }
  // ---- F6 (2026-10-31, checkpoint I): the live model's answer to the owner's exact example ("House for 4 people, budget 30
  //      lakh, plot 60 by 30 feet, 1 kitchen, 1 hall, 3 bedrooms, separate toilet, store beside kitchen"), frozen as the app
  //      saved it at 02:32: its Window and Door in the Wall and said to open through rooms, no floor of its own. Refused
  //      before for an unhosted door and an unsupported floor; planned and admitted now, nothing asked.
  {
    const std::filesystem::path live = std::filesystem::path(argv[2]).parent_path().parent_path() / "owner-briefs-20261030" / "exact-example-live-answer-20261031-0232.json";
    UnderstandingResult e; const bool liveLoaded = app.load(live.string(), e);
    h.check("F6_the_live_answer_to_the_exact_example_loads", liveLoaded && e.validated.graph.part("door") && e.validated.graph.part("wall"), live.string());
    if (liveLoaded) {
      nexa::application::CompletionReport r;
      PlanOutcome o = service.planWithCompletion(e.validated, {}, nexa::planning::vocabulary::wordsOf(e.validated.graph.source_prompt), r, 1);
      const auto admitted = nexa::application::admitConstruction(e.validated, o);
      h.check("F6_and_it_is_planned_and_admitted_with_nothing_asked", o.ok && o.gate.passed && admitted.accepted && nexa::application::openQuestions(e.validated, o, admitted).empty(),
              o.ok ? (o.gate.missing.empty() ? admitted.message().substr(0, 400) : o.gate.missing.front()) : o.detail);
    }
  }
  // ---- F7 (2026-10-31, checkpoint I, the live run of 04:59): an opening the answer put in a part named only "Structure" -
  //      which also names the floor structure - and said to open through a room is in the thing's one wall part, and the
  //      note says what the answer had said of it
  { PhysicalGraph g; g.source_prompt = "create a house";
    g.parts.push_back(part("ground_floor", "Ground Floor", PartRole::Level)); g.parts.push_back(part("structure", "Structure", PartRole::StructuralElement));
    g.parts.push_back(part("wall", "Wall", PartRole::StructuralElement)); g.parts.push_back(part("interior", "Interior", PartRole::Space));
    g.parts.push_back(part("door", "Door", PartRole::Opening, "structure"));
    PhysicalRelation onto; onto.from = "door"; onto.to = "interior"; onto.type = RelationType::OpensThrough; g.relationships.push_back(onto);
    nexa::application::deriveFromRoles(g);
    bool said = false; for (const auto& n : g.uncertainties) if (has(n, "The answer did not say which wall the Door is in (the answer put it in the Structure and said it opens through the Interior). There is one wall part, the Wall")) said = true;
    h.check("F7_an_opening_in_no_solid_part_is_in_the_one_wall_and_that_is_said", hosted(g, "door", "wall") && !hosted(g, "door", "structure") && hosted(g, "door", "interior") && said);
    PhysicalGraph two = g; two.relationships = {onto}; two.uncertainties.clear(); two.parts.push_back(part("wall_b", "Back Wall", PartRole::StructuralElement));
    nexa::application::deriveFromRoles(two);
    h.check("F7b_with_two_wall_parts_nothing_is_chosen", !hosted(two, "door", "wall") && !hosted(two, "door", "wall_b")); }
  // ---- F8 (2026-10-31, checkpoint I): the live answer of 04:59 to the owner's exact example, frozen as the app saved it -
  //      its rooms named "Bedroom1" to "Bedroom3", its Door in the "Structure" - planned and admitted with nothing asked,
  //      with the three bedrooms asked and no fourth
  {
    const std::filesystem::path live = std::filesystem::path(argv[2]).parent_path().parent_path() / "owner-briefs-20261030" / "exact-example-live-answer-20261031-0459.json";
    UnderstandingResult e; const bool liveLoaded = app.load(live.string(), e);
    h.check("F8_the_live_answer_of_0459_loads", liveLoaded && e.validated.graph.part("door") && e.validated.graph.part("bedroom1"), live.string());
    if (liveLoaded) {
      // the answer as the model gave it: the bedroom the app's completion had added beside its three is taken out first
      e.validated.graph.parts.erase(std::remove_if(e.validated.graph.parts.begin(), e.validated.graph.parts.end(), [](const PhysicalPart& p) { return p.id == "bedroom" && p.provenance == Provenance::Derived; }),
                                    e.validated.graph.parts.end());
      nexa::application::CompletionReport r;
      PlanOutcome o = service.planWithCompletion(e.validated, {}, nexa::planning::vocabulary::wordsOf(e.validated.graph.source_prompt), r, 1);
      const auto admitted = nexa::application::admitConstruction(e.validated, o);
      int bedrooms = 0; for (const auto& p : e.validated.graph.parts) if (p.role == PartRole::Space && nexa::planning::vocabulary::holdsAll(p.name + " " + p.id, "bedroom")) ++bedrooms;
      h.check("F8_and_it_is_planned_and_admitted_with_nothing_asked_and_three_bedrooms", o.ok && o.gate.passed && admitted.accepted && nexa::application::openQuestions(e.validated, o, admitted).empty() && bedrooms == 3,
              (o.ok ? (o.gate.missing.empty() ? admitted.message().substr(0, 300) : o.gate.missing.front()) : o.detail) + " | bedrooms " + std::to_string(bedrooms));
    }
    // F8b: the same answer exactly as the app saved it, with the Bedroom NEXA had added for three when "Bedroom1" read as no
    // bedroom: NEXA's own addition is taken out first, and three bedrooms stand (the command line's run of 06:30 had six)
    UnderstandingResult saved; const bool savedLoaded = app.load(live.string(), saved);
    if (savedLoaded) {
      nexa::application::CompletionReport r;
      PlanOutcome o = service.planWithCompletion(saved.validated, {}, nexa::planning::vocabulary::wordsOf(saved.validated.graph.source_prompt), r, 1);
      int bedrooms = 0; for (const auto& p : saved.validated.graph.parts) if (p.role == PartRole::Space && nexa::planning::vocabulary::holdsAll(p.name + " " + p.id, "bedroom")) bedrooms += std::max(1, p.count);
      h.check("F8b_saved_with_nexas_earlier_bedroom_three_bedrooms_stand_and_nexas_own_is_taken_out",
              savedLoaded && o.ok && o.gate.passed && bedrooms == 3 && saved.validated.graph.part("bedroom") == nullptr, "bedrooms " + std::to_string(bedrooms));
    }
  }
  // ---- F9 (2026-10-31, the live run of 07:49): the model named the owner's store "Store Room", and "remove the store" was
  //      answered "This house has no part called 'store'"; a part whose name holds the word said is that part
  {
    const std::filesystem::path live = std::filesystem::path(argv[2]).parent_path().parent_path() / "owner-briefs-20261030" / "exact-example-live-answer-20261031-0749.json";
    UnderstandingResult e; const bool liveLoaded = app.load(live.string(), e);
    h.check("F9_the_live_answer_of_0749_loads", liveLoaded && e.validated.graph.part("store_room"), live.string());
    if (liveLoaded) {
      PhysicalGraph g = e.validated.graph;
      const auto a = nexa::application::amendUnderstanding(g, "remove the store");
      bool takenAway = false; for (const auto& t : g.taken_away) if (t.part.id == "store_room") takenAway = true;
      h.check("F9_remove_the_store_takes_away_the_store_room", a.applied && g.part("store_room") == nullptr && takenAway, a.problem);
      // and only the one part: "add a bedroom" beside Bedroom 1 to 3 adds a bedroom, never asks which of them was meant
      PhysicalGraph more = e.validated.graph;
      const auto b = nexa::application::amendUnderstanding(more, "add a bedroom");
      h.check("F9b_add_a_bedroom_beside_three_numbered_bedrooms_adds_one", b.applied && b.problem.find("more than one part") == std::string::npos, b.problem);
    }
  }
  // ---- F10 (2026-10-31, the live run of 12:45): the model named no storey, no walls, no openings and its roof "Roofing",
  //      every relation "attached_to"; NEXA added a second roof beside "Roofing" and left it related to nothing, so the
  //      understanding failed its own isolated-part check, the builder's choices were not taken, and the house was refused
  //      with "Where is the roof?". Now "Roofing" answers to a roof, and a roof NEXA adds stands over the topmost storey.
  {
    const std::filesystem::path live = std::filesystem::path(argv[2]).parent_path().parent_path() / "owner-briefs-20261030" / "exact-example-live-answer-20261031-1245.json";
    UnderstandingResult e; const bool liveLoaded = app.load(live.string(), e);
    h.check("F10_the_live_answer_of_1245_loads", liveLoaded && e.validated.graph.part("roofing_2"), live.string());
    if (liveLoaded) {
      // the answer as the model gave it: what the app's completion added that run is taken out first (the second hall the
      // brief's count added, hall_2, stays: 13 parts)
      auto stripNexas = [](PhysicalGraph& g) {
        std::set<std::string> gone;
        for (const auto& p : g.parts) if (p.added_by_nexa || p.provenance == Provenance::ProviderDefault) gone.insert(p.id);
        g.parts.erase(std::remove_if(g.parts.begin(), g.parts.end(), [&](const PhysicalPart& p) { return gone.count(p.id) > 0; }), g.parts.end());
        g.relationships.erase(std::remove_if(g.relationships.begin(), g.relationships.end(), [&](const nexa::knowledge::PhysicalRelation& r) { return gone.count(r.from) > 0 || gone.count(r.to) > 0; }), g.relationships.end());
      };
      stripNexas(e.validated.graph);
      const std::size_t given = e.validated.graph.parts.size();
      nexa::application::CompletionReport r;
      PlanOutcome o = service.planWithCompletion(e.validated, {}, nexa::planning::vocabulary::wordsOf(e.validated.graph.source_prompt), r, 1);
      const auto admitted = nexa::application::admitConstruction(e.validated, o);
      const bool oneRoof = e.validated.graph.part("roof") == nullptr && e.validated.graph.part("roofing_2") != nullptr;
      h.check("F10_roofing_is_the_roof_and_the_house_is_planned_and_admitted_with_nothing_asked",
              given == 13 && o.ok && o.gate.passed && admitted.accepted && oneRoof && nexa::application::openQuestions(e.validated, o, admitted).empty(),
              std::to_string(given) + " given | " + (o.ok ? (o.gate.missing.empty() ? admitted.message().substr(0, 300) : o.gate.missing.front()) : o.detail));
      // F10b: the same answer with its roof called something no roof word fits: NEXA adds a roof and it stands over the
      // topmost storey, related to it, so nothing is isolated and the house is admitted
      UnderstandingResult f; app.load(live.string(), f); stripNexas(f.validated.graph);
      // its id as well as its name, since a part answers by both
      for (auto& p : f.validated.graph.parts) if (p.id == "roofing_2") { p.id = "cover"; p.name = "Cover"; }
      for (auto& rel : f.validated.graph.relationships) { if (rel.from == "roofing_2") rel.from = "cover"; if (rel.to == "roofing_2") rel.to = "cover"; }
      for (auto& dim : f.validated.graph.dimensions) if (dim.part == "roofing_2") dim.part = "cover";   // its sizes too, or reference_integrity fails
      nexa::application::CompletionReport r2;
      PlanOutcome o2 = service.planWithCompletion(f.validated, {}, nexa::planning::vocabulary::wordsOf(f.validated.graph.source_prompt), r2, 1);
      const auto admitted2 = nexa::application::admitConstruction(f.validated, o2);
      const PhysicalPart* added = f.validated.graph.part("roof");
      bool over = false; for (const auto& rel : f.validated.graph.relationships) if (added && rel.from == added->id && rel.type == RelationType::Above && rel.provenance == Provenance::Derived) over = true;
      h.check("F10b_a_roof_nexa_adds_stands_over_the_topmost_storey_and_the_house_is_admitted", added && over && o2.ok && o2.gate.passed && admitted2.accepted,
              [&] { std::string why = (added ? "roof added" : "no roof added") + std::string(over ? ", over a storey" : ", over nothing") + " | " + (o2.ok ? (o2.gate.missing.empty() ? admitted2.message().substr(0, 200) : o2.gate.missing.front()) : o2.detail);
                    for (const auto& l : r2.lines()) why += " || " + l;
                    for (const auto& rel : f.validated.graph.relationships) why += " ; " + rel.from + " " + nexa::knowledge::name(rel.type) + " " + rel.to;
                    return why; }());
    }
  }
  // ---- F11 (2026-10-31, the live run of 14:43): the model named "structural beams and columns", "walls", "roof", "floor"
  //      and the rooms, with the foundation supporting each; no storey. NEXA's Ground Floor was realised by the beams and
  //      columns, which were its members too, so the plan held one key twice and refused itself ("NEXA could not build
  //      it: structural_beams_and_columns"). A member is never a floor slab: the floor realises the storey.
  {
    const std::filesystem::path live = std::filesystem::path(argv[2]).parent_path().parent_path() / "owner-briefs-20261030" / "exact-example-live-answer-20261031-1443.json";
    UnderstandingResult e; const bool liveLoaded = app.load(live.string(), e);
    h.check("F11_the_live_answer_of_1443_loads", liveLoaded && e.validated.graph.part("structural_beams_and_columns") && e.validated.graph.part("floor"), live.string());
    if (liveLoaded) {
      e.validated.graph.parts.erase(std::remove_if(e.validated.graph.parts.begin(), e.validated.graph.parts.end(), [](const PhysicalPart& p) { return p.added_by_nexa || p.provenance == Provenance::ProviderDefault; }), e.validated.graph.parts.end());
      nexa::application::CompletionReport r;
      PlanOutcome o = service.planWithCompletion(e.validated, {}, nexa::planning::vocabulary::wordsOf(e.validated.graph.source_prompt), r, 1);
      const auto admitted = nexa::application::admitConstruction(e.validated, o);
      bool floorRealises = false;
      for (const auto& rel : e.validated.graph.relationships) if (rel.type == RelationType::RealizedBy && rel.to == "floor") floorRealises = true;
      h.check("F11_the_floor_realises_the_storey_and_the_house_is_planned_and_admitted_with_nothing_asked",
              o.ok && o.gate.passed && admitted.accepted && floorRealises && nexa::application::openQuestions(e.validated, o, admitted).empty(),
              (o.ok ? (o.gate.missing.empty() ? admitted.message().substr(0, 300) : o.gate.missing.front()) : o.detail) + (floorRealises ? " | the floor realises" : " | the floor does not realise the storey"));
    }
  }
  // ---- F12 (2026-10-31, the live run of 14:59): the model put the Door in the "Structure" beside an Exterior Wall and
  //      an Interior Wall (the Window in the Exterior Wall), listed a "Utilities" system with nothing in it, and named no
  //      storey; NEXA asked "Is it in the Exterior Wall?", refused the empty system as something it "cannot settle", and
  //      the house was refused. Now: an opening in no wall goes through the outer wall when there are several; an empty
  //      system is left out and said.
  {
    const std::filesystem::path live = std::filesystem::path(argv[2]).parent_path().parent_path() / "owner-briefs-20261030" / "exact-example-live-answer-20261031-1459.json";
    UnderstandingResult e; const bool liveLoaded = app.load(live.string(), e);
    h.check("F12_the_live_answer_of_1459_loads", liveLoaded && e.validated.graph.part("exterior_wall") && e.validated.graph.part("interior_wall") && e.validated.graph.system("utilities"), live.string());
    if (liveLoaded) {
      e.validated.graph.parts.erase(std::remove_if(e.validated.graph.parts.begin(), e.validated.graph.parts.end(), [](const PhysicalPart& p) { return p.added_by_nexa || p.provenance == Provenance::ProviderDefault; }), e.validated.graph.parts.end());
      nexa::application::CompletionReport r;
      PlanOutcome o = service.planWithCompletion(e.validated, {}, nexa::planning::vocabulary::wordsOf(e.validated.graph.source_prompt), r, 1);
      const auto admitted = nexa::application::admitConstruction(e.validated, o);
      const bool doorInOuterWall = hosted(e.validated.graph, "door", "exterior_wall") && !hosted(e.validated.graph, "door", "interior_wall");
      const bool utilitiesOut = e.validated.graph.system("utilities") == nullptr;
      h.check("F12_the_door_is_in_the_outer_wall_the_empty_system_is_left_out_and_the_house_is_admitted_with_nothing_asked",
              o.ok && o.gate.passed && admitted.accepted && doorInOuterWall && utilitiesOut && nexa::application::openQuestions(e.validated, o, admitted).empty(),
              (o.ok ? (o.gate.missing.empty() ? admitted.message().substr(0, 300) : o.gate.missing.front()) : o.detail) + (doorInOuterWall ? " | door in the outer wall" : " | door not in the outer wall") + (utilitiesOut ? "" : " | utilities still listed"));
    }
  }
  // ---- F13 (2026-11-04, the live run of the owner's own brief "Make a house for a family of 4 on a 60 by 30 feet plot beside
  //      the road, budget 25 lakh." at 01:57): the Foundation carries a Basement, the Structural Frame stands in the
  //      Foundation with nothing said to carry it, and no storey is named. NEXA's Ground Floor, realised by the Structural
  //      Frame, was carried by nothing - the builder's choice "the foundation carries it" was made only when the foundation
  //      carried nothing at all - so the house was refused with "What carries the Ground Floor?". Now the foundation carries
  //      the realiser of the lowest storey whatever else it carries, and the house is admitted with nothing asked.
  {
    const std::filesystem::path live = std::filesystem::path(argv[2]).parent_path().parent_path() / "owner-briefs-20261030" / "owner-brief-25-lakh-live-answer-20261104-0157.json";
    UnderstandingResult e; const bool liveLoaded = app.load(live.string(), e);
    h.check("F13_the_live_answer_of_0157_loads", liveLoaded && e.validated.graph.part("basement") && e.validated.graph.part("structural_frame_2"), live.string());
    if (liveLoaded) {
      e.validated.graph.parts.erase(std::remove_if(e.validated.graph.parts.begin(), e.validated.graph.parts.end(), [](const PhysicalPart& p) { return p.added_by_nexa || p.provenance == Provenance::ProviderDefault; }), e.validated.graph.parts.end());
      e.validated.graph.relationships.erase(std::remove_if(e.validated.graph.relationships.begin(), e.validated.graph.relationships.end(), [&](const nexa::knowledge::PhysicalRelation& rel) { return !e.validated.graph.part(rel.from) || !e.validated.graph.part(rel.to); }), e.validated.graph.relationships.end());
      nexa::application::CompletionReport r;
      PlanOutcome o = service.planWithCompletion(e.validated, {}, nexa::planning::vocabulary::wordsOf(e.validated.graph.source_prompt), r, 1);
      const auto admitted = nexa::application::admitConstruction(e.validated, o);
      h.check("F13_a_foundation_that_carries_a_basement_still_carries_the_lowest_storey_and_the_house_is_admitted_with_nothing_asked",
              o.ok && o.gate.passed && admitted.accepted && nexa::application::openQuestions(e.validated, o, admitted).empty(),
              o.ok ? (o.gate.missing.empty() ? admitted.message().substr(0, 300) : o.gate.missing.front()) : o.detail);
    }
  }
  return h.finish(result);
}
