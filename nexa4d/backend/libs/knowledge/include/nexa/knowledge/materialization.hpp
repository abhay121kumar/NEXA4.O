// nexa::knowledge — what a named system turned out to be, and the one tree the rest of NEXA walks.
//
// WHAT THIS IS FOR (N7A.1, three 7B runs of the frozen home, 2026-09-13; corrected 2026-09-18). Pass A1 asks for the
// thing and "the three to five groupings an engineer names before listing parts". All three runs answered:
//
//     Foundation, Structural Frame, Roof, Walls, Floors
//
// and then, asked for parts, put only `siding` - a surface - under Walls. The understanding ended with no wall in it.
//
// A correction to the original account, because it was wrong and is quoted elsewhere: pass A2's rule "a system is never
// a part" did NOT block this. The same answers name *Foundation* as a part under the *Foundation* system, so the model
// plainly did not follow that rule. It simply chose the materials a builder orders (siding, joists, trusses) over the
// parts a person names. Nothing was lost to a rule; the wall was never proposed. Showing the model candidates is what
// fixed that, not this file.
//
// What remains true, and is what this file is for: naming "Walls" as a system and putting only a covering under it is a
// GAP, and a gap worth naming rather than passing over in silence.
//
// The repair is not a vocabulary of building words, and not a change to what the model is asked. It is this: a system
// may denote a PHYSICAL AGGREGATE - a thing with extent that is made of parts - and when it does, whether the thing
// itself is present is a question NEXA can answer from the answer's own shape. Three states, in graph.hpp:
//
//     NotPhysical      a functional grouping ("Structural Frame"). It organises parts; it is not a thing
//     Materialized     a physical aggregate whose parts include the thing itself ("Roof" -> roof_trusses)
//     Unmaterialized   a physical aggregate with nothing under it that IS the thing ("Walls" -> only siding)
//
// Every rule below is generic. None names a building, a wall or a house. Two of them are the useful ones:
//
//   * A part that answers to the system's own name makes the aggregate real. The 7B wrote `foundation_2` under the
//     `foundation` system - working around the contract by adding a digit. That is the model telling us the system was
//     a thing all along.
//   * A system whose parts are ALL surfaces is unmaterialized. A surface is a covering *of* something; if nothing
//     under the system is the thing being covered, the thing is missing. On the three 7B runs this fires exactly once
//     each, on Walls, and on nothing else.
//
// Classification never invents a part and never changes one. It records what is there and names what is absent, so the
// grounded-completion stage has a slot to fill and a person can read why.
#pragma once

#include <set>
#include <string>
#include <vector>

#include "nexa/knowledge/graph.hpp"

