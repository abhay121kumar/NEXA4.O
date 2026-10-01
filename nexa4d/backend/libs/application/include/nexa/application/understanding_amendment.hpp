// nexa::application — amending an UNDERSTANDING with an ordinary sentence.
//
// The world-level conversation (nexa::interaction) changes the picture: it resizes an entity and its dependants and
// leaves the understanding as it was. This is the other kind of change, and the one the architecture is built on: a
// sentence changes what is KNOWN about the thing, with the person recorded as the source, and the thing is planned
// again from the changed understanding. Nothing is patched on the world. The world that follows is whatever the
// amended understanding now builds - or the honest refusal it now earns.
//
//   "make the legs 42 cm long"      -> the legs' length is 0.42 m, user_stated, source: this sentence
//   "make the seat 40 cm across"    -> the seat's diameter (it is round) is 0.40 m, replacing the model's estimate
//   "make the legs 5 cm longer"     -> 0.47 m, DERIVED from the previous size and the person's amount; a note says so
//   "make the legs longer"          -> refused until a length is known: there is nothing to be longer than
//   "paint the seat black"          -> refused here: a change to the picture, not to what the thing is
//
// Provenance rule, stated once: a person STATES a size; NEXA DERIVES a size from a relation to a previous one. So an
// absolute amount is user_stated and a relative one is derived, even when the person gave the amount, because the
// number that results depends on a value the person did not state.
//
// What this does not do: it does not know what a seat is. Which measure "across" names for a round part is geometry
// (a disc's width is its diameter), not object knowledge, and that is the only reasoning here.
#pragma once

#include <cctype>
#include <cmath>
#include <string>
#include <vector>

#include "nexa/intent/modification_interpreter.hpp"
#include "nexa/foundation/logger.hpp"
#include "nexa/knowledge/graph.hpp"
#include "nexa/knowledge/relations.hpp"

