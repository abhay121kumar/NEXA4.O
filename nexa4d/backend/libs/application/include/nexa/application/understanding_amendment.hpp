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
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "nexa/application/derivations.hpp"
#include "nexa/application/request_anchor.hpp"
#include "nexa/intent/modification_interpreter.hpp"
#include "nexa/foundation/logger.hpp"
#include "nexa/knowledge/graph.hpp"
#include "nexa/knowledge/relations.hpp"
#include "nexa/planning/vocabulary.hpp"

namespace nexa::application {

// kSaidByThePerson - how every source written by a person's amendment begins - lives in derivations.hpp, because NEXA's
// own reasoning must recognise what the person said and never override it.

struct Amendment {
  bool understood = false;      // the sentence was read
  bool applied = false;         // the understanding changed
  std::string part_id;          // the part whose size changed
  std::string measure;          // the measure written, in the graph's words: length | width | height | diameter | thickness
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
  return hits;
}
/** "home" for "small two-storey family home": how a reply names the thing ("This home has no part called ..."). */
inline std::string thingWord(const nexa::knowledge::PhysicalGraph& g) {
  const std::string w = nexa::planning::vocabulary::headWord(g.subject.empty() ? g.requested_subject : g.subject);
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
  const nexa::knowledge::PhysicalPart* best = nullptr; std::size_t bestD = allowed + 1; bool tie = false;
  for (const auto& p : g.parts) {
    const std::string whole = fold(p.name);
    const auto words = nexa::planning::vocabulary::wordsOf(whole);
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
  for (PhysicalPart* p : named) if (p->provenance == Provenance::ProviderDefault) {
    p->provenance = Provenance::UserStated; p->source = source;
    a.explanation.push_back("The " + p->name + " was NEXA's assumption; you have now stated it.");
  }
  a.applied = true; a.part_id = subject->id; a.measure = "relation"; a.provenance = "user_stated";
  a.explanation.push_back("The thing will be planned again from this.");
  return a;
}

// ---- something added or counted, where a part is, what a part is (board cells C1-W1-BE / C1-W2-BE, 2026-10-02)
namespace amendment_detail {
/** "a", "an", "another", "one" .. "twelve", or a number of one or two digits: a count the person gave; 0 when none. */
inline int countWord(const std::string& w) {
  static const std::pair<const char*, int> words[] = {{"a", 1}, {"an", 1}, {"one", 1}, {"another", 1}, {"two", 2}, {"three", 3}, {"four", 4}, {"five", 5},
                                                      {"six", 6}, {"seven", 7}, {"eight", 8}, {"nine", 9}, {"ten", 10}, {"eleven", 11}, {"twelve", 12}};
  for (const auto& [k, v] : words) if (w == k) return v;
  if (!w.empty() && w.size() <= 2 && std::all_of(w.begin(), w.end(), [](unsigned char c) { return std::isdigit(c) != 0; })) return std::stoi(w);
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
/** "1 door", "5 windows". */
inline std::string howMany(int n, const std::string& name) {
  std::string one = name; for (auto& c : one) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return std::to_string(n) + " " + (n == 1 ? one : plural(name));
}
/** What a part is, in the words a person uses (owner ruling 2026-10-02: no "role", "level", "circulation"); the words are the construction vocabulary's. */
inline std::string plainRole(nexa::knowledge::PartRole r, bool many = false) { return nexa::planning::vocabulary::plainRoleWords(nexa::knowledge::name(r), many); }
/** "floor", "floors": the bare word for a part with the role level (or space), from the construction vocabulary. */
inline std::string levelWord(bool many) { return nexa::planning::vocabulary::plainRoleNoun("level", many); }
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
/** "the floors", "both floors": a phrase that means the floors themselves, whatever else this answer calls "Floors". */
inline bool meansTheFloors(const std::string& phrase) { return nexa::planning::vocabulary::meansTheLevels(phrase); }
/** Where an opening can go when the person did not say: what the openings already pass through or are mounted in, else the parts named as walls. */
inline std::vector<std::string> wallsFor(const nexa::knowledge::PhysicalGraph& g) {
  using namespace nexa::knowledge;
  std::vector<std::string> out;
  auto keep = [&](const std::string& id) { const auto* h = g.part(id); if (h && h->role != PartRole::Opening && std::find(out.begin(), out.end(), id) == out.end()) out.push_back(id); };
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
/** ", for example: add a window in the Walls" - from this answer's own parts; empty when it has no placed opening. */
inline std::string exampleOfAdding(const nexa::knowledge::PhysicalGraph& g) {
  for (const auto& p : g.parts)
    if (p.role == nexa::knowledge::PartRole::Opening && !p.parent.empty() && g.part(p.parent)) return ", for example: add " + withArticle(p.name) + " in the " + nameOf(g, p.parent);
  return {};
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
inline Amendment amendAddImpl(nexa::knowledge::PhysicalGraph& g, const std::string& sentence) {
  using namespace nexa::knowledge;
  using namespace amendment_detail;
  namespace voc = nexa::planning::vocabulary;
  Amendment a;
  const auto w = wordsIn(fold(sentence));
  std::size_t i = 0;
  while (i < w.size() && oneOf(w[i], {"please", "can", "could", "you", "now", "also", "and", "then"})) ++i;
  if (i >= w.size()) return a;
  bool adding = false;
  if (w[i] == "add") { adding = true; ++i; }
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
  if (i < w.size() && oneOf(w[i], {"no", "zero"})) { a.problem = "NEXA cannot take a part away yet."; return a; }
  while (i < w.size() && oneOf(w[i], {"more", "some", "extra", "the", "new", "few", "several"})) { if (w[i] == "the") definite = true; else if (w[i] != "extra" && w[i] != "new") vague = true; ++i; }
  static const char* const kPlaces[] = {"through", "into", "in", "inside", "within", "on", "onto", "upon", "to", "under", "below", "beneath", "underneath",
                                        "above", "over", "between", "connecting", "joining", "at"};
  auto isPlace = [&](const std::string& word) { for (const char* p : kPlaces) if (word == p) return true; return false; };
  std::size_t at = w.size();
  for (std::size_t k = i; k < w.size(); ++k) if (isPlace(w[k])) { at = k; break; }
  const std::string thing = phraseOf(joinWords(w, i, at));
  const std::string prep = at < w.size() ? w[at] : std::string();
  const std::string asked = adding ? "You asked to add " + (countSaid.empty() ? std::string() : countSaid + " ") + thing
                                   : "You said there " + std::string(count > 1 ? "are " : "is ") + (countSaid.empty() ? std::string() : countSaid + " ") + thing;
  if (thing.empty()) { a.problem = "Say what to add and where it goes" + exampleOfAdding(g) + "."; return a; }
  if (oneOf(thing, {"something", "anything", "thing", "things", "stuff"})) { a.problem = asked + (prep.empty() ? "" : " " + joinWords(w, at, w.size())) + ". What should it be?"; return a; }
  const std::string head = voc::headWord(thing);
  const std::string roleWord = voc::roleOfWord(head);
  const std::optional<PartRole> knownRole = roleWord.empty() ? std::optional<PartRole>{} : roleFrom(roleWord);
  const auto levels = levelIds(g);
  if (roleWord == "level") {
    a.problem = asked + ". This " + thingWord(g) + " has " + std::to_string(levels.size()) + " " + levelWord(levels.size() != 1)
              + (levels.empty() ? std::string() : ": " + namesJoined(g, levels, " and ")) + ". NEXA cannot add a whole " + levelWord(false) + " yet; ask for a new " + thingWord(g)
              + " with the " + levelWord(true) + " you want.";
    return a;
  }
  if (count == 0 && !definite && (vague || (head.size() > 3 && head.back() == 's' && plural(head) == head))) {
    a.problem = asked + ", but not how many. How many " + plural(head) + (adding ? " should NEXA add" : " are there") + "? For example: " + (adding ? "add two " : "there are two ") + plural(head)
              + (prep.empty() ? std::string() : " " + joinWords(w, at, w.size())) + ".";
    return a;
  }

  // where it goes: the parts after the place word, which must be parts of the understanding
  std::vector<std::string> hostIds; std::string placeNote, droppedPlace, placePrep = prep;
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
      if (hits.empty()) { a.problem = asked + " " + prep + " the " + ph + ", but this " + thingWord(g) + " has no part called '" + ph + "'. Its parts are: " + partNames(g) + ". Where should " + std::string(count > 1 ? "they" : "it") + " go?"; return a; }
      if (hits.size() > 1) { std::vector<std::string> ids; for (auto* h : hits) ids.push_back(h->id); a.problem = asked + ", and more than one part is called '" + ph + "': " + namesJoined(g, ids, " and ") + ". Which one did you mean?"; return a; }
      hostIds.push_back(hits.front()->id);
      if (!dropped.empty()) droppedPlace = dropped;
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
        const auto walls = wallsFor(g);
        if (walls.size() == 1) { h = walls[0]; placePrep = "in"; floorAsPlace = true; }
        else { a.problem = asked + " " + prep + " the " + hp->name + ", but " + articled(thing) + " goes in one of this " + thingWord(g) + "'s solid parts, and NEXA cannot yet choose the " + levelWord(false) + " for it. Say which part it is in" + exampleOfAdding(g) + "."; return a; }
      }
  if (!droppedPlace.empty() || floorAsPlace) {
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
  const bool useExisting = ex && (same || !adding || ex->provenance == Provenance::ProviderDefault || (!hostIds.empty() && unplaced(*ex)));
  if (useExisting && adding && count == 0 && definite && ex->provenance != Provenance::ProviderDefault) {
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
      else if (levels.size() > 1) { a.problem = asked + ". Which " + levelWord(false) + " should it be on: " + namesJoined(g, levels) + "?"; return a; }
      else { a.problem = asked + ", but not where. Where should it go?"; return a; }
    } else if (role == PartRole::Circulation) {
      if (levels.size() < 2) { a.problem = asked + ", but this " + thingWord(g) + " has " + (levels.empty() ? "no " + levelWord(true) : "one " + levelWord(false)) + ", so there is nothing for it to join."; return a; }
      if (levels.size() > 2) { a.problem = asked + ". Which two " + levelWord(true) + " should it join: " + namesJoined(g, levels, " and ") + "?"; return a; }
      // exactly two floors: NEXA joins them itself once the part exists (derivations, rule 3)
    } else {
      std::string example; for (const auto& p : g.parts) if (voc::namesTheTopCovering(p.name)) { example = p.name; break; }
      a.problem = asked + ", but not where. Where should " + std::string(count > 1 ? "they" : "it") + " go?" + (example.empty() ? std::string() : " For example: add " + articled(thing) + " on the " + example + ".");
      return a;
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
    // A part NEXA only ASSUMED is not one more of anything: "add a door" to a home whose only door is NEXA's assumption
    // is the person asking for that door, so it becomes theirs at the number they give (and then it counts).
    const bool assumed = part->provenance == Provenance::ProviderDefault;
    part->count = adding && !assumed ? before + given : given;
    // stating how many there are states the part; so does asking for one NEXA had only assumed
    if (!adding || assumed) { part->provenance = Provenance::UserStated; part->source = source; }
    const std::string whereText = !hostIds.empty() ? " " + placePrep + " " + namesJoined(g, hostIds, " and ")
                                : (!part->parent.empty() && g.part(part->parent)) ? " in the " + nameOf(g, part->parent) : std::string();
    const std::string isAre = part->count == 1 ? "is" : "are";
    if (adding && assumed) a.explanation.push_back("Added " + (given == 1 ? articled(thing) : howMany(given, thing)) + whereText + ". NEXA had only assumed " + (before == 1 ? "one" : "some")
                                                   + " there; now " + (part->count == 1 ? "it is" : "they are") + " yours, so " + (part->count == 1 ? "it counts" : "they count") + ".");
    else if (adding) a.explanation.push_back("Added " + (given == 1 ? articled(thing) : howMany(given, thing)) + whereText + ". There " + isAre + " now " + howMany(part->count, part->name) + ".");
    else if (part->count == before) a.explanation.push_back("There " + isAre + " already " + howMany(part->count, part->name) + whereText + ".");
    else a.explanation.push_back("There " + isAre + " now " + howMany(part->count, part->name) + whereText + ", as you said.");
  } else {
    PhysicalPart np;
    // a second part by the same name would make "the window" ambiguous, so it is named by where it is
    np.name = ex ? thing + " " + prepUsed + " " + namesJoined(g, hostIds, " and ") : thing;
    np.id = newPartId(g, np.name); np.count = given; np.role = role;
    np.provenance = Provenance::UserStated; np.source = source;
    if (!hostIds.empty()) np.system = g.part(hostIds.front())->system;
    if (!knownRole && !ex) g.uncertainties.push_back("NEXA does not know what " + articled(thing) + " is, so it is drawn as a plain block.");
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
  a.applied = true; a.part_id = partId; a.measure = "count"; a.provenance = "user_stated";
  a.explanation.push_back("The thing will be planned again from this.");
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
    // a part NEXA only assumed is now stated by the person, as for a stated relation
    for (auto& q : g.parts)
      if (q.provenance == Provenance::ProviderDefault && (q.id == subjId || std::find(hostIds.begin(), hostIds.end(), q.id) != hostIds.end())) { q.provenance = Provenance::UserStated; q.source = source; }
    const std::string said = "the " + nameOf(g, subjId) + " " + w[is] + " " + prep + " " + namesJoined(g, hostIds, " and ");
    if (allTheirs) a.explanation.push_back("You had already said " + said + ".");
    else a.explanation.push_back(capitalised(said) + " now, as you said." + (replaced ? (nexaToo ? " NEXA had worked this out too." : " The model had said this too.") : ""));
    for (const auto& n : notes) a.explanation.push_back(n);
    a.applied = true; a.part_id = subjId; a.measure = "relation"; a.relation = specOf(placements.front().type).stored; a.provenance = "user_stated";
    a.explanation.push_back("The thing will be planned again from this.");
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
    const auto want = anchorFor(g.source_prompt).level_count;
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
  a.explanation.push_back("The thing will be planned again from this.");
  return a;
}

inline Amendment amendUnderstandingImpl(nexa::knowledge::PhysicalGraph& g, const std::string& sentence);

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
inline void noSuchPart(const nexa::knowledge::PhysicalGraph& g, const std::string& phrase, const std::string& sentence, Amendment& a) {
  using namespace amendment_detail;
  a.reply_is_final = true;
  a.problem = "This " + thingWord(g) + " has no part called '" + phrase + "'.";
  const auto* nearby = nearestPart(g, phrase);
  if (!nearby) { a.problem += " Its parts are: " + partNames(g) + "."; return; }
  a.problem += " Did you mean the " + nearby->name + "?";
  // the sentence with the misspelt words replaced by the part's name - whole words only, in any case
  const std::string low = nexa::planning::vocabulary::lower(sentence), lowPhrase = nexa::planning::vocabulary::lower(phrase);
  std::string rewritten; std::size_t from = 0; bool replaced = false;
  for (std::size_t at = low.find(lowPhrase); at != std::string::npos; at = low.find(lowPhrase, from)) {
    const std::size_t end = at + lowPhrase.size();
    const bool wordStart = at == 0 || !std::isalnum(static_cast<unsigned char>(low[at - 1]));
    const bool wordEnd = end >= low.size() || !std::isalnum(static_cast<unsigned char>(low[end]));
    rewritten += sentence.substr(from, at - from);
    if (wordStart && wordEnd) { rewritten += nearby->name; replaced = true; } else rewritten += sentence.substr(at, end - at);
    from = end;
  }
  rewritten += sentence.substr(from);
  if (!replaced) return;
  nexa::knowledge::PhysicalGraph trial = g;
  if (amendUnderstandingImpl(trial, rewritten).applied) { a.suggestion = rewritten; a.problem += " Say: " + rewritten; }
}

/**
 * "remove the roof", "delete the chimney", "take the staircase away", "get rid of the door": taking a part away is a
 * change to a built thing (N8) and is not done yet (2026-10-02: the owner's "remove the roop" went past this reader to
 * the world-level one, which said 'nothing here is called "roop"'). The sentence is about this thing, so the reply is
 * final: a part that exists stays and is said to; one that does not gets the near miss, as for every sentence.
 */
inline Amendment amendRemoveImpl(nexa::knowledge::PhysicalGraph& g, const std::string& sentence) {
  using namespace amendment_detail;
  Amendment a;
  const auto w = wordsIn(fold(sentence));
  if (w.empty()) return a;
  std::size_t from = 0, to = w.size();
  if (oneOf(w[0], {"remove", "delete", "erase"})) from = 1;
  else if (w.size() >= 3 && w[0] == "get" && w[1] == "rid" && w[2] == "of") from = 3;
  else if (w.size() >= 2 && w[0] == "take" && oneOf(w[1], {"away", "off", "out"})) from = 2;
  else if (w.size() >= 3 && w[0] == "take" && oneOf(w.back(), {"away", "off", "out"})) { from = 1; to = w.size() - 1; }
  else return a;
  a.understood = true; a.reply_is_final = true;
  const std::string phrase = phraseOf(joinWords(w, from, to));
  if (phrase.empty()) { a.problem = "Say which part to take away."; return a; }
  const auto hits = partsCalled(g, phrase);
  if (hits.empty()) { noSuchPart(g, phrase, sentence, a); return a; }
  const std::string name = hits.size() == 1 ? hits.front()->name : phrase;
  a.problem = "NEXA cannot take a part away yet. The " + name + " stays; you can change its size or shape instead.";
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
  // something added or counted is read first: "put a chimney on the roof" would otherwise read as moving a part called
  // "chimney", and "add" is no verb of the sentence reader at all
  {
    Amendment added = amendAddImpl(g, sentence);
    if (added.understood) { added.intent = nexa::intent::ModificationInterpreter::read(sentence); return added; }
    Amendment removed = amendRemoveImpl(g, sentence);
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
    if (found.empty()) { noSuchPart(g, m.target, sentence, a); return a; }
    if (found.size() > 1) { a.problem = "more than one part is called '" + m.target + "'; say which"; return a; }
    const auto shape = shapeFrom(m.new_shape);
    if (!shape) { a.problem = "I do not know the shape '" + m.new_shape + "'"; return a; }
    PhysicalPart& part = *found.front();
    const std::string was = name(part.shape);
    part.shape = *shape;
    a.applied = true; a.part_id = part.id; a.measure = "shape"; a.provenance = "user_stated";
    a.explanation.push_back("The " + part.name + " is now " + (m.new_shape == "plate" ? std::string("flat (a plate)") : m.new_shape) + " (stated, was " + was + "). The thing will be planned again from this.");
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
    a.problem = "say which part; the whole thing's size is what its parts make it";
    return a;
  }

  // ---- the one part the sentence names: by name or by id, singular or plural; then by its last words ("the
  //      ground-floor walls" are the Walls, and "ground floor" says where - which NEXA cannot yet honour, and says so)
  const std::string want = fold(m.target);
  std::vector<PhysicalPart*> hits = partsCalled(g, want, false);
  std::string onlyWhere;
  if (hits.empty()) { hits = partsCalled(g, want); if (hits.size() == 1) onlyWhere = wherePart(*hits.front(), want); }
  if (hits.empty()) { noSuchPart(g, m.target, sentence, a); return a; }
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
  if (!onlyWhere.empty()) a.explanation.push_back(whereOnlyNote(part.name, onlyWhere));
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
