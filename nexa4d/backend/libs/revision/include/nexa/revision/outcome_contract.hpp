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
#include "nexa/foundation/log_paths.hpp"
#include "nexa/foundation/logger.hpp"
#include "nexa/foundation/serialization.hpp"
#include "nexa/planning/vocabulary.hpp"
#include "nexa/revision/change_by_diff.hpp"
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
  for (const auto& [key, id] : built.ids) if (w.hasEntity(id)) { f.by_key[key] = ownContentHash(w, id); f.pose_by_key[key] = poseHash(nexa::world::worldTransform(w, id)); }
  return f;
}

struct OutcomeContract {
  enum class Result { Built, NotBuilt, Started, Changed, Rebuilt, Refused, NotApplied, Answered, Pending, View, TakenBack, PutBack, Explained, Nothing };
  Result result = Result::Nothing;
  std::string said, read_as;                 // the person's words; the sentence read in their place, when one was
  std::vector<std::string> requested;        // point-wise
  std::vector<Assumed> assumed;
  std::vector<Check> verified;
  std::string now;                           // the thing as it stands, one line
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
                {"preservation_checked", preservation_checked}, {"preserved_all", preserved_all}, {"reply", reply()}};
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
  // the spaces the plan laid out that the answer never named (assumed, 2026-10-27): counted by their own layer, whose
  // name is the vocabulary's noun for a space (no building word is typed here)
  if (plan) { const std::string spaceLayer = voc::plainRoleNoun("space", false); int spaces = 0; for (const auto& e : plan->entities) if (e.components.is_object() && e.components.contains("detail") && e.components.at("detail").is_object() && e.components.at("detail").value("layer", std::string()) == spaceLayer) ++spaces; if (spaces > 0) byRole["space"] += spaces; }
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
inline Check regulatoryCheck(const nexa::planning::CreationPlan* plan) {
  Check c; c.kind = CheckKind::Regulatory;
  const auto items = regulatoryItems(plan);
  if (items.empty()) { c.status = CheckStatus::NotChecked; c.what = "no building rule was checked"; return c; }
  c.status = CheckStatus::Flagged;
  c.what = std::to_string(items.size()) + (items.size() == 1 ? " size" : " sizes") + " held against the documents NEXA read (" + joinNames(items, 1) + "); a check, not an approval";
  return c;
}
inline Check constructionCheck() {
  Check c; c.kind = CheckKind::Construction; c.status = CheckStatus::NeedsProfessional;
  c.what = "not checked for building: sizes are conventions and estimates; an architect or engineer must check before anything is built";
  return c;
}
inline bool isSizeMeasure(const std::string& m) { return m == "length" || m == "width" || m == "height" || m == "thickness" || m == "diameter"; }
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
  const nexa::knowledge::PhysicalGraph* g = in.graph;
  if (!in.read_note.empty()) { c.read_as = in.read_note; c.requested.push_back(in.read_note); }

  // ---- Requested: the sentence as read, and what NEXA understood it to mean
  if (c.result == R::Built || c.result == R::NotBuilt || c.result == R::Started) {
    if (g && !g->source_prompt.empty()) {
      const nexa::application::RequestAnchor a = nexa::application::anchorFor(*g);
      c.requested.push_back(a.requested_subject.empty() ? g->source_prompt : a.requested_subject);
      for (const auto& p : a.requested_phrases) if (p.kind == nexa::application::RequestedPhrase::Kind::Component) c.requested.push_back("with " + (p.count_explicit ? std::to_string(p.count) + " " : std::string()) + p.text);
      if (a.level_count) c.requested.push_back(std::to_string(*a.level_count) + " " + nexa::planning::vocabulary::plainRoleNoun("level", *a.level_count != 1));
      if (a.operates) c.requested.push_back("and to see it work");
    } else { c.requested.push_back(in.said); if (!in.old_reply.empty() && c.result != R::Started) c.requested.push_back(withoutEnd(in.old_reply)); }   // a thing with no understanding (a template): what was read of it
    if (c.result == R::Started) c.requested.push_back("nothing is built yet: " + withoutEnd(in.old_reply));
  } else if (c.result == R::Changed || c.result == R::Rebuilt || c.result == R::Refused || c.result == R::NotApplied) {
    c.requested.push_back(in.said);
    // the sentence that says what NEXA chose is the Assumed line (below), not a request: said once (the owner's run of 2026-10-28 18:36 had it under both)
    const bool choseOpen = in.chose && in.chose->open();
    if (in.amendment) for (const auto& l : in.amendment->explanation) { if (choseOpen && l.find("NEXA chose") != std::string::npos) continue; c.requested.push_back(l); }
    else if ((c.result == R::Changed || c.result == R::Rebuilt) && !in.old_reply.empty()) c.requested.push_back(withoutEnd(in.old_reply));   // a change read by the world-level conversation: its own words
    if (c.result == R::Refused || c.result == R::NotApplied) c.requested.push_back("not done: " + in.old_reply);
  } else if (c.result == R::Answered) {
    c.requested.push_back(in.said + " (a question)");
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
  if ((c.result == R::Built || c.result == R::NotBuilt) && g && in.plan) {
    for (const auto& p : nexa::application::assumptionsOf(*g, in.plan->assumed, in.built_sizes)) c.assumed.push_back(ofPoint(p));
    assumptionsStanding = c.assumed.size();
  } else if (c.result == R::Changed || c.result == R::Rebuilt) {
    if (in.chose && in.chose->open()) {
      Assumed a; a.level = AssumptionLevel::Visible;
      std::string said; if (in.amendment) for (const auto& l : in.amendment->explanation) if (l.find("NEXA chose") != std::string::npos) said = withoutEnd(l);
      a.what = said.empty() ? "chose the " + in.chose->what() + " for \"" + in.chose->sentence + "\"" : said;
      a.why = "nobody said it"; a.change = in.chose->example;
      c.assumed.push_back(a);
    }
    for (const auto& name : in.added_parts) { Assumed a; a.level = AssumptionLevel::Visible; a.what = "added " + name; a.why = "the thing needs it and nobody named it"; a.change = "remove the " + name; c.assumed.push_back(a); }
    for (const auto& a : newLayers(in.plan_before, in.plan)) c.assumed.push_back(a);
    if (g && in.plan) assumptionsStanding = nexa::application::assumptionsOf(*g, in.plan->assumed, in.built_sizes).size();
  } else if (c.result == R::Refused) {
    if (in.change && in.change->fits.found() && in.change->fits.fits > 0) {
      Assumed a; a.level = AssumptionLevel::AskFirst; a.what = "only " + std::to_string(in.change->fits.fits) + " more " + (in.change->fits.fits == 1 ? in.change->fits.noun_one : in.change->fits.noun) + " fit there, so nothing was added";
      a.why = "more were asked for than build"; a.change = in.change->fits.sentence; c.assumed.push_back(a);
    }
    if (in.asked && in.asked->open()) { Assumed a; a.level = AssumptionLevel::AskFirst; a.what = "which " + in.asked->what() + " for \"" + in.asked->sentence + "\""; a.why = "it must be known to build"; a.change = in.asked->example; c.assumed.push_back(a); }
    if (g && in.plan) assumptionsStanding = nexa::application::assumptionsOf(*g, in.plan->assumed, in.built_sizes).size();
  } else if (g && in.plan) assumptionsStanding = nexa::application::assumptionsOf(*g, in.plan->assumed, in.built_sizes).size();

  // ---- Verified: on the world, by kind
  if (c.result == R::Built || c.result == R::NotBuilt) {
    Check intent; intent.kind = CheckKind::Intent;
    if (in.gate && in.gate->passed) { intent.status = CheckStatus::Passed; intent.what = "every part you named is in it, and what it needs to stand is there (" + in.gate->scope + ")"; c.intent_verified = true; }
    else if (in.gate) { intent.status = CheckStatus::Failed; intent.what = "not built: " + joinNames(in.gate->missing, 2); }
    else { intent.status = CheckStatus::NotChecked; intent.what = "no gate was run"; }
    if (c.result == R::NotBuilt && !in.old_reply.empty()) intent.what = withoutEnd(in.old_reply) + (in.gate && !in.gate->passed ? "; " + joinNames(in.gate->missing, 2) : std::string());
    c.verified.push_back(intent);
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
      c.verified.push_back(regulatoryCheck(in.plan));
      c.verified.push_back(constructionCheck());
      c.attempted = "the first build"; c.changed = std::to_string(standing) + " pieces built";
    } else { c.attempted = "the first build"; c.failed = in.gate ? joinNames(in.gate->missing, 3) : std::string("the build"); c.restored = "what stood before is kept"; }
  } else if (c.result == R::Started) {
    Check k; k.kind = CheckKind::Intent; k.status = CheckStatus::NotChecked; k.what = "nothing is built yet; the local model is working out what it is made of"; c.verified.push_back(k);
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
    // geometric: the plan's difference held against the world, piece by piece
    Check geo; geo.kind = CheckKind::Geometric;
    if (d && in.before.known && in.after.known) {
      // a changed piece must differ in its own content; a piece that only moved with its parent (the plan's `repositioned`,
      // which the difference lists among the unchanged too) keeps its place in the world and is checked by its pose; every
      // other untouched piece must be identical in its own content
      std::size_t confirmed = 0, unconfirmed = 0, added = 0, removed = 0, movedWithParent = 0; std::vector<std::string> over;
      const std::set<std::string> repositioned(d->repositioned.begin(), d->repositioned.end());
      auto nameOfKey = [&](const std::string& k) { const nexa::foundation::Id id = in.world && in.built ? entityOfPart(*in.world, *in.built, k) : nexa::foundation::kNoId; return id != nexa::foundation::kNoId ? in.world->entity(id).name : k; };
      for (const auto& ch : d->changed) { const auto b = in.before.by_key.find(ch.key), a = in.after.by_key.find(ch.key); if (b != in.before.by_key.end() && a != in.after.by_key.end() && b->second != a->second) ++confirmed; else ++unconfirmed; }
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
      if (all.empty()) { reg.status = CheckStatus::NotChecked; reg.what = "no building rule was checked"; }
      else { reg.status = CheckStatus::Flagged; reg.what = std::to_string(all.size()) + (all.size() == 1 ? " size" : " sizes") + " still held against the documents NEXA read; a check, not an approval"; }
      c.verified.push_back(reg);
    }
    c.verified.push_back(constructionCheck());
    c.attempted = "\"" + in.said + "\""; c.changed = in.change ? withoutEnd(in.change->words) : std::string("built again in full");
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
    else { k.status = CheckStatus::NotChecked; k.what = "the thing moved through its own log; its content was not compared"; }
    c.verified.push_back(k);
    c.attempted = c.result == R::TakenBack ? "take back" : "put back"; c.restored = c.result == R::TakenBack ? "the thing as it was before that sentence" : "the change, as it was made";
    c.intent_verified = k.status == CheckStatus::Passed;
  } else {
    c.attempted = "nothing";
  }

  // ---- Now
  const std::size_t pieces = in.after.known ? in.after.pieces : (in.world ? in.world->entities().size() : 0);
  c.now = nowLine(g, in.plan, pieces, in.drawing, in.limitations.size(), assumptionsStanding);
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
