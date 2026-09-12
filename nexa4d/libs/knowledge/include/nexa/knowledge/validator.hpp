// nexa::knowledge — the semantic validator.
//
// A document can pass its JSON schema and still be nonsense: a relation between parts that do not exist, a part that
// is its own grandparent, a bore of minus forty millimetres, a crankshaft that "rotates about" a rod which itself
// slides. The schema catches the shape; this catches what can be checked about the meaning - and says exactly which
// things it checked.
//
// There is no ladder and no single word for the result. There used to be: a graph was "physically plausible" once its
// sizes were finite, positive and shorter than a kilometre, which proved nothing of the kind, and the owner said so.
// Now the result is an Assessment: seven independent dimensions, each PASS, PASS_AFTER_DROPPING_DATA or FAIL, plus
// a generation status that is CONCEPT_ONLY until geometry exists. Nothing here can prove a thing is physically
// possible, so nothing here claims it.
//
//   schema_integrity          the adapter parsed the document against its contract (set by the caller)
//   reference_integrity       every id named exists; PASS_AFTER_DROPPING_DATA when references had to be removed
//   hierarchy_integrity       parents form a tree, and a thing of several parts has some nesting at all
//   structural_self_consistency  systems are not listed as parts, no system or group is empty, nothing is left isolated
//   requested_content_coverage   the subject is the one asked for, every component the sentence names is present,
//                                a thing asked to operate has behaviour
//   external_knowledge_coverage  every component a licensed source lists for this kind of thing is present;
//                                NOT_CHECKED when no source supplied claims - never PASS from the graph alone
//   physical_system_completeness never set here: only the frozen evaluator, with expectations the model never
//                                sees, may say the decomposition is complete
//   relationship_consistency  relations do not contradict each other or the motion the parts are given
//   dimension_bounds          numbers are finite, positive, honest about provenance and within the world's bounds
//   capability_coverage       every operation the thing needs is one NEXA has right now
//
// Each diagnostic names its rule, its place, its dimension and whether a repair round could act on it. Nothing is
// renamed or invented on the way through: a dangling reference is reported as dangling and left dangling, because
// the only thing worse than a model that guesses is a validator that guesses for it.
#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "nexa/knowledge/graph.hpp"

namespace nexa::knowledge {

enum class Outcome { NotChecked, Pass, PassAfterDroppingData, Fail };
inline const char* name(Outcome o) {
  switch (o) {
    case Outcome::Pass: return "PASS";
    case Outcome::PassAfterDroppingData: return "PASS_AFTER_DROPPING_DATA";
    case Outcome::Fail: return "FAIL";
    default: return "NOT_CHECKED";
  }
}
inline std::optional<Outcome> outcomeFrom(const std::string& s) {
  if (s == "PASS") return Outcome::Pass;
  if (s == "PASS_AFTER_DROPPING_DATA") return Outcome::PassAfterDroppingData;
  if (s == "FAIL") return Outcome::Fail;
  if (s == "NOT_CHECKED") return Outcome::NotChecked;
  return std::nullopt;
}

// Ten dimensions, each naming exactly what it checks. The last three are never awarded by this validator from the
// graph alone: external_knowledge_coverage needs a licensed source's claims (NOT_CHECKED without one),
// physical_system_completeness is judged only by the frozen evaluator against expectations the model never sees
// (always NOT_CHECKED here), and capability_coverage is a fact about NEXA, not about the answer.
enum class Dimension { SchemaIntegrity, ReferenceIntegrity, HierarchyIntegrity, StructuralSelfConsistency, RequestedContentCoverage,
                       RelationshipConsistency, DimensionBounds, ExternalKnowledgeCoverage, PhysicalSystemCompleteness, CapabilityCoverage };
constexpr int kDimensions = 10;
inline const char* name(Dimension d) {
  switch (d) {
    case Dimension::SchemaIntegrity: return "schema_integrity";
    case Dimension::ReferenceIntegrity: return "reference_integrity";
    case Dimension::HierarchyIntegrity: return "hierarchy_integrity";
    case Dimension::StructuralSelfConsistency: return "structural_self_consistency";
    case Dimension::RequestedContentCoverage: return "requested_content_coverage";
    case Dimension::RelationshipConsistency: return "relationship_consistency";
    case Dimension::DimensionBounds: return "dimension_bounds";
    case Dimension::ExternalKnowledgeCoverage: return "external_knowledge_coverage";
    case Dimension::PhysicalSystemCompleteness: return "physical_system_completeness";
    default: return "capability_coverage";
  }
}
inline std::optional<Dimension> dimensionFrom(const std::string& s) {
  for (int i = 0; i < kDimensions; ++i) if (s == name(static_cast<Dimension>(i))) return static_cast<Dimension>(i);
  return std::nullopt;
}

enum class Generation { ConceptOnly, GeometryBuilt };
inline const char* name(Generation g) { return g == Generation::GeometryBuilt ? "GEOMETRY_BUILT" : "CONCEPT_ONLY"; }

struct Diagnostic {
  std::string code;       // stable, machine-readable: DUPLICATE_ID, MISSING_PARENT, KINEMATIC_CONFLICT, ...
  std::string where;      // the id, the relation as from|type|to, or the field it is about
  std::string detail;     // a sentence a person can read
  Dimension dimension = Dimension::ReferenceIntegrity;
  bool repairable = true; // a fault the model can be asked to correct; false for what only a better answer fixes
};

/** The result. Seven independent facts, never summed into one word. */
struct Assessment {
  Outcome outcome[kDimensions] = {};   // NotChecked is the first enumerator, so every dimension starts unchecked
  Generation generation_status = Generation::ConceptOnly;
  bool degraded = false;    // invalid information was removed before this assessment; see the validated graph's record

