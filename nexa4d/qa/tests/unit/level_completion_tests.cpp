// The stated level count becomes represented levels — and nothing more than that is claimed.
//
// The cycle this breaks, demonstrated live on 2026-09-20 (builds/live-verify/20260920-230344):
//
//   the answer names no level
//     -> the plan requires no construction.storey-stack/v1
//     -> storey-envelope declares needs={storey-stack} and is never considered
//     -> primitive-concept is selected and has no completion slots
//     -> nothing can ever create the levels
//
// The repair is in two halves. The PLAN now derives the stacking requirement from the REQUEST as well as from the
// answer, which makes the provider eligible without inventing anything; and the SELECTED provider then declares a
// demand whose number comes from the request, which completion resolves into individually identifiable instances.
//
// What these checks refuse to let slip:
//   - a generated level must be `Derived` from a user-stated count, never `UserStated`. The person said how many.
//     They did not say which parts, what they are called, or what order they stand in.
//   - eligibility is not construction. Levels existing must not excuse a missing staircase, an unhosted opening or
//     an unassigned room.
//   - (2026-10-29) a home whose answer names rooms and no floor, with nothing said of floors, gets ONE floor worked out
//     by NEXA - rooms stand on a floor - said as NEXA's working, never as a count the person gave; a place nobody said
//     people live in still gets none, and a contradictory request still generates nothing.
#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/brief_programme.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/knowledge/pack_location.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/request_anchor.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/planning/vocabulary.hpp"

using namespace nexa::knowledge;
using nexa::application::anchorFor;
using nexa::application::CompletionReport;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::WorldPlanningService;

namespace {

/** A home whose answer names rooms but no storey at all — the shape the live 7B produced. */
PhysicalGraph RoomsButNoLevels(const char* prompt) {
  PhysicalGraph g;
  g.subject = "Two-Storey Family Home";
  g.requested_subject = g.subject;
  g.source_prompt = prompt;
  g.systems = {{"structure", "Structure", ""}};
  auto part = [&](const char* id, const char* name, PartRole role, int count = 1) {
    PhysicalPart p; p.id = id; p.name = name; p.system = "structure"; p.role = role; p.count = count;
    g.parts.push_back(p);
  };
  part("foundation", "Foundation", PartRole::StructuralElement);
  part("walls", "Walls", PartRole::StructuralElement);
  part("roof", "Roof", PartRole::Surface);
  part("three_bedrooms", "Three Bedrooms", PartRole::Space, 3);
  part("kitchen", "Kitchen", PartRole::Space);
  part("two_bathrooms", "Two Bathrooms", PartRole::Space, 2);
  // A finished answer. The validator only checks the level count once the sizes-and-roles pass has landed, because
  // before that a missing level means "not asked yet", not "missing".
  g.completed = {Pass::Systems, Pass::Outline, Pass::Hierarchy, Pass::Relationships, Pass::Dimensions};
  return g;
}

ValidatedPhysicalGraph Validate(const PhysicalGraph& g) {
  return Validator().validate(g, true, anchorFor(g.source_prompt).expectations());
}

int LevelsIn(const PhysicalGraph& g) {
  return static_cast<int>(std::count_if(g.parts.begin(), g.parts.end(), [](const PhysicalPart& p) { return p.role == PartRole::Level; }));
}

/** Run the real service: plan, resolve demands, re-plan. Returns the outcome and leaves the completed graph behind. */
PlanOutcome Complete(ValidatedPhysicalGraph& u, CompletionReport& report) {
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  return service.planWithCompletion(u, {}, {}, report, 1);
}

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;

  // ---- 1. the request contract: a total and an identity are different facts
  {
    auto two = anchorFor("Create a two-storey family home with three bedrooms, a kitchen and two bathrooms.");
    h.check("a_stated_total_is_read_as_a_total", two.explicit_total_levels && *two.explicit_total_levels == 2);
    h.check("a_stated_total_resolves", two.levelRequirementIsResolved() && *two.level_count == 2);
    h.check("rooms_are_not_mistaken_for_storeys", two.named_level_ordinals.empty(), std::to_string(two.named_level_ordinals.size()));

    auto named = anchorFor("Create a home with a ground floor and a first floor.");
    h.check("named_levels_are_identities_not_totals", !named.explicit_total_levels && named.named_level_ordinals.size() == 2);
    h.check("named_levels_imply_the_total_when_none_was_stated", named.levelRequirementIsResolved() && *named.level_count == 2);

    auto ordinal_only = anchorFor("Add a window to the second floor.");
    h.check("one_named_level_does_not_mean_the_thing_has_that_many",
            ordinal_only.named_level_ordinals.size() == 1 && ordinal_only.level_count && *ordinal_only.level_count == 1);

    auto both = anchorFor("Create a three-storey home with a ground floor, a first floor and a second floor.");
    h.check("a_total_and_matching_identities_do_not_conflict", both.levelRequirementIsResolved() && *both.level_count == 3, both.level_conflict);

    auto clash = anchorFor("Create a two-storey home with a ground floor, a first floor and a second floor.");
    h.check("a_total_contradicted_by_its_identities_is_a_conflict", !clash.level_conflict.empty(), clash.level_conflict);
    h.check("a_conflicting_level_requirement_may_not_be_acted_on", !clash.levelRequirementIsResolved());

    auto two_numbers = anchorFor("Create a two-storey home with 4 storeys.");
    h.check("two_different_totals_in_one_sentence_are_a_conflict", !two_numbers.levelRequirementIsResolved(), two_numbers.level_conflict);

    auto none = anchorFor("Create a home with a kitchen.");
    h.check("a_sentence_about_no_levels_states_none", !none.level_count.has_value());
  }

