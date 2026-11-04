// The composition root, driven by a scripted model.
//
// The real model is slow and lives outside the repository; the orchestration around it must not be. So the model
// here is a script: it answers each bounded question with the next prepared document, and the tests are about what
// NEXA does with those answers - anchoring the subject, asking one question at a time under contracts that enumerate
// the ids, sending a fault back as the smallest question that would fix it, stopping after two rounds per question,
// keeping the valid portion and saying so, showing a licensed source's candidates as candidates, and never claiming
// a status a check did not earn. The faults are the ones real runs produced.
//
// The questions for an engine, in order: subject+systems (A1), parts (A2), hierarchy, relationships, behaviour, dimensions.
//
//   argv[1]  result json          argv[2]  scratch directory for save/load
#include <deque>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/knowledge/claim_store.hpp"

using namespace nexa::application;
using nexa::foundation::Json;
namespace kn = nexa::knowledge;

namespace {

struct ScriptedModel final : nexa::intent::IStructuredTextModel {
  std::deque<std::string> answers;
  std::vector<std::string> instructions_seen, prompts_seen;
  std::vector<Json> schemas_seen;
  std::vector<int> ceilings_seen;
  int tokens = 40, ceiling = 0;
  void setMaxTokens(int n) override { ceiling = n; }
  int maxTokens() const override { return ceiling; }
  nexa::intent::ModelResponse completeJson(const std::string& i, const std::string& p) override { return completeJson(i, p, Json::object()); }
  nexa::intent::ModelResponse completeJson(const std::string& i, const std::string& p, const Json& s) override {
    instructions_seen.push_back(i); prompts_seen.push_back(p); schemas_seen.push_back(s); ceilings_seen.push_back(ceiling);
    if (answers.empty()) return {false, {}, "REQUEST_FAILED", "script exhausted"};
    std::string a = answers.front(); answers.pop_front();
    if (a == "<cut off>") return {false, {}, "BAD_RESPONSE", "The model ran out of room before finishing (800 tokens)."};
    return {true, a, {}, {}};
  }
  int lastTokens() const override { return tokens; }
};

// A scripted knowledge source: what a licensed corpus might offer about an engine. Test data, never product knowledge.
struct ScriptedSource final : kn::IKnowledgeSource {
  std::string name() const override { return "test-source"; }
  std::vector<kn::KnowledgeClaim> lookup(const std::string& head, const std::string&) const override {
    std::vector<kn::KnowledgeClaim> out;
    if (head != "engine") return out;
    auto claim = [&](kn::KnowledgeClaim::Kind k, const char* a, const char* rel, const char* b) {
      kn::KnowledgeClaim c; c.kind = k; c.head = "engine"; c.a = a; c.relation = rel; c.b = b; c.source = "test-source"; c.licence = "test"; out.push_back(c); };
    claim(kn::KnowledgeClaim::Kind::Component, "piston", "", ""); claim(kn::KnowledgeClaim::Kind::Component, "connecting rod", "", ""); claim(kn::KnowledgeClaim::Kind::Component, "crankshaft", "", "");
    claim(kn::KnowledgeClaim::Kind::Relation, "piston", "slides_in", "cylinder");
    claim(kn::KnowledgeClaim::Kind::Motion, "intake valve", "open_close", "");
    return out;
  }
};

const char* kPrompt = "Create a single-cylinder four-stroke engine and show one operating cycle.";

// A1: the thing and its systems. NEXA derives the system ids (combustion_system, crank_system).
const char* kSubject = R"({"subject":"single-cylinder four-stroke engine","systems":["Combustion system","Crank system"]})";
// A2: the parts under those systems. NEXA derives the part ids (cylinder, piston, intake_valve, connecting_rod, crankshaft).
const char* kParts = R"({"parts":[{"system":"combustion_system","name":"Cylinder"},{"system":"combustion_system","name":"Piston"},{"system":"combustion_system","name":"Intake valve"},
 {"system":"crank_system","name":"Connecting rod"},{"system":"crank_system","name":"Crankshaft"}]})";
// B1
const char* kParents = R"({"parents":{"cylinder":"","piston":"cylinder","intake_valve":"cylinder","connecting_rod":"piston","crankshaft":""}})";
const char* kParentsEngine = R"({"parents":{"cylinder":"engine","piston":"engine","intake_valve":"engine","connecting_rod":"engine","crankshaft":"engine"}})";   // the first packaged run's fault
const char* kParentsFlat = R"({"parents":{"cylinder":"","piston":"","intake_valve":"","connecting_rod":"","crankshaft":""}})";
// B2
const char* kRelations = R"({"relationships":[{"from":"piston","type":"slides_in","to":"cylinder"},{"from":"intake_valve","type":"attached_to","to":"cylinder"},{"from":"connecting_rod","type":"rotates_about","to":"crankshaft"}],
 "required_capabilities":["revolve"]})";
const char* kRelationsBroken = R"({"relationships":[{"from":"piston","type":"slides_in","to":"cylinder"},{"from":"valve","type":"attached_to","to":"cylinder"},{"from":"connecting_rod","type":"rotates_about","to":"crankshaft"}],
 "required_capabilities":["revolve"]})";   // the very first 7B fault; unreachable under an enumerated contract, still the loop's reference case
const char* kRelationsInverted = R"({"relationships":[{"from":"piston","type":"slides_in","to":"cylinder"},{"from":"intake_valve","type":"attached_to","to":"cylinder"},{"from":"crankshaft","type":"rotates_about","to":"connecting_rod"}],
 "required_capabilities":["revolve"]})";   // the third packaged run's fault
const char* kRelationFix = R"({"relationships":[{"from":"intake_valve","type":"attached_to","to":"cylinder"}]})";
const char* kRelationStillBroken = R"({"relationships":[{"from":"piston","type":"attached_to","to":"piston"}]})";
const char* kRotationFix = R"({"relationships":[{"from":"connecting_rod","type":"rotates_about","to":"crankshaft"}]})";
// C
const char* kBehaviour = R"({"behaviours":[{"part":"crankshaft","kind":"rotate","axis":"y","period_s":0.5,"phase_fraction":0},
 {"part":"piston","kind":"translate","axis":"z","amount":0.06,"period_s":0.5,"phase_fraction":0,"driven_by":"crankshaft"}],
 "cycle":{"name":"four-stroke","duration_s":1.0,"stages":[{"name":"intake","at_fraction":0},{"name":"compression","at_fraction":0.25},{"name":"power","at_fraction":0.5},{"name":"exhaust","at_fraction":0.75}]}})";
const char* kBehaviourRodSlides = R"({"behaviours":[{"part":"crankshaft","kind":"rotate","axis":"y","period_s":0.5,"phase_fraction":0},
 {"part":"connecting_rod","kind":"translate","axis":"z","period_s":0.5,"phase_fraction":0,"driven_by":"crankshaft"}],
 "cycle":{"name":"four-stroke","duration_s":1.0,"stages":[{"name":"intake","at_fraction":0},{"name":"compression","at_fraction":0.25},{"name":"power","at_fraction":0.5},{"name":"exhaust","at_fraction":0.75}]}})";
