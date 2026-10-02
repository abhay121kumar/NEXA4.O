// nexa::interaction — the product experience, in the core rather than in the renderer.
//
// Search, an inventory of parts, explode offsets, inspection, edit history and creation progress are all questions
// about the world, so they belong beside the world and not inside a user interface. The renderer draws the answers.
// Two consequences: they can be proven without a renderer, and a second front end gets them for free.
//
// One rule runs through all of it: simple by default. Inspection answers in ordinary words unless the person asks
// to go deeper, and nothing here ever changes the world.
#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <map>
#include <string>
#include <vector>

#include "nexa/foundation/ids.hpp"
#include "nexa/world/origin.hpp"
#include "nexa/world/world.hpp"

namespace nexa::interaction {

using nexa::foundation::Id;
using nexa::foundation::kNoId;
using nexa::foundation::Vec3;
using nexa::world::World;

// ---------------------------------------------------------------- search

struct SearchHit {
  Id entity = kNoId;
  std::string name, kind;
  double score = 0.0;      // 1.0 exact name, 0.8 name starts with the query, 0.6 name contains it, 0.4 kind matches
};

inline std::string foldText(const std::string& in) {
  std::string out; bool space = false;
  for (unsigned char c : in) {
    if (std::isalnum(c)) { if (space) { out += ' '; space = false; } out += static_cast<char>(std::tolower(c)); }
    else space = !out.empty();
  }
  return out;
}

// Ranked, and it never invents: a query that matches nothing returns nothing.
inline std::vector<SearchHit> search(const World& w, const std::string& query, std::size_t limit = 20) {
  const std::string want = foldText(query);
  std::vector<SearchHit> hits;
  if (want.empty()) return hits;
  for (const auto& [id, e] : w.entities()) {
    const std::string name = foldText(e.name), kind = foldText(e.category);
    double score = 0.0;
    if (name == want) score = 1.0;
    else if (name.rfind(want, 0) == 0) score = 0.8;
    else if (name.find(want) != std::string::npos) score = 0.6;
    else if (kind.find(want) != std::string::npos) score = 0.4;
    if (score > 0.0) hits.push_back({id, e.name, e.category, score});
  }
  std::sort(hits.begin(), hits.end(), [](const SearchHit& a, const SearchHit& b) {
    if (a.score != b.score) return a.score > b.score;
    if (a.name != b.name) return a.name < b.name;
    return a.entity < b.entity;
  });
  if (hits.size() > limit) hits.resize(limit);
  return hits;
}

// ---------------------------------------------------------------- inventory and explode

struct InventoryEntry {
  std::string kind;
  std::size_t count = 0;
  std::vector<Id> examples;      // up to a few, so a list can show something without holding everything
};

inline std::vector<InventoryEntry> inventory(const World& w) {
  std::map<std::string, InventoryEntry> byKind;
  for (const auto& [id, e] : w.entities()) {
    InventoryEntry& entry = byKind[e.category];
    entry.kind = e.category;
    entry.count++;
    if (entry.examples.size() < 5) entry.examples.push_back(id);
  }
  std::vector<InventoryEntry> out;
  for (auto& [kind, entry] : byKind) { (void)kind; out.push_back(entry); }
  std::sort(out.begin(), out.end(), [](const InventoryEntry& a, const InventoryEntry& b) {
    if (a.count != b.count) return a.count > b.count;
    return a.kind < b.kind;
  });
  return out;
}

// Where each part would sit if the thing were pulled apart, as an offset from where it is. View only: these are
// never written into the world, so exploding and collapsing cannot damage anything or need undoing.
inline std::map<Id, Vec3> explodeOffsets(const World& w, double factor = 1.0) {
  std::map<Id, Vec3> out;
  if (factor <= 0.0) return out;
  for (const auto& [id, e] : w.entities()) {
    if (e.parent == kNoId) { out[id] = Vec3{0.0, 0.0, 0.0}; continue; }
    const auto here = w.worldTransform(id);
    const auto parent = w.worldTransform(e.parent);
    Vec3 away{here.position.x - parent.position.x, here.position.y - parent.position.y, here.position.z - parent.position.z};
    const double length = std::sqrt(away.x * away.x + away.y * away.y + away.z * away.z);
    if (length < 1e-9) {
      // parts sitting exactly on their parent's origin are fanned out deterministically instead of overlapping
      const double angle = 2.0 * 3.14159265358979323846 * static_cast<double>(id % 12) / 12.0;
      away = Vec3{std::cos(angle), std::sin(angle), 0.0};
      out[id] = Vec3{away.x * factor * 0.5, away.y * factor * 0.5, 0.0};
    } else {
      out[id] = Vec3{away.x / length * factor, away.y / length * factor, away.z / length * factor};
    }
  }
  return out;
}

// ---------------------------------------------------------------- inspection

enum class Detail { Simple, Technical };

struct Inspection {
  bool found = false;
  std::string name, kind;
  std::vector<std::string> lines;
};

inline Inspection inspect(const World& w, Id entity, Detail detail = Detail::Simple) {
  Inspection out;
  if (!w.hasEntity(entity)) return out;
  const auto& e = w.entity(entity);
  out.found = true; out.name = e.name; out.kind = e.category;
  auto number = [](double v) {
    std::string s = std::to_string(v);
    while (s.size() > 1 && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
  };

  out.lines.push_back("This is the " + e.name + ".");
  const std::size_t children = e.children.size();
  if (children > 0) out.lines.push_back("It holds " + std::to_string(children) + (children == 1 ? " part." : " parts."));
  if (e.parent != kNoId && w.hasEntity(e.parent)) out.lines.push_back("It is part of the " + w.entity(e.parent).name + ".");
  // N3: where it comes from - asked for, claimed, hypothesised, derived, defaulted, assumed, or generated to realise a part
  const auto origin = nexa::world::originOf(w, entity);
  if (origin) {
    std::string semanticName = origin->semantic_entity_id;
    for (const auto& [oid, other] : w.entities()) { auto so = nexa::world::originOf(w, oid); if (so && nexa::world::isSemantic(so->kind) && so->semantic_entity_id == origin->semantic_entity_id) { semanticName = other.name; break; } }
    out.lines.push_back("Where it comes from: " + origin->describe(semanticName));
  } else {
    out.lines.push_back("Where it comes from: not recorded.");
  }

  for (Id c : w.componentsOf(entity, "geometry")) {
    const auto& comp = w.component(c);
    const auto* primitive = comp.props.get<std::string>("primitive");
    std::string shape = primitive ? *primitive : std::string("shape");
    std::vector<std::string> sizes;
    for (const char* key : {"x", "y", "z", "radius", "height", "major_radius", "minor_radius"}) {
      const auto* p = comp.props.find(key);
      if (!p) continue;
      double v = 0.0;
      if (nexa::foundation::propertyNumber(*p, v)) sizes.push_back(std::string(key) + " " + number(v) + " m");
    }
    std::string line = "Shape: " + shape;
    if (!sizes.empty()) {
      line += ", ";
      for (std::size_t i = 0; i < sizes.size(); ++i) { if (i) line += ", "; line += sizes[i]; }
    }
    out.lines.push_back(line + ".");
  }
  for (Id c : w.componentsOf(entity, "material")) {
    const auto* name = w.component(c).props.get<std::string>("name");
    if (name && !name->empty()) out.lines.push_back("Material: " + *name + ".");
  }
  for (const auto& [key, value] : e.state.items()) {
    double v = 0.0;
    if (nexa::foundation::propertyNumber(value, v)) out.lines.push_back("Its " + key + " is " + number(v) + ".");
  }
  std::size_t motions = 0;
  for (const auto& [id, b] : w.behaviours()) {
    if (b.target != entity) continue;
    motions++;
    if (!b.enabled) { out.lines.push_back("It can move, but that is switched off at the moment."); continue; }
    out.lines.push_back("It moves over time: its " + b.state_var + " changes.");
  }
  (void)motions;
  std::size_t links = 0;
  for (const auto& [id, r] : w.relations()) { (void)id; if (r.from == entity || r.to == entity) links++; }
  if (links > 0) out.lines.push_back("It is connected to " + std::to_string(links) + (links == 1 ? " other part." : " other parts."));

  if (detail == Detail::Simple) return out;

  // Advanced descent, only when asked for. Identifiers, paths, exact numbers: what an engineer needs and nobody
  // else should be shown by default.
  out.lines.push_back("--- technical ---");
  out.lines.push_back("entity id " + std::to_string(entity) + ", kind " + e.category);
  if (origin) out.lines.push_back("origin " + std::string(nexa::world::name(origin->kind)) + " id " + origin->origin_id + " semantic " + origin->semantic_entity_id + " provider " + origin->provider_id + "/" + origin->provider_version
                                  + (origin->assumption_id.empty() ? "" : " assumption " + origin->assumption_id) + " confidence " + number(origin->confidence) + " revision " + std::to_string(origin->generation_revision));
  for (Id c : w.componentsOf(entity)) {
    const auto& comp = w.component(c);
    std::string line = "component " + std::to_string(c) + " type " + comp.type + ":";
    for (const auto& [key, value] : comp.props.items()) {
      double v = 0.0;
      if (nexa::foundation::propertyNumber(value, v)) line += " " + key + "=" + number(v);
      else if (const auto* s = std::get_if<std::string>(&value)) line += " " + key + "=" + *s;
    }
    out.lines.push_back(line);
  }
  for (const auto& [key, value] : e.state.items()) {
    double v = 0.0;
    if (nexa::foundation::propertyNumber(value, v)) out.lines.push_back("state." + key + " = " + number(v));
  }
  for (const auto& [id, b] : w.behaviours()) {
    if (b.target != entity) continue;
    std::string line = "behaviour " + std::to_string(id) + " " + nexa::world::behaviourTypeName(b.type) + " on " + b.state_var;
    for (const auto& [key, value] : b.params) line += " " + key + "=" + number(value);
    out.lines.push_back(line + (b.enabled ? "" : " (disabled)"));
  }
  for (const auto& [id, c] : w.constraints()) {
    if (c.entity_a != entity) continue;
    out.lines.push_back("limit " + std::to_string(id) + " " + nexa::world::constraintTypeName(c.type) + " on " + c.path_a);
  }
  for (const auto& [id, d] : w.dependencies()) {
    if (d.dependent_entity == entity)
      out.lines.push_back("rule " + std::to_string(id) + ": " + d.dependent_path + " follows " + d.source_path +
                          " (factor " + number(d.factor) + ", offset " + number(d.offset) + ")");
  }
  return out;
}

// ---------------------------------------------------------------- edit history

struct HistoryEntry {
  std::string said;                       // what the person asked for, in their words
  std::vector<std::string> explanation;   // what the system said it would do
  std::uint64_t transaction = 0;          // 0 for instructions that only changed the view
  bool changed_the_world = false;
  bool undone = false;
  // Said and refused: kept in order, never shown as something asked for and done (2026-10-02: the owner's parts drawer
  // listed "make the wall biger" and "make the walls bigger" twice under "What you asked for", beside Take back)
  bool refused = false;
};

// The conversation, in order, with a cursor so undo and redo move through it the way the world does.
class EditHistory {
 public:
  void record(std::string said, std::vector<std::string> explanation, std::uint64_t transaction, bool changedWorld, bool refused = false) {
    entries_.resize(cursor_);            // a new instruction after undoing discards what was undone
    entries_.push_back({std::move(said), std::move(explanation), transaction, changedWorld, false, refused});
    cursor_ = entries_.size();
  }
  bool markUndone() {
    for (std::size_t i = cursor_; i > 0; --i) {
      if (!entries_[i - 1].changed_the_world) continue;
      entries_[i - 1].undone = true;
      cursor_ = i - 1;
      return true;
    }
    return false;
  }
  bool markRedone() {
    for (std::size_t i = cursor_; i < entries_.size(); ++i) {
      if (!entries_[i].changed_the_world) continue;
      entries_[i].undone = false;
      cursor_ = i + 1;
      return true;
    }
    return false;
  }
  const std::vector<HistoryEntry>& entries() const { return entries_; }
  std::size_t cursor() const { return cursor_; }
  std::size_t size() const { return entries_.size(); }
  // Every instruction in order, the undone ones marked as such.
  std::vector<std::string> asLines() const {
    std::vector<std::string> out;
    for (const auto& e : entries_) out.push_back(std::string(e.undone ? "(undone) " : "") + e.said);
    return out;
  }
  // What a person asked for and got, in order, the undone ones marked: a refused sentence is the conversation's to show,
  // with its reason - never a list of what was asked for and done.
  std::vector<std::string> doneLines() const {
    std::vector<std::string> out;
    for (const auto& e : entries_) if (!e.refused) out.push_back(std::string(e.undone ? "(undone) " : "") + e.said);
    return out;
  }

 private:
  std::vector<HistoryEntry> entries_;
  std::size_t cursor_ = 0;
};

// ---------------------------------------------------------------- progress

struct CreationProgress {
  std::string stage;               // what is being done now, in ordinary words
  std::size_t stages_done = 0, stages_total = 0;
  std::size_t parts_so_far = 0;
  std::size_t work_pending = 0;    // background jobs and projection work still to come
  bool finished = false;
  double fraction() const { return stages_total ? static_cast<double>(stages_done) / static_cast<double>(stages_total) : 0.0; }
  std::string line() const {
    if (finished) return "Finished: " + std::to_string(parts_so_far) + " parts.";
    return "Building " + stage + ": " + std::to_string(stages_done) + " of " + std::to_string(stages_total) +
           " steps, " + std::to_string(parts_so_far) + " parts so far.";
  }
};

}  // namespace nexa::interaction