  // ---- 2. rooms and no floor, with nothing said of floors (2026-10-29, the owner's brief "a house for a family of 4 on a
  //      60 by 30 feet plot ..."): rooms stand on a floor, so ONE floor is worked out by NEXA - its own working, said with
  //      its reason, never a count the person gave (the owner's ruling of 2026-10-22: assume, build, then explain). Until
  //      then this was "the frozen failing case": nothing was eligible, no level was made, and every such home was refused.
  {
    auto g = RoomsButNoLevels("Create a family home with three bedrooms, a kitchen and two bathrooms.");
    auto u = Validate(g);
    CompletionReport report;
    auto out = Complete(u, report);
    const PhysicalPart* floor = nullptr; for (const auto& p : u.graph.parts) if (p.role == PartRole::Level) floor = &p;
    h.check("rooms_and_no_floor_get_one_floor_worked_out_by_nexa",
            LevelsIn(u.graph) == 1 && floor && floor->name == "Ground Floor" && floor->provenance == Provenance::Derived && floor->added_by_nexa
            && floor->source.rfind("worked out by NEXA", 0) == 0,
            floor ? floor->name + " | " + floor->source : std::to_string(LevelsIn(u.graph)) + " levels");
    h.check("rooms_and_no_floor_reach_the_one_provider_that_lays_rooms_out",
            out.construction.provider_id == "storey-envelope"
            && std::find(out.unsupported_requirements.begin(), out.unsupported_requirements.end(), "spatial.space-layout/v1") == out.unsupported_requirements.end(),
            out.construction.provider_id);
    h.check("the_floor_is_said_as_nexas_working_never_as_a_count_the_person_gave", [&] {
      bool said = false;
      for (const auto& o : report.outcomes) {
        if (o.slot_id.rfind("levels#", 0) != 0) continue;
        if (o.how.find("derived from the count the request states") != std::string::npos) return false;
        if (o.how.find("worked out by NEXA") != std::string::npos) said = true;
      }
      return said;
    }(), std::to_string(report.outcomes.size()) + " outcomes");
  }

  // ---- 2b. the same rooms in a place nobody said people live in: nothing is invented, as before (only the PERSON's
  //      words make a place one people live in, as for the rooms NEXA assumes inside a home)
  {
    auto g = RoomsButNoLevels("Create an office with three meeting rooms, a kitchen and two bathrooms.");
    g.subject = "Office"; g.requested_subject = "Office";
    auto u = Validate(g);
    CompletionReport report;
    auto out = Complete(u, report);
    h.check("rooms_in_a_place_nobody_said_people_live_in_get_no_floor_invented", LevelsIn(u.graph) == 0, std::to_string(LevelsIn(u.graph)));
    h.check("there_the_space_layout_stays_unsupported",
            std::find(out.unsupported_requirements.begin(), out.unsupported_requirements.end(), "spatial.space-layout/v1") != out.unsupported_requirements.end());
  }

  // ---- 2c. a room named as a storey below or above the floors built (the owner's brief: a Basement as big as the whole
  //      plot among the rooms, and an Attic) is not laid out as a room on the ground floor: it stays a marker and that is
  //      said, and the house is built. Before, the Basement's size refused the whole house.
  {
    auto g = RoomsButNoLevels("Create a family home with a kitchen.");
    g.parts.erase(std::remove_if(g.parts.begin(), g.parts.end(), [](const PhysicalPart& p) { return p.id == "three_bedrooms" || p.id == "two_bathrooms"; }), g.parts.end());
    for (const char* n : {"Basement", "Attic"}) { PhysicalPart p; p.id = n; p.name = n; p.system = "structure"; p.role = PartRole::Space; g.parts.push_back(p); }
    for (const auto& [measure, value] : std::vector<std::pair<Measure, double>>{{Measure::Length, 18.0}, {Measure::Width, 9.0}}) {
      PhysicalDimension d; d.part = "Basement"; d.measure = measure; d.value = value; d.unit = Unit::M; g.dimensions.push_back(d);
    }
    auto u = Validate(g);
    CompletionReport report;
    auto out = Complete(u, report);
    bool laidOutAsRoom = false, said = false;
    if (out.plan.solver_report.is_object() && out.plan.solver_report.contains("space_layout"))
      for (const auto& r : out.plan.solver_report.at("space_layout").value("regions", nexa::foundation::Json::array()))
        if (r.value("part_id", std::string()) == "Basement" || r.value("part_id", std::string()) == "Attic") laidOutAsRoom = true;
    for (const auto& l : out.plan.limitations) if (l.find("not laid out as rooms: Basement") != std::string::npos && l.find("Attic") != std::string::npos) said = true;
    h.check("a_room_named_as_a_storey_below_or_above_the_floors_built_is_not_laid_out_on_them_and_that_is_said",
            out.ok && !laidOutAsRoom && said, out.ok ? std::string("built") : out.error_code + ": " + out.detail);
  }

