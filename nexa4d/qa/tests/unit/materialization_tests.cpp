// Representation repair (2026-09-13): a system a model names may be a PHYSICAL AGGREGATE, and the answer's own shape
// says whether the thing itself is there.
//
// The fixtures are the three real 7B runs of the frozen home prompt from N7, copied unaltered out of
// builds/bench/n7-20260913/. Every one of them scored 8/14 with the construction gate reporting no exterior walls.
// M1 states the defect as it stands in those files; M2 to M6 state what the repair must find in them, and what it must
// NOT find, so that a rule that fires on everything cannot pass.
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/knowledge/materialization.hpp"

using namespace nexa::knowledge;
using nexa::foundation::Json;

namespace {

PhysicalGraph load(const std::string& path, std::vector<std::string>& problems) {
  std::ifstream in(path);
  PhysicalGraph g; const auto r = fromJson(Json::parse(in), g);
  for (const auto& p : r.problems) problems.push_back(p);
  return g;
}
const PhysicalSystem* named(const PhysicalGraph& g, const std::string& word) {
  for (const auto& s : g.systems) if (materialization_detail::answersTo(s.name, word)) return &s;
  return nullptr;
}
bool anyPartAnswersTo(const PhysicalGraph& g, const std::string& word) {
  for (const auto& p : g.parts) if (materialization_detail::answersTo(p.name + " " + p.id, word)) return true;
  return false;
}

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "materialization-result.json";
  const std::string dir = argc > 2 ? argv[2] : "qa/tests/fixtures/understanding";

  std::vector<PhysicalGraph> runs;
  std::vector<std::string> problems;
  for (int i = 1; i <= 3; ++i) runs.push_back(load(dir + "/7b-home-run" + std::to_string(i) + ".json", problems));

  h.check("M0_the_three_saved_7b_runs_load_as_understandings", runs.size() == 3 && std::all_of(runs.begin(), runs.end(), [](const PhysicalGraph& g) { return g.systems.size() == 5 && !g.parts.empty(); }),
          problems.empty() ? "" : problems.front());

  // ---- M1: the defect, stated against the real files. Every run names Walls as a system and has no wall.
  {
    bool everyRunNamesWalls = true, everyRunLacksAWall = true, everyRunNamesRoofAndHasOne = true;
    for (const auto& g : runs) {
      if (named(g, "walls") == nullptr) everyRunNamesWalls = false;
      if (anyPartAnswersTo(g, "wall")) everyRunLacksAWall = false;
      if (named(g, "roof") == nullptr || !anyPartAnswersTo(g, "roof")) everyRunNamesRoofAndHasOne = false;
    }
    h.check("M1_every_7b_run_names_walls_as_a_system_and_contains_no_wall", everyRunNamesWalls && everyRunLacksAWall);
    h.check("M1_the_same_runs_name_roof_as_a_system_and_do_contain_a_roof", everyRunNamesRoofAndHasOne,
            "so the loss is not that a system can never be a thing - it is that nothing said which");
  }

  // ---- M2 to M4: what classification finds, with no knowledge store configured
  for (size_t i = 0; i < runs.size(); ++i) {
    PhysicalGraph g = runs[i]; classifySystems(g);
    const std::string r = "run" + std::to_string(i + 1);
    const auto* walls = named(g, "walls"); const auto* roof = named(g, "roof");
    const auto* foundation = named(g, "foundation"); const auto* frame = named(g, "frame");
    const auto gaps = unmaterializedSystems(g);

    h.check("M2_walls_is_an_unmaterialized_physical_aggregate_in_" + r,
            walls && walls->materialization == Materialization::Unmaterialized && walls->materialised_by.empty(),
            walls ? walls->note : "no system named walls");
    h.check("M3_roof_and_foundation_are_materialized_in_" + r,
            roof && roof->materialization == Materialization::Materialized && !roof->materialised_by.empty()
            && foundation && foundation->materialization == Materialization::Materialized && !foundation->materialised_by.empty(),
            roof ? roof->note + " | " + (foundation ? foundation->note : "") : "no roof");
    h.check("M4_a_functional_grouping_stays_a_grouping_in_" + r,
            frame && frame->materialization == Materialization::NotPhysical, frame ? frame->note : "no system named frame");
    h.check("M4_walls_is_the_only_gap_the_rules_find_in_" + r, gaps.size() == 1 && gaps.front()->id == (walls ? walls->id : ""),
            [&] { std::string s; for (const auto* x : gaps) s += x->name + " "; return s; }());
  }

