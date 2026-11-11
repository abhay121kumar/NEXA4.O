// nexa::revision — the outcome contract: what every reply says, in this order and nothing else first (the owner's
// checkpoint of 2026-10-28, plan docs/roadmap/NEXA-OUTCOME-CONTRACT-CHECKPOINT-PLAN-2026-10-28.md).
//
//   Requested   what the person asked, as read, and what NEXA understood it to mean
//   Assumed     what NEXA chose that the person did not say, each with its level (safe default, visible, ask first)
//   Verified    what the system can prove, by kind: intent, geometric, constraint, regulatory, construction - each
//               measured on the world or the checks that ran, never taken from the words of the reply
//   Now         the thing as it stands, one line
//
// The detail (every reason, every sentence that changes an assumption, the whole of what NEXA used to say) is given
// only when the person says they did not understand ("explain", "I did not understand", "tell me more").
//
// One record per sentence, for the Studio and the CLI alike, composed from what the sentence's own path produced: the
// amendment, the change outcome, the plans before and after, the world before and after. Nothing here names a kind of
// thing or a part of one: every name comes from the answer being talked about, and the plain words for what a part is
// come from the construction vocabulary (planning/vocabulary.hpp).
//
// Independent verification (the owner: "a model can say it moved the kitchen while the underlying geometry remains
// unchanged"): before a sentence, every built piece's own content is fingerprinted (the world's canonical form of the
// entity, hashed); after it, the plan's difference is held against the world - every piece the plan says changed must
// differ, every piece it says is untouched must be identical, every piece added must stand, every piece removed must
// be gone. A piece that changed behind the plan's back is said as a failed check, never hidden. The part the sentence
// named is measured on its built pieces against what was asked.
//
// Failure policy: no claim of success without the state check above; no silent partial success (what changed beyond
// the named parts is said); atomic edits and recovery come from the change path (change_by_diff.hpp: a failure
// part-way is undone as one) and are recorded here as attempted / changed / failed / restored; a value the person
// stated earlier that changed without being named is a failed preservation check.
//
// Pure apart from the ledger, which appends one JSON line per sentence to logs/outcomes/ and keeps the six measures
// of the first minute beside it (section 3c of the plan). Game thread in the Studio, the one thread in the CLI.
#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "nexa/application/assumptions_account.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/pending_ask.hpp"
#include "nexa/application/request_anchor.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/foundation/geometry.hpp"
#include "nexa/planning/styles.hpp"
#include "nexa/foundation/log_paths.hpp"
#include "nexa/foundation/logger.hpp"
#include "nexa/foundation/serialization.hpp"
#include "nexa/knowledge/relations.hpp"
#include "nexa/planning/band_layout.hpp"
#include "nexa/planning/vocabulary.hpp"
#include "nexa/revision/change_by_diff.hpp"
#include "nexa/revision/cost_estimate.hpp"
#include "nexa/revision/proposal.hpp"
#include "nexa/world/geometry_query.hpp"
#include "nexa/world/origin.hpp"
#include "nexa/world/world.hpp"

namespace nexa::revision {

using nexa::foundation::Json;

// ---- the kinds of correctness, and what NEXA can say of each (the owner's gap 2)
enum class CheckKind { Intent, Geometric, Constraint, Regulatory, Construction };
enum class CheckStatus { Passed, Failed, Flagged, NeedsProfessional, NotChecked };
inline const char* name(CheckKind k) {
  switch (k) { case CheckKind::Intent: return "intent"; case CheckKind::Geometric: return "geometric"; case CheckKind::Constraint: return "constraint";
               case CheckKind::Regulatory: return "regulatory"; default: return "construction"; }
}
inline const char* name(CheckStatus s) {
  switch (s) { case CheckStatus::Passed: return "passed"; case CheckStatus::Failed: return "failed"; case CheckStatus::Flagged: return "flagged";
               case CheckStatus::NeedsProfessional: return "needs a professional"; default: return "not checked"; }
}
struct Check { CheckKind kind = CheckKind::Intent; CheckStatus status = CheckStatus::NotChecked; std::string what; };

/** One assumption as the contract carries it: what NEXA took, why, the sentence that changes it, and its level. */
struct Assumed { std::string what, why, change; nexa::application::AssumptionLevel level = nexa::application::AssumptionLevel::Visible; };

/** A value the person stated, kept to see that no sentence changes it unnamed (the owner's failure policy: conflicts
 *  preserve the person's earlier decisions). */
struct StatedFact { std::string part, measure; double value = 0.0; };
inline std::vector<StatedFact> statedFactsOf(const nexa::knowledge::PhysicalGraph& g) {
  std::vector<StatedFact> out;
  for (const auto& d : g.dimensions) if (d.provenance == nexa::knowledge::Provenance::UserStated) out.push_back({d.part, nexa::application::amendment_detail::wordOfMeasure(d.measure), d.si()});
  for (const auto& p : g.parts) if (p.count_stated) out.push_back({p.id, "count", static_cast<double>(p.count)});
  return out;
}

/** Every built piece's own content, hashed, by its plan key; and the world's hash and size. Taken before and after a
 *  sentence, so what the plan says changed can be held against what the world shows. */
struct Fingerprints {
  std::map<std::string, std::uint64_t> by_key;    // the entity's own content (its canonical form, hashed)
  std::map<std::string, std::uint64_t> pose_by_key;   // where it stands in the world (its composed transform, hashed): a piece that only moved with its parent keeps this
  std::map<std::string, std::uint64_t> timeline_by_key;   // its keyframes on the world's timeline (when it rises in the build), hashed (2026-10-30)
  std::uint64_t hash = 0;
  std::size_t pieces = 0;
  bool known = false;
};
inline std::uint64_t poseHash(const nexa::foundation::Transform& t) {
  char b[160];
  std::snprintf(b, sizeof b, "%.5f %.5f %.5f | %.4f %.4f %.4f | %.5f %.5f %.5f", t.position.x, t.position.y, t.position.z, t.rotation_deg.x, t.rotation_deg.y, t.rotation_deg.z, t.scale.x, t.scale.y, t.scale.z);
  return nexa::foundation::fnv1a64(b);
}
/** A piece's own content: its record without the list of what hangs on it, and its components. The world's canonical
 *  form of an entity carries its children, so a wall that two new windows were hung on read as "changed" though
 *  nothing of the wall itself had (the owner's run of 2026-10-28 18:36: "1 changed that the plan did not name (south
 *  wall)"). A removed child is still seen: the removed piece is in the plan's difference, and the parent is unchanged. */
inline std::uint64_t ownContentHash(const nexa::world::World& w, nexa::foundation::Id id) {
  nexa::foundation::Json j; j["entity"] = nexa::world::World::entityToJson(w.entity(id)); j["entity"].erase("children");
  nexa::foundation::Json comps = nexa::foundation::Json::array(); for (nexa::foundation::Id c : w.componentsOf(id)) comps.push_back(nexa::world::World::componentToJson(w.component(c)));
  j["components"] = comps;
  return nexa::foundation::fnv1a64(j.dump());
}
inline Fingerprints fingerprintsOf(const nexa::world::World& w, const nexa::creation::SynthesisState& built) {
  Fingerprints f; f.known = true; f.hash = w.contentHash(); f.pieces = w.entities().size();
  // each entity's keyframes, in the timeline's own order: the moment it rises in the build is held there, not in its content
  std::map<nexa::foundation::Id, std::string> story;
  for (const auto& k : w.timeline().keys) story[k.target] += std::to_string(k.t) + "|" + k.var + "|" + nexa::foundation::propertyToJson(k.value).dump() + ";";
  for (const auto& [key, id] : built.ids) if (w.hasEntity(id)) {
    f.by_key[key] = ownContentHash(w, id); f.pose_by_key[key] = poseHash(nexa::world::worldTransform(w, id));
    const auto s = story.find(id); f.timeline_by_key[key] = nexa::foundation::fnv1a64(s == story.end() ? std::string() : s->second);
  }
  return f;
}

struct OutcomeContract {
  // Proposed: a change priced and drawn over the design that stands, not built; Dropped: a proposal rejected, or stale (its
  // design version no longer stands), nothing built (2026-10-30, the owner's budget-aware design)
  enum class Result { Built, NotBuilt, Started, Changed, Rebuilt, Refused, NotApplied, Answered, Pending, View, TakenBack, PutBack, Explained, Proposed, Dropped, Nothing };
  Result result = Result::Nothing;
  std::string said, read_as;                 // the person's words; the sentence read in their place, when one was
  std::vector<std::string> requested;        // point-wise
  std::vector<Assumed> assumed;
  std::vector<Check> verified;
  std::string now;                           // the thing as it stands, one line
  // what it costs (2026-10-30): a few lines between Verified and Now - the estimate and what it leaves out, a proposal's
  // increment and revised total, the budget compared; the per-floor lines and every basis only in the whole account
  std::vector<std::string> cost, cost_full;
  std::uint64_t design_version = 0;          // the design version standing after the sentence (0: none kept)
  std::uint64_t proposal_id = 0;             // the proposal the sentence made, changed, approved or dropped (0: none)
  std::string proposal_status;
  std::string attempted, changed, failed, restored;   // the record (the owner's failure policy)
  std::string detail;                        // the whole account in NEXA's older words, for "explain"
  std::vector<std::string> open_questions;
  double seconds = 0.0;                      // from the sentence to this reply
  std::uint64_t hash_before = 0, hash_after = 0;
  std::size_t pieces_before = 0, pieces_after = 0;
  std::size_t changed_pieces = 0, added_pieces = 0, removed_pieces = 0, untouched_pieces = 0, preserved_pieces = 0, moved_with_parent_pieces = 0, overreached_pieces = 0;
  bool intent_verified = false, preservation_checked = false, preserved_all = false;
  std::string stamp;

  static const char* name(Result r) {
    switch (r) {
      case Result::Built: return "built"; case Result::NotBuilt: return "not built"; case Result::Started: return "started"; case Result::Changed: return "changed";
      case Result::Rebuilt: return "rebuilt"; case Result::Refused: return "refused"; case Result::NotApplied: return "not applied"; case Result::Answered: return "answered"; case Result::Pending: return "pending";
      case Result::View: return "view"; case Result::TakenBack: return "taken back"; case Result::PutBack: return "put back"; case Result::Explained: return "explained";
      case Result::Proposed: return "proposed"; case Result::Dropped: return "dropped";
      default: return "nothing";
    }
  }
  bool applied() const { return result == Result::Built || result == Result::Changed || result == Result::Rebuilt || result == Result::TakenBack || result == Result::PutBack; }
  bool isChange() const { return result == Result::Changed || result == Result::Rebuilt || result == Result::Refused || result == Result::NotApplied; }

  /** The four blocks, point-wise, in the owner's order; the last line says how to get the whole account. */
  std::string reply() const {
    std::string s = "Requested:";
    if (requested.empty()) s += "\n- " + said;
    for (const auto& r : requested) s += "\n- " + r;
    s += assumedBlock(false);
    s += "\nVerified:";
    if (verified.empty()) s += "\n- nothing to check: nothing was changed";
    for (const auto& v : verified) s += "\n- " + prefix(v.status) + v.what;
    if (!cost.empty()) { s += "\nCost:"; for (const auto& c : cost) s += "\n- " + c; }
    s += "\nNow: " + (now.empty() ? std::string("nothing stands yet") : now) + " (say \"explain\" for every detail)";
    return s;
  }
  /** The whole account: every assumption with its reason and the sentence that changes it, every check with its kind,
   *  the record, and what NEXA said in its older, longer words. Given only when the person asks for it. */
  std::string explain() const {
    std::string s = "The whole of it, for \"" + said + "\":";
    s += "\nRequested:";
    if (requested.empty()) s += "\n- " + said;
    for (const auto& r : requested) s += "\n- " + r;
    s += assumedBlock(true);
    s += "\nVerified, by kind:";
    for (const auto& v : verified) s += std::string("\n- ") + revision::name(v.kind) + ", " + revision::name(v.status) + ": " + v.what;
    if (verified.empty()) s += "\n- nothing to check: nothing was changed";
    if (!cost.empty() || !cost_full.empty()) { s += "\nCost:"; for (const auto& c : cost) s += "\n- " + c; for (const auto& c : cost_full) s += "\n- " + c; }
    if (!open_questions.empty()) { s += "\nOpen questions:"; for (const auto& q : open_questions) s += "\n- " + q; }
    s += "\nRecord: attempted " + (attempted.empty() ? std::string("nothing") : attempted) + "; changed " + (changed.empty() ? std::string("nothing") : changed)
       + "; failed " + (failed.empty() ? std::string("nothing") : failed) + "; restored " + (restored.empty() ? std::string("nothing") : restored)
       + "; " + secondsWords(seconds) + "; pieces " + std::to_string(pieces_before) + " -> " + std::to_string(pieces_after) + "; content " + std::to_string(hash_before) + " -> " + std::to_string(hash_after) + ".";
    if (!detail.empty()) s += "\nIn full, as NEXA said it:\n" + detail;
    s += "\nNow: " + (now.empty() ? std::string("nothing stands yet") : now);
    return s;
  }
  Json toJson() const {
    Json a = Json::array(); for (const auto& x : assumed) a.push_back(Json{{"what", x.what}, {"why", x.why}, {"change", x.change}, {"level", nexa::application::name(x.level)}});
    Json v = Json::array(); for (const auto& x : verified) v.push_back(Json{{"kind", revision::name(x.kind)}, {"status", revision::name(x.status)}, {"what", x.what}});
    return Json{{"stamp", stamp}, {"result", name(result)}, {"said", said}, {"read_as", read_as}, {"requested", requested}, {"assumed", a}, {"verified", v}, {"now", now},
                {"attempted", attempted}, {"changed", changed}, {"failed", failed}, {"restored", restored}, {"open_questions", open_questions}, {"seconds", seconds},
                {"hash_before", std::to_string(hash_before)}, {"hash_after", std::to_string(hash_after)}, {"pieces_before", pieces_before}, {"pieces_after", pieces_after},
                {"changed_pieces", changed_pieces}, {"added_pieces", added_pieces}, {"removed_pieces", removed_pieces}, {"untouched_pieces", untouched_pieces},
                {"preserved_pieces", preserved_pieces}, {"moved_with_parent_pieces", moved_with_parent_pieces}, {"overreached_pieces", overreached_pieces}, {"intent_verified", intent_verified},
                {"preservation_checked", preservation_checked}, {"preserved_all", preserved_all}, {"cost", cost}, {"design_version", design_version},
                {"proposal_id", proposal_id}, {"proposal_status", proposal_status}, {"reply", reply()}};
  }