  // ---- 2d. a size the model gave a room is its proposal, never an area the layout must give it (the review of
  //      2026-10-29); the same size said by the person still is. Both sides: a kitchen sized larger than the whole floor.
  for (const bool byThePerson : {false, true}) {
    auto g = RoomsButNoLevels("Create a family home with a kitchen.");
    g.parts.erase(std::remove_if(g.parts.begin(), g.parts.end(), [](const PhysicalPart& p) { return p.id == "three_bedrooms" || p.id == "two_bathrooms"; }), g.parts.end());
    for (const auto& [measure, value] : std::vector<std::pair<Measure, double>>{{Measure::Length, 30.0}, {Measure::Width, 20.0}}) {
      PhysicalDimension d; d.part = "kitchen"; d.measure = measure; d.value = value; d.unit = Unit::M;
      if (byThePerson) { d.provenance = Provenance::UserStated; d.source = "the request"; }
      g.dimensions.push_back(d);
    }
    auto u = Validate(g);
    CompletionReport report;
    auto out = Complete(u, report);
    bool laid = false;
    if (out.plan.solver_report.is_object() && out.plan.solver_report.contains("space_layout"))
      for (const auto& r : out.plan.solver_report.at("space_layout").value("regions", nexa::foundation::Json::array()))
        if (r.value("part_id", std::string()) == "kitchen") laid = true;
    if (!byThePerson)
      h.check("a_room_size_the_model_gave_is_not_an_area_the_layout_must_give", out.ok && laid, out.ok ? std::string("built") : out.error_code + ": " + out.detail);
    else
      h.check("the_same_size_said_by_the_person_is_one_and_what_cannot_hold_it_is_refused_with_the_reason",
              !out.ok && out.error_code == "SPACES_NOT_LAID_OUT" && !out.detail.empty(), out.ok ? std::string("built") : out.error_code + ": " + out.detail);
  }

  // ---- 3. the repair: a stated count makes the provider eligible and the levels get represented
  {
    auto g = RoomsButNoLevels("Create a two-storey family home with three bedrooms, a kitchen and two bathrooms.");
    auto u = Validate(g);
    h.check("the_answer_starts_with_no_levels", LevelsIn(u.graph) == 0);

    CompletionReport report;
    auto out = Complete(u, report);
    h.check("the_request_count_becomes_represented_levels", LevelsIn(u.graph) == 2, std::to_string(LevelsIn(u.graph)));
    h.check("the_generated_levels_carry_the_storeys_plain_names_not_level_numbers", [&] {
      std::vector<std::string> names; for (const auto& p : u.graph.parts) if (p.role == PartRole::Level) names.push_back(p.name);
      std::sort(names.begin(), names.end());
      return names == std::vector<std::string>{"First Floor", "Ground Floor"};
    }(), [&] { std::string s; for (const auto& p : u.graph.parts) if (p.role == PartRole::Level) s += p.name + "; "; return s; }());
    h.check("storey_envelope_is_now_the_chosen_provider", out.construction.provider_id == "storey-envelope", out.construction.provider_id);
    h.check("the_planner_can_now_require_a_space_layout",
            out.system.requiresCapability("spatial.space-layout/v1"));
    h.check("the_space_layout_is_no_longer_unsupported",
            std::find(out.unsupported_requirements.begin(), out.unsupported_requirements.end(), "spatial.space-layout/v1") == out.unsupported_requirements.end());

    // ---- 4. provenance: derived from a user-stated count, never user-stated
    int derived = 0, user_stated = 0;
    for (const auto& p : u.graph.parts)
      if (p.role == PartRole::Level) {
        if (p.provenance == Provenance::Derived) ++derived;
        if (p.provenance == Provenance::UserStated) ++user_stated;
      }
    h.check("generated_levels_are_derived", derived == 2, std::to_string(derived));
    h.check("generated_levels_are_never_marked_user_stated", user_stated == 0, std::to_string(user_stated));
    h.check("each_generated_level_names_the_constraint_it_came_from", [&] {
      for (const auto& p : u.graph.parts)
        if (p.role == PartRole::Level && p.source != "request.constraint.level_count") return false;
      return true;
    }());
    h.check("the_completion_record_has_one_outcome_per_instance", [&] {
      int n = 0;
      for (const auto& o : report.outcomes) if (o.slot_id.rfind("levels#", 0) == 0 && o.added) ++n;
      return n == 2;
    }(), std::to_string(report.outcomes.size()) + " outcomes");

    // ---- 5. identity and ordering
    h.check("generated_levels_have_distinct_stable_ids", [&] {
      std::vector<std::string> ids;
      for (const auto& p : u.graph.parts) if (p.role == PartRole::Level) ids.push_back(p.id);
      std::sort(ids.begin(), ids.end());
      return ids.size() == 2 && ids[0] != ids[1] && !ids[0].empty();
    }());
    h.check("the_levels_are_ordered_relative_to_one_another", [&] {
      for (const auto& r : out.system.relations)
        if (r.type == "above" || r.type == "below") return true;
      return false;
    }());
  }

