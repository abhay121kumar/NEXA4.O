// Board cell W0-BE (2026-09-30): one rule for which knowledge pack a running NEXA uses, shared by the CLI and the
// Studio (nexa/knowledge/pack_location.hpp). The defect it closes: after the 2026-09-26 restructure the Studio kept
// looking for assets/knowledge/... while the pack had moved to backend/assets/knowledge/..., so every Studio run
// answered unaided. These checks pin the rule, that exact regression, the real repository, and that neither program
// keeps a private copy of the path any more.
//
//   argv[1] result json      argv[2] scratch directory      argv[3] the repository root (nexa4d)
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/knowledge/pack_location.hpp"

namespace fs = std::filesystem;
using nexa::knowledge::PackChoice;
using nexa::knowledge::choosePack;
using nexa::knowledge::describePackChoice;
using nexa::knowledge::kPackSearchLevels;
using nexa::knowledge::kShippedPackRelative;

namespace {
std::string slurp(const fs::path& p) { std::ifstream in(p, std::ios::binary); std::stringstream s; s << in.rdbuf(); return s.str(); }
bool startsWith(const std::string& s, const std::string& prefix) { return s.rfind(prefix, 0) == 0; }
bool contains(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }
bool same(const std::string& a, const fs::path& b) { std::error_code ec; return !a.empty() && fs::equivalent(fs::path(a), b, ec); }
/** A folder tree whose root holds an empty pack folder (no pack files, so no claims) at `relative`. */
fs::path makeTree(const fs::path& root, const std::string& relative) {
  std::error_code ec; fs::create_directories(root / relative, ec);
  return root / relative;
}
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "pack-location-result.json";
  const fs::path scratch = fs::absolute(argc > 2 ? argv[2] : "pack-location-scratch");
  const fs::path repo = argc > 3 ? fs::path(argv[3]) : fs::path();
  std::error_code ec; fs::remove_all(scratch, ec); fs::create_directories(scratch, ec);

  // ---- the environment variable decides first
  const fs::path current = scratch / "current";
  const fs::path currentPack = makeTree(current, kShippedPackRelative);
  const fs::path studioAnchor = current / "frontend" / "studio";
  fs::create_directories(studioAnchor, ec);

  const PackChoice off = choosePack("none", {studioAnchor});
  h.check("P1_none_switches_knowledge_off_and_names_no_pack", off.basis == PackChoice::Basis::SwitchedOff && off.path.empty());

  const PackChoice named = choosePack("D:/nowhere/a-pack-that-does-not-exist", {studioAnchor});
  h.check("P2_a_named_pack_is_used_as_given_even_when_it_cannot_be_read",
          named.basis == PackChoice::Basis::Named && named.path == "D:/nowhere/a-pack-that-does-not-exist", named.path);

  const PackChoice empty = choosePack("", {studioAnchor});
  h.check("P2_an_empty_variable_counts_as_not_set", empty.basis == PackChoice::Basis::Shipped && same(empty.path, currentPack), empty.path);

  // ---- the shipped pack, found from where each program stands
  const PackChoice studio = choosePack(nullptr, {studioAnchor});
  h.check("P3_the_studio_project_folder_two_levels_down_finds_the_shipped_pack",
          studio.basis == PackChoice::Basis::Shipped && same(studio.path, currentPack), studio.path);

  // the exact defect of 2026-09-26: a tree that has the pack only at the pre-restructure place
  const fs::path old = scratch / "pre-restructure";
  makeTree(old, "assets/knowledge/dwelling-candidates-20260913");
  fs::create_directories(old / "frontend" / "studio", ec);
  const PackChoice oldLayout = choosePack(nullptr, {old / "frontend" / "studio"});
  h.check("P3_the_pre_restructure_place_is_not_accepted", oldLayout.basis == PackChoice::Basis::NotFound && oldLayout.path.empty(), oldLayout.path);
  // detection control: the check P3 makes for the Studio goes red on the old layout, so it would have caught the break
  h.control("C1_the_studio_check_goes_red_on_the_pre_restructure_layout", !(oldLayout.basis == PackChoice::Basis::Shipped));

