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

#include <algorithm>
#include <cctype>
#include <cmath>
#include <initializer_list>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "nexa/application/derivations.hpp"
#include "nexa/application/ask_decider.hpp"
#include "nexa/application/pending_ask.hpp"
#include "nexa/application/request_anchor.hpp"
#include "nexa/intent/modification_interpreter.hpp"
#include "nexa/foundation/logger.hpp"
#include "nexa/knowledge/graph.hpp"
#include "nexa/knowledge/relations.hpp"
#include "nexa/planning/plan.hpp"
#include "nexa/planning/opening_copies.hpp"
#include "nexa/planning/styles.hpp"
#include "nexa/planning/vocabulary.hpp"

namespace nexa::application {

// kSaidByThePerson - how every source written by a person's amendment begins - lives in derivations.hpp, because NEXA's
// own reasoning must recognise what the person said and never override it.

struct Amendment {
  bool understood = false;      // the sentence was read
  bool applied = false;         // the understanding changed
  std::string part_id;          // the part whose size changed
  std::string measure;          // the measure written, in the graph's words: length | width | height | diameter | thickness;
                                // "taken" / "removed" when copies / a whole part were taken away (2026-10-19)
  double value_m = 0.0;         // the size now recorded, in metres
  std::string provenance;       // "user_stated" for a stated size, "derived" for one computed from a previous size
  std::string relation;         // for a stated relation: its stored name ("connects", "supports", ...); empty otherwise
  // The sentence was of a form only the understanding reads (something added or counted, where a part is, what it is):
  // a refusal is then the answer, and is never handed on to the world-level conversation.
  bool reply_is_final = false;
  std::string problem;          // ordinary words when nothing changed
  // A sentence that would apply, offered when the one said named no part but came close ("make the Roof flat" for
  // "make the roop flat"); tried on a copy before it is offered. Empty when there is nothing to offer.
  std::string suggestion;
  // `suggestion` is the same sentence with a near miss corrected - a part's name, or a kind of thing NEXA knows - and
  // nothing else changed. Such a sentence is read in place of the one said, and said ("Read as ..."), never asked first
  // (owner's process of 2026-10-22; the owner's run of 2026-10-23 22:55: "remove the rood" was answered "Did you mean
  // the Roof?" and the owner had to say it again). The reader still offers it; sentenceToRead takes it.
  bool corrected = false;
  // The reply to a sentence that ASKS, or that only names a part ("there are six windows?", "chimney"): what NEXA knows,
  // in plain words. Not a refusal and not a change - nothing in the understanding moves (2026-10-02: the owner's
  // question "there are six windows?" was applied as a statement and took a window away).
  std::string answer;
  // The question NEXA asks before it adds a part it cannot place (which floor, which side): the sentence as said, what
  // is missing, the choices and an example. Open only when `problem` is that question (ASK-NOT-GUESS plan, 2026-10-19).
  PendingAsk ask;
  // What NEXA assumed instead of asking (owner's process of 2026-10-22: never ask first - assume by a reason that is
  // said, build, and let the next words change it): the sentence as said, what NEXA chose that it did not say (the keys
  // of `missing`), the choices. Open only when the change was made with an assumption; the composition root keeps it,
  // and the person's next words that name only a floor, a side or a number re-do that change with them.
  PendingAsk assumed;
  // The add as numbers and the decision taken on it (ask or act, by the learned parameters or by the rule), so the
  // composition root can record the example with what followed (ASK-NOT-GUESS plan, section 4b).
  AddReading reading; bool has_reading = false;
  AskDecision decision;
  std::vector<std::string> explanation;
  nexa::intent::ModificationIntent intent;
};

/**
 * How big NEXA BUILT one understood part, in a person's measures (metres), read from the plan it built. A relative
 * change ("make the walls bigger") starts from this when the understanding holds no size of its own, and an answer to
 * "how big is the chimney" says it. `set_by` names, for a measure another part decides, what decides it in plain words
 * and the one part that does, when one does ("the floors", the lowest floor) - so NEXA never says it changed a measure
 * the build would not honour (2026-10-02: "no size is known for the Walls yet" beside walls standing 8 m long).
 */
struct BuiltSize {
  std::map<std::string, double> m;   // "length" | "width" | "height" -> metres
  struct By { std::string words, part; };
  std::map<std::string, By> set_by;
  // N8 step 2: a measure several parts hold ONE value for (the floor plan the storeys share), as the plan marks it.
  // `whole` marks the part that IS the whole (the walls, the foundation): a change to it carries the members; a change
  // to one member leaves the other members at the size they were built at, and NEXA says so. Data from the plan: the
  // application names no building part here.
  struct Shared { std::string group; bool whole = false; };
  std::map<std::string, Shared> shared;
  // N8 step 2: the measures its SIZE is made of, as the plan declares them ("bigger" scales these); empty means all
  // three. A floor's size is its floor plan: making it bigger gives it more floor, not more height.
  std::set<std::string> size_measures;
  // N8 step 2: the range the builder builds a measure in, as the plan declares it; a size outside it is refused in words
  // rather than replaced or cut down without a word when the thing is built again
  std::map<std::string, std::pair<double, double>> range;
  // 2026-10-22: which measure of the understanding the provider read a built measure from, when it may read one extent
  // under another name (a foundation's thickness said as its height); a rule NEXA holds what stands against is written
  // to that measure (sourced_sizes.hpp). Absent: the measure itself.
  std::map<std::string, std::string> read_from;
  int copies = 0;                     // how many of it were built: a counted part's copies are that part too
  // the floor its first copy stands on as built (the plan's `on_storey`: a floor's part id), empty when none: what keeps a
  // room on its floor when a floor is added (2026-10-30)
  std::string storey;
  bool has(const std::string& measure) const { auto it = m.find(measure); return it != m.end() && it->second > 0.0; }
};
using BuiltSizes = std::map<std::string, BuiltSize>;   // understood part id -> how it was built

/**
 * Every understood part's built size, from a construction plan. The provider records it on the part's own entity as the
 * `built_size` component ({"length", "width", "height", "set_by": {measure: {"by", "part"}}}); a plan written without it
 * still gives the part's box or bounding extent. Plan types only: the application never sees a provider.
 */
inline BuiltSizes builtSizesOf(const nexa::planning::CreationPlan& plan) {
  BuiltSizes out;
  for (const auto& e : plan.entities) {
    if (e.semantic_type != "understood.part") continue;
    BuiltSize& b = out[e.key.substr(0, e.key.find('#'))];
    if (++b.copies > 1) continue;   // the first copy stands for them all: copies are built alike
    const auto& c = e.components;
    if (!c.is_object()) continue;
    if (c.contains(nexa::planning::kOnLevelComponent) && c.at(nexa::planning::kOnLevelComponent).is_string()) b.storey = c.at(nexa::planning::kOnLevelComponent).get<std::string>();
    if (c.contains("built_size") && c.at("built_size").is_object()) {
      const auto& s = c.at("built_size");
      for (const char* k : {"length", "width", "height", "thickness"}) if (s.contains(k) && s.at(k).is_number()) b.m[k] = s.at(k).get<double>();
      if (s.contains("read_from") && s.at("read_from").is_object())
        for (auto it = s.at("read_from").begin(); it != s.at("read_from").end(); ++it) if (it.value().is_string()) b.read_from[it.key()] = it.value().get<std::string>();
      if (s.contains("set_by") && s.at("set_by").is_object())
        for (auto it = s.at("set_by").begin(); it != s.at("set_by").end(); ++it)
          if (it.value().is_object()) b.set_by[it.key()] = {it.value().value("by", std::string{}), it.value().value("part", std::string{})};
      if (s.contains("shared") && s.at("shared").is_object())
        for (auto it = s.at("shared").begin(); it != s.at("shared").end(); ++it)
          if (it.value().is_object()) b.shared[it.key()] = {it.value().value("group", std::string{}), it.value().value("whole", false)};
      if (s.contains("size") && s.at("size").is_array())
        for (const auto& k : s.at("size")) if (k.is_string()) b.size_measures.insert(k.get<std::string>());
      if (s.contains("range") && s.at("range").is_object())
        for (auto it = s.at("range").begin(); it != s.at("range").end(); ++it)
          if (it.value().is_array() && it.value().size() == 2 && it.value()[0].is_number() && it.value()[1].is_number())
            b.range[it.key()] = {it.value()[0].get<double>(), it.value()[1].get<double>()};
      continue;
    }
    for (const char* from : {"geometry", "bounding"}) {
      if (!c.contains(from) || !c.at(from).is_object()) continue;
      const auto& s = c.at(from);
      const std::pair<const char*, const char*> axes[] = {{"x", "length"}, {"y", "width"}, {"z", "height"}};
      for (const auto& [axis, measure] : axes) if (s.contains(axis) && s.at(axis).is_number()) b.m[measure] = s.at(axis).get<double>();
      break;
    }
  }
  return out;
}

namespace amendment_detail {
/**
 * A part NEXA put there itself: a default it assumed, or one it worked out for a need the request entails (a door, a
 * window, a staircase - owner ruling 2026-10-03). The person asking for such a part is stating it, not asking for one
 * more: "add a door in the walls" to a home whose only door is NEXA's makes that door theirs.
 */
inline bool suppliedByNexa(const nexa::knowledge::PhysicalPart& p) {
  return p.provenance == nexa::knowledge::Provenance::ProviderDefault || (p.provenance == nexa::knowledge::Provenance::Derived && p.source.rfind("worked out by NEXA", 0) == 0);
}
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
/** A size as a person reads it: "3 m", "2.5 m", "0.25 m" - never "3.000 m" (2026-10-02, the owner's run). */
inline std::string plainMetres(double v) {
  char buf[32]; std::snprintf(buf, sizeof buf, "%.2f", v);
  std::string s = buf;
  while (s.find('.') != std::string::npos && (s.back() == '0' || s.back() == '.')) { const bool dot = s.back() == '.'; s.pop_back(); if (dot) break; }
  return s + " m";
}
/** The word a size takes after its number: "3 m tall", "8 m long". */
inline std::string measureAdjective(const std::string& measure) {
  if (measure == "height") return "tall";
  if (measure == "length") return "long";
  if (measure == "width") return "wide";
  if (measure == "thickness") return "thick";
  if (measure == "diameter") return "across";
  if (measure == "depth") return "deep";
  return measure;
}
/** "taller", "shorter", "longer", "wider", "narrower", "thicker", "thinner": the way a sentence says one measure changes. */
inline std::string comparativeOf(const std::string& measure, int direction) {
  if (measure == "height") return direction < 0 ? "shorter" : "taller";
  if (measure == "length") return direction < 0 ? "shorter" : "longer";
  if (measure == "width" || measure == "diameter") return direction < 0 ? "narrower" : "wider";
  if (measure == "thickness") return direction < 0 ? "thinner" : "thicker";
  if (measure == "depth") return direction < 0 ? "shallower" : "deeper";
  return direction < 0 ? "smaller" : "bigger";
}
/** "9.6 m long, 7.2 m wide and 5 m tall". */
inline std::string sizeWords(const std::vector<std::pair<std::string, double>>& sizes) {
  std::string s;
  for (std::size_t i = 0; i < sizes.size(); ++i)
    s += (i == 0 ? "" : i + 1 == sizes.size() ? " and " : ", ") + plainMetres(sizes[i].second) + " " + measureAdjective(sizes[i].first);
  return s;
}
/** The graph's measure for a person's word. */
inline std::optional<nexa::knowledge::Measure> measureOfWord(const std::string& m) {
  using nexa::knowledge::Measure;
  if (m == "length") return Measure::Length;
  if (m == "width") return Measure::Width;
  if (m == "height") return Measure::Height;
  if (m == "thickness") return Measure::Thickness;
  if (m == "diameter") return Measure::Diameter;
  return std::nullopt;
}
/** A person's word for one of the graph's measures. */
inline std::string wordOfMeasure(nexa::knowledge::Measure m) {
  using nexa::knowledge::Measure;
  switch (m) {
    case Measure::Length: return "length"; case Measure::Width: return "width"; case Measure::Height: return "height";
    case Measure::Thickness: return "thickness"; case Measure::Diameter: return "diameter";
    default: return nexa::knowledge::name(m);
  }
}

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
/**
 * The parts a phrase names: exactly by name or id first. When none is named exactly and `loose`, the parts whose name
 * and the phrase end in the same words - "the walls" for "Exterior Walls", "the exterior walls" for "Walls" (2026-10-02:
 * follow the person's meaning; a live answer names its parts its own way). Two such parts mean the caller asks which.
 */
inline std::vector<nexa::knowledge::PhysicalPart*> partsCalled(nexa::knowledge::PhysicalGraph& g, const std::string& phrase, bool loose = true) {
  std::vector<nexa::knowledge::PhysicalPart*> hits;
  for (auto& p : g.parts) if (sameWord(fold(p.name), phrase) || sameWord(fold(p.id), phrase)) hits.push_back(&p);
  if (!hits.empty() || !loose || phrase.empty()) return hits;
  const auto want = nexa::planning::vocabulary::wordsOf(phrase);
  for (auto& p : g.parts) {
    const auto have = nexa::planning::vocabulary::wordsOf(p.name);
    const std::size_t n = std::min(have.size(), want.size());
    bool agree = n > 0;
    for (std::size_t k = 1; agree && k <= n; ++k) agree = sameWord(have[have.size() - k], want[want.size() - k]);
    if (agree) hits.push_back(&p);
  }
  if (!hits.empty()) return hits;
  // the ONE part whose name holds every word said, wherever they stand (2026-10-31, the live run of the owner's exact
  // example at 07:49: the model named the store "Store Room", and "remove the store" was answered "This house has no part
  // called 'store'" with "Store Room" in the list it gave). Only when it is the only one: "add a bedroom" beside Bedroom 1
  // to 3 is a new bedroom, as before, never a question which of them was meant
  for (auto& p : g.parts) if (nexa::planning::vocabulary::holdsAll(p.name, phrase)) hits.push_back(&p);
  if (hits.size() == 1) return hits;
  hits.clear();
  // the ONE part whose name is built on the word said, with "ing" (2026-11-04, the live run of the owner's words at 04:46:
  // the model named the roof "Roofing", and "make roof flat" was read as "make Living Room flat", one letter from "room";
  // the builder had already taken the Roofing as the roof by its name). Only one word said, and only when nothing above
  // answered to it.
  if (want.size() == 1) {
    const std::string& said = want.front();
    const std::string stem = said.size() > 1 && said.back() == 's' ? said.substr(0, said.size() - 1) : said;
    for (auto& p : g.parts)
      for (const auto& h : nexa::planning::vocabulary::wordsOf(p.name))
        if (h == said + "ing" || h == stem + "ing") { hits.push_back(&p); break; }
    if (hits.size() != 1) hits.clear();
  }
  return hits;
}
/** "home" for "small two-storey family home": how a reply names the thing ("This home has no part called ..."). */
inline std::string thingWord(const nexa::knowledge::PhysicalGraph& g) {
  // the head of the name, read as the request's own reader reads it: "3 bhk duplex house facing east" is a house, never
  // "an east" (2026-10-30: the last word of the name was taken, past what ties the thing to something else, and the
  // replies said "This east has 2 floors"); the last word only when that reader finds none
  const std::string name = g.subject.empty() ? g.requested_subject : g.subject;
  std::string words;   // letters, digits, hyphens and spaces only: "House (3 BHK)" reads as "house 3 bhk"
  for (const char ch : anchor_detail::lower(name)) words += std::isalnum(static_cast<unsigned char>(ch)) || ch == '-' ? ch : ' ';
  std::string w = anchor_detail::headOf(words);
  if (w.empty()) w = nexa::planning::vocabulary::headWord(name);
  return w.empty() ? std::string("thing") : w;
}
/** Edit distance between two folded words: "roop" is one letter from "roof". */
inline std::size_t editDistance(const std::string& a, const std::string& b) {
  std::vector<std::size_t> prev(b.size() + 1), cur(b.size() + 1);
  for (std::size_t j = 0; j <= b.size(); ++j) prev[j] = j;
  for (std::size_t i = 1; i <= a.size(); ++i) {
    cur[0] = i;
    for (std::size_t j = 1; j <= b.size(); ++j) cur[j] = std::min({prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + (a[i - 1] == b[j - 1] ? 0 : 1)});
    std::swap(prev, cur);
  }
  return prev[b.size()];
}
/**
 * The one part whose name is a near miss of the phrase - one letter off for a short word, two for a longer one - by its
 * whole name or its last word, singular or plural (2026-10-02: "make the roop flat" meant the Roof). Null when no part is
 * that close, or when two are equally close: then the person is asked, never guessed for.
 */
inline const nexa::knowledge::PhysicalPart* nearestPart(const nexa::knowledge::PhysicalGraph& g, const std::string& phrase) {
  const std::string want = fold(phrase);
  if (want.size() < 3) return nullptr;
  const std::size_t allowed = want.size() <= 5 ? 1 : 2;
  // a word that is itself a kind of part is no slip for a name of another kind (2026-11-04, the live run of the owner's
  // words at 04:46: "roof" is one letter from "room", and "make roof flat" was read as "make Living Room flat")
  const std::string wantKind = nexa::planning::vocabulary::roleOfWord(want);
  const nexa::knowledge::PhysicalPart* best = nullptr; std::size_t bestD = allowed + 1; bool tie = false;
  for (const auto& p : g.parts) {
    const std::string whole = fold(p.name);
    const auto words = nexa::planning::vocabulary::wordsOf(whole);
    if (!wantKind.empty() && !words.empty()) {
      const std::string kind = nexa::planning::vocabulary::roleOfWord(words.back());
      if (!kind.empty() && kind != wantKind) continue;
    }
    std::size_t d = editDistance(want, whole);
    if (!words.empty()) {
      d = std::min(d, editDistance(want, words.back()));
      if (words.back().size() > 1 && words.back().back() == 's') d = std::min(d, editDistance(want, words.back().substr(0, words.back().size() - 1)));
    }
    if (d < bestD) { bestD = d; best = &p; tie = false; } else if (d == bestD && best && &p != best) tie = true;
  }
  return (best && bestD <= allowed && !tie) ? best : nullptr;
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
  if (left.empty() || rights.empty()) {
    // the example is built from this answer's own parts (no part names are written in this file)
    std::string words = spec.stored; for (auto& c : words) if (c == '_') c = ' ';
    a.problem = g.parts.size() >= 2 ? "say which parts, for example: the " + g.parts[0].name + " " + words + " the " + g.parts[1].name : std::string("say which parts");
    return a;
  }

  auto one = [&](const std::string& phrase, PhysicalPart*& out) -> bool {
    const auto hits = partsCalled(g, phrase);
    if (hits.empty()) {
      // name the parts that carry these words, so the person can say which one: a live answer of 2026-10-01 called its
      // storeys "Ground Floor Floors" and "First Floor Floors", and "the ground floor" matched nothing
      std::vector<std::string> similar;
      for (const auto& p : g.parts) { const std::string f = fold(p.name); if (f.find(phrase) != std::string::npos || (!f.empty() && phrase.find(f) != std::string::npos)) similar.push_back(p.name); }
      a.problem = "This " + thingWord(g) + " has no part called '" + phrase + "'.";
      if (!similar.empty()) {
        std::string list; for (const auto& n : similar) list += (list.empty() ? "" : ", ") + n;
        a.problem += " The parts with those words are: " + list + ". Say which one.";
      } else if (const auto* nearby = nearestPart(g, phrase)) a.problem += " Did you mean the " + nearby->name + "?";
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
        a.explanation.push_back(it->provenance == Provenance::Derived ? std::string("NEXA had worked this out too; it is now recorded as yours.")
                                                                       : "The model had said this too (" + std::string(name(it->provenance)) + "); it is now recorded as yours.");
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
  for (PhysicalPart* p : named) if (amendment_detail::suppliedByNexa(*p)) {
    p->provenance = Provenance::UserStated; p->source = source;
    a.explanation.push_back("The " + p->name + " was NEXA's own; you have now stated it.");
  }
  a.applied = true; a.part_id = subject->id; a.measure = "relation"; a.provenance = "user_stated";
  return a;
}

// ---- something added or counted, where a part is, what a part is (board cells C1-W1-BE / C1-W2-BE, 2026-10-02)
namespace amendment_detail {
/** "a", "an", "another", "one" .. "twelve", or a whole number in digits: a count the person gave; 0 when none. Until
 *  2026-10-24 a count had at most two digits, so "add 100 door" added one door called "100 door" (owner's run, 17:44). */
inline int countWord(const std::string& w) {
  static const std::pair<const char*, int> words[] = {{"a", 1}, {"an", 1}, {"one", 1}, {"another", 1}, {"two", 2}, {"three", 3}, {"four", 4}, {"five", 5},
                                                      {"six", 6}, {"seven", 7}, {"eight", 8}, {"nine", 9}, {"ten", 10}, {"eleven", 11}, {"twelve", 12}};
  for (const auto& [k, v] : words) if (w == k) return v;
  if (!w.empty() && w.size() <= 6 && std::all_of(w.begin(), w.end(), [](unsigned char c) { return std::isdigit(c) != 0; })) return std::stoi(w);
  return 0;
}
inline std::vector<std::string> wordsIn(const std::string& folded) {
  std::vector<std::string> out; std::string cur;
  for (char c : folded) { if (c == ' ') { if (!cur.empty()) out.push_back(cur); cur.clear(); } else cur += c; }
  if (!cur.empty()) out.push_back(cur);
  return out;
}
inline std::string joinWords(const std::vector<std::string>& w, std::size_t from, std::size_t to) {
  std::string s; for (std::size_t i = from; i < to && i < w.size(); ++i) s += (s.empty() ? "" : " ") + w[i];
  return s;
}
inline bool oneOf(const std::string& w, std::initializer_list<const char*> list) { for (const char* x : list) if (w == x) return true; return false; }
/** The side of the thing a phrase names - front, back, rear, left, right, or a compass point - or empty (N8 step 5). */
inline std::string sideWordIn(const std::vector<std::string>& words) {
  for (const auto& w : words) if (oneOf(w, {"front", "back", "rear", "left", "right", "north", "south", "east", "west"})) return w == "rear" ? std::string("back") : w;
  return {};
}
/** "at the back", "at the front", "on the left side", "on the north side". */
inline std::string sidePhrase(const std::string& side) {
  return side == "front" || side == "back" ? "at the " + side : "on the " + side + " side";
}
inline std::string nameOf(const nexa::knowledge::PhysicalGraph& g, const std::string& id) { const auto* p = g.part(id); return p ? p->name : id; }
inline std::string partNames(const nexa::knowledge::PhysicalGraph& g) {
  std::string s; for (const auto& p : g.parts) s += (s.empty() ? "" : ", ") + p.name;
  return s;
}
/** "the Ground Floor or the First Floor", "the Walls". */
inline std::string namesJoined(const nexa::knowledge::PhysicalGraph& g, const std::vector<std::string>& ids, const char* last = " or ") {
  std::string s;
  for (std::size_t i = 0; i < ids.size(); ++i) s += (i == 0 ? "" : i + 1 == ids.size() ? last : ", ") + std::string("the ") + nameOf(g, ids[i]);
  return s;
}
inline std::string capitalised(std::string s) { if (!s.empty()) s[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(s[0]))); return s; }
/** "window" -> "windows", "chimney" -> "chimneys", "balcony" -> "balconies"; a word already ending in s is kept. */
inline std::string plural(std::string w) {
  for (auto& c : w) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  if (w.empty()) return w;
  const auto vowel = [](char c) { return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u'; };
  if (w.size() >= 2 && w.back() == 'y' && !vowel(w[w.size() - 2])) return w.substr(0, w.size() - 1) + "ies";
  if (w.size() >= 2 && w.compare(w.size() - 2, 2, "ss") == 0) return w + "es";
  if (w.back() == 's') return w;
  if (w.back() == 'x' || (w.size() >= 2 && (w.compare(w.size() - 2, 2, "ch") == 0 || w.compare(w.size() - 2, 2, "sh") == 0))) return w + "es";
  return w + "s";
}
/** "windows" -> "window", "balconies" -> "balcony", "boxes" -> "box"; a word already in one is kept ("glass"). */
inline std::string singular(std::string w) {
  for (auto& c : w) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  auto endsWith = [&](const char* tail) { const std::string t = tail; return w.size() > t.size() && w.compare(w.size() - t.size(), t.size(), t) == 0; };
  if (endsWith("ies")) return w.substr(0, w.size() - 3) + "y";
  if (endsWith("sses") || endsWith("xes") || endsWith("ches") || endsWith("shes")) return w.substr(0, w.size() - 2);
  if (endsWith("s") && !endsWith("ss")) return w.substr(0, w.size() - 1);
  return w;
}
/** "1 door", "5 windows"; one of a part named in the plural is said in the singular, "1 door" for the Doors, never
 *  "1 doors" (owner's run of 2026-10-24 17:44). */
inline std::string howMany(int n, const std::string& name) {
  std::string one = name; for (auto& c : one) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  if (n == 1 && derive_detail::soundsPlural(name)) one = singular(one);
  return std::to_string(n) + " " + (n == 1 ? one : plural(name));
}
/** What a part is, in the words a person uses (owner ruling 2026-10-02: no "role", "level", "circulation"); the words are the construction vocabulary's. */
inline std::string plainRole(nexa::knowledge::PartRole r, bool many = false) { return nexa::planning::vocabulary::plainRoleWords(nexa::knowledge::name(r), many); }
/** "floor", "floors": the bare word for a part with the role level (or space), from the construction vocabulary. */
inline std::string levelWord(bool many) { return nexa::planning::vocabulary::plainRoleNoun("level", many); }
/** A word NEXA knows for a kind of part that is a letter or two from `word` ("chiminey" -> "chimney"); empty when the
 *  word is known, too short, or nothing is that close - a tie is never guessed at (2026-10-18). */
inline std::string nearestPartWord(const std::string& word) {
  const std::string w = fold(word);
  if (w.size() < 4 || !nexa::planning::vocabulary::roleOfWord(w).empty()) return {};
  const std::size_t allowed = w.size() <= 5 ? 1 : 2;
  std::string best; std::size_t bestD = allowed + 1; bool tie = false;
  for (const auto& [known, role] : nexa::planning::vocabulary::partWords()) {
    const std::size_t d = editDistance(w, known);
    if (d < bestD) { bestD = d; best = known; tie = false; } else if (d == bestD && known != best) tie = true;
  }
  return bestD <= allowed && !tie ? best : std::string();
}
/** `sentence` with its first whole word equal to `from` (any case) replaced by `to`; empty when the word is not in it. */
inline std::string replaceWord(const std::string& sentence, const std::string& from, const std::string& to) {
  std::string low; for (unsigned char c : sentence) low += static_cast<char>(std::tolower(c));
  const std::string want = fold(from);
  for (std::size_t at = low.find(want); at != std::string::npos; at = low.find(want, at + 1)) {
    const bool startOk = at == 0 || !std::isalnum(static_cast<unsigned char>(low[at - 1]));
    const bool endOk = at + want.size() == low.size() || !std::isalnum(static_cast<unsigned char>(low[at + want.size()]));
    if (startOk && endOk) return sentence.substr(0, at) + to + sentence.substr(at + want.size());
  }
  return {};
}
/** An id for a new part, unique among parts and systems: "chimney", then "chimney_2". */
inline std::string newPartId(const nexa::knowledge::PhysicalGraph& g, const std::string& name) {
  std::string base = nexa::planning::vocabulary::slugify(name);
  if (base.empty()) base = "part";
  std::string id = base;
  for (int n = 2; g.part(id) || g.system(id); ++n) id = base + "_" + std::to_string(n);
  return id;
}
inline std::vector<std::string> levelIds(const nexa::knowledge::PhysicalGraph& g) {
  std::vector<std::string> out; for (const auto& p : g.parts) if (p.role == nexa::knowledge::PartRole::Level) out.push_back(p.id);
  return out;
}
/** The floors in their order from the ground: by the order their names carry (Ground 0, First 1, ...), else as listed. */
inline std::vector<std::string> levelsFromTheGround(const nexa::knowledge::PhysicalGraph& g) {
  const auto levels = levelIds(g);
  std::vector<std::pair<double, std::string>> ordered;
  for (std::size_t i = 0; i < levels.size(); ++i) { const auto o = nexa::planning::vocabulary::storeyOrdinal(g.part(levels[i])->name); ordered.push_back({o ? *o : static_cast<double>(i), levels[i]}); }
  std::stable_sort(ordered.begin(), ordered.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
  std::vector<std::string> out; for (const auto& [o, id] : ordered) out.push_back(id);
  return out;
}
inline std::string ordinalDigits(int n) { const int r = n % 100; return std::to_string(n) + (r >= 11 && r <= 13 ? "th" : n % 10 == 1 ? "st" : n % 10 == 2 ? "nd" : n % 10 == 3 ? "rd" : "th"); }
/** A phrase that names a floor by its order - "first floor", "1st floors", "2nd floor", "ground floor", "upstairs",
 *  "top floor": that floor's id. A floor whose name carries the order said wins; else the storey counted from the
 *  ground, and `note` says so in plain words ("the 2nd floor counted from the ground is the First Floor"). Empty when
 *  the phrase names no floor, or "upstairs" with more than two floors (that is asked). */
/** The word for a floor, or a slip of one letter in it ("fllor", "flor", "floot" for "floor"; the owner's run of 2026-11-07
 *  17:47 typed "remove 1st fllor" and was told there was no such part). A slip is of a word of four letters or more. */
inline bool isLevelWordOrSlip(const std::string& x) {
  if (oneOf(x, {"level", "levels", "upstairs", "downstairs"}) || x == levelWord(false) || x == levelWord(true) || nexa::planning::vocabulary::meansTheLevels(x)) return true;
  for (const std::string& lw : {levelWord(false), levelWord(true)}) if (x.size() >= 4 && lw.size() >= 4 && editDistance(x, lw) == 1) return true;
  return false;
}
/** A word that can stand in a phrase naming a floor alone: its order ("1st", "first", "ground", "top"), the word for a floor
 *  (or a slip of it), or "the". */
inline bool floorPhraseWord(const std::string& x) {
  return x == "the" || isLevelWordOrSlip(x) || nexa::planning::vocabulary::storeyOrdinal(x).has_value();
}
inline std::string levelForPhrase(const nexa::knowledge::PhysicalGraph& g, const std::string& phrase, std::string& note) {
  namespace voc = nexa::planning::vocabulary;
  const auto ordered = levelsFromTheGround(g);
  if (ordered.empty()) return {};
  const auto words = wordsIn(fold(phrase));
  const bool floorWord = std::any_of(words.begin(), words.end(), [](const std::string& x) { return isLevelWordOrSlip(x); });
  if (!floorWord) return {};
  const std::string said = fold(phrase);
  for (const auto& id : ordered) { const std::string nm = fold(g.part(id)->name); if (nm == said || nm + "s" == said || plural(nm) == said) return id; }
  for (const auto& x : words) {
    if (x == "downstairs") return ordered.front();
    if (x == "upstairs") return ordered.size() == 2 ? ordered.back() : std::string();
  }
  const std::optional<double> o = voc::storeyOrdinal(phrase);
  if (!o) return {};
  for (const auto& id : ordered) { const auto lo = voc::storeyOrdinal(g.part(id)->name); if (lo && *lo == *o) return id; }
  if (*o >= 100) return ordered.back();
  const int idx = static_cast<int>(*o) - 1;
  if (idx < 0 || idx >= static_cast<int>(ordered.size())) return {};
  note = "The " + ordinalDigits(static_cast<int>(*o)) + " " + levelWord(false) + " counted from the ground is the " + g.part(ordered[static_cast<std::size_t>(idx)])->name + ".";
  return ordered[static_cast<std::size_t>(idx)];
}
/** "the floors", "both floors": a phrase that means the floors themselves, whatever else this answer calls "Floors". */
inline bool meansTheFloors(const std::string& phrase) { return nexa::planning::vocabulary::meansTheLevels(phrase); }
/** Where an opening can go when the person did not say: the solid parts the openings already pass through or are mounted in
 *  (a floor the model put them in is where they are, not what they are in - 2026-10-15), else the parts named as walls. */
inline std::vector<std::string> wallsFor(const nexa::knowledge::PhysicalGraph& g) {
  using namespace nexa::knowledge;
  std::vector<std::string> out;
  auto keep = [&](const std::string& id) { const auto* h = g.part(id); if (h && (h->role == PartRole::StructuralElement || h->role == PartRole::Unknown) && std::find(out.begin(), out.end(), id) == out.end()) out.push_back(id); };
  for (const auto& p : g.parts) if (p.role == PartRole::Opening) {
    for (const auto& r : g.relationships) if (r.type == RelationType::OpensThrough && r.from == p.id) keep(r.to);
    if (!p.parent.empty()) keep(p.parent);
  }
  if (out.empty())
    for (const auto& p : g.parts)
      if ((p.role == PartRole::StructuralElement || p.role == PartRole::Unknown) && nexa::planning::vocabulary::namesWalls(p.name + " " + p.id)) keep(p.id);
  return out;
}
/** Whether following parents up from `from` reaches `target`. */
inline bool reaches(const nexa::knowledge::PhysicalGraph& g, std::string from, const std::string& target) {
  std::set<std::string> seen;
  while (!from.empty() && seen.insert(from).second) { if (from == target) return true; const auto* p = g.part(from); if (!p) break; from = p->parent; }
  return false;
}

/** How a part sits against the part the person put it in, on or between - by what the part is and the word they used. */
struct Placement { nexa::knowledge::RelationType type = nexa::knowledge::RelationType::AttachedTo; bool from_part = true; bool mounted_in_host = false; };
inline std::optional<Placement> placementOf(nexa::knowledge::PartRole part, nexa::knowledge::PartRole host, const std::string& prep) {
  using nexa::knowledge::PartRole; using nexa::knowledge::RelationType;
  const bool in = oneOf(prep, {"in", "into", "inside", "within"});
  const bool on = oneOf(prep, {"on", "onto", "upon"});
  const bool over = oneOf(prep, {"above", "over"});
  const bool under = oneOf(prep, {"under", "below", "beneath", "underneath"});
  if (oneOf(prep, {"between", "connecting", "joining"})) return Placement{RelationType::Connects, true, false};
  // a door or a window in a wall is an opening THROUGH it, mounted in it
  if (part == PartRole::Opening && (in || on || oneOf(prep, {"through", "at"}))) return Placement{RelationType::OpensThrough, true, true};
  // a room, a staircase or equipment on a floor is held by that floor; a room is mounted in its floor
  if ((part == PartRole::Space || part == PartRole::Circulation || part == PartRole::Equipment) && host == PartRole::Level && (in || on || prep == "at"))
    return Placement{RelationType::Contains, false, part == PartRole::Space};
  if (part == PartRole::Level && host == PartRole::Level && (on || over)) return Placement{RelationType::Above, true, false};
  if (part == PartRole::Level && host == PartRole::Level && under) return Placement{RelationType::Below, true, false};
  // above a floor is a place, not a load: "the roof above the first floor" (a floor carries nothing - storey_envelope gate)
  if (host == PartRole::Level && over) return Placement{RelationType::Above, true, false};
  if (in) return Placement{RelationType::Contains, false, false};
  if (on || over) return Placement{RelationType::Supports, false, false};
  if (under) return Placement{RelationType::Supports, true, false};
  if (oneOf(prep, {"to", "at", "through"})) return Placement{RelationType::AttachedTo, true, false};
  return std::nullopt;
}

/** What recording a person's relation did; `was` is the provenance of an equal statement it replaced. */
struct EdgeOutcome { bool already_theirs = false, replaced = false; nexa::knowledge::Provenance was = nexa::knowledge::Provenance::Unknown; };
/**
 * One relation the PERSON states, recorded as amendRelationImpl records one: an equal statement by anyone else is
 * replaced by the person's (never relabelled), the opposite of a one-way relation is removed, and `notes` say so.
 */
inline EdgeOutcome personEdge(nexa::knowledge::PhysicalGraph& g, nexa::knowledge::RelationType type, const std::string& from, const std::string& to,
                              const std::string& source, std::vector<std::string>& notes) {
  using namespace nexa::knowledge;
  EdgeOutcome out;
  PhysicalRelation r; r.type = type; r.from = from; r.to = to; r.provenance = Provenance::UserStated; r.source = source;
  const RelationSpec& spec = specOf(type);
  const CanonicalEdge want = canonicalEdge(r);
  const CanonicalEdge opposite{want.type, want.to, want.from};
  for (auto it = g.relationships.begin(); it != g.relationships.end();) {
    const CanonicalEdge have = canonicalEdge(*it);
    if (have == want) {
      if (it->provenance == Provenance::UserStated) { out.already_theirs = true; ++it; continue; }
      out.replaced = true; out.was = it->provenance; it = g.relationships.erase(it); continue;
    }
    if (spec.one_way && !spec.symmetric && have == opposite) {
      std::string words = spec.stored; for (auto& c : words) if (c == '_') c = ' ';
      notes.push_back("Removed the opposite statement that the " + nameOf(g, it->from) + " " + words + " the " + nameOf(g, it->to) + ": both cannot be true.");
      it = g.relationships.erase(it); continue;
    }
    ++it;
  }
  if (!out.already_theirs) g.relationships.push_back(r);
  return out;
}
/**
 * The person said `partId` is in `hostId`: it is mounted there now. A different mount is replaced and said, and a
 * statement by anyone else that another part holds it is removed, since it would contradict where it now is.
 */
inline void mountIn(nexa::knowledge::PhysicalGraph& g, const std::string& partId, const std::string& hostId, std::vector<std::string>& notes) {
  using namespace nexa::knowledge;
  PhysicalPart* p = nullptr; for (auto& q : g.parts) if (q.id == partId) p = &q;
  if (!p || p->parent == hostId) return;
  const std::string old = p->parent;
  p->parent = hostId;
  if (!old.empty() && g.part(old)) notes.push_back("It was in the " + nameOf(g, old) + " before.");
  for (auto it = g.relationships.begin(); it != g.relationships.end();) {
    if (it->type == RelationType::Contains && it->to == partId && it->provenance != Provenance::UserStated && !reaches(g, hostId, it->from)) { it = g.relationships.erase(it); continue; }
    ++it;
  }
}
/** "a window", "an opening". */
inline std::string withArticle(const std::string& word) {
  const char c = word.empty() ? 'x' : static_cast<char>(std::tolower(static_cast<unsigned char>(word[0])));
  return std::string(c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u' ? "an " : "a ") + word;
}
/** ", for example: add a window in the Walls" - from this answer's own parts, an opening in a part named as a wall first
 *  (2026-10-30: the model hung a Window under the Foundation and the example read "add a Window in the Foundation");
 *  empty when it has no placed opening. */
inline std::string exampleOfAdding(const nexa::knowledge::PhysicalGraph& g) {
  const nexa::knowledge::PhysicalPart* first = nullptr;
  for (const auto& p : g.parts)
    if (p.role == nexa::knowledge::PartRole::Opening && !p.parent.empty() && g.part(p.parent)) {
      if (nexa::planning::vocabulary::namesWalls(nameOf(g, p.parent) + " " + p.parent)) return ", for example: add " + withArticle(p.name) + " in the " + nameOf(g, p.parent);
      if (!first) first = &p;
    }
  return first ? ", for example: add " + withArticle(first->name) + " in the " + nameOf(g, first->parent) : std::string{};
}
/** Where each standing copy of `partId` is, by the builder's own rule (planning/opening_copies.hpp): the storey's id and
 *  the person's word for the side. Every opening part is laid out, because the windows share one turn of the sides. */
struct CopyWhere { std::string level, side; };
inline std::vector<CopyWhere> copiesOf(const nexa::knowledge::PhysicalGraph& g, const std::string& partId) {
  using namespace nexa::knowledge;
  const auto levels = levelsFromTheGround(g);
  std::vector<nexa::planning::OpeningCopies> all;
  for (const auto& q : g.parts) {
    if (q.role != PartRole::Opening) continue;
    nexa::planning::OpeningCopies oc; oc.part_id = q.id; oc.kind = nexa::planning::openingKindOfName(q.name + " " + q.id);
    const bool byConvention = !q.count_stated && q.count <= 1;
    oc.copies = std::clamp(byConvention ? nexa::planning::conventionalCount(oc.kind, levels.size()) : q.count, 1, 24);
    for (const auto& pl : q.placed) oc.placed.push_back({pl.count, pl.level, pl.side});
    for (const auto& pl : q.taken) oc.taken.push_back({pl.count, pl.level, pl.side});
    all.push_back(oc);
  }
  std::vector<CopyWhere> out;
  for (const auto& at : nexa::planning::placeOpeningCopies(all, levels))
    if (at.part_id == partId) out.push_back({at.level >= 0 && at.level < static_cast<int>(levels.size()) ? levels[static_cast<std::size_t>(at.level)] : std::string(), nexa::planning::wordOfSide(at.side)});
  return out;
}
/** "on the Ground Floor at the front". */
inline std::string whereCopy(const nexa::knowledge::PhysicalGraph& g, const CopyWhere& c) {
  return (c.level.empty() ? std::string() : "on the " + nameOf(g, c.level) + " ") + sidePhrase(c.side);
}
/** "Ground Floor: front, back; First Floor: left" - where the copies are, floor by floor. */
inline std::string whereCopies(const nexa::knowledge::PhysicalGraph& g, const std::vector<CopyWhere>& copies) {
  std::string out;
  for (const auto& level : levelsFromTheGround(g)) {
    std::vector<std::string> sides;
    for (const auto& c : copies) if (c.level == level) sides.push_back(c.side);
    if (sides.empty()) continue;
    std::string list; for (std::size_t k = 0; k < sides.size(); ++k) list += (k == 0 ? "" : ", ") + sides[k];
    out += (out.empty() ? "" : "; ") + nameOf(g, level) + ": " + list;
  }
  return out;
}

/**
 * Floors added on top of the thing (2026-10-30, the owner's requirement: "add a fourth floor" extends the current house and
 * is priced before it is built; until then every added floor was refused). The inverse of a floor taken away, one generic
 * operation on the understanding:
 *   - each new floor goes on top, named by its place from the ground as NEXA names the floors it adds (planning/vocabulary
 *     storeyNameFor), unless a floor already has that name, and said ABOVE the floor below it when the floors' order is
 *     given by relations (otherwise their names order them, as before);
 *   - a way up joins each new floor to the one below when the thing already has a way between floors (the way's own
 *     kind, as the model or NEXA named it); a thing of one floor gets its first way up from completion, as any two-floor
 *     thing does;
 *   - every room keeps the floor it stands on now (the plan's own record of where it was built): its floor becomes its
 *     parent, and a grouping the model held it in is no longer its holder - so adding a floor moves no room nobody named;
 *   - the person's word on how many floors there are now wins over the first sentence's (`level_count_said`).
 * The new floors are open: no room is put on them, and that is said. `built`: how the thing stands now (null: rooms are
 * left to be placed as before, and that is said).
 */
inline void addFloorsOnTop(nexa::knowledge::PhysicalGraph& g, int count, const std::string& sentence, const BuiltSizes* built, Amendment& a) {
  using namespace nexa::knowledge;
  namespace voc = nexa::planning::vocabulary;
  const std::string source = std::string(kSaidByThePerson) + "\"" + sentence + "\"";
  const auto before = levelsFromTheGround(g);
  if (before.empty()) { a.problem = "This " + thingWord(g) + " has no " + levelWord(false) + " to add another above."; return; }
  auto isLevel = [&](const std::string& id) { const PhysicalPart* p = g.part(id); return p && p->role == PartRole::Level; };
  bool orderedByRelations = false;
  for (const auto& r : g.relationships) if ((r.type == RelationType::Above || r.type == RelationType::Below) && isLevel(r.from) && isLevel(r.to)) orderedByRelations = true;
  // every room on the floor it stands on now
  std::vector<std::string> keptOnTheirFloor;
  if (built)
    for (auto& p : g.parts) {
      if (p.role != PartRole::Space) continue;
      const PhysicalPart* parent = g.part(p.parent);
      if (parent && (parent->role == PartRole::Level || parent->role == PartRole::Space)) continue;
      bool held = false;
      for (const auto& r : g.relationships) if (r.type == RelationType::Contains && r.to == p.id) { const PhysicalPart* h = g.part(r.from); if (h && (h->role == PartRole::Level || h->role == PartRole::Space)) held = true; }
      if (held) continue;
      const auto it = built->find(p.id);
      if (it == built->end() || it->second.storey.empty() || !isLevel(it->second.storey)) continue;
      p.parent = it->second.storey;
      const std::string roomId = p.id, floorId = it->second.storey;
      g.relationships.erase(std::remove_if(g.relationships.begin(), g.relationships.end(), [&](const PhysicalRelation& r) {
        return r.type == RelationType::Contains && r.to == roomId && r.from != floorId; }), g.relationships.end());
      keptOnTheirFloor.push_back(roomId);
    }
  const PhysicalPart* way = nullptr;
  for (const auto& p : g.parts) if (p.role == PartRole::Circulation) { way = &p; break; }
  const PhysicalPart wayKind = way ? *way : PhysicalPart{};
  const bool hasWay = way != nullptr && before.size() >= 2;
  std::vector<std::string> added, ways;
  std::string below = before.back();
  const PhysicalPart topFloor = *g.part(below);
  for (int k = 0; k < count; ++k) {
    const int place = static_cast<int>(before.size()) + k;   // its place from the ground: 0 is the floor people enter
    std::string name = voc::storeyNameFor(place);
    for (const auto& p : g.parts) if (p.role == PartRole::Level && voc::wordsOf(p.name) == voc::wordsOf(name)) { name = topFloor.name + " " + std::to_string(k + 2); break; }
    PhysicalPart floor;
    floor.id = newPartId(g, name); floor.name = name; floor.role = PartRole::Level; floor.count = 1;
    floor.system = topFloor.system; floor.parent = topFloor.parent;
    floor.provenance = Provenance::UserStated; floor.source = source;
    g.parts.push_back(floor);
    // it stands on what the floor below it stands on (2026-10-30, checkpoint A, finding A1: a floor added on the frozen
    // two-storey home stood on nothing, and the gate refused it - "no chain of 'supports' leads from the top storey down to
    // the foundation"): what supports the floor below supports it too; a floor that is held by the floor beneath it is
    // held the same way, by the floor beneath it now. Nothing is supposed where the floor below has no support said:
    // completion decides that, as it does for the first floor.
    {
      std::vector<std::string> holders;
      for (const auto& r : g.relationships)
        if (r.type == RelationType::Supports && r.to == below) {
          const std::string holder = isLevel(r.from) ? below : r.from;
          if (std::find(holders.begin(), holders.end(), holder) == holders.end()) holders.push_back(holder);
        }
      for (const auto& holder : holders) {
        PhysicalRelation r; r.from = holder; r.to = floor.id; r.type = RelationType::Supports; r.provenance = Provenance::Derived;
        r.source = source + "; it stands on what the " + levelWord(false) + " below it stands on";
        g.relationships.push_back(r);
      }
    }
    if (orderedByRelations) {
      PhysicalRelation r; r.from = floor.id; r.to = below; r.type = RelationType::Above; r.provenance = Provenance::UserStated; r.source = source;
      g.relationships.push_back(r);
    }
    if (hasWay) {
      PhysicalPart up;
      // named with its own kind last ("Second Floor staircase"): a name read by its last word, as every name is, must not
      // read as a floor (2026-10-30: "staircase to the Second Floor" was taken for a fourth floor by its last word, and the
      // gate refused three floors that were four)
      up.name = name + " " + wayKind.name; up.id = newPartId(g, up.name); up.role = PartRole::Circulation; up.count = 1;
      up.system = wayKind.system; up.parent = wayKind.parent; up.material = wayKind.material; up.shape = wayKind.shape;
      up.provenance = Provenance::Derived; up.source = source + "; a new " + levelWord(false) + " needs a way up to it";
      g.parts.push_back(up);
      for (const std::string& end : {below, floor.id}) {
        PhysicalRelation r; r.from = up.id; r.to = end; r.type = RelationType::Connects; r.provenance = Provenance::Derived; r.source = up.source;
        g.relationships.push_back(r);
      }
      ways.push_back(up.id);
    }
    added.push_back(floor.id);
    below = floor.id;
  }
  const int now = static_cast<int>(before.size()) + count;
  g.level_count_said = now;
  std::vector<std::string> all = before; all.insert(all.end(), added.begin(), added.end());
  // namesJoined says each name with its "the" ("the Second Floor and the Third Floor")
  std::string said = "Added " + namesJoined(g, added, " and ") + " above the " + topFloor.name;
  if (!ways.empty()) said += ", with " + namesJoined(g, ways, " and ") + " from the " + levelWord(false) + " below";
  said += ". There are now " + std::to_string(now) + " " + levelWord(true) + ": " + namesJoined(g, all, " and ") + ".";
  a.explanation.push_back(said);
  if (!keptOnTheirFloor.empty())
    a.explanation.push_back("Every " + voc::plainRoleNoun("space", false) + " stays on the " + levelWord(false) + " it is on; the new " + levelWord(count != 1) + " " + (count != 1 ? "are" : "is") + " open, with no "
                            + voc::plainRoleNoun("space", true) + " on " + (count != 1 ? "them" : "it") + " until you add some.");
  else
    a.explanation.push_back("The new " + levelWord(count != 1) + " " + (count != 1 ? "are" : "is") + " open, with no " + voc::plainRoleNoun("space", true) + " on " + (count != 1 ? "them" : "it") + " until you add some.");
  a.applied = true; a.part_id = added.front(); a.measure = "added"; a.provenance = "user_stated";
}
}  // namespace amendment_detail

/**
 * A person adds something, or says how many there are:
 *   "add a door in the walls"            a door in the walls - one more, when a door is already there
 *   "add four windows in the walls"      four more windows where the windows are
 *   "put a chimney on the roof"          a new part the roof carries
 *   "add a staircase connecting the ground floor and the first floor"
 *   "there are six windows"              the number, as the person states it
 * What a word names - a door is an opening, a bedroom is a room - is NEXA's knowledge (planning/vocabulary roleOfWord),
 * never a question. Where the thing goes is asked only when NEXA cannot tell: the one wall an opening can go in, the one
 * floor, the only two floors a staircase can join settle it (owner ruling 2026-10-02: ask only what cannot be worked
 * out). Adding a whole floor changes what was asked for and is refused in plain words; taking a part away is a change
 * to a built home (N8) and is refused too. `understood` is false when the sentence is not one of these forms, and the
 * graph is changed only when `applied` is true.
 */
inline Amendment amendAddImpl(nexa::knowledge::PhysicalGraph& g, const std::string& sentence, const BuiltSizes* built = nullptr) {
  using namespace nexa::knowledge;
  using namespace amendment_detail;
  namespace voc = nexa::planning::vocabulary;
  Amendment a;
  // What is said after the instruction to restate it is not part of what is added (2026-11-04, the owner's run of
  // 2026-10-31 17:49: "i want to create one more floor , means total 2 floor"): the instruction is read up to the clause
  // that restates it, and a total said there is held against what the change makes.
  std::string instruction = sentence; int totalSaid = 0; std::string totalOf;
  {
    std::size_t cut = std::string::npos;
    for (std::size_t k = 0; k < sentence.size() && cut == std::string::npos; ++k) {
      if (sentence[k] != ',' && sentence[k] != ';') continue;
      const auto r = wordsIn(fold(sentence.substr(k + 1)));
      const bool restates = !r.empty() && (oneOf(r[0], {"means", "meaning", "ie", "total", "making"})
                                           || (r.size() > 1 && ((r[0] == "i" && r[1] == "e") || (r[0] == "that" && r[1] == "is") || (r[0] == "in" && r[1] == "total")
                                                                || (r[0] == "so" && oneOf(r[1], {"total", "in"})) || (r[0] == "which" && oneOf(r[1], {"makes", "is", "means"})))));
      if (!restates) continue;
      cut = k;
      for (std::size_t j = 0; j + 1 < r.size(); ++j) {
        if (r[j] == "total" && countWord(r[j + 1]) > 0) { totalSaid = countWord(r[j + 1]); if (j + 2 < r.size()) totalOf = r[j + 2]; break; }
        if (countWord(r[j]) > 0 && j + 2 < r.size() && r[j + 2] == "in" && j + 3 < r.size() && r[j + 3] == "total") { totalSaid = countWord(r[j]); totalOf = r[j + 1]; break; }
      }
    }
    if (cut != std::string::npos) instruction = sentence.substr(0, cut);
  }
  // a word glued to a number is two words (the owner's run of 2026-10-31 17:48: "add 1floor more" was added as a part
  // called "1floor more", on the roof); an ordinal ("1st", "2nd") is one
  std::vector<std::string> w;
  for (const auto& t : wordsIn(fold(instruction))) {
    std::size_t k = 1;
    while (k < t.size() && (std::isdigit(static_cast<unsigned char>(t[k])) != 0) == (std::isdigit(static_cast<unsigned char>(t[0])) != 0)) ++k;
    const std::string lead = t.substr(0, k), rest = t.substr(std::min(k, t.size()));
    if (rest.empty() || (std::isdigit(static_cast<unsigned char>(t[0])) && oneOf(rest, {"st", "nd", "rd", "th"}))) { w.push_back(t); continue; }
    w.push_back(lead); w.push_back(rest);
  }
  std::size_t i = 0;
  // how a person opens a request ("please", "can you", "i want to", "i would like to", "we need") is not what is asked
  while (i < w.size() && oneOf(w[i], {"please", "kindly", "pls", "plz", "can", "could", "you", "now", "also", "and", "then", "just",
                                      "i", "we", "want", "wanted", "wanna", "would", "like", "need", "to", "let", "lets", "us", "me"})) ++i;
  if (i >= w.size()) return a;
  bool adding = false;
  // "create one more floor", "build another bedroom", "make 2 more windows": a word for making with "more" or "another"
  // after it adds to the thing; without one it is a new thing to make, or a change of what stands ("make the roof flat")
  auto moreAhead = [&](std::size_t k) {
    return k < w.size() && (oneOf(w[k], {"another", "more", "extra", "additional"})
                            || (countWord(w[k]) > 0 && k + 1 < w.size() && oneOf(w[k + 1], {"more", "extra", "additional"})));
  };
  if (w[i] == "add") { adding = true; ++i; }
  else if (oneOf(w[i], {"create", "build", "construct", "make", "include"}) && moreAhead(i + 1)) { adding = true; ++i; }
  // "put a chimney on the roof" adds one; "put the door beside the window" moves a part, which is not this
  else if (w[i] == "put" && i + 1 < w.size() && (countWord(w[i + 1]) > 0 || oneOf(w[i + 1], {"more", "some", "extra", "something", "anything"}))) { adding = true; ++i; }
  else if (i + 1 < w.size() && w[i] == "there" && oneOf(w[i + 1], {"is", "are"})) i += 2;
  else if (i + 2 < w.size() && w[i] == "there" && w[i + 1] == "should" && w[i + 2] == "be") i += 3;
  else return a;
  // "add 0.5 m to the height of the walls" adds nothing: it is a change of size, for the sentence reader below (a number
  // followed by a unit or another number is an amount, never a count of parts)
  if (adding && i + 1 < w.size() && std::all_of(w[i].begin(), w[i].end(), [](unsigned char c) { return std::isdigit(c) != 0; })
      && (std::all_of(w[i + 1].begin(), w[i + 1].end(), [](unsigned char c) { return std::isdigit(c) != 0; })
          || oneOf(w[i + 1], {"m", "cm", "mm", "metre", "metres", "meter", "meters", "centimetre", "centimetres", "centimeter", "centimeters", "millimetre", "millimetres", "ft", "feet", "foot", "inch", "inches", "percent"})))
    return a;
  a.understood = true; a.reply_is_final = true;

  // how many: a number, "a", "another"; "more" or "some" with no number leaves the number open
  int count = 0; std::string countSaid; bool vague = false, definite = false;
  if (i < w.size()) { count = countWord(w[i]); if (count > 0) countSaid = w[i++]; }
  if (i < w.size() && oneOf(w[i], {"no", "zero"})) { a.problem = "To take something away, say remove and what, for example: remove the " + joinWords(w, i + 1, w.size()) + "."; a.suggestion = "remove the " + joinWords(w, i + 1, w.size()); return a; }
  while (i < w.size() && oneOf(w[i], {"more", "some", "extra", "the", "new", "few", "several"})) { if (w[i] == "the") definite = true; else if (w[i] != "extra" && w[i] != "new") vague = true; ++i; }
  static const char* const kPlaces[] = {"through", "into", "in", "inside", "within", "on", "onto", "upon", "to", "under", "below", "beneath", "underneath",
                                        "above", "over", "between", "connecting", "joining", "at"};
  auto isPlace = [&](const std::string& word) { for (const char* p : kPlaces) if (word == p) return true; return false; };
  std::size_t at = w.size();
  for (std::size_t k = i; k < w.size(); ++k) if (isPlace(w[k])) { at = k; break; }
  // a number after the thing is its count too: "add window 2" is two windows, not a part called "window 2" (the
  // owner's run of 2026-10-19 13:04 made a part of that name); "a"/"an"/"another"/"one" after a thing are not counts
  std::size_t thingEnd = at;
  // "more", "again", "too" after the thing say how it is added, not what it is ("add 1 floor more", the owner's run of
  // 2026-10-31 17:48, read as a thing called "floor more")
  while (thingEnd > i + 1 && oneOf(w[thingEnd - 1], {"more", "extra", "additional", "again", "too", "also", "please", "now"})) --thingEnd;
  if (count == 0 && thingEnd > i + 1) {
    const int trailing = countWord(w[thingEnd - 1]);
    if (trailing > 1 || (trailing == 1 && std::isdigit(static_cast<unsigned char>(w[thingEnd - 1][0])))) { count = trailing; countSaid = w[thingEnd - 1]; --thingEnd; }
  }
  // "add a window upstairs", "add 2 windows downstairs": the floor is said inside the thing, with no place word
  std::string floorInTheThing, floorInTheThingNote;
  if (thingEnd > i + 1 && oneOf(w[thingEnd - 1], {"upstairs", "downstairs"})) {
    floorInTheThing = levelForPhrase(g, w[thingEnd - 1], floorInTheThingNote);
    if (!floorInTheThing.empty()) --thingEnd;
  }
  const std::string thing = phraseOf(joinWords(w, i, thingEnd));
  const std::string prep = at < w.size() ? w[at] : std::string();
  // "add door in back" is "a door" (owner's run 2026-10-19 18:51 read "You asked to add door"); a plural keeps its words
  const bool thingIsPlural = !thing.empty() && thing.back() == 's' && plural(voc::headWord(thing)) == voc::headWord(thing);
  const std::string asked = adding ? "You asked to add " + (countSaid.empty() ? (thingIsPlural ? thing : withArticle(thing)) : countSaid + " " + thing)
                                   : "You said there " + std::string(count > 1 ? "are " : "is ") + (countSaid.empty() ? std::string() : countSaid + " ") + thing;
  if (thing.empty()) { a.problem = "Say what to add and where it goes" + exampleOfAdding(g) + "."; return a; }
  if (oneOf(thing, {"something", "anything", "thing", "things", "stuff"})) { a.problem = asked + (prep.empty() ? "" : " " + joinWords(w, at, w.size())) + ". What should it be?"; return a; }
  const std::string head = voc::headWord(thing);
  const std::string roleWord = voc::roleOfWord(head);
  const std::optional<PartRole> knownRole = roleWord.empty() ? std::optional<PartRole>{} : roleFrom(roleWord);
  const auto levels = levelIds(g);
  // the total the person restated (", means total 2 floor") held against what the change made, and said either way
  auto holdTotal = [&](int now, const std::string& noun) {
    if (totalSaid <= 0 || totalOf.empty()) return;
    const std::string of = voc::headWord(totalOf);
    if (!(voc::sameWord(of, head) || (!roleWord.empty() && voc::roleOfWord(of) == roleWord))) return;
    a.explanation.push_back(now == totalSaid ? "That makes the " + std::to_string(totalSaid) + " " + noun + " in total you said."
                                             : "You said " + std::to_string(totalSaid) + " " + noun + " in total; there " + std::string(now == 1 ? "is" : "are") + " now "
                                               + std::to_string(now) + ". Say how many there should be to change it.");
  };
  if (roleWord == "level") {
    // floors added on top (2026-10-30, the owner's requirement; until then refused "NEXA cannot add a whole floor yet"):
    // "add one more floor", "add two floors"; a floor named by its order ("add a fourth floor") is reached counted from the
    // ground as NEXA names its floors (the Fourth Floor is the one above the Third), and that is said. A statement of how
    // many there are is not an addition.
    if (!adding) {
      a.problem = asked + ". This " + thingWord(g) + " has " + std::to_string(levels.size()) + " " + levelWord(levels.size() != 1)
                + (levels.empty() ? std::string() : ": " + namesJoined(g, levels, " and ")) + ". To have more, say: add one more " + levelWord(false) + ".";
      return a;
    }
    int more = count > 0 ? count : 1;
    std::string reachNote;
    if (const std::optional<double> o = voc::storeyOrdinal(thing); o && *o >= 1.0 && *o < 50.0 && count <= 1) {
      const int target = static_cast<int>(*o), top = static_cast<int>(levels.size()) - 1;
      if (target <= top) {
        a.problem = asked + ", but this " + thingWord(g) + " already has " + std::to_string(levels.size()) + " " + levelWord(levels.size() != 1) + ": "
                  + namesJoined(g, levelsFromTheGround(g), " and ") + ". To add one above them, say: add one more " + levelWord(false) + ".";
        return a;
      }
      more = target - top;
      if (more > 1) reachNote = "The " + voc::storeyNameFor(target) + " is counted from the ground as NEXA names its " + levelWord(true) + ", so " + std::to_string(more) + " were added to reach it.";
    }
    addFloorsOnTop(g, more, sentence, built, a);
    if (!reachNote.empty()) a.explanation.push_back(reachNote);
    if (a.applied) { int floorsNow = 0; for (const auto& p : g.parts) if (p.role == PartRole::Level) floorsNow += std::max(1, p.count); holdTotal(floorsNow, levelWord(totalSaid != 1)); }
    return a;
  }
  std::string countNote;   // how many NEXA took when nobody said, said with the change
  if (count == 0 && !definite && (vague || (head.size() > 3 && head.back() == 's' && plural(head) == head))) {
    if (!adding) {   // a statement with no number tells NEXA nothing to build: it is asked back, as before
      a.problem = asked + ", but not how many. How many " + plural(head) + " are there? For example: there are two " + plural(head)
                + (prep.empty() ? std::string() : " " + joinWords(w, at, w.size())) + ".";
      return a;
    }
    // never asked first (owner's process of 2026-10-22): two, the fewest that more than one can be; said, and the
    // person's next words ("three") make it what they want. Until then this asked "How many ... should NEXA add?"
    count = 2; countSaid = "two";
    countNote = "Nobody said how many, so NEXA added two, the fewest that more than one can be.";
    a.assumed.missing.push_back("count");
  }

  // where it goes: the parts after the place word, which must be parts of the understanding
  std::vector<std::string> hostIds; std::string placeNote, droppedPlace, placePrep = prep;
  std::string saidLevel, saidSide;   // N8 step 5: the storey and the side the person put it on, when they said
  std::string storeyNote;            // "The 2nd floor counted from the ground is the First Floor." when that is how it was found
  if (!floorInTheThing.empty()) { hostIds.push_back(floorInTheThing); placePrep = "on"; storeyNote = floorInTheThingNote; }
  const bool several = oneOf(prep, {"between", "connecting", "joining"});
  if (!prep.empty()) {
    const std::string rest = joinWords(w, at + 1, w.size());
    std::vector<std::string> phrases = several ? objectPhrases(rest) : std::vector<std::string>{phraseOf(rest)};
    if (several && phrases.size() == 1 && meansTheFloors(phrases.front())) {
      // "between the floors": with exactly two floors, those two
      if (levels.size() == 2) { hostIds = levels; phrases.clear(); }
      else { a.problem = asked + ". Which two " + levelWord(true) + " should it join: " + namesJoined(g, levels, " and ") + "?"; return a; }
    }
    for (const auto& ph : phrases) {
      // a floor said by its order ("1st floors", "2nd floor", "upstairs") is that floor, never a part that happens to be
      // called Floors (the owner's run of 2026-10-19 15:36 put two windows "at the Floors")
      if (!several) {
        std::string levelNote, lv;
        // "first floor in back side of home", "First Floor at the back": the floor from the words before the inner
        // place word, the side from the words after it; then the phrase whole ("1st floors", "upstairs")
        const auto pw = wordsIn(ph);
        for (std::size_t k = 1; k < pw.size() && lv.empty(); ++k)
          if (isPlace(pw[k])) { lv = levelForPhrase(g, phraseOf(joinWords(pw, 0, k)), levelNote); if (!lv.empty()) if (const std::string s = sideWordIn(wordsIn(joinWords(pw, k, pw.size()))); !s.empty()) saidSide = s; }
        if (lv.empty()) lv = levelForPhrase(g, ph, levelNote);
        // "at the front on the ground floor": the side may stand before the floor as well as after it
        if (!lv.empty() && saidSide.empty()) if (const std::string s = sideWordIn(pw); !s.empty()) saidSide = s;
        if (!lv.empty()) { hostIds.push_back(lv); storeyNote = levelNote; continue; }
      }
      // exact names first; then "the walls on the first floor" - the part, and a finer place NEXA cannot honour yet
      // (said, never hidden); the loose match by last words only for a phrase that holds no second place, or "walls on
      // the first floor" would end in "first floor" and put the thing through a floor
      auto hits = partsCalled(g, ph, false);
      std::string dropped; bool compound = false;
      if (hits.empty() && !several) {
        const auto pw = wordsIn(ph);
        for (std::size_t k = 1; k < pw.size(); ++k) if (isPlace(pw[k])) { compound = true; const auto cut = partsCalled(g, phraseOf(joinWords(pw, 0, k))); if (!cut.empty()) { hits = cut; dropped = joinWords(pw, k, pw.size()); } break; }
      }
      if (hits.empty() && !compound) hits = partsCalled(g, ph);
      // "at the back", "on the left side": a side of the thing, not a part of it
      if (hits.empty() && !several) if (const std::string s = sideWordIn(wordsIn(ph)); !s.empty()) { saidSide = s; continue; }
      if (hits.empty()) { a.problem = asked + " " + prep + " the " + ph + ", but this " + thingWord(g) + " has no part called '" + ph + "'. Its parts are: " + partNames(g) + ". Where should " + std::string(count > 1 ? "they" : "it") + " go?"; return a; }
      if (hits.size() > 1) { std::vector<std::string> ids; for (auto* h : hits) ids.push_back(h->id); a.problem = asked + ", and more than one part is called '" + ph + "': " + namesJoined(g, ids, " and ") + ". Which one did you mean?"; return a; }
      hostIds.push_back(hits.front()->id);
      if (!dropped.empty()) { droppedPlace = dropped; if (const std::string s = sideWordIn(wordsIn(dropped)); !s.empty()) saidSide = s; }
    }
  }

  // the part it is: the one already understood by that name - one more where it already is - or a new part
  const auto existing = partsCalled(g, thing);
  if (existing.size() > 1) { std::vector<std::string> ids; for (auto* e : existing) ids.push_back(e->id); a.problem = asked + ", and more than one part is called '" + thing + "': " + namesJoined(g, ids, " and ") + ". Which one did you mean?"; return a; }
  const PhysicalPart* ex = existing.empty() ? nullptr : existing.front();
  const PartRole role = ex ? ex->role : knownRole.value_or(PartRole::StructuralElement);
  // An opening asked for "in the First Floor" is in the wall of that floor, not through the floor (2026-10-02, the
  // owner's "add 2 window in first floor": the window was put through the floor and the build was refused with no
  // question). The floor is where; the wall is what it is in. With one wall part, that is settled; NEXA cannot yet
  // choose the floor or the side, and says so.
  auto articled = [](const std::string& word) { const char c = word.empty() ? 'x' : static_cast<char>(std::tolower(static_cast<unsigned char>(word[0]))); return std::string(c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u' ? "an " : "a ") + word; };
  bool floorAsPlace = false;
  if (role == PartRole::Opening)
    for (auto& h : hostIds)
      if (const auto* hp = g.part(h); hp && hp->role == PartRole::Level) {
        auto walls = wallsFor(g);
        // the answer hung its openings on more than one part (2026-10-30, the owner's journey: a Window under the
        // Foundation, the Door in the Exterior Wall): the one whose name says it is a wall is where an opening goes
        if (walls.size() > 1) {
          std::vector<std::string> named;
          for (const auto& id : walls) if (nexa::planning::vocabulary::namesWalls(nameOf(g, id) + " " + id)) named.push_back(id);
          if (named.size() == 1) walls = named;
        }
        if (walls.size() == 1) { saidLevel = h; h = walls[0]; placePrep = "in"; floorAsPlace = true; }
        else { a.problem = asked + " " + prep + " the " + hp->name + ", but " + articled(thing) + " goes in one of this " + thingWord(g) + "'s solid parts, and NEXA cannot yet choose the " + levelWord(false) + " for it. Say which part it is in" + exampleOfAdding(g) + "."; return a; }
      }
  // ---- what must be known before an opening is added: the floor (when there is more than one) and the side (ASK-NOT-
  // GUESS plan, 2026-10-19). Four openings named into the walls are one on each side (N7, frozen); anything else that
  // leaves the floor or the side unsaid is asked, one question, with what NEXA found and one example that would apply.
  // Never "the only place it can go" when there is more than one place.
  if (adding && role == PartRole::Opening) {
    // the add as numbers, for the learned decider and the record; nothing of the sentence's words reaches the model.
    // Openings only: the decider decides only for them, and a room's "ask" in the log was false (2026-10-19 21:48)
    const int sidesOfTheHome = 4;
    const bool hostNamed = !hostIds.empty() && !floorAsPlace;
    a.reading.count = count; a.reading.count_said = count > 0; a.reading.floors = static_cast<int>(levels.size());
    a.reading.floor_said = !saidLevel.empty(); a.reading.side_said = !saidSide.empty(); a.reading.host_named = hostNamed;
    a.reading.is_opening = role == PartRole::Opening; a.reading.exists = ex != nullptr; a.reading.copies = ex ? ex->count : 0;
    a.reading.sides = sidesOfTheHome; a.reading.count_equals_sides = count == sidesOfTheHome; a.has_reading = true;
  }
  if (role == PartRole::Opening && adding) {
    const int sidesOfTheHome = 4;
    const bool hostNamed = !hostIds.empty() && !floorAsPlace;
    const bool spreadBySides = hostNamed && count == sidesOfTheHome;
    const bool floorMissing = levels.size() > 1 && saidLevel.empty();
    const bool sideMissing = saidSide.empty();
    // "add a door" when NEXA itself assumed the one door: the person is claiming that door, not placing a new one -
    // nothing to ask (N7, approved 2026-10-02: asking for a door makes NEXA's door yours)
    const bool claimsNexasOwn = ex && amendment_detail::suppliedByNexa(*ex) && ex->count <= 1 && count <= 1;
    // ask or act: the owner's process of 2026-10-22 decides - NEXA never asks first; it assumes what was not said, by a
    // reason it says, builds, and the person's next words can change it. What the learned decider (section 4b) or the
    // rule would have decided is still logged, for the record.
    const AskDecision learned = claimsNexasOwn ? AskDecision{Decision::Act, 0.0, false, "the one part NEXA assumed, claimed as the person's own"} : AskDecider::instance().decide(a.reading);
    a.decision = AskDecision{Decision::Act, learned.ask_score, learned.from_model, "never asked first (owner's process of 2026-10-22); the decider alone would " + std::string(learned.decision == Decision::Ask ? "have asked" : "have acted") + " - " + learned.why};
    NEXA_LOG_INFO(std::string("Decide : ") + name(a.decision.decision) + " for \"" + sentence + "\" - " + a.decision.why);
    if (a.decision.decision == Decision::Act && !spreadBySides && (floorMissing || sideMissing)) {
      // Where, when nobody said: the floor and side that have the fewest of this part now (where its copies stand, by the
      // builder's own rule, copiesOf), and among equals the lowest floor, then front, right, back, left - the order the
      // builder fills them. Said with its reason, never silently; until 2026-10-22 it was always the lowest floor's
      // front, and before that the question was asked first.
      const auto ordered = levelsFromTheGround(g);
      const std::vector<std::string> floors = !saidLevel.empty() || ordered.empty() ? std::vector<std::string>{saidLevel} : ordered;
      // the side a style's facade section stands on is the last asked among equals (2026-11-08: in the owner's reference look
      // the front past the corner section had room for one window, and "add 2 windows" went there and did not fit)
      std::vector<std::string> sideOrder{"front", "right", "back", "left"};
      {
        const std::string styleId = !g.brief.style.empty() && nexa::planning::styleOf(g.brief.style).id == g.brief.style ? g.brief.style : nexa::planning::defaultStyleId();
        const nexa::planning::Style& facadeStyle = nexa::planning::styleOf(styleId);
        if (facadeStyle.facade.present) {
          const auto facadeAt = std::find(sideOrder.begin(), sideOrder.end(), facadeStyle.facade.wall);
          if (facadeAt != sideOrder.end()) { const std::string facadeSide = *facadeAt; sideOrder.erase(facadeAt); sideOrder.push_back(facadeSide); }
        }
      }
      const std::vector<std::string> sides = !saidSide.empty() ? std::vector<std::string>{saidSide} : sideOrder;
      const std::vector<CopyWhere> standing = ex ? copiesOf(g, ex->id) : std::vector<CopyWhere>{};
      int fewest = -1, most = 0; std::string atFloor, atSide;
      for (const auto& f : floors)
        for (const auto& s : sides) {
          int n = 0; for (const auto& c : standing) if ((f.empty() || c.level == f) && c.side == s) ++n;
          most = std::max(most, n);
          if (fewest < 0 || n < fewest) { fewest = n; atFloor = f; atSide = s; }
        }
      // the one part NEXA had put there itself, claimed as the person's: it stays where it stands
      const bool claimedWhereItStands = claimsNexasOwn && !standing.empty();
      if (claimedWhereItStands) { atFloor = standing.front().level; atSide = standing.front().side; }
      if (floorMissing) saidLevel = atFloor;
      if (sideMissing) saidSide = atSide;
      const std::string many = plural(voc::headWord(ex ? ex->name : thing)), them = count > 1 ? "them" : "it";
      const std::string startedFrom = (floorMissing ? "the lowest " + levelWord(false) : std::string()) + (floorMissing && sideMissing ? " and " : "") + (sideMissing ? "the " + sides.front() : "");
      const std::string why = claimedWhereItStands ? "it stays where NEXA had put it"
                            : most == 0 ? "there are no " + many + " there yet, so NEXA started from " + startedFrom
                            : fewest < most ? "that side has the fewest " + many + " (" + std::to_string(fewest) + ")"
                                            : "every side " + (floorMissing ? "of every " + levelWord(false) + " " : std::string()) + "has as many " + many + ", so NEXA started from " + startedFrom;
      storeyNote += (storeyNote.empty() ? "" : " ") + std::string("NEXA chose where: ") + why + ". Say another " + levelWord(false) + " or side to move " + them + ".";
      a.assumed.sentence = sentence;
      if (floorMissing) a.assumed.missing.push_back("level");
      if (sideMissing) a.assumed.missing.push_back("side");
      for (const auto& id : ordered) a.assumed.floors.push_back(nameOf(g, id));
      a.assumed.sides = {"front", "back", "left", "right"};
    }
    if (a.decision.decision == Decision::Ask && !spreadBySides && (floorMissing || sideMissing)) {
      const auto ordered = levelsFromTheGround(g);
      std::string floorsSaid;
      for (const auto& id : ordered) floorsSaid += (floorsSaid.empty() ? "" : (id == ordered.back() ? " and " : ", ")) + nameOf(g, id);
      std::string floorsOr;   // the choice is one of them: "Ground Floor or First Floor" (owner's run 2026-10-19 18:51 read "and")
      for (const auto& id : ordered) floorsOr += (floorsOr.empty() ? "" : (id == ordered.back() ? " or " : ", ")) + nameOf(g, id);
      const std::string sidesSaid = "a front, a back, a left and a right side";
      const std::string found = levels.size() > 1 ? "This " + thingWord(g) + " has " + floorsSaid + ", each with " + sidesSaid + "."
                                                  : "This " + thingWord(g) + " has " + sidesSaid + ".";
      const std::string question = floorMissing && sideMissing ? "Which " + levelWord(false) + ", and which side?"
                                 : floorMissing ? "Which " + levelWord(false) + ": " + floorsOr + "?"
                                 : "Which side" + (saidLevel.empty() ? std::string() : " of the " + nameOf(g, saidLevel)) + ": front, back, left or right?";
      const std::string exampleFloor = !saidLevel.empty() ? nameOf(g, saidLevel) : ordered.empty() ? std::string() : nameOf(g, ordered.front());
      std::string lowerFloor; for (unsigned char c : exampleFloor) lowerFloor += static_cast<char>(std::tolower(c));
      const std::string example = "add " + (count > 1 ? howMany(count, thing) : articled(thing)) + (lowerFloor.empty() ? std::string() : " on the " + lowerFloor) + " " + (saidSide.empty() ? std::string("at the back") : sidePhrase(saidSide));
      // what was said is said back, and only what is missing is "not": "a door at the back, but not on which floor"
      const std::string saidPart = (saidSide.empty() ? std::string() : " " + sidePhrase(saidSide)) + (saidLevel.empty() ? std::string() : " on the " + nameOf(g, saidLevel));
      const std::string notSaid = floorMissing && sideMissing ? "where" : floorMissing ? "on which " + levelWord(false) : "on which side";
      a.problem = asked + saidPart + ", but not " + notSaid + ". " + (storeyNote.empty() ? std::string() : storeyNote + " ") + found + " " + question + " For example: " + example + ".";
      a.suggestion = example;
      a.ask.sentence = sentence;
      // a count is never missing here: a plural with none was asked "how many" above, and a singular is one
      if (floorMissing) a.ask.missing.push_back("level");
      if (sideMissing) a.ask.missing.push_back("side");
      for (const auto& id : ordered) a.ask.floors.push_back(nameOf(g, id));
      a.ask.sides = {"front", "back", "left", "right"};
      a.ask.example = example;
      return a;
    }
  }
  // an opening put on a storey or a side goes there (N8 step 5): the place is recorded on the part and said
  const bool honourPlace = role == PartRole::Opening && (!saidLevel.empty() || !saidSide.empty());
  if (honourPlace) {
    placeNote = std::string(count > 1 ? "They go" : "It goes") + (saidLevel.empty() ? std::string() : " on the " + nameOf(g, saidLevel))
              + (saidSide.empty() ? std::string() : (saidLevel.empty() ? " " : ", ") + sidePhrase(saidSide)) + "."
              + (storeyNote.empty() ? std::string() : " " + storeyNote);
    if (!droppedPlace.empty() && saidSide.empty()) placeNote += " NEXA cannot yet place " + std::string(count > 1 ? "them" : "it") + " exactly '" + droppedPlace + "'.";
  } else if (!droppedPlace.empty() || floorAsPlace) {
    const std::string them = count > 1 ? "them" : "it", theyGo = count > 1 ? "they go" : "it goes";
    placeNote = "NEXA cannot yet " + (droppedPlace.empty() ? std::string() : "place " + them + " exactly '" + droppedPlace + "'")
              + (floorAsPlace ? (droppedPlace.empty() ? "choose the " + levelWord(false) + " or the side for " + them : " or choose the " + levelWord(false)) : std::string())
              + ", so " + theyGo + " where there is space in the " + nameOf(g, hostIds.front()) + ".";
  }
  std::vector<Placement> placements;
  for (const auto& h : hostIds) {
    if (ex && h == ex->id) { a.problem = "A part cannot be put in or on itself."; return a; }
    const auto pl = placementOf(role, g.part(h)->role, placePrep);
    if (!pl) { a.problem = asked + ", but NEXA does not know how a part goes '" + prep + "' another. Say in, on, under or between" + exampleOfAdding(g) + "."; return a; }
    placements.push_back(*pl);
  }
  auto sitsAt = [&](const PhysicalPart& p, const std::string& host, const Placement& pl) {
    if (p.parent == host) return true;
    PhysicalRelation probe; probe.type = pl.type; probe.from = pl.from_part ? p.id : host; probe.to = pl.from_part ? host : p.id;
    const CanonicalEdge want = canonicalEdge(probe);
    return std::any_of(g.relationships.begin(), g.relationships.end(), [&](const PhysicalRelation& r) { return canonicalEdge(r) == want; });
  };
  bool same = ex != nullptr;
  for (std::size_t k = 0; same && k < hostIds.size(); ++k) same = sitsAt(*ex, hostIds[k], placements[k]);
  // A part the answer placed nowhere ("Windows" the model never said were in anything): the person adding more of it
  // somewhere is also saying where it goes, so it is that part, counted and placed - not a second part beside it
  // (2026-10-02, a live answer).
  auto unplaced = [&](const PhysicalPart& p) {
    if (!p.parent.empty() && g.part(p.parent)) return false;
    for (const auto& r : g.relationships) {
      if (p.role == PartRole::Opening) { if (r.from == p.id && r.type == RelationType::OpensThrough) return false; continue; }
      if ((r.from == p.id && r.type == RelationType::AttachedTo) || (r.to == p.id && (r.type == RelationType::Contains || r.type == RelationType::Supports))) return false;
    }
    return true;
  };
  // one more where it already is; the part itself when the person states the number, or asks for one NEXA only guessed
  // (placing it where they say: "add the roof above the first floor" is that roof, not a second one), or places one the
  // answer had put nowhere
  const bool useExisting = ex && (same || !adding || amendment_detail::suppliedByNexa(*ex) || (!hostIds.empty() && unplaced(*ex)));
  if (useExisting && adding && count == 0 && definite && !amendment_detail::suppliedByNexa(*ex)) {
    a.problem = (ex->count == 1 ? "There is already " + articled(ex->name) : "There are already " + howMany(ex->count, ex->name)) + ". To have one more, say: add another " + thing + ".";
    return a;
  }
  if (useExisting)
    for (std::size_t k = 0; k < hostIds.size(); ++k)
      if (placements[k].mounted_in_host && reaches(g, hostIds[k], ex->id)) { a.problem = "The " + ex->name + " cannot go in the " + nameOf(g, hostIds[k]) + ": the " + nameOf(g, hostIds[k]) + " is part of the " + ex->name + "."; return a; }

  // a new part with no place given: where NEXA can tell, it says so; where it cannot, it asks the one question
  std::string prepUsed = placePrep, inferred;
  if (!useExisting && hostIds.empty()) {
    if (role == PartRole::Opening) {
      const auto walls = wallsFor(g);
      if (walls.size() == 1) { hostIds = walls; prepUsed = "in"; placements = {*placementOf(role, g.part(walls[0])->role, "in")}; inferred = " - the only place it can go"; }
      else if (walls.size() > 1) { a.problem = asked + ". It could go in " + namesJoined(g, walls) + ". Which one?"; return a; }
      else { a.problem = asked + ", but not where, and this " + thingWord(g) + " has nothing it can go in. Where should it go?"; return a; }
    } else if (role == PartRole::Space || role == PartRole::Equipment) {
      if (levels.size() == 1) { hostIds = levels; prepUsed = "on"; placements = {*placementOf(role, PartRole::Level, "on")}; inferred = " - the only " + levelWord(false); }
      else if (levels.size() > 1) {
        // never asked first (owner's process of 2026-10-22): the floor that holds the fewest parts of this kind now, and
        // among equals the lowest - said with its reason, and held open like a question, so the next words ("ground
        // floor") move it. Until then this asked "Which floor should it be on" (owner's run 2026-10-19 21:47).
        const auto ordered = levelsFromTheGround(g);
        std::string chosen; int fewest = -1, most = 0;
        for (const auto& id : ordered) {
          int n = 0;
          for (const auto& p : g.parts) {
            if (p.role != role) continue;
            bool on = p.parent == id;
            for (const auto& r : g.relationships) if ((r.from == p.id && r.to == id) || (r.to == p.id && r.from == id)) on = true;
            if (on) ++n;
          }
          most = std::max(most, n);
          if (fewest < 0 || n < fewest) { fewest = n; chosen = id; }
        }
        hostIds = {chosen}; prepUsed = "on"; placements = {*placementOf(role, PartRole::Level, "on")};
        const std::string kind = role == PartRole::Space ? voc::plainRoleNoun("space", true) : "parts like it";
        inferred = " - NEXA chose the " + nameOf(g, chosen) + ": " + (fewest < most ? "it has the fewest " + kind + " (" + std::to_string(fewest) + ")"
                                                                                  : "every " + levelWord(false) + " has as many " + kind + ", so NEXA took the lowest")
                 + ". Say another " + levelWord(false) + " to move it";
        a.assumed.missing = {"level"};
        for (const auto& id : ordered) a.assumed.floors.push_back(nameOf(g, id));
      }
      else { a.problem = asked + ", but not where. Where should it go?"; return a; }
    } else if (role == PartRole::Circulation) {
      if (levels.size() < 2) { a.problem = asked + ", but this " + thingWord(g) + " has " + (levels.empty() ? "no " + levelWord(true) : "one " + levelWord(false)) + ", so there is nothing for it to join."; return a; }
      if (levels.size() > 2) { a.problem = asked + ". Which two " + levelWord(true) + " should it join: " + namesJoined(g, levels, " and ") + "?"; return a; }
      // exactly two floors: NEXA joins them itself once the part exists (derivations, rule 3)
    } else {
      std::string example; for (const auto& p : g.parts) if (voc::namesTheTopCovering(p.name)) { example = p.id; break; }
      const auto onTop = example.empty() ? std::nullopt : placementOf(role, g.part(example)->role, "on");
      if (!onTop) {   // nothing to stand it on: where is the one thing NEXA cannot assume
        a.problem = asked + ", but not where. Where should " + std::string(count > 1 ? "they" : "it") + " go?";
        return a;
      }
      // never asked first (owner's process of 2026-10-22): NEXA knows nothing yet of where this part goes, so it puts it
      // on the top of the thing - the one place every part can stand on - says that plainly, and holds the place open:
      // the next words ("on the walls") put it there instead. Until then this asked "Where should it go?"
      hostIds = {example}; prepUsed = "on"; placements = {*onTop};
      inferred = " - NEXA does not know yet where " + std::string(count > 1 ? "they go" : articled(thing) + " goes") + ", so it put " + std::string(count > 1 ? "them" : "it")
               + " on the top of the " + thingWord(g) + ". Say where " + std::string(count > 1 ? "they" : "it") + " should go instead";
      a.assumed.missing = {"place"};
    }
  }

  // ---- the change
  const std::string source = std::string(kSaidByThePerson) + "\"" + sentence + "\"";
  const int given = count > 0 ? count : 1;
  std::vector<std::string> notes;
  std::string partId;
  if (useExisting) {
    PhysicalPart* part = nullptr; for (auto& q : g.parts) if (q.id == ex->id) part = &q;
    partId = part->id;
    const int before = part->count;
    // A single part NEXA put there itself is not one more of anything: "add a door" to a home whose only door is
    // NEXA's is the person asking for that door, so it becomes theirs at the number they give. More of what is BUILT is
    // added to: a count nobody stated is the convention's (8 windows, one on each side of each floor), and the person
    // adding to it is adding to what they see - so 8 windows and "add four windows" are 12 (2026-10-02), whoever put
    // the first window there - and from now on the number is theirs
    // ... and "another" always means one more, whoever put the first one there
    const bool assumed = amendment_detail::suppliedByNexa(*part) && before <= 1 && countSaid != "another";
    part->count = adding && !assumed ? before + given : given;
    part->count_stated = true;
    if (honourPlace && adding) part->placed.push_back({given, saidLevel, saidSide});
    // stating how many there are states the part; so does asking for one NEXA had only assumed
    if (!adding || assumed) { part->provenance = Provenance::UserStated; part->source = source; }
    const std::string whereText = !hostIds.empty() ? " " + placePrep + " " + namesJoined(g, hostIds, " and ")
                                : (!part->parent.empty() && g.part(part->parent)) ? " in the " + nameOf(g, part->parent) : std::string();
    const std::string isAre = part->count == 1 ? "is" : "are";
    if (adding && assumed) a.explanation.push_back("Added " + (given == 1 ? articled(thing) : howMany(given, thing)) + whereText + ". NEXA had put one there itself; now "
                                                   + (part->count == 1 ? "it is" : "they are") + " yours.");
    else if (adding) a.explanation.push_back("Added " + (given == 1 ? articled(thing) : howMany(given, thing)) + whereText + ". There " + isAre + " now " + howMany(part->count, part->name) + ".");
    else if (part->count == before) a.explanation.push_back("There " + isAre + " already " + howMany(part->count, part->name) + whereText + ".");
    else a.explanation.push_back("There " + isAre + " now " + howMany(part->count, part->name) + whereText + ", as you said.");
  } else {
    // a word NEXA does not know that is a letter or two from one it does ("chiminey", the owner's run of 2026-10-17, drawn
    // as a plain block on the ground floor) is a typo until the person says otherwise: nothing is added, and the sentence
    // is offered with the word NEXA knows, as a misspelt part name is ("make the roop flat")
    if (!knownRole && !ex)
      if (const std::string known = nearestPartWord(thing); !known.empty()) {
        a.understood = true; a.reply_is_final = true;
        a.suggestion = replaceWord(sentence, thing, known);
        a.corrected = !a.suggestion.empty();
        a.problem = "NEXA does not know " + articled(thing) + ". Did you mean " + articled(known) + "?" + (a.suggestion.empty() ? std::string() : " Say: " + a.suggestion + ".");
        return a;
      }
    PhysicalPart np;
    // a second part by the same name would make "the window" ambiguous, so it is named by where it is
    np.name = ex ? thing + " " + prepUsed + " " + namesJoined(g, hostIds, " and ") : thing;
    np.id = newPartId(g, np.name); np.count = given; np.count_stated = true; np.role = role;
    np.provenance = Provenance::UserStated; np.source = source;
    if (honourPlace) np.placed.push_back({given, saidLevel, saidSide});
    if (!hostIds.empty()) np.system = g.part(hostIds.front())->system;
    // a kind of thing NEXA has no word for (the owner's "chimini" of 2026-10-21 to 23, kept as the owner's word) is added
    // as a plain block and said so in the reply, not only in the record (2026-11-04: "add 1floor more" was answered
    // "Added a 1floor more on the Roof", which reads as if NEXA knew what that was)
    if (!knownRole && !ex) {
      g.uncertainties.push_back("NEXA does not know what " + articled(thing) + " is, so it is drawn as a plain block.");
      inferred += std::string(inferred.empty() ? " - " : ". ") + "NEXA does not know what " + articled(thing) + " is, so it is a plain block; say what it is like, or take it back";
    }
    partId = np.id;
    g.parts.push_back(np);   // hosts are kept by id: this may move every part in memory
    a.explanation.push_back("Added " + (given == 1 ? articled(thing) : howMany(given, thing)) + (hostIds.empty() ? std::string() : " " + prepUsed + " " + namesJoined(g, hostIds, " and ")) + inferred + ".");
  }
  for (std::size_t k = 0; k < hostIds.size(); ++k) {
    const Placement& pl = placements[k];
    personEdge(g, pl.type, pl.from_part ? partId : hostIds[k], pl.from_part ? hostIds[k] : partId, source, notes);
    if (pl.mounted_in_host) mountIn(g, partId, hostIds[k], notes);
  }
  if (!useExisting && hostIds.empty() && role == PartRole::Circulation && levels.size() == 2) {
    deriveFromRoles(g);   // NEXA's own reasoning, at once: a staircase joins the only two floors
    a.explanation.push_back("It joins " + namesJoined(g, levels, " and ") + " - the only two " + levelWord(true) + ".");
  }
  for (const auto& n : notes) a.explanation.push_back(n);
  if (!placeNote.empty()) a.explanation.push_back(placeNote);
  if (!countNote.empty()) a.explanation.push_back(countNote + " Say how many to change it.");
  // what NEXA assumed instead of asking stays open for the person's next words (owner's process of 2026-10-22)
  if (!a.assumed.missing.empty()) {
    a.assumed.sentence = sentence;
    if (a.assumed.floors.empty()) for (const auto& id : levelsFromTheGround(g)) a.assumed.floors.push_back(nameOf(g, id));
  } else a.assumed = {};
  if (const PhysicalPart* made = g.part(partId)) holdTotal(made->count, totalSaid == 1 ? head : plural(head));
  a.applied = true; a.part_id = partId; a.measure = "count"; a.provenance = "user_stated";
  return a;
}

/**
 * A person says where a part is, or what it is:
 *   "the door is in the walls"            the door opens through the walls, mounted in them
 *   "the kitchen is on the ground floor"  the ground floor holds the kitchen
 *   "the chimney is on the roof"          the roof carries the chimney
 *   "the staircase is between the floors" with exactly two floors, it joins those two
 *   "the hall is a room", "the ground floor rooms are rooms"
 * A relation word the knowledge layer knows ("inside", "above", "supports") is read by amendRelationImpl first; this
 * reads the plainer forms it does not. What the person says a part is is never overridden by NEXA's reading of the
 * part's name (derivations, rule 0), and never changes how many floors the request asked for.
 * `understood` is false when the sentence is neither form.
 */
inline Amendment amendIsImpl(nexa::knowledge::PhysicalGraph& g, const std::string& sentence) {
  using namespace nexa::knowledge;
  using namespace amendment_detail;
  namespace voc = nexa::planning::vocabulary;
  Amendment a;
  const auto w = wordsIn(fold(sentence));
  std::size_t is = w.size();
  for (std::size_t k = 1; k + 1 < w.size(); ++k) if (w[k] == "is" || w[k] == "are") { is = k; break; }
  if (is == w.size()) return a;
  const std::string subjectPhrase = phraseOf(joinWords(w, 0, is));
  if (subjectPhrase.empty() || oneOf(subjectPhrase, {"it", "there", "this", "that", "what", "where", "which", "how"})) return a;
  const bool many = w[is] == "are";
  std::size_t j = is + 1;
  const std::string source = std::string(kSaidByThePerson) + "\"" + sentence + "\"";
  auto onePart = [&](const std::string& phrase, std::string& id) -> bool {
    const auto hits = partsCalled(g, phrase);
    if (hits.size() == 1) { id = hits.front()->id; return true; }
    if (hits.empty()) a.problem = "This " + thingWord(g) + " has no part called '" + phrase + "'. Its parts are: " + partNames(g) + ".";
    else { std::vector<std::string> ids; for (auto* h : hits) ids.push_back(h->id); a.problem = "More than one part is called '" + phrase + "': " + namesJoined(g, ids, " and ") + ". Which one did you mean?"; }
    return false;
  };

  // ---- where it is
  if (j < w.size() && oneOf(w[j], {"in", "into", "through", "on", "onto", "upon", "at", "between"})) {
    a.understood = true; a.reply_is_final = true;
    const std::string prep = w[j];
    const std::string rest = joinWords(w, j + 1, w.size());
    if (phraseOf(rest).empty()) { a.problem = "Say where it is."; return a; }
    std::string subjId; if (!onePart(subjectPhrase, subjId)) return a;
    std::vector<std::string> hostIds;
    if (prep == "between") {
      const auto phrases = objectPhrases(rest);
      const auto levels = levelIds(g);
      if (phrases.size() == 1 && meansTheFloors(phrases.front())) {
        if (levels.size() != 2) { a.problem = "Which two " + levelWord(true) + " does the " + nameOf(g, subjId) + " join: " + namesJoined(g, levels, " and ") + "?"; return a; }
        hostIds = levels;
      } else for (const auto& ph : phrases) { std::string h; if (!onePart(ph, h)) return a; hostIds.push_back(h); }
    } else { std::string h; if (!onePart(phraseOf(rest), h)) return a; hostIds.push_back(h); }
    std::vector<Placement> placements;
    for (const auto& h : hostIds) {
      if (h == subjId) { a.problem = "A part cannot be in or on itself."; return a; }
      const auto pl = placementOf(g.part(subjId)->role, g.part(h)->role, prep);
      if (!pl) { a.problem = "Say in, on, under or between."; return a; }
      if (pl->mounted_in_host && reaches(g, h, subjId)) { a.problem = "The " + nameOf(g, subjId) + " cannot be in the " + nameOf(g, h) + ": the " + nameOf(g, h) + " is part of the " + nameOf(g, subjId) + "."; return a; }
      placements.push_back(*pl);
    }
    std::vector<std::string> notes; bool allTheirs = true, replaced = false, nexaToo = false;
    for (std::size_t k = 0; k < hostIds.size(); ++k) {
      const Placement& pl = placements[k];
      const EdgeOutcome e = personEdge(g, pl.type, pl.from_part ? subjId : hostIds[k], pl.from_part ? hostIds[k] : subjId, source, notes);
      allTheirs = allTheirs && e.already_theirs; if (e.replaced) { replaced = true; nexaToo = nexaToo || e.was == Provenance::Derived; }
      if (pl.mounted_in_host) mountIn(g, subjId, hostIds[k], notes);
    }
    // a part NEXA put there itself is now stated by the person, as for a stated relation
    for (auto& q : g.parts)
      if (amendment_detail::suppliedByNexa(q) && (q.id == subjId || std::find(hostIds.begin(), hostIds.end(), q.id) != hostIds.end())) { q.provenance = Provenance::UserStated; q.source = source; }
    const std::string said = "the " + nameOf(g, subjId) + " " + w[is] + " " + prep + " " + namesJoined(g, hostIds, " and ");
    if (allTheirs) a.explanation.push_back("You had already said " + said + ".");
    else a.explanation.push_back(capitalised(said) + " now, as you said." + (replaced ? (nexaToo ? " NEXA had worked this out too." : " The model had said this too.") : ""));
    for (const auto& n : notes) a.explanation.push_back(n);
    a.applied = true; a.part_id = subjId; a.measure = "relation"; a.relation = specOf(placements.front().type).stored; a.provenance = "user_stated";
    return a;
  }

  // ---- what it is: "<part> is (a|an) <word>"
  if (j < w.size() && (w[j] == "a" || w[j] == "an")) ++j;
  if (j + 1 != w.size()) return a;
  const std::string roleWord = voc::roleOfWord(w[j]);
  const auto role = roleWord.empty() ? std::optional<PartRole>{} : roleFrom(roleWord);
  if (!role) return a;
  a.understood = true; a.reply_is_final = true;
  std::string subjId; if (!onePart(subjectPhrase, subjId)) return a;
  PhysicalPart* p = nullptr; for (auto& q : g.parts) if (q.id == subjId) p = &q;
  if (p->role == *role) {
    a.applied = true; a.part_id = p->id; a.measure = "role";
    a.explanation.push_back("The " + p->name + " " + w[is] + " already " + plainRole(*role, many) + ".");
    return a;
  }
  // the floors the request asked for stay that number: saying a room is a floor, or a floor a room, would change it
  if (*role == PartRole::Level || p->role == PartRole::Level) {
    const auto want = anchorFor(g).level_count;
    const auto levels = levelIds(g);
    const int have = static_cast<int>(levels.size());
    const int after = have + (*role == PartRole::Level ? 1 : 0) - (p->role == PartRole::Level ? 1 : 0);
    if (want && ((after > have && after > *want) || (after < have && after < *want))) {
      a.problem = "You asked for a " + thingWord(g) + " with " + std::to_string(*want) + " " + levelWord(*want != 1) + ", and it has " + std::to_string(have) + ": " + namesJoined(g, levels, " and ")
                + ". If the " + p->name + " were " + plainRole(*role, many) + ", it would have " + std::to_string(after) + ". NEXA keeps the " + levelWord(true) + " you asked for.";
      return a;
    }
  }
  const PartRole was = p->role;
  p->role = *role;
  p->provenance = Provenance::UserStated; p->source = source;   // what the person says a part is outranks NEXA's reading of its name
  a.applied = true; a.part_id = p->id; a.measure = "role"; a.provenance = "user_stated";
  a.explanation.push_back("The " + p->name + " " + w[is] + " " + plainRole(*role, many) + " now, as you said. NEXA had " + (many ? "them" : "it") + " as " + plainRole(was, many) + ".");
  return a;
}

// `built`: how the thing was last built, when the caller has it (the Studio and the CLI do); `depth` > 0 while a sentence
// NEXA would offer is being tried on a copy, so a tried sentence never offers one of its own
inline Amendment amendUnderstandingImpl(nexa::knowledge::PhysicalGraph& g, const std::string& sentence, const BuiltSizes* built = nullptr, int depth = 0);

namespace amendment_detail {
/** `sentence` with every whole-word, any-case occurrence of `phrase` replaced by `by`; `replaced` says whether any was. */
inline std::string replaceWords(const std::string& sentence, const std::string& phrase, const std::string& by, bool& replaced) {
  const std::string low = nexa::planning::vocabulary::lower(sentence), lowPhrase = nexa::planning::vocabulary::lower(phrase);
  std::string rewritten; std::size_t from = 0; replaced = false;
  if (lowPhrase.empty()) return sentence;
  for (std::size_t at = low.find(lowPhrase); at != std::string::npos; at = low.find(lowPhrase, from)) {
    const std::size_t end = at + lowPhrase.size();
    const bool wordStart = at == 0 || !std::isalnum(static_cast<unsigned char>(low[at - 1]));
    const bool wordEnd = end >= low.size() || !std::isalnum(static_cast<unsigned char>(low[end]));
    rewritten += sentence.substr(from, at - from);
    if (wordStart && wordEnd) { rewritten += by; replaced = true; } else rewritten += sentence.substr(at, end - at);
    from = end;
  }
  return rewritten + sentence.substr(from);
}
}  // namespace amendment_detail

/** The words of a phrase that come before the part's own name: "ground floor" in "ground floor walls" for the Walls. */
inline std::string wherePart(const nexa::knowledge::PhysicalPart& part, const std::string& foldedPhrase) {
  using namespace amendment_detail;
  const auto have = wordsIn(fold(part.name)), said = wordsIn(foldedPhrase);
  if (said.size() <= have.size()) return {};
  return joinWords(said, 0, said.size() - have.size());
}
/** Said whenever a sentence names a part with a place NEXA cannot yet honour ("the ground-floor walls"). */
inline std::string whereOnlyNote(const std::string& partName, const std::string& where) {
  return "'" + where + "' says where. NEXA cannot yet change the " + partName + " there only, so the whole " + partName + (derive_detail::soundsPlural(partName) ? " change." : " changes.");
}

/**
 * The reply when a sentence names a part this thing does not have (2026-10-02: the owner typed "make the roop flat";
 * NEXA said "nothing in the understanding is called 'roop'" and then, taking the sentence for a request to make a new
 * thing, ran the model for four minutes on a "Roop"). The sentence was about this thing, so the reply is final and never
 * handed on. A near miss is offered back as the sentence to say, tried on a copy first; otherwise the parts are listed.
 */
inline void noSuchPart(const nexa::knowledge::PhysicalGraph& g, const std::string& phrase, const std::string& sentence, Amendment& a,
                       const BuiltSizes* built = nullptr, int depth = 0) {
  using namespace amendment_detail;
  a.reply_is_final = true;
  a.problem = "This " + thingWord(g) + " has no part called '" + phrase + "'.";
  const auto* nearby = nearestPart(g, phrase);
  if (!nearby) { a.problem += " Its parts are: " + partNames(g) + "."; return; }
  a.problem += " Did you mean the " + nearby->name + "?";
  // the sentence with the misspelt words replaced by the part's name - whole words only, in any case - tried first
  bool replaced = false;
  const std::string rewritten = replaceWords(sentence, phrase, nearby->name, replaced);
  if (!replaced || depth > 0) return;
  nexa::knowledge::PhysicalGraph trial = g;
  if (amendUnderstandingImpl(trial, rewritten, built, depth + 1).applied) { a.suggestion = rewritten; a.problem += " Say: " + rewritten; a.corrected = true; }
}

namespace amendment_detail {
/** The parts that go with `ids` when they are taken away: what is part of them (by parent), and what is in them or
 *  fixed to them (opens through, attached to, contained) - never a storey. In the graph's order. */
inline std::vector<std::string> goesWith(const nexa::knowledge::PhysicalGraph& g, const std::set<std::string>& ids) {
  using namespace nexa::knowledge;
  std::set<std::string> with = ids;
  for (bool grew = true; grew;) {
    grew = false;
    for (const auto& p : g.parts) {
      if (with.count(p.id) || p.role == PartRole::Level) continue;
      bool goes = !p.parent.empty() && with.count(p.parent);
      for (const auto& r : g.relationships) {
        if (r.from == p.id && with.count(r.to) && (r.type == RelationType::OpensThrough || r.type == RelationType::AttachedTo)) goes = true;
        if (r.to == p.id && with.count(r.from) && r.type == RelationType::Contains) goes = true;
      }
      if (goes) { with.insert(p.id); grew = true; }
    }
  }
  // what would be left connected to nothing goes too (the Roof that rests only on the Walls): a part standing on nothing
  // is not a home the builder admits, so it is named with the rest and asked, never left floating
  for (bool grew = true; grew;) {
    grew = false;
    for (const auto& p : g.parts) {
      if (with.count(p.id) || p.role == PartRole::Level) continue;
      if (!p.parent.empty() && !with.count(p.parent) && g.part(p.parent)) continue;
      int touching = 0, toGone = 0;
      for (const auto& r : g.relationships) if (r.from == p.id || r.to == p.id) { ++touching; if (with.count(r.from == p.id ? r.to : r.from)) ++toGone; }
      if (touching > 0 && touching == toGone) { with.insert(p.id); grew = true; }
    }
  }
  std::vector<std::string> out; for (const auto& p : g.parts) if (with.count(p.id) && !ids.count(p.id)) out.push_back(p.id);
  return out;
}
/** "2 doors and 9 windows", "the Chimney". */
inline std::string partsInWords(const nexa::knowledge::PhysicalGraph& g, const std::vector<std::string>& ids) {
  std::string out;
  for (std::size_t k = 0; k < ids.size(); ++k) {
    const auto* p = g.part(ids[k]);
    const std::string one = p && p->count > 1 ? howMany(p->count, p->name) : "the " + nameOf(g, ids[k]);
    out += (k == 0 ? "" : k + 1 == ids.size() ? " and " : ", ") + one;
  }
  return out;
}
}  // namespace amendment_detail

/**
 * "remove the roof", "delete the chimney", "take the staircase away", "get rid of the door", "remove 1 window in front
 * of house ground floor": taking away is the inverse of adding (owner's run 2026-10-19 18:51; plan
 * docs/roadmap/OWNER-RUN-2026-10-19-1851-GAPS-PLAN.md section 3).
 *   - copies of a counted opening are taken from where they stand - the builder's own layout says which copy is "the
 *     window on the Ground Floor at the front" - and recorded on the part (`taken`), so no other copy moves; when the
 *     copies that match stand in more than one place and the person did not say which, NEXA asks (one question, with
 *     where they are and an example);
 *   - a whole part is taken away with what is part of it; what is in it or fixed to it is named first and asked
 *     ("the Walls hold 2 doors and 9 windows"), as a building model lists what goes with a deleted host;
 *   - a floor is not taken away, as a floor is not added: said plainly.
 * What was taken is kept (`taken_away`) so the builder's gate counts it as the person's word, not as missing. The
 * sentence is about this thing, so the reply is final; a part that does not exist gets the near miss.
 */
inline Amendment amendRemoveImpl(nexa::knowledge::PhysicalGraph& g, const std::string& sentence, const BuiltSizes* built = nullptr) {
  using namespace nexa::knowledge;
  using namespace amendment_detail;
  Amendment a;
  const auto w = wordsIn(fold(sentence));
  std::size_t i = 0;
  while (i < w.size() && oneOf(w[i], {"please", "can", "could", "you", "now", "also", "and", "then", "just"})) ++i;
  if (i >= w.size()) return a;
  std::size_t from = i, to = w.size();
  if (oneOf(w[i], {"remove", "delete", "erase"})) from = i + 1;
  else if (i + 2 < w.size() && w[i] == "get" && w[i + 1] == "rid" && w[i + 2] == "of") from = i + 3;
  else if (i + 1 < w.size() && w[i] == "take" && oneOf(w[i + 1], {"away", "off", "out"})) from = i + 2;
  else if (i + 2 < w.size() && w[i] == "take" && !oneOf(w[i + 1], {"back"})) {
    // "take the roof away", "take 1 window off the front": the word that ends the thing
    std::size_t end = w.size();
    for (std::size_t k = i + 2; k < w.size(); ++k) if (oneOf(w[k], {"away", "off", "out"})) { end = k; break; }
    if (end == w.size()) return a;
    from = i + 1;
    // what follows "off"/"out" says where it is taken from; "away" ends the sentence's thing
    std::vector<std::string> rest(w.begin(), w.end());
    if (w[end] == "away") rest.erase(rest.begin() + static_cast<std::ptrdiff_t>(end)); else rest[end] = "from";
    return amendRemoveImpl(g, "remove " + joinWords(rest, from, rest.size()), built);
  }
  else return a;
  a.understood = true; a.reply_is_final = true;
  if (from >= to) { a.problem = "Say which part to take away."; return a; }

  // how many: a number or "a"; "all", "every", "both" mean every copy
  int count = 0; std::string countSaid; bool every = false;
  if (const int c = countWord(w[from]); c > 0 && w[from] != "another") { count = c; countSaid = w[from]; ++from; }
  while (from < to && oneOf(w[from], {"the", "all", "every", "both", "of", "those", "these", "its", "that", "this"})) { if (oneOf(w[from], {"all", "every", "both"})) every = true; ++from; }
  if (from >= to) { a.problem = "Say which part to take away."; return a; }
  // the thing: the longest run of words from here, before the first place word, that names a part exactly; else the
  // whole run loosely ("the walls" for "Exterior Walls"). Words after it ("i want to see how it looks") are not a part.
  static const char* const kPlaces[] = {"through", "into", "in", "inside", "within", "on", "onto", "upon", "to", "under", "below", "beneath", "underneath",
                                        "above", "over", "between", "at", "from", "of"};
  auto isPlace = [&](const std::string& word) { for (const char* p : kPlaces) if (word == p) return true; return false; };
  std::size_t at = to;
  for (std::size_t k = from + 1; k < to; ++k) if (isPlace(w[k])) { at = k; break; }
  std::vector<PhysicalPart*> hits; std::size_t thingEnd = at;
  // a floor said alone by its order or its name ("1st floor", "the first floor", "ground floor", "upstairs", a slip such as
  // "1st fllor") is that floor, never a part that happens to be called "Floor" (the owner's run of 2026-11-07 17:47: "remove
  // 1st floor" took the model's part "Floor", which held every room, and "remove 1st fllor" was refused as no such part)
  {
    bool onlyFloorWords = from < at;
    for (std::size_t k = from; k < at && onlyFloorWords; ++k) onlyFloorWords = floorPhraseWord(w[k]);
    if (onlyFloorWords) {
      std::string orderNote;
      const std::string levelId = levelForPhrase(g, joinWords(w, from, at), orderNote);
      for (auto& p : g.parts) if (!levelId.empty() && p.id == levelId) { hits = {&p}; thingEnd = at; }
    }
  }
  for (std::size_t end = to; end > from && hits.empty(); --end) { hits = partsCalled(g, phraseOf(joinWords(w, from, end)), false); if (!hits.empty()) thingEnd = end; }
  // "remove ground floor window": a floor named before a part is where that part is, never the thing taken away. The
  // words after the floor's name, up to a place word, name the part (the owner's run of 2026-10-24 17:44 led here: once
  // floors could be taken away, this took the whole Ground Floor).
  if (hits.size() == 1 && hits.front()->role == PartRole::Level && thingEnd < at) {
    const auto named = partsCalled(g, phraseOf(joinWords(w, thingEnd, at)));
    if (named.size() == 1 && named.front()->role != PartRole::Level) { hits = named; thingEnd = at; }
  }
  if (hits.empty()) { hits = partsCalled(g, phraseOf(joinWords(w, from, at))); thingEnd = at; }
  const std::string thing = phraseOf(joinWords(w, from, thingEnd));
  if (hits.empty()) {
    // a part the person already took away, named again: said so, with the words that took it - never "no part called",
    // as if it had never been there (the owner's run of 2026-10-24 17:44 said "delete chimini" and "remove door" twice)
    const std::string named = phraseOf(joinWords(w, from, at));
    PhysicalGraph away; for (const auto& t : g.taken_away) away.parts.push_back(t.part);
    auto gone = partsCalled(away, named, false);
    if (gone.empty()) gone = partsCalled(away, named);
    if (gone.size() == 1) {
      const PhysicalPart& p = *gone.front();
      std::string said;
      for (const auto& t : g.taken_away) {
        if (t.part.id != p.id) continue;
        const auto q1 = t.source.find('"'), q2 = t.source.rfind('"');
        said = q1 != std::string::npos && q2 > q1 ? t.source.substr(q1 + 1, q2 - q1 - 1) : std::string();   // the latest taking
      }
      const bool many = p.count > 1 || derive_detail::soundsPlural(p.name);
      a.problem = "The " + p.name + (many ? " were" : " was") + " already taken away" + (said.empty() ? std::string() : " when you said \"" + said + "\"")
                + ", so there " + (many ? "are none" : "is none") + " to take away. Nothing has changed.";
      return a;
    }
    noSuchPart(g, named, sentence, a);
    return a;
  }
  if (hits.size() > 1) { std::vector<std::string> ids; for (auto* h : hits) ids.push_back(h->id); a.problem = "More than one part is called '" + thing + "': " + namesJoined(g, ids, " and ") + ". Which one should go?"; return a; }
  PhysicalPart& part = *hits.front();
  const std::string partId = part.id;
  // one copy in the person's words: "a window", never "a Windows" (a live answer names its part in the plural)
  const std::string one = derive_detail::soundsPlural(part.name) && part.name.size() > 1 ? [&] { std::string n = part.name; for (auto& c : n) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (n.size() > 3 && n.compare(n.size() - 3, 3, "ies") == 0) return n.substr(0, n.size() - 3) + "y"; return n.substr(0, n.size() - 1); }() : part.name;
  // the words said with the part's name that are not in it say where it is: "front door" is the door at the front, "ground
  // floor window" the window on the Ground Floor (2026-10-24: "remove front door" took the door on the right); then the
  // words after the thing ("on the first floor at the back")
  std::vector<std::string> placeWords;
  { const auto own = nexa::planning::vocabulary::wordsOf(part.name);
    for (std::size_t k = from; k < thingEnd; ++k)
      if (std::none_of(own.begin(), own.end(), [&](const std::string& o) { return sameWord(o, w[k]); })) placeWords.push_back(w[k]); }
  placeWords.insert(placeWords.end(), w.begin() + static_cast<std::ptrdiff_t>(thingEnd), w.begin() + static_cast<std::ptrdiff_t>(to));
  std::string levelNote;
  const std::string saidLevel = placeWords.empty() ? std::string() : levelForPhrase(g, joinWords(placeWords, 0, placeWords.size()), levelNote);
  const std::string saidSide = sideWordIn(placeWords);
  const bool pluralSaid = !thing.empty() && thing.back() == 's' && plural(nexa::planning::vocabulary::headWord(thing)) == nexa::planning::vocabulary::headWord(thing);
  const std::string source = std::string(kSaidByThePerson) + "\"" + sentence + "\"";

  if (part.role == PartRole::Level) {
    // A floor is taken away with what stands only on it (the owner's runs of 2026-10-19 18:51 and 2026-10-23 22:55 both
    // said "remove first floor"; until then it was refused "as a floor is not added"): the copies of the openings that
    // stand on it, what is part of it or fixed to it alone, and a way between floors that would then join fewer than
    // two. What it shares with a floor that stays (the floor structure that carries both) stays, on that floor. The
    // person's word on how many floors there are now wins over the first sentence's (`level_count_said`), so planning
    // never puts it back. The only floor is never taken away: the thing would have nothing to stand on.
    const auto levels = levelsFromTheGround(g);
    if (levels.size() <= 1) {
      a.problem = "The " + part.name + " is the only " + levelWord(false) + " of this " + thingWord(g) + ", and the " + thingWord(g)
                + " needs one to stand on, so NEXA has not taken it away.";
      return a;
    }
    std::size_t floorAt = 0; for (std::size_t k = 0; k < levels.size(); ++k) if (levels[k] == partId) floorAt = k;
    const std::string neighbour = floorAt > 0 ? levels[floorAt - 1] : levels[floorAt + 1];   // the floor that takes over what it shares
    auto otherLevel = [&](const std::string& id) { return id != partId && std::find(levels.begin(), levels.end(), id) != levels.end(); };
    // the copies standing on it, counted before anything changes (the builder's own layout says which stand where)
    struct Here { std::string id; int here = 0, total = 0; };
    std::vector<Here> copiesHere;
    for (const auto& p : g.parts) {
      if (p.role != PartRole::Opening) continue;
      const auto copies = copiesOf(g, p.id);
      Here h{p.id, 0, static_cast<int>(copies.size())};
      for (const auto& c : copies) if (c.level == partId) ++h.here;
      if (h.here > 0) copiesHere.push_back(h);
    }
    // what is part of it or fixed to it goes with it, unless it also carries, joins or stands on a floor that stays
    std::set<std::string> gone = {partId};
    for (const auto& id : goesWith(g, {partId})) {
      const bool sharesAFloor = std::any_of(g.relationships.begin(), g.relationships.end(), [&](const PhysicalRelation& r) {
        return (r.from == id && otherLevel(r.to)) || (r.to == id && otherLevel(r.from)); });
      if (!sharesAFloor) gone.insert(id);
    }
    // a way between floors that would join fewer than two - a way, by its role: a floor structure the model says
    // "connects" both floors is no way between them (a live answer of 2026-10-02 hung both floors under its "Floors")
    for (const auto& p : g.parts) {
      if (p.role != PartRole::Circulation) continue;
      std::set<std::string> joins;
      for (const auto& r : g.relationships) {
        if (r.type != RelationType::Connects) continue;
        if (r.from == p.id && (r.to == partId || otherLevel(r.to))) joins.insert(r.to);
        if (r.to == p.id && (r.from == partId || otherLevel(r.from))) joins.insert(r.from);
      }
      if (joins.count(partId) && joins.size() < 3) gone.insert(p.id);
    }
    // The rooms that stood on it are kept, on the floor beside it, with what is in them (the owner's review of 2026-11-07,
    // checkpoint 5: "try to preserve required rooms and openings by replanning them on the remaining floors when feasible";
    // until then they went with the floor): the planner lays them out there, or refuses - and then the refusal offers to take
    // them away with it (a.suggestion). Words after the floor that ask for what stands on it too ("and everything on it",
    // "with its rooms") take them, the rooms the planner laid out on it included.
    std::vector<std::string> keptRooms;
    {
      namespace voc = nexa::planning::vocabulary;
      bool takeWhatStands = false;
      for (std::size_t k = thingEnd; k < to; ++k)
        if (w[k] == "everything" || sameWord(w[k], voc::plainRoleNoun("space", true)) || sameWord(w[k], voc::plainRoleNoun("space", false))) takeWhatStands = true;
      if (!takeWhatStands) {
        std::set<std::string> keep;
        for (const auto& p : g.parts) if (p.role == PartRole::Space && gone.count(p.id)) { keep.insert(p.id); keptRooms.push_back(p.id); }
        for (bool grew = true; grew;) {
          grew = false;
          for (const auto& p : g.parts) if (gone.count(p.id) && !keep.count(p.id) && !p.parent.empty() && keep.count(p.parent)) { keep.insert(p.id); grew = true; }
        }
        for (const auto& id : keep) gone.erase(id);
        // a room the planner laid out on it, with no word of the answer tying it there, stays too: it is said with the rest
        if (built)
          for (const auto& p : g.parts) {
            if (p.role != PartRole::Space || keep.count(p.id)) continue;
            const auto it = built->find(p.id);
            if (it != built->end() && it->second.storey == partId) keptRooms.push_back(p.id);
          }
      } else if (built) {
        for (const auto& p : g.parts) {
          if (p.role != PartRole::Space || gone.count(p.id)) continue;
          const auto it = built->find(p.id);
          if (it != built->end() && it->second.storey == partId) gone.insert(p.id);
        }
      }
    }
    // the copies on it: the part keeps the rest; a part with none left goes whole
    std::vector<std::string> fewerWords;
    for (const auto& h : copiesHere) {
      if (gone.count(h.id)) continue;
      if (h.here >= h.total) { gone.insert(h.id); continue; }
      for (auto& q : g.parts) {
        if (q.id != h.id) continue;
        q.count = h.total - h.here; q.count_stated = true;
        q.placed.erase(std::remove_if(q.placed.begin(), q.placed.end(), [&](const PartPlacement& pl) { return pl.level == partId; }), q.placed.end());
        q.taken.erase(std::remove_if(q.taken.begin(), q.taken.end(), [&](const PartPlacement& pl) { return pl.level == partId; }), q.taken.end());
        fewerWords.push_back(howMany(h.here, q.name));
      }
    }
    // said before anything is erased, in the words of what was there
    const std::string floorName = part.name;
    std::vector<std::string> goneOthers; for (const auto& p : g.parts) if (gone.count(p.id) && p.id != partId) goneOthers.push_back(p.id);
    std::string with = partsInWords(g, goneOthers);
    for (std::size_t k = 0; k < fewerWords.size(); ++k) with += (with.empty() ? "" : k + 1 == fewerWords.size() ? " and " : ", ") + fewerWords[k];
    const int left = static_cast<int>(levels.size()) - 1;
    std::vector<std::string> leftIds; for (const auto& id : levels) if (id != partId) leftIds.push_back(id);
    a.explanation.push_back("Took away the " + floorName + (with.empty() ? std::string() : ", and " + with + " that stood on it") + ". There "
                            + (left == 1 ? "is" : "are") + " now " + std::to_string(left) + " " + levelWord(left != 1) + ": " + namesJoined(g, leftIds, " and ")
                            + ". Say \"take that back\" to have it again.");
    if (!keptRooms.empty()) {
      std::string keptWords = partsInWords(g, keptRooms);
      if (!keptWords.empty()) keptWords[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(keptWords[0])));
      a.explanation.push_back(keptWords + std::string(keptRooms.size() == 1 ? " that stood on it stays" : " that stood on it stay") + ", laid out again on the "
                              + nameOf(g, neighbour) + ".");
      // offered if they do not fit there: the floor taken away with them, said by the person
      a.suggestion = "remove the " + floorName + " and everything on it";
    }
    // what goes is kept as the person's word, with its relations; what stays and was part of it moves to the floor beside it
    for (const auto& p : g.parts) if (gone.count(p.id)) {
      TakenAway t; t.part = p; t.source = source;
      for (const auto& r : g.relationships) if (r.from == p.id || r.to == p.id) t.relations.push_back(r);
      g.taken_away.push_back(t);
    }
    // what stays keeps a parent that stays: the floor beside the one taken, or the nearest part above it that stays
    for (auto& p : g.parts) {
      if (gone.count(p.id) || p.parent.empty() || !gone.count(p.parent)) continue;
      std::string up = p.parent;
      for (int guard = 0; guard < 32 && !up.empty() && gone.count(up); ++guard) {
        if (up == partId) { up = neighbour; break; }
        const auto* above = g.part(up); up = above ? above->parent : std::string();
      }
      p.parent = up;
    }
    // a relation of something that stays to the floor taken away moves to the floor beside it, unless it is one between
    // floors (their order comes from their names) or it is already there; a relation of what went goes with it
    std::vector<PhysicalRelation> kept;
    for (auto r : g.relationships) {
      const bool fromGone = gone.count(r.from) != 0, toGone = gone.count(r.to) != 0;
      if (!fromGone && !toGone) { kept.push_back(r); continue; }
      if (fromGone && toGone) continue;
      const std::string& other = fromGone ? r.to : r.from;
      if ((fromGone ? r.from : r.to) != partId || otherLevel(other)) continue;
      (fromGone ? r.from : r.to) = neighbour;
      if (std::none_of(kept.begin(), kept.end(), [&](const PhysicalRelation& k) { return k.from == r.from && k.to == r.to && k.type == r.type; })
          && std::none_of(g.relationships.begin(), g.relationships.end(), [&](const PhysicalRelation& k) { return k.from == r.from && k.to == r.to && k.type == r.type; }))
        kept.push_back(r);
    }
    g.relationships = kept;
    g.dimensions.erase(std::remove_if(g.dimensions.begin(), g.dimensions.end(), [&](const PhysicalDimension& d) { return gone.count(d.part) != 0; }), g.dimensions.end());
    g.behaviours.erase(std::remove_if(g.behaviours.begin(), g.behaviours.end(), [&](const PhysicalBehaviour& b) { return gone.count(b.part) != 0; }), g.behaviours.end());
    for (auto& s : g.systems) s.materialised_by.erase(std::remove_if(s.materialised_by.begin(), s.materialised_by.end(), [&](const std::string& id) { return gone.count(id) != 0; }), s.materialised_by.end());
    g.parts.erase(std::remove_if(g.parts.begin(), g.parts.end(), [&](const PhysicalPart& p) { return gone.count(p.id) != 0; }), g.parts.end());
    g.systems.erase(std::remove_if(g.systems.begin(), g.systems.end(), [&](const PhysicalSystem& sys) {
      return std::none_of(g.parts.begin(), g.parts.end(), [&](const PhysicalPart& p) { return p.system == sys.id; })
          && std::any_of(g.taken_away.begin(), g.taken_away.end(), [&](const TakenAway& t) { return t.part.system == sys.id; }); }), g.systems.end());
    g.level_count_said = left;
    a.applied = true; a.part_id = partId; a.measure = "removed"; a.provenance = "user_stated";
    return a;
  }

  // ---- copies of a counted opening, from where they stand
  const bool someCopies = part.role == PartRole::Opening && !every && !(pluralSaid && count == 0 && saidLevel.empty() && saidSide.empty());
  if (someCopies) {
    const auto copies = copiesOf(g, partId);
    if (copies.size() > 1 || !saidLevel.empty() || !saidSide.empty()) {
      std::vector<CopyWhere> match;
      for (const auto& c : copies) if ((saidLevel.empty() || c.level == saidLevel) && (saidSide.empty() || c.side == saidSide)) match.push_back(c);
      const std::string saidWhere = (saidLevel.empty() ? std::string() : " on the " + nameOf(g, saidLevel)) + (saidSide.empty() ? std::string() : " " + sidePhrase(saidSide));
      const std::string many = plural(part.name);
      if (match.empty()) {
        a.problem = "There is no " + one + saidWhere + ". The " + many + " are on: " + whereCopies(g, copies) + ".";
        return a;
      }
      const int n = count > 0 ? count : pluralSaid ? static_cast<int>(match.size()) : 1;
      if (n > static_cast<int>(match.size())) {
        a.problem = std::string(match.size() == 1 ? "There is only 1 " + one : "There are only " + howMany(static_cast<int>(match.size()), part.name)) + saidWhere
                  + ". The " + many + " are on: " + whereCopies(g, copies) + ".";
        return a;
      }
      std::set<std::string> levelsHit, sidesHit;
      for (const auto& c : match) { levelsHit.insert(c.level); sidesHit.insert(c.side); }
      const bool floorOpen = saidLevel.empty() && levelsHit.size() > 1, sideOpen = saidSide.empty() && sidesHit.size() > 1;
      std::string chosenNote;
      if (n < static_cast<int>(match.size()) && (floorOpen || sideOpen)) {
        // which one, when nobody said: never asked first (owner's process of 2026-10-22). The copies taken are those
        // where there are the most of them, so what is left stays even, and among equals the last the builder placed
        // (the highest floor, then left, back, right, front) - said with its reason; the next words that name a floor or
        // a side take those instead. Until then this asked "Which floor, and which side?".
        const auto ordered = levelsFromTheGround(g);
        auto levelRank = [&](const std::string& id) { for (std::size_t k = 0; k < ordered.size(); ++k) if (ordered[k] == id) return static_cast<int>(k); return -1; };
        auto sideRank = [](const std::string& s) { return s == "left" ? 3 : s == "back" ? 2 : s == "right" ? 1 : 0; };   // filled front, right, back, left
        // how many stand at each place, counted before the sort (the comparator must not read the list it is sorting)
        std::map<std::pair<std::string, std::string>, int> standingAt;
        for (const auto& c : match) ++standingAt[{c.level, c.side}];
        auto here = [&](const CopyWhere& c) { const auto it = standingAt.find({c.level, c.side}); return it == standingAt.end() ? 0 : it->second; };
        std::stable_sort(match.begin(), match.end(), [&](const CopyWhere& x, const CopyWhere& y) {
          if (here(x) != here(y)) return here(x) > here(y);
          if (levelRank(x.level) != levelRank(y.level)) return levelRank(x.level) > levelRank(y.level);
          return sideRank(x.side) > sideRank(y.side);
        });
        int most = 0, least = 1 << 30; for (const auto& [place, k] : standingAt) { most = std::max(most, k); least = std::min(least, k); }
        chosenNote = std::string("NEXA chose which: ") + (most > least ? "where there are the most of them (" + std::to_string(most) + ")" : "every place has as many, so NEXA took the last one placed")
                   + ". Say a " + levelWord(false) + " or side to take away another instead.";
        if (floorOpen) a.assumed.missing.push_back("level");
        if (sideOpen) a.assumed.missing.push_back("side");
        for (const auto& id : ordered) a.assumed.floors.push_back(nameOf(g, id));
        a.assumed.sides = {"front", "back", "left", "right"};
        a.assumed.sentence = sentence;
      }
      if (n < static_cast<int>(copies.size())) {
        // the copies taken, by floor and side; the part keeps the rest, as said
        std::vector<std::pair<CopyWhere, int>> groups;
        for (int k = 0; k < n; ++k) {
          const CopyWhere& c = match[static_cast<std::size_t>(k)];
          auto it = std::find_if(groups.begin(), groups.end(), [&](const auto& gp) { return gp.first.level == c.level && gp.first.side == c.side; });
          if (it == groups.end()) groups.push_back({c, 1}); else ++it->second;
        }
        for (const auto& [c, k] : groups) part.taken.push_back({k, c.level, c.side});
        part.count = static_cast<int>(copies.size()) - n; part.count_stated = true;
        std::string where;
        for (std::size_t k = 0; k < groups.size(); ++k) where += (k == 0 ? "" : k + 1 == groups.size() ? " and " : ", ") + std::string(groups.size() > 1 ? std::to_string(groups[k].second) + " " : "") + whereCopy(g, groups[k].first);
        a.explanation.push_back("Took away " + (n > 1 ? howMany(n, part.name) : withArticle(one)) + " " + where + ". There " + (part.count == 1 ? "is" : "are") + " now " + howMany(part.count, part.name) + ".");
        if (!levelNote.empty()) a.explanation.push_back(levelNote);
        if (!chosenNote.empty()) a.explanation.push_back(chosenNote);
        a.applied = true; a.part_id = partId; a.measure = "taken"; a.provenance = "user_stated";
        return a;
      }
      // every copy matches: the whole part goes (below)
    }
  }
  // ---- a counted part that is not placed by floor and side: fewer of it
  if (part.role != PartRole::Opening && count > 0 && count < part.count && !every) {
    part.count -= count; part.count_stated = true; part.provenance = Provenance::UserStated; part.source = source;
    a.explanation.push_back("Took away " + howMany(count, part.name) + ". There " + (part.count == 1 ? "is" : "are") + " now " + howMany(part.count, part.name) + ".");
    a.applied = true; a.part_id = partId; a.measure = "taken"; a.provenance = "user_stated";
    return a;
  }

  // ---- the whole part, with what is part of it; what is in it or fixed to it is named first and asked
  const std::vector<std::string> with = goesWith(g, {partId});
  std::vector<std::string> unnamed;
  for (const auto& id : with) {
    const auto* q = g.part(id);
    const auto qw = wordsIn(fold(q ? q->name : id));
    bool named = false;
    for (std::size_t k = 0; k + qw.size() <= w.size() && !named; ++k) {
      bool all = !qw.empty();
      for (std::size_t m = 0; m < qw.size() && all; ++m) all = sameWord(w[k + m], qw[m]);
      named = all;
    }
    // what is part of a part the person names goes with it unasked
    const bool insideNamed = q && !q->parent.empty() && q->parent != partId && std::find(with.begin(), with.end(), q->parent) != with.end();
    if (!named && !insideNamed) unnamed.push_back(id);
  }
  // What it holds that the person did not name goes with it, and is said: never asked first (owner's process of
  // 2026-10-22); "take that back" returns all of it. Until then NEXA asked "Should all of it go? Say yes, or say what to
  // take away instead."
  const std::string heldNote = unnamed.empty() ? std::string()
      : "The " + part.name + " held " + partsInWords(g, unnamed) + ", so "
        + (unnamed.size() == 1 && !(g.part(unnamed[0]) && g.part(unnamed[0])->count > 1) ? "it" : "they") + " went too.";
  std::set<std::string> gone(with.begin(), with.end()); gone.insert(partId);
  std::vector<std::string> goneNames;
  for (const auto& p : g.parts) if (gone.count(p.id)) {
    TakenAway t; t.part = p; t.source = source;
    for (const auto& r : g.relationships) if (r.from == p.id || r.to == p.id) t.relations.push_back(r);
    g.taken_away.push_back(t);
    if (p.id != partId) goneNames.push_back(p.id);
  }
  const std::string what = part.count > 1 ? "all " + howMany(part.count, part.name) : "the " + part.name;
  const bool many = gone.size() > 1 || part.count > 1 || derive_detail::soundsPlural(part.name);
  const bool partMany = part.count > 1 || derive_detail::soundsPlural(part.name);
  const std::string withWords = goneNames.empty() ? std::string() : partsInWords(g, goneNames);
  g.relationships.erase(std::remove_if(g.relationships.begin(), g.relationships.end(), [&](const PhysicalRelation& r) { return gone.count(r.from) || gone.count(r.to); }), g.relationships.end());
  g.dimensions.erase(std::remove_if(g.dimensions.begin(), g.dimensions.end(), [&](const PhysicalDimension& d) { return gone.count(d.part) != 0; }), g.dimensions.end());
  g.behaviours.erase(std::remove_if(g.behaviours.begin(), g.behaviours.end(), [&](const PhysicalBehaviour& b) { return gone.count(b.part) != 0; }), g.behaviours.end());
  for (auto& s : g.systems) s.materialised_by.erase(std::remove_if(s.materialised_by.begin(), s.materialised_by.end(), [&](const std::string& id) { return gone.count(id) != 0; }), s.materialised_by.end());
  g.parts.erase(std::remove_if(g.parts.begin(), g.parts.end(), [&](const PhysicalPart& p) { return gone.count(p.id) != 0; }), g.parts.end());
  // a system left with no part is gone with them (the system 'Roof' with no parts is a hole the validator refuses)
  g.systems.erase(std::remove_if(g.systems.begin(), g.systems.end(), [&](const PhysicalSystem& sys) {
    return std::none_of(g.parts.begin(), g.parts.end(), [&](const PhysicalPart& p) { return p.system == sys.id; })
        && std::any_of(g.taken_away.begin(), g.taken_away.end(), [&](const TakenAway& t) { return t.part.system == sys.id; }); }), g.systems.end());
  a.explanation.push_back("Took away " + what + (withWords.empty() ? std::string() : ", and " + withWords + " with " + std::string(partMany ? "them" : "it")) + ". Say \"take that back\" to have " + (many ? "them" : "it") + " again.");
  if (!heldNote.empty()) a.explanation.push_back(heldNote);
  a.applied = true; a.part_id = partId; a.measure = "removed"; a.provenance = "user_stated";
  return a;
}

namespace amendment_detail {
/** Words that never name a part on their own: the asking and linking words of a question. */
inline bool stopWord(const std::string& w) {
  static const std::set<std::string> s = {"the", "a", "an", "is", "are", "there", "how", "many", "much", "what", "which", "where", "why", "who",
                                          "does", "do", "did", "has", "have", "it", "its", "this", "that", "these", "those", "of", "in", "on",
                                          "at", "to", "and", "or", "big", "tall", "long", "wide", "high", "thick", "size", "made", "any", "some",
                                          "nexa", "please", "you", "me", "i", "we", "be", "was", "were", "now", "so", "ok", "okay", "yes", "no",
                                          "not", "all", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten",
                                          "height", "length", "width", "material", "large", "small", "built", "deep"};
  return s.count(w) != 0;
}
inline bool unitWord(const std::string& w) {
  return oneOf(w, {"m", "cm", "mm", "metre", "metres", "meter", "meters", "centimetre", "centimetres", "centimeter", "centimeters",
                   "millimetre", "millimetres", "ft", "feet", "foot", "inch", "inches", "percent"});
}
/** "The Walls'", "The Chimney's". */
inline std::string possessive(const std::string& name) { return "The " + name + (!name.empty() && (name.back() == 's' || name.back() == 'S') ? "'" : "'s"); }

/** "too tall", "too short", "too wide", "too narrow": what a size outside the range is, in a person's words. */
inline std::string tooWord(const std::string& measure, bool above) {
  if (above) return "too " + measureAdjective(measure);
  if (measure == "height" || measure == "length") return "too short";
  if (measure == "width") return "too narrow";
  if (measure == "thickness") return "too thin";
  if (measure == "depth") return "too shallow";
  return "too small";
}

/**
 * N8 step 2: a size the builder would not build is refused here, in words, before anything is written: what was asked,
 * why it cannot be built, the range it can, and a sentence that can (2026-10-03: "make the first floor 50 metres
 * taller" would have been built at the 2.7 m default - shorter - without a word). Empty when the size can be built.
 */
inline std::string outsideBuiltRange(const nexa::knowledge::PhysicalPart& part, bool plural, const std::string& measure, double value, const BuiltSize* b, std::string& example) {
  example.clear();
  if (!b) return {};
  const auto r = b->range.find(measure);
  if (r == b->range.end()) return {};
  const auto [lo, hi] = r->second;
  if (value >= lo - 1e-9 && value <= hi + 1e-9) return {};
  const bool above = value > hi;
  const std::string adjective = measureAdjective(measure);
  example = "make the " + part.name + " " + plainMetres(above ? hi : lo) + " " + adjective;
  return "The " + part.name + " cannot be " + plainMetres(value) + " " + adjective + ": that is " + tooWord(measure, above) + ". NEXA builds "
         + (plural ? "them" : "it") + " between " + plainMetres(lo) + " and " + plainMetres(hi) + " " + adjective + ". Nothing was changed.";
}

/**
 * N8 step 2: a measure the plan marks as SHARED (`BuiltSize::shared`: the floor plan the storeys share). A sentence
 * that changes it on ONE sharer ("make the ground floor bigger") leaves every other sharer at the size it was built
 * at - written into the understanding as NEXA's own, so the plan keeps it there - and NEXA says so. A sentence that
 * changes it on the part that IS the whole ("make the walls bigger") carries every sharer holding a size of its own by
 * the same change, so the whole still means the whole; a sharer holding none follows by itself. `kind` and `amount`
 * are the sentence's ("scale" 1.2, "delta" 0.5 m, "absolute" 12 m). Nothing here names a building part: the plan says
 * who shares what. Returns the lines to say; none when nothing shared was touched.
 */
inline std::vector<std::string> carrySharedChange(nexa::knowledge::PhysicalGraph& g, const nexa::knowledge::PhysicalPart& part, const std::vector<std::string>& measures,
                                                   const std::string& kind, double amount, const BuiltSizes* built, const std::string& sentence, const std::string& withThem) {
  std::vector<std::string> lines;
  if (!built) return lines;
  const auto me = built->find(part.id);
  if (me == built->end()) return lines;
  std::map<std::string, std::vector<std::pair<std::string, double>>> kept;   // another part's name -> the sizes it keeps
  std::vector<std::string> carried;
  for (const std::string& k : measures) {
    const auto sh = me->second.shared.find(k);
    if (sh == me->second.shared.end()) continue;
    const auto measure = measureOfWord(k);
    if (!measure) continue;
    for (const auto& [otherId, ob] : *built) {
      if (otherId == part.id) continue;
      const auto os = ob.shared.find(k);
      if (os == ob.shared.end() || os->second.group != sh->second.group || os->second.whole) continue;   // only the members follow or keep
      const nexa::knowledge::PhysicalPart* other = g.part(otherId);
      if (!other) continue;
      nexa::knowledge::PhysicalDimension* own = nullptr;
      for (auto& d : g.dimensions) if (d.part == otherId && d.measure == *measure && std::isfinite(d.value) && d.value > 0.0) { own = &d; break; }
      if (sh->second.whole) {
        if (!own) continue;   // it has no size of its own: it follows the whole by itself
        const double before = own->si();
        own->value = kind == "scale" ? before * amount : kind == "delta" ? before + amount : amount;
        own->unit = nexa::knowledge::Unit::M; own->provenance = nexa::knowledge::Provenance::Derived;
        own->source = "derived from \"" + sentence + "\": the " + part.name + " changed, and the " + other->name + " with " + withThem.substr(withThem.find(' ') + 1);
        if (std::find(carried.begin(), carried.end(), other->name) == carried.end()) carried.push_back(other->name);
      } else {
        if (own || !ob.has(k)) continue;   // its own size stands; or nothing was built to keep
        nexa::knowledge::PhysicalDimension d; d.part = otherId; d.measure = *measure; d.value = ob.m.at(k); d.unit = nexa::knowledge::Unit::M; d.provenance = nexa::knowledge::Provenance::Derived;
        d.source = "kept at the " + plainMetres(d.value) + " NEXA built it: \"" + sentence + "\" changed the " + part.name + " only";
        g.dimensions.push_back(d);
        kept[other->name].push_back(std::make_pair(k, d.value));
      }
    }
  }
  for (const auto& [name, sizes] : kept) lines.push_back("The " + name + " stays " + sizeWords(sizes) + ", as NEXA built it.");
  if (!carried.empty()) {
    std::string who;
    for (std::size_t i = 0; i < carried.size(); ++i) who += (i == 0 ? "The " : i + 1 == carried.size() ? " and the " : ", the ") + carried[i];
    lines.push_back(who + (carried.size() > 1 ? " change " : " changes ") + withThem + ".");
  }
  return lines;
}
}  // namespace amendment_detail

/**
 * Where a part is, in words ("in the Walls", "on the Roof", "joining the Ground Floor and the First Floor"), from what the
 * understanding records - never guessed. Empty when nothing says.
 */
inline std::string whereWords(const nexa::knowledge::PhysicalGraph& g, const nexa::knowledge::PhysicalPart& p) {
  using namespace nexa::knowledge;
  using namespace amendment_detail;
  for (const auto& r : g.relationships) if (r.type == RelationType::OpensThrough && r.from == p.id && g.part(r.to)) return "in the " + nameOf(g, r.to);
  std::vector<std::string> joins;
  for (const auto& r : g.relationships) if (r.type == RelationType::Connects && r.from == p.id && g.part(r.to)) joins.push_back(r.to);
  if (!joins.empty()) return "joining " + namesJoined(g, joins, " and ");
  for (const auto& r : g.relationships) {
    if (r.type == RelationType::Contains && r.to == p.id && g.part(r.from)) return std::string(g.part(r.from)->role == PartRole::Level ? "on the " : "in the ") + nameOf(g, r.from);
    if (r.type == RelationType::Supports && r.to == p.id && g.part(r.from)) return "on the " + nameOf(g, r.from);
    if (r.type == RelationType::AttachedTo && r.from == p.id && g.part(r.to)) return "on the " + nameOf(g, r.to);
  }
  if (!p.parent.empty() && g.part(p.parent)) return "in the " + nameOf(g, p.parent);
  return {};
}

/** How big a part is, plainly: what the understanding records and who said it, else how NEXA built it; empty if neither. */
inline std::string sizeFacts(const nexa::knowledge::PhysicalGraph& g, const nexa::knowledge::PhysicalPart& p, const BuiltSizes* built) {
  using namespace nexa::knowledge;
  using namespace amendment_detail;
  std::vector<std::pair<std::string, double>> said; bool person = false, worked = false;
  for (const auto& d : g.dimensions) {
    if (d.part != p.id || !std::isfinite(d.value) || d.value <= 0.0) continue;
    said.push_back({wordOfMeasure(d.measure), d.si()});
    if (d.provenance == Provenance::UserStated) person = true; else if (d.provenance == Provenance::Derived) worked = true;
  }
  if (!said.empty()) return sizeWords(said) + (person ? " (as you said)" : worked ? " (worked out from what you said)" : " (the model's estimate)");
  if (built) if (auto it = built->find(p.id); it != built->end()) {
    std::vector<std::pair<std::string, double>> b;
    for (const char* k : {"length", "width", "height"}) if (it->second.has(k)) b.push_back({k, it->second.m.at(k)});
    if (!b.empty()) return "built " + sizeWords(b) + " (NEXA's guess; no size was said)";
  }
  return {};
}

/** Whether a sentence ASKS rather than tells: "there are six windows?", "how many windows are there", "is the door in the
 *  walls". A sentence that starts with something to do is a request even with a question mark ("make the roof flat?"). */
inline bool asksSomething(const std::string& sentence) {
  using namespace amendment_detail;
  std::string t = sentence;
  while (!t.empty()) {
    const unsigned char c = static_cast<unsigned char>(t.back());
    if (std::isspace(c) || c == '"' || c == '\'') { t.pop_back(); continue; }
    if (t.size() >= 3 && static_cast<unsigned char>(t[t.size() - 3]) == 0xE2 && static_cast<unsigned char>(t[t.size() - 2]) == 0x80) { t.resize(t.size() - 3); continue; }
    break;
  }
  const bool mark = !t.empty() && t.back() == '?';
  const auto w = wordsIn(fold(sentence));
  std::size_t i = 0;
  while (i < w.size() && oneOf(w[i], {"so", "and", "ok", "okay", "hey", "nexa", "well", "then", "now", "but"})) ++i;
  if (i >= w.size()) return false;
  const std::string& f = w[i];
  if (oneOf(f, {"how", "what", "which", "where", "why", "who", "whose", "when"})) return true;
  if (oneOf(f, {"is", "are", "does", "do", "did", "has", "have", "was", "were", "isnt", "arent", "doesnt"})) return true;
  if (oneOf(f, {"can", "could", "would", "will", "should", "shall"})) return mark && !(i + 1 < w.size() && oneOf(w[i + 1], {"you", "u", "we", "i"}));
  if (oneOf(f, {"please"})) return false;
  return mark && !nexa::intent::ModificationInterpreter::isActionWord(f);
}

/**
 * Whether the words, past "the" or "this", are only a part's name ("chimney", "the roof", "the ground floor"), or one
 * word that is a near miss of one. Only the WHOLE phrase may name the part: matched by its last words, "there are six
 * windows" and "put a chimney on the roof" would read as naming the Windows and the Roof, and never be applied.
 */
inline bool namesOnlyAPart(nexa::knowledge::PhysicalGraph& g, const std::string& sentence) {
  using namespace amendment_detail;
  std::vector<std::string> rest;
  for (const auto& x : wordsIn(fold(sentence))) if (!oneOf(x, {"the", "a", "an", "this", "that", "my", "its", "nexa", "please"})) rest.push_back(x);
  if (rest.empty() || rest.size() > 4) return false;
  const std::string phrase = joinWords(rest, 0, rest.size());
  if (partsCalled(g, phrase, false).size() == 1) return true;
  return rest.size() == 1 && !nexa::intent::ModificationInterpreter::knowsWord(phrase) && nexa::intent::ModificationInterpreter::nearestKnownWord(phrase).empty()
         && nearestPart(g, phrase) != nullptr;
}

/**
 * The reply to a sentence that asks about the thing, or that only names a part (2026-10-02, the owner's run: "there are
 * six windows?" was applied as a statement and took a window away; "chimney" alone was refused as an unknown verb).
 * Answered from what NEXA knows - the understanding, and how it was built - and nothing changes. A yes-or-no question
 * about how many offers the sentence that would make it so, tried on a copy first; a part's name alone is described,
 * with one thing the person could say about it, tried first too. `understood` is false when `justNamed` and the words
 * turn out to name no part, so the readers after this one try them.
 */
inline Amendment answerAbout(nexa::knowledge::PhysicalGraph& g, const std::string& sentence, const BuiltSizes* built, bool justNamed, int depth) {
  using namespace nexa::knowledge;
  using namespace amendment_detail;
  Amendment a; a.understood = true; a.reply_is_final = true;
  const auto w = wordsIn(fold(sentence));
  auto has = [&](std::initializer_list<const char*> ws) { for (const auto& x : w) for (const char* y : ws) if (x == y) return true; return false; };
  // the part asked about: the longest run of words naming exactly one part - by its name, then by its last words
  const PhysicalPart* part = nullptr; std::string misspelt;
  for (int pass = 0; pass < 2 && !part; ++pass)
    for (std::size_t len = std::min<std::size_t>(w.size(), 5); len >= 1 && !part; --len)
      for (std::size_t s = 0; s + len <= w.size() && !part; ++s) {
        if (len == 1 && stopWord(w[s])) continue;
        const auto hits = partsCalled(g, joinWords(w, s, s + len), pass == 1);
        if (hits.size() == 1) part = hits.front();
      }
  const std::string thing = thingWord(g);
  // a part the person took away, named in the words: what happened to it, and how to have it again (the owner's run of
  // 2026-10-23 22:55: "you done wrong because if you remove the front door then how user can enter into the room house?"
  // after "remove fornt door" was answered "I can say how many of a part there are ..."). Its name said in full wins over
  // a near miss of a part that stands: in the Studio "room" was taken for the Roof, one letter away (P10_35, 2026-10-24).
  if (!part && !justNamed && !g.taken_away.empty()) {
    PhysicalGraph away; for (const auto& t : g.taken_away) away.parts.push_back(t.part);
    const PhysicalPart* gone = nullptr;
    for (int pass = 0; pass < 2 && !gone; ++pass)
      for (std::size_t len = std::min<std::size_t>(w.size(), 5); len >= 1 && !gone; --len)
        for (std::size_t s = 0; s + len <= w.size() && !gone; ++s) {
          if (len == 1 && stopWord(w[s])) continue;
          const auto hits = partsCalled(away, joinWords(w, s, s + len), pass == 1);
          if (hits.size() == 1) gone = hits.front();
        }
    if (gone) {
      const TakenAway* t = nullptr; for (const auto& x : g.taken_away) if (x.part.id == gone->id) t = &x;
      std::string said;
      if (t) { const auto q1 = t->source.find('"'), q2 = t->source.rfind('"'); if (q1 != std::string::npos && q2 > q1) said = t->source.substr(q1 + 1, q2 - q1 - 1); }
      const std::string lowerName = nexa::planning::vocabulary::lower(gone->name);
      std::string reply = "The " + gone->name + (gone->count > 1 || derive_detail::soundsPlural(gone->name) ? " were" : " was") + " taken away"
                        + (said.empty() ? std::string() : " when you said \"" + said + "\"") + ", so this " + thing + " has no " + lowerName + " now.";
      if (depth == 0)
        for (const std::string& ex : {"add " + withArticle(lowerName), "add " + lowerName}) {
          PhysicalGraph trial = g;
          if (amendUnderstandingImpl(trial, ex, built, depth + 1).applied) { a.suggestion = ex; reply += " To have one again, say: " + ex + "."; break; }
        }
      a.answer = reply;
      return a;
    }
  }
  if (!part)
    for (const auto& x : w)
      if (!stopWord(x) && x.size() >= 3 && !nexa::intent::ModificationInterpreter::knowsWord(x) && nexa::intent::ModificationInterpreter::nearestKnownWord(x).empty())
        if (const auto* near = nearestPart(g, x)) { part = near; misspelt = x; break; }
  if (!part) {
    if (justNamed) { a.understood = false; a.reply_is_final = false; return a; }
    // about the thing as a whole
    if (has({"it", "this", "thing", "everything", "parts", "pieces"}) || has({thing.c_str()})) {
      a.answer = "The " + (g.subject.empty() ? thing : g.subject) + " has " + std::to_string(g.parts.size()) + " parts: " + partNames(g) + ".";
      if (has({"made", "material", "materials"})) {
        std::string said; for (const auto& p : g.parts) if (!p.material.empty()) said += (said.empty() ? "" : ", ") + p.name + " " + p.material;
        a.answer += said.empty() ? std::string(" No one has said what they are made of yet.") : " Made of: " + said + ".";
      }
      return a;
    }
    // "the floors" (storeys, levels) are the storeys themselves, however many parts they are (the owner's run of
    // 2026-10-20: "i said two floors but you make 1 floor only why?" must be answered with the floors there are)
    if (std::any_of(w.begin(), w.end(), [](const std::string& x) { return nexa::planning::vocabulary::meansTheLevels(x) || x == levelWord(false); })) {
      const auto ordered = levelsFromTheGround(g);
      if (!ordered.empty()) {
        int askedN = 0; for (const auto& x : w) { const int c = countWord(x); if (c > 0 && !oneOf(x, {"a", "an", "another"})) { askedN = c; break; } }
        const int n = static_cast<int>(ordered.size());
        const std::string count = n == 1 ? "there is 1 " + levelWord(false) : "there are " + std::to_string(n) + " " + levelWord(true);
        a.answer = (askedN > 0 ? std::string(askedN == n ? "Yes: " : "No: ") : std::string()) + (askedN > 0 ? count : capitalised(count)) + ": " + namesJoined(g, ordered, " and ") + ".";
        return a;
      }
    }
    std::string example; for (const auto& p : g.parts) if (p.role == PartRole::Opening) { example = plural(p.name); break; }
    if (example.empty() && !g.parts.empty()) example = plural(g.parts.front().name);
    a.answer = std::string("I can say how many of a part there are, where it is, what it is and how big it is.") + (example.empty() ? std::string() : " For example: how many " + example + " are there?");
    return a;
  }
  a.part_id = part->id;
  const std::string name = part->name;
  const int n = std::max(1, part->count);
  const bool many = n > 1 || derive_detail::soundsPlural(name);
  const std::string subject = n > 1 && !derive_detail::soundsPlural(name) ? "The " + std::to_string(n) + " " + plural(name) : "The " + name;
  const std::string isAre = many ? " are " : " is ";
  const std::string howManyWords = n == 1 ? "there is 1 " + nexa::planning::vocabulary::lower(name) : "there are " + howMany(n, name);
  const std::string where = whereWords(g, *part), size = sizeFacts(g, *part, built);
  // a number the person asked about ("six windows?"), never a size ("2 m") or an article
  int askedN = 0; std::string askedWord;
  for (std::size_t k = 0; k < w.size(); ++k) {
    const int c = countWord(w[k]);
    if (c < 1 || oneOf(w[k], {"a", "an", "another"}) || (k + 1 < w.size() && unitWord(w[k + 1]))) continue;
    askedN = c; askedWord = w[k]; break;
  }
  const bool aboutSize = has({"big", "tall", "long", "wide", "high", "thick", "size", "height", "length", "width", "large", "small", "deep"});
  std::string reply = misspelt.empty() ? std::string() : "Taking '" + misspelt + "' to mean the " + name + ". ";
  if (askedN > 0 && !aboutSize) {
    reply += std::string(askedN == n ? "Yes: " : "No: ") + howManyWords + (where.empty() ? std::string() : ", " + where) + ".";
    if (askedN != n && depth == 0) {
      const std::string offer = std::string("there ") + (askedN == 1 ? "is " : "are ") + askedWord + " " + (askedN == 1 ? nexa::planning::vocabulary::lower(name) : plural(name));
      PhysicalGraph trial = g;
      if (amendUnderstandingImpl(trial, offer, built, depth + 1).applied) { a.suggestion = offer; reply += " To have " + askedWord + ", say: " + offer; }
    }
  } else if (has({"many"})) reply += capitalised(howManyWords) + (where.empty() ? std::string() : ", " + where) + ".";
  else if (has({"where"})) reply += where.empty() ? "NEXA does not know where the " + name + (many ? " are" : " is") + " yet." : subject + isAre + where + ".";
  else if (has({"made", "material", "materials"})) reply += part->material.empty() ? "No one has said what the " + name + (many ? " are" : " is") + " made of yet." : subject + isAre + "made of " + part->material + ".";
  else if (aboutSize) {
    if (size.empty()) reply += "No size is known for the " + name + " yet.";
    else if (n > 1) {
      // the copies of one part are one size - a change to one changes them all (the owner's run of 2026-10-23 22:55:
      // "why you have added three different size of chimini?": three identical boxes, seen up close from one side)
      reply += subject + " are all the same size: each is " + size + ".";
      if (has({"differ", "differs", "different", "differently", "same", "look", "looks", "see", "seeing", "seen", "ui", "view", "picture"}))
        reply += " In a close view the nearer ones look bigger, and each is seen from another side.";
    } else reply += subject + isAre + size + ".";
  }
  else {
    const std::string what = part->role == PartRole::Unknown ? "part of this " + thing : plainRole(part->role, many);
    reply += subject + isAre + what + (where.empty() ? std::string() : ", " + where) + ".";
    if (!size.empty()) reply += " " + capitalised(size) + ".";
    if (justNamed && depth == 0) {
      // one thing that can be said about it, tried first, so the button it becomes always works
      const auto bit = built ? built->find(part->id) : BuiltSizes::const_iterator{};
      const bool canGrowTaller = (built && bit != built->end() && bit->second.has("height") && !bit->second.set_by.count("height"))
                              || std::any_of(g.dimensions.begin(), g.dimensions.end(), [&](const PhysicalDimension& d) { return d.part == part->id && d.measure == Measure::Height; });
      for (const std::string& ex : {"make the " + name + (canGrowTaller ? " taller" : " bigger"), "make the " + name + " bigger"}) {
        PhysicalGraph trial = g;
        if (amendUnderstandingImpl(trial, ex, built, depth + 1).applied) { a.suggestion = ex; reply += " You can say, for example: " + ex + "."; break; }
      }
    }
  }
  a.answer = reply;
  return a;
}

/**
 * Reads the sentence, finds the one part it names in the understanding, and records the size it states. Returns what
 * happened; the graph is changed only when `applied` is true, and then by exactly one dimension entry (any earlier
 * entry for the same measure family of that part is replaced, so a stated size supersedes an estimate rather than
 * sitting beside it). A relative change of a part the understanding gives no size starts from the size it was BUILT at
 * (`built`, 2026-10-02), and a measure another part decides is never written here: the reply names the part to change.
 */
/**
 * A size among the words of a thing added - "add a bedroom 50 m wide", "add a 4 m by 3 m store beside the kitchen" - is the
 * thing's size, never part of its name (2026-10-31: the owner's "add a bedroom 50 m wide" added a part CALLED "bedroom 50 m
 * wide", 0.6 m wide, standing on the roof). The size words are lifted out and returned in `sizeTail`; what is left is the
 * add sentence for the add reader, and the size is then read by the size reader on the part just added ("make the
 * <part> 50 m wide") - one sentence, two readers, each doing what it does. Only an add sentence is split: anything else
 * comes back unchanged with an empty tail.
 */
inline std::string splitSizeFromAdd(const std::string& sentence, std::string& sizeTail) {
  sizeTail.clear();
  std::vector<std::string> t; std::string cur;   // the sentence's own words, lower-cased, "2.5" kept whole
  for (char c : sentence) { if (std::isspace(static_cast<unsigned char>(c))) { if (!cur.empty()) t.push_back(cur); cur.clear(); } else cur += static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
  if (!cur.empty()) t.push_back(cur);
  for (auto& w : t) while (!w.empty() && (w.back() == ',' || w.back() == '.' || w.back() == ';' || w.back() == '!')) w.pop_back();
  std::size_t i = 0;
  while (i < t.size() && amendment_detail::oneOf(t[i], {"please", "can", "could", "you", "now", "also", "and", "then"})) ++i;
  if (i >= t.size() || (t[i] != "add" && t[i] != "put")) return sentence;
  auto isNumber = [](const std::string& w) { if (w.empty()) return false; int dots = 0; for (char c : w) { if (c == '.') { if (++dots > 1) return false; } else if (!std::isdigit(static_cast<unsigned char>(c))) return false; } return std::isdigit(static_cast<unsigned char>(w[0])) != 0 || (w.size() > 1 && w[0] == '.'); };
  auto isUnit = [](const std::string& w) { return amendment_detail::oneOf(w, {"m", "metre", "metres", "meter", "meters", "cm", "mm", "ft", "feet", "foot", "inch", "inches"}); };
  auto isMeasure = [](const std::string& w) { return amendment_detail::oneOf(w, {"wide", "long", "tall", "high", "deep", "thick", "width", "length", "height"}); };
  // the first size among the words after the verb, and how many words it spans: "50 m wide", "4 m by 3 m", "4 by 3 m",
  // each possibly followed by "and" or "by" another
  std::size_t from = t.size(), to = t.size();
  for (std::size_t k = i + 1; k < t.size(); ++k) {
    std::size_t span = 0;
    if (!isNumber(t[k])) continue;
    if (k + 2 < t.size() && isUnit(t[k + 1]) && isMeasure(t[k + 2])) span = 3;
    else if (k + 4 < t.size() && isUnit(t[k + 1]) && (t[k + 2] == "by" || t[k + 2] == "x") && isNumber(t[k + 3]) && isUnit(t[k + 4])) span = 5;
    else if (k + 3 < t.size() && (t[k + 1] == "by" || t[k + 1] == "x") && isNumber(t[k + 2]) && isUnit(t[k + 3])) span = 4;
    if (span == 0) continue;
    from = k; to = k + span;
    for (bool more = true; more;) {   // "... and 3 m tall", "... by 3 m tall"
      more = false;
      if (to + 3 < t.size() + 0 && (t[to] == "and" || t[to] == "by" || t[to] == ",") && isNumber(t[to + 1]) && isUnit(t[to + 2]) && isMeasure(t[to + 3])) { to += 4; more = true; }
    }
    break;
  }
  if (from == t.size()) return sentence;
  sizeTail = amendment_detail::joinWords(t, from, to);
  std::vector<std::string> rest(t.begin(), t.begin() + static_cast<std::ptrdiff_t>(from));
  rest.insert(rest.end(), t.begin() + static_cast<std::ptrdiff_t>(to), t.end());
  // "add a 4 m by 3 m store": the article stays with the thing ("add a store")
  return amendment_detail::joinWords(rest, 0, rest.size());
}

inline Amendment amendUnderstandingImpl(nexa::knowledge::PhysicalGraph& g, const std::string& sentence, const BuiltSizes* built, int depth) {
  using namespace nexa::knowledge;
  using namespace amendment_detail;
  // a question is answered and never applied; a part's name alone is described (2026-10-02)
  if (asksSomething(sentence)) { Amendment q = answerAbout(g, sentence, built, false, depth); q.intent = nexa::intent::ModificationInterpreter::read(sentence); return q; }
  if (namesOnlyAPart(g, sentence)) { Amendment d = answerAbout(g, sentence, built, true, depth); if (d.understood) { d.intent = nexa::intent::ModificationInterpreter::read(sentence); return d; } }
  // something added or counted is read first: "put a chimney on the roof" would otherwise read as moving a part called
  // "chimney", and "add" is no verb of the sentence reader at all
  {
    std::string sizeTail;
    const std::string addSentence = splitSizeFromAdd(sentence, sizeTail);
    Amendment added = amendAddImpl(g, addSentence, built);
    if (added.understood) {
      // the size said with the thing, read on the part just added by the size reader; a size it cannot read is said, and
      // the thing stands at its usual size until the person says it again
      if (added.applied && !sizeTail.empty() && !added.part_id.empty() && depth < 3) {
        const std::string sizeSentence = "make the " + nameOf(g, added.part_id) + " " + sizeTail;
        const Amendment sized = amendUnderstandingImpl(g, sizeSentence, built, depth + 1);
        if (sized.applied) for (const auto& line : sized.explanation) added.explanation.push_back(line);
        else added.explanation.push_back("The size \"" + sizeTail + "\" was not read" + (sized.problem.empty() ? std::string() : " (" + sized.problem + ")") + "; to size it, say: " + sizeSentence + ".");
      }
      added.intent = nexa::intent::ModificationInterpreter::read(sentence); return added;
    }
    Amendment removed = amendRemoveImpl(g, sentence, built);
    if (removed.understood) { removed.intent = nexa::intent::ModificationInterpreter::read(sentence); return removed; }
  }
  Amendment a;
  a.intent = nexa::intent::ModificationInterpreter::read(sentence);
  if (!a.intent.understood) {
    // not a size or a shape: a statement of how parts relate ("the staircase connects ..."), or of where a part is or
    // what it is ("the door is in the walls", "the hall is a room")
    Amendment r = amendRelationImpl(g, sentence);
    if (r.understood) { r.intent = a.intent; return r; }
    Amendment is = amendIsImpl(g, sentence);
    if (is.understood) { is.intent = a.intent; return is; }
    // a word NEXA almost knows ("biger"): the sentence with the word it is a slip of, tried on a copy first, is offered
    if (depth == 0 && !a.intent.unrecognised.empty()) {
      const std::string slip = a.intent.unrecognised.back();
      const std::string fix = nexa::intent::ModificationInterpreter::nearestKnownWord(slip, {"there"});
      bool replaced = false;
      const std::string rewritten = fix.empty() ? std::string() : replaceWords(sentence, slip, fix, replaced);
      if (replaced) {
        PhysicalGraph trial = g;
        if (amendUnderstandingImpl(trial, rewritten, built, depth + 1).applied) {
          a.understood = true; a.reply_is_final = true; a.suggestion = rewritten; a.corrected = true;
          a.problem = "I do not know the word \"" + slip + "\". Did you mean \"" + fix + "\"? Say: " + rewritten;
          return a;
        }
      }
    }
    a.problem = a.intent.problem.empty() ? "I did not understand that" : a.intent.problem; return a;
  }
  a.understood = true;
  const auto& m = a.intent;

  // ---- a shape statement: "make the roof flat" -> the roof part's shape is a plate, said by the person
  if (m.verb == "reshape") {
    if (m.target_is_whole || m.target.empty()) { a.problem = "say which part should be " + m.new_shape; return a; }
    const std::string wantShape = fold(m.target);
    std::vector<PhysicalPart*> found = partsCalled(g, wantShape, false);
    std::string onlyWhere;
    if (found.empty()) { found = partsCalled(g, wantShape); if (found.size() == 1) onlyWhere = wherePart(*found.front(), wantShape); }
    if (found.empty()) { noSuchPart(g, m.target, sentence, a, built, depth); return a; }
    if (found.size() > 1) { a.problem = "more than one part is called '" + m.target + "'; say which"; return a; }
    const auto shape = shapeFrom(m.new_shape);
    if (!shape) { a.problem = "I do not know the shape '" + m.new_shape + "'"; return a; }
    PhysicalPart& part = *found.front();
    part.shape = *shape;
    a.applied = true; a.part_id = part.id; a.measure = "shape"; a.provenance = "user_stated";
    // the shape in the person's own words: "flat", "round", "square" (never "a plate", "stated, was unknown")
    const std::string said = m.new_shape == "plate" ? "flat" : m.new_shape == "cylinder" ? "round" : m.new_shape == "box" ? "square" : m.new_shape == "sphere" ? "round, like a ball" : m.new_shape;
    a.explanation.push_back("The " + part.name + (derive_detail::soundsPlural(part.name) ? " are" : " is") + " now " + said + ".");
    if (!onlyWhere.empty()) a.explanation.push_back(whereOnlyNote(part.name, onlyWhere));
    return a;
  }
  if (m.verb != "resize") {
    // the example names a part of this answer: no part name is written in this file
    a.problem = "that changes how the thing is shown, not what is known about it; here I can change a part's size or shape"
              + (g.parts.empty() ? std::string() : ", for example: make the " + g.parts.front().name + " 2 m long");
    return a;
  }
  if (m.target_is_whole || m.target.empty()) {
    a.problem = "Say which part: the whole " + thingWord(g) + " is as big as its parts make it" + (g.parts.empty() ? std::string() : ", for example: make the " + g.parts.front().name + " bigger") + ".";
    return a;
  }

  // ---- the one part the sentence names: by name or by id, singular or plural; then by its last words ("the
  //      ground-floor walls" are the Walls, and "ground floor" says where - which NEXA cannot yet honour, and says so)
  const std::string want = fold(m.target);
  std::vector<PhysicalPart*> hits = partsCalled(g, want, false);
  std::string onlyWhere;
  if (hits.empty()) { hits = partsCalled(g, want); if (hits.size() == 1) onlyWhere = wherePart(*hits.front(), want); }
  if (hits.empty()) { noSuchPart(g, m.target, sentence, a, built, depth); return a; }
  if (hits.size() > 1) { a.problem = "more than one part is called '" + m.target + "'; say which"; return a; }
  PhysicalPart& part = *hits.front();
  const bool pl = derive_detail::soundsPlural(part.name) || part.count > 1;
  const std::string subject = part.count > 1 && !derive_detail::soundsPlural(part.name) ? "The " + std::to_string(part.count) + " " + plural(part.name) : "The " + part.name;
  const std::string isAre = pl ? " are " : " is ";
  const BuiltSize* b = nullptr;
  if (built) if (auto it = built->find(part.id); it != built->end()) b = &it->second;
  // a sentence that would change, on the part that decides it, what another part decides - tried first
  auto redirect = [&](const std::string& measure, const BuiltSize::By& by) {
    std::string out;
    if (by.part.empty() || !g.part(by.part) || depth > 0) return out;
    const std::string other = nameOf(g, by.part);
    const int dir = m.amount_kind == "scale" ? (m.amount >= 1.0 ? 1 : -1) : (m.amount >= 0.0 ? 1 : -1);
    const std::string ex = m.amount_kind == "absolute" ? "make the " + other + " " + plainMetres(m.amount) + " " + measureAdjective(measure)
                         : m.amount_kind == "delta" ? "make the " + other + " " + comparativeOf(measure, dir) + " by " + plainMetres(std::fabs(m.amount))
                         : "make the " + other + " " + comparativeOf(measure, dir);
    PhysicalGraph trial = g;
    if (amendUnderstandingImpl(trial, ex, built, depth + 1).applied) out = ex;
    return out;
  };

  // ---- "make the walls bigger": no measure named, so every size known for the part grows by the same factor
  //      (2026-10-02: the card's "Make it bigger" button). Each result depends on a previous size, so it is DERIVED.
  if (m.measure == "size") {
    const std::string bigger = m.amount >= 1.0 ? "bigger" : "smaller";
    if (m.amount_kind != "scale" || !(m.amount > 0.0)) { a.problem = "say how much, or which measure: for example, make the " + part.name + " a bit bigger, or make the " + part.name + " 2 m long"; return a; }
    std::vector<PhysicalDimension*> sizes;
    for (auto& d : g.dimensions) if (d.part == part.id && std::isfinite(d.value) && d.value > 0.0) sizes.push_back(&d);
    std::vector<std::pair<std::string, double>> was, now;
    std::vector<std::string> kept;
    std::set<std::string> covered;
    // the measures its size is made of, when the plan says (N8 step 2: a floor's size is its floor plan, so "make the
    // ground floor bigger" gives it more floor and leaves its height - and everything standing on it - where it was);
    // a measure outside them stays, and NEXA says how to change it
    std::vector<std::pair<std::string, double>> notSize;
    auto inSize = [&](const std::string& k) { return !b || b->size_measures.empty() || b->size_measures.count(k) != 0; };
    // every size it would have, checked against what the builder builds BEFORE anything is written (N8 step 2)
    {
      auto buildable = [&](const std::string& k, double before) {
        if (b && (b->set_by.count(k) || !inSize(k))) return true;
        std::string ex; const std::string why = outsideBuiltRange(part, pl, k, before * m.amount, b, ex);
        if (why.empty()) return true;
        a.problem = why; a.reply_is_final = true;
        if (depth == 0 && !ex.empty()) { PhysicalGraph trial = g; if (amendUnderstandingImpl(trial, ex, built, depth + 1).applied) { a.suggestion = ex; a.problem += " Say: " + ex + "."; } }
        return false;
      };
      std::set<std::string> seen;
      for (PhysicalDimension* d : sizes) { const std::string k = wordOfMeasure(d->measure); seen.insert(k); if (!buildable(k, d->si())) return a; }
      if (b) for (const char* k : {"length", "width", "height"}) if (!seen.count(k) && b->has(k) && !buildable(k, b->m.at(k))) return a;
    }
    // what the understanding knows of its size grows first - except a measure another part decides, which the build
    // would not honour whatever is written here (the roof rises by its slope)...
    for (PhysicalDimension* d : sizes) {
      const std::string k = wordOfMeasure(d->measure);
      covered.insert(k);
      if (b && b->set_by.count(k)) { kept.push_back(k); continue; }
      if (!inSize(k)) { notSize.push_back({k, d->si()}); continue; }
      const double before = d->si(), after = before * m.amount;
      was.push_back({k, before}); now.push_back({k, after});
      d->value = after; d->unit = Unit::M; d->provenance = Provenance::Derived;
      d->source = "derived from \"" + sentence + "\" applied to " + metres(before);
    }
    // ...then every other measure the person is looking at, from the size NEXA built it at - except a measure another
    // part decides, which is kept and said (the walls are as tall as the floors make them)
    if (b)
      for (const char* k : {"length", "width", "height"}) {
        if (covered.count(k) || !b->has(k)) continue;
        if (b->set_by.count(k)) { kept.push_back(k); continue; }
        if (!inSize(k)) { notSize.push_back({k, b->m.at(k)}); continue; }
        const double before = b->m.at(k), after = before * m.amount;
        PhysicalDimension d; d.part = part.id; d.measure = *measureOfWord(k); d.value = after; d.unit = Unit::M; d.provenance = Provenance::Derived;
        d.source = "derived from \"" + sentence + "\" applied to the " + plainMetres(before) + " NEXA built";
        g.dimensions.push_back(d);
        was.push_back({k, before}); now.push_back({k, after});
      }
    if (now.empty()) {
      if (kept.empty()) {
        a.problem = "NEXA does not know how big the " + part.name + (pl ? " are" : " is") + " yet, so there is nothing to make " + bigger + ". Say a size, for example: make the " + part.name + " 2 m long.";
        return a;
      }
      a.reply_is_final = true;
      // what decides its plan size, when that is decided elsewhere: the part to say instead is the one that sets it
      const auto& by = b->set_by.count("length") ? b->set_by.at("length") : b->set_by.at(kept.front());
      a.problem = possessive(part.name) + " size comes from " + by.words + ", so NEXA cannot make " + (pl ? "them " : "it ") + bigger + " on " + (pl ? "their" : "its") + " own.";
      std::string ex;
      if (!by.part.empty() && g.part(by.part) && depth == 0) {
        ex = "make the " + nameOf(g, by.part) + " " + bigger;
        PhysicalGraph trial = g;
        if (!amendUnderstandingImpl(trial, ex, built, depth + 1).applied) ex.clear();
      }
      if (!ex.empty()) { a.suggestion = ex; a.problem += " Say: " + ex; }
      return a;
    }
    a.applied = true; a.part_id = part.id; a.measure = "size"; a.value_m = m.amount; a.provenance = "derived";
    a.explanation.push_back(subject + isAre + "now " + sizeWords(now) + " (" + (sizes.empty() ? std::string("NEXA had built ") + (pl ? "them " : "it ") : std::string(pl ? "they were " : "it was ")) + sizeWords(was) + ").");
    // a measure other parts share one value for: they keep theirs, or follow this one as the whole (N8 step 2)
    { std::vector<std::string> changedMeasures; for (const auto& [k, v] : now) changedMeasures.push_back(k);
      for (const auto& line : amendment_detail::carrySharedChange(g, part, changedMeasures, "scale", m.amount, built, sentence, pl ? "with them" : "with it")) a.explanation.push_back(line); }
    for (const auto& k : kept) {
      const auto& by = b->set_by.at(k);
      std::string note = std::string(pl ? "Their " : "Its ") + k + " comes from " + by.words + (b->has(k) ? ", so it stays " + plainMetres(b->m.at(k)) + "." : std::string(", so it stays as it is."));
      const std::string ex = redirect(k, by);
      if (!ex.empty()) note += " To change it, say: " + ex + ".";
      a.explanation.push_back(note);
    }
    // "Its height stays 3 m. To change it, say: make the Ground Floor taller." - the example tried on a copy first
    for (const auto& [k, v] : notSize) {
      std::string note = std::string(pl ? "Their " : "Its ") + k + " stays " + plainMetres(v) + ".";
      if (depth == 0) {
        const std::string ex = "make the " + part.name + " " + comparativeOf(k, m.amount >= 1.0 ? 1 : -1);
        PhysicalGraph trial = g;
        if (amendUnderstandingImpl(trial, ex, built, depth + 1).applied) note += " To change it, say: " + ex + ".";
      }
      a.explanation.push_back(note);
    }
    if (!onlyWhere.empty()) a.explanation.push_back(whereOnlyNote(part.name, onlyWhere));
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

  // ---- a measure another part decides is not this part's to change: the build would not honour it (2026-10-02)
  if (b && b->set_by.count(m.measure)) {
    const auto& by = b->set_by.at(m.measure);
    a.reply_is_final = true;
    a.problem = possessive(part.name) + " " + m.measure + " comes from " + by.words + ", so NEXA cannot change it on the " + part.name + " " + (pl ? "themselves." : "itself.");
    const std::string ex = redirect(m.measure, by);
    if (!ex.empty()) { a.suggestion = ex; a.problem += " Say: " + ex; }
    return a;
  }

  // ---- the previous size of that family, when a relative change needs one: what the understanding says, else what
  //      NEXA built
  const PhysicalDimension* previous = nullptr;
  for (const auto& d : g.dimensions) if (d.part == part.id) for (Measure f : family) if (d.measure == f && std::isfinite(d.value) && d.value > 0.0) { previous = &d; break; }
  double previous_m = previous ? previous->si() : 0.0;
  if (previous && previous->measure == Measure::Radius) previous_m *= 2.0;   // a radius answers a diameter question at twice the number
  bool fromBuild = false;
  if (!previous && b && b->has(m.measure) && m.amount_kind != "absolute") { previous_m = b->m.at(m.measure); fromBuild = true; }

  PhysicalDimension out; out.part = part.id; out.measure = measure; out.unit = Unit::M;
  const std::string adjective = measureAdjective(wordOfMeasure(measure));
  if (m.amount_kind == "absolute") {
    out.value = m.amount; out.provenance = Provenance::UserStated;
    out.source = std::string(kSaidByThePerson) + "\"" + sentence + "\"";
  } else if (m.amount_kind == "delta" || m.amount_kind == "scale") {
    if (!previous && !fromBuild) { a.problem = "NEXA does not know how " + adjective + " the " + part.name + (pl ? " are" : " is") + " yet, so there is nothing to change it from. Say the size itself, for example: make the " + part.name + " 40 cm " + adjective + "."; return a; }
    out.value = m.amount_kind == "delta" ? previous_m + m.amount : previous_m * m.amount;
    out.provenance = Provenance::Derived;
    out.source = "derived from \"" + sentence + "\" applied to " + (fromBuild ? "the " + plainMetres(previous_m) + " NEXA built" : metres(previous_m) + " (" + std::string(name(previous->provenance)) + ")");
  } else {
    a.problem = "say how much: a size such as 42 cm, or a change such as 5 cm longer";
    return a;
  }
  if (!std::isfinite(out.value) || out.value <= 0.0) { a.problem = "that would make the " + part.name + " no size at all"; return a; }
  // a size the builder would not build is refused before anything is written (N8 step 2)
  { std::string ex; const std::string why = outsideBuiltRange(part, pl, wordOfMeasure(measure), out.value, b, ex);
    if (!why.empty()) {
      a.problem = why; a.reply_is_final = true;
      if (depth == 0 && !ex.empty()) { PhysicalGraph trial = g; if (amendUnderstandingImpl(trial, ex, built, depth + 1).applied) { a.suggestion = ex; a.problem += " Say: " + ex + "."; } }
      return a;
    } }
  if (out.provenance == Provenance::Derived)
    g.uncertainties.push_back("the " + wordOfMeasure(measure) + " of the " + part.name + " (" + plainMetres(out.value) + ") was worked out from your sentence: derived from \"" + sentence + "\" applied to "
                              + plainMetres(previous_m) + "; say the size itself to make it exact");

  // ---- one entry per measure family: the new size supersedes what was there
  for (auto it = g.dimensions.begin(); it != g.dimensions.end();) {
    bool same = it->part == part.id; bool inFamily = false; for (Measure f : family) if (it->measure == f) inFamily = true;
    if (same && inFamily) it = g.dimensions.erase(it); else ++it;
  }
  g.dimensions.push_back(out);
  a.applied = true; a.part_id = part.id; a.measure = name(measure); a.value_m = out.value; a.provenance = name(out.provenance);
  // plainly: "The Ground Floor is now 3 m tall (it was 2.5 m)." - never "(derived, replacing 2.500 m unknown)"
  std::string was;
  if (fromBuild) was = " (NEXA had built " + std::string(pl ? "them " : "it ") + plainMetres(previous_m) + ")";
  else if (previous) was = std::string(pl ? " (they were " : " (it was ") + plainMetres(previous_m) + ")";
  a.explanation.push_back(subject + isAre + "now " + plainMetres(out.value) + " " + adjective + (was.empty() && m.amount_kind == "absolute" ? ", as you said" : was) + ".");
  // a measure other parts share one value for: they keep theirs, or follow this one as the whole (N8 step 2)
  for (const auto& line : amendment_detail::carrySharedChange(g, part, {m.measure}, m.amount_kind, m.amount, built, sentence, pl ? "with them" : "with it")) a.explanation.push_back(line);
  if (!onlyWhere.empty()) a.explanation.push_back(whereOnlyNote(part.name, onlyWhere));
  return a;
}

/**
 * The amendment, with its outcome in the debug log: what the person said, what changed, what NEXA answered, or why
 * nothing did. `built`: the sizes of the thing as it was last built, when the caller has them (the Studio, the CLI).
 * `trial`: the caller passed a COPY to see what the sentence would do ("what would change if", the model's reading)
 * and nothing the person sees changes; the log says so, so a trial is never read as a change (audit of 2026-10-14).
 */
/**
 * `sentence` with the number it gives for how many ("add 50 windows on the first floor at the front", "add two window
 * ...") said as `to` instead, and the word after it agreeing when it is the part's name ("add 2 windows", "add 1
 * window"); everything else as the person said it. Empty when the sentence says no number equal to `from`, or `from` is
 * below two (a, an, one, another are never rewritten). Used to try a smaller add on a copy and to offer the one that
 * fits (owner's run of 2026-10-21: "add 50 windows" was refused with no number that would do).
 */
inline std::string sentenceWithCount(const std::string& sentence, int from, int to, const std::string& partName) {
  using namespace amendment_detail;
  if (from < 2 || to < 1) return {};
  std::vector<std::string> tokens; std::string cur;
  for (char c : sentence) { if (c == ' ') { if (!cur.empty()) tokens.push_back(cur); cur.clear(); } else cur += c; }
  if (!cur.empty()) tokens.push_back(cur);
  const auto nameWords = wordsIn(fold(partName));
  for (std::size_t i = 0; i < tokens.size(); ++i) {
    if (countWord(fold(tokens[i])) != from) continue;
    tokens[i] = std::to_string(to);
    if (i + 1 < tokens.size()) {
      const std::string next = fold(tokens[i + 1]);
      if (std::any_of(nameWords.begin(), nameWords.end(), [&](const std::string& w) { return sameWord(w, next); })) tokens[i + 1] = to == 1 ? singular(next) : plural(next);
    }
    std::string out; for (const auto& t : tokens) out += (out.empty() ? "" : " ") + t;
    return out;
  }
  return {};
}

inline Amendment amendUnderstanding(nexa::knowledge::PhysicalGraph& g, const std::string& sentence, const BuiltSizes* built = nullptr, bool trial = false) {
  NEXA_LOG_INFO(std::string(trial ? "Amendment tried on a copy" : "Amendment requested") + " : \"" + sentence + "\"");
  Amendment a = amendUnderstandingImpl(g, sentence, built, 0);
  if (a.applied) for (const auto& line : a.explanation) NEXA_LOG_INFO(std::string(trial ? "Amendment would apply (a copy; nothing changed)" : "Amendment applied") + " : " + line);
  else if (!a.answer.empty()) NEXA_LOG_INFO("Amendment answered : " + a.answer);
  else NEXA_LOG_WARNING(std::string(trial ? "Amendment refused (a copy; nothing changed)" : "Amendment refused") + " : " + a.problem);
  return a;
}

}  // namespace nexa::application
