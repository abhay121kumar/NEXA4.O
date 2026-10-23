// nexa::application — open questions: what NEXA asks the person when it cannot settle something itself.
//
// Board cell C1-W3-BE; the contract is docs/specifications/OPEN-QUESTIONS-INTERFACE-v2.md. When admission refuses a
// build, every reason becomes at most one short question in plain words, in this order:
//
//   1. the construction gate's missing needs         a part NEXA only guessed, what a way between parts joins, what an
//                                                    opening is in, what holds the top up
//   2. the understanding's own faults                a part connected to nothing, two statements that contradict
//   3. what nothing can settle by one sentence       an answer that had to lose information, a build that failed
//
// Owner rulings of 2026-10-02 this keeps: NEXA asks only what it cannot work out (the obvious is settled before any
// question exists - derivations.hpp); a question says what NEXA found and the one thing it needs, in the answer's own
// names and without the words role, level, circulation, gate, storey or admission; and the example under it is a
// sentence NEXA can read NOW - each one is tried on a copy of the understanding before it is offered, and an example
// that would not apply is never shown (answerable_now false, example empty).
//
// Nothing here names a kind of thing or a part of one: every name comes from the answer being asked about, and the
// plain words for what a part is come from the construction vocabulary (planning/vocabulary.hpp). A question is for
// the person; it is never sent to a model.
#pragma once

#include <algorithm>
#include <cctype>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "nexa/application/construction_admission.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/request_anchor.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/foundation/logger.hpp"
#include "nexa/knowledge/validator.hpp"

