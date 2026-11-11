// The architectural language a brief names (2026-11-05, the owner's four references; docs/roadmap/
// NEXA-FIVE-VIEWS-DESIGN-AND-EXPERIMENTS-2026-11-05.md section 6): a word of the brief ("modern") is read through the
// shipped vocabulary and the published-source definitions as a style, carried to the plan as data, and built as the
// style catalogue says - a flat roof - while a brief that names no style builds exactly as before (the control).
//
//   S1  the vocabulary has the style role; the definitions name "modern", "contemporary", "minimalist" as the modern style
//   S2  "a modern two-storey house for four people" reads one style item, kind modern, by the person's own ruling
//   S3  the brief record carries the style, with the word, the words it was read from and who gave the reading
//   S4  the style catalogue loads: the modern style is flat-roofed with a 0.6 m parapet; an unknown id is the usual one
//   S5  the owner's two-floor house with the brief's style "modern" plans a flat roof deck and says why (the catalogue's
//       own words), and nothing of the house stands higher than the deck and what lies on it
//   S6  the same house with no style is built in the catalogue's default, the modern style (2026-11-08, the owner: "the old
//       ui don't make"), and says it is NEXA's default; the control: with no default, the pitched roof as before
//   S7  a style no catalogue entry holds is said as a limitation and built in the default look
//   S8  the brief's style survives the understanding's JSON round trip
//
//   argv[1] result json   argv[2] the vocabulary folder (backend/assets/knowledge/vocabulary)
//   argv[3] the fixture folder qa/tests/fixtures/owner-20261023-two-floor-house
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>

#include "../support/harness.hpp"
#include "nexa/application/brief.hpp"
#include "nexa/application/brief_programme.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/knowledge/pack_location.hpp"
#include "nexa/planning/styles.hpp"
#include "nexa/transactions/transaction_log.hpp"
#include "nexa/world/geometry_query.hpp"
#include "nexa/world/origin.hpp"

namespace br = nexa::application::brief;
using nexa::application::CompletionReport;
using nexa::application::NexaApplication;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::UnderstandingResult;
using nexa::application::WorldPlanningService;
using nexa::foundation::Aabb;
using nexa::foundation::Json;

namespace {

struct LogSink final : nexa::creation::IWorldSink {
  nexa::world::World world{"style-proof"};
  nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs); }
};

nexa::world::World Build(const nexa::planning::CreationPlan& plan, std::string& why) {
  LogSink sink; nexa::creation::UserEdits none; nexa::creation::SynthesisState state; nexa::creation::Synthesiser synth(plan, sink, none);
  for (const auto& o : synth.runAll(state)) if (!o.ok) { why = o.detail; break; }
  return sink.world;
}

std::vector<Aabb> PiecesOf(const nexa::world::World& w, const std::string& part) {
  std::vector<Aabb> out;
  for (const auto& [id, e] : w.entities()) {
    const auto o = nexa::world::originOf(w, id); if (!o || o->semantic_entity_id != part) continue;
    const Aabb b = nexa::world::ownBounds(w, id); if (!b.empty()) out.push_back(b);
  }
  return out;
}
double Highest(const nexa::world::World& w) { double z = -1e9; for (const auto& [id, e] : w.entities()) { const Aabb b = nexa::world::ownBounds(w, id); if (!b.empty()) z = std::max(z, b.max.z); } return z; }
double Top(const std::vector<Aabb>& v) { double z = -1e9; for (const auto& b : v) z = std::max(z, b.max.z); return z; }
bool AnyTallerThan(const std::vector<Aabb>& v, double t) { return std::any_of(v.begin(), v.end(), [&](const Aabb& b) { return b.max.z - b.min.z > t; }); }