  // ---- 5b. the model's one floor part and the request's two (2026-10-15, "make two floor house"): the level NEXA adds is
  //      named as the storey above it and stands in the same system as the model's floor, not under the first system
  {
    auto g = RoomsButNoLevels("make two floor house");
    g.systems.push_back({"floors_system", "Floors", ""});
    PhysicalPart floors; floors.id = "floors"; floors.name = "Floors"; floors.role = PartRole::Level; floors.count = 1; floors.system = "floors_system";
    g.parts.push_back(floors);
    auto u = Validate(g);
    CompletionReport report; Complete(u, report);
    const PhysicalPart* added = nullptr; for (const auto& p : u.graph.parts) if (p.role == PartRole::Level && p.id != "floors") added = &p;
    h.check("a_level_added_beside_the_models_floor_is_named_first_floor_and_stands_with_it",
            LevelsIn(u.graph) == 2 && added && added->name == "First Floor" && added->system == "floors_system",
            added ? added->name + " in " + added->system : std::string("none added; levels ") + std::to_string(LevelsIn(u.graph)));
  }

  // ---- 6. the same request twice gives the same levels
  {
    auto a = RoomsButNoLevels("Create a two-storey family home with three bedrooms, a kitchen and two bathrooms.");
    auto b = a;
    auto ua = Validate(a), ub = Validate(b);
    CompletionReport ra, rb;
    Complete(ua, ra); Complete(ub, rb);
    std::vector<std::string> ia, ib;
    for (const auto& p : ua.graph.parts) if (p.role == PartRole::Level) ia.push_back(p.id + "/" + p.name);
    for (const auto& p : ub.graph.parts) if (p.role == PartRole::Level) ib.push_back(p.id + "/" + p.name);
    h.check("the_same_request_produces_the_same_levels", ia == ib);
  }

  // ---- 7. counts other than two
  {
    for (int want : {1, 3, 4}) {
      auto g = RoomsButNoLevels(want == 1 ? "Create a one-storey family home with a kitchen."
                              : want == 3 ? "Create a three-storey family home with a kitchen."
                                          : "Create a four-storey family home with a kitchen.");
      auto u = Validate(g);
      CompletionReport report;
      Complete(u, report);
      h.check("a_request_for_" + std::to_string(want) + "_levels_gets_exactly_that_many",
              LevelsIn(u.graph) == want, std::to_string(LevelsIn(u.graph)));
    }
  }

  // ---- 8. names the request gave are kept; otherwise the provider numbers them
  {
    auto g = RoomsButNoLevels("Create a home with a ground floor and a first floor and a kitchen.");
    auto u = Validate(g);
    CompletionReport report;
    Complete(u, report);
    std::vector<std::string> names;
    for (const auto& p : u.graph.parts) if (p.role == PartRole::Level) names.push_back(p.name);
    h.check("the_requests_own_level_names_are_kept", names.size() == 2
            && std::find(names.begin(), names.end(), "ground floor") != names.end()
            && std::find(names.begin(), names.end(), "first floor") != names.end(),
            names.empty() ? "none" : names[0] + (names.size() > 1 ? ", " + names[1] : ""));
  }

  // ---- 9. an aggregate level part is separated before anything is counted
  {
    auto g = RoomsButNoLevels("Create a two-storey family home with a kitchen.");
    PhysicalPart floors; floors.id = "floors"; floors.name = "Floors"; floors.system = "structure";
    floors.role = PartRole::Level; floors.count = 2;
    g.parts.push_back(floors);
    auto u = Validate(g);
    CompletionReport report;
    Complete(u, report);
    h.check("one_part_standing_for_two_levels_becomes_two_levels", LevelsIn(u.graph) == 2, std::to_string(LevelsIn(u.graph)));
    h.check("an_aggregate_plus_a_new_level_does_not_make_three", LevelsIn(u.graph) != 3);
    h.check("the_separation_is_recorded", [&] {
      for (const auto& o : report.outcomes) if (o.slot_id == "levels#aggregate") return true;
      return false;
    }());
  }

  // ---- 10. a contradictory request generates nothing and is reported
  {
    auto g = RoomsButNoLevels("Create a two-storey home with a ground floor, a first floor and a second floor.");
    auto u = Validate(g);
    CompletionReport report;
    Complete(u, report);
    h.check("a_contradictory_level_requirement_generates_no_levels", LevelsIn(u.graph) == 0, std::to_string(LevelsIn(u.graph)));
  }

