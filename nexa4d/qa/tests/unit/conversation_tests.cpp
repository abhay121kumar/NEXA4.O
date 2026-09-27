// Phase 7, for real: ordinary instructions change a thing that was itself made from an ordinary sentence.
// Frozen before the run.
//
// The stool is created through the real pipeline (interpreter, template provider, synthesis, kernel). Then a person
// speaks to it. Every check is about what happens in the world and what the person is told, never about a prepared
// structured request.
#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include "nexa/creation/synthesis.hpp"
#include "nexa/creation/templates/all.hpp"
#include "nexa/intent/compiler.hpp"
#include "nexa/intent/interpreter.hpp"
#include "nexa/interaction/conversation.hpp"
#include "nexa/planning/capability.hpp"
#include "nexa/runtime/kernel.hpp"
#include "../support/harness.hpp"

using nexa::foundation::Id;
using nexa::world::World;

struct KernelSink final : nexa::creation::IWorldSink {
  nexa::runtime::WorldKernel& kernel;
  explicit KernelSink(nexa::runtime::WorldKernel& k) : kernel(k) {}
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return kernel.submit(cs); }
};

struct Stool {
  nexa::runtime::WorldKernel kernel{World("stool"), 1};
  nexa::creation::SynthesisState state;
  bool ok = false;
  std::uint64_t hashAtStart = 0;
  Id id(const char* key) const { auto it = state.ids.find(key); return it == state.ids.end() ? nexa::foundation::kNoId : it->second; }
  double number(const char* key, const char* path) const { auto v = kernel.view().readNumber(id(key), path); return v ? *v : -999.0; }
};

// what a part is made of, what colour it was painted, and the shape it has: read straight out of the world
static std::string propOf(const Stool& s, const char* key, const char* type, const char* prop) {
  auto cs = s.kernel.view().componentsOf(s.id(key), type);
  if (cs.empty()) return {};
  const auto* v = s.kernel.view().component(cs.front()).props.get<std::string>(prop);
  return v ? *v : std::string{};
}
static std::string materialName(const Stool& s, const char* key) { return propOf(s, key, "material", "name"); }
static std::string colourName(const Stool& s, const char* key) { return propOf(s, key, "material", "colour_name"); }
static std::string primitiveOf(const Stool& s, const char* key) { return propOf(s, key, "geometry", "primitive"); }
static std::string joined(const std::vector<std::string>& lines) {
  std::string out;
  for (const auto& l : lines) { if (!out.empty()) out += ' '; out += l; }
  return out;
}

static std::unique_ptr<Stool> build(const std::string& sentence) {
  auto s = std::make_unique<Stool>();
  nexa::intent::Interpreter interpreter; nexa::intent::IntentCompiler compiler(interpreter);
  auto compiled = compiler.compile(sentence);
  if (!compiled.ok) return s;
  nexa::planning::CapabilityRegistry registry; registry.add(nexa::creation::standardTemplates());
  auto planned = registry.createPlan(compiled.document);
  if (!planned.ok) return s;
  KernelSink sink(s->kernel);
  nexa::creation::UserEdits none;
  nexa::creation::Synthesiser synth(planned.plan, sink, none);
  for (const auto& o : synth.runAll(s->state)) if (!o.ok) return s;
  s->ok = s->state.done();
  s->hashAtStart = s->kernel.view().contentHash();
  return s;
}

// speak, and if a change was proposed, carry it out
struct Said { bool understood = false, applied = false, answer = false; std::string problem; std::vector<std::string> explanation; nexa::interaction::Proposal proposal; };
static Said say(Stool& s, const std::string& words) {
  Said r;
  nexa::interaction::Conversation talk(s.kernel.view());
  auto out = talk.say(words);
  r.understood = out.understood; r.problem = out.problem; r.explanation = out.explanation; r.proposal = out.proposal; r.answer = out.answer;
  if (out.proposal.ok && out.proposal.touchesTheWorld()) r.applied = s.kernel.submit(out.proposal.changes).ok();
  else if (out.proposal.ok && out.proposal.view.present) r.applied = true;
  return r;
}

