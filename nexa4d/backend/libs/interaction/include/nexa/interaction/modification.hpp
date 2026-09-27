// nexa::interaction — conversational modification: "make the seat wider", "move the classroom beside the library".
//
// The pipeline the roadmap names, in order:
//   prompt -> target resolution -> dependency analysis -> proposed change set -> world update -> projection
//
// Two properties shape the design:
//   * A wrong target is worse than no target. Resolution never guesses between candidates: an ambiguous phrase is
//     returned as ambiguous, naming what it could have meant.
//   * A change is proposed before it is made. The proposal is computed against a copy of the world, so the person
//     can be told what else will move before anything moves, and nothing unaffected is touched.
//
// The language model returns a structured modification request and nothing else, exactly as in intent: no code, no
// operations on the world.
#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "nexa/foundation/errors.hpp"
#include "nexa/foundation/ids.hpp"
#include "nexa/foundation/serialization.hpp"
#include "nexa/transactions/changeset.hpp"
#include "nexa/transactions/transaction_log.hpp"
#include "nexa/world/world.hpp"

namespace nexa::interaction {

using nexa::foundation::Id;
using nexa::foundation::Json;
using nexa::foundation::kNoId;
using nexa::transactions::AppliedChange;
using nexa::transactions::WorldChangeSet;
using nexa::world::World;

// ---------------------------------------------------------------- structured request

enum class Action { SetNumber, Move, Remove, Rename, SetState, Isolate, Show };

inline const char* actionName(Action a) {
  switch (a) {
    case Action::SetNumber: return "set-number";
    case Action::Move: return "move";
    case Action::Remove: return "remove";
    case Action::Rename: return "rename";
    case Action::SetState: return "set-state";
    case Action::Isolate: return "isolate";
    default: return "show";
  }
}

enum class Amount { Absolute, Delta, Scale };

struct ModificationRequest {
  std::string schema = "nexa.modification.v1";
  Action action = Action::SetNumber;
  std::string target;            // an ordinary phrase: "the seat", "outer tissue"
  std::string reference;         // for move: "beside the library"
  std::string placement = "beside";
  std::string path;              // "component:geometry.y", "state.rpm"
  std::string key, text;
  double number = 0.0;
  Amount amount = Amount::Absolute;
  double distance_m = 0.0;
  Id target_id = kNoId, reference_id = kNoId;   // set when the caller has already resolved the words to parts

  std::vector<std::string> validate() const {
    std::vector<std::string> errors;
    if (schema != "nexa.modification.v1") errors.push_back("UNSUPPORTED_MODIFICATION_SCHEMA");
    if (target.empty() && target_id == kNoId) errors.push_back("MISSING_TARGET");
    if ((action == Action::SetNumber) && path.empty()) errors.push_back("MISSING_PATH");
    if (action == Action::SetState && key.empty()) errors.push_back("MISSING_STATE_KEY");
    if (action == Action::Rename && text.empty()) errors.push_back("MISSING_NEW_NAME");
    if (action == Action::Move && reference.empty() && reference_id == kNoId) errors.push_back("MISSING_REFERENCE");
    if (action == Action::SetNumber && amount == Amount::Scale && number <= 0.0) errors.push_back("NON_POSITIVE_SCALE");
    return errors;
  }

