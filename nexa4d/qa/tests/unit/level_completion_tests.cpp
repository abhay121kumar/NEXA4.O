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
#include <algorithm>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/request_anchor.hpp"
#include "nexa/creation/standard_providers.hpp"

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

  // ---- 2. the frozen failing case: with no level and no request constraint, nothing is eligible
  {
    auto g = RoomsButNoLevels("Create a family home with three bedrooms, a kitchen and two bathrooms.");
    auto u = Validate(g);
    CompletionReport report;
    auto out = Complete(u, report);
    h.check("without_a_stated_level_count_no_level_is_invented", LevelsIn(u.graph) == 0, std::to_string(LevelsIn(u.graph)));
    h.check("without_a_stated_level_count_space_layout_stays_unsupported",
            std::find(out.unsupported_requirements.begin(), out.unsupported_requirements.end(), "spatial.space-layout/v1") != out.unsupported_requirements.end());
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

  return h.finish(argc > 1 ? argv[1] : "level-completion-result.json");
}