namespace nexa::application {

/** How every source written by a person's amendment begins; the Studio's cards read it to say "said by you". */
inline constexpr const char* kSaidByThePerson = "the person, amending the understanding: ";

struct Amendment {
  bool understood = false;      // the sentence was read
  bool applied = false;         // the understanding changed
  std::string part_id;          // the part whose size changed
  std::string measure;          // the measure written, in the graph's words: length | width | height | diameter | thickness
  double value_m = 0.0;         // the size now recorded, in metres
  std::string provenance;       // "user_stated" for a stated size, "derived" for one computed from a previous size
  std::string relation;         // for a stated relation: its stored name ("connects", "supports", ...); empty otherwise
  std::string problem;          // ordinary words when nothing changed
  std::vector<std::string> explanation;
  nexa::intent::ModificationIntent intent;
};

namespace amendment_detail {
inline std::string fold(const std::string& in) {
  std::string out;
  for (unsigned char c : in) { if (std::isalnum(c)) out += static_cast<char>(std::tolower(c)); else if (!out.empty() && out.back() != ' ') out += ' '; }
  while (!out.empty() && out.back() == ' ') out.pop_back();
  return out;
}
inline bool sameWord(const std::string& a, const std::string& b) { return a == b || a + "s" == b || a == b + "s" || a + "es" == b || a == b + "es"; }
inline bool isRound(nexa::knowledge::Shape s) {
  using nexa::knowledge::Shape;
  return s == Shape::Disc || s == Shape::Cylinder || s == Shape::Tube || s == Shape::Cone || s == Shape::Sphere || s == Shape::Rod || s == Shape::Torus;
}
inline std::string metres(double v) { char buf[32]; std::snprintf(buf, sizeof buf, "%.3f m", v); return buf; }

// ---- stated relations (board cell C1-W2-BE, 2026-10-01)
/** Articles never name a part; a trailing "is"/"are" belongs to the relation word ("is supported by"). */
inline std::string phraseOf(std::string s) {
  for (bool again = true; again;) {
    again = false;
    for (const std::string w : {"the ", "a ", "an ", "both "}) if (s.rfind(w, 0) == 0) { s = s.substr(w.size()); again = true; }
  }
  for (const std::string t : {" is", " are"}) if (s.size() > t.size() && s.compare(s.size() - t.size(), t.size(), t) == 0) s = s.substr(0, s.size() - t.size());
  return s;
}
/** "the ground floor and the first floor", "the ground floor to the first floor", "a, b and c" -> one phrase each. */
inline std::vector<std::string> objectPhrases(const std::string& s) {
  std::string marked = " " + s + " ";
  for (const std::string sep : {" and ", " to ", " with "}) for (size_t at; (at = marked.find(sep)) != std::string::npos;) marked.replace(at, sep.size(), " | ");
  std::vector<std::string> out; std::string cur;
  for (char c : marked) { if (c == '|') { out.push_back(cur); cur.clear(); } else cur += c; }
  out.push_back(cur);
  std::vector<std::string> kept;
  for (auto& p : out) { std::string t = fold(p); t = phraseOf(t); if (!t.empty()) kept.push_back(t); }
  return kept;
}
inline std::vector<nexa::knowledge::PhysicalPart*> partsCalled(nexa::knowledge::PhysicalGraph& g, const std::string& phrase) {
  std::vector<nexa::knowledge::PhysicalPart*> hits;
  for (auto& p : g.parts) if (sameWord(fold(p.name), phrase) || sameWord(fold(p.id), phrase)) hits.push_back(&p);
  return hits;
}
}  // namespace amendment_detail

/**
 * A sentence that states how understood parts relate: "the staircase connects the ground floor and the first floor",
 * "the foundation supports the ground floor", "the ground floor rests on the foundation". The relation word is looked
 * up in the knowledge layer's one vocabulary (relations.hpp: canonicalRelation), never in a list of this file's own,
 * and a word read the other way round ("rests on") is stored the right way round ("supports", swapped).
 *
 * What it records, and the provenance rule:
 *   - every edge the person states, `user_stated`, source: this sentence;
 *   - a model's edge that says the same is REPLACED by the person's (never relabelled: the old record goes, a new one
 *     with the person as its source takes its place, and the explanation says the model had said it too);
 *   - a model's edge that says the opposite of a one-way relation is removed, and the explanation says so;
 *   - a part the sentence names that was only NEXA's assumption (`provider_default`) is now stated by the person: the
 *     person referring to it and saying what it does is the statement. Nothing else about the part changes.
 * `understood` is false when the sentence holds no relation word this vocabulary knows; the caller then says what the
 * sentence reader said.
 */
inline Amendment amendRelationImpl(nexa::knowledge::PhysicalGraph& g, const std::string& sentence) {
  using namespace nexa::knowledge;
  using namespace amendment_detail;
  Amendment a;
  const std::string folded = fold(sentence);
  const std::string hay = " " + folded + " ";
  // the longest relation word in the sentence, earliest on a tie: "supported by" before "supports", "on top of" before "on"
  const RelationAlias* best = nullptr; size_t bestAt = std::string::npos, bestLen = 0;
  for (const auto& al : relationAliases()) {
    std::string w = al.word; for (auto& c : w) if (c == '_') c = ' ';
    const size_t at = hay.find(" " + w + " ");
    if (at == std::string::npos) continue;
    if (!best || w.size() > bestLen || (w.size() == bestLen && at < bestAt)) { best = &al; bestAt = at; bestLen = w.size(); }
  }
  if (!best) return a;
  a.understood = true;
  const RelationSpec& spec = specOf(best->type);
  a.relation = spec.stored;
  const std::string left = phraseOf(fold(hay.substr(1, bestAt)));
  const std::vector<std::string> rights = objectPhrases(hay.substr(bestAt + bestLen + 2));
  if (left.empty() || rights.empty()) { a.problem = "say which parts: for example, the staircase connects the ground floor and the first floor"; return a; }

  auto one = [&](const std::string& phrase, PhysicalPart*& out) -> bool {
    const auto hits = partsCalled(g, phrase);
    if (hits.empty()) {
      // name the parts that carry these words, so the person can say which one: a live answer of 2026-10-01 called its
      // storeys "Ground Floor Floors" and "First Floor Floors", and "the ground floor" matched nothing
      std::vector<std::string> similar;
      for (const auto& p : g.parts) { const std::string f = fold(p.name); if (f.find(phrase) != std::string::npos || (!f.empty() && phrase.find(f) != std::string::npos)) similar.push_back(p.name); }
      a.problem = "nothing in the understanding is called '" + phrase + "'";
      if (!similar.empty()) {
        std::string list; for (const auto& n : similar) list += (list.empty() ? "" : ", ") + n;
        a.problem += "; the parts with those words are: " + list + " - say which one";
      }
      return false;
    }
    if (hits.size() > 1) { a.problem = "more than one part is called '" + phrase + "'; say which"; return false; }
    out = hits.front(); return true;
  };
  PhysicalPart* subject = nullptr;
  if (!one(left, subject)) return a;
  std::vector<PhysicalPart*> objects;
  for (const auto& r : rights) { PhysicalPart* o = nullptr; if (!one(r, o)) return a; if (o == subject) { a.problem = "a part cannot be '" + std::string(spec.stored) + "' itself"; return a; } objects.push_back(o); }

  const std::string source = std::string(kSaidByThePerson) + "\"" + sentence + "\"";
  for (PhysicalPart* o : objects) {
    PhysicalRelation r; r.type = best->type; r.from = subject->id; r.to = o->id;
    if (best->swap) std::swap(r.from, r.to);
    r.provenance = Provenance::UserStated; r.source = source;
    const CanonicalEdge want = canonicalEdge(r);
    const CanonicalEdge opposite{want.type, want.to, want.from};
    bool alreadyStated = false;
    for (auto it = g.relationships.begin(); it != g.relationships.end();) {
      const CanonicalEdge have = canonicalEdge(*it);
      if (have == want) {
        if (it->provenance == Provenance::UserStated) { alreadyStated = true; ++it; continue; }
        a.explanation.push_back("The model had said this too (" + std::string(name(it->provenance)) + "); it is now recorded as yours.");
        it = g.relationships.erase(it); continue;
      }
      if (spec.one_way && !spec.symmetric && have == opposite) {
        a.explanation.push_back("Removed the opposite statement '" + it->from + " " + spec.stored + " " + it->to + "' (" + std::string(name(it->provenance)) + "): '" + spec.stored + "' works one way only, so both cannot be true.");
        it = g.relationships.erase(it); continue;
      }
      ++it;
    }
    const PhysicalPart* fromPart = g.part(r.from); const PhysicalPart* toPart = g.part(r.to);
    const std::string said = (fromPart ? fromPart->name : r.from) + " " + spec.stored + " " + (toPart ? toPart->name : r.to);
    if (alreadyStated) { a.explanation.push_back("You had already said: " + said + "."); continue; }
    g.relationships.push_back(r);
    a.explanation.push_back("Recorded: " + said + " (stated by you).");
  }
  std::vector<PhysicalPart*> named = objects; named.insert(named.begin(), subject);
  for (PhysicalPart* p : named) if (p->provenance == Provenance::ProviderDefault) {
    p->provenance = Provenance::UserStated; p->source = source;
    a.explanation.push_back("The " + p->name + " was NEXA's assumption; you have now stated it.");
  }
  a.applied = true; a.part_id = subject->id; a.measure = "relation"; a.provenance = "user_stated";
  a.explanation.push_back("The thing will be planned again from this.");
  return a;
}

/**
 * Reads the sentence, finds the one part it names in the understanding, and records the size it states. Returns what
 * happened; the graph is changed only when `applied` is true, and then by exactly one dimension entry (any earlier
 * entry for the same measure family of that part is replaced, so a stated size supersedes an estimate rather than
 * sitting beside it).
 */
inline Amendment amendUnderstandingImpl(nexa::knowledge::PhysicalGraph& g, const std::string& sentence) {
  using namespace nexa::knowledge;
  using namespace amendment_detail;
  Amendment a;
  a.intent = nexa::intent::ModificationInterpreter::read(sentence);
  if (!a.intent.understood) {
    // not a size or a shape: perhaps a statement of how parts relate ("the staircase connects ...")
    Amendment r = amendRelationImpl(g, sentence);
    if (r.understood) { r.intent = a.intent; return r; }
    a.problem = a.intent.problem.empty() ? "I did not understand that" : a.intent.problem; return a;
  }
  a.understood = true;
  const auto& m = a.intent;

  // ---- a shape statement: "make the roof flat" -> the roof part's shape is a plate, said by the person
  if (m.verb == "reshape") {
    if (m.target_is_whole || m.target.empty()) { a.problem = "say which part should be " + m.new_shape; return a; }
    const std::string wantShape = fold(m.target);
    std::vector<PhysicalPart*> found;
    for (auto& p : g.parts) if (sameWord(fold(p.name), wantShape) || sameWord(fold(p.id), wantShape)) found.push_back(&p);
    if (found.empty()) { a.problem = "nothing in the understanding is called '" + m.target + "'"; return a; }
    if (found.size() > 1) { a.problem = "more than one part is called '" + m.target + "'; say which"; return a; }
    const auto shape = shapeFrom(m.new_shape);
    if (!shape) { a.problem = "I do not know the shape '" + m.new_shape + "'"; return a; }
    PhysicalPart& part = *found.front();
    const std::string was = name(part.shape);
    part.shape = *shape;
    a.applied = true; a.part_id = part.id; a.measure = "shape"; a.provenance = "user_stated";
    a.explanation.push_back("The " + part.name + " is now " + (m.new_shape == "plate" ? std::string("flat (a plate)") : m.new_shape) + " (stated, was " + was + "). The thing will be planned again from this.");
    return a;
  }
  if (m.verb != "resize") {
    a.problem = "that changes how the thing is shown, not what is known about it; here I can change a part's size or shape, for example: make the legs 42 cm long, make the roof flat";
    return a;
  }
  if (m.target_is_whole || m.target.empty()) {
    a.problem = "say which part; the whole thing's size is what its parts make it";
    return a;
  }

  // ---- the one part the sentence names: by name or by id, singular or plural
  const std::string want = fold(m.target);
  std::vector<PhysicalPart*> hits;
  for (auto& p : g.parts) if (sameWord(fold(p.name), want) || sameWord(fold(p.id), want)) hits.push_back(&p);
  if (hits.empty()) { a.problem = "nothing in the understanding is called '" + m.target + "'"; return a; }
  if (hits.size() > 1) { a.problem = "more than one part is called '" + m.target + "'; say which"; return a; }
  PhysicalPart& part = *hits.front();

  // ---- "make the walls bigger": no measure named, so every size known for the part grows by the same factor
  //      (2026-10-02: the card's "Make it bigger" button). Each result depends on a previous size, so it is DERIVED.
  if (m.measure == "size") {
    if (m.amount_kind != "scale" || !(m.amount > 0.0)) { a.problem = "say how much, or which measure: for example, make the " + part.name + " a bit bigger, or make the " + part.name + " 2 m long"; return a; }
    std::vector<PhysicalDimension*> sizes;
    for (auto& d : g.dimensions) if (d.part == part.id && std::isfinite(d.value) && d.value > 0.0) sizes.push_back(&d);
    if (sizes.empty()) { a.problem = "no size is known for the " + part.name + " yet, so there is nothing to make bigger; say a size, for example: make the " + part.name + " 2 m long"; return a; }
    std::string changed;
    for (PhysicalDimension* d : sizes) {
      const double before = d->si();
      const double after = before * m.amount;
      changed += (changed.empty() ? "" : ", ") + std::string(name(d->measure)) + " " + metres(before) + " -> " + metres(after);
      d->value = after; d->unit = Unit::M; d->provenance = Provenance::Derived;
      d->source = "derived from \"" + sentence + "\" applied to " + metres(before);
    }
    a.applied = true; a.part_id = part.id; a.measure = "size"; a.value_m = m.amount; a.provenance = "derived";
    char factor[32]; std::snprintf(factor, sizeof factor, "%.2f", m.amount);
    a.explanation.push_back("Every known size of the " + part.name + " is now " + factor + " times what it was (worked out from your sentence): " + changed + ". The thing will be planned again from this.");
    return a;
  }

  // ---- which measure: a person's word -> the graph's measure for THIS part's shape
  Measure measure; std::vector<Measure> family;
  if (m.measure == "width") {
    if (isRound(part.shape)) { measure = Measure::Diameter; family = {Measure::Diameter, Measure::Width, Measure::Radius}; }
    else { measure = Measure::Width; family = {Measure::Width, Measure::Diameter}; }
  } else if (m.measure == "length") { measure = Measure::Length; family = {Measure::Length}; }
  else if (m.measure == "height") { measure = Measure::Height; family = {Measure::Height}; }
  else if (m.measure == "thickness") { measure = Measure::Thickness; family = {Measure::Thickness}; }
  else { a.problem = "say which measure of the " + part.name + " to change: how long, wide, tall or thick"; return a; }

  // ---- the previous size of that family, when a relative change needs one
  const PhysicalDimension* previous = nullptr;
  for (const auto& d : g.dimensions) if (d.part == part.id) for (Measure f : family) if (d.measure == f && std::isfinite(d.value) && d.value > 0.0) { previous = &d; break; }
  double previous_m = previous ? previous->si() : 0.0;
  if (previous && previous->measure == Measure::Radius) previous_m *= 2.0;   // a radius answers a diameter question at twice the number

  PhysicalDimension out; out.part = part.id; out.measure = measure; out.unit = Unit::M;
  std::string how;
  if (m.amount_kind == "absolute") {
    out.value = m.amount; out.provenance = Provenance::UserStated;
    out.source = std::string(kSaidByThePerson) + "\"" + sentence + "\"";
    how = "stated";
  } else if (m.amount_kind == "delta" || m.amount_kind == "scale") {
    if (!previous) { a.problem = "no " + std::string(name(measure)) + " is known for the " + part.name + " yet, so there is nothing to change it from; say the size itself, for example: make the " + part.name + " 40 cm " + (m.measure == "width" ? "across" : m.measure == "length" ? "long" : m.measure == "height" ? "tall" : "thick"); return a; }
    out.value = m.amount_kind == "delta" ? previous_m + m.amount : previous_m * m.amount;
    out.provenance = Provenance::Derived;
    out.source = "derived from \"" + sentence + "\" applied to " + metres(previous_m) + " (" + name(previous->provenance) + ")";
    how = "derived";
    g.uncertainties.push_back("the " + std::string(name(measure)) + " of '" + part.name + "' (" + metres(out.value) + ") is derived from \"" + sentence + "\" applied to a previous " + std::string(name(previous->provenance)) + " size of " + metres(previous_m) + "; say the size to state it");
  } else {
    a.problem = "say how much: a size such as 42 cm, or a change such as 5 cm longer";
    return a;
  }
  if (!std::isfinite(out.value) || out.value <= 0.0) { a.problem = "that would make the " + part.name + " no size at all"; return a; }

  // ---- one entry per measure family: the new size supersedes what was there
  for (auto it = g.dimensions.begin(); it != g.dimensions.end();) {
    bool same = it->part == part.id; bool inFamily = false; for (Measure f : family) if (it->measure == f) inFamily = true;
    if (same && inFamily) it = g.dimensions.erase(it); else ++it;
  }
  g.dimensions.push_back(out);
  a.applied = true; a.part_id = part.id; a.measure = name(measure); a.value_m = out.value; a.provenance = name(out.provenance);
  a.explanation.push_back("The " + std::string(name(measure)) + " of the " + part.name + " is now " + metres(out.value) + " (" + how + (previous ? ", replacing " + metres(previous_m) + " " + std::string(name(previous->provenance)) : std::string()) + "). The thing will be planned again from this.");
  return a;
}

/** The amendment, with its outcome in the debug log: what the person said, what changed or why nothing did. */
inline Amendment amendUnderstanding(nexa::knowledge::PhysicalGraph& g, const std::string& sentence) {
  NEXA_LOG_INFO("Amendment requested : \"" + sentence + "\"");
  Amendment a = amendUnderstandingImpl(g, sentence);
  if (a.applied) for (const auto& line : a.explanation) NEXA_LOG_INFO("Amendment applied : " + line);
  else NEXA_LOG_WARNING("Amendment refused : " + a.problem);
  return a;
}

}  // namespace nexa::application