  // ---- 11. more levels than asked for are reported and nothing is deleted
  {
    auto g = RoomsButNoLevels("Create a two-storey family home with a kitchen.");
    for (const char* n : {"Basement", "Ground Floor", "First Floor", "Attic"}) {
      PhysicalPart p; p.id = std::string("lvl_") + n; p.name = n; p.system = "structure"; p.role = PartRole::Level;
      g.parts.push_back(p);
    }
    auto u = Validate(g);
    const int before = LevelsIn(u.graph);
    CompletionReport report;
    Complete(u, report);
    h.check("excess_levels_are_never_deleted", LevelsIn(u.graph) >= before, std::to_string(LevelsIn(u.graph)));
    h.check("excess_levels_are_reported", [&] {
      for (const auto& d : u.diagnostics) if (d.code == "LEVEL_COUNT_EXCEEDED") return true;
      return false;
    }());
  }

  // ---- 12. eligibility is NOT construction: levels existing must excuse nothing
  {
    auto g = RoomsButNoLevels("Create a two-storey family home with three bedrooms, a kitchen and two bathrooms.");
    auto u = Validate(g);
    CompletionReport report;
    auto out = Complete(u, report);
    const auto admission = nexa::application::admitConstruction(u, out);
    h.check("levels_alone_do_not_admit_construction", !admission.accepted, admission.message().substr(0, 150));
    h.check("what_is_still_missing_is_still_named", !admission.reasons.empty());
  }

  // ---- 13. the owner's second brief (2026-10-30, checkpoint 3), on the saved answers in argv[2]
  //      (qa/tests/fixtures/owner-briefs-20261030). The answer that built the first brief, given the second sentence and
  //      planned as the CLI plans it: with the head read from the same phrase as the name ("house"), every check of the
  //      understanding holds, so the builder's "the floor stands on ..." is taken (provenance derived) and the support
  //      path reaches the foundation. While the head was "roadside", the same graph failed the subject check, the
  //      choice was held back, and the gate said "no chain of 'supports' leads from the top storey down to the
  //      foundation" - two reasons for one fault. The answer the live model gave the second brief (11:30) is still
  //      refused for what is wrong in it - systems listed as parts - and no longer for its name.
  if (argc > 2) {
    const std::filesystem::path dir = argv[2];
    const std::string second = "I want a 3 BHK duplex house facing east on a roadside 30 by 40 feet plot for 5 people, budget 45 lakh";
    auto loadAs = [&](const char* file, const std::string& sentence, nexa::application::UnderstandingResult& u) {
      nexa::application::NexaApplication app(nullptr);
      if (!app.load((dir / file).string(), u)) return false;
      if (!sentence.empty()) {   // only the sentence and the name change, as the control of that morning changed them
        u.validated.graph.source_prompt = sentence;
        u.validated.graph.requested_subject = anchorFor(sentence).requested_subject;
        u.validated.graph.subject = u.validated.graph.requested_subject;
      }
      return true;
    };
    auto planAsTheCliDoes = [&](nexa::application::UnderstandingResult& u, CompletionReport& report) {
      WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
      return service.planWithCompletion(u.validated, {}, nexa::planning::vocabulary::wordsOf(u.validated.graph.source_prompt), report, 1);
    };
    nexa::application::UnderstandingResult first;
    const bool loaded = loadAs("first-brief-answer-20261029-2024.json", second, first);
    h.check("13_the_first_briefs_answer_loads", loaded, (dir / "first-brief-answer-20261029-2024.json").string());
    if (loaded) {
      CompletionReport report;
      PlanOutcome out = planAsTheCliDoes(first, report);   // admission writes its finding into the outcome
      const auto admission = nexa::application::admitConstruction(first.validated, out);
      bool standsOn = false, supportPresent = false;
      for (const auto& r : first.validated.graph.relationships) {
        const PhysicalPart* from = first.validated.graph.part(r.from);
        if (from && from->role == PartRole::Level && r.type == RelationType::RealizedBy && r.provenance == Provenance::Derived) standsOn = true;
      }
      for (const auto& p : out.gate.present) if (p.find("support path") != std::string::npos) supportPresent = true;
      h.check("13_the_second_brief_on_that_answer_takes_the_floors_footing_and_has_its_support_path",
              out.gate.passed && supportPresent && standsOn, out.gate.passed ? "passed" : "missing: " + (out.gate.missing.empty() ? std::string() : out.gate.missing.front()));
      h.check("13_and_it_is_admitted", admission.accepted, admission.message().substr(0, 300));
    }
    nexa::application::UnderstandingResult live;
    const bool liveLoaded = loadAs("second-brief-answer-20261030-1130.json", "", live);
    h.check("13_the_live_answer_loads", liveLoaded);
    if (liveLoaded) {
      const auto checked = Validator().validate(live.validated.graph, true, anchorFor(live.validated.graph).expectations());
      bool drift = false, systemAsPart = false;
      for (const auto& d : checked.diagnostics) { if (d.code == "SUBJECT_DRIFT") drift = true; if (d.code == "SYSTEM_AS_PART") systemAsPart = true; }
      CompletionReport report;
      PlanOutcome out = planAsTheCliDoes(live, report);
      const auto admission = nexa::application::admitConstruction(live.validated, out);
      h.check("13_the_live_answer_is_no_longer_called_drift", !drift);
      h.control("13_the_live_answer_is_still_refused_for_what_is_wrong_in_it", !admission.accepted && systemAsPart, admission.message().substr(0, 300));
    }
  }