  static ModificationRequest fromJson(const Json& j) {
    ModificationRequest r;
    r.schema = j.value("schema", std::string{});
    const std::string a = j.value("action", std::string("set-number"));
    if (a == "move") r.action = Action::Move;
    else if (a == "remove") r.action = Action::Remove;
    else if (a == "rename") r.action = Action::Rename;
    else if (a == "set-state") r.action = Action::SetState;
    else if (a == "isolate") r.action = Action::Isolate;
    else if (a == "show") r.action = Action::Show;
    else r.action = Action::SetNumber;
    r.target = j.value("target", std::string{});
    r.reference = j.value("reference", std::string{});
    r.placement = j.value("placement", std::string("beside"));
    r.path = j.value("path", std::string{});
    r.key = j.value("key", std::string{});
    r.text = j.value("text", std::string{});
    r.number = j.value("number", 0.0);
    r.distance_m = j.value("distance_m", 0.0);
    const std::string amount = j.value("amount", std::string("absolute"));
    r.amount = amount == "delta" ? Amount::Delta : amount == "scale" ? Amount::Scale : Amount::Absolute;
    return r;
  }
};

struct ProviderResult {
  bool ok = false;
  Json structured;
  std::string error_code, detail;
};

class IModificationProvider {
 public:
  virtual ~IModificationProvider() = default;
  virtual ProviderResult interpret(const std::string& ordinary_language_prompt, const Json& world_summary) = 0;
};

// ---------------------------------------------------------------- target resolution

struct Candidate { Id entity = kNoId; std::string name, category; };

struct Resolution {
  bool ok = false;
  Id entity = kNoId;
  std::vector<Candidate> candidates;      // filled when ambiguous, or when nothing matched at all
  std::string error_code, detail;
};

class TargetResolver {
 public:
  explicit TargetResolver(const World& world) : world_(world) {}

  // Matching runs in bands, strongest first, and only one band is ever used. Two things in the same band means
  // ambiguity, which is reported rather than resolved by preference.
  Resolution resolve(const std::string& phrase) const {
    Resolution out;
    const std::string want = normalise(strip(phrase));
    if (want.empty()) { out.error_code = "EMPTY_TARGET"; out.detail = "no target was named"; return out; }
    std::vector<Candidate> exactName, exactCategory, partialName, partialCategory;
    for (const auto& [id, e] : world_.entities()) {
      const std::string name = normalise(e.name), category = normalise(e.category);
      Candidate c{id, e.name, e.category};
      if (name == want) exactName.push_back(c);
      else if (category == want) exactCategory.push_back(c);
      else if (contains(name, want) || contains(want, name)) partialName.push_back(c);
      else if (contains(category, want)) partialCategory.push_back(c);
    }
    for (auto* band : {&exactName, &exactCategory, &partialName, &partialCategory}) {
      if (band->empty()) continue;
      if (band->size() > 1) {
        out.error_code = "AMBIGUOUS_TARGET";
        out.candidates = *band;
        out.detail = std::to_string(band->size()) + " things could be meant by \"" + phrase + "\"";
        return out;
      }
      out.ok = true; out.entity = band->front().entity;
      return out;
    }
    out.error_code = "TARGET_NOT_FOUND";
    out.detail = "nothing here is called \"" + phrase + "\"";
    return out;
  }

  // Every part a plural phrase reaches: all matches in the strongest band, in id order. "the legs" -> every leg.
  std::vector<Id> resolveAll(const std::string& phrase) const {
    std::vector<Id> out;
    const std::string want = normalise(strip(phrase));
    if (want.empty()) return out;
    const std::string singularWant = (want.size() > 3 && want.back() == 's' && want[want.size() - 2] != 's') ? want.substr(0, want.size() - 1) : want;
    std::vector<Id> exactName, exactCategory, partialName, partialCategory;
    for (const auto& [id, e] : world_.entities()) {
      const std::string name = normalise(e.name), category = normalise(e.category);
      if (name == want || name == singularWant) exactName.push_back(id);
      else if (category == want || category == singularWant) exactCategory.push_back(id);
      else if (contains(name, singularWant) || contains(singularWant, name)) partialName.push_back(id);
      else if (contains(category, singularWant)) partialCategory.push_back(id);
    }
    for (auto* band : {&exactName, &exactCategory, &partialName, &partialCategory}) if (!band->empty()) return *band;
    return out;
  }

  // Everything under an entity, the entity included: what "remove the outer tissue" has to reach.
  std::vector<Id> subtree(Id entity) const {
    std::vector<Id> out{entity};
    for (Id d : world_.descendants(entity)) out.push_back(d);
    return out;
  }