 private:
  static std::string prefix(CheckStatus s) {
    switch (s) { case CheckStatus::Failed: return "NOT: "; case CheckStatus::Flagged: return "flagged: "; case CheckStatus::NeedsProfessional: return "needs a professional: "; case CheckStatus::NotChecked: return "not checked: "; default: return ""; }
  }
  static std::string secondsWords(double s) { char b[48]; if (s < 1.0) std::snprintf(b, sizeof b, "%.0f ms", s * 1000.0); else std::snprintf(b, sizeof b, "%.1f s", s); return b; }
  /** Short: one line per level, the items' values only, capped. Full: every item with its reason and change sentence. */
  std::string assumedBlock(bool full) const {
    using nexa::application::AssumptionLevel;
    if (assumed.empty()) return "\nAssumed: nothing.";
    std::string s = "\nAssumed:";
    if (full) {
      for (const auto& a : assumed)
        s += std::string("\n- [") + nexa::application::name(a.level) + "] " + a.what + (a.why.empty() ? "" : ": " + a.why) + (a.change.empty() ? std::string(" (not by a sentence yet)") : ". To change it, say: " + a.change);
      return s;
    }
    for (const AssumptionLevel level : {AssumptionLevel::AskFirst, AssumptionLevel::Visible, AssumptionLevel::SafeDefault}) {
      std::vector<const Assumed*> here; for (const auto& a : assumed) if (a.level == level) here.push_back(&a);
      if (here.empty()) continue;
      const std::size_t cap = level == AssumptionLevel::SafeDefault ? 4 : 8;
      std::string items;
      for (std::size_t i = 0; i < here.size() && i < cap; ++i) items += (i ? "; " : "") + here[i]->what + (level == AssumptionLevel::AskFirst && !here[i]->change.empty() ? " (say: " + here[i]->change + ")" : "");
      if (here.size() > cap) items += "; and " + std::to_string(here.size() - cap) + " more";
      s += std::string("\n- ") + (level == AssumptionLevel::AskFirst ? "asked first: " : level == AssumptionLevel::Visible ? "assumed, check it: " : "NEXA's usual rule, safe to change: ") + items;
    }
    return s;
  }
};

/** Everything a sentence's own path produced, handed to the composer. Pointers may be null when the path had no such
 *  thing (a pleasantry has no amendment); the composer says only what it was given. */
struct OutcomeInputs {
  std::string said, read_note, old_reply;
  OutcomeContract::Result result = OutcomeContract::Result::Nothing;
  const nexa::knowledge::PhysicalGraph* graph = nullptr;                 // what NEXA understands now
  const nexa::planning::CreationPlan* plan_before = nullptr;              // the plan the thing stood on before the sentence
  const nexa::planning::CreationPlan* plan = nullptr;                     // the plan it stands on now
  const nexa::application::Amendment* amendment = nullptr;
  const ChangeOutcome* change = nullptr;
  const nexa::application::PendingAsk* chose = nullptr;                  // what NEXA chose instead of asking, for this sentence
  const nexa::application::PendingAsk* asked = nullptr;                  // what NEXA asked first
  const nexa::planning::CompletenessGate* gate = nullptr;
  const nexa::knowledge::Assessment* assessment = nullptr;
  std::vector<std::string> limitations, notes, open_questions, added_parts;
  const nexa::world::World* world = nullptr;                              // the world after the sentence
  const nexa::creation::SynthesisState* built = nullptr;                  // plan key -> entity, after
  Fingerprints before, after;
  std::vector<StatedFact> stated_before;
  nexa::application::BuiltSizes built_sizes;
  double seconds = 0.0;
  bool from_kept_answers = false;
  bool drawing = false;                                                   // the pieces are still being drawn
  std::uint64_t hash_expected = 0;                                        // take back / put back: the content the thing must have now (0: unknown)
  bool draft_open = false;                                                // take back / put back on a draft (2026-10-31): nothing built changes; with no built thing there is no content to compare
  // G1 (2026-10-29): what the brief reader read that the request's own reader does not say, and what it could not read
  // (nexa/application/brief_reply.hpp); a build or a start only
  std::vector<std::string> brief_lines, brief_unread;
  // the plot the person gave, its two plan sizes in metres (brief_reply.hpp ReplyPart::site_m); empty when none was read.
  // A build holds its floors against it (2026-10-29, the review: a plot is not a footprint).
  std::vector<double> brief_site_m;
  // the budget-aware design (2026-10-30): the proposal the sentence made, changed, approved or dropped (null: none); what the
  // design built costs (a build); what the estimate is for (the person's money, the use); the design version after it
  const Proposal* proposal = nullptr;
  std::optional<CostEstimate> estimate;
  EstimateContext estimate_context;
  // the store price list's lines for this result (2026-11-08: every amount in the conversation from the one price list once
  // one is loaded, never two totals); when given, they are the Cost section wherever there is one, and on "explain" too
  std::vector<std::string> price_list;
  std::uint64_t design_version = 0;
  // `world` and `built` are a proposal's trial world - its plan built apart from what is on screen (2026-10-30, checkpoint
  // C): the checks measured on them say "planned", never "stand"; what is on screen is judged by `before` and `after`
  bool planned_only = false;
};

namespace outcome_detail {
using nexa::application::amendment_detail::nameOf;
using nexa::application::amendment_detail::plainMetres;
using nexa::application::amendment_detail::thingWord;

inline std::string metres2(double v) { char b[32]; std::snprintf(b, sizeof b, "%.2f", v); std::string s = b; while (s.find('.') != std::string::npos && (s.back() == '0' || s.back() == '.')) { const bool dot = s.back() == '.'; s.pop_back(); if (dot) break; } return s + " m"; }
inline std::string capital(std::string s) { if (!s.empty()) s[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(s[0]))); return s; }
inline std::string withoutEnd(std::string s) { while (!s.empty() && (s.back() == '.' || s.back() == ' ')) s.pop_back(); return s; }

/** The entity that IS an understood part's first copy, by its plan key. */
inline nexa::foundation::Id entityOfPart(const nexa::world::World& w, const nexa::creation::SynthesisState& built, const std::string& partId) {
  for (const std::string& k : {partId, partId + "#1"}) { const auto it = built.ids.find(k); if (it != built.ids.end() && w.hasEntity(it->second)) return it->second; }
  return nexa::foundation::kNoId;
}
/** How far a part's built pieces reach along one measure, from the world's own geometry; none when it has no pieces.
 *  A part that is a frame for its pieces (no shape of its own) is measured from its own base upwards for its height:
 *  what hangs below the base (a slab under the storey) is not the part's height. */
inline std::optional<double> measuredExtent(const nexa::world::World& w, const nexa::creation::SynthesisState& built, const std::string& partId, const std::string& measure) {
  const nexa::foundation::Id id = entityOfPart(w, built, partId);
  if (id == nexa::foundation::kNoId) return std::nullopt;
  nexa::foundation::Aabb all; for (const auto& b : nexa::world::occupancy(w, id)) all.add(b);
  if (all.empty()) return std::nullopt;
  const bool frame = nexa::world::geometryOf(w, id) == nullptr;
  if (measure == "height" || measure == "thickness") return frame ? all.max.z - nexa::world::worldTransform(w, id).position.z : all.sizeZ();
  if (measure == "length") return all.sizeX();
  if (measure == "width" || measure == "diameter") return all.sizeY();
  return std::nullopt;
}
/** How many copies of an understood part stand in the world (its own entities, by origin). */
inline std::size_t copiesInWorld(const nexa::world::World& w, const std::string& partId) {
  std::size_t n = 0;
  for (const auto& [id, e] : w.entities()) { if (e.category != "understood.part") continue; const auto o = nexa::world::originOf(w, id); if (o && o->semantic_entity_id == partId) ++n; }
  return n;
}
/** The whole thing's reach on its built pieces. */
inline nexa::foundation::Aabb extentOfAll(const nexa::world::World& w) {
  nexa::foundation::Aabb all;
  for (const nexa::foundation::Id r : w.roots()) for (const auto& b : nexa::world::occupancy(w, r)) all.add(b);
  return all;
}
/** The understood part a planned piece belongs to (its origin record), else its own key. */
inline std::string partOfKey(const nexa::planning::CreationPlan& plan, const std::string& key) {
  for (const auto& e : plan.entities) if (e.key == key) {
    if (e.components.is_object() && e.components.contains("origin") && e.components.at("origin").is_object()) { const std::string id = e.components.at("origin").value("semantic_entity_id", std::string()); if (!id.empty()) return id; }
    return e.key;
  }
  return key;
}
inline std::string joinNames(const std::vector<std::string>& names, std::size_t cap = 3) {
  std::string s; for (std::size_t i = 0; i < names.size() && i < cap; ++i) s += (i ? ", " : "") + names[i];
  if (names.size() > cap) s += " and " + std::to_string(names.size() - cap) + " more";
  return s;
}
/** The one line of what stands: the parts by what they are (the vocabulary's words), the pieces, what is not done. */
inline std::string nowLine(const nexa::knowledge::PhysicalGraph* g, const nexa::planning::CreationPlan* plan, std::size_t pieces, bool drawing, std::size_t notDone, std::size_t assumptions) {
  if (!g || g->parts.empty()) return pieces == 0 ? std::string("nothing stands yet") : std::to_string(pieces) + " pieces stand";
  namespace voc = nexa::planning::vocabulary;
  std::string s = capital(g->subject.empty() ? thingWord(*g) : g->subject) + ": ";
  std::map<std::string, int> byRole; std::vector<std::string> others;
  for (const auto& p : g->parts) {
    const std::string role = nexa::knowledge::name(p.role);
    if (role == "level" || role == "space" || role == "opening") byRole[role] += std::max(1, p.count);
    else others.push_back(p.count > 1 ? std::to_string(p.count) + " " + p.name : p.name);
  }
  // the rooms the plan laid out, counted by their own layer, whose name is the vocabulary's noun for a space (no building
  // word is typed here); the ones the answer never named are NEXA's assumed rooms (2026-10-27).
  // When the plan lays rooms out, the rooms that stand are its rooms - the ones the answer named and the ones NEXA assumed -
  // and a room it could not lay out (a marker) is not one that stands. Until 2026-10-29 the laid-out regions were added
  // to the understood rooms, which counted every named room twice: a brief's four named rooms, laid out, read "10 rooms".
  if (plan) { const std::string spaceLayer = voc::plainRoleNoun("space", false); int spaces = 0; for (const auto& e : plan->entities) if (e.components.is_object() && e.components.contains("detail") && e.components.at("detail").is_object() && e.components.at("detail").value("layer", std::string()) == spaceLayer) ++spaces; if (spaces > 0) byRole["space"] = spaces; }
  std::string items;
  for (const char* role : {"level", "space", "opening"}) if (byRole.count(role)) items += (items.empty() ? "" : ", ") + std::to_string(byRole[role]) + " " + voc::plainRoleNoun(role, byRole[role] != 1);
  if (!others.empty()) items += (items.empty() ? "" : "; ") + joinNames(others, 6);
  s += items;
  s += "; " + std::to_string(pieces) + " pieces" + (drawing ? " so far, still being drawn" : "");
  if (notDone) s += "; " + std::to_string(notDone) + (notDone == 1 ? " thing" : " things") + " not done yet";
  if (assumptions) s += "; " + std::to_string(assumptions) + (assumptions == 1 ? " assumption" : " assumptions");
  return s;
}
inline Assumed ofPoint(const nexa::application::AssumedPoint& p) {
  Assumed a; a.level = nexa::application::levelOf(p); a.why = p.why; a.change = p.change;
  a.what = p.what == "added" ? "added " + p.about + (p.value == "1" ? std::string() : ", " + p.value + " of them") : p.about + " " + p.what + ": " + p.value;
  return a;
}
/** The layers the plan now carries that the plan before did not (a change brings its own conventions with it). */
inline std::vector<Assumed> newLayers(const nexa::planning::CreationPlan* before, const nexa::planning::CreationPlan* now) {
  std::vector<Assumed> out;
  if (!now || !now->assumed.is_array()) return out;
  auto key = [](const Json& a) { return a.value("about_name", std::string()) + "|" + a.value("what", std::string()) + "|" + a.value("value", std::string()); };
  std::set<std::string> had; if (before && before->assumed.is_array()) for (const auto& a : before->assumed) if (a.is_object()) had.insert(key(a));
  for (const auto& a : now->assumed) {
    if (!a.is_object() || had.count(key(a))) continue;
    nexa::application::AssumedPoint p{a.value("about_name", std::string()), a.value("what", std::string()), a.value("value", std::string()), a.value("why", std::string()), a.value("basis", std::string("convention")), a.value("change", std::string())};
    out.push_back(ofPoint(p));
  }
  return out;
}
/** What was held against the documents NEXA read: a check, never an approval. */
inline std::vector<std::string> regulatoryItems(const nexa::planning::CreationPlan* plan) {
  std::vector<std::string> out;
  if (!plan || !plan->assumed.is_array()) return out;
  for (const auto& a : plan->assumed) {
    if (!a.is_object()) continue;
    const std::string basis = a.value("basis", std::string());
    if (basis != "checked" && basis != "sourced") continue;
    out.push_back(a.value("about_name", std::string()) + " " + a.value("what", std::string()) + " " + a.value("value", std::string()) + (a.value("why", std::string()).empty() ? "" : " (" + a.value("why", std::string()) + ")"));
  }
  return out;
}
inline Check solverCheck(const nexa::planning::CreationPlan* plan) {
  Check c; c.kind = CheckKind::Constraint;
  if (!plan || !plan->solver_report.is_object() || !plan->solver_report.contains("constraints")) { c.status = CheckStatus::NotChecked; c.what = "no arrangement rule was checked"; return c; }
  int hard = 0, unmet = 0; for (const auto& k : plan->solver_report.at("constraints")) if (k.value("hard", true)) { ++hard; if (!k.value("satisfied", false)) ++unmet; }
  const bool complete = plan->solver_report.value("complete", true);
  c.status = unmet == 0 && complete ? CheckStatus::Passed : CheckStatus::Failed;
  c.what = unmet == 0 && complete ? "fits: every hard rule of the arrangement holds (" + std::to_string(hard) + " checked)" : std::to_string(unmet) + " of " + std::to_string(hard) + " hard rules of the arrangement do not hold";
  return c;
}
inline Check consistencyCheck(const nexa::knowledge::Assessment* a) {
  using nexa::knowledge::Dimension; using nexa::knowledge::Outcome;
  Check c; c.kind = CheckKind::Constraint;
  if (!a) { c.status = CheckStatus::NotChecked; c.what = "the parts' consistency was not checked"; return c; }
  int checked = 0, passed = 0;
  for (const Dimension d : {Dimension::ReferenceIntegrity, Dimension::HierarchyIntegrity, Dimension::StructuralSelfConsistency, Dimension::RelationshipConsistency, Dimension::DimensionBounds}) {
    const Outcome o = a->of(d); if (o == Outcome::NotChecked) continue; ++checked; if (o == Outcome::Pass) ++passed;
  }
  if (checked == 0) { c.status = CheckStatus::NotChecked; c.what = "the parts' consistency was not checked"; return c; }
  c.status = passed == checked ? CheckStatus::Passed : CheckStatus::Flagged;
  c.what = passed == checked ? "the parts, how they nest and connect, and their sizes are consistent (" + std::to_string(checked) + " checks)" : std::to_string(checked - passed) + " of " + std::to_string(checked) + " consistency checks did not pass outright";
  return c;
}
/** Why no size was held against a building rule (2026-10-30, checkpoint E: a document is the rule only where it is the law -
 *  the place it is built decides, and NEXA does not assume one). */
inline std::string noRuleWords(const nexa::knowledge::PhysicalGraph* g) {
  if (!g || g->brief.place.empty())
    return "no building rule was checked: you did not say where it is built, and NEXA holds a design against a document's rules only where they are the rules";
  return "no building rule was checked: NEXA has no building rules of " + g->brief.place.name + " - the documents it has are another place's, or a model for rules only";
}
inline Check regulatoryCheck(const nexa::planning::CreationPlan* plan, const nexa::knowledge::PhysicalGraph* g = nullptr) {
  Check c; c.kind = CheckKind::Regulatory;
  const auto items = regulatoryItems(plan);
  if (items.empty()) { c.status = CheckStatus::NotChecked; c.what = noRuleWords(g); return c; }
  c.status = CheckStatus::Flagged;
  c.what = std::to_string(items.size()) + (items.size() == 1 ? " size" : " sizes") + " held against the documents NEXA read (" + joinNames(items, 1) + "); a check, not an approval";
  return c;
}
inline Check constructionCheck() {
  Check c; c.kind = CheckKind::Construction; c.status = CheckStatus::NeedsProfessional;
  c.what = "not checked for building: sizes are conventions and estimates; an architect or engineer must check before anything is built";
  return c;
}
/** G1: what the brief reader read is said under Requested; here, that it is not used yet, and what it could not read. */
inline void briefChecks(const OutcomeInputs& in, OutcomeContract& c) {
  if (!in.brief_lines.empty()) {
    Check k; k.kind = CheckKind::Intent; k.status = CheckStatus::NotChecked;
    // the brief reader's reading is not used by the design, except the rooms and floors it holds (2026-10-30, checked
    // below on what stands); the model reads the same sentence and may use a number of it on its own (the owner's brief
    // in the app, 2026-10-29: the foundation came out the plot's 18.29 m by 9.14 m), so the line never says the design
    // does not follow them
    const bool someUsed = in.graph && !in.graph->brief.empty();
    namespace voc = nexa::planning::vocabulary;
    // nothing stands or is planned (a build refused, or the model still working): nothing below holds the design against
    // the brief, so the line says only that (checkpoint I, the live run of 2026-10-31 01:32: a refused first brief read
    // "the rooms and floors NEXA read from your words are built and checked below" over 0 pieces)
    if (c.result != OutcomeContract::Result::Built && !in.planned_only) {
      k.what = "nothing is built yet, so nothing NEXA read from your words is held against a design";
      c.verified.push_back(k);
      for (const auto& u : in.brief_unread) { Check n; n.kind = CheckKind::Intent; n.status = CheckStatus::NotChecked; n.what = "not understood: " + u; c.verified.push_back(n); }
      return;
    }
    // what else of the brief this reply holds the design against (checkpoint D, 2026-10-30: the line said "not used yet"
    // of the plot and the money while the same reply measured the house against the plot and the price against the money)
    std::string held;
    if (in.brief_site_m.size() == 2) held = "the plot is not designed from yet, but the " + (in.graph ? thingWord(*in.graph) : std::string("thing")) + " is held against it below";
    if (in.estimate_context.budget > 0.0) held += (held.empty() ? std::string("the money is held against the price below") : ", and the money against the price");
    std::string used = someUsed ? "the " + voc::plainRoleNoun("space", true) + " and " + voc::plainRoleNoun("level", true) + " NEXA read from your words are " + (in.planned_only ? "planned" : "built") + " and checked below" : std::string();
    if (!held.empty()) used += (used.empty() ? "" : "; ") + held;
    k.what = (used.empty() ? std::string("not used yet: ") : used + "; the rest of what it read is not used yet: ")
           + "NEXA read these from your words, but does not yet design from them or check the design against them (a size the model chose by itself can still match one)";
    c.verified.push_back(k);
  }
  for (const auto& u : in.brief_unread) { Check k; k.kind = CheckKind::Intent; k.status = CheckStatus::NotChecked; k.what = "not understood: " + u; c.verified.push_back(k); }
}
/** The plot the person gave, held against the house as built (2026-10-29, the review of the brief's account: the plot is
 *  not the house's footprint, and the model had put the plot's size on the foundation). How much open space a city's
 *  rules ask for around a house is not known to NEXA, so a house inside the plot is said as not checked, one covering the
 *  whole plot is flagged, and one larger than the plot fails. Long side against long side: the house may stand either way.
 *  Every part the answer names is also measured on its own built pieces in the world (2026-10-30, mistake 80: the floors
 *  covered the owner's plot exactly and the line said only that, while the roof's eaves and the foundation's slab reached
 *  past it): a part that reaches past the plot fails the line, named with its measured reach. NEXA's own lines to the
 *  mains, the sewer and the supply hang on the thing itself, not on a part the answer names, so they are not counted:
 *  they leave the plot by design. Without the world, only the floors are held against the plot. */
inline void siteCheck(const OutcomeInputs& in, OutcomeContract& c) {
  if (in.brief_site_m.size() != 2 || !in.graph) return;
  double fx = 0.0, fy = 0.0;
  int floorsBuilt = 0;
  for (const auto& p : in.graph->parts) {
    if (p.role != nexa::knowledge::PartRole::Level) continue;
    floorsBuilt += std::max(1, p.count);
    const auto b = in.built_sizes.find(p.id);
    if (b == in.built_sizes.end()) continue;
    if (b->second.has("length")) fx = std::max(fx, b->second.m.at("length"));
    if (b->second.has("width")) fy = std::max(fy, b->second.m.at("width"));
  }
  if (fx <= 0.0 || fy <= 0.0) return;
  const double siteLong = std::max(in.brief_site_m[0], in.brief_site_m[1]), siteShort = std::min(in.brief_site_m[0], in.brief_site_m[1]);
  const double houseLong = std::max(fx, fy), houseShort = std::min(fx, fy);
  const double cm = 0.01;
  // the thing by the answer's own word for it, never a building word typed here (check-plain-words.py)
  const std::string thing = thingWord(*in.graph);
  const std::string plot = metres2(siteLong) + " by " + metres2(siteShort), built = metres2(houseLong) + " by " + metres2(houseShort);
  // what of it reaches past the plot: each part the answer names, on its own built pieces in the world
  std::vector<std::string> reachingPast;
  if (in.world && in.built)
    for (const auto& p : in.graph->parts) {
      const std::optional<double> alongX = measuredExtent(*in.world, *in.built, p.id, "length"), alongY = measuredExtent(*in.world, *in.built, p.id, "width");
      if (!alongX || !alongY) continue;
      const double partLong = std::max(*alongX, *alongY), partShort = std::min(*alongX, *alongY);
      if (partLong > siteLong + cm || partShort > siteShort + cm) reachingPast.push_back("the " + p.name + " (" + metres2(partLong) + " by " + metres2(partShort) + ")");
    }
  const bool coversPlot = houseLong >= siteLong - cm && houseShort >= siteShort - cm;
  // a proposal's plan, measured on its trial world, is said as what it would be (2026-10-30, checkpoint C)
  const bool would = in.planned_only;
  Check k; k.kind = CheckKind::Regulatory;
  if (houseLong > siteLong + cm || houseShort > siteShort + cm) {
    k.status = CheckStatus::Failed; k.what = "the " + thing + " (" + built + ") " + (would ? "would be" : "is") + " larger than the plot you gave (" + plot + ")";
  } else if (!reachingPast.empty()) {
    // the floors by the vocabulary's word for them, never a building word typed here (check-plain-words.py)
    const bool manyFloors = floorsBuilt != 1;
    k.status = CheckStatus::Failed;
    k.what = "parts of the " + thing + (would ? " would reach" : " reach") + " past the plot you gave (" + plot + "): " + joinNames(reachingPast, 4)
           + (coversPlot ? "; its " + nexa::planning::vocabulary::plainRoleNoun("level", manyFloors) + (would ? " would cover" : manyFloors ? " cover" : " covers") + " the whole plot, with no open space around "
                           + (manyFloors ? "them" : "it")
                         : std::string());
  } else if (coversPlot) {
    k.status = CheckStatus::Flagged;
    k.what = "the " + thing + (would ? " would cover" : " covers") + " the whole plot you gave (" + plot + "), with no open space around it; how much your city's rules ask for is not known to NEXA, so this is not checked";
  } else {
    k.status = CheckStatus::NotChecked;
    k.what = "the " + thing + " (" + built + ")" + (would ? " would stand" : " stands") + " inside the plot you gave (" + plot + "); the open space your city's rules ask for around it is not known to NEXA, so it is not checked";
  }
  c.verified.push_back(k);
}
/** What NEXA read the brief's words to mean (2026-10-30, the owner's second brief): each word once, with what it brought
 *  and who gave the meaning - a document by its publisher, with its own sentence, or NEXA's model, marked so - and a
 *  second meaning a source gives. Visible: the person reads them and can say otherwise. */
inline std::vector<Assumed> briefMeanings(const nexa::knowledge::PhysicalGraph& g) {
  namespace voc = nexa::planning::vocabulary;
  std::vector<Assumed> out;
  auto who = [](const std::string& source) { return source.substr(0, source.find(", \"")); };
  auto byWhom = [&](const std::string& by, const std::string& source, const std::string& word) {
    return by == "document" ? ", as " + who(source) + " defines \"" + word + "\"" : by == "model" ? ", as NEXA's model read \"" + word + "\" (not checked by a person)"
         : by == "person" && !source.empty() ? ", as " + who(source) + " ruled \"" + word + "\" means" : std::string();
  };
  std::vector<std::string> words;
  for (const auto& s : g.brief.spaces) if (!s.word.empty() && std::find(words.begin(), words.end(), s.word) == words.end()) words.push_back(s.word);
  for (const auto& word : words) {
    std::string brought, said, by, source, quote;
    for (const auto& s : g.brief.spaces) {
      if (s.word != word) continue;
      // its other name and, when no number was said, why the count is what it is (checkpoint D), in one bracket
      std::string notes = s.names.size() > 1 ? s.names[1] : std::string();
      if (!s.count_basis.empty()) notes += (notes.empty() ? "" : "; ") + s.count_basis;
      brought += (brought.empty() ? "" : ", ") + std::to_string(s.count) + " " + s.kind + (s.count != 1 && s.kind.back() != 's' ? "s" : "")
               + (notes.empty() ? std::string() : " (" + notes + ")");
      if (said.empty()) { said = s.said; by = s.meaning_by; source = s.source; quote = s.quote; }
    }
    Assumed a; a.level = nexa::application::AssumptionLevel::Visible;
    a.what = "\"" + said + "\" read as " + brought + byWhom(by, source, word);
    a.why = quote.empty() ? "what the word means, as given" : "\"" + quote + "\"";
    out.push_back(a);
  }
  // how the kinds of space stand to each other (checkpoint D, 2026-10-30): the person's words, the relation they were read
  // as, and whose meaning of the words that is
  for (const auto& r : g.brief.relations) {
    Assumed a; a.level = nexa::application::AssumptionLevel::Visible;
    a.what = "\"" + r.said + "\" read as " + r.says;
    a.why = r.basis.empty() ? std::string("what the words mean, as given") : r.basis + (r.source.empty() ? std::string() : " (" + r.source + ")");
    out.push_back(a);
  }
  if (g.brief.level_count > 0 && !nexa::application::anchorFor(g).level_basis.empty()) {
    Assumed a; a.level = nexa::application::AssumptionLevel::Visible;
    a.what = "\"" + g.brief.level_word + "\" read as " + std::to_string(g.brief.level_count) + " " + voc::plainRoleNoun("level", g.brief.level_count != 1) + byWhom(g.brief.level_by, g.brief.level_source, g.brief.level_word);
    a.why = (g.brief.level_quote.empty() ? std::string("what the word means, as given") : "\"" + g.brief.level_quote + "\"")
          + (g.brief.level_other.empty() ? std::string() : "; it can also mean " + g.brief.level_other + " (" + who(g.brief.level_other_source) + "), which NEXA does not build yet");
    out.push_back(a);
  }
  // the architectural language a word of the brief names (2026-11-05, the owner's references), and whose reading that is;
  // what the style builds is the catalogue's own sentence, so the reply never types a style's content
  if (!g.brief.style.empty()) {
    const nexa::planning::Style& style = nexa::planning::styleOf(g.brief.style);
    Assumed a; a.level = nexa::application::AssumptionLevel::Visible;
    a.what = "\"" + g.brief.style_word + "\" read as the " + g.brief.style + " style" + byWhom(g.brief.style_by, g.brief.style_source, g.brief.style_word);
    a.why = style.says.empty() ? std::string("what the word means, as given") : style.says;
    out.push_back(a);
  }
  return out;
}
/** The rooms the person's brief asked for, counted on what stands (2026-10-30, the owner's second brief): for each kind,
 *  the rooms laid out whose names hold one of its names, each standing in the built world; and the floors a word of the
 *  brief meant, with the other meaning its source gives said beside them. */
inline void briefRoomsCheck(const OutcomeInputs& in, OutcomeContract& c) {
  if (!in.graph || !in.plan || in.graph->brief.empty()) return;
  namespace voc = nexa::planning::vocabulary;
  const std::string roomLayer = voc::plainRoleNoun("space", false);
  auto stands = [&](const std::string& key) { if (!in.world || !in.built) return false; const auto it = in.built->ids.find(key); return it != in.built->ids.end() && in.world->hasEntity(it->second); };
  for (const auto& ask : in.graph->brief.spaces) {
    std::vector<std::string> standing;
    for (const auto& e : in.plan->entities) {
      if (!e.components.is_object() || !e.components.contains("detail") || !e.components.at("detail").is_object() || e.components.at("detail").value("layer", std::string()) != roomLayer) continue;
      if (voc::holdsAny(e.name, ask.names) && stands(e.key)) standing.push_back(e.name);
    }
    Check k; k.kind = CheckKind::Intent;
    const int got = static_cast<int>(standing.size());
    // fewer than asked fails; more is flagged: a room the answer named as one of its own ("Dining Hall") is kept, and said
    k.status = got == ask.count ? CheckStatus::Passed : got < ask.count ? CheckStatus::Failed : CheckStatus::Flagged;
    k.what = std::to_string(ask.count) + " " + ask.kind + (ask.count != 1 && ask.kind.back() != 's' ? "s" : "") + " asked (\"" + ask.said + "\"), " + std::to_string(got) + (in.planned_only ? " planned" : " stand")
           + (standing.empty() ? std::string() : ": " + joinNames(standing, 4))
           + (got > ask.count ? "; the others have names of their own in the answer, so NEXA kept them" : std::string());
    c.verified.push_back(k);
  }
  if (in.graph->brief.level_count > 0) {
    int got = 0; for (const auto& p : in.graph->parts) if (p.role == nexa::knowledge::PartRole::Level && stands(p.id)) ++got;
    const nexa::application::RequestAnchor a = nexa::application::anchorFor(*in.graph);
    if (!a.level_basis.empty() && a.level_count) {
      Check k; k.kind = CheckKind::Intent;
      k.status = got == *a.level_count ? CheckStatus::Passed : CheckStatus::Failed;
      k.what = std::to_string(*a.level_count) + " " + voc::plainRoleNoun("level", *a.level_count != 1) + " from " + a.level_basis + ", " + std::to_string(got) + (in.planned_only ? " planned" : " stand");
      const auto& b = in.graph->brief;
      if (!b.level_other.empty())
        k.what += "; \"" + b.level_word + "\" can also mean " + b.level_other + " (" + b.level_other_source.substr(0, b.level_other_source.find(", \"")) + "), which NEXA does not build yet";
      c.verified.push_back(k);
    }
  }
  // How the rooms stand to each other, as the brief asked (checkpoint D, 2026-10-30), measured on the pieces. A room of its
  // own is placed inside no other. A shared wall: two rooms at most the layout's own partition apart along one side, with
  // more than a partition's length of that side in common (planning/band_layout.hpp). Inside: placed in it. Above: its
  // floor at or over the other's top. Near ("beside"): a shared wall is near; otherwise the distance is said and the ask is
  // not called met, because NEXA has no measure of near and does not yet place rooms by it.
  if (in.graph->brief.relations.empty() || !in.world || !in.built) return;
  const double wall = nexa::planning::LayoutOptions{}.partition_thickness_m, cm = 0.02;
  const std::string onPieces = in.planned_only ? " (measured on the planned pieces, built apart from what is on screen)" : " (measured on the built pieces)";
  auto namesOf = [&](const std::string& kind) { for (const auto& s : in.graph->brief.spaces) if (s.kind == kind) return s.names; return std::vector<std::string>{kind}; };
  auto roomsOf = [&](const std::string& kind) {
    std::vector<const nexa::planning::PlannedEntity*> out;
    const std::vector<std::string> names = namesOf(kind);
    for (const auto& e : in.plan->entities) {
      if (!e.components.is_object() || !e.components.contains("detail") || !e.components.at("detail").is_object() || e.components.at("detail").value("layer", std::string()) != roomLayer) continue;
      if (voc::holdsAny(e.name, names) && stands(e.key)) out.push_back(&e);
    }
    return out;
  };
  auto bounds = [&](const nexa::planning::PlannedEntity* e) { return nexa::world::ownBounds(*in.world, in.built->ids.at(e->key)); };
  auto hostOf = [](const nexa::planning::PlannedEntity* e) {
    return e->components.contains("state") && e->components.at("state").is_object() ? e->components.at("state").value("inside", std::string()) : std::string();
  };
  auto metres = [](double m) { char s[32]; std::snprintf(s, sizeof s, "%.2f m", m); return std::string(s); };
  for (const auto& r : in.graph->brief.relations) {
    Check k; k.kind = CheckKind::Geometric;
    const std::string asked = r.says + " (\"" + r.said + "\")";
    const auto to = roomsOf(r.to);
    if (r.denied) {
      std::vector<std::string> held, own;
      for (const auto* e : to) (hostOf(e).empty() ? own : held).push_back(e->name);
      k.status = to.empty() || !held.empty() ? CheckStatus::Failed : CheckStatus::Passed;
      k.what = to.empty() ? asked + ": no " + r.to + (in.planned_only ? " is planned" : " stands")
             : held.empty() ? asked + ": the " + joinNames(own, 4) + (in.planned_only ? " would be" : " is") + " placed inside no other " + roomLayer + onPieces
             : asked + ": the " + joinNames(held, 4) + (in.planned_only ? " would stand" : " stands") + " inside another " + roomLayer + onPieces;
      c.verified.push_back(k);
      continue;
    }
    const auto from = roomsOf(r.from);
    if (from.empty() || to.empty()) {
      k.status = CheckStatus::Failed;
      k.what = asked + ": no " + (from.empty() ? r.from : r.to) + (in.planned_only ? " is planned" : " stands");
      c.verified.push_back(k);
      continue;
    }
    // the nearest pair of the two kinds, and whether they share a wall
    double nearest = -1.0; bool shared = false, inside = false, above = false, below = false; std::string a, b;
    for (const auto* x : from) for (const auto* y : to) {
      const nexa::foundation::Aabb p = bounds(x), q = bounds(y);
      if (p.empty() || q.empty()) continue;
      const double sepX = std::max(p.min.x - q.max.x, q.min.x - p.max.x), sepY = std::max(p.min.y - q.max.y, q.min.y - p.max.y);
      const double overlapX = std::min(p.max.x, q.max.x) - std::max(p.min.x, q.min.x), overlapY = std::min(p.max.y, q.max.y) - std::max(p.min.y, q.min.y);
      const bool share = (sepX <= wall + cm && sepX >= -cm && overlapY > wall) || (sepY <= wall + cm && sepY >= -cm && overlapX > wall);
      const double gap = std::hypot(std::max(0.0, sepX), std::max(0.0, sepY));
      if (hostOf(y) == x->key) inside = true;
      if (p.min.z >= q.max.z - cm) above = true;
      if (p.max.z <= q.min.z + cm) below = true;
      if (nearest < 0.0 || gap < nearest || (share && !shared)) { nearest = gap; a = x->name; b = y->name; }
      shared = shared || share;
    }
    const nexa::knowledge::RelationSpec* spec = nexa::knowledge::specNamed(r.predicate);
    const bool met = spec == nullptr ? false
                   : spec->type == nexa::knowledge::RelationType::Contains ? inside
                   : spec->type == nexa::knowledge::RelationType::Above ? above
                   : spec->type == nexa::knowledge::RelationType::Below ? below
                   : shared;
    const std::string measured = shared ? "the " + a + " and the " + b + " share a side, a partition apart" : "the " + a + " and the " + b + " are " + metres(nearest) + " apart";
    if (met) { k.status = CheckStatus::Passed; k.what = asked + ": " + measured + onPieces; }
    else if (spec && spec->type == nexa::knowledge::RelationType::AdjacentTo && !r.shares_wall) {
      k.status = CheckStatus::NotChecked;
      k.what = asked + ": " + measured + onPieces + "; NEXA has no measure of how near is near, and does not yet place " + voc::plainRoleNoun("space", true) + " by it, so this is not checked";
    } else { k.status = CheckStatus::Failed; k.what = asked + ": " + measured + onPieces + ", so it is not met"; }
    c.verified.push_back(k);
  }
}
/** Each room asked to be inside another, measured on the built world (2026-10-30, the owner's run of 08:30: "add bathroom
 *  in the bedroom" was said as done while the new room stood off the corridor like any other). Its floor lies within its
 *  host's, and its way in stands on its own edge within the host: it is inside the host and entered from it. Read from
 *  the plan's record of where it was placed (state "inside"). */
inline void insideChecks(const OutcomeInputs& in, OutcomeContract& c, const std::string& onlyPart = {}) {
  if (!in.plan || !in.world || !in.built) return;
  const double cm = 0.02;
  for (const auto& e : in.plan->entities) {
    if (!onlyPart.empty() && e.key.rfind(onlyPart + "#", 0) != 0) continue;   // a change: the part it named, its copies
    if (!e.components.is_object() || !e.components.contains("state") || !e.components.at("state").is_object()) continue;
    const std::string host = e.components.at("state").value("inside", std::string());
    if (host.empty()) continue;
    std::string hostName = host; for (const auto& h : in.plan->entities) if (h.key == host) hostName = h.name;
    Check k; k.kind = CheckKind::Geometric;
    // its way in: the opening the plan hangs on the run the room is reached through
    const std::string through = e.components.at("state").value("reached_through", std::string());
    std::string wayIn; for (const auto& o : in.plan->entities) if (!through.empty() && o.parent_key == through && o.key.rfind(e.key + "/", 0) == 0) wayIn = o.key;
    const auto mine = in.built->ids.find(e.key), theirs = in.built->ids.find(host), door = in.built->ids.find(wayIn);
    // a proposal's trial world: what it would be, measured on the planned pieces (2026-10-30, checkpoint C)
    const std::string onPieces = in.planned_only ? " (measured on the planned pieces, built apart from what is on screen)" : " (measured on the built pieces)";
    if (mine == in.built->ids.end() || theirs == in.built->ids.end() || !in.world->hasEntity(mine->second) || !in.world->hasEntity(theirs->second)) {
      k.status = CheckStatus::Failed; k.what = "the " + e.name + " was to be inside the " + hostName + ", but one of them " + (in.planned_only ? "is not in the plan" : "does not stand"); c.verified.push_back(k); continue;
    }
    const nexa::foundation::Aabb a = nexa::world::ownBounds(*in.world, mine->second), b = nexa::world::ownBounds(*in.world, theirs->second);
    const bool inside = !a.empty() && !b.empty() && a.min.x >= b.min.x - cm && a.max.x <= b.max.x + cm && a.min.y >= b.min.y - cm && a.max.y <= b.max.y + cm;
    // its way in: standing on one of its own edges, within the host's floor (a panel is thinner than a partition)
    bool fromHost = false;
    if (door != in.built->ids.end() && in.world->hasEntity(door->second)) {
      const nexa::foundation::Aabb d = nexa::world::ownBounds(*in.world, door->second);
      if (!d.empty()) {
        // within a partition's half-thickness of the edge ("near" is a macro in the Windows headers: not a name here)
        const double cx = (d.min.x + d.max.x) / 2.0, cy = (d.min.y + d.max.y) / 2.0, onLine = 0.1;
        const bool inHost = cx >= b.min.x - cm && cx <= b.max.x + cm && cy >= b.min.y - cm && cy <= b.max.y + cm;
        const bool onEdge = ((std::fabs(cy - a.min.y) < onLine || std::fabs(cy - a.max.y) < onLine) && cx >= a.min.x - cm && cx <= a.max.x + cm)
                         || ((std::fabs(cx - a.min.x) < onLine || std::fabs(cx - a.max.x) < onLine) && cy >= a.min.y - cm && cy <= a.max.y + cm);
        fromHost = inHost && onEdge;
      }
    }
    k.status = inside && fromHost ? CheckStatus::Passed : CheckStatus::Failed;
    k.what = inside && fromHost ? "the " + e.name + (in.planned_only ? " would be" : " is") + " inside the " + hostName + ", and its way in " + (in.planned_only ? "would be" : "is") + " from the " + hostName + onPieces
           : "the " + e.name + " was to be inside the " + hostName + (inside ? ", but its way in is not from it" : in.planned_only ? ", but it would stand outside it" : ", but it stands outside it") + onPieces;
    c.verified.push_back(k);
  }
}
}  // namespace outcome_detail

