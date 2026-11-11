// The one rule for which knowledge pack a running NEXA uses. The CLI and the Studio both call it (board cell W0-BE,
// 2026-09-30).
//
// Until then each program kept its own copy of the pack's path. The restructure of 2026-09-26 moved the pack to
// backend/assets and updated only the CLI's copy, so every Studio run afterwards answered unaided and said so in
// logs/app ("NexaKnowledge: none found - this run answers unaided"). Now the path is written once, here.
//
// The rule, in order:
//   NEXA_KNOWLEDGE_PACK=none          knowledge is switched off, for a comparison run
//   NEXA_KNOWLEDGE_PACK=<anything>    that pack (a pack file or a folder of packs), used as given: when it cannot be
//                                     read the run records an honest coverage failure, it never falls back to another
//   unset or empty                    the shipped pack, found by walking up from each anchor in the caller's order
//                                     (the Studio's project folder, the executable's folder, the working directory)
//   nothing found                     none, and the log line says where it looked
#pragma once

#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

#include "nexa/knowledge/claim_store.hpp"

namespace nexa::knowledge {

/** Where the shipped pack sits below the repository (or install) root. The only place in NEXA this path is written. */
inline constexpr const char* kShippedPackRelative = "backend/assets/knowledge/dwelling-candidates-20260913";

/** How many folders above an anchor are searched: frontend/studio is two below the root, the CLI's builds/windows-x64/release/bin four. */
inline constexpr int kPackSearchLevels = 8;

struct PackChoice {
  enum class Basis { Named, SwitchedOff, Shipped, NotFound };
  Basis basis = Basis::NotFound;
  std::string path;                   ///< the pack to load; empty when SwitchedOff or NotFound
  std::vector<std::string> searched;  ///< the anchors that were walked, named in the NotFound line
};

/**
 * `environment` is the value of NEXA_KNOWLEDGE_PACK, nullptr when it is not set. `anchors` are searched in order and an
 * empty anchor is skipped. Nothing is loaded here; the caller loads `path` and passes the result to describePackChoice.
 */
inline PackChoice choosePack(const char* environment, const std::vector<std::filesystem::path>& anchors, const char* shippedRelative = kShippedPackRelative) {
  PackChoice choice;
  const std::string named = environment ? environment : "";
  if (named == "none") { choice.basis = PackChoice::Basis::SwitchedOff; return choice; }
  if (!named.empty()) { choice.basis = PackChoice::Basis::Named; choice.path = named; return choice; }
  for (const auto& anchor : anchors) {
    if (anchor.empty()) continue;
    choice.searched.push_back(anchor.string());
    std::filesystem::path at = anchor;
    for (int up = 0; up < kPackSearchLevels; ++up) {
      std::error_code ec;
      const std::filesystem::path candidate = at / shippedRelative;
      if (std::filesystem::is_directory(candidate, ec)) {
        choice.basis = PackChoice::Basis::Shipped;
        choice.path = candidate.lexically_normal().string();
        return choice;
      }
      if (!at.has_parent_path() || at.parent_path() == at) break;
      at = at.parent_path();
    }
  }
  return choice;
}

/**
 * The words both programs log, after "Knowledge: " (CLI) or "NexaKnowledge: " (Studio). `loaded` is the source the
 * caller built from `choice.path`, or nullptr when there was nothing to load. It states the fact only; each caller adds
 * what the fact means for its own run ("this run answers unaided", "completion will have no retrieved candidates").
 */
inline std::string describePackChoice(const PackChoice& choice, const KnowledgePackSource* loaded) {
  switch (choice.basis) {
    case PackChoice::Basis::SwitchedOff:
      return "none (switched off by NEXA_KNOWLEDGE_PACK=none)";
    case PackChoice::Basis::NotFound: {
      std::string where;
      for (const auto& s : choice.searched) where += (where.empty() ? "" : ", ") + s;
      return std::string("none (NEXA_KNOWLEDGE_PACK is not set, and ") + kShippedPackRelative + " was not found within "
             + std::to_string(kPackSearchLevels) + " folders above " + (where.empty() ? std::string("any anchor") : where) + ")";
    }
    case PackChoice::Basis::Named:
    case PackChoice::Basis::Shipped:
      break;
  }
  const std::string basis = choice.basis == PackChoice::Basis::Named ? "named by NEXA_KNOWLEDGE_PACK" : "shipped";
  if (loaded && loaded->available()) {
    const LocalClaimStore& store = loaded->store();
    return "loaded " + choice.path + " (" + basis + "; " + store.describe() + ", " + std::to_string(store.claimCount())
           + " claims from " + std::to_string(store.sources().size()) + " source(s))";
  }
  std::string why = "it could not be read";
  if (loaded && !loaded->store().problems().empty()) why = loaded->store().problems().front();
  return "not available " + choice.path + " (" + basis + "; " + why + ")";
}

// ---------------------------------------------------------------- the requirements pack (2026-10-22, plan step S4)
/** Where a shipped requirements pack would sit: the regulations' size rules NEXA's model read
 *  (machine-learning/knowledge/tools/build_pack.py). Shipping one there is the owner's decision; until then a run names
 *  it with NEXA_REQUIREMENTS_PACK. */
inline constexpr const char* kRequirementsPackRelative = "backend/assets/knowledge/requirements";

/** The same rule as choosePack, for the requirements pack: NEXA_REQUIREMENTS_PACK names one, "none" switches it off,
 *  else the shipped folder is looked for above the anchors. */
inline PackChoice chooseRequirementsPack(const char* environment, const std::vector<std::filesystem::path>& anchors) {
  return choosePack(environment, anchors, kRequirementsPackRelative);
}

// ---------------------------------------------------------------- the brief vocabulary (2026-10-29, plan G1)
/** Where the words a brief is read with sit: units, number words, grammar words and roles, each with its source
 *  (docs/roadmap/NEXA-DESIGN-FROM-ANY-BRIEF-PLAN-2026-10-29.md). The only place in NEXA this path is written. */
inline constexpr const char* kVocabularyPackRelative = "backend/assets/knowledge/vocabulary";
inline constexpr const char* kBriefVocabularyFile = "brief-vocabulary-v1.json";
/** What published sources define a brief's words to mean, each with its own sentence and link (2026-10-30), in the same
 *  folder: read before what NEXA's model learned. */
inline constexpr const char* kBriefDefinitionsFile = "brief-word-definitions-v1.json";
/** The rates a design is priced with (2026-10-30, the owner's budget-aware design), in the same folder: one official, dated
 *  document of a named place, each rate with its page (nexa/revision/cost_estimate.hpp reads it). */
inline constexpr const char* kPlinthAreaRatesFile = "plinth-area-rates-v1.json";
/** The price book of a finished house's list (2026-11-08, the owner: everything bought where the deal is best), in the same
 *  folder: Indian stores' offers per item, the official norms of materials and labour per unit of work, and wages, each
 *  with its source (nexa/revision/bill_of_materials.hpp reads it). */
inline constexpr const char* kPriceBookFile = "price-book-v1.json";
/** The places NEXA recognises in a person's words (2026-10-30, checkpoint E: India's official list of states and union
 *  territories, and the places its documents say they are for), in the same folder (nexa/application/place.hpp reads it). */
inline constexpr const char* kPlacesFile = "places-v1.json";
/** The finishes and colours NEXA draws materials with, each with its source (2026-10-31). */
inline constexpr const char* kFinishesFile = "finishes-v1.json";
/** The architectural languages a storeyed thing can be built in, each number with its source (2026-11-05, the owner's
 *  references): read by the storey planner and the envelope through nexa/planning/styles.hpp. */
inline constexpr const char* kStylesFile = "styles-v1.json";
/** The texture sets the Studio draws a material word with, when the set is on this machine (2026-11-05, reference 3). */
inline constexpr const char* kTexturesFile = "textures-v1.json";
/** The world around a building and the light it stands in - the times of day, the ground, a road, the trees - each with its
 *  source (2026-11-04, the owner's request: the look of the owner's NEXA-3 viewer). Read by the Studio's view only. */
inline constexpr const char* kLookFile = "look-v1.json";

/** The same rule as choosePack: NEXA_VOCABULARY_PACK names a folder, "none" switches it off, else the shipped folder is
 *  looked for above the anchors. */
inline PackChoice chooseVocabularyPack(const char* environment, const std::vector<std::filesystem::path>& anchors) {
  return choosePack(environment, anchors, kVocabularyPackRelative);
}

/** The words both programs log after "Requirements: ": where the size rules came from and how many there are. */
inline std::string describeRequirementsChoice(const PackChoice& choice, const LocalClaimStore* store, std::size_t rules) {
  switch (choice.basis) {
    case PackChoice::Basis::SwitchedOff: return "none (switched off by NEXA_REQUIREMENTS_PACK=none); no size is checked against the documents";
    case PackChoice::Basis::NotFound: return std::string("none (NEXA_REQUIREMENTS_PACK is not set, and ") + kRequirementsPackRelative + " was not found); no size is checked against the documents";
    default: break;
  }
  const std::string basis = choice.basis == PackChoice::Basis::Named ? "named by NEXA_REQUIREMENTS_PACK" : "shipped";
  if (store && store->available())
    return "loaded " + choice.path + " (" + basis + "; " + store->describe() + ", " + std::to_string(rules) + " size rule(s) from " + std::to_string(store->sources().size()) + " source(s))";
  return "not available " + choice.path + " (" + basis + "; " + (store && !store->problems().empty() ? store->problems().front() : std::string("it could not be read")) + "); no size is checked against the documents";
}

}  // namespace nexa::knowledge