  // ---- 14. the owner's second brief, designed from (2026-10-30, the owner's direction of 12:10). The brief read with the
  //      shipped vocabulary and the definitions published sources give ("BHK": bedroom, hall and kitchen, a hall being the
  //      living room; "duplex": two floors joined by a stair inside), and no word learned on any machine. The answer that
  //      built the first brief becomes a house of two floors with a staircase between them, three bedrooms, the answer's
  //      Living Room as the hall and its Kitchen - each said with where its number came from - and the rooms the model put
  //      under the Living Room are laid out as rooms of their own, which is said too. The first brief's own sentence asks
  //      nothing of the design and plans as it did.
  if (argc > 3) {
    namespace br = nexa::application::brief;
    const std::filesystem::path dir = argv[2], vocabDir = argv[3];
    const br::Vocabulary vocab = br::Vocabulary::load(vocabDir / nexa::knowledge::kBriefVocabularyFile);
    br::LearnedWords words;
    const bool defined = words.loadDefinitions(vocabDir / nexa::knowledge::kBriefDefinitionsFile);
    h.check("14_the_vocabulary_and_the_definitions_load", vocab.loaded() && defined);
    const std::string second = "I want a 3 BHK duplex house facing east on a roadside 30 by 40 feet plot for 5 people, budget 45 lakh";
    auto designFrom = [&](const std::string& sentence, nexa::application::UnderstandingResult& u, CompletionReport& report, bool readTheBrief = true) {
      nexa::application::NexaApplication app(nullptr);
      if (!app.load((dir / "first-brief-answer-20261029-2024.json").string(), u)) return PlanOutcome{};
      if (!sentence.empty()) {
        u.validated.graph.source_prompt = sentence;
        u.validated.graph.requested_subject = anchorFor(sentence).requested_subject;
        u.validated.graph.subject = u.validated.graph.requested_subject;
      }
      WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
      if (readTheBrief) service.useBriefReader([&](const std::string& s) { return br::briefRead(s, vocab, words); });
      return service.planWithCompletion(u.validated, {}, nexa::planning::vocabulary::wordsOf(u.validated.graph.source_prompt), report, 1);
    };
    {
      nexa::application::UnderstandingResult u; CompletionReport report;
      PlanOutcome out = designFrom(second, u, report);
      const auto admission = nexa::application::admitConstruction(u.validated, out);
      const PhysicalGraph& g = u.validated.graph;
      int levels = 0, bedrooms = 0, halls = 0, kitchens = 0, extraHalls = 0;
      std::vector<std::string> levelIds;
      for (const auto& p : g.parts) {
        if (p.role == PartRole::Level) { ++levels; levelIds.push_back(p.id); }
        if (p.role != PartRole::Space) continue;
        if (nexa::planning::vocabulary::holdsAll(p.name, "bedroom")) bedrooms += p.count;
        if (nexa::planning::vocabulary::holdsAll(p.name, "living room")) halls += p.count;
        if (nexa::planning::vocabulary::holdsAll(p.name, "hall")) extraHalls += p.count;
        if (nexa::planning::vocabulary::holdsAll(p.name, "kitchen")) kitchens += p.count;
      }
      bool stairJoinsBoth = false;
      for (const auto& p : g.parts) {
        if (p.role != PartRole::Circulation) continue;
        int joined = 0; for (const auto& l : levelIds) for (const auto& r : g.relationships) if (r.type == RelationType::Connects && ((r.from == p.id && r.to == l) || (r.to == p.id && r.from == l))) ++joined;
        if (joined >= 2) stairJoinsBoth = true;
      }
      h.check("14_the_brief_is_read_into_the_understanding", g.brief.level_count == 2 && g.brief.level_by == "document" && g.brief.spaces.size() == 3,
              std::to_string(g.brief.level_count) + " floors, " + std::to_string(g.brief.spaces.size()) + " kinds");
      h.check("14_duplex_gives_two_floors_and_a_staircase_joining_them", levels == 2 && stairJoinsBoth, std::to_string(levels) + " floors");
      h.check("14_3_bhk_gives_three_bedrooms_the_living_room_as_the_hall_and_one_kitchen", bedrooms == 3 && halls == 1 && extraHalls == 0 && kitchens == 1,
              std::to_string(bedrooms) + " bedrooms, " + std::to_string(halls) + " living, " + std::to_string(extraHalls) + " halls, " + std::to_string(kitchens) + " kitchens");
      h.check("14_and_it_is_built_and_admitted", out.ok && out.gate.passed && admission.accepted, out.ok ? (out.gate.missing.empty() ? admission.message().substr(0, 300) : out.gate.missing.front()) : out.detail);
      int bedroomRegions = 0;
      if (out.plan.solver_report.is_object() && out.plan.solver_report.contains("space_layout"))
        for (const auto& r : out.plan.solver_report.at("space_layout").at("regions")) if (nexa::planning::vocabulary::holdsAll(r.value("name", std::string()), "bedroom")) ++bedroomRegions;
      h.check("14_three_bedrooms_are_laid_out", bedroomRegions == 3, std::to_string(bedroomRegions));
      // which floor each room is on, where nobody said: NEXA's convention for a home, said as one
      int livingOn = -1, kitchenOn = -1, bedroomsLow = 99, bedroomsHigh = -1;
      if (out.plan.solver_report.is_object() && out.plan.solver_report.contains("space_layout"))
        for (const auto& r : out.plan.solver_report.at("space_layout").at("regions")) {
          const std::string name = r.value("name", std::string()); const int level = r.value("level", -1);
          if (nexa::planning::vocabulary::holdsAll(name, "living room")) livingOn = level;
          if (nexa::planning::vocabulary::holdsAll(name, "kitchen")) kitchenOn = level;
          if (nexa::planning::vocabulary::holdsAll(name, "bedroom")) { bedroomsLow = std::min(bedroomsLow, level); bedroomsHigh = std::max(bedroomsHigh, level); }
        }
      bool floorsSaid = false;
      for (const auto& a : out.plan.assumed) if (a.is_object() && a.value("what", std::string()) == "which floor each room is on") floorsSaid = true;
      h.check("14_the_living_room_and_kitchen_stand_on_the_floor_people_enter_the_bedrooms_above_and_that_is_said",
              livingOn == 0 && kitchenOn == 0 && bedroomsLow == 1 && bedroomsHigh == 1 && floorsSaid,
              "living " + std::to_string(livingOn) + ", kitchen " + std::to_string(kitchenOn) + ", bedrooms " + std::to_string(bedroomsLow) + "-" + std::to_string(bedroomsHigh));
      std::string said; for (const auto& l : report.lines()) said += l + " | ";
      h.check("14_where_each_number_came_from_is_said", said.find("bhk") != std::string::npos && said.find("duplex") != std::string::npos && said.find("L&T Realty") != std::string::npos, said.substr(0, 400));
      bool nestedSaid = false;
      for (const auto& a : out.plan.assumed) if (a.is_object() && a.value("what", std::string()) == "rooms inside rooms") nestedSaid = true;
      h.check("14_the_rooms_the_model_put_inside_the_living_room_stand_on_their_own_and_that_is_said", nestedSaid);
    }
    {
      nexa::application::UnderstandingResult u, before; CompletionReport report, reportBefore;
      const PlanOutcome out = designFrom("", u, report);
      const PlanOutcome was = designFrom("", before, reportBefore, false);
      int levels = 0; for (const auto& p : u.validated.graph.parts) if (p.role == PartRole::Level) ++levels;
      bool same = out.plan.entities.size() == was.plan.entities.size();
      for (std::size_t i = 0; same && i < out.plan.entities.size(); ++i)
        same = out.plan.entities[i].key == was.plan.entities[i].key && out.plan.entities[i].components == was.plan.entities[i].components;
      h.check("14_the_first_briefs_own_sentence_asks_nothing_of_the_design_and_plans_as_before",
              u.validated.graph.brief.empty() && out.ok && out.gate.passed && levels == 1 && same,
              std::to_string(out.plan.entities.size()) + " pieces against " + std::to_string(was.plan.entities.size()) + ", " + std::to_string(levels) + " floors");
    }
  }