/** The contract for one sentence, from what its path produced. */
inline OutcomeContract composeOutcome(const OutcomeInputs& in) {
  using namespace outcome_detail;
  using nexa::application::AssumptionLevel;
  using R = OutcomeContract::Result;
  OutcomeContract c;
  c.result = in.result; c.said = in.said; c.detail = in.old_reply; c.seconds = in.seconds; c.stamp = nexa::foundation::runStamp();
  c.hash_before = in.before.hash; c.hash_after = in.after.hash; c.pieces_before = in.before.pieces; c.pieces_after = in.after.pieces;
  c.open_questions = in.open_questions;
  c.design_version = in.design_version;
  if (in.proposal) { c.proposal_id = in.proposal->id; c.proposal_status = name(in.proposal->status); }
  const bool approval = in.proposal && in.proposal->status == Proposal::Status::Approved && c.result == R::Changed;
  // a whole design proposed (2026-10-30, checkpoint C): said and checked as a built one is, on its trial world, and not
  // built; the first sentence of it is the request itself, later words change it. Approved, it is built and said as built.
  const bool design = c.result == R::Proposed && in.proposal && in.proposal->new_design;
  const bool firstDesign = design && in.proposal->said.size() == 1;
  const bool designApproved = in.proposal && in.proposal->new_design && in.proposal->status == Proposal::Status::Approved && c.result == R::Built;
  const nexa::knowledge::PhysicalGraph* g = in.graph;
  if (!in.read_note.empty()) { c.read_as = in.read_note; c.requested.push_back(in.read_note); }

  // ---- Requested: the sentence as read, and what NEXA understood it to mean
  if (designApproved) c.requested.push_back("approve: the proposal \"" + in.proposal->sentence() + "\", priced on " + versionWords(in.proposal->base_version));
  if (c.result == R::Built || c.result == R::NotBuilt || c.result == R::Started || firstDesign) {
    if (g && !g->source_prompt.empty()) {
      const nexa::application::RequestAnchor a = nexa::application::anchorFor(*g);
      c.requested.push_back(a.requested_subject.empty() ? g->source_prompt : a.requested_subject);
      for (const auto& p : a.requested_phrases) if (p.kind == nexa::application::RequestedPhrase::Kind::Component) c.requested.push_back("with " + (p.count_explicit ? std::to_string(p.count) + " " : std::string()) + p.text);
      if (a.level_count) c.requested.push_back(std::to_string(*a.level_count) + " " + nexa::planning::vocabulary::plainRoleNoun("level", *a.level_count != 1)
                                               + (a.level_basis.empty() ? std::string() : " (" + a.level_basis + ")"));
      if (a.operates) c.requested.push_back("and to see it work");
    } else { c.requested.push_back(in.said); if (!in.old_reply.empty() && c.result != R::Started) c.requested.push_back(withoutEnd(in.old_reply)); }   // a thing with no understanding (a template): what was read of it
    for (const auto& l : in.brief_lines) c.requested.push_back(l);   // G1: the land, the money, the people, the way it faces, as read
    if (c.result == R::Started) c.requested.push_back("nothing is built yet: " + withoutEnd(in.old_reply));
    if (firstDesign) c.requested.push_back("proposed, not built: " + withoutEnd(in.proposal->words));
    if (designApproved) c.requested.push_back("approved and built: now " + versionWords(in.design_version));
  } else if (c.result == R::Proposed) {
    // a proposal (2026-10-30): the words, the proposal they changed when there was one, and what it would do - not done
    c.requested.push_back(in.said);
    // where it is built, said to the proposal (checkpoint E): what the words were read as, and what that changes
    if (in.proposal && !in.proposal->operations.empty() && in.proposal->operations.back().measure == "place" && g && !g->brief.place.empty())
      c.requested.push_back("where it is built: " + g->brief.place.name + (g->brief.place.in.empty() ? std::string() : ", " + g->brief.place.in)
                            + " - the proposal is planned and priced again for that place");
    if (in.proposal && in.proposal->said.size() > 1) {
      std::string earlier; for (std::size_t k = 0; k + 1 < in.proposal->said.size(); ++k) earlier += (earlier.empty() ? "" : "; ") + in.proposal->said[k];
      c.requested.push_back("changes the open proposal \"" + earlier + "\"");
    }
    // what the words did, as their reading says it (2026-11-04, the replay of the owner's words: "add 1floor more" on a draft
    // was answered only "This would build the house (300 pieces)", so the floor it added - and "You said 2 floors in total;
    // there are now 3" - were never on the screen); what NEXA chose stays under Assumed, said once
    if (in.amendment && in.amendment->applied) {
      const bool choseOpen = in.chose && in.chose->open();
      for (const auto& l : in.amendment->explanation) { if (choseOpen && l.find("NEXA chose") != std::string::npos) continue; c.requested.push_back(l); }
    }
    if (in.proposal) c.requested.push_back("proposed, not built: " + withoutEnd(in.proposal->words));
  } else if (c.result == R::Dropped) {
    c.requested.push_back(in.said + (in.proposal ? " (the proposal \"" + in.proposal->sentence() + "\")" : std::string()));
    if (!in.old_reply.empty()) c.requested.push_back(withoutEnd(in.old_reply));
  } else if (c.result == R::Changed || c.result == R::Rebuilt || c.result == R::Refused || c.result == R::NotApplied) {
    // an approved proposal is built by the words that approve it, for the sentence that made it (2026-10-30)
    c.requested.push_back(approval ? in.said + ": the proposal \"" + in.proposal->sentence() + "\", priced on version " + std::to_string(in.proposal->base_version) : in.said);
    // the sentence that says what NEXA chose is the Assumed line (below), not a request: said once (the owner's run of 2026-10-28 18:36 had it under both)
    const bool choseOpen = in.chose && in.chose->open();
    // what the sentence did, as its reading says it - only when it was done: a refused change's reading is written as done
    // ("Added 50 windows in the Exterior Wall. There are now 54 windows.", then "not done", 2026-10-30, the owner's budget
    // journey). An approved proposal says what every sentence of it did, not only the last one's.
    const bool done = c.result == R::Changed || c.result == R::Rebuilt;
    const std::vector<std::string>* read = approval && !in.proposal->explanation.empty() ? &in.proposal->explanation : in.amendment ? &in.amendment->explanation : nullptr;
    if (read) { if (done) for (const auto& l : *read) { if (choseOpen && l.find("NEXA chose") != std::string::npos) continue; c.requested.push_back(l); } }
    else if (done && !in.old_reply.empty()) c.requested.push_back(withoutEnd(in.old_reply));   // a change read by the world-level conversation: its own words
    if (c.result == R::Refused || c.result == R::NotApplied) c.requested.push_back("not done: " + in.old_reply);
    if (approval) c.requested.push_back("approved and built: version " + std::to_string(in.proposal->base_version) + " became version " + std::to_string(in.design_version));
  } else if (c.result == R::Answered) {
    // where it is built, said as the answer to NEXA's question (checkpoint E): read as that, and priced again - not a question
    // nothing standing or proposed (checkpoint I, 2026-10-31): the place is kept for the next design, and nothing is priced
    const bool placeAnswered = g && !g->brief.place.empty() && g->brief.place.said == in.said && (in.estimate || in.design_version == 0);
    c.requested.push_back(placeAnswered ? "where it is built: " + g->brief.place.name + (g->brief.place.in.empty() ? std::string() : ", " + g->brief.place.in)
                                              + " (\"" + in.said + "\") - " + (in.estimate ? std::string("the price and the building rules are now for that place")
                                                                                          : std::string("nothing stands or is proposed yet; the next design NEXA proposes is planned and priced for that place"))
                                        : in.said + (in.old_reply.rfind("The draft already shows", 0) == 0 || in.old_reply.rfind("The ", 0) == 0 && in.old_reply.find(" shows NEXA's suggested finishes") != std::string::npos
                                                     ? " (answered: what it is drawn with; nothing changed)" : " (a question)"));
  } else if (c.result == R::Pending) {
    c.requested.push_back(in.said + " (being read by the local model; its reading comes here, offered, never applied by itself)");
  } else if (c.result == R::View) {
    c.requested.push_back(in.said + " (a view, not a change)");
  } else if (c.result == R::TakenBack || c.result == R::PutBack) {
    c.requested.push_back(in.old_reply.empty() ? in.said : in.old_reply);
  } else {
    c.requested.push_back(in.said + (c.result == R::Explained ? " (the whole account)" : " (nothing to make or change)"));
    if (!in.old_reply.empty()) c.requested.push_back(in.old_reply);   // what NEXA answered, verbatim: a kind word, a phrase taught, a question with nothing to explain
  }
  // the person's own stated values: one the sentence named and replaced is said; one it did not name and that changed is a failed check below
  std::vector<std::string> conflicts;
  if (g && !in.stated_before.empty()) {
    const auto now = statedFactsOf(*g);
    for (const auto& was : in.stated_before) {
      const StatedFact* is = nullptr; for (const auto& f : now) if (f.part == was.part && f.measure == was.measure) { is = &f; break; }
      if (is && std::fabs(is->value - was.value) < 1e-6) continue;
      // the stated value is gone (the part was taken away: nothing to preserve) or stands as another, unstated value now
      const nexa::knowledge::PhysicalPart* part = g->part(was.part);
      if (!is && !part) continue;
      double nowValue = is ? is->value : 0.0; bool known = is != nullptr;
      if (!is && was.measure == "count") { nowValue = part->count; known = true; }
      if (!is && was.measure != "count") for (const auto& d : g->dimensions) if (d.part == was.part && nexa::application::amendment_detail::wordOfMeasure(d.measure) == was.measure) { nowValue = d.si(); known = true; }
      if (known && std::fabs(nowValue - was.value) < 1e-6) continue;
      const bool named = in.amendment && in.amendment->part_id == was.part;
      auto words = [&](double v) { return was.measure == "count" ? std::to_string(static_cast<int>(v)) : metres2(v); };
      if (named) c.requested.push_back("this replaces what you said before (" + words(was.value) + ")");
      else conflicts.push_back(nameOf(*g, was.part) + " " + was.measure + " " + words(was.value) + " -> " + (known ? words(nowValue) : std::string("no longer stated")));
    }
  }

  // ---- Assumed, with levels
  std::size_t assumptionsStanding = 0;
  // what stands assumed, counted the same way whatever the sentence did: how the person's words were read, and what the design
  // assumed (checkpoint J, 2026-10-31: a house built from a brief read "21 assumptions", and after a place that changed
  // nothing, "14 assumptions" - the readings were counted only on a build)
  auto assumedNow = [](const nexa::knowledge::PhysicalGraph& graph, const nexa::planning::CreationPlan& plan, const nexa::application::BuiltSizes& sizes) {
    return briefMeanings(graph).size() + nexa::application::assumptionsOf(graph, plan.assumed, sizes).size();
  };
  // a whole design proposed is assumed as a built one is: the caller gives its graph, its plan and its plan's sizes
  if ((c.result == R::Built || c.result == R::NotBuilt || design) && g && in.plan) {
    // what the person's own words were read as comes first: the short reply shows eight of a level, and these are theirs
    for (const auto& a : briefMeanings(*g)) c.assumed.push_back(a);
    for (const auto& p : nexa::application::assumptionsOf(*g, in.plan->assumed, in.built_sizes)) c.assumed.push_back(ofPoint(p));
    assumptionsStanding = c.assumed.size();
  } else if (c.result == R::Changed || c.result == R::Rebuilt) {
    if (in.chose && in.chose->open()) {
      Assumed a; a.level = AssumptionLevel::Visible;
      // the sentence whole, its full stop kept: the frozen asking script holds it so (mistake 86, rule 58)
      std::string said; if (in.amendment) for (const auto& l : in.amendment->explanation) if (l.find("NEXA chose") != std::string::npos) said = l;
      a.what = said.empty() ? "chose the " + in.chose->what() + " for \"" + in.chose->sentence + "\"" : said;
      a.why = "nobody said it"; a.change = in.chose->example;
      c.assumed.push_back(a);
    }
    for (const auto& name : in.added_parts) { Assumed a; a.level = AssumptionLevel::Visible; a.what = "added " + name; a.why = "the thing needs it and nobody named it"; a.change = "remove the " + name; c.assumed.push_back(a); }
    for (const auto& a : newLayers(in.plan_before, in.plan)) c.assumed.push_back(a);
    if (g && in.plan) assumptionsStanding = assumedNow(*g, *in.plan, in.built_sizes);
  } else if (c.result == R::Proposed && in.proposal) {
    // what NEXA chose in the proposal and what it would add that nobody named (2026-10-30), as for a change
    if (in.chose && in.chose->open()) {
      Assumed a; a.level = AssumptionLevel::Visible;
      std::string said; if (in.amendment) for (const auto& l : in.amendment->explanation) if (l.find("NEXA chose") != std::string::npos) said = l;
      a.what = said.empty() ? "chose the " + in.chose->what() + " for \"" + in.chose->sentence + "\"" : said;
      a.why = "nobody said it"; a.change = in.chose->example;
      c.assumed.push_back(a);
    }
    for (const auto& a : newLayers(in.plan, &in.proposal->plan)) c.assumed.push_back(a);
    assumptionsStanding = assumedNow(in.proposal->proposed.validated.graph, in.proposal->plan, nexa::application::builtSizesOf(in.proposal->plan));
  } else if (c.result == R::Refused) {
    if (in.change && in.change->fits.found() && in.change->fits.fits > 0) {
      Assumed a; a.level = AssumptionLevel::AskFirst; a.what = "only " + std::to_string(in.change->fits.fits) + " more " + (in.change->fits.fits == 1 ? in.change->fits.noun_one : in.change->fits.noun) + " fit there, so nothing was added";
      a.why = "more were asked for than build"; a.change = in.change->fits.sentence; c.assumed.push_back(a);
    }
    if (in.asked && in.asked->open()) { Assumed a; a.level = AssumptionLevel::AskFirst; a.what = "which " + in.asked->what() + " for \"" + in.asked->sentence + "\""; a.why = "it must be known to build"; a.change = in.asked->example; c.assumed.push_back(a); }
    if (g && in.plan) assumptionsStanding = assumedNow(*g, *in.plan, in.built_sizes);
  } else if (g && in.plan) assumptionsStanding = assumedNow(*g, *in.plan, in.built_sizes);

  // ---- Verified: on the world, by kind
  if (c.result == R::Built || c.result == R::NotBuilt) {
    Check intent; intent.kind = CheckKind::Intent;
    // what the gate checks is which parts there are and what rests on what - never their strength (the review of
    // 2026-10-29: "what it needs to stand is there" said more than that)
    if (in.gate && in.gate->passed) { intent.status = CheckStatus::Passed; intent.what = "every part you named is in it, and the parts it needs are there (" + in.gate->scope + "); this checks what parts there are and what rests on what, not their strength"; c.intent_verified = true; }
    else if (in.gate) { intent.status = CheckStatus::Failed; intent.what = "not built: " + joinNames(in.gate->missing, 2); }
    else { intent.status = CheckStatus::NotChecked; intent.what = "no gate was run"; }
    // "...has 19 questions for you:" joined to its first two with "; " read ":;" (the live run of 2026-10-31 01:32)
    // ("Not built yet. NEXA has 19 questions for you: What you see is a rough sketch of it." - the questions go after the colon)
    if (c.result == R::NotBuilt && !in.old_reply.empty()) {
      const std::string said = withoutEnd(in.old_reply);
      const std::string missing = in.gate && !in.gate->passed ? joinNames(in.gate->missing, 2) : std::string();
      const auto colon = said.rfind(':');
      if (missing.empty()) intent.what = colon != std::string::npos && colon + 1 == said.size() ? said.substr(0, colon) : said;
      else if (colon == std::string::npos) intent.what = said + "; " + missing;
      else {
        std::string rest = said.substr(colon + 1); while (!rest.empty() && rest.front() == ' ') rest.erase(0, 1);
        intent.what = said.substr(0, colon) + ": " + missing + (rest.empty() ? std::string() : ". " + rest);
      }
    }
    c.verified.push_back(intent);
    briefChecks(in, c);
    if (c.result == R::Built) { siteCheck(in, c); briefRoomsCheck(in, c); insideChecks(in, c); }
    if (c.result == R::Built) {
      Check geo; geo.kind = CheckKind::Geometric;
      const std::size_t planned = in.plan ? in.plan->entities.size() : 0, standing = in.built ? in.built->ids.size() : 0;
      if (in.world && in.built && planned > 0) {
        const nexa::foundation::Aabb all = extentOfAll(*in.world);
        geo.status = in.drawing ? CheckStatus::Flagged : standing == planned ? CheckStatus::Passed : CheckStatus::Failed;
        geo.what = std::to_string(standing) + " of " + std::to_string(planned) + " planned pieces stand, counted in the built world" + (in.drawing ? " so far" : "")
                 + (all.empty() ? std::string() : "; it reaches " + metres2(all.sizeX()) + " by " + metres2(all.sizeY()) + " by " + metres2(all.sizeZ()) + " on its pieces");
      } else { geo.status = CheckStatus::NotChecked; geo.what = "the built pieces were not counted"; }
      c.verified.push_back(geo);
      c.verified.push_back(solverCheck(in.plan));
      c.verified.push_back(consistencyCheck(in.assessment));
      c.verified.push_back(regulatoryCheck(in.plan, g));
      c.verified.push_back(constructionCheck());
      c.attempted = "the first build"; c.changed = std::to_string(standing) + " pieces built";
    } else { c.attempted = "the first build"; c.failed = in.gate ? joinNames(in.gate->missing, 3) : std::string("the build"); c.restored = "what stood before is kept"; }
  } else if (c.result == R::Started) {
    Check k; k.kind = CheckKind::Intent; k.status = CheckStatus::NotChecked; k.what = "nothing is built yet; the local model is working out what it is made of"; c.verified.push_back(k);
    briefChecks(in, c);
    c.attempted = "an understanding of \"" + in.said + "\"";
  } else if (c.result == R::Changed || c.result == R::Rebuilt) {
    const nexa::creation::PlanDiff* d = in.change ? &in.change->regeneration.diff : nullptr;
    // intent: the part the sentence named, measured on its built pieces
    Check intent; intent.kind = CheckKind::Intent; intent.status = CheckStatus::NotChecked; intent.what = "nothing to measure for this sentence";
    if (in.amendment && in.amendment->applied && g && in.world && in.built && !in.amendment->part_id.empty()) {
      const std::string& part = in.amendment->part_id; const std::string& m = in.amendment->measure; const std::string name = nameOf(*g, part);
      if (isSizeMeasure(m)) {
        double planBuilt = -1.0; if (const auto it = in.built_sizes.find(part); it != in.built_sizes.end() && it->second.has(m)) planBuilt = it->second.m.at(m);
        const std::optional<double> measured = measuredExtent(*in.world, *in.built, part, m);
        const double asked = in.amendment->value_m;
        const bool builtAsAsked = planBuilt >= 0.0 && std::fabs(planBuilt - asked) < 0.011;
        const bool measuredAgrees = measured && planBuilt >= 0.0 && std::fabs(*measured - planBuilt) < 0.011;
        intent.what = "the " + name + ": asked " + metres2(asked) + " " + nexa::application::amendment_detail::measureAdjective(m)
                    + (planBuilt >= 0.0 ? ", built " + metres2(planBuilt) : ", no built size recorded") + (measured ? ", its pieces span " + metres2(*measured) + " (measured)" : ", not measurable on its pieces");
        intent.status = builtAsAsked && measuredAgrees ? CheckStatus::Passed : builtAsAsked ? CheckStatus::Flagged : CheckStatus::Failed;
        c.intent_verified = intent.status == CheckStatus::Passed;
      } else if (m == "removed") {
        const std::size_t left = copiesInWorld(*in.world, part);
        intent.status = left == 0 ? CheckStatus::Passed : CheckStatus::Failed; intent.what = "the " + name + (left == 0 ? " is gone from the built pieces" : " still has " + std::to_string(left) + " copies standing"); c.intent_verified = left == 0;
      } else if (m == "taken" || m == "count" || m == "added") {
        const nexa::knowledge::PhysicalPart* p = g->part(part); const std::size_t stand = copiesInWorld(*in.world, part);
        const bool ok = p && static_cast<int>(stand) == p->count;
        intent.status = ok ? CheckStatus::Passed : CheckStatus::Failed; intent.what = "the " + name + ": " + std::to_string(stand) + " stand in the built world" + (p ? ", " + std::to_string(p->count) + " understood" : ""); c.intent_verified = ok;
      } else {
        std::size_t touched = 0; if (d && in.plan) { for (const auto& ch : d->changed) if (partOfKey(*in.plan, ch.key) == part) ++touched; for (const auto& k : d->added) if (partOfKey(*in.plan, k) == part) ++touched; }
        if (in.plan_before && d) for (const auto& k : d->removed) if (partOfKey(*in.plan_before, k) == part) ++touched;
        intent.status = touched > 0 || m == "relation" ? CheckStatus::Passed : CheckStatus::Flagged;
        intent.what = "the " + name + ": " + (m == "relation" ? "the statement is recorded; " : "") + std::to_string(touched) + " of its pieces changed in the built world"; c.intent_verified = intent.status == CheckStatus::Passed;
      }
    } else if (c.result == R::Rebuilt) { intent.status = CheckStatus::Flagged; intent.what = "built again in full; the pieces are being drawn, nothing measured yet"; }
    c.verified.push_back(intent);
    // a room the sentence put inside another: where it stands, measured (2026-10-30)
    if (in.amendment && in.amendment->applied && !in.amendment->part_id.empty()) insideChecks(in, c, in.amendment->part_id);
    // geometric: the plan's difference held against the world, piece by piece
    Check geo; geo.kind = CheckKind::Geometric;
    if (d && in.before.known && in.after.known) {
      // a changed piece must differ in its own content; a piece that only moved with its parent (the plan's `repositioned`,
      // which the difference lists among the unchanged too) keeps its place in the world and is checked by its pose; every
      // other untouched piece must be identical in its own content
      std::size_t confirmed = 0, unconfirmed = 0, added = 0, removed = 0, movedWithParent = 0, retimed = 0; std::vector<std::string> over;
      const std::set<std::string> repositioned(d->repositioned.begin(), d->repositioned.end());
      auto nameOfKey = [&](const std::string& k) { const nexa::foundation::Id id = in.world && in.built ? entityOfPart(*in.world, *in.built, k) : nexa::foundation::kNoId; return id != nexa::foundation::kNoId ? in.world->entity(id).name : k; };
      for (const auto& ch : d->changed) {
        // a piece whose only change is its moment in the build's story (its construction slot: a stage was added before
        // it) keeps its own content; the change is in the world's timeline, and is checked there (2026-10-30: a room
        // added inside another moved 32 pipes and cables to a later stage, and they were said "changed but identical")
        if (ch.paths.size() == 1 && ch.paths.front() == "construction") {
          const auto b = in.before.timeline_by_key.find(ch.key), a = in.after.timeline_by_key.find(ch.key);
          if (b != in.before.timeline_by_key.end() && a != in.after.timeline_by_key.end() && b->second != a->second) ++retimed; else ++unconfirmed;
          continue;
        }
        const auto b = in.before.by_key.find(ch.key), a = in.after.by_key.find(ch.key);
        if (b != in.before.by_key.end() && a != in.after.by_key.end() && b->second != a->second) ++confirmed; else ++unconfirmed;
      }
      for (const auto& k : d->added) if (in.after.by_key.count(k) && !in.before.by_key.count(k)) ++added;
      for (const auto& k : d->removed) if (!in.after.by_key.count(k)) ++removed;
      for (const auto& k : d->unchanged) {
        if (repositioned.count(k)) {
          const auto b = in.before.pose_by_key.find(k), a = in.after.pose_by_key.find(k);
          if (b == in.before.pose_by_key.end() || a == in.after.pose_by_key.end()) continue;
          if (b->second == a->second) ++movedWithParent; else { ++c.overreached_pieces; if (over.size() < 3) over.push_back(nameOfKey(k) + " (moved)"); }
          continue;
        }
        const auto b = in.before.by_key.find(k), a = in.after.by_key.find(k);
        if (b == in.before.by_key.end() || a == in.after.by_key.end()) continue;
        if (b->second == a->second) ++c.preserved_pieces; else { ++c.overreached_pieces; if (over.size() < 3) over.push_back(nameOfKey(k)); }
      }
      c.changed_pieces = d->changed.size(); c.added_pieces = d->added.size(); c.removed_pieces = d->removed.size(); c.untouched_pieces = d->unchanged.size(); c.moved_with_parent_pieces = movedWithParent;
      c.preservation_checked = true; c.preserved_all = c.overreached_pieces == 0 && unconfirmed == 0 && added == d->added.size() && removed == d->removed.size();
      geo.status = c.preserved_all ? CheckStatus::Passed : CheckStatus::Failed;
      geo.what = (in.change ? withoutEnd(in.change->words) : std::string("changed")) + ". Checked piece by piece: " + std::to_string(confirmed) + " changed, " + std::to_string(added) + " added, " + std::to_string(removed) + " removed, "
               + std::to_string(c.preserved_pieces) + " untouched pieces identical";
      if (movedWithParent) geo.what += ", " + std::to_string(movedWithParent) + " moved with their parent and stand where they stood";
      if (retimed) geo.what += ", " + std::to_string(retimed) + " now rise at another moment of the build (checked on its timeline)";
      if (unconfirmed) geo.what += "; " + std::to_string(unconfirmed) + " said changed but found identical";
      if (c.overreached_pieces) geo.what += "; " + std::to_string(c.overreached_pieces) + " changed that the plan did not name (" + joinNames(over) + ")";
      if (c.result == R::Changed && !c.preserved_all) c.failed = "the world differs from the plan's difference";
    } else if (c.result == R::Rebuilt) { geo.status = CheckStatus::Flagged; geo.what = "built again in full: every piece is new, nothing could be held against the pieces before"; }
    else { geo.status = CheckStatus::NotChecked; geo.what = in.change ? withoutEnd(in.change->words) : "the pieces were not compared"; }
    c.verified.push_back(geo);
    for (const auto& k : conflicts) { Check x; x.kind = CheckKind::Geometric; x.status = CheckStatus::Failed; x.what = "a value you stated earlier changed without being named: " + k; c.verified.push_back(x); c.preserved_all = false; }
    c.verified.push_back(solverCheck(in.plan));
    if (!in.notes.empty()) { Check n; n.kind = CheckKind::Constraint; n.status = CheckStatus::Flagged; n.what = joinNames(in.notes, 2); c.verified.push_back(n); }
    {
      Check reg; reg.kind = CheckKind::Regulatory;
      const auto all = regulatoryItems(in.plan);
      if (all.empty()) { reg.status = CheckStatus::NotChecked; reg.what = noRuleWords(g); }
      else { reg.status = CheckStatus::Flagged; reg.what = std::to_string(all.size()) + (all.size() == 1 ? " size" : " sizes") + " still held against the documents NEXA read; a check, not an approval"; }
      c.verified.push_back(reg);
    }
    c.verified.push_back(constructionCheck());
    c.attempted = "\"" + in.said + "\""; c.changed = in.change ? withoutEnd(in.change->words) : std::string("built again in full");
  } else if (design) {
    // a whole design proposed (2026-10-30, checkpoint C): what a built one is checked for, measured on its trial world -
    // its plan built apart from what is on screen - and said as planned; and what is on screen, checked unchanged
    const ProposalValidation& v = in.proposal->validation;
    Check intent; intent.kind = CheckKind::Intent;
    intent.status = v.admitted ? CheckStatus::Passed : CheckStatus::Failed;
    intent.what = v.admitted ? "every part you named is in its plan, and the parts it needs are there (" + v.scope + "); this checks what parts there are and what rests on what, not their strength; planned, not built"
                             : "its plan was not admitted for building";
    c.intent_verified = v.admitted;
    c.verified.push_back(intent);
    briefChecks(in, c);
    siteCheck(in, c); briefRoomsCheck(in, c); insideChecks(in, c);
    Check geo; geo.kind = CheckKind::Geometric;
    if (in.world && in.world->entities().size() > 0) {
      const nexa::foundation::Aabb all = extentOfAll(*in.world);
      geo.status = CheckStatus::Passed;
      geo.what = std::to_string(in.world->entities().size()) + " pieces planned, built apart from what is on screen to check them"
               + (all.empty() ? std::string() : "; it would reach " + metres2(all.sizeX()) + " by " + metres2(all.sizeY()) + " by " + metres2(all.sizeZ()));
    } else { geo.status = CheckStatus::NotChecked; geo.what = "its plan was not built apart from the screen, so nothing of it was measured"; }
    c.verified.push_back(geo);
    Check s; s.kind = CheckKind::Geometric;
    const bool same = in.before.known && in.after.known && in.before.hash == in.after.hash;
    s.status = same ? CheckStatus::Passed : in.before.known && in.after.known ? CheckStatus::Failed : CheckStatus::NotChecked;
    s.what = same ? (in.design_version == 0 ? std::string("nothing on screen was built: it is as it was before the request (checked)") : std::string("nothing on screen was built or changed: the design that stands has the same content it had (checked)"))
                  : "what is on screen differs from before although nothing was approved";
    c.verified.push_back(s);
    c.verified.push_back(solverCheck(&in.proposal->plan));
    c.verified.push_back(constructionCheck());
    c.attempted = "a proposal for \"" + in.said + "\""; c.changed = "nothing: proposed, not built";
  } else if (c.result == R::Proposed && in.proposal) {
    // a proposal (2026-10-30): planned and admitted as a build is, and nothing built - the design that stands, checked
    const nexa::creation::PlanDiff& d = in.proposal->diff;
    Check k; k.kind = CheckKind::Intent; k.status = CheckStatus::Passed;
    k.what = "planned and checked as a build would be - what it needs is there, the arrangement's hard rules hold - and not built: it would add "
           + std::to_string(d.added.size()) + ", change " + std::to_string(d.changed.size()) + " and take away " + std::to_string(d.removed.size()) + " pieces";
    c.verified.push_back(k);
    // a size the last sentence asked for, held against the proposal's own plan ("make the first floor 3 m tall", said while
    // a floor was proposed, showed no sign of the 3 m in the reply - 2026-10-30, the owner's budget journey)
    if (const nexa::application::Amendment& r = in.proposal->reading; r.applied && !r.part_id.empty() && isSizeMeasure(r.measure)) {
      const nexa::application::BuiltSizes sizes = nexa::application::builtSizesOf(in.proposal->plan);
      double planned = -1.0; if (const auto it = sizes.find(r.part_id); it != sizes.end() && it->second.has(r.measure)) planned = it->second.m.at(r.measure);
      Check m; m.kind = CheckKind::Intent;
      m.status = planned >= 0.0 && std::fabs(planned - r.value_m) < 0.011 ? CheckStatus::Passed : CheckStatus::Failed;
      m.what = "the " + nameOf(in.proposal->proposed.validated.graph, r.part_id) + ": asked " + metres2(r.value_m) + " " + nexa::application::amendment_detail::measureAdjective(r.measure)
             + (planned >= 0.0 ? ", planned " + metres2(planned) : ", no planned size recorded") + " in the proposal; not built";
      c.verified.push_back(m);
    }
    Check s; s.kind = CheckKind::Geometric;
    const bool same = in.before.known && in.after.known && in.before.hash == in.after.hash;
    s.status = same ? CheckStatus::Passed : in.before.known && in.after.known ? CheckStatus::Failed : CheckStatus::NotChecked;
    s.what = same ? "nothing on screen was built or changed: the design that stands has the same content it had (checked)" : "the design that stands differs from before although nothing was approved";
    c.verified.push_back(s);
    c.verified.push_back(solverCheck(&in.proposal->plan));
    c.verified.push_back(constructionCheck());
    c.attempted = "a proposal for \"" + in.said + "\""; c.changed = "nothing: proposed, not built";
  } else if (c.result == R::Dropped) {
    Check k; k.kind = CheckKind::Geometric;
    const bool same = in.before.known && in.after.known && in.before.hash == in.after.hash;
    k.status = same ? CheckStatus::Passed : in.before.known && in.after.known ? CheckStatus::Failed : CheckStatus::NotChecked;
    k.what = same ? "nothing was built: the design that stands has the same content it had (checked)" : "the design that stands differs from before although nothing was built";
    c.verified.push_back(k);
    c.attempted = "\"" + in.said + "\""; c.restored = "nothing to restore: nothing was built";
  } else if (c.result == R::Refused || c.result == R::NotApplied) {
    Check k; k.kind = CheckKind::Geometric;
    const bool same = in.before.known && in.after.known && in.before.hash == in.after.hash;
    k.status = same ? CheckStatus::Passed : in.before.known && in.after.known ? CheckStatus::Failed : CheckStatus::NotChecked;
    k.what = same ? "nothing changed: the thing has the same content it had (checked)" : in.before.known && in.after.known ? "the thing's content differs from before although the change was refused" : "nothing was changed";
    c.verified.push_back(k);
    c.attempted = "\"" + in.said + "\""; c.failed = withoutEnd(in.old_reply);
    if (c.result == R::NotApplied) c.restored = in.change && in.change->rolled_back ? "what had started was undone as one" : "the thing as it was";
    else c.restored = "nothing to restore: nothing was changed";
  } else if (c.result == R::Answered || c.result == R::Pending) {
    Check k; k.kind = CheckKind::Intent; k.status = c.result == R::Answered ? CheckStatus::Passed : CheckStatus::NotChecked; k.what = in.old_reply; c.verified.push_back(k);   // the answer verbatim: its own end mark is part of it
    Check s; s.kind = CheckKind::Geometric; s.status = in.before.known && in.after.known && in.before.hash == in.after.hash ? CheckStatus::Passed : CheckStatus::NotChecked; s.what = "nothing changed (checked)"; c.verified.push_back(s);
    c.attempted = c.result == R::Answered ? "an answer" : "a reading by the local model";
  } else if (c.result == R::View) {
    Check k; k.kind = CheckKind::Geometric; k.status = in.before.known && in.after.known && in.before.hash == in.after.hash ? CheckStatus::Passed : CheckStatus::NotChecked;
    k.what = "the view changed; the thing did not (checked: the same content)"; c.verified.push_back(k);
    Check v; v.kind = CheckKind::Intent; v.status = CheckStatus::Passed; v.what = in.old_reply; c.verified.push_back(v);
    c.attempted = "a view";
  } else if (c.result == R::TakenBack || c.result == R::PutBack) {
    Check k; k.kind = CheckKind::Geometric;
    if (in.hash_expected && in.after.known) { const bool same = in.after.hash == in.hash_expected; k.status = same ? CheckStatus::Passed : CheckStatus::Failed; k.what = same ? "the thing is exactly as it was then: the same content, piece for piece (checked)" : "the thing's content differs from what it was then"; c.preservation_checked = true; c.preserved_all = same; }
    else if (in.draft_open && !in.after.known) { k.status = CheckStatus::Passed; k.what = "nothing is built, so nothing on screen could change; the draft moved through its own log (checked: no built pieces)"; }
    else { k.status = CheckStatus::NotChecked; k.what = "the thing moved through its own log; its content was not compared"; }
    c.verified.push_back(k);
    c.attempted = c.result == R::TakenBack ? "take back" : "put back"; c.restored = c.result == R::TakenBack ? "the thing as it was before that sentence" : "the change, as it was made";
    c.intent_verified = k.status == CheckStatus::Passed;
  } else {
    c.attempted = "nothing";
  }

  // ---- Cost (2026-10-30, the owner's budget-aware design): what was built costs, what a proposal adds and its revised
  // total, what an approval made the total; each against the person's budget; the whole of it only on "explain"
  if (c.result == R::Built && in.estimate) {
    c.cost = costTable(*in.estimate, in.estimate_context);   // 2026-11-07, checkpoint 3: the table, the budget in it
    c.cost_full = estimateDetail(*in.estimate);
  } else if (c.result == R::Proposed && in.proposal) {
    c.cost = proposalCostLines(*in.proposal, in.estimate_context);
    c.cost_full = estimateDetail(in.proposal->after);
  } else if (approval && in.proposal->after.available) {
    c.cost.push_back("now " + moneyWords(in.proposal->after.total, in.proposal->after.currency) + " (was " + moneyWords(in.proposal->before.total, in.proposal->after.currency) + ")");
    if (const std::string b = budgetWords(in.proposal->after, in.estimate_context); !b.empty()) c.cost.push_back(b);
    c.cost_full = estimateDetail(in.proposal->after);
  } else if (c.result == R::Answered && in.estimate && in.estimate->available) {
    // an answer that prices the design again (checkpoint E: where it is built was said): the price for that place
    c.cost = costTable(*in.estimate, in.estimate_context);
    c.cost_full = estimateDetail(*in.estimate);
  } else if (c.result == R::Dropped && in.proposal && in.proposal->after.available) {
    // a first design dropped: nothing stands, so nothing is spent (checkpoint C); otherwise the design that stands now,
    // priced - a stale proposal's "before" is a version that no longer stands (2026-10-30)
    if (in.proposal->new_design && in.design_version == 0)
      c.cost.push_back("nothing is built, so nothing is spent; the proposal's " + moneyWords(in.proposal->after.total, in.proposal->after.currency) + " was not built");
    else {
      const double standing = in.estimate && in.estimate->available ? in.estimate->total : in.proposal->before.total;
      c.cost.push_back("unchanged: " + moneyWords(standing, in.proposal->after.currency) + "; the proposal's " + moneyWords(in.proposal->after.total, in.proposal->after.currency) + " was not built");
    }
  }
  // the store price list, where one is loaded (2026-11-08): the same lines the finished house's reply is made of
  // the whole account prints the lines and then their detail: the price list is both, so it stands once (2026-11-08: the
  // account showed every price line twice)
  if (!c.cost.empty() && !in.price_list.empty()) { c.cost = in.price_list; c.cost_full.clear(); }

  // ---- Now
  const std::size_t pieces = in.after.known ? in.after.pieces : (in.world ? in.world->entities().size() : 0);
  if (c.result == R::Proposed) {
    const std::string waits = "the proposal waits: say \"approve\", change it in words, or say \"reject\"";
    // where it is built, asked once - with the first proposal of a design, while nobody has said (checkpoint E, the owner's
    // answer 2: "Add a simple location field or ask for the city once"); the price and the rules say it until it is answered
    const std::string where = firstDesign && g && g->brief.place.empty()
        ? ". Where will it be built? Say the town and the state: the price and the building rules depend on it, and until then the price is a draft and no local rule is checked"
        : std::string();
    if (!where.empty()) c.open_questions.push_back(where.substr(2));
    // a whole design with nothing approved yet: nothing stands, and nothing is built until it is approved (checkpoint C)
    if (design && in.design_version == 0) { c.now = "nothing is built yet; " + waits + where; return c; }
    // the design that stands, by its own plan's name: a whole design's own plan is not it
    const nexa::planning::CreationPlan* standingPlan = design ? in.plan_before : in.plan;
    std::string standing; if (standingPlan) for (const auto& e : standingPlan->entities) if (e.key == "root") standing = e.name;
    c.now = "the " + (standing.empty() ? std::string("design") : standing) + " stands as it was (version " + std::to_string(in.design_version) + ", " + std::to_string(pieces)
          + " pieces); " + waits;
    return c;
  }
  // nothing approved and nothing on screen - a first design still proposed, or dropped: said so, never a plan's parts
  // counted as if they stood (checkpoint C; mistake 85)
  if (in.proposal && in.proposal->new_design && in.design_version == 0 && pieces == 0) {
    c.now = in.proposal->open() ? "nothing is built yet; the proposal waits: say \"approve\", change it in words, or say \"reject\"" : "nothing is built";
    return c;
  }
  if (c.result == R::NotBuilt || c.result == R::Started) {
    // the new request built nothing, or has built nothing yet: what stands is the earlier thing, named as that, never
    // counted as the new one (2026-10-30, checkpoint 6 of the owner's review; mistake 85: "Now: 248 pieces stand" was read
    // as the new request)
    std::string earlier; if (in.plan_before) for (const auto& e : in.plan_before->entities) if (e.key == "root") earlier = e.name;
    const std::string state = c.result == R::Started ? "this request is being worked on" : "this request was not built";
    c.now = pieces == 0 ? "nothing stands yet; " + state
                        : state + "; what stands is the earlier " + (earlier.empty() ? std::string("thing") : earlier) + ", as it was (" + std::to_string(pieces) + " pieces)";
    return c;
  }
  c.now = nowLine(g, in.plan, pieces, in.drawing, in.limitations.size(), assumptionsStanding);
  // the version that stands, where a proposal was approved or dropped (2026-10-30); every other reply keeps its words
  if (in.proposal && in.design_version > 0) c.now += "; version " + std::to_string(in.design_version);
  return c;
}