  // ---- order of anchors, and an empty anchor
  const fs::path other = scratch / "other";
  const fs::path otherPack = makeTree(other, kShippedPackRelative);
  const PackChoice firstWins = choosePack(nullptr, {current / "a", other / "b"});
  h.check("P4_the_first_anchor_that_finds_a_pack_wins", same(firstWins.path, currentPack), firstWins.path);
  const PackChoice skipsEmpty = choosePack(nullptr, {fs::path(), other / "b"});
  h.check("P4_an_empty_anchor_is_skipped", same(skipsEmpty.path, otherPack) && skipsEmpty.searched.size() == 1, skipsEmpty.path);

  // ---- nothing found: the walk stays inside the scratch folder (deeper than the search), and the line says where
  fs::path deep = scratch / "empty";
  for (int i = 0; i < kPackSearchLevels + 1; ++i) deep /= "l" + std::to_string(i);
  fs::create_directories(deep, ec);
  const PackChoice none = choosePack(nullptr, {deep});
  const std::string noneLine = describePackChoice(none, nullptr);
  h.check("P5_nothing_found_is_not_found", none.basis == PackChoice::Basis::NotFound && none.path.empty(), none.path);
  h.check("P5_the_none_line_names_what_it_looked_for_and_where",
          startsWith(noneLine, "none (") && contains(noneLine, kShippedPackRelative) && contains(noneLine, deep.string()), noneLine);

  // ---- the words both programs log
  const std::string offLine = describePackChoice(off, nullptr);
  h.check("P6_the_switched_off_line", offLine == "none (switched off by NEXA_KNOWLEDGE_PACK=none)", offLine);
  nexa::knowledge::KnowledgePackSource emptyPack(studio.path);   // a folder with no pack files in it
  const std::string unreadable = describePackChoice(studio, &emptyPack);
  h.check("P6_a_pack_that_cannot_be_read_says_not_available_with_its_path_and_why",
          startsWith(unreadable, "not available " + studio.path + " (shipped; ") && contains(unreadable, "no pack files"), unreadable);
  nexa::knowledge::KnowledgePackSource missingNamed(named.path);
  const std::string namedLine = describePackChoice(named, &missingNamed);
  h.check("P6_a_named_pack_says_who_named_it", startsWith(namedLine, "not available " + named.path + " (named by NEXA_KNOWLEDGE_PACK; "), namedLine);

  // ---- the real repository: the path exists, and both programs' anchors reach it
  const bool haveRepo = !repo.empty() && fs::is_directory(repo, ec);
  h.check("R0_the_repository_root_was_given", haveRepo, repo.string());
  if (haveRepo) {
    const fs::path shipped = repo / kShippedPackRelative;
    h.check("R1_the_shipped_pack_is_where_the_rule_looks", fs::is_directory(shipped, ec), shipped.string());
    const PackChoice fromStudio = choosePack(nullptr, {repo / "frontend" / "studio"});
    h.check("R2_the_studio_project_folder_reaches_it", same(fromStudio.path, shipped), fromStudio.path);
    const PackChoice fromCli = choosePack(nullptr, {repo / "builds" / "windows-x64" / "release" / "bin"});   // where nexa.exe is built
    h.check("R2_the_cli_build_folder_reaches_the_same_pack", same(fromCli.path, shipped) && same(fromCli.path, fs::path(fromStudio.path)), fromCli.path);
    nexa::knowledge::KnowledgePackSource real(fromStudio.path);
    const std::string realLine = describePackChoice(fromStudio, &real);
    h.check("R3_the_real_pack_loads_and_the_line_names_its_path_and_claims",
            real.available() && startsWith(realLine, "loaded " + fromStudio.path + " (shipped; ") && contains(realLine, " claims from "), realLine);

    // neither program keeps a private copy of the path: both call the rule, and the pack's folder name appears in no code line
    const fs::path cli = repo / "backend" / "cli" / "nexa_cli.cpp";
    const fs::path composition = repo / "frontend" / "rendering" / "unreal" / "NexaProjection" / "Source" / "NexaProjection" / "Public" / "NexaComposition.h";
    const std::string cliText = slurp(cli), compositionText = slurp(composition);
    h.check("R4_the_cli_calls_the_shared_rule", contains(cliText, "nexa::knowledge::choosePack("), cli.string());
    h.check("R4_the_studio_calls_the_shared_rule", contains(compositionText, "nexa::knowledge::choosePack("), composition.string());
    h.check("R4_neither_program_writes_the_pack_path_itself",
            !cliText.empty() && !compositionText.empty() && !contains(cliText, "dwelling-candidates-20260913") && !contains(compositionText, "dwelling-candidates-20260913"));
  }

  fs::remove_all(scratch, ec);
  return h.finish(result);
}