  Outcome& of(Dimension d) { return outcome[static_cast<int>(d)]; }
  Outcome of(Dimension d) const { return outcome[static_cast<int>(d)]; }

  /** True only when every checked dimension is PASS outright. PASS_AFTER_DROPPING_DATA is not PASS. */
  bool allPass() const {
    for (int i = 0; i < kDimensions; ++i) if (outcome[i] != Outcome::Pass && outcome[i] != Outcome::NotChecked) return false;
    return !degraded;
  }
  std::vector<std::string> failing() const {
    std::vector<std::string> out;
    for (int i = 0; i < kDimensions; ++i) if (outcome[i] == Outcome::Fail) out.push_back(name(static_cast<Dimension>(i)));
    return out;
  }
  /** "reference_integrity PASS_AFTER_DROPPING_DATA, hierarchy_integrity FAIL, ..., generation CONCEPT_ONLY" */
  std::string summary() const {
    std::string s;
    for (int i = 0; i < kDimensions; ++i) { if (i) s += ", "; s += name(static_cast<Dimension>(i)); s += ' '; s += name(outcome[i]); }
    s += std::string(", generation ") + name(generation_status);
    if (degraded) s += ", degraded";
    return s;
  }
  Json toJson() const {
    Json j = Json::object();
    for (int i = 0; i < kDimensions; ++i) j[name(static_cast<Dimension>(i))] = name(outcome[i]);
    j["generation_status"] = name(generation_status);
    j["degraded"] = degraded;
    return j;
  }
  static Assessment fromJson(const Json& j) {
    Assessment a;
    if (!j.is_object()) return a;
    for (int i = 0; i < kDimensions; ++i) {
      const char* k = name(static_cast<Dimension>(i));
      if (j.contains(k) && j.at(k).is_string()) if (auto o = outcomeFrom(j.at(k).get<std::string>())) a.outcome[i] = *o;
    }
    // files saved before 2026-09-12 evening carried one 'knowledge_completeness' for what is now two dimensions
    if (j.contains("knowledge_completeness") && !j.contains("structural_self_consistency") && j.at("knowledge_completeness").is_string())
      if (auto o = outcomeFrom(j.at("knowledge_completeness").get<std::string>())) { a.of(Dimension::StructuralSelfConsistency) = *o; a.of(Dimension::RequestedContentCoverage) = *o; }
    if (j.value("generation_status", std::string{}) == "GEOMETRY_BUILT") a.generation_status = Generation::GeometryBuilt;
    a.degraded = j.value("degraded", false);
    return a;
  }
};

struct ValidatedPhysicalGraph {
  PhysicalGraph graph;
  Assessment assessment;
  std::vector<Diagnostic> diagnostics;            // on the graph as it stands
  std::vector<Diagnostic> original_diagnostics;   // on the model's answer before anything was dropped; empty if nothing was
  std::vector<std::string> removed_information;   // what was dropped, in plain words; empty if nothing was
  std::vector<std::string> unsupported_capabilities;