  // What the model is told about the world so it can name targets: names and categories only, never ids.
  static Json summary(const World& world, std::size_t limit = 200) {
    Json names = Json::array();
    std::size_t n = 0;
    for (const auto& [id, e] : world.entities()) {
      if (n++ >= limit) break;
      (void)id;
      names.push_back({{"name", e.name}, {"kind", e.category}});
    }
    return Json{{"things", names}, {"count", world.entities().size()}};
  }

 private:
  static std::string strip(const std::string& in) {
    // ordinary speech carries articles; they are not part of a name
    static const char* kLeading[] = {"the ", "a ", "an ", "this ", "that ", "my "};
    std::string s = in;
    bool changed = true;
    while (changed) {
      changed = false;
      for (const char* p : kLeading) {
        const std::string prefix(p);
        if (s.size() > prefix.size() && normalise(s.substr(0, prefix.size())) == normalise(prefix)) {
          s = s.substr(prefix.size()); changed = true; break;
        }
      }
    }
    return s;
  }
  static std::string normalise(const std::string& in) {
    std::string out; bool space = false;
    for (unsigned char c : in) {
      if (std::isspace(c) || c == '_' || c == '-') { space = !out.empty(); continue; }
      if (space) { out += ' '; space = false; }
      out += static_cast<char>(std::tolower(c));
    }
    return out;
  }
  static bool contains(const std::string& haystack, const std::string& needle) {
    return !needle.empty() && !haystack.empty() && haystack.find(needle) != std::string::npos;
  }