namespace nexa::knowledge {

/** The unified tree: one node kind for the thing, its aggregates, its groupings and its parts. */
enum class NodeKind { Subject, System, Assembly, Part };
inline const char* name(NodeKind k) {
  switch (k) { case NodeKind::Subject: return "subject"; case NodeKind::System: return "system"; case NodeKind::Assembly: return "assembly"; default: return "part"; }
}

struct PhysicalNode {
  std::string id, name, parent;
  NodeKind kind = NodeKind::Part;
  PartRole role = PartRole::Unknown;
  Materialization materialization = Materialization::Materialized;
  Provenance provenance = Provenance::ModelInferred;
  std::string note;
};

namespace materialization_detail {

inline std::string lower(std::string s) { for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }
inline std::vector<std::string> wordsOf(const std::string& s) {
  std::vector<std::string> out; std::string cur;
  for (unsigned char c : s) { if (std::isalpha(c)) cur += static_cast<char>(std::tolower(c)); else { if (!cur.empty()) out.push_back(cur); cur.clear(); } }
  if (!cur.empty()) out.push_back(cur);
  return out;
}
inline bool sameWord(const std::string& a, const std::string& b) { return a == b || a + "s" == b || a == b + "s" || a + "es" == b || a == b + "es"; }
/** Does any word of `text` answer to any word of `nameOfSystem`? Digits are ignored, so foundation_2 answers to Foundation. */
inline bool answersTo(const std::string& text, const std::string& systemName) {
  const auto have = wordsOf(text), want = wordsOf(systemName);
  for (const auto& w : want) { if (w.size() < 3) continue; for (const auto& h : have) if (sameWord(w, h)) return true; }
  return false;
}

}  // namespace materialization_detail

/**
 * Decides, for every system, whether it names a physical aggregate and whether that aggregate is present.
 *
 * `candidates` are component names a licensed source proposes for this kind of thing (N7A.2R: candidates, never
 * requirements). They are evidence that a word names a thing rather than a function, and nothing more. Pass an empty
 * vector when no store is configured; the rules that matter do not depend on it.
 *
 * The graph is changed only in each system's `materialization`, `note` and `materialised_by`. No part is added,
 * removed or renamed.
 */
inline void classifySystems(PhysicalGraph& g, const std::vector<std::string>& candidates = {}) {
  namespace md = materialization_detail;
  for (auto& s : g.systems) {
    s.materialised_by.clear();
    std::vector<const PhysicalPart*> under;
    for (const auto& p : g.parts) if (p.system == s.id) under.push_back(&p);

    // (1) does the system NAME a thing? Any of: a part answers to its name; the request names it; a source proposes it
    std::string namedBecause;
    for (const auto* p : under) if (md::answersTo(p->name + " " + p->id, s.name)) { namedBecause = "'" + p->name + "' answers to its own name"; break; }
    if (namedBecause.empty())
      for (const auto& p : g.parts) if (md::answersTo(p.name + " " + p.id, s.name)) { namedBecause = "'" + p.name + "' elsewhere in the answer answers to its name"; break; }
    if (namedBecause.empty() && md::answersTo(g.requested_subject + " " + g.source_prompt, s.name))
      namedBecause = "the request names it";
    if (namedBecause.empty())
      for (const auto& c : candidates) if (md::answersTo(c, s.name)) { namedBecause = "a licensed source proposes '" + c + "' as a component of this kind of thing"; break; }

    // (2) is the thing itself present under it?
    for (const auto* p : under) if (md::answersTo(p->name + " " + p->id, s.name)) s.materialised_by.push_back(p->id);
    bool allSurface = !under.empty();
    for (const auto* p : under) if (p->role != PartRole::Surface) allSurface = false;

    if (under.empty()) {
      s.materialization = Materialization::Unmaterialized;
      s.note = namedBecause.empty() ? "no part is listed under it, so it is a grouping of nothing"
                                    : "no part is listed under it, and " + namedBecause;
    } else if (allSurface) {
      // the generic finding: a surface covers something, and the something is not here
      std::string surfaces; for (const auto* p : under) surfaces += (surfaces.empty() ? "" : ", ") + ("'" + p->name + "'");
      s.materialization = Materialization::Unmaterialized;
      s.note = "every part under it is a surface (" + surfaces + "), and a surface covers something; nothing under it is the thing it covers";
    } else if (!s.materialised_by.empty()) {
      s.materialization = Materialization::Materialized;
      s.note = namedBecause;
    } else if (!namedBecause.empty()) {
      s.materialization = Materialization::Materialized;
      s.note = namedBecause;
    } else {
      s.materialization = Materialization::NotPhysical;
      s.note = "nothing in the answer treats it as a thing; it groups parts";
    }
  }
}

/** The systems that name a thing NEXA has not got, in the order they were given. Each is a slot for completion. */
inline std::vector<const PhysicalSystem*> unmaterializedSystems(const PhysicalGraph& g) {
  std::vector<const PhysicalSystem*> out;
  for (const auto& s : g.systems) if (s.materialization == Materialization::Unmaterialized) out.push_back(&s);
  return out;
}

/**
 * One tree over the whole understanding: the subject, then each system (a grouping stays a `System`, an aggregate
 * becomes an `Assembly`), then the parts under their parent part or their system. Nothing downstream has to know that
 * systems and parts are two vectors, and an unmaterialized aggregate is visible as a node rather than as an absence.
 */
inline std::vector<PhysicalNode> nodesOf(const PhysicalGraph& g) {
  std::vector<PhysicalNode> out;
  const std::string subjectId = "@subject";
  { PhysicalNode n; n.id = subjectId; n.name = g.subject.empty() ? g.requested_subject : g.subject; n.kind = NodeKind::Subject;
    n.provenance = g.requested_subject.empty() ? Provenance::ModelInferred : Provenance::UserStated; out.push_back(n); }
  for (const auto& s : g.systems) {
    PhysicalNode n; n.id = s.id; n.name = s.name; n.parent = subjectId; n.note = s.note;
    n.kind = s.materialization == Materialization::NotPhysical ? NodeKind::System : NodeKind::Assembly;
    n.materialization = s.materialization;
    out.push_back(n);
  }
  for (const auto& p : g.parts) {
    PhysicalNode n; n.id = p.id; n.name = p.name; n.kind = NodeKind::Part; n.role = p.role; n.provenance = p.provenance;
    n.parent = !p.parent.empty() ? p.parent : (!p.system.empty() ? p.system : subjectId);
    out.push_back(n);
  }
  return out;
}

}  // namespace nexa::knowledge