  /** No reference fault a repair could act on remains. This is the question the repair loop asks; it is not a verdict. */
  bool referencesResolve() const { return std::none_of(diagnostics.begin(), diagnostics.end(), [](const Diagnostic& d) { return d.repairable; }); }
  std::vector<const Diagnostic*> repairable() const {
    std::vector<const Diagnostic*> out;
    for (const auto& d : diagnostics) if (d.repairable) out.push_back(&d);
    return out;
  }
  /**
   * Records that invalid information was removed before this graph was assessed. A graph that had to lose data can
   * never read like one that was right the first time: reference_integrity becomes PASS_AFTER_DROPPING_DATA, the
   * original findings and the removed information are kept, and `degraded` is set for good.
   */
  void markDegraded(const std::vector<Diagnostic>& original, const std::vector<std::string>& removed) {
    assessment.degraded = true;
    original_diagnostics.insert(original_diagnostics.end(), original.begin(), original.end());
    removed_information.insert(removed_information.end(), removed.begin(), removed.end());
    if (assessment.of(Dimension::ReferenceIntegrity) == Outcome::Pass) assessment.of(Dimension::ReferenceIntegrity) = Outcome::PassAfterDroppingData;
  }
};

/** What the person asked for, so the validator can tell whether the model answered that question. */
struct Expectations {
  std::string requested_subject;   // the noun phrase from the sentence, for the message: "single-cylinder four-stroke engine"
  std::string requested_head;      // its singular head noun: "engine"; empty means the subject is not checked
  std::vector<std::string> named_components;   // components the sentence itself names; each must appear as a part
  std::vector<std::string> external_components; // components a licensed source lists for this kind of thing; empty = no source
  bool operates = false;           // the sentence asks to see the thing work, so behaviour is expected once asked for
};

struct Limits {
  std::size_t max_parts = 200, max_relations = 400, max_depth = 12;
  std::size_t min_parts_for_hierarchy = 4;   // fewer parts than this may honestly all hang off the thing itself
  double max_length_m = 1000.0;      // nothing a person asks NEXA to make is longer than a kilometre
  double max_mass_kg = 1.0e6;
};

namespace detail {
inline std::string lower(std::string s) { for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }
inline std::vector<std::string> wordsOf(const std::string& s) {
  std::vector<std::string> out; std::string cur;
  for (char c : lower(s)) { if (std::isalnum(static_cast<unsigned char>(c))) cur += c; else if (!cur.empty()) { out.push_back(cur); cur.clear(); } }
  if (!cur.empty()) out.push_back(cur);
  return out;
}
inline bool endsWith(const std::string& s, const char* suffix) { const std::string x(suffix); return s.size() >= x.size() && s.compare(s.size() - x.size(), x.size(), x) == 0; }
/** "engine" is in "Single-cylinder four-stroke engines"; "cycle" is not in "engine". Plurals are tolerated, substrings are not. */
inline bool namesTheHead(const std::string& subject, const std::string& head) {
  const std::string h = lower(head);
  for (const auto& w : wordsOf(subject))
    if (w == h || w == h + "s" || w == h + "es" || w + "s" == h || w + "es" == h) return true;
  return false;
}
inline std::string relationWhere(const PhysicalRelation& r) { return r.from + "|" + name(r.type) + "|" + r.to; }
inline bool sameWord(const std::string& a, const std::string& b) {
  return a == b || a + "s" == b || b + "s" == a || a + "es" == b || b + "es" == a;
}
/** Does the part answer to the phrase? Every word of the phrase is among the part's name or id words, plural-tolerant. */
inline bool answersTo(const PhysicalPart& p, const std::string& phrase) {
  const std::vector<std::string> have = wordsOf(p.name + " " + p.id);
  for (const auto& w : wordsOf(phrase))
    if (std::none_of(have.begin(), have.end(), [&](const std::string& h) { return sameWord(w, h); })) return false;
  return true;
}
}  // namespace detail

class Validator {
 public:
  explicit Validator(std::vector<std::string> available_capabilities = {}, Limits limits = {})
      : capabilities_(std::move(available_capabilities)), limits_(limits) {}

