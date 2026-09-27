// Phase 10 — premium product experience, the parts of it that live in the core. Frozen before the run.
//
// The roadmap's list for this phase: a minimal interface, smooth camera and transitions, search, explode to
// inventory, timeline scrubbing, part inspection, conversational edit history, progressive creation indicators,
// simple mode by default, and advanced technical descent only when asked for.
//
// Everything except the interface itself and camera smoothing is a question about the world, so it is proven here
// without a renderer. The interface and the camera are proven in the engine.
#include <cmath>
#include <string>
#include <vector>

#include "nexa/interaction/experience.hpp"
#include "nexa/interaction/modification.hpp"
#include "nexa/runtime/kernel.hpp"
#include "../support/harness.hpp"

using nexa::foundation::Id;
using nexa::foundation::Json;
using nexa::foundation::metres;
using nexa::foundation::PropertyBag;
using namespace nexa::interaction;
using nexa::world::World;

struct Scene { World world{"experience"}; Id root = 0, chair = 0, seat = 0, legs[3] = {0, 0, 0}, table = 0; };

static Scene scene() {
  Scene s;
  s.root = s.world.addEntity("room", "physical.assembly");
  s.chair = s.world.addEntity("chair", "physical.assembly", s.root);
  s.table = s.world.addEntity("table", "physical.assembly", s.root);
  s.world.entity(s.table).local.position = {2.0, 0.0, 0.0};
  s.seat = s.world.addEntity("seat", "physical.part", s.chair);
  PropertyBag g;
  g.set("primitive", std::string("box")); g.set("x", metres(0.45)); g.set("y", metres(0.40)); g.set("z", metres(0.05));
  s.world.addComponent(s.seat, "geometry", g);
  PropertyBag m; m.set("name", std::string("oak"));
  s.world.addComponent(s.seat, "material", m);
  s.world.entity(s.chair).state.set("seat_height_m", 0.45);
  for (int i = 0; i < 3; ++i) {
    s.legs[i] = s.world.addEntity("leg " + std::to_string(i + 1), "physical.part", s.chair);
    PropertyBag lg; lg.set("primitive", std::string("cylinder")); lg.set("radius", metres(0.02)); lg.set("height", metres(0.43));
    s.world.addComponent(s.legs[i], "geometry", lg);
    s.world.entity(s.legs[i]).local.position = {0.15 * (i - 1), 0.15, 0.0};
    s.world.addRelation(nexa::world::RelationType::Supports, s.legs[i], s.seat);
    nexa::world::DependencyRule r;
    r.source_entity = s.chair; r.source_path = "state.seat_height_m";
    r.dependent_entity = s.legs[i]; r.dependent_path = "component:geometry.height";
    r.factor = 1.0; r.offset = -0.02;
    s.world.addDependency(r);
  }
  s.world.addBehaviour(s.seat, nexa::world::BehaviourType::Oscillate, "wobble_deg", {{"amplitude", 2.0}, {"period_s", 1.0}});
  return s;
}