/** The plan's entity keys that begin with `prefix`. */
int KeysUnder(const nexa::planning::CreationPlan& plan, const std::string& prefix) {
  int n = 0; for (const auto& e : plan.entities) if (e.key.rfind(prefix, 0) == 0) ++n; return n;
}
int SlopesOf(const nexa::planning::CreationPlan& plan, const std::string& roof) {
  int n = 0; for (const auto& e : plan.entities) if (e.key.rfind(roof + "/", 0) == 0 && e.key.find(" slope") != std::string::npos) ++n; return n;
}
bool AssumedSays(const nexa::planning::CreationPlan& plan, const std::string& word) {
  for (const auto& a : plan.assumed) if (a.is_object() && a.value("value", std::string()).find(word) != std::string::npos) return true;
  return false;
}

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "style-result.json";
  if (argc < 4) { h.check("arguments_given", false, "argv[2] the vocabulary folder, argv[3] the fixture folder"); return h.finish(result); }
  const std::filesystem::path vocabDir = argv[2], fixture = argv[3];

  // ---- S1: the role and the words, from the shipped data
  br::Vocabulary v = br::Vocabulary::load(vocabDir / nexa::knowledge::kBriefVocabularyFile);
  br::LearnedWords w; w.loadDefinitions(vocabDir / nexa::knowledge::kBriefDefinitionsFile);
  const br::Role* styleRole = v.role("style");
  h.check("S1_the_vocabulary_has_a_role_that_takes_a_style", v.loaded() && styleRole && styleRole->takes == "style" && styleRole->request_reads_it_as == "style");
  const br::WordMeaning* modern = w.find("modern");
  const br::WordMeaning* contemporary = w.find("contemporary");
  const br::WordMeaning* minimalist = w.find("minimalist");
  h.check("S1_modern_contemporary_minimalist_are_defined_as_the_modern_style_by_the_person",
          modern && contemporary && minimalist && modern->role == "style" && modern->kind == "modern" && contemporary->kind == "modern" && minimalist->kind == "modern" && modern->by == "person",
          modern ? modern->role + "/" + modern->kind + "/" + modern->by : "modern not defined");

  // ---- S2: the sentence reads one style item
  const br::Brief b = br::read("a modern two-storey house for four people", v, w);
  const br::Item* item = nullptr; int styleItems = 0;
  for (const auto& i : b.items) if (i.role == "style") { ++styleItems; if (!item) item = &i; }
  h.check("S2_one_style_item_kind_modern_read_from_the_persons_word", styleItems == 1 && item && item->kind == "modern" && item->about == "modern" && item->meaning_by == "person" && item->measure == "style",
          b.toJson().dump());
  h.check("S2_modern_is_not_said_as_unknown_or_not_understood", std::none_of(b.unknown_words.begin(), b.unknown_words.end(), [](const std::string& s) { return s == "modern"; }) && std::none_of(b.not_understood.begin(), b.not_understood.end(), [](const std::string& s) { return s.find("modern") != std::string::npos; }),
          b.toJson().dump());

  // ---- S3: the brief record
  const nexa::knowledge::BriefRead read = br::briefRead("a modern two-storey house for four people", v, w);
  h.check("S3_the_brief_record_carries_the_style_and_who_read_it", read.style == "modern" && read.style_word == "modern" && !read.style_said.empty() && read.style_by == "person" && !read.style_source.empty(),
          read.style + "/" + read.style_word + "/" + read.style_by + "/" + read.style_source);
  const nexa::knowledge::BriefRead plain = br::briefRead("a two-storey house for four people", v, w);
  h.check("S3_a_brief_with_no_style_word_carries_none", plain.style.empty());

  // ---- S4: the catalogue
  std::ifstream fst(vocabDir / nexa::knowledge::kStylesFile);
  const std::string why = fst ? nexa::planning::loadStyles(Json::parse(fst)) : std::string("styles file missing");
  const nexa::planning::Style& modernStyle = nexa::planning::styleOf("modern");
  h.check("S4_the_catalogue_loads_the_modern_style_flat_roof_with_a_parapet", why.empty() && modernStyle.id == "modern" && modernStyle.roof_kind == "flat" && modernStyle.parapet_m > 0.5 && modernStyle.by == "person",
          why + " " + modernStyle.id + " " + modernStyle.roof_kind);
  h.check("S4_an_unknown_id_is_the_usual_style", nexa::planning::styleOf("baroque").usual() && nexa::planning::styleOf("usual").roof_kind == "pitched");
  h.check("S4_the_word_reaches_the_style_only_through_data", nexa::planning::styleOfWord("contemporary") == "modern" && nexa::planning::styleOfWord("gothic").empty());

  // ---- S5, S6, S7: the owner's two-floor house, with and without the brief's style
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  NexaApplication app(nullptr);
  UnderstandingResult u; const bool loaded = app.load((fixture / "understanding.json").string(), u);
  h.check("S5_the_owners_answer_loads", loaded);
  if (!loaded) return h.finish(result);
  const std::string roof = "roof_2";
  {
    UnderstandingResult m = u;
    m.validated.graph.brief.style = "modern"; m.validated.graph.brief.style_word = "modern"; m.validated.graph.brief.style_said = "modern two-storey house";
    m.validated.graph.brief.style_by = "person"; m.validated.graph.brief.style_source = "owner-2026-11-05-references";
    CompletionReport r; PlanOutcome outcome = service.planWithCompletion(m.validated, {}, {}, r, 1);
    std::string whyBuild; const auto world = Build(outcome.plan, whyBuild);
    const auto roofPieces = PiecesOf(world, roof);
    const double deckTop = Top(roofPieces), highest = Highest(world);
    h.check("S5_the_modern_brief_plans_and_builds", outcome.ok && whyBuild.empty(), outcome.detail + whyBuild);
    h.check("S5_the_roof_is_one_flat_deck", KeysUnder(outcome.plan, roof + "/deck") == 1 && SlopesOf(outcome.plan, roof) == 0 && KeysUnder(outcome.plan, roof + "/south gable") == 0,
            std::to_string(KeysUnder(outcome.plan, roof + "/deck")) + " decks, " + std::to_string(SlopesOf(outcome.plan, roof)) + " slopes");
    h.check("S5_nothing_stands_higher_than_the_flat_deck_but_the_stone_bays_top", !roofPieces.empty() && highest <= deckTop + 0.31, "deck top " + std::to_string(deckTop) + ", highest " + std::to_string(highest) + " (the stone bay of reference 3 rises 0.3 m above the roof)");
    h.check("S5_the_reply_says_the_roof_is_flat_because_the_brief_says_modern", AssumedSays(outcome.plan, "because the brief says modern"), outcome.plan.assumed.dump());
    // S9 (2026-11-05, the owner's reference 3, the corner inside the red frame): the modern style's facade section stands on
    // the front-left corner as pieces of the plan - the stone bay (the front runs' pieces in ledge stone), its top above the
    // roof, the tall window, the dark band, the cladding boards, the two rows of glass with dark frames, the panes seen through
    int boards = 0, bands = 0, tops = 0, tallWindows = 0, lowerGlass = 0, clerestory = 0, stonePieces = 0, charcoalFrames = 0, seeThrough = 0;
    for (const auto& e : outcome.plan.entities) {
      if (e.key.find("/facade/board ") != std::string::npos) ++boards;
      if (e.key.find("/facade/band") != std::string::npos) ++bands;
      if (e.key.find("/facade/stone top") != std::string::npos) ++tops;
      if (e.key.find("/facade tall window") != std::string::npos && e.key.find("/frame") == std::string::npos) ++tallWindows;
      if (e.key.find("/facade glass ") != std::string::npos) ++lowerGlass;
      if (e.key.find("/facade clerestory ") != std::string::npos) ++clerestory;
      const std::string mat = e.components.is_object() && e.components.contains("material") ? e.components.at("material").value("name", std::string()) : std::string();
      if (mat == "ledge stone") ++stonePieces;
      if (mat == "charcoal" && e.key.find("/frame ") != std::string::npos) ++charcoalFrames;
      if (e.components.is_object() && e.components.contains("detail") && e.components.at("detail").is_object() && e.components.at("detail").value("see_through", 0.0) > 0.5) ++seeThrough;
    }
    h.check("S9_the_facade_section_stands_as_pieces_of_the_plan", boards >= 8 && bands == 1 && tops == 1 && tallWindows == 1 && lowerGlass == 3 && clerestory == 3 && stonePieces >= 4 && charcoalFrames >= 20 && seeThrough >= 7,
            "boards " + std::to_string(boards) + " bands " + std::to_string(bands) + " tops " + std::to_string(tops) + " tall " + std::to_string(tallWindows) + " lower " + std::to_string(lowerGlass) + " clerestory " + std::to_string(clerestory) + " stone " + std::to_string(stonePieces) + " charcoal frames " + std::to_string(charcoalFrames) + " see-through " + std::to_string(seeThrough));
    h.check("S9_the_reply_says_the_corner_is_reference_3s", AssumedSays(outcome.plan, "reference 3's corner section"), outcome.plan.assumed.dump());
    // the two rows of glass stand side by side in the ground-floor front run, each small pane above its tall panel (2026-11-06:
    // the first pictures showed them spread apart): read off the built pieces' placements along their run
    {
      std::map<std::string, double> glassX, clerestoryX;
      for (const auto& e : outcome.plan.entities) {
        const bool lower = e.key.find("/facade glass ") != std::string::npos, upperRow = e.key.find("/facade clerestory ") != std::string::npos;
        if (!(lower || upperRow) || e.key.find("/frame") != std::string::npos || !e.components.contains("placement")) continue;
        const std::string n = e.key.substr(e.key.find_last_of(' ') + 1);
        (lower ? glassX : clerestoryX)[n] = e.components.at("placement").value("x", 0.0);
      }
      std::string said; bool adjacent = glassX.size() == 3 && clerestoryX.size() == 3;
      std::vector<double> xs; for (const auto& [n, x] : glassX) { xs.push_back(x); said += n + ":" + std::to_string(x) + " "; }
      std::sort(xs.begin(), xs.end());
      for (std::size_t i = 1; i < xs.size(); ++i) if (std::fabs(xs[i] - xs[i - 1] - 0.9167) > 0.05) adjacent = false;
      for (const auto& [n, x] : clerestoryX) { said += "c" + n + ":" + std::to_string(x) + " "; if (!glassX.count(n) || std::fabs(glassX[n] - x) > 0.02) adjacent = false; }
      h.check("S9_the_glass_panels_stand_side_by_side_with_each_small_pane_above_its_panel", adjacent, said);
    }
    std::string wallPart; for (const auto& e : outcome.plan.entities) if (e.key.find("/facade/band") != std::string::npos) wallPart = e.parent_key;
    h.check("S9_the_facade_section_builds_into_the_world", whyBuild.empty() && !wallPart.empty() && PiecesOf(world, wallPart).size() >= 20, whyBuild + " wall part " + wallPart + " pieces " + std::to_string(PiecesOf(world, wallPart).size()));
  }
  // S6 (2026-11-08, the owner: "the old ui don't make" - the house as the owner's reference, never the old one): a brief
  // that names no style is built in the catalogue's default, the modern style, and says why; the control: a catalogue with
  // no default builds the pitched house as before
  const auto hasFacade = [](const nexa::planning::CreationPlan& p) { return std::any_of(p.entities.begin(), p.entities.end(), [](const nexa::planning::PlannedEntity& e) { return e.key.find("/facade") != std::string::npos; }); };
  {
    CompletionReport r; PlanOutcome outcome = service.planWithCompletion(u.validated, {}, {}, r, 1);
    std::string whyBuild; Build(outcome.plan, whyBuild);
    h.check("S6_the_catalogue_names_the_modern_style_as_its_default", nexa::planning::defaultStyleId() == "modern" && !nexa::planning::defaultStyleWhy().empty(), nexa::planning::defaultStyleId());
    h.check("S6_with_no_style_the_house_is_built_in_the_default_reference_look", outcome.ok && whyBuild.empty() && SlopesOf(outcome.plan, roof) == 0 && KeysUnder(outcome.plan, roof + "/deck") == 1 && hasFacade(outcome.plan),
            outcome.detail + whyBuild + " slopes " + std::to_string(SlopesOf(outcome.plan, roof)));
    h.check("S6_with_no_style_the_reply_says_it_is_nexas_default_never_that_the_brief_said_it",
            AssumedSays(outcome.plan, "because " + nexa::planning::defaultStyleWhy()) && !AssumedSays(outcome.plan, "because the brief says"), outcome.plan.assumed.dump());
  }
  {
    const std::string kept = nexa::planning::defaultStyleId();
    nexa::planning::defaultStyleId() = "usual";
    CompletionReport r; PlanOutcome outcome = service.planWithCompletion(u.validated, {}, {}, r, 1);
    nexa::planning::defaultStyleId() = kept;
    std::string whyBuild; const auto world = Build(outcome.plan, whyBuild);
    const auto roofPieces = PiecesOf(world, roof);
    h.check("S6_control_with_no_default_the_roof_is_pitched_as_before", outcome.ok && whyBuild.empty() && SlopesOf(outcome.plan, roof) == 2 && AnyTallerThan(roofPieces, 1.0) && !hasFacade(outcome.plan),
            outcome.detail + whyBuild + " slopes " + std::to_string(SlopesOf(outcome.plan, roof)));
  }
  {
    UnderstandingResult x = u;
    x.validated.graph.brief.style = "baroque"; x.validated.graph.brief.style_word = "baroque"; x.validated.graph.brief.style_by = "model";
    CompletionReport r; PlanOutcome outcome = service.planWithCompletion(x.validated, {}, {}, r, 1);
    const bool said = std::any_of(outcome.plan.limitations.begin(), outcome.plan.limitations.end(), [](const std::string& s) { return s.find("baroque") != std::string::npos && s.find("built in NEXA's default look") != std::string::npos; });
    h.check("S7_a_style_the_catalogue_does_not_hold_is_said_and_built_in_the_default_look", outcome.ok && said && SlopesOf(outcome.plan, roof) == 0 && hasFacade(outcome.plan), outcome.detail);
  }

  // ---- S8: the JSON round trip of the understanding keeps the style
  {
    nexa::knowledge::PhysicalGraph g = u.validated.graph;
    g.brief.style = "modern"; g.brief.style_word = "contemporary"; g.brief.style_said = "a contemporary house"; g.brief.style_by = "person"; g.brief.style_source = "owner-2026-11-05-references";
    const Json j = nexa::knowledge::toJson(g);
    nexa::knowledge::PhysicalGraph back; const nexa::knowledge::ReadOutcome rd = nexa::knowledge::fromJson(j, back);
    h.check("S8_the_style_survives_the_json_round_trip", rd.ok && back.brief.style == "modern" && back.brief.style_word == "contemporary" && back.brief.style_said == "a contemporary house" && back.brief.style_by == "person" && back.brief.style_source == "owner-2026-11-05-references",
            back.brief.style + "/" + back.brief.style_word);
  }
  return h.finish(result);
}