  const World& world_;
};

// ---------------------------------------------------------------- proposal

struct DependentEffect { Id entity = kNoId; std::string name, path; double before = 0.0, after = 0.0; };

struct ViewCommand {
  bool present = false;
  bool isolate = false;             // true: isolate the target; false with present: show everything again
  bool hide = false;                // hide just the target
  Id entity = kNoId;
};

// A number as a person says it, used wherever the system speaks about a measurement.
inline std::string plainNumber(double v) {
  std::string s = std::to_string(v);
  while (s.size() > 1 && s.find('.') != std::string::npos && s.back() == '0') s.pop_back();
  if (!s.empty() && s.back() == '.') s.pop_back();
  return s;
}
// A length as a person would say it. Angles and plain counts keep their own wording.
inline std::string inWords(double metres) {
  const double a = std::fabs(metres);
  auto number = [](double v) {
    std::string s = std::to_string(v);
    while (s.size() > 1 && s.find('.') != std::string::npos && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
  };
  if (a < 1e-9) return "0";
  if (a < 0.01) return number(std::round(metres * 10000.0) / 10.0) + " mm";
  if (a < 1.0) return number(std::round(metres * 10000.0) / 100.0) + " cm";
  return number(std::round(metres * 1000.0) / 1000.0) + " m";
}

// whether a value is a length at all: an angle in degrees and a plain count are not
inline bool isALength(const std::string& path) {
  return path.find("_deg") == std::string::npos && path.find("angle") == std::string::npos &&
         path.find("count") == std::string::npos && path.find("number") == std::string::npos;
}
inline std::string measureInWords(const std::string& path, double value) { return isALength(path) ? inWords(value) : plainNumber(value); }


// Taking a change back is not a change of its own: it is asked of whoever holds the history, which is the
// application or the command line, not the world.
struct HistoryCommand {
  bool present = false;
  bool redo = false;
};

struct Proposal {
  bool ok = false;
  std::string error_code, detail;
  std::vector<Candidate> candidates;          // when the target was ambiguous
  WorldChangeSet changes;
  std::vector<Id> targets;                    // what the instruction resolved to
  std::vector<DependentEffect> dependents;    // what else will change, computed before anything changes
  ViewCommand view;                           // set for instructions that only change what is shown
  HistoryCommand history;                     // set for "undo that" / "put it back"
  std::vector<std::string> explanation;       // ordinary words, for the person

  bool touchesTheWorld() const { return !changes.ops.empty(); }
};

class ModificationEngine {
 public:
  explicit ModificationEngine(const World& world) : world_(world), resolver_(world) {}

  // Builds a proposal. Nothing is applied here, and the live world is not touched: dependency effects are measured
  // by applying the change to a copy.
  Proposal propose(const ModificationRequest& request) const {
    Proposal out;
    const auto errors = request.validate();
    if (!errors.empty()) { out.error_code = errors.front(); out.detail = "the instruction is incomplete"; return out; }

    Resolution target = (request.target_id != kNoId && world_.hasEntity(request.target_id))
                            ? Resolution{true, request.target_id, {}, {}, {}}
                            : resolver_.resolve(request.target);
    if (!target.ok) { out.error_code = target.error_code; out.detail = target.detail; out.candidates = target.candidates; return out; }
    out.targets.push_back(target.entity);
    const std::string targetName = world_.entity(target.entity).name;

    switch (request.action) {
      case Action::Isolate:
        out.view = {true, true, false, target.entity};
        out.explanation.push_back("Showing only " + targetName + " and its parts.");
        out.ok = true;
        return out;
      case Action::Show:
        out.view = {true, false, false, target.entity};
        out.explanation.push_back("Showing everything again.");
        out.ok = true;
        return out;
      case Action::Remove: {
        for (Id id : resolver_.subtree(target.entity)) out.targets.push_back(id);
        out.targets.erase(std::unique(out.targets.begin(), out.targets.end()), out.targets.end());
        out.changes.description = "remove " + targetName;
        out.changes.ops.push_back(nexa::transactions::ops::removeEntity(target.entity));
        out.explanation.push_back("Removing " + targetName + " and everything inside it.");
        break;
      }
      case Action::Rename:
        out.changes.description = "rename " + targetName;
        out.changes.ops.push_back(nexa::transactions::ops::rename(target.entity, request.text));
        out.explanation.push_back("Renaming " + targetName + " to " + request.text + ".");
        break;
      case Action::SetState: {
        double value = request.number;
        auto current = world_.readNumber(target.entity, "state." + request.key);
        if (request.amount == Amount::Delta) value = (current ? *current : 0.0) + request.number;
        if (request.amount == Amount::Scale) value = (current ? *current : 0.0) * request.number;
        out.changes.description = "set " + request.key + " on " + targetName;
        out.changes.ops.push_back(nexa::transactions::ops::setNumber(target.entity, "state." + request.key, value));
        out.explanation.push_back("Setting " + request.key + " on " + targetName + " to " + trim(value) + ".");
        break;
      }
      case Action::SetNumber: {
        auto current = world_.readNumber(target.entity, request.path);
        if (!current) { out.error_code = "VALUE_NOT_FOUND"; out.detail = targetName + " has no value at " + request.path; return out; }
        double value = request.number;
        if (request.amount == Amount::Delta) value = *current + request.number;
        if (request.amount == Amount::Scale) value = *current * request.number;
        out.changes.description = "change " + request.path + " on " + targetName;
        out.changes.ops.push_back(nexa::transactions::ops::setNumber(target.entity, request.path, value));
        out.explanation.push_back("Changing " + targetName + " from " + measureInWords(request.key, *current) + " to " + measureInWords(request.key, value) + ".");
        break;
      }
      case Action::Move: {
        Resolution reference = (request.reference_id != kNoId && world_.hasEntity(request.reference_id))
                                   ? Resolution{true, request.reference_id, {}, {}, {}}
                                   : resolver_.resolve(request.reference);
        if (!reference.ok) {
          out.error_code = reference.error_code == "TARGET_NOT_FOUND" ? "REFERENCE_NOT_FOUND" : reference.error_code;
          out.detail = reference.detail; out.candidates = reference.candidates; return out;
        }
        if (reference.entity == target.entity) { out.error_code = "REFERENCE_IS_TARGET"; out.detail = "a thing cannot be moved beside itself"; return out; }
        const auto here = world_.worldTransform(target.entity);
        const auto there = world_.worldTransform(reference.entity);
        const double gap = request.distance_m > 0.0 ? request.distance_m : 1.0;
        nexa::foundation::Transform moved = world_.entity(target.entity).local;
        const auto& place = request.placement;
        // the reference's position, offset along one axis, expressed back in the target's own parent frame
        nexa::foundation::Vec3 wanted = there.position;
        if (place == "above") wanted.z += gap;
        else if (place == "below") wanted.z -= gap;
        else if (place == "in-front") wanted.x += gap;
        else if (place == "behind") wanted.x -= gap;
        else wanted.y += gap;                                  // beside
        moved.position.x += wanted.x - here.position.x;
        moved.position.y += wanted.y - here.position.y;
        moved.position.z += wanted.z - here.position.z;
        out.targets.push_back(reference.entity);
        out.changes.description = "move " + targetName;
        out.changes.ops.push_back(nexa::transactions::ops::setLocalTransform(target.entity, moved));
        out.explanation.push_back("Moving " + targetName + " " + place + " " + world_.entity(reference.entity).name + ".");
        break;
      }
    }

    return analyse(out);
  }

  // A change set prepared elsewhere (the conversation layer), analysed the same way: applied to a copy, its
  // consequences named, nothing touched.
  Proposal proposeChanges(const WorldChangeSet& changes, const std::vector<Id>& targets) const {
    Proposal out;
    out.changes = changes;
    out.targets = targets;
    return analyse(out);
  }

 private:
  // ---- dependency analysis, on a copy, before the live world is touched
  Proposal& analyse(Proposal& out) const {
    World trial = world_;
    nexa::transactions::TransactionLog trialLog;
    auto applied = trialLog.apply(trial, out.changes);
    if (!applied.ok()) { out.error_code = applied.error().code; out.detail = applied.error().detail; out.ok = false; return out; }
    for (const auto& d : applied.value().dependent_changes) {
      DependentEffect e;
      e.entity = d.entity; e.path = d.path; e.before = d.before; e.after = d.after;
      e.name = trial.hasEntity(d.entity) ? trial.entity(d.entity).name : std::string{};
      out.dependents.push_back(e);
    }
    if (!out.dependents.empty()) {
      std::string line = "This also changes: ";
      for (std::size_t i = 0; i < out.dependents.size(); ++i) {
        if (i) line += ", ";
        line += out.dependents[i].name + " " + plainPath(out.dependents[i].path) + " to " + measureInWords(out.dependents[i].path, out.dependents[i].after);
      }
      out.explanation.push_back(line + ".");
    }
    out.ok = true;
    return out;
  }

  // property paths in ordinary words, for the person
  static std::string plainPath(const std::string& path) {
    if (path == "frame.position.z") return "height off the floor";
    if (path == "frame.position.x" || path == "frame.position.y") return "position";
    if (path.rfind("component:geometry.", 0) == 0) {
      const std::string key = path.substr(19);
      if (key == "height") return "length";
      if (key == "radius" || key == "major_radius") return "width";
      if (key == "minor_radius") return "thickness";
      return key;
    }
    if (path.rfind("state.", 0) == 0) { std::string v = path.substr(6); std::replace(v.begin(), v.end(), '_', ' '); if (v.size() > 2 && v.compare(v.size() - 2, 2, " m") == 0) v = v.substr(0, v.size() - 2); return v; }
    return path;
  }

  static std::string trim(double v) {
    std::string s = std::to_string(v);
    while (s.size() > 1 && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
  }

  const World& world_;
  TargetResolver resolver_;
};

// ---------------------------------------------------------------- speaking while work continues

// Instructions arrive while generation is still running. They are queued in the order they were spoken and applied
// in that order, so nothing is lost and nothing overtakes anything else.
class InstructionQueue {
 public:
  void say(std::string prompt) { pending_.push_back(std::move(prompt)); }
  std::size_t pending() const { return pending_.size(); }
  bool empty() const { return pending_.empty(); }
  std::string take() {
    if (pending_.empty()) return {};
    std::string front = std::move(pending_.front());
    pending_.erase(pending_.begin());
    accepted_++;
    return front;
  }
  std::size_t accepted() const { return accepted_; }

 private:
  std::vector<std::string> pending_;
  std::size_t accepted_ = 0;
};

}  // namespace nexa::interaction