  // ---- M5: the rules are generic, not a vocabulary. Each is exercised on a graph that names nothing from a building.
  {
    auto graph = [](std::vector<PhysicalSystem> systems, std::vector<PhysicalPart> parts) {
      PhysicalGraph g; g.subject = "thing"; g.requested_subject = "thing"; g.systems = std::move(systems); g.parts = std::move(parts); return g;
    };
    auto sys = [](const char* id, const char* nm) { PhysicalSystem s; s.id = id; s.name = nm; return s; };
    auto prt = [](const char* id, const char* nm, const char* system, PartRole role) { PhysicalPart p; p.id = id; p.name = nm; p.system = system; p.role = role; return p; };

    // a surface-only aggregate: the thing being covered is absent
    PhysicalGraph a = graph({sys("shell", "Shell")}, {prt("paint", "paint", "shell", PartRole::Surface)});
    classifySystems(a);
    h.check("M5_a_system_whose_parts_are_all_surfaces_is_unmaterialized", a.systems[0].materialization == Materialization::Unmaterialized, a.systems[0].note);

    // the same system with the covered thing present is materialized
    PhysicalGraph b = graph({sys("shell", "Shell")}, {prt("paint", "paint", "shell", PartRole::Surface), prt("shell_1", "shell", "shell", PartRole::StructuralElement)});
    classifySystems(b);
    h.check("M5_adding_the_thing_the_surface_covers_materializes_it", b.systems[0].materialization == Materialization::Materialized && b.systems[0].materialised_by.size() == 1, b.systems[0].note);

    // a grouping of ordinary parts that is not named as a thing stays a grouping
    PhysicalGraph c = graph({sys("drive", "Drive Train")}, {prt("gear", "gear", "drive", PartRole::Mechanism), prt("belt", "belt", "drive", PartRole::Mechanism)});
    classifySystems(c);
    h.check("M5_a_grouping_of_ordinary_parts_is_not_made_physical", c.systems[0].materialization == Materialization::NotPhysical, c.systems[0].note);

    // an empty system is a gap too, and says so
    PhysicalGraph d = graph({sys("empty", "Cooling")}, {});
    classifySystems(d);
    h.check("M5_a_system_with_no_parts_at_all_is_a_gap", d.systems[0].materialization == Materialization::Unmaterialized && d.systems[0].note.find("no part") != std::string::npos, d.systems[0].note);

    // a licensed source's CANDIDATE makes a word a thing; it is still only a candidate and adds no part
    PhysicalGraph e = graph({sys("skin", "Skin")}, {prt("coat", "coat", "skin", PartRole::Surface)});
    const size_t before = e.parts.size();
    classifySystems(e, {"skin", "frame"});
    h.check("M5_a_candidate_component_can_name_a_thing_and_still_adds_no_part",
            e.systems[0].materialization == Materialization::Unmaterialized && e.parts.size() == before, e.systems[0].note);

    // classification never edits parts
    PhysicalGraph f = runs[0]; const auto partsBefore = f.parts.size();
    classifySystems(f, {"wall", "door", "window"});
    bool sameParts = f.parts.size() == partsBefore;
    for (size_t i = 0; i < f.parts.size() && sameParts; ++i) if (f.parts[i].id != runs[0].parts[i].id || f.parts[i].name != runs[0].parts[i].name) sameParts = false;
    h.check("M5_classification_never_adds_removes_or_renames_a_part", sameParts);
  }

  // ---- M6: the tree, and that the finding survives a save and a load
  {
    PhysicalGraph g = runs[0]; classifySystems(g);
    const auto nodes = nodesOf(g);
    int subjects = 0, assemblies = 0, groupings = 0, parts = 0;
    bool everyNonSubjectHasAParent = true, wallsIsAnAssembly = false;
    for (const auto& n : nodes) {
      if (n.kind == NodeKind::Subject) ++subjects; else if (n.kind == NodeKind::Assembly) ++assemblies;
      else if (n.kind == NodeKind::System) ++groupings; else ++parts;
      if (n.kind != NodeKind::Subject && n.parent.empty()) everyNonSubjectHasAParent = false;
      if (materialization_detail::answersTo(n.name, "walls") && n.kind == NodeKind::Assembly && n.materialization == Materialization::Unmaterialized) wallsIsAnAssembly = true;
    }
    h.check("M6_the_tree_has_one_subject_every_node_parented_and_walls_as_an_unmaterialized_assembly",
            subjects == 1 && everyNonSubjectHasAParent && wallsIsAnAssembly && parts == static_cast<int>(g.parts.size()) && assemblies + groupings == static_cast<int>(g.systems.size()),
            "assemblies=" + std::to_string(assemblies) + " groupings=" + std::to_string(groupings));

    PhysicalGraph back; const auto rd = fromJson(toJson(g), back);
    const auto* w1 = named(g, "walls"); const auto* w2 = named(back, "walls");
    h.check("M6_the_finding_survives_a_save_and_a_load", rd.ok && w1 && w2 && w1->materialization == w2->materialization && w1->note == w2->note && w1->materialised_by == w2->materialised_by);

    PhysicalGraph old; Json j = toJson(g); for (auto& s : j["systems"]) { s.erase("materialization"); s.erase("note"); s.erase("materialised_by"); }
    const auto rdOld = fromJson(j, old);
    h.check("M6_a_document_written_before_the_repair_still_loads_and_is_simply_unclassified",
            rdOld.ok && old.systems.size() == g.systems.size() && std::all_of(old.systems.begin(), old.systems.end(), [](const PhysicalSystem& s) { return s.materialization == Materialization::NotPhysical && s.note.empty(); }));
  }

  // ---- controls
  h.control("F_a_graph_with_no_systems_yields_no_gaps", [] { PhysicalGraph g; classifySystems(g); return unmaterializedSystems(g).empty(); }());
  h.control("F_an_unclassified_graph_reports_no_gap_before_classification", [&] { return unmaterializedSystems(runs[0]).empty(); }());
  h.control("F_answers_to_does_not_match_an_unrelated_word", [] { return !materialization_detail::answersTo("siding", "walls") && materialization_detail::answersTo("foundation_2", "Foundation"); }());
  return h.finish(result);
}