/** "explain", "I did not understand", "tell me more": the person asks for the whole account of the last reply. */
inline bool asksForDetail(const std::string& sentence) {
  const std::string folded = nexa::application::asking::foldWords(sentence);
  std::vector<std::string> w = nexa::application::asking::wordsOf(folded);
  w.erase(std::remove_if(w.begin(), w.end(), [](const std::string& x) { return x == "nexa" || x == "please"; }), w.end());
  if (w.empty() || w.size() > 6) return false;
  std::string joined; for (const auto& x : w) joined += (joined.empty() ? "" : " ") + x;
  static const char* const phrases[] = {"explain", "explain that", "explain this", "explain it", "explain more", "explain again", "explain in detail", "can you explain", "could you explain", "can you explain that", "could you explain that",
                                        "more detail", "more details", "in detail", "details", "the details", "tell me more", "say more", "what do you mean", "what does that mean", "what does this mean",
                                        "i did not understand", "i didn t understand", "i didnt understand", "i dont understand", "i don t understand", "i do not understand", "did not understand", "didnt understand", "not understood",
                                        "i did not get it", "i didnt get it", "i don t get it", "i dont get it", "elaborate", "give me details", "give me the details", "full details", "the whole account", "show me everything"};
  for (const char* p : phrases) if (joined == p) return true;
  return false;
}
inline const char* nothingToExplain() { return "There is nothing to explain yet: say what to make or change, and the whole account of the reply comes on \"explain\"."; }