// B3
// Protocol v4 asks B3 as two documents. Split here exactly as the contract splits them, so these tests exercise the
// real shape of the exchange: what must exist before anything can be built, then what it is made of.
const char* kSizes = R"({"dimensions":[{"part":"cylinder","measure":"bore","value":70,"unit":"mm","provenance":"estimated"}],
 "roles":{"piston":"mechanism"},"precision":"machined"})";
const char* kMaterials = R"({"materials":[{"part":"piston","material":"aluminium"}],
 "shapes":[{"part":"cylinder","shape":"tube"},{"part":"piston","shape":"cylinder"}],"uncertainties":[]})";

bool hasCode(const std::vector<kn::Diagnostic>& ds, const char* code) { for (const auto& d : ds) if (d.code == code) return true; return false; }

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "application-result.json";
  const std::string scratch = argc > 2 ? argv[2] : ".";
  std::filesystem::create_directories(scratch);
  ApplicationConfig cfg; cfg.capabilities = {"box", "cylinder", "tube", "rod", "revolve"};
  using D = kn::Dimension; using O = kn::Outcome;

  // ---- the anchor: what the sentence asked for, before any model
  { RequestAnchor a = anchorFor(kPrompt);
    h.check("A0_anchor_takes_the_subject_from_the_sentence", a.requested_subject == "single-cylinder four-stroke engine" && a.head == "engine" && a.operates, a.requested_subject + "/" + a.head);
    const auto home = anchorFor("Create a small two-storey family home with a ground floor and a first floor.");
    h.check("A0_the_components_a_sentence_names_are_anchored", home.named_components == std::vector<std::string>{"ground floor", "first floor"}
            && anchorFor("Create a simple door that opens using two hinges.").named_components == std::vector<std::string>{"hinges"}
            && anchorFor(kPrompt).named_components.empty() && anchorFor("Create a classroom for thirty children.").named_components.empty()
            && anchorFor("Build a table with four legs, a top and two drawers that slide out.").named_components == std::vector<std::string>{"legs", "top", "drawers"});
    // finding 6: a phrase is classified before it is trusted; a quality is never a part, a stated count is kept
    const auto hinges = anchorFor("Create a simple door that opens using two hinges.").requested_phrases;
    h.check("A0_qualities_are_not_parts_and_counts_are_kept", anchorFor("Create a home with natural lighting.").named_components.empty()
            && anchorFor("Create a car with high efficiency.").named_components.empty() && anchorFor("Create a park with easy access.").named_components.empty()
            && anchorFor("Create a school with capacity for 300 children.").named_components.empty()
            && anchorFor("Create a home with natural lighting.").requested_phrases.size() == 1 && anchorFor("Create a home with natural lighting.").requested_phrases[0].kind == RequestedPhrase::Kind::Property
            && hinges.size() == 1 && hinges[0].kind == RequestedPhrase::Kind::Component && hinges[0].count == 2 && hinges[0].text == "hinges"
            && anchorFor("Build a table with four legs.").requested_phrases[0].count == 4);
    h.check("A0_anchor_for_other_sentences", anchorFor("Show a human knee and how it bends.").requested_subject == "human knee"
            && anchorFor("Create a classroom for thirty children.").requested_subject == "classroom" && !anchorFor("Create a classroom for thirty children.").operates
            && anchorFor("Build a bicycle drivetrain and show how pedalling turns the rear wheel.").head == "drivetrain"); }

  // ---- the owner's second brief (2026-10-30): the name and its head from ONE reading of the sentence. The head had come
  //      from another reader that ran past "on" ("duplex house facing east on roadside") and took "roadside"; no name of
  //      the house held it, so the subject check failed on two equal names and the house could not be built. What
  //      follows the noun - facing, plot, road, budget - is a modifier, never the thing.
  {
    const std::string second = "I want a 3 BHK duplex house facing east on a roadside 30 by 40 feet plot for 5 people, budget 45 lakh";
    const RequestAnchor a = anchorFor(second);
    h.check("A0d_the_second_brief_is_a_house", a.requested_subject == "3 bhk duplex house facing east" && a.head == "house", a.requested_subject + " / " + a.head);
    const std::vector<std::pair<std::string, std::string>> heads = {
        {second, "house"},
        {"I want a 3 BHK duplex house on a roadside 30 by 40 feet plot, facing east, for 5 people, budget 45 lakh", "house"},
        {"Build an east-facing 3 BHK duplex house on a 30 by 40 feet roadside plot for 5 people with a budget of 45 lakh", "house"},
        {"For 5 people, I want a 3 BHK duplex house facing east on a roadside 30 by 40 feet plot, budget 45 lakh", "house"},
        {"On a roadside 30 by 40 feet plot, build a 3 BHK duplex house facing east", "house"},
        {"Make a duplex house facing east please", "house"},
        {"Make a 30 by 40 feet house", "house"},
        {"Make a house for a family of 4 on a 60 by 30 feet plot beside the road, budget 30 lakh.", "house"},
        {"Design a villa overlooking the sea", "villa"},
        {"Make a house on stilts", "house"},
        {"Make a chair made of oak", "chair"},
        {"Create a housing estate", "estate"},
        {"Make three bookshelves", "bookshelf"},
        {kPrompt, "engine"},
        {"Create a small two-storey family home with a ground floor and a first floor.", "home"},
        {"Show a human knee and how it bends.", "knee"},
        {"Create a classroom for thirty children.", "classroom"},
        {"Build a bicycle drivetrain and show how pedalling turns the rear wheel.", "drivetrain"}};
    std::string wrong, notInName;
    for (const auto& [sentence, want] : heads) {
      const RequestAnchor b = anchorFor(sentence);
      if (b.head != want) wrong += "\n  " + sentence + " -> '" + b.head + "' (wanted '" + want + "')";
      if (!kn::detail::namesTheHead(b.requested_subject, b.head)) notInName += "\n  " + sentence + " -> name '" + b.requested_subject + "', head '" + b.head + "'";
    }
    h.check("A0d_the_head_is_read_from_the_name_in_every_word_order", wrong.empty(), wrong);
    h.check("A0d_the_name_always_holds_its_head", notInName.empty(), notInName);
    // the check itself is kept: the house named as asked passes, an answer about something else is still caught
    auto subjectDrift = [&](const std::string& sentence, const std::string& modelSubject) {
      kn::PhysicalGraph g; g.source_prompt = sentence; g.requested_subject = anchorFor(sentence).requested_subject; g.subject = modelSubject;
      g.completed.insert(kn::Pass::Systems);
      const auto r = kn::Validator().validate(g, true, anchorFor(sentence).expectations());
      for (const auto& d : r.diagnostics) if (d.code == "SUBJECT_DRIFT") return true;
      return false;
    };
    h.check("A0d_the_house_named_as_asked_is_not_drift", !subjectDrift(second, "3 bhk duplex house facing east") && !subjectDrift(second, "Duplex House"));
    h.control("A0d_an_answer_about_the_plot_is_still_drift", subjectDrift(second, "Roadside plot"));
    h.control("A0d_an_answer_about_the_view_is_still_drift", subjectDrift(second, "East facing garden"));
    h.control("A0d_the_packaged_engine_fault_is_still_drift_through_the_anchor", subjectDrift(kPrompt, "Operating cycle"));
  }

  // ---- no model: an honest refusal, not a crash and not a stool
  { NexaApplication app(nullptr, cfg); auto r = app.understand(kPrompt);
    h.check("A0_no_model_refuses_plainly", !r.ok && r.error_code == "NO_MODEL"); }

  // ---- the happy path: six bounded questions, one real-world fault repaired by asking for the one field that failed
  {
    auto model = std::make_shared<ScriptedModel>();
    model->answers = {kSubject, kParts, kParents, kRelationsBroken, kRelationFix, kBehaviour, kSizes, kMaterials};
    NexaApplication app(model, cfg);
    std::vector<Progress> seen;
    auto r = app.understand(kPrompt, [&](const Progress& p) { seen.push_back(p); });
    h.check("A1_understanding_succeeds", r.ok, r.error_code + ": " + r.detail);
    h.check("A1_the_subject_and_systems_are_shown_first_then_the_parts", seen.size() > 3 && seen[1].stage == Progress::Stage::SystemsReady && seen[1].note.find("2 systems") != std::string::npos
            && seen[2].stage == Progress::Stage::OutlineReady && seen[2].note.find("5 parts") == 0 && r.seconds_to_first_response <= r.seconds_to_outline, seen.size() > 2 ? seen[1].note + " / " + seen[2].note : "");
    // seven bounded questions in protocol v4: subject, parts, parents, relations, behaviour, sizes+roles, materials.
    // It was six until B3 was split in two; the extra question is the split, not a new round of repair.
    h.check("A1_seven_questions_plus_one_field_repair", r.repair_attempts == 1 && r.field_repairs == 1 && r.section_reasks == 0 && model->prompts_seen.size() == 8,
            std::to_string(model->prompts_seen.size()) + " questions");
    h.check("A1_the_parts_contract_enumerates_the_systems_and_every_later_contract_the_parts", model->schemas_seen[1]["$defs"]["systemId"]["enum"].size() == 2
            && model->schemas_seen[2]["$defs"]["parentId"]["enum"].size() == 6 && model->schemas_seen[3]["$defs"]["partId"]["enum"].size() == 5
            && model->schemas_seen[5]["$defs"]["driverId"]["enum"][0] == "" && model->schemas_seen[6]["$defs"]["partId"]["enum"].size() == 5);
    h.check("A1_the_parts_question_names_the_systems_by_id", model->prompts_seen[1].find("combustion_system (Combustion system)") != std::string::npos);
    h.check("A1_repair_request_named_the_fault_and_the_permitted_ids",
            model->prompts_seen[4].find("INVALID_RELATION_ENDPOINT") != std::string::npos && model->prompts_seen[4].find("intake_valve") != std::string::npos
            && model->prompts_seen[4].find("valve2") == std::string::npos && model->prompts_seen[4].find("did you mean") == std::string::npos);
    { bool enumHasIntake = false, enumHasValve = false;
      const Json& s = model->schemas_seen[4];
      if (s.contains("properties") && s["properties"].contains("relationships"))
        for (const auto& e : s["properties"]["relationships"]["items"]["properties"]["from"]["enum"]) { if (e == "intake_valve") enumHasIntake = true; if (e == "valve") enumHasValve = true; }
      h.check("A1_repair_schema_admits_only_real_parts", enumHasIntake && !enumHasValve); }
    h.check("A1_corrected_relationships_were_accepted", r.validated.graph.relationships.size() == 3 && r.validated.graph.relationships[2].from == "intake_valve");
    h.check("A1_behaviour_was_asked_because_the_sentence_says_show_a_cycle", r.validated.graph.has(kn::Pass::Behaviour) && r.validated.graph.cycle && r.validated.graph.cycle->stages.size() == 4);
    h.check("A1_sizes_materials_and_shapes_landed_last", r.validated.graph.has(kn::Pass::Dimensions) && r.validated.graph.part("piston")->material == "aluminium"
            && r.validated.graph.part("cylinder")->shape == kn::Shape::Tube && r.validated.graph.dimensions.size() == 1);
    h.check("A1_every_dimension_passes_with_these_capabilities", r.validated.assessment.allPass() && !r.validated.assessment.degraded, r.validated.assessment.summary());
    h.check("A1_subject_is_the_one_asked_for", r.validated.graph.subject == "single-cylinder four-stroke engine" && r.validated.graph.requested_subject == "single-cylinder four-stroke engine");
    h.check("A1_tokens_are_summed_across_calls", r.tokens_total == 8 * 40, std::to_string(r.tokens_total));

    // ---- save, load, re-assess
    const std::string path = scratch + "/engine-understanding.json";
    h.check("A2_saves", NexaApplication::save(r, path));
    UnderstandingResult back;
    h.check("A2_loads_and_reassesses", app.load(path, back) && back.ok && back.validated.assessment.allPass() && !back.validated.assessment.degraded
            && back.validated.graph.parts.size() == 5 && back.validated.graph.cycle.has_value() && back.repair_attempts == 1 && back.field_repairs == 1
            && back.anchor.head == "engine" && back.validated.graph.requested_subject == "single-cylinder four-stroke engine" && back.validated.graph.hasStructure()
            && back.validated.graph.has(kn::Pass::Systems), back.validated.assessment.summary());
  }

  // ---- the model will not fix itself: the valid portion is kept, the rest is explained, and the loss is never hidden
  {
    auto model = std::make_shared<ScriptedModel>();
    model->answers = {kSubject, kParts, kParents, kRelationsBroken, kRelationStillBroken, kRelationStillBroken, kBehaviour, kSizes, kMaterials};
    NexaApplication app(model, cfg);
    auto r = app.understand(kPrompt);
    h.check("A3_still_succeeds_after_repair_is_exhausted", r.ok);
    h.check("A3_stopped_after_two_repair_attempts", r.repair_attempts == 2 && r.field_repairs == 2);
    const auto& g = r.validated.graph;
    bool explained = false;
    for (const auto& u : g.uncertainties) if (u.find("left out") != std::string::npos) explained = true;
    h.check("A3_valid_relations_kept_and_the_rest_explained", g.relationships.size() == 2 && explained);
    h.control("F_a_graph_that_lost_data_is_marked_degraded", r.validated.assessment.degraded && !r.validated.assessment.allPass()
              && r.validated.assessment.of(D::ReferenceIntegrity) == O::PassAfterDroppingData
              && hasCode(r.validated.original_diagnostics, "SELF_RELATION") && !r.validated.removed_information.empty());
    h.control("F_nothing_was_renamed_or_invented", g.part("valve") == nullptr && g.parts.size() == 5);
    const std::string path = scratch + "/degraded-understanding.json";
    UnderstandingResult back;
    h.control("F_degradation_survives_save_and_load", NexaApplication::save(r, path) && app.load(path, back) && back.validated.assessment.degraded
              && back.validated.assessment.of(D::ReferenceIntegrity) == O::PassAfterDroppingData && back.validated.removed_information == r.validated.removed_information
              && back.validated.original_diagnostics.size() == r.validated.original_diagnostics.size());
  }

  // ---- a thing that does not operate is never asked to move; a flat answer to the hierarchy question stays a FAIL
  {
    auto model = std::make_shared<ScriptedModel>();
    const char* flat4 = R"({"parents":{"desk":"","whiteboard":"","door":"","window":""}})";
    model->answers = {R"({"subject":"classroom","systems":["Room"]})",
                      R"({"parts":[{"system":"room","name":"Desk"},{"system":"room","name":"Whiteboard"},{"system":"room","name":"Door"},{"system":"room","name":"Window"}]})",
                      flat4, flat4, flat4,
                      R"({"relationships":[{"from":"whiteboard","type":"attached_to","to":"desk"},{"from":"door","type":"adjacent_to","to":"window"}],"required_capabilities":[]})",
                      R"({"dimensions":[],"materials":[],"shapes":[],"uncertainties":[]})"};
    NexaApplication app(model, cfg);
    auto r = app.understand("Create a classroom for thirty children.");
    h.check("A4_classroom_gets_no_behaviour_question", r.ok && r.validated.graph.hasStructure() && r.validated.graph.has(kn::Pass::Dimensions)
            && !r.validated.graph.has(kn::Pass::Behaviour) && model->prompts_seen.size() == 8 && !r.anchor.operates);
    h.check("A4_the_flat_classroom_fails_hierarchy_honestly", r.validated.assessment.of(D::HierarchyIntegrity) == O::Fail
            && r.validated.assessment.of(D::ReferenceIntegrity) == O::PassAfterDroppingData && r.validated.assessment.degraded, r.validated.assessment.summary());
  }

  // ---- the packaged fault: every parent is the thing itself. Six findings of one family are one cheap question.
  {
    auto model = std::make_shared<ScriptedModel>();
    model->answers = {kSubject, kParts, kParentsEngine, kParents, kRelations, kBehaviour, kSizes, kMaterials};
    NexaApplication app(model, cfg);
    auto r = app.understand(kPrompt);
    h.check("A5_five_wrong_parents_are_one_field_question", r.ok && r.repair_attempts == 1 && r.field_repairs == 1 && model->prompts_seen.size() == 8, r.error_code + ": " + r.detail);
    h.check("A5_the_question_lists_the_parts_and_what_a_parent_may_be", model->prompts_seen[3].find("Parts: cylinder, piston, intake_valve, connecting_rod, crankshaft") != std::string::npos
            && model->prompts_seen[3].find("mounted on the thing itself") != std::string::npos);
    { const Json& s = model->schemas_seen[3]; bool selfExcluded = true, emptyAllowed = false;
      if (s.contains("properties") && s["properties"].contains("parents"))
        for (const auto& e : s["properties"]["parents"]["properties"]["piston"]["enum"]) { if (e == "piston") selfExcluded = false; if (e == "") emptyAllowed = true; }
      h.check("A5_the_schema_cannot_name_a_part_as_its_own_parent", selfExcluded && emptyAllowed); }
    const auto* piston = r.validated.graph.part("piston");
    h.check("A5_the_corrected_nesting_was_kept", piston && piston->parent == "cylinder" && r.validated.assessment.of(D::HierarchyIntegrity) == O::Pass);
    h.check("A5_nothing_was_left_out", !r.validated.assessment.degraded && r.validated.assessment.allPass(), r.validated.assessment.summary());
  }

  // ---- the packaged fault: the model calls the engine "Operating cycle". Caught on the first answer, before any part is asked for.
  {
    const char* drifted = R"({"subject":"Operating cycle","systems":["Combustion system","Crank system"]})";
    auto model = std::make_shared<ScriptedModel>();
    model->answers = {drifted, R"({"subject":"Single-cylinder four-stroke petrol engine"})", kParts, kParents, kRelations, kBehaviour, kSizes, kMaterials};
    NexaApplication app(model, cfg);
    auto r = app.understand(kPrompt);
    h.check("A6_subject_drift_is_sent_back_as_one_question_before_the_parts", r.ok && r.repair_attempts == 1 && r.field_repairs == 1
            && model->prompts_seen[1].find("SUBJECT_DRIFT") != std::string::npos && model->prompts_seen[1].find("single-cylinder four-stroke engine") != std::string::npos
            && model->prompts_seen[2].find("Its systems, by id") != std::string::npos, r.error_code + ": " + r.detail);
    h.check("A6_a_refinement_that_names_the_engine_is_accepted", r.validated.graph.subject == "Single-cylinder four-stroke petrol engine" && r.validated.assessment.allPass(), r.validated.assessment.summary());

    auto stubborn = std::make_shared<ScriptedModel>();
    stubborn->answers = {drifted, R"({"subject":"Operating cycle"})", R"({"subject":"The cycle"})", kParts, kParents, kRelations, kBehaviour, kSizes, kMaterials};
    NexaApplication app2(stubborn, cfg);
    auto r2 = app2.understand(kPrompt);
    bool noted = false; for (const auto& u : r2.validated.graph.uncertainties) if (u.find("The cycle") != std::string::npos) noted = true;
    h.control("F_a_subject_the_model_will_not_correct_gives_way_to_the_requested_one", r2.ok && r2.repair_attempts == 2 && r2.validated.graph.subject == "single-cylinder four-stroke engine"
              && r2.validated.assessment.degraded && hasCode(r2.validated.original_diagnostics, "SUBJECT_DRIFT") && noted);
  }

  // ---- the packaged fault: a "Fuel System" listed as a part. The parts question is small, so it is asked again whole.
  {
    auto model = std::make_shared<ScriptedModel>();
    model->answers = {kSubject, R"({"parts":[{"system":"combustion_system","name":"Cylinder"},{"system":"combustion_system","name":"Piston"},{"system":"combustion_system","name":"Fuel System"},
                                  {"system":"crank_system","name":"Connecting rod"},{"system":"crank_system","name":"Crankshaft"}]})",
                      kParts, kParents, kRelations, kBehaviour, kSizes, kMaterials};
    NexaApplication app(model, cfg);
    auto r = app.understand(kPrompt);
    h.check("A7_a_system_listed_as_a_part_sends_the_small_parts_question_again", r.ok && r.repair_attempts == 1 && r.section_reasks == 1 && r.field_repairs == 0
            && model->prompts_seen[2].find("SYSTEM_AS_PART") != std::string::npos && r.validated.graph.part("fuel_system") == nullptr && r.validated.assessment.allPass(), r.validated.assessment.summary());
  }

  // ---- the third packaged run's fault: the crankshaft rotates about a rod that slides. Found once motion is known,
  //      fixed by asking for the relationships alone, and the fix lands in the graph the relationships pass gave.
  {
    auto model = std::make_shared<ScriptedModel>();
    model->answers = {kSubject, kParts, kParents, kRelationsInverted, kBehaviourRodSlides, kRotationFix, kSizes, kMaterials};
    NexaApplication app(model, cfg);
    auto r = app.understand(kPrompt);
    bool fixed = false;
    for (const auto& rel : r.validated.graph.relationships) if (rel.from == "connecting_rod" && rel.type == kn::RelationType::RotatesAbout && rel.to == "crankshaft") fixed = true;
    h.check("A8_a_kinematic_conflict_is_repaired_by_asking_for_relationships", r.ok && r.repair_attempts == 1 && r.field_repairs == 1 && fixed
            && r.validated.graph.relationships.size() == 3 && model->prompts_seen[5].find("KINEMATIC_CONFLICT") != std::string::npos, r.error_code + ": " + r.detail);
    h.check("A8_and_every_dimension_then_passes", r.validated.assessment.allPass(), r.validated.assessment.summary());
  }

  // ---- the 3B bench fault: a hierarchy the hierarchy pass gave up on must not count against the behaviour pass
  {
    auto model = std::make_shared<ScriptedModel>();
    const char* behavioursDrivenBySystems = R"({"behaviours":[{"part":"crankshaft","kind":"rotate","axis":"y","driven_by":"combustion"},{"part":"piston","kind":"translate","axis":"z","driven_by":"combustion"},
      {"part":"intake_valve","kind":"open_close","axis":"z","driven_by":"combustion"}],
      "cycle":{"name":"four-stroke","duration_s":1.0,"stages":[{"name":"intake","at_fraction":0},{"name":"compression","at_fraction":0.25},{"name":"power","at_fraction":0.5},{"name":"exhaust","at_fraction":0.75}]}})";
    const char* behavioursFix = R"({"behaviours":[{"part":"crankshaft","kind":"rotate","axis":"y","driven_by":""},{"part":"piston","kind":"translate","axis":"z","driven_by":"crankshaft"},{"part":"intake_valve","kind":"open_close","axis":"z","driven_by":"crankshaft"}]})";
    model->answers = {kSubject, kParts, kParentsFlat, kParentsFlat, kParentsFlat, kRelations, behavioursDrivenBySystems, behavioursFix, kSizes, kMaterials};
    NexaApplication app(model, cfg);
    auto r = app.understand(kPrompt);
    int nestNotes = 0; for (const auto& x : r.validated.removed_information) if (x.find("nest") != std::string::npos) ++nestNotes;
    h.check("A9_behaviours_survive_a_hierarchy_already_given_up_on", r.ok && r.validated.graph.behaviours.size() == 3 && r.field_repairs == 3 && r.section_reasks == 0
            && model->prompts_seen.size() == 10 && model->prompts_seen[7].find("BEHAVIOUR_UNKNOWN_PART") != std::string::npos, r.error_code + ": " + r.detail);
    h.check("A9_the_hierarchy_fault_is_recorded_once_and_stays_failed", nestNotes == 1 && r.validated.assessment.of(D::HierarchyIntegrity) == O::Fail && r.validated.assessment.degraded, r.validated.assessment.summary());
  }

  // ---- the 3B bench fault: unknown parts in behaviours and a cycle out of order together. The field first, the section next.
  {
    auto model = std::make_shared<ScriptedModel>();
    const char* badBoth = R"({"behaviours":[{"part":"crankshaft","kind":"rotate","axis":"y","driven_by":"engine"},{"part":"piston","kind":"translate","axis":"z","driven_by":"engine"}],
      "cycle":{"name":"four-stroke","duration_s":1.0,"stages":[{"name":"intake","at_fraction":0},{"name":"power","at_fraction":0.5},{"name":"compression","at_fraction":0.25},{"name":"exhaust","at_fraction":0.75}]}})";
    const char* behavioursFix = R"({"behaviours":[{"part":"crankshaft","kind":"rotate","axis":"y","driven_by":""},{"part":"piston","kind":"translate","axis":"z","driven_by":"crankshaft"}]})";
    model->answers = {kSubject, kParts, kParents, kRelations, badBoth, behavioursFix, kBehaviour, kSizes, kMaterials};
    NexaApplication app(model, cfg);
    auto r = app.understand(kPrompt);
    h.check("A10_field_first_then_the_bounded_behaviour_question_again_for_the_cycle", r.ok && r.field_repairs == 1 && r.section_reasks == 1 && r.validated.graph.behaviours.size() == 2
            && r.validated.graph.cycle && r.validated.graph.cycle->stages[1].name == "compression" && r.validated.assessment.allPass(), r.validated.assessment.summary());
  }

  // ---- the 7B bench fault: an answer that names a part the outline never had cannot be read; the same question is asked again
  {
    auto model = std::make_shared<ScriptedModel>();
    model->answers = {kSubject, kParts, R"({"parents":{"cylinder":"","piston":"cylinder","knee_joint":""}})", kParents, kRelations, kBehaviour, kSizes, kMaterials};
    NexaApplication app(model, cfg);
    auto r = app.understand(kPrompt);
    h.check("A11_an_unreadable_answer_gets_the_same_bounded_question_again", r.ok && r.section_reasks == 1 && r.field_repairs == 0
            && model->prompts_seen[3].find("was not in the outline") != std::string::npos && r.validated.graph.part("piston")->parent == "cylinder" && r.validated.assessment.allPass(), r.validated.assessment.summary());
  }

  // ---- the 3B bench fault: an answer cut off by its budget is asked once more with double the room, and the budget
  //      of every list question follows the part count
  {
    auto model = std::make_shared<ScriptedModel>();
    model->answers = {kSubject, kParts, kParents, "<cut off>", kRelations, kBehaviour, kSizes, kMaterials};
    NexaApplication app(model, cfg);
    auto r = app.understand(kPrompt);
    h.check("A12_a_cut_off_answer_is_asked_again_with_double_the_room", r.ok && r.section_reasks == 1 && r.field_repairs == 0 && model->prompts_seen.size() == 8
            && model->ceilings_seen[4] == 2 * model->ceilings_seen[3] && r.validated.graph.relationships.size() == 3 && r.validated.assessment.allPass(), r.validated.assessment.summary());
    h.check("A12_list_budgets_follow_the_part_count", model->ceilings_seen[3] == 60 + 22 * 15 + 180 && model->ceilings_seen[2] == 120 && model->ceilings_seen[0] == 120, std::to_string(model->ceilings_seen[3]));
  }

  // ---- the 7B engine fault: a part connected to nothing. One relationships question, for that part by name.
  {
    auto model = std::make_shared<ScriptedModel>();
    const char* sparse = R"({"relationships":[{"from":"piston","type":"slides_in","to":"cylinder"}],"required_capabilities":["revolve"]})";   // crankshaft joined to nothing
    const char* forCrank = R"({"relationships":[{"from":"connecting_rod","type":"rotates_about","to":"crankshaft"}]})";
    model->answers = {kSubject, kParts, kParents, sparse, forCrank, kBehaviour, kSizes, kMaterials};
    NexaApplication app(model, cfg);
    auto r = app.understand(kPrompt);
    h.check("A13_a_part_joined_to_nothing_is_asked_about_by_name", r.ok && r.field_repairs == 1 && r.section_reasks == 0 && model->prompts_seen.size() == 8
            && model->prompts_seen[4].find("ISOLATED_PARTS") != std::string::npos && model->prompts_seen[4].find("connected to nothing: crankshaft") != std::string::npos
            && model->schemas_seen[4]["properties"]["relationships"]["maxItems"] == 1, r.error_code + ": " + r.detail);
    h.check("A13_the_answer_joins_it_and_every_dimension_passes", r.validated.graph.relationships.size() == 2 && r.validated.assessment.allPass(), r.validated.assessment.summary());
  }

  // ---- the 3B home fault: the sentence named a ground floor and a first floor; the answer listed neither. One parts
  //      question for exactly those, under the systems already given; what comes back is the person's own statement.
  {
    auto model = std::make_shared<ScriptedModel>();
    const char* homePrompt = "Create a small two-storey family home with a ground floor and a first floor.";
    const char* homeSubject = R"({"subject":"small two-storey family home","systems":["Structural system"]})";
    const char* noFloors = R"({"parts":[{"system":"structural_system","name":"Walls"},{"system":"structural_system","name":"Roof"}]})";
    const char* theFloors = R"({"parts":{"ground floor":{"system":"structural_system"},"first floor":{"system":"structural_system"}}})";
    const char* homeParents = R"({"parents":{"walls":"ground_floor","roof":"first_floor","ground_floor":"","first_floor":"ground_floor"}})";
    const char* homeRelations = R"({"relationships":[{"from":"ground_floor","type":"supports","to":"first_floor"},{"from":"walls","type":"attached_to","to":"roof"}],"required_capabilities":[]})";
    const char* homeDims = R"({"dimensions":[],"materials":[],"shapes":[],"uncertainties":[]})";
    model->answers = {homeSubject, noFloors, theFloors, homeParents, homeRelations, homeDims};
    NexaApplication app(model, cfg);
    auto r = app.understand(homePrompt);
    h.check("A15_a_component_the_sentence_names_is_asked_for_by_its_own_words", r.ok && r.field_repairs == 1 && r.section_reasks == 0 && model->prompts_seen.size() == 7
            && model->prompts_seen[2].find("REQUESTED_PART_MISSING") != std::string::npos && model->prompts_seen[2].find("ground floor") != std::string::npos
            && model->schemas_seen[2]["properties"]["parts"]["required"] == Json::array({"first floor", "ground floor"})
            && model->schemas_seen[2]["properties"]["parts"]["properties"]["ground floor"]["properties"]["system"]["enum"] == Json::array({"structural_system"})
            && !model->schemas_seen[2]["properties"]["parts"]["properties"]["ground floor"]["properties"].contains("name"),
            r.error_code + ": " + r.detail + " prompts=" + std::to_string(model->prompts_seen.size()));
    const auto* gf = r.validated.graph.part("ground_floor"); const auto* walls = r.validated.graph.part("walls");
    h.check("A15_the_answer_is_added_kept_and_marked_as_the_persons_own_statement", gf && walls && r.validated.graph.parts.size() == 4
            && gf->provenance == kn::Provenance::UserStated && walls->provenance == kn::Provenance::ModelInferred && r.validated.assessment.allPass(),
            r.validated.assessment.summary() + " parts=" + std::to_string(r.validated.graph.parts.size()));
  }

  // ---- home run 5 (19:23): every part had a role, every relation was "attached_to", the storeys were listed first floor
  //      first. What the roles make certain is derived, with provenance, after pass B3.
  {
    auto model = std::make_shared<ScriptedModel>();
    const char* homePrompt = "Create a small two-storey family home with a ground floor and a first floor.";
    const char* homeSubject = R"({"subject":"small two-storey family home","systems":["Structural system"]})";
    const char* homeParts = R"({"parts":[{"system":"structural_system","name":"Walls"},{"system":"structural_system","name":"Front door"},{"system":"structural_system","name":"First floor"},{"system":"structural_system","name":"Ground floor"}]})";
    const char* homeParents = R"({"parents":{"walls":"ground_floor","front_door":"walls","first_floor":"","ground_floor":""}})";
    const char* homeRelations = R"({"relationships":[{"from":"front_door","type":"attached_to","to":"walls"},{"from":"first_floor","type":"attached_to","to":"ground_floor"}],"required_capabilities":[]})";
    const char* homeDims = R"({"dimensions":[],"materials":[],"shapes":[],"roles":{"walls":"structural_element","front_door":"opening","first_floor":"level","ground_floor":"level"},"uncertainties":[]})";
    model->answers = {homeSubject, homeParts, homeParents, homeRelations, homeDims};
    NexaApplication app(model, cfg);
    auto r = app.understand(homePrompt);
    const auto& rels = r.validated.graph.relationships;
    // N7R.1: "front_door attached_to walls" is what the model said, and it stays exactly that - touching is not hosting,
    // and attachment alone is never rewritten. But the model ALSO put the door IN the walls (its parent, "mounted in or
    // on"), and an opening mounted in a solid part is an aperture in it: since 2026-10-21 (the owner's run of 20 Oct,
    // asked "Is it in the Walls?" when the model had said so) that hosting is derived from the parent, with provenance,
    // and no question is raised. What the roles make certain, the storey order, is derived as before.
    bool doorStillAttached = false, doorHostedByParent = false, above = false, questionRaised = false;
    for (const auto& x : rels) {
      if (x.from == "front_door" && x.to == "walls" && x.type == kn::RelationType::AttachedTo && x.provenance == kn::Provenance::ModelInferred) doorStillAttached = true;
      if (x.from == "front_door" && x.to == "walls" && x.type == kn::RelationType::OpensThrough && x.provenance == kn::Provenance::Derived) doorHostedByParent = true;
      if (x.from == "first_floor" && x.to == "ground_floor" && x.type == kn::RelationType::Above && x.provenance == kn::Provenance::Derived) above = true;
    }
    for (const auto& u : r.validated.graph.uncertainties) if (u.find("open question") != std::string::npos && u.find("Front door") != std::string::npos) questionRaised = true;
    const auto questions = kn::openRelationQuestions(r.validated.graph);
    h.check("A16_attachment_is_kept_as_stated_hosting_is_derived_from_the_parent_the_model_gave_and_storey_order_is_derived",
            r.ok && r.derived_relations == 2 && doorStillAttached && doorHostedByParent && above && rels.size() == 4 && !questionRaised
            // no HOSTING question; the two storeys still raise realisation questions (which thing is each one's floor),
            // which are independent of hosting and are meant to be here
            && std::count_if(questions.begin(), questions.end(), [](const kn::RelationQuestion& q) { return q.kind == kn::RelationQuestion::Kind::Hosting; }) == 0,
            r.validated.assessment.summary() + " derived=" + std::to_string(r.derived_relations) + " questions=" + std::to_string(questions.size()));
    nexa::application::UnderstandingResult back; const std::string path = (std::filesystem::path(result).parent_path() / "a16-home.json").string();   // beside the result file, on D:
    h.check("A16_derived_relations_survive_save_and_load", nexa::application::NexaApplication::save(r, path) && app.load(path, back) && back.derived_relations == 2
            && std::any_of(back.validated.graph.relationships.begin(), back.validated.graph.relationships.end(), [](const kn::PhysicalRelation& x) { return x.provenance == kn::Provenance::Derived && x.type == kn::RelationType::Above; }));
  }

  // ---- the owner's run of 2026-09-13: the model called both floors structural elements. By their names they are storeys.
  {
    auto model = std::make_shared<ScriptedModel>();
    const char* homePrompt = "Create a small two-storey family home with a ground floor and a first floor.";
    const char* homeSubject = R"({"subject":"small two-storey family home","systems":["Structural system"]})";
    const char* homeParts = R"({"parts":[{"system":"structural_system","name":"Walls"},{"system":"structural_system","name":"First floor"},{"system":"structural_system","name":"Ground floor"}]})";
    const char* homeParents = R"({"parents":{"walls":"ground_floor","first_floor":"","ground_floor":""}})";
    const char* homeRelations = R"({"relationships":[{"from":"walls","type":"supports","to":"first_floor"}],"required_capabilities":[]})";
    const char* homeDims = R"({"dimensions":[],"materials":[],"shapes":[],"roles":{"walls":"structural_element","first_floor":"structural_element","ground_floor":"structural_element"},"uncertainties":[]})";
    model->answers = {homeSubject, homeParts, homeParents, homeRelations, homeDims};
    NexaApplication app(model, cfg);
    auto r = app.understand(homePrompt);
    const auto* gf = r.validated.graph.part("ground_floor"); const auto* ff = r.validated.graph.part("first_floor");
    bool noted = false; for (const auto& u : r.validated.graph.uncertainties) if (u.find("The model called the Ground floor a solid part. It is a floor by its name") != std::string::npos) noted = true;
    h.check("A17_a_part_named_as_a_storey_is_a_storey_whatever_the_model_called_it", r.ok && gf && ff && gf->role == kn::PartRole::Level && ff->role == kn::PartRole::Level && noted && r.derived_relations >= 3,
            r.validated.assessment.summary() + " derived=" + std::to_string(r.derived_relations));
  }

  // ---- the retrieval boundary: candidates from a source are shown as candidates, and what the model keeps is stamped
  {
    auto model = std::make_shared<ScriptedModel>();
    const char* behaviourWithValve = R"({"behaviours":[{"part":"crankshaft","kind":"rotate","axis":"y"},{"part":"piston","kind":"translate","axis":"z","driven_by":"crankshaft"},{"part":"intake_valve","kind":"open_close","axis":"z"}],
      "cycle":{"name":"four-stroke","duration_s":1.0,"stages":[{"name":"intake","at_fraction":0},{"name":"compression","at_fraction":0.25},{"name":"power","at_fraction":0.5},{"name":"exhaust","at_fraction":0.75}]}})";
    model->answers = {kSubject, kParts, kParents, kRelations, behaviourWithValve, kSizes, kMaterials};
    NexaApplication app(model, cfg, std::make_shared<ScriptedSource>());
    auto r = app.understand(kPrompt);
    h.check("A14_candidates_reach_the_model_as_candidates_not_answers", r.ok && model->prompts_seen[0].find("Candidates") == std::string::npos
            && model->prompts_seen[1].find("Candidates from test-source") != std::string::npos && model->prompts_seen[1].find("connecting rod") != std::string::npos
            && model->prompts_seen[1].find("not the answer") != std::string::npos && model->prompts_seen[2].find("Candidates") == std::string::npos
            && model->prompts_seen[3].find("piston slides_in cylinder") != std::string::npos && model->prompts_seen[4].find("intake valve: open_close") != std::string::npos, r.error_code + ": " + r.detail);
    const auto& g = r.validated.graph;
    h.check("A14_what_the_model_kept_from_the_source_carries_its_provenance", g.part("piston")->provenance == kn::Provenance::RetrievedReference && g.part("piston")->source == "test-source"
            && g.part("connecting_rod")->provenance == kn::Provenance::RetrievedReference && g.part("intake_valve")->provenance == kn::Provenance::ModelInferred
            && g.relationships[0].provenance == kn::Provenance::RetrievedReference && g.relationships[1].provenance == kn::Provenance::ModelInferred
            && g.behaviours[2].provenance == kn::Provenance::RetrievedReference && r.knowledge_source == "test-source" && r.knowledge_claims == 5 && r.retrieved_kept == 5);
    const std::string path = scratch + "/retrieved-understanding.json";
    UnderstandingResult back;
    h.check("A14_provenance_survives_save_and_load", NexaApplication::save(r, path) && app.load(path, back) && back.validated.graph.part("piston")->provenance == kn::Provenance::RetrievedReference
            && back.validated.graph.part("piston")->source == "test-source" && back.knowledge_source == "test-source" && back.retrieved_kept == 5 && back.seconds_to_first_response >= 0.0);
    auto alone = std::make_shared<ScriptedModel>();
    alone->answers = {kSubject, kParts, kParents, kRelations, kBehaviour, kSizes, kMaterials};
    NexaApplication app2(alone, cfg);
    auto r2 = app2.understand(kPrompt);
    h.control("F_without_a_source_no_candidate_is_ever_shown", r2.ok && alone->prompts_seen[1].find("Candidates") == std::string::npos && r2.knowledge_source == "none"
              && r2.validated.graph.part("piston")->provenance == kn::Provenance::ModelInferred && r2.retrieved_kept == 0);
  }

  // ---- an outline the model cannot get right is a failure, not a stool
  {
    auto model = std::make_shared<ScriptedModel>();
    model->answers = {"this is not json", "still not json", "nope"};
    NexaApplication app(model, cfg);
    auto r = app.understand("Create a bicycle drivetrain.");
    h.control("F_unreadable_subject_fails_honestly", !r.ok && r.error_code == "MODEL_OUTPUT_INVALID_JSON");
  }
  {
    auto model = std::make_shared<ScriptedModel>();
    model->answers = {kSubject, "this is not json"};
    NexaApplication app(model, cfg);
    auto r = app.understand(kPrompt);
    h.control("F_unreadable_parts_answer_fails_honestly_with_the_systems_kept", !r.ok && r.error_code == "MODEL_OUTPUT_INVALID_JSON");
  }

  // ---- a runtime that dies mid-way is reported, not papered over; the outline stands and the rest is NOT_CHECKED
  {
    auto model = std::make_shared<ScriptedModel>();
    model->answers = {kSubject, kParts};
    NexaApplication app(model, cfg);
    auto r = app.understand(kPrompt);
    h.control("F_dead_runtime_is_reported", r.ok && r.error_code == "REQUEST_FAILED" && r.validated.graph.has(kn::Pass::Outline) && !r.validated.graph.hasStructure()
              && r.validated.assessment.of(D::HierarchyIntegrity) == O::NotChecked);
  }

  // ---- N4: a configured knowledge store that is missing is an honest coverage failure, recorded in the evidence and saved
  {
    auto model = std::make_shared<ScriptedModel>();
    model->answers = {kSubject, kParts, kParents, kRelations, kBehaviour, kSizes, kMaterials};
    NexaApplication app(model, cfg, std::make_shared<kn::KnowledgePackSource>(scratch + "/no-such-pack.json"));
    auto r = app.understand(kPrompt);
    bool said = false; for (const auto& d : r.validated.diagnostics) if (d.code == "NO_KNOWLEDGE_STORE") said = true;
    h.check("A18_a_missing_configured_store_fails_external_coverage_honestly_and_the_evidence_says_why", r.ok && r.validated.assessment.of(kn::Dimension::ExternalKnowledgeCoverage) == kn::Outcome::Fail && said
            && r.knowledge_source.rfind("unavailable:", 0) == 0 && r.evidence.value("store_available", true) == false && r.evidence.value("unchecked_reason", std::string()).find("could not be read") != std::string::npos,
            r.validated.assessment.summary() + " | " + r.evidence.dump());
    const std::string path = scratch + "/missing-store-understanding.json";
    UnderstandingResult back;
    h.check("A18_the_evidence_record_survives_save_and_load", NexaApplication::save(r, path) && app.load(path, back) && back.evidence.value("store_available", true) == false);
    // and with no store configured at all, the dimension stays NOT_CHECKED, as N0 recorded
    auto alone = std::make_shared<ScriptedModel>(); alone->answers = {kSubject, kParts, kParents, kRelations, kBehaviour, kSizes, kMaterials};
    NexaApplication none(alone, cfg);
    auto r2 = none.understand(kPrompt);
    h.check("A18_with_nothing_configured_external_coverage_stays_not_checked", r2.ok && r2.validated.assessment.of(kn::Dimension::ExternalKnowledgeCoverage) == kn::Outcome::NotChecked && r2.evidence.value("store", std::string()) == "none");
  }
  // ---- the house run of 2026-09-13 15:44: a user-stated storey was stamped with the source's "floor" claim. The
  //      person's words are never overwritten by a source, and a reloaded file keeps the coverage the source settled.
  {
    struct FloorSource : kn::IKnowledgeSource {
      std::string name() const override { return "floor-source"; }
      bool configured() const override { return true; }
      bool available() const override { return true; }
      std::vector<std::string> externalComponents() const override { return {"floor", "piston"}; }
      std::vector<kn::KnowledgeClaim> lookup(const std::string&, const std::string&) const override {
        kn::KnowledgeClaim floor; floor.kind = kn::KnowledgeClaim::Kind::Component; floor.a = "floor"; floor.source = "floor-source"; floor.licence = "test"; floor.claim_id = "floor-source/x/has-part/floor";
        kn::KnowledgeClaim piston = floor; piston.a = "piston"; piston.claim_id = "floor-source/x/has-part/piston";
        return {floor, piston};
      }
    };
    struct StairSource final : FloorSource { std::vector<std::string> externalComponents() const override { return {"staircase"}; } };
    const char* homeSubject = R"({"subject":"two-storey home","systems":["Structure"]})";
    const char* homeParts = R"({"parts":[{"system":"structure","name":"Ground floor"},{"system":"structure","name":"First floor"},{"system":"structure","name":"Piston"}]})";
    const char* homeParents = R"({"parents":{"ground_floor":"","first_floor":"","piston":"ground_floor"}})";
    const char* homeRels = R"({"relationships":[{"from":"first_floor","type":"above","to":"ground_floor"}]})";
    const char* homeDims = R"({"dimensions":[],"materials":[],"shapes":[],"roles":{"ground_floor":"level","first_floor":"level","piston":"unknown"},"material_behaviours":{"ground_floor":"rigid","first_floor":"rigid","piston":"unknown"},"precision":"coarse","uncertainties":[]})";
    ApplicationConfig quiet = cfg; quiet.ask_for_behaviour = false;
    auto model = std::make_shared<ScriptedModel>(); model->answers = {homeSubject, homeParts, homeParents, homeRels, homeDims};
    NexaApplication app(model, quiet, std::make_shared<FloorSource>());
    auto r = app.understand("Create a small two-storey family home with a ground floor and a first floor.");
    const auto* gf = r.validated.graph.part("ground_floor"); const auto* pi = r.validated.graph.part("piston");
    h.check("A19_a_user_stated_part_is_never_stamped_with_a_sources_claim", r.ok && gf && gf->provenance == kn::Provenance::UserStated && gf->claim_id.empty() && gf->source == "the request"
            && pi && pi->provenance == kn::Provenance::RetrievedReference && pi->claim_id == "floor-source/x/has-part/piston", r.ok ? (gf ? gf->claim_id + "|" + gf->source : "no gf") : r.detail);
    h.check("A19_a_present_source_settles_external_coverage_at_understanding_time", r.validated.assessment.of(kn::Dimension::ExternalKnowledgeCoverage) == kn::Outcome::Pass, r.validated.assessment.summary());
    auto model2 = std::make_shared<ScriptedModel>(); model2->answers = {homeSubject, homeParts, homeParents, homeRels, homeDims};
    NexaApplication app2(model2, quiet, std::make_shared<StairSource>());
    auto r2 = app2.understand("Create a small two-storey family home with a ground floor and a first floor.");
    const std::string path = scratch + "/coverage-history.json";
    UnderstandingResult back; NexaApplication plain(nullptr, quiet);
    const bool kept = NexaApplication::save(r2, path) && plain.load(path, back) && back.validated.assessment.of(kn::Dimension::ExternalKnowledgeCoverage) == kn::Outcome::Fail
                      && std::any_of(back.validated.diagnostics.begin(), back.validated.diagnostics.end(), [](const kn::Diagnostic& d) { return d.code == "EXTERNAL_PART_MISSING" && d.where == "staircase"; });
    h.check("A19_a_reloaded_understanding_keeps_the_coverage_its_source_settled", r2.validated.assessment.of(kn::Dimension::ExternalKnowledgeCoverage) == kn::Outcome::Fail && kept, back.validated.assessment.summary());
  }
  return h.finish(result);
}