  // ---- 15. rooms of a kind the brief asks for, when the answer has too many or too few (2026-10-30): a plain copy the
  //      model alone named ("Bedroom 4") is taken out; a room named as one of its own ("Master Bedroom") stays, and so
  //      does one the person named; too few are added under the person's word, said with where the number came from
  {
    auto graphWith = [](std::vector<std::pair<std::string, Provenance>> rooms) {
      PhysicalGraph g; g.subject = "House"; g.requested_subject = "house"; g.source_prompt = "a house";
      g.systems = {{"structure", "Structure", ""}};
      int n = 0;
      for (const auto& [name, prov] : rooms) { PhysicalPart p; p.id = "room_" + std::to_string(++n); p.name = name; p.system = "structure"; p.role = PartRole::Space; p.provenance = prov; g.parts.push_back(p); }
      return g;
    };
    nexa::planning::CompletionDemand d;
    d.slot_id = "space:bedroom"; d.role = "space"; d.fills_with = "bedroom"; d.names = {"bedroom"}; d.required = 3; d.basis = "your \"3 bhk\"";
    {
      PhysicalGraph g = graphWith({{"Master Bedroom", Provenance::ModelInferred}, {"Bedroom 2", Provenance::ModelInferred}, {"Bedroom 3", Provenance::ModelInferred}, {"Bedroom 4", Provenance::ModelInferred}});
      d.represented = 4; CompletionReport r; nexa::application::completeDemands(g, {d}, r);
      bool master = false, fourth = false; for (const auto& p : g.parts) { if (p.name == "Master Bedroom") master = true; if (p.name == "Bedroom 4") fourth = true; }
      h.check("15_a_plain_copy_beyond_the_persons_number_is_taken_out_and_a_room_named_as_its_own_stays", master && !fourth && g.parts.size() == 3 && !r.lines().empty() && r.lines().front().find("Bedroom 4") != std::string::npos,
              r.lines().empty() ? std::string("nothing said") : r.lines().front());
    }
    {
      PhysicalGraph g = graphWith({{"Bedroom 1", Provenance::UserStated}, {"Bedroom 2", Provenance::UserStated}, {"Bedroom 3", Provenance::UserStated}, {"Bedroom 4", Provenance::UserStated}});
      d.represented = 4; CompletionReport r; nexa::application::completeDemands(g, {d}, r);
      h.check("15_a_room_the_person_named_is_never_taken_out", g.parts.size() == 4, std::to_string(g.parts.size()) + " rooms");
    }
    {
      PhysicalGraph g = graphWith({{"Master Bedroom", Provenance::ModelInferred}});
      d.represented = 1; CompletionReport r; nexa::application::completeDemands(g, {d}, r);
      int bedrooms = 0; for (const auto& p : g.parts) bedrooms += p.count;
      h.check("15_too_few_takes_the_persons_number_and_says_where_it_came_from", bedrooms == 3 && !r.lines().empty() && r.lines().front().find("3 bhk") != std::string::npos,
              std::to_string(bedrooms) + " / " + (r.lines().empty() ? std::string("nothing said") : r.lines().front()));
    }
  }