int main(int argc, char** argv) {
  nexa::test::Harness h;

  // ---- 1. "make the seat wider": the right part, the right property, the right amount, nothing else
  {
    auto sp = build("Make me a three-legged wooden stool about 45 cm high."); Stool& s = *sp;
    h.check("C7_1_the_stool_exists_to_talk_to", s.ok && s.kernel.view().entities().size() == 6);
    const double before = s.number("seat", "component:geometry.radius");
    const auto legBefore = s.kernel.view().entityCanonical(s.id("leg_1"));
    const auto hashBefore = s.kernel.view().contentHash();
    Said r = say(s, "make the seat wider");
    h.check("C7_2_make_the_seat_wider_widens_the_seat", r.understood && r.applied && std::fabs(s.number("seat", "component:geometry.radius") - before * 1.2) < 1e-9, r.problem);
    h.check("C7_3_nothing_else_changed", s.kernel.view().entityCanonical(s.id("leg_1")) == legBefore);
    h.check("C7_4_the_change_was_explained_in_plain_words", !r.explanation.empty() && r.explanation.front().find("width of seat") != std::string::npos,
            r.explanation.empty() ? "" : r.explanation.front());
    h.check("C7_5_undo_takes_it_back_exactly", s.kernel.undo() && s.kernel.view().contentHash() == hashBefore);
  }

  // ---- 2. "make it taller": one word changes the whole stool through its rules, and the consequences are named
  {
    auto sp = build("Make me a three-legged wooden stool about 45 cm high."); Stool& s = *sp;
    Said r = say(s, "make it taller");
    const double h1 = s.number("root", "state.height_m");
    const double seatTop = s.number("seat", "frame.position.z") + s.number("seat", "component:geometry.height") / 2.0;
    h.check("C7_6_make_it_taller_raises_the_whole_stool", r.applied && std::fabs(h1 - 0.54) < 1e-9 && std::fabs(seatTop - 0.54) < 1e-9, r.problem);
    h.check("C7_7_the_legs_grew_with_it", std::fabs(s.number("leg_1", "component:geometry.height") - (0.54 - 0.03) / std::cos(8.0 * 3.14159265358979323846 / 180.0)) < 1e-9);
    h.check("C7_8_the_dependent_changes_were_visible_before_applying", r.proposal.dependents.size() >= 12);
    bool namedLegs = false;
    for (const auto& l : r.explanation) if (l.find("also changes") != std::string::npos && l.find("leg 1") != std::string::npos) namedLegs = true;
    h.check("C7_9_the_explanation_names_what_else_moves", namedLegs);
  }

  // ---- 3. exact amounts, and a value that is driven by a rule is changed through its source
  {
    auto sp = build("Make me a three-legged wooden stool about 45 cm high."); Stool& s = *sp;
    Said r = say(s, "set the height to 60 cm");
    h.check("C7_10_set_the_height_to_60_cm", r.applied && std::fabs(s.number("root", "state.height_m") - 0.60) < 1e-9, r.problem);
    Said up = say(s, "raise the seat by 10 cm");
    h.check("C7_11_raising_the_seat_goes_through_the_rule_that_places_it",
            up.applied && std::fabs(s.number("root", "state.height_m") - 0.70) < 1e-9 &&
            std::fabs(s.number("seat", "frame.position.z") - (0.70 - 0.015)) < 1e-9, up.problem);
    bool saidWhy = false;
    for (const auto& l : up.explanation) if (l.find("by changing") != std::string::npos) saidWhy = true;
    h.check("C7_12_and_says_so", saidWhy);
    Said across = say(s, "make the seat 40 cm across");
    h.check("C7_13_40_cm_across_is_a_20_cm_radius", across.applied && std::fabs(s.number("seat", "component:geometry.radius") - 0.20) < 1e-9, across.problem);
    Said thin = say(s, "make the seat thinner");
    h.check("C7_14_thinner_on_a_disc_means_its_thickness", thin.applied && std::fabs(s.number("seat", "component:geometry.height") - 0.03 * 0.8) < 1e-9, thin.problem);
  }

  // ---- 4. plurals reach every part; thickness on a rod means its radius
  {
    auto sp = build("Make me a three-legged wooden stool about 45 cm high."); Stool& s = *sp;
    Said r = say(s, "make the legs thicker");
    bool all = r.applied;
    for (const char* k : {"leg_1", "leg_2", "leg_3"}) if (std::fabs(s.number(k, "component:geometry.radius") - 0.018 * 1.2) > 1e-9) all = false;
    h.check("C7_15_the_legs_means_all_three_and_thicker_means_their_radius", all, r.problem);
    Said one = say(s, "make leg 2 longer");
    h.check("C7_16_one_leg_can_be_addressed_alone", one.applied && std::fabs(s.number("leg_2", "component:geometry.height") - s.number("leg_1", "component:geometry.height") * 1.2) < 1e-9, one.problem);
  }

  // ---- 5. remove, rename, hide, show, move
  {
    auto sp = build("Make me a three-legged wooden stool about 45 cm high."); Stool& s = *sp;
    const std::size_t before = s.kernel.view().entities().size();
    Said rm = say(s, "remove the foot ring");
    h.check("C7_17_remove_the_foot_ring_removes_it", rm.applied && s.kernel.view().entities().size() == before - 1 && !s.kernel.view().hasEntity(s.id("foot_ring")), rm.problem);
    h.check("C7_18_and_it_can_come_back", s.kernel.undo() && s.kernel.view().hasEntity(s.id("foot_ring")));
    Said rn = say(s, "rename the seat to top");
    h.check("C7_19_rename_the_seat_to_top", rn.applied && s.kernel.view().entity(s.id("seat")).name == "top", rn.problem);
    Said hide = say(s, "hide the foot ring");
    h.check("C7_20_hide_is_a_view_instruction_that_changes_nothing",
            hide.understood && hide.proposal.ok && hide.proposal.view.present && hide.proposal.view.hide && !hide.proposal.touchesTheWorld());
    Said only = say(s, "show only the legs");
    h.check("C7_21_show_only_isolates", only.understood && only.proposal.ok && only.proposal.view.isolate);
    Said all = say(s, "show everything");
    h.check("C7_22_show_everything_clears_the_view", all.understood && all.proposal.ok && all.proposal.view.present && !all.proposal.view.isolate && !all.proposal.view.hide);
    Said mv = say(s, "move the foot ring up by 5 cm");
    h.check("C7_23_move_up_by_5_cm_raises_it_5_cm", mv.applied && std::fabs(s.number("foot_ring", "frame.position.z") - (0.15 + 0.05)) < 1e-9, mv.problem);
    // added 2026-09-07 after ACCEPTANCE case oak-four-legs: raising the whole stool lifted it off the floor instead of growing it
    Said grow = say(s, "raise it by 5 cm");
    h.check("C7_25_raising_the_whole_standing_thing_grows_it_not_lifts_it",
            grow.applied && std::fabs(s.number("root", "state.height_m") - 0.50) < 1e-9 && std::fabs(s.number("root", "frame.position.z")) < 1e-9, grow.problem);
  }

  // ---- 6. added 2026-09-07 after a self-test in the manner of an ordinary person. Every sentence below came out
  // of that session, where each of them failed; none of them was invented for a test.
  {
    auto sp = build("Make me a three-legged wooden stool about 45 cm high."); Stool& s = *sp;
    Said made = say(s, "what is it made of?");
    h.check("C7_26_a_question_about_material_is_answered_not_treated_as_a_change",
            made.answer && !made.applied && joined(made.explanation).find("wood") != std::string::npos, made.problem);
    Said tall = say(s, "how tall is it?");
    h.check("C7_27_a_question_about_a_measurement_is_answered_in_ordinary_units",
            tall.answer && joined(tall.explanation).find("45 cm") != std::string::npos, joined(tall.explanation));
    Said many = say(s, "how many legs are there?");
    h.check("C7_28_a_question_about_how_many_is_answered", many.answer && joined(many.explanation).find("3 legs") != std::string::npos, joined(many.explanation));
    Said parts = say(s, "what parts are there?");
    h.check("C7_29_a_question_about_the_parts_lists_them",
            parts.answer && joined(parts.explanation).find("seat") != std::string::npos && joined(parts.explanation).find("foot ring") != std::string::npos);
    h.check("C7_30_a_question_changes_nothing", s.kernel.view().contentHash() == s.hashAtStart);

    Said bigger = say(s, "bigger");
    h.check("C7_31_bigger_on_its_own_means_the_whole_thing", bigger.applied && s.number("root", "state.height_m") > 0.45, bigger.problem);
    Said back = say(s, "smaller");
    h.check("C7_32_and_smaller_takes_it_the_other_way", back.applied && s.number("root", "state.height_m") < 0.54, back.problem);

    Said undo = say(s, "undo that");
    h.check("C7_33_undo_that_is_understood_and_handed_to_whoever_holds_the_history",
            undo.understood && undo.proposal.ok && undo.proposal.history.present && !undo.proposal.history.redo && !undo.proposal.touchesTheWorld());
    Said redo = say(s, "put it back");
    h.check("C7_34_put_it_back_is_the_other_way", redo.understood && redo.proposal.ok && redo.proposal.history.present && redo.proposal.history.redo);

    Said metal = say(s, "make it metal");
    h.check("C7_35_the_whole_thing_can_be_made_of_something_else",
            metal.applied && materialName(s, "seat") == "metal" && materialName(s, "leg_1") == "metal", metal.problem);
    Said black = say(s, "paint the seat black");
    h.check("C7_36_a_part_can_be_painted_without_changing_what_it_is_made_of",
            black.applied && materialName(s, "seat") == "metal" && colourName(s, "seat") == "black", black.problem);
    Said asked = say(s, "what is the seat made of?");
    h.check("C7_37_and_the_answer_says_both", asked.answer && joined(asked.explanation).find("metal painted black") != std::string::npos, joined(asked.explanation));
  }
  {
    auto sp = build("Make me a three-legged wooden stool about 45 cm high."); Stool& s = *sp;
    Said square = say(s, "make the seat square");
    h.check("C7_38_a_round_seat_can_be_made_square_at_the_same_size",
            square.applied && primitiveOf(s, "seat") == "box" && std::fabs(s.number("seat", "component:geometry.x") - 0.32) < 1e-9 &&
            std::fabs(s.number("seat", "component:geometry.z") - 0.03) < 1e-9, square.problem);
    Said round = say(s, "make the seat round");
    h.check("C7_39_and_back_again", round.applied && primitiveOf(s, "seat") == "cylinder" && std::fabs(s.number("seat", "component:geometry.radius") - 0.16) < 1e-9, round.problem);
    Said stillWorks = say(s, "make the seat wider");
    h.check("C7_40_and_it_still_answers_to_wider_afterwards", stillWorks.applied, stillWorks.problem);
  }

  // ---- controls: refusals are plain and change nothing
  {
    auto sp = build("Make me a three-legged wooden stool about 45 cm high."); Stool& s = *sp;
    const auto hashBefore = s.kernel.view().contentHash();
    Said cushion = say(s, "make the cushion wider");
    h.control("F7C_1_a_part_that_is_not_there_is_named_not_guessed", !cushion.applied && cushion.problem.find("cushion") != std::string::npos);
    Said vague = say(s, "make the seat");
    h.control("F7C_2_an_instruction_with_no_change_asks_what_to_change", !vague.applied && vague.problem.find("what to change") != std::string::npos);
    Said absurd = say(s, "make it 5 m tall");
    h.control("F7C_3_a_height_no_stool_can_have_is_refused_with_the_limits_own_words",
              absurd.understood && !absurd.applied && absurd.problem.find("would not be a stool") != std::string::npos);
    Said nonsense = say(s, "frobnicate the seat");
    h.control("F7C_4_an_unknown_verb_is_named_as_not_understood", !nonsense.understood && nonsense.problem.find("frobnicate") != std::string::npos);
    h.check("C7_24_refusals_changed_nothing", s.kernel.view().contentHash() == hashBefore);

    // added 2026-09-07 from the same self-test: what must still be refused, and refused clearly
    Said wobble = say(s, "make it wobble");
    h.control("F7C_5_a_word_it_cannot_place_is_named_not_folded_into_a_part_name",
              !wobble.applied && wobble.problem.find("wobble") != std::string::npos && wobble.problem.find("do not know") != std::string::npos, wobble.problem);
    Said legShape = say(s, "make leg 1 square");
    h.control("F7C_6_a_shape_change_that_would_break_a_rule_is_refused_with_the_reason",
              !legShape.applied && legShape.problem.find("worked out from the rest") != std::string::npos, legShape.problem);
    Said addPart = say(s, "add a backrest");
    h.control("F7C_7_adding_a_part_is_not_pretended_to_work", !addPart.applied && addPart.problem.find("add") != std::string::npos, addPart.problem);
    Said unknownColour = say(s, "paint it fuchsia");
    h.control("F7C_8_a_colour_it_does_not_know_is_named", !unknownColour.applied && unknownColour.problem.find("fuchsia") != std::string::npos, unknownColour.problem);
    h.check("C7_25_and_none_of_those_changed_anything_either", s.kernel.view().contentHash() == hashBefore);
  }

  return h.finish(argc > 1 ? argv[1] : "conversation-result.json");
}