// ---- the ledger: one JSON line per sentence, and the six measures of the first minute (the owner's gap 5)
class OutcomeLedger {
 public:
  /** `dir`: where the files go (default logs/outcomes under the repository found from `hint`); `label`: who writes (studio, cli). */
  explicit OutcomeLedger(const std::string& label = "nexa", const std::filesystem::path& dir = {}, const std::filesystem::path& hint = {}) : label_(label) {
    dir_ = dir.empty() ? nexa::foundation::logDir("outcomes", hint) : dir;
    std::error_code ec; std::filesystem::create_directories(dir_, ec);
    stamp_ = nexa::foundation::runStamp();
    file_ = dir_ / ("outcomes-" + label_ + "-" + stamp_ + ".jsonl");
    measures_ = dir_ / ("measures-" + label_ + "-" + stamp_ + ".json");
  }
  const std::filesystem::path& file() const { return file_; }
  const std::filesystem::path& measuresFile() const { return measures_; }
  void setColdStartSeconds(double s) { cold_start_s_ = s; }
  /** The sentence's record appended, the measures brought up to date and written beside it. */
  bool append(const OutcomeContract& c) {
    ++sentences_;
    using R = OutcomeContract::Result;
    if (c.result == R::Built) ++builds_;
    if (c.isChange()) ++changes_attempted_;
    if (c.result == R::Changed || c.result == R::Rebuilt) ++changes_applied_;
    if (c.result == R::Changed && c.preservation_checked) { ++preservation_checked_; if (c.preserved_all) ++preserved_; }
    if (c.result == R::NotApplied || (c.result == R::Changed && c.preservation_checked && !c.preserved_all)) { ++failures_; if (!c.restored.empty() && c.result == R::NotApplied) ++recovered_; }
    if (c.result == R::TakenBack) { ++take_backs_; if (c.preserved_all) ++take_backs_exact_; }
    if (first_useful_s_ < 0.0 && c.pieces_after > 0 && (c.result == R::Built || c.result == R::Changed || c.result == R::Rebuilt)) first_useful_s_ = c.seconds;
    if (first_verified_s_ < 0.0 && c.result == R::Changed && c.intent_verified) first_verified_s_ = c.seconds;
    std::ofstream o(file_, std::ios::binary | std::ios::app);
    const bool ok = static_cast<bool>(o);
    if (ok) o << c.toJson().dump() << "\n";
    std::ofstream m(measures_, std::ios::binary | std::ios::trunc);
    if (m) m << measures().dump(1);
    NEXA_LOG_INFO("Outcome : " + std::string(OutcomeContract::name(c.result)) + " | \"" + c.said + "\" | intent " + (c.intent_verified ? "verified" : "not verified") + " | preserved "
                  + (c.preservation_checked ? (c.preserved_all ? "all" : "NOT all") : "not checked") + " | " + std::to_string(c.pieces_before) + " -> " + std::to_string(c.pieces_after) + " pieces | " + file_.string());
    return ok;
  }
  Json measures() const {
    auto rate = [](int a, int b) { return b > 0 ? Json(static_cast<double>(a) / b) : Json(nullptr); };
    return Json{{"schema", "nexa.outcome-measures.v1"}, {"label", label_}, {"stamp", stamp_}, {"sentences", sentences_}, {"builds", builds_},
                {"time_to_first_useful_response_s", first_useful_s_ < 0.0 ? Json(nullptr) : Json(first_useful_s_)},
                {"time_to_first_verified_change_s", first_verified_s_ < 0.0 ? Json(nullptr) : Json(first_verified_s_)},
                {"changes_attempted", changes_attempted_}, {"changes_applied", changes_applied_}, {"edit_success_rate", rate(changes_applied_, changes_attempted_)},
                {"preservation_checks", preservation_checked_}, {"preserved", preserved_}, {"preservation_rate", rate(preserved_, preservation_checked_)},
                {"failures", failures_}, {"recovered", recovered_}, {"recovery_rate", rate(recovered_, failures_)},
                {"take_backs", take_backs_}, {"take_backs_exact", take_backs_exact_},
                {"cold_start_s", cold_start_s_ < 0.0 ? Json(nullptr) : Json(cold_start_s_)}, {"cold_start_note", cold_start_s_ < 0.0 ? "not measured in this session: no model runtime was started" : "the model runtime's own ready time"},
                {"measured_on", "this machine, from the application's own records; nothing typed in"}};
  }

 private:
  std::string label_, stamp_;
  std::filesystem::path dir_, file_, measures_;
  int sentences_ = 0, builds_ = 0, changes_attempted_ = 0, changes_applied_ = 0, preservation_checked_ = 0, preserved_ = 0, failures_ = 0, recovered_ = 0, take_backs_ = 0, take_backs_exact_ = 0;
  double first_useful_s_ = -1.0, first_verified_s_ = -1.0, cold_start_s_ = -1.0;
};

}  // namespace nexa::revision