  // ---- 16. a room that is the answer's own name for a group of its rooms (2026-10-30, the owner's second brief in the app:
  //      the live 7B answer of 15:39, kept as second-brief-answer-20261030-1539.json). The answer has a system "Interior
  //      Spaces" holding the bedrooms, the kitchen, the bathroom and the living room, and a part of the same name; the
  //      layout built that part as one more room beside the kitchen, with a door, a light and a switch. It is the group's
  //      name: not laid out, an entity with nothing drawn of its own, and said. Controls: with the system named otherwise,
  //      or the part named by a kind of its own, it is laid out as a room as before.
  if (argc > 2) {
    const std::filesystem::path dir = argv[2];
    auto planIt = [&](nexa::application::UnderstandingResult& u) {
      CompletionReport report;
      WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
      return service.planWithCompletion(u.validated, {}, nexa::planning::vocabulary::wordsOf(u.validated.graph.source_prompt), report, 1);
    };
    auto regionsNamed = [](const PlanOutcome& out, const std::string& words) {
      int n = 0;
      if (out.plan.solver_report.is_object() && out.plan.solver_report.contains("space_layout"))
        for (const auto& r : out.plan.solver_report.at("space_layout").at("regions")) if (nexa::planning::vocabulary::holdsAll(r.value("name", std::string()), words)) ++n;
      return n;
    };
    nexa::application::UnderstandingResult live;
    nexa::application::NexaApplication app(nullptr);
    const bool loaded = app.load((dir / "second-brief-answer-20261030-1539.json").string(), live);
    h.check("16_the_live_answer_of_15_39_loads", loaded, (dir / "second-brief-answer-20261030-1539.json").string());
    if (loaded) {
      nexa::application::UnderstandingResult otherSystem = live, kindOfItsOwn = live;
      const PlanOutcome out = planIt(live);
      bool standsWithNothingDrawn = false, said = false;
      for (const auto& e : out.plan.entities)
        if (e.key == "interior_spaces_2") standsWithNothingDrawn = e.components.is_object() && e.components.value("stand_in", true) == false && !e.components.contains("geometry");
      for (const auto& a : out.plan.assumed) if (a.is_object() && a.value("what", std::string()) == "rooms named as a group") said = true;
      h.check("16_the_group_is_not_laid_out_as_a_room", out.ok && regionsNamed(out, "interior spaces") == 0,
              out.ok ? std::to_string(regionsNamed(out, "interior spaces")) + " regions" : out.detail);
      h.check("16_it_stands_as_a_part_with_nothing_drawn_of_its_own_and_that_is_said", standsWithNothingDrawn && said);
      h.check("16_its_rooms_are_laid_out", regionsNamed(out, "bedroom") == 3 && regionsNamed(out, "kitchen") == 1 && regionsNamed(out, "bathroom") == 1 && regionsNamed(out, "living room") == 1,
              std::to_string(regionsNamed(out, "bedroom")) + " bedrooms, " + std::to_string(regionsNamed(out, "kitchen")) + " kitchens");
      for (auto& s : otherSystem.validated.graph.systems) if (s.id == "interior_spaces") s.name = "Rooms Of The House";
      const PlanOutcome renamed = planIt(otherSystem);
      h.control("16_with_its_system_named_otherwise_it_is_laid_out_as_a_room_as_before", renamed.ok && regionsNamed(renamed, "interior spaces") == 1);
      for (auto& s : kindOfItsOwn.validated.graph.systems) if (s.id == "interior_spaces") s.name = "Family Lounge";
      for (auto& p : kindOfItsOwn.validated.graph.parts) if (p.id == "interior_spaces_2") p.name = "Family Lounge";
      const PlanOutcome lounge = planIt(kindOfItsOwn);
      h.control("16_a_room_named_like_its_system_by_a_kind_of_its_own_is_laid_out", lounge.ok && regionsNamed(lounge, "family lounge") == 1);
    }
  }

  return h.finish(argc > 1 ? argv[1] : "level-completion-result.json");
}