int main(int argc, char** argv) {
  nexa::test::Harness h;

  // ---- search
  {
    Scene s = scene();
    auto exact = search(s.world, "seat");
    h.check("P10_1_search_puts_the_exact_name_first",
            !exact.empty() && exact.front().entity == s.seat && std::fabs(exact.front().score - 1.0) < 1e-12);
    auto partial = search(s.world, "leg");
    h.check("P10_2_search_finds_every_part_that_matches", partial.size() == 3);
    auto byKind = search(s.world, "physical.part");
    h.check("P10_3_search_finds_things_by_what_they_are", byKind.size() == 4);
    auto messy = search(s.world, "  SEAT  ");
    h.check("P10_4_search_ignores_case_and_spacing", !messy.empty() && messy.front().entity == s.seat);
    auto limited = search(s.world, "physical", 2);
    h.check("P10_5_search_respects_a_limit", limited.size() == 2);
    h.control("F10_1_search_invents_nothing", search(s.world, "chandelier").empty() && search(s.world, "").empty());
  }

  // ---- explode to inventory
  {
    Scene s = scene();
    const auto before = s.world.contentHash();
    auto items = inventory(s.world);
    h.check("P10_6_inventory_groups_parts_by_what_they_are",
            items.size() == 2 && items.front().kind == "physical.part" && items.front().count == 4);
    h.check("P10_7_inventory_offers_examples_to_show", !items.front().examples.empty() && items.front().examples.size() <= 5);
    auto offsets = explodeOffsets(s.world, 1.0);
    h.check("P10_8_every_part_gets_an_explode_offset", offsets.size() == s.world.entities().size());
    const auto rootOffset = offsets.at(s.root);
    h.check("P10_9_the_whole_thing_itself_does_not_move",
            std::fabs(rootOffset.x) < 1e-12 && std::fabs(rootOffset.y) < 1e-12 && std::fabs(rootOffset.z) < 1e-12);
    const auto legOffset = offsets.at(s.legs[0]);
    h.check("P10_10_parts_move_away_from_what_holds_them",
            std::sqrt(legOffset.x * legOffset.x + legOffset.y * legOffset.y + legOffset.z * legOffset.z) > 0.9);
    const auto seatOffset = offsets.at(s.seat);
    h.check("P10_11_parts_sitting_on_their_parents_origin_are_fanned_out_not_overlapped",
            std::fabs(seatOffset.x) + std::fabs(seatOffset.y) > 1e-9);
    h.check("P10_12_exploding_is_a_view_and_changes_nothing", s.world.contentHash() == before);
    h.control("F10_2_no_explosion_means_no_offsets", explodeOffsets(s.world, 0.0).empty());
  }

  // ---- part inspection, simple by default
  {
    Scene s = scene();
    auto simple = inspect(s.world, s.seat);
    std::string text;
    for (const auto& l : simple.lines) text += l + "\n";
    h.check("P10_13_inspection_answers_in_ordinary_words",
            simple.found && text.find("This is the seat") != std::string::npos &&
            text.find("Material: oak") != std::string::npos &&
            text.find("part of the chair") != std::string::npos);
    h.check("P10_14_inspection_says_what_moves_over_time", text.find("moves over time") != std::string::npos);
    h.check("P10_15_inspection_says_what_it_is_connected_to", text.find("connected to 3") != std::string::npos);
    static const char* kTechnical[] = {"entity id", "component ", "state.", "behaviour ", "rule "};
    bool leaked = false;
    for (const char* term : kTechnical) if (text.find(term) != std::string::npos) leaked = true;
    h.check("P10_16_simple_mode_shows_nothing_technical", !leaked);

    auto technical = inspect(s.world, s.legs[0], Detail::Technical);
    std::string deep;
    for (const auto& l : technical.lines) deep += l + "\n";
    h.check("P10_17_advanced_descent_is_available_when_asked",
            deep.find("--- technical ---") != std::string::npos &&
            deep.find("entity id") != std::string::npos &&
            deep.find("component ") != std::string::npos &&
            deep.find("rule ") != std::string::npos);
    h.check("P10_18_advanced_descent_still_starts_with_the_plain_answer",
            technical.lines.front().find("This is the leg 1") != std::string::npos);
    h.control("F10_3_inspecting_something_that_is_not_there_finds_nothing", !inspect(s.world, 9999).found);
  }

  // ---- timeline scrubbing
  {
    Scene s = scene();
    nexa::runtime::WorldKernel kernel(s.world, 1);
    const auto before = kernel.view().contentHash();
    kernel.clock().seek(0.25);
    const auto atQuarter = kernel.dynamicStateAt(kernel.clock().time());
    kernel.clock().seek(0.75);
    const auto atThreeQuarters = kernel.dynamicStateAt(kernel.clock().time());
    double a = 0.0, b = 0.0;
    const auto* pa = atQuarter.at(s.seat).find("wobble_deg");
    const auto* pb = atThreeQuarters.at(s.seat).find("wobble_deg");
    if (pa) nexa::foundation::propertyNumber(*pa, a);
    if (pb) nexa::foundation::propertyNumber(*pb, b);
    h.check("P10_19_scrubbing_the_timeline_shows_different_states", std::fabs(a - b) > 1e-6);
    kernel.clock().seek(0.25);
    const auto again = kernel.dynamicStateAt(kernel.clock().time());
    double c = 0.0;
    const auto* pc = again.at(s.seat).find("wobble_deg");
    if (pc) nexa::foundation::propertyNumber(*pc, c);
    h.check("P10_20_scrubbing_back_returns_the_same_state", std::fabs(a - c) < 1e-12);
    h.check("P10_21_scrubbing_never_changes_the_world", kernel.view().contentHash() == before);
  }

  // ---- conversational edit history
  {
    Scene s = scene();
    nexa::runtime::WorldKernel kernel(s.world, 1);
    EditHistory history;
    ModificationEngine engine(kernel.view());
    auto say = [&](const char* words, const Json& spec) {
      ModificationRequest request = ModificationRequest::fromJson(spec);
      Proposal p = engine.propose(request);
      bool changed = false;
      std::uint64_t transaction = 0;
      if (p.ok && p.touchesTheWorld()) {
        auto applied = kernel.submit(p.changes);
        changed = applied.ok();
        if (changed) transaction = applied.value().transaction_number;
      }
      history.record(words, p.explanation, transaction, changed);
      return p.ok;
    };
    const bool first = say("make the seat wider", Json{{"schema", "nexa.modification.v1"}, {"action", "set-number"},
                                                       {"target", "seat"}, {"path", "component:geometry.y"}, {"number", 0.55}});
    const bool second = say("show me just the chair", Json{{"schema", "nexa.modification.v1"}, {"action", "isolate"}, {"target", "chair"}});
    const bool third = say("rename the seat", Json{{"schema", "nexa.modification.v1"}, {"action", "rename"},
                                                    {"target", "seat"}, {"text", "wide seat"}});
    h.check("P10_22_every_instruction_is_remembered_in_order",
            first && second && third && history.size() == 3 &&
            history.entries()[0].said == "make the seat wider" && history.entries()[2].said == "rename the seat");
    h.check("P10_23_history_records_what_the_system_said_it_would_do", !history.entries()[0].explanation.empty());
    h.check("P10_24_history_separates_world_changes_from_view_changes",
            history.entries()[0].changed_the_world && !history.entries()[1].changed_the_world &&
            history.entries()[2].changed_the_world);
    kernel.undo();
    h.check("P10_25_undo_moves_the_history_cursor_and_marks_the_instruction",
            history.markUndone() && history.entries()[2].undone && history.cursor() == 2);
    h.check("P10_26_the_shown_history_marks_undone_instructions",
            history.asLines().size() == 3 && history.asLines()[2].rfind("(undone)", 0) == 0);
    kernel.redo();
    h.check("P10_27_redo_moves_the_cursor_back", history.markRedone() && !history.entries()[2].undone);
    kernel.undo();
    history.markUndone();
    say("make it taller", Json{{"schema", "nexa.modification.v1"}, {"action", "set-state"},
                               {"target", "chair"}, {"key", "seat_height_m"}, {"number", 0.5}});
    h.check("P10_28_a_new_instruction_after_undoing_discards_what_was_undone",
            history.size() == 3 && history.entries().back().said == "make it taller");
    EditHistory empty;
    h.control("F10_4_nothing_said_means_nothing_to_undo", !empty.markUndone() && !empty.markRedone());
  }

  // ---- progressive creation indicators
  {
    CreationProgress progress;
    progress.stage = "semantic parts"; progress.stages_done = 3; progress.stages_total = 9;
    progress.parts_so_far = 42; progress.work_pending = 5;
    h.check("P10_29_progress_reads_as_a_sentence_a_person_understands",
            progress.line().find("Building semantic parts") != std::string::npos &&
            progress.line().find("3 of 9") != std::string::npos &&
            progress.line().find("42 parts") != std::string::npos);
    h.check("P10_30_progress_has_a_fraction_for_a_bar", std::fabs(progress.fraction() - 3.0 / 9.0) < 1e-12);
    CreationProgress done;
    done.finished = true; done.parts_so_far = 54; done.stages_total = 9; done.stages_done = 9;
    h.check("P10_31_finished_progress_says_so", done.line().rfind("Finished", 0) == 0 && std::fabs(done.fraction() - 1.0) < 1e-12);
    CreationProgress nothing;
    h.control("F10_5_no_work_means_no_false_progress", std::fabs(nothing.fraction()) < 1e-12);
  }

  return h.finish(argc > 1 ? argv[1] : "experience-result.json");
}