  /** `schema_valid` is what the adapter established before handing the graph over. Nothing here re-parses JSON. */
  ValidatedPhysicalGraph validate(PhysicalGraph graph, bool schema_valid = true, const Expectations& expect = {}) const {
    using D = Dimension;
    ValidatedPhysicalGraph out;
    out.graph = std::move(graph);
    const PhysicalGraph& g = out.graph;
    auto& d = out.diagnostics;
    auto add = [&](const char* code, const std::string& where, const std::string& detail, Dimension dim, bool repairable) {
      d.push_back({code, where, detail, dim, repairable});
    };

    if (!schema_valid) {
      add("SCHEMA_INVALID", "document", "the document did not match its contract", D::SchemaIntegrity, false);
      out.assessment.of(D::SchemaIntegrity) = Outcome::Fail;
      return out;
    }
    out.assessment.of(D::SchemaIntegrity) = Outcome::Pass;

    // ---- identity and membership: reference_integrity
    std::set<std::string> ids;
    for (const auto& p : g.parts) {
      if (p.id.empty()) add("EMPTY_ID", p.name, "a part has no id", D::ReferenceIntegrity, false);
      else if (!ids.insert(p.id).second) add("DUPLICATE_ID", p.id, "two parts share the id '" + p.id + "'", D::ReferenceIntegrity, true);
      if (p.name.empty()) add("EMPTY_NAME", p.id, "part '" + p.id + "' has no name a person could read", D::ReferenceIntegrity, false);
      if (p.count < 1) add("NON_POSITIVE_COUNT", p.id, "part '" + p.id + "' has a count of " + std::to_string(p.count), D::DimensionBounds, true);
    }
    std::set<std::string> systems;
    for (const auto& s : g.systems) {
      if (s.id.empty()) add("EMPTY_ID", s.name, "a system has no id", D::ReferenceIntegrity, false);
      else if (!systems.insert(s.id).second) add("DUPLICATE_ID", s.id, "two systems share the id '" + s.id + "'", D::ReferenceIntegrity, true);
      if (ids.count(s.id)) add("DUPLICATE_ID", s.id, "'" + s.id + "' is both a system and a part", D::ReferenceIntegrity, true);
    }
    if (g.parts.size() > limits_.max_parts) add("GRAPH_TOO_LARGE", "parts", std::to_string(g.parts.size()) + " parts is more than NEXA will take", D::ReferenceIntegrity, false);
    if (g.relationships.size() > limits_.max_relations) add("GRAPH_TOO_LARGE", "relationships", "too many relationships", D::ReferenceIntegrity, false);

    for (const auto& p : g.parts) {
      if (g.has(Pass::Outline) && !p.system.empty() && !systems.count(p.system))
        add("MISSING_SYSTEM", p.id, "part '" + p.id + "' belongs to system '" + p.system + "', which does not exist", D::ReferenceIntegrity, true);
      if (p.parent == p.id) add("SELF_PARENT", p.id, "part '" + p.id + "' is its own parent", D::HierarchyIntegrity, true);
      else if (!p.parent.empty() && systems.count(p.parent))
        add("PARENT_IS_A_SYSTEM", p.id, "part '" + p.id + "' has parent '" + p.parent + "', which is a system, not a part", D::ReferenceIntegrity, true);
      else if (!p.parent.empty() && !ids.count(p.parent))
        add("MISSING_PARENT", p.id, "part '" + p.id + "' has parent '" + p.parent + "', which does not exist", D::ReferenceIntegrity, true);
    }

    // ---- hierarchy_integrity: a tree, and some nesting at all once the structure pass has spoken
    for (const auto& p : g.parts) {
      std::set<std::string> seen;
      std::string at = p.id; std::size_t depth = 0; bool looped = false;
      while (!at.empty()) {
        if (!seen.insert(at).second) { looped = true; break; }
        const PhysicalPart* up = g.part(at);
        if (!up) break;                                  // parent missing or a system: reported above
        at = up->parent; ++depth;
        if (depth > limits_.max_depth) break;
      }
      if (looped) add("HIERARCHY_CYCLE", p.id, "following parents from '" + p.id + "' goes round in a circle", D::HierarchyIntegrity, true);
      else if (depth > limits_.max_depth) add("GRAPH_TOO_DEEP", p.id, "part '" + p.id + "' is nested more than " + std::to_string(limits_.max_depth) + " deep", D::HierarchyIntegrity, false);
    }
    if (g.has(Pass::Hierarchy) && g.parts.size() >= limits_.min_parts_for_hierarchy) {
      const bool anyNesting = std::any_of(g.parts.begin(), g.parts.end(), [&](const PhysicalPart& p) { return !p.parent.empty() && g.part(p.parent) != nullptr; });
      if (!anyNesting) add("NO_PART_HIERARCHY", "parts", std::to_string(g.parts.size()) + " parts and none is mounted in or on another: there is no hierarchy", D::HierarchyIntegrity, true);
    }

    // ---- requested_content_coverage and structural_self_consistency: did the model answer the question asked, and is the answer a decomposition
    if (g.has(Pass::Systems) || g.has(Pass::Outline)) {
      if (!expect.requested_head.empty() && !detail::namesTheHead(g.subject, expect.requested_head))
        add("SUBJECT_DRIFT", "subject", "the request is about '" + expect.requested_subject + "'; the answer's subject '" + g.subject + "' is about something else",
            D::RequestedContentCoverage, true);
    }
    if (g.has(Pass::Outline)) {
      // what a licensed source lists for this kind of thing; absent from the answer, it is recorded, never repaired blind
      for (const auto& phrase : expect.external_components)
        if (std::none_of(g.parts.begin(), g.parts.end(), [&](const PhysicalPart& p) { return detail::answersTo(p, phrase); }))
          add("EXTERNAL_PART_MISSING", phrase, "a licensed source lists '" + phrase + "' for this kind of thing; no part answers to it", D::ExternalKnowledgeCoverage, false);
      // what the sentence itself names is the person's own knowledge of the thing: an answer without it did not answer
      for (const auto& phrase : expect.named_components)
        if (std::none_of(g.parts.begin(), g.parts.end(), [&](const PhysicalPart& p) { return detail::answersTo(p, phrase); }))
          add("REQUESTED_PART_MISSING", phrase, "the request itself names '" + phrase + "'; no part answers to it", D::RequestedContentCoverage, true);
      for (const auto& p : g.parts) {
        const std::string n = detail::lower(p.name);
        if (n == "system" || detail::endsWith(n, " system"))
          add("SYSTEM_AS_PART", p.id, "'" + p.name + "' is a system listed as a part; a system groups parts and is not one", D::StructuralSelfConsistency, true);
      }
      for (const auto& s : g.systems) {
        if (std::none_of(g.parts.begin(), g.parts.end(), [&](const PhysicalPart& p) { return p.system == s.id; }))
          add("SYSTEM_WITHOUT_PARTS", s.id, "system '" + s.name + "' has no parts", D::StructuralSelfConsistency, false);
      }
    }
    if (g.has(Pass::Hierarchy)) {
      for (const auto& p : g.parts) {
        const std::string n = detail::lower(p.name);
        const bool group = detail::endsWith(n, " assembly") || detail::endsWith(n, " mechanism") || detail::endsWith(n, " train") || detail::endsWith(n, " unit");
        const bool hasChild = std::any_of(g.parts.begin(), g.parts.end(), [&](const PhysicalPart& c) { return c.parent == p.id; });
        if (group && !hasChild) add("GROUP_WITHOUT_PARTS", p.id, "'" + p.name + "' names a group of parts but nothing is mounted in it", D::StructuralSelfConsistency, false);
      }
      if (g.has(Pass::Relationships) && !g.relationships.empty() && g.parts.size() >= limits_.min_parts_for_hierarchy) {
        std::vector<std::string> isolated;
        for (const auto& p : g.parts) {
          const bool touched = std::any_of(g.relationships.begin(), g.relationships.end(), [&](const PhysicalRelation& r) { return r.from == p.id || r.to == p.id; })
                            || (!p.parent.empty() && g.part(p.parent)) || std::any_of(g.parts.begin(), g.parts.end(), [&](const PhysicalPart& c) { return c.parent == p.id; });
          if (!touched) isolated.push_back(p.id);
        }
        if (!isolated.empty()) {
          // repairable: one relationships question for exactly these parts; `where` carries them for that question
          std::string list; for (const auto& i : isolated) { if (!list.empty()) list += ","; list += i; }
          add("ISOLATED_PARTS", "isolated|" + list, std::to_string(isolated.size()) + " of " + std::to_string(g.parts.size()) + " parts are connected to nothing: " + list, D::StructuralSelfConsistency, true);
        }
      }
    }
    if (expect.operates && g.has(Pass::Behaviour) && g.behaviours.empty())
      add("MISSING_BEHAVIOUR", "behaviours", "the request asks to see it operate and no part moves", D::RequestedContentCoverage, false);

    // ---- relationship_consistency
    std::map<std::pair<std::string, std::string>, std::set<RelationType>> pairs;
    for (const auto& r : g.relationships) {
      bool ends_ok = true;
      if (!ids.count(r.from)) { add("INVALID_RELATION_ENDPOINT", detail::relationWhere(r), "relationship names '" + r.from + "', which is not a part", D::ReferenceIntegrity, true); ends_ok = false; }
      if (!ids.count(r.to)) { add("INVALID_RELATION_ENDPOINT", detail::relationWhere(r), "relationship names '" + r.to + "', which is not a part", D::ReferenceIntegrity, true); ends_ok = false; }
      if (ends_ok && r.from == r.to) { add("SELF_RELATION", detail::relationWhere(r), "part '" + r.from + "' is related to itself", D::ReferenceIntegrity, true); ends_ok = false; }
      if (ends_ok) pairs[{r.from, r.to}].insert(r.type);
    }
    // A contains B and B contains A; A slides in B and B slides in A. Containment, sliding and support are one-way.
    for (const auto& [ends, types] : pairs) {
      auto reverse = pairs.find({ends.second, ends.first});
      if (reverse == pairs.end()) continue;
      for (RelationType t : {RelationType::Contains, RelationType::SlidesIn, RelationType::Supports})
        if (types.count(t) && reverse->second.count(t))
          add("CONTRADICTORY_RELATION", ends.first + "|" + name(t) + "|" + ends.second,
              std::string("'") + ends.first + "' and '" + ends.second + "' each " + name(t) + " the other", D::RelationshipConsistency, true);
    }
    if (g.has(Pass::Relationships)) {
      // A contains B, yet B says it is mounted somewhere else entirely.
      for (const auto& r : g.relationships) {
        if (r.type != RelationType::Contains || !ids.count(r.from) || !ids.count(r.to)) continue;
        const PhysicalPart* inner = g.part(r.to);
        if (!inner || inner->parent.empty() || !g.part(inner->parent)) continue;
        bool insideFrom = false; std::string at = inner->parent; std::set<std::string> seen;
        while (!at.empty() && seen.insert(at).second) { if (at == r.from) { insideFrom = true; break; } const PhysicalPart* up = g.part(at); if (!up) break; at = up->parent; }
        if (!insideFrom) add("NESTING_CONFLICT", detail::relationWhere(r), "'" + r.from + "' contains '" + r.to + "', but '" + r.to + "' is mounted in '" + inner->parent + "'", D::RelationshipConsistency, true);
      }
    }
    if (g.has(Pass::Behaviour)) {
      auto motionOf = [&](const std::string& id) -> std::optional<Motion> {
        for (const auto& b : g.behaviours) if (b.part == id && (b.kind == Motion::Rotate || b.kind == Motion::Translate || b.kind == Motion::OpenClose)) return b.kind;
        return std::nullopt;
      };
      for (const auto& r : g.relationships) {
        if (!ids.count(r.from) || !ids.count(r.to)) continue;
        // A rotates about B: B is the axis, and an axis that slides or swings is no axis.
        if (r.type == RelationType::RotatesAbout) {
          auto m = motionOf(r.to);
          if (m && *m != Motion::Rotate)
            add("KINEMATIC_CONFLICT", detail::relationWhere(r), "'" + r.from + "' rotates about '" + r.to + "', which itself " + (*m == Motion::Translate ? "slides" : "opens and closes") + "; an axis does not", D::RelationshipConsistency, true);
        }
        // A supports B: a support that moves while the thing it holds stays still holds nothing.
        if (r.type == RelationType::Supports) {
          auto ms = motionOf(r.from); auto mb = motionOf(r.to);
          if (ms && !mb) add("MOVING_SUPPORT", detail::relationWhere(r), "'" + r.from + "' supports '" + r.to + "' yet moves while '" + r.to + "' does not", D::RelationshipConsistency, true);
        }
      }
    }

    // ---- dimension_bounds: numbers, and honesty about where they came from
    for (const auto& dim : g.dimensions) {
      if (!ids.count(dim.part)) add("DIMENSION_UNKNOWN_PART", dim.part, "a size is given for '" + dim.part + "', which is not a part", D::ReferenceIntegrity, true);
      if (dim.provenance == Provenance::UserStated || dim.provenance == Provenance::RetrievedReference)
        add("ESTIMATE_PRESENTED_AS_FACT", dim.part, "a size of '" + dim.part + "' claims to be " + name(dim.provenance) + ", which a model cannot know", D::DimensionBounds, true);
      if (!std::isfinite(dim.value)) add("NON_FINITE_VALUE", dim.part, "a size of '" + dim.part + "' is not a number", D::DimensionBounds, true);
      else if (dim.measure != Measure::Angle && dim.value <= 0.0) add("NEGATIVE_DIMENSION", dim.part, "the " + std::string(name(dim.measure)) + " of '" + dim.part + "' is not positive", D::DimensionBounds, true);
      else if (dim.measure == Measure::Mass && dim.si() > limits_.max_mass_kg) add("IMPLAUSIBLE_MAGNITUDE", dim.part, "'" + dim.part + "' would weigh more than a thousand tonnes", D::DimensionBounds, true);
      else if (dim.measure != Measure::Mass && dim.measure != Measure::Angle && dim.si() > limits_.max_length_m) add("IMPLAUSIBLE_MAGNITUDE", dim.part, "'" + dim.part + "' would be longer than a kilometre", D::DimensionBounds, true);
    }
    for (const auto& b : g.behaviours) {
      if (!ids.count(b.part)) add("BEHAVIOUR_UNKNOWN_PART", b.part, "a behaviour is given to '" + b.part + "', which is not a part", D::ReferenceIntegrity, true);
      if (!b.driven_by.empty() && !ids.count(b.driven_by)) add("BEHAVIOUR_UNKNOWN_PART", b.part, "the behaviour of '" + b.part + "' is driven by '" + b.driven_by + "', which is not a part", D::ReferenceIntegrity, true);
      if (b.period_s && (!std::isfinite(*b.period_s) || *b.period_s <= 0.0)) add("NON_POSITIVE_PERIOD", b.part, "the period of '" + b.part + "' is not a positive number", D::DimensionBounds, true);
      if (b.phase_fraction && (*b.phase_fraction < 0.0 || *b.phase_fraction > 1.0)) add("PHASE_OUT_OF_RANGE", b.part, "the phase of '" + b.part + "' is outside 0..1", D::DimensionBounds, true);
      if (b.amount && !std::isfinite(*b.amount)) add("NON_FINITE_VALUE", b.part, "the amount of motion of '" + b.part + "' is not a number", D::DimensionBounds, true);
    }
    if (g.cycle) {
      if (!std::isfinite(g.cycle->duration_s) || g.cycle->duration_s <= 0.0) add("NON_POSITIVE_PERIOD", "cycle", "the cycle has no positive duration", D::DimensionBounds, true);
      double last = -1.0;
      for (const auto& s : g.cycle->stages) {
        if (s.at_fraction < 0.0 || s.at_fraction > 1.0) add("CYCLE_STAGE_ORDER", s.name, "stage '" + s.name + "' is outside the cycle", D::DimensionBounds, true);
        else if (s.at_fraction < last) add("CYCLE_STAGE_ORDER", s.name, "stage '" + s.name + "' comes before the stage listed ahead of it", D::DimensionBounds, true);
        last = std::max(last, s.at_fraction);
      }
    }

    // ---- roles that imply a relation: an opening is an opening in something
    if (g.has(Pass::Dimensions) && g.has(Pass::Relationships)) {
      std::vector<std::string> unhosted;
      for (const auto& p : g.parts) {
        if (p.role != PartRole::Opening) continue;
        const bool hosted = std::any_of(g.relationships.begin(), g.relationships.end(), [&](const PhysicalRelation& r) {
                              return (r.from == p.id && (r.type == RelationType::OpensThrough || r.type == RelationType::AttachedTo)) || (r.to == p.id && r.type == RelationType::Contains); })
                            || (!p.parent.empty() && g.part(p.parent));
        if (!hosted) unhosted.push_back(p.id);
      }
      if (!unhosted.empty()) {
        std::string list; for (const auto& i : unhosted) { if (!list.empty()) list += ","; list += i; }
        add("OPENING_WITHOUT_HOST", "isolated|" + list, std::to_string(unhosted.size()) + " opening(s) pass through nothing: " + list, D::RelationshipConsistency, true);
      }
    }

    // ---- capability_coverage: what NEXA can actually do right now
    for (const auto& need : g.required_capabilities)
      if (std::find(capabilities_.begin(), capabilities_.end(), need) == capabilities_.end()) {
        out.unsupported_capabilities.push_back(need);
        add("UNSUPPORTED_CAPABILITY", need, "building this needs '" + need + "', which NEXA cannot do yet", D::CapabilityCoverage, false);
      }

    // ---- the outcomes: a dimension is FAIL if anything was found against it, PASS if it was checked and clean,
    //      NOT_CHECKED if the pass that would let it be checked has not landed.
    auto settle = [&](Dimension dim, bool checked) {
      if (!checked) { out.assessment.of(dim) = Outcome::NotChecked; return; }
      const bool anyFault = std::any_of(d.begin(), d.end(), [&](const Diagnostic& x) { return x.dimension == dim; });
      out.assessment.of(dim) = anyFault ? Outcome::Fail : Outcome::Pass;
    };
    settle(D::ReferenceIntegrity, true);
    settle(D::HierarchyIntegrity, g.has(Pass::Hierarchy));
    settle(D::StructuralSelfConsistency, g.has(Pass::Outline));
    settle(D::RequestedContentCoverage, g.has(Pass::Systems) || g.has(Pass::Outline));
    settle(D::ExternalKnowledgeCoverage, g.has(Pass::Outline) && !expect.external_components.empty());
    // physical_system_completeness stays NOT_CHECKED: nothing in the graph can prove the decomposition is complete
    settle(D::RelationshipConsistency, g.has(Pass::Relationships));
    // sizes are optional: once the structure is complete, "no number is out of bounds" is a true PASS even with no sizes
    settle(D::DimensionBounds, g.hasStructure());
    settle(D::CapabilityCoverage, g.has(Pass::Relationships));
    out.assessment.generation_status = Generation::ConceptOnly;   // nothing here builds anything
    return out;
  }

 private:
  std::vector<std::string> capabilities_;
  Limits limits_;
};

}  // namespace nexa::knowledge