namespace nexa::application {

struct OpenQuestion {
  std::string id;                    // stable within one understanding: "gate:<slot>", "fault:<code>:<part>", "build:<n>"
  std::string kind;                  // missing_part | missing_relation | refused_statement | degraded
  std::vector<std::string> about;    // ids of the understood parts it is about, from this answer only
  std::string ask;                   // what NEXA found and the one question, in plain words
  std::string example;               // one sentence that settles it, already tried; empty when none can
  std::string settles;               // the admission reason it answers, word for word
  bool answerable_now = false;       // true only when `example` was tried on a copy and applied
  nexa::foundation::Json toJson() const {
    return nexa::foundation::Json{{"id", id}, {"kind", kind}, {"about", about}, {"ask", ask}, {"example", example}, {"settles", settles}, {"answerable_now", answerable_now}};
  }
};

namespace question_detail {
using nexa::knowledge::PartRole;
using nexa::knowledge::PhysicalGraph;
using nexa::knowledge::PhysicalPart;
using nexa::knowledge::Provenance;
using nexa::knowledge::RelationType;

inline bool understood(const PhysicalPart& p) { return p.provenance != Provenance::ProviderDefault; }
/** The parts an opening could be in: what the openings already pass through or are mounted in, else what the vocabulary calls walls. */
inline std::vector<std::string> hostsForOpenings(const PhysicalGraph& g) { return amendment_detail::wallsFor(g); }
/** The level nothing is above, by the answer's relations; else the last level in the answer's order. */
inline std::string topLevel(const PhysicalGraph& g) {
  const auto levels = amendment_detail::levelIds(g);
  for (const auto& l : levels) {
    bool covered = false;
    for (const auto& r : g.relationships) if ((r.type == RelationType::Above && r.to == l && std::find(levels.begin(), levels.end(), r.from) != levels.end())
                                              || (r.type == RelationType::Below && r.from == l && std::find(levels.begin(), levels.end(), r.to) != levels.end())) covered = true;
    if (!covered) return l;
  }
  return levels.empty() ? std::string() : levels.back();
}
/** The words a relation is said with: "opens_through" -> "opens through", "above" -> "is above". */
inline std::string relationWords(RelationType t) {
  std::string w = nexa::knowledge::specOf(t).stored; for (auto& c : w) if (c == '_') c = ' ';
  if (t == RelationType::Above || t == RelationType::Below || t == RelationType::AdjacentTo || t == RelationType::AlignedWith || t == RelationType::AttachedTo) w = "is " + w;
  return w;
}
/** The verb agrees with a name that is plural: "the Walls support", "the Walls are above" (the reader knows both forms). */
inline std::string agreeWith(const std::string& subject, std::string words) {
  const auto w = nexa::planning::vocabulary::wordsOf(subject);
  const bool many = !w.empty() && w.back().size() > 2 && w.back().back() == 's' && w.back().compare(w.back().size() - 2, 2, "ss") != 0;
  if (!many) return words;
  if (words.rfind("is ", 0) == 0) return "are " + words.substr(3);
  const auto sp = words.find(' ');
  std::string verb = words.substr(0, sp); const std::string rest = sp == std::string::npos ? std::string() : words.substr(sp);
  if (verb.size() > 3 && verb.compare(verb.size() - 3, 3, "ies") == 0) verb = verb.substr(0, verb.size() - 3) + "y";
  else if (verb.size() > 1 && verb.back() == 's') verb.pop_back();
  return verb + rest;
}
/** "the A supports the B", the verb agreeing with A. */
inline std::string saying(const PhysicalGraph& g, const std::string& from, RelationType t, const std::string& to) {
  using amendment_detail::nameOf;
  return "the " + nameOf(g, from) + " " + agreeWith(nameOf(g, from), relationWords(t)) + " the " + nameOf(g, to);
}
/** One sentence that would place `p`, built from the answer's own names by what p is; empty when nothing fits. */
inline std::string placingExample(const PhysicalGraph& g, const PhysicalPart& p) {
  using amendment_detail::nameOf;
  const auto levels = amendment_detail::levelIds(g);
  const auto hosts = hostsForOpenings(g);
  if (p.role == PartRole::Opening) { if (!hosts.empty()) return "the " + p.name + " is in the " + nameOf(g, hosts.front()); return {}; }
  if (p.role == PartRole::Circulation && levels.size() >= 2) return saying(g, p.id, RelationType::Connects, levels[0]) + " and the " + nameOf(g, levels[1]);
  if ((p.role == PartRole::Space || p.role == PartRole::Equipment) && !levels.empty()) return "the " + p.name + " is on the " + nameOf(g, levels.front());
  // a solid part: carried by what the openings pass through, else by the first other solid part the answer understood
  if (!hosts.empty() && hosts.front() != p.id) return saying(g, hosts.front(), RelationType::Supports, p.id);
  for (const auto& q : g.parts) if (q.id != p.id && q.role == PartRole::StructuralElement && understood(q)) return saying(g, q.id, RelationType::Supports, p.id);
  return {};
}
/** A diagnostic's own words with the answer's names in place of its ids: 'roof_2' -> 'Roof'. */
inline std::string withNames(const PhysicalGraph& g, std::string text) {
  for (const auto& p : g.parts) {
    if (p.name.empty() || p.name == p.id) continue;   // nothing to replace, and replacing a word by itself would never end
    const std::string from = "'" + p.id + "'", to = "'" + p.name + "'";
    for (std::size_t at = text.find(from); at != std::string::npos; at = text.find(from, at + to.size())) text.replace(at, from.size(), to);
  }
  return text;
}
}  // namespace question_detail

/**
 * The questions for a refused build, in the order above; empty when admission accepted. `outcome` is the plan that
 * was refused and `admission` the verdict on it, both for `understanding` as it stands now.
 */
inline std::vector<OpenQuestion> openQuestions(const nexa::knowledge::ValidatedPhysicalGraph& understanding, const PlanOutcome& outcome,
                                               const ConstructionAdmission& admission) {
  using namespace question_detail;
  using amendment_detail::nameOf; using amendment_detail::namesJoined; using amendment_detail::thingWord;
  std::vector<OpenQuestion> out;
  if (admission.accepted) return out;
  const PhysicalGraph& g = understanding.graph;
  std::set<std::string> asked;   // "<kind>|<part>" already asked, so a reason two checks share is asked once
  auto add = [&](OpenQuestion q) {
    const std::string key = q.kind + "|" + (q.about.empty() ? q.id : q.about.front());
    if (!asked.insert(key).second) return;
    // the example is tried on a copy of the understanding: offered only when NEXA can read and apply it now
    if (!q.example.empty()) {
      PhysicalGraph trial = g;
      const Amendment a = amendUnderstandingImpl(trial, q.example);
      q.answerable_now = a.applied;
      if (!a.applied) { NEXA_LOG_WARNING("Open question : the example \"" + q.example + "\" would not apply (" + a.problem + "); it is not offered"); q.example.clear(); }
    }
    out.push_back(std::move(q));
  };

  // ---- 1. the construction gate's missing needs
  std::map<std::string, std::string> filledBy;   // slot id -> the part completion found or supplied for it
  if (outcome.completion.is_object() && outcome.completion.contains("slots"))
    for (const auto& s : outcome.completion.at("slots")) filledBy[s.value("slot", std::string())] = s.value("filled_with", std::string());
  const auto levels = amendment_detail::levelIds(g);
  for (std::size_t i = 0; i < outcome.gate.missing.size(); ++i) {
    const std::string reason = outcome.gate.missing[i];
    const std::string slot = i < outcome.gate.missing_ids.size() ? outcome.gate.missing_ids[i] : std::string();
    const std::string what = reason.substr(0, reason.find(" ("));
    OpenQuestion q; q.id = "gate:" + (slot.empty() ? std::to_string(i) : slot); q.settles = reason;
    const PhysicalPart* guess = filledBy.count(slot) ? g.part(filledBy.at(slot)) : nullptr;
    if (guess && guess->provenance == Provenance::ProviderDefault) {
      // a part NEXA only guessed: asking for it is the person's statement of it (amendAddImpl confirms a guess)
      std::string host = guess->parent.empty() || !g.part(guess->parent) ? std::string() : guess->parent;
      if (host.empty()) for (const auto& r : g.relationships) if (r.from == guess->id && r.type == RelationType::OpensThrough && g.part(r.to)) { host = r.to; break; }
      q.kind = "missing_part"; q.about = {guess->id};
      q.ask = "The answer has no " + guess->name + ", so NEXA put one" + (host.empty() ? std::string() : " in the " + nameOf(g, host))
            + " as a guess, and a guess does not count. Should the " + thingWord(g) + " have this " + guess->name + "?";
      // asking for it, and saying where when nothing holds it yet: what carries the lowest floor goes under it, what
      // covers the top goes above the top one (the provider's own slot ids say which need it was guessed for)
      std::string where = host.empty() ? std::string() : " in the " + nameOf(g, host);
      if (where.empty() && !levels.empty() && slot == "support_to_ground") where = " under the " + nameOf(g, levels.front());
      if (where.empty() && !levels.empty() && slot == "weather_protection") where = " above the " + nameOf(g, topLevel(g));
      q.example = "add the " + guess->name + where;
      add(q); continue;
    }
    if (slot == "vertical_circulation") {
      for (const auto& c : g.parts) {
        if (c.role != PartRole::Circulation || !understood(c)) continue;
        OpenQuestion r = q; r.kind = "missing_relation"; r.about = {c.id};
        r.ask = "The answer does not say what the " + c.name + " joins. Which two does it join: " + namesJoined(g, levels) + "?";
        r.example = levels.size() >= 2 ? saying(g, c.id, RelationType::Connects, levels[0]) + " and the " + nameOf(g, levels[1]) : std::string();
        add(r);
      }
      continue;
    }
    if (slot == "opening_hosting") {
      for (const auto& o : g.parts) {
        if (o.role != PartRole::Opening || !understood(o)) continue;
        // in a solid part: settled. In something else (a floor: the owner's "add 2 window in first floor", 2026-10-02):
        // not a wall, so the question names what it was put in and asks for the wall
        bool through = false; std::string wrongHost;
        for (const auto& r : g.relationships) if (r.from == o.id && r.type == RelationType::OpensThrough) {
          const PhysicalPart* t = g.part(r.to);
          if (t && t->role == PartRole::StructuralElement) through = true; else if (t) wrongHost = t->id;
        }
        if (through) continue;
        OpenQuestion r = q; r.kind = "missing_relation"; r.about = {o.id};
        const auto hosts = hostsForOpenings(g);
        r.ask = (wrongHost.empty() ? "The answer does not say what the " + o.name + " is in."
                                   : "The " + o.name + " is said to be in the " + nameOf(g, wrongHost) + ", which is " + nexa::planning::vocabulary::plainRoleWords(nexa::knowledge::name(g.part(wrongHost)->role), false) + ", not a solid part.")
              + (hosts.empty() ? std::string(" What is it in?") : " Is it in the " + nameOf(g, hosts.front()) + "?");
        r.example = placingExample(g, o);
        add(r);
      }
      continue;
    }
    if (slot == "load_path") {
      const std::string top = topLevel(g);
      if (!top.empty()) {
        q.kind = "missing_relation"; q.about = {top};
        q.ask = "The answer does not say what holds up the " + nameOf(g, top) + ". What carries it?";
        const auto hosts = hostsForOpenings(g);
        if (!hosts.empty()) q.example = saying(g, hosts.front(), RelationType::Supports, top);
        add(q); continue;
      }
    }
    if (slot == "levels") {
      const auto want = anchorFor(g.source_prompt).level_count;
      q.kind = "missing_part"; q.about = levels;
      q.ask = "You asked for " + (want ? std::to_string(*want) : std::string("more")) + " " + nexa::planning::vocabulary::plainRoleWords("level", true) + ", and the answer has "
            + std::to_string(levels.size()) + ". Ask for the " + thingWord(g) + " again to get a new answer.";
      add(q); continue;
    }
    // a need nothing could fill, not even with a guess: said in the gate's own short name, with nothing to type yet
    q.kind = "missing_part";
    q.ask = "NEXA could not find or supply this: " + what + ". It cannot build without it.";
    add(q);
  }

  // ---- 2. the understanding's own faults, as admission found them
  const auto checked = nexa::knowledge::Validator().validate(g, true, anchorFor(g.source_prompt).expectations());
  for (const auto& d : checked.diagnostics) {
    if (static_cast<int>(d.dimension) > static_cast<int>(nexa::knowledge::Dimension::DimensionBounds)) continue;   // admission does not refuse for these
    auto idsIn = [&](const std::string& where) {
      std::vector<std::string> ids; const auto bar = where.find('|'); std::string list = bar == std::string::npos ? where : where.substr(bar + 1), cur;
      for (char c : list + ",") { if (c == ',') { if (!cur.empty() && g.part(cur)) ids.push_back(cur); cur.clear(); } else cur += c; }
      return ids;
    };
    if (d.code == "ISOLATED_PARTS" || d.code == "OPENING_WITHOUT_HOST") {
      for (const auto& id : idsIn(d.where)) {
        const PhysicalPart* p = g.part(id);
        OpenQuestion q; q.id = "fault:" + d.code + ":" + id; q.kind = "missing_relation"; q.about = {id}; q.settles = d.detail;
        q.ask = "The answer does not say where the " + p->name + " is or what it touches. Where is it?";
        q.example = placingExample(g, *p);
        add(q);
      }
      continue;
    }
    if (d.code == "CONTRADICTORY_RELATION") {
      const auto a = d.where.find('|'), b = d.where.rfind('|');
      const std::string from = d.where.substr(0, a), type = a == std::string::npos ? std::string() : d.where.substr(a + 1, b - a - 1), to = b == std::string::npos ? std::string() : d.where.substr(b + 1);
      const auto t = nexa::knowledge::relationFrom(type);
      if (g.part(from) && g.part(to) && t) {
        OpenQuestion q; q.id = "fault:" + d.code + ":" + from + "|" + to; q.kind = "refused_statement"; q.about = {from, to}; q.settles = d.detail;
        q.ask = "The answer says both that " + saying(g, from, *t, to) + " and that " + saying(g, to, *t, from) + ". Both cannot be true. Which is right?";
        q.example = saying(g, from, *t, to);
        add(q); continue;
      }
    }
    if (d.code == "LEVEL_COUNT_EXCEEDED") {
      const auto want = anchorFor(g.source_prompt).level_count;
      OpenQuestion q; q.id = "fault:" + d.code; q.kind = "refused_statement"; q.about = levels; q.settles = d.detail;
      q.ask = "You asked for " + (want ? std::to_string(*want) : std::string("fewer")) + " " + nexa::planning::vocabulary::plainRoleWords("level", true) + ", and the answer has "
            + std::to_string(levels.size()) + ": " + namesJoined(g, levels, " and ") + ". Which of them is not one?";
      if (!levels.empty()) {
        // the odd one out: a floor whose name carries no floor number, else the last (2026-10-02: a live run was offered
        // "the First Floor is a room" when the extra one was the model's "Floors")
        std::string odd = levels.back();
        for (const auto& id : levels) if (const PhysicalPart* p = g.part(id); p && !nexa::planning::vocabulary::isStoreyName(p->name)) { odd = id; break; }
        // what the odd one most likely is: the floor structure when its name says only that ("the Floors are slabs"),
        // else a room
        const std::string oddName = nameOf(g, odd);
        const bool many = derive_detail::soundsPlural(oddName);
        q.example = nexa::planning::vocabulary::namesTheFloorStructure(oddName)
                        ? "the " + oddName + (many ? " are " : " is a ") + nexa::planning::vocabulary::floorStructureWord(many)
                        : "the " + oddName + " is " + nexa::planning::vocabulary::plainRoleWords("space", false);
      }
      add(q); continue;
    }
    OpenQuestion q; q.id = "fault:" + d.code + ":" + d.where; q.kind = "refused_statement"; q.settles = d.detail;
    q.ask = "NEXA found something in the answer it cannot settle by itself: " + withNames(g, d.detail) + ".";
    add(q);
  }

  // ---- 3. what one sentence cannot settle: a build that failed, a kind of thing NEXA cannot build. (Lost information
  //      is no longer a reason to refuse: the rest is built and the admission's notes say what was left out - owner
  //      ruling 2026-10-03, decision X5.)
  if (!outcome.ok) {
    OpenQuestion q; q.id = "build:plan"; q.kind = "refused_statement"; q.settles = outcome.detail;
    const auto circle = supportCircle(g);
    if (outcome.detail.find("SUPPORT_CYCLE") != std::string::npos && !circle.empty()) {
      // a circle NEXA could not rank (derivations rule 4 breaks the ones it can): named in the answer's words, with the
      // first statement turned round as the example - stating the opposite of a one-way statement removes the model's
      std::string around;
      for (const std::size_t e : circle)
        around += (around.empty() ? "the " + nameOf(g, g.relationships[e].from) + " holds up the " : std::string(", which holds up the ")) + nameOf(g, g.relationships[e].to);
      const auto& first = g.relationships[circle.front()];
      q.ask = "The answer says " + around + ": a circle in which each part would carry itself. Which of these is the wrong way round?";
      q.example = saying(g, first.to, RelationType::Supports, first.from);
      q.about = {first.from, first.to};
    } else {
      // the plan's own words without its code ("SUPPORT_CYCLE ...", "DUPLICATE_PLANNED_ENTITY_KEY")
      std::string detail = outcome.detail;
      std::size_t k = 0; while (k < detail.size() && (std::isupper(static_cast<unsigned char>(detail[k])) || detail[k] == '_')) ++k;
      if (k > 2 && (k == detail.size() || detail[k] == ' ' || detail[k] == ':')) detail = detail.substr(std::min(detail.size(), k + 1));
      q.ask = "NEXA could not build it: " + (detail.empty() ? std::string("no reason was given") : withNames(g, detail)) + ".";
    }
    add(q);
  }
  // a requirement nothing provides is a reason only when the selection is not Supported - as the admission judges it; a
  // soft one a supported provider left out ("the thing needs fitted precision to work") refused nothing, and asking it
  // beside a build refused for something else misled the person (owner's run of 2026-10-21)
  const bool selectionSupported = outcome.construction.kind == nexa::planning::ProviderSelection::Kind::Supported && outcome.behaviour.kind == nexa::planning::ProviderSelection::Kind::Supported;
  if (!selectionSupported) for (const auto& id : outcome.unsupported_requirements) {
    const std::string why = WorldPlanningService::reasonOrEmpty(outcome.system, id);
    if (why.empty()) continue;
    OpenQuestion q; q.id = "build:" + id; q.kind = "refused_statement"; q.settles = why;
    q.ask = "NEXA cannot build this part of it yet: " + why + ".";
    add(q);
  }
  const auto& report = outcome.plan.solver_report;
  if (report.is_object() && report.contains("constraints"))
    for (const auto& c : report.at("constraints"))
      if (c.value("hard", true) && !c.value("satisfied", false)) {
        OpenQuestion q; q.id = "build:" + c.value("id", std::string("constraint")); q.kind = "refused_statement"; q.settles = c.value("explanation", std::string());
        q.ask = "NEXA could not make this fit: " + q.settles + ".";
        add(q);
      }
  for (const auto& q : out) NEXA_LOG_INFO("Open question : " + q.ask + (q.example.empty() ? std::string() : " | example: " + q.example));
  return out;
}

}  // namespace nexa::application
