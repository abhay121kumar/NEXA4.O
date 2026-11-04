// nexa::application — what the sentence asked for, fixed before any model has spoken.
//
// The first packaged engine run came back with the subject "Operating cycle": the model answered about what the
// thing does and NEXA displayed it as the thing. So the subject now starts from the sentence itself, deterministically,
// and the model may refine that name but may not replace it. Two things are taken from the sentence:
//
//   requested_subject   the noun phrase after the verb and before the first clause: "single-cylinder four-stroke engine"
//   head                its singular head noun, read from that same phrase: "engine". One reading gives both, so the
//                       name always holds its head (2026-10-30: the head had come from another reader of the sentence,
//                       which ran past "on" and took "roadside" for a house; the check then failed on two equal names)
//
// The validator then asks one question of the model's subject: does it name the head? "Single-cylinder four-stroke
// petrol engine" does; "Operating cycle" does not, and that is SUBJECT_DRIFT - sent back once or twice, and if the
// model will not answer the question, the requested name stands and the drift is recorded.
#pragma once

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "nexa/intent/compiler.hpp"
#include "nexa/intent/interpreter.hpp"
#include "nexa/knowledge/validator.hpp"
#include "nexa/planning/vocabulary.hpp"

namespace nexa::application {

/** A phrase the sentence attaches to the thing, classified before it is trusted as anything. */
struct RequestedPhrase {
  enum class Kind { Component, Property, Quantity, Behaviour, Uncertain };
  std::string text;      // "ground floor", "natural lighting", "hinges"
  Kind kind = Kind::Uncertain;
  int count = 1;         // "two hinges" -> 2; a count the person stated is kept, never dropped
  bool count_explicit = false;
};
inline const char* name(RequestedPhrase::Kind k) {
  switch (k) {
    case RequestedPhrase::Kind::Component: return "component"; case RequestedPhrase::Kind::Property: return "property";
    case RequestedPhrase::Kind::Quantity: return "quantity"; case RequestedPhrase::Kind::Behaviour: return "behaviour";
    default: return "uncertain";
  }
}

struct RequestAnchor {
  std::string requested_subject;   // "single-cylinder four-stroke engine"
  std::string head;                // "engine"
  std::vector<RequestedPhrase> requested_phrases;   // everything the sentence attached to the thing, classified
  std::vector<std::string> named_components;        // the Component phrases only: "ground floor", "first floor", "hinges"
  bool operates = false;           // the sentence asks to see it work
  // ---- stacked levels, as three separate facts, because they are three separate things -------------------------
  //
  // "three-storey home with a ground floor, a first floor and a second floor" states a TOTAL (three) and names three
  // IDENTITIES (ground, first, second). "the second floor" on its own names one identity and says nothing about how
  // many there are. Collapsing these into one number is how a sentence ends up with a level count taken from the last
  // number that happened to sit next to the word "floor".
  std::optional<int> explicit_total_levels;         // a stated total: "two-storey", "3 storeys"
  std::vector<std::string> named_level_ordinals;    // identities the sentence names, in the order stated
  std::string level_conflict;                       // why the total and the identities cannot both be true; empty when they can

  // The total to build to: stated if the sentence stated one, otherwise implied by the identities it named. Left unset
  // when the sentence says nothing about levels. It is set even when there is a conflict, so the validator can still
  // report against something - but nothing may be GENERATED from it while `level_conflict` is non-empty.
  std::optional<int> level_count;
  // Where a total no number of the sentence states came from (2026-10-30): a word of the brief whose meaning holds one
  // ("duplex": 2, as a document defines it), in words for the account; empty when the sentence states it or names none
  std::string level_basis;

  /** A level requirement may be acted on only when a total is known and nothing in the sentence contradicts it. */
  bool levelRequirementIsResolved() const { return level_count.has_value() && level_conflict.empty(); }

  nexa::knowledge::Expectations expectations() const {
    nexa::knowledge::Expectations e;
    e.requested_subject = requested_subject; e.requested_head = head; e.operates = operates; e.named_components = named_components;
    e.requested_level_count = level_count;
    for (const auto& p : requested_phrases)
      if (p.kind == RequestedPhrase::Kind::Component && p.count_explicit) e.requested_counts[p.text] = p.count;
    return e;
  }
};

namespace anchor_detail {
inline std::string lower(std::string s) { for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }
inline std::string trim(std::string s) {
  while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.pop_back();
  std::size_t i = 0; while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
  return s.substr(i);
}
inline bool startsWith(const std::string& s, const char* p) { const std::size_t n = std::strlen(p); return s.size() >= n && s.compare(0, n, p) == 0; }

// The words a person uses when they want to see a thing work. Deliberately plain: a classroom asked for with none of
// these is never asked to move, and an engine asked for with "show" or "cycle" is.
inline bool asksToSeeItWork(const std::string& text) {
  static const char* words[] = {"work", "operat", "cycle", "move", "turn", "rotat", "open", "close", "bend", "drive",
                                "pedal", "swing", "run", "spin", "engine", "motor", "pump", "hinge", "joint", "mechanism", "gear"};
  const std::string hay = lower(text);
  for (const char* w : words) if (hay.find(w) != std::string::npos) return true;
  return false;
}

/**
 * The head noun of a requested phrase: its last word before what follows the noun - a preposition or a participle that
 * ties the thing to something else ("house facing east", "villa overlooking the sea", "home near the station", "chair
 * made of oak") - with numbers ("3 bhk", "30 by 40") and closing fillers ("please") passed over, made singular by the
 * interpreter's rule. A word of that kind that comes before any noun is part of the name ("housing estate"). Grammar
 * words only: nothing here names a kind of thing. Empty when the phrase holds no word that can be a head.
 */
inline std::string headOf(const std::string& phrase) {
  static const std::set<std::string> after = {
      "facing", "overlooking", "fronting", "adjoining", "near", "beside", "behind", "opposite", "along", "alongside", "across",
      "between", "beyond", "under", "over", "above", "below", "beneath", "inside", "outside", "within", "of", "by", "from",
      "toward", "towards", "around", "against", "like", "per", "via", "next", "off", "into", "onto", "upon", "among", "amid",
      "about", "except", "without", "after", "before", "during", "through", "having", "featuring", "containing", "including",
      "housing", "holding", "measuring", "costing", "priced", "worth", "located", "situated", "built", "made", "standing"};
  static const std::set<std::string> filler = {"please", "pls", "plz", "now", "today", "asap", "quickly", "thanks"};
  std::vector<std::string> words;
  { std::string cur; for (char c : phrase) { if (c == ' ') { if (!cur.empty()) words.push_back(cur); cur.clear(); } else cur += c; } if (!cur.empty()) words.push_back(cur); }
  auto isNumber = [](const std::string& w) {
    return !w.empty() && std::isdigit(static_cast<unsigned char>(w.front()))
        && std::all_of(w.begin(), w.end(), [](unsigned char c) { return std::isdigit(c) || c == '.' || c == 'x'; });
  };
  std::string head;
  for (std::size_t i = 0; i < words.size(); ++i) {
    const std::string& w = words[i];
    if (isNumber(w)) continue;
    if (w == "by" && i > 0 && isNumber(words[i - 1])) continue;   // "30 by 40": a size, not what follows the thing
    if (!head.empty() && after.count(w)) break;
    if (filler.count(w)) continue;
    head = w;
  }
  return head.empty() ? head : nexa::intent::Interpreter::singularOf(head);
}
}  // namespace anchor_detail

/**
 * The noun phrase the sentence asks for, in the person's own words: the leading verb, politeness and article are
 * stripped, and the phrase ends at the first clause ("and ...", "with ...", "that ...", "for ...", ", ...").
 *   "Create a single-cylinder four-stroke engine and show one operating cycle."  ->  "single-cylinder four-stroke engine"
 *   "Show a human knee and how it bends."                                        ->  "human knee"
 *   "Create a classroom for thirty children."                                    ->  "classroom"
 */
inline std::string requestedPhrase(const std::string& prompt) {
  using namespace anchor_detail;
  std::string s = lower(trim(prompt));
  while (!s.empty() && (s.back() == '.' || s.back() == '!' || s.back() == '?')) s.pop_back();
  static const char* asking[] = {"please ", "could you ", "can you ", "would you ", "i want ", "i would like ", "i'd like ", "i need ",
                                 "let's ", "let us ", "lets ", "create ", "make ", "build ", "design ", "show ", "give ", "construct ",
                                 "model ", "draw ", "generate ", "produce ", "sketch ", "assemble "};
  static const char* lead[] = {"me ", "us ", "a ", "an ", "the ", "some ", "one ", "only ", "just "};
  // A sentence that opens with where or for whom - "For 5 people, I want a 3 BHK house", "On a roadside plot, build a
  // villa" - asks for the thing in the part that begins as a request does (2026-10-30, the owner's second brief said in
  // other orders). Only an opening that starts with such a word moves the reading; "A small house, please ..." stays.
  {
    static const char* opening[] = {"for ", "on ", "in ", "at ", "near ", "beside ", "along ", "with ", "within ", "by ", "facing ",
                                    "behind ", "opposite ", "next to ", "close to ", "inside ", "outside ", "under ", "over "};
    auto opensWith = [&](const std::string& part, const char* const* list, std::size_t n) {
      for (std::size_t i = 0; i < n; ++i) if (startsWith(part, list[i])) return true;
      return false;
    };
    if (opensWith(s, opening, sizeof opening / sizeof *opening))
      for (std::size_t at = s.find(", "); at != std::string::npos; at = s.find(", ", at + 2))
        if (opensWith(s.substr(at + 2), asking, sizeof asking / sizeof *asking)) { s = s.substr(at + 2); break; }
  }
  for (bool again = true; again;) {
    again = false;
    for (const char* l : asking) if (startsWith(s, l)) { s = s.substr(std::strlen(l)); again = true; }
    for (const char* l : lead) if (startsWith(s, l)) { s = s.substr(std::strlen(l)); again = true; }
  }
  static const char* cut[] = {", ", " and ", " with ", " that ", " which ", " showing ", " so ", " for ", " using ", " where ",
                              " to ", " in ", " on ", " at ", " then ", ";", " - "};
  // a clause word that ends the sentence ends the thing too: "create only ground floor house where" (2026-10-24)
  const std::string padded = s + " ";
  std::size_t best = std::string::npos;
  for (const char* c : cut) { const std::size_t at = padded.find(c); if (at != std::string::npos && at < best) best = at; }
  if (best != std::string::npos) s = s.substr(0, best);
  return trim(s);
}

/**
 * The phrases the sentence attaches to the thing: a clause introduced by "with", "using", "that has", "including" and
 * the like, split at commas and "and", articles removed, counts kept, each classified before it is trusted. A
 * component ("ground floor", "hinges") is the person's own knowledge of what the thing is made of, so an answer that
 * leaves it out did not answer the question. A property ("natural lighting", "high efficiency"), a quantity, a
 * behaviour or an uncertain word is not a part and never becomes one.
 *   "Create a small two-storey family home with a ground floor and a first floor."  ->  ground floor, first floor
 *   "Create a simple door that opens using two hinges."                             ->  hinges
 *   "Create a single-cylinder four-stroke engine and show one operating cycle."     ->  (nothing: no component is named)
 */
inline std::vector<RequestedPhrase> requestedPhrases(const std::string& prompt) {
  using namespace anchor_detail;
  std::string s = lower(trim(prompt));
  while (!s.empty() && (s.back() == '.' || s.back() == '!' || s.back() == '?')) s.pop_back();
  static const char* intro[] = {" with ", " using ", " that has ", " that have ", " which has ", " which have ", " having ", " including ",
                                " containing ", " consisting of ", " made up of ", " comprising ", " has "};
  static const char* stop[] = {" that ", " which ", " so ", " to ", " for ", " where ", " showing ", " when ", " then ", ";", " - ",
                               " in ", " on ", " at ", " into ", " from ", " while ", " because "};
  static const char* dropped[] = {"a", "an", "the", "its", "their", "some", "several", "many", "few", "each", "both", "all", "every",
                                  "only", "just", "exactly", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine",
                                  "ten", "eleven", "twelve", "no"};
  static const char* notAThing[] = {"show", "see", "how", "it", "them", "make", "watch", "explain", "nothing", "none", "which", "what", "me", "us"};
  // qualities a thing has, not parts it is made of: "natural lighting", "high efficiency", "easy access", "capacity"
  static const char* qualities[] = {"lighting", "efficiency", "access", "capacity", "comfort", "style", "quality", "safety", "speed", "power",
                                    "cost", "price", "budget", "size", "colour", "color", "look", "feel", "appearance", "performance",
                                    "durability", "strength", "weight", "height", "width", "length", "depth", "area", "volume", "temperature",
                                    "noise", "privacy", "security", "sustainability", "accessibility", "character", "charm", "elegance",
                                    "simplicity", "detail", "realism", "precision", "accuracy", "finish", "design", "layout", "view", "feeling",
                                    "atmosphere", "mood", "scale", "proportion", "proportions", "range", "reach", "clearance", "headroom"};
  static const char* degreeWords[] = {"high", "low", "good", "great", "natural", "easy", "modern", "classic", "minimal", "maximum", "minimum",
                                      "better", "best", "more", "less", "extra", "plenty", "lots", "enough", "ample", "poor", "bad", "fine"};
  static const char* motionWords[] = {"opens", "closes", "moves", "rotates", "swings", "turns", "spins", "slides", "bends", "runs", "lifts",
                                      "opening", "closing", "moving", "rotating", "swinging", "turning", "spinning", "sliding", "bending"};
  static const std::pair<const char*, int> numberWords[] = {{"one", 1}, {"two", 2}, {"three", 3}, {"four", 4}, {"five", 5}, {"six", 6}, {"seven", 7},
                                                            {"eight", 8}, {"nine", 9}, {"ten", 10}, {"eleven", 11}, {"twelve", 12}, {"a dozen", 12}};
  const std::string subject = requestedPhrase(prompt);
  std::vector<RequestedPhrase> out;
  for (const char* in : intro) {
    for (std::size_t at = s.find(in); at != std::string::npos; at = s.find(in, at + 1)) {
      std::string clause = s.substr(at + std::strlen(in));
      std::size_t end = std::string::npos;
      for (const char* st : stop) { const std::size_t k = clause.find(st); if (k != std::string::npos && k < end) end = k; }
      if (end != std::string::npos) clause = clause.substr(0, end);
      // split at commas and "and"
      std::vector<std::string> pieces; std::string cur = clause;
      for (bool more = true; more;) {
        more = false; std::size_t best = std::string::npos; std::size_t len = 0;
        for (const char* sep : {", ", " and ", " & ", " plus "}) { const std::size_t k = cur.find(sep); if (k != std::string::npos && k < best) { best = k; len = std::strlen(sep); } }
        if (best != std::string::npos) { pieces.push_back(cur.substr(0, best)); cur = cur.substr(best + len); more = true; }
      }
      pieces.push_back(cur);
      for (std::string piece : pieces) {
        piece = trim(piece);
        int count = 1; bool counted = false;
        for (bool again = true; again && !piece.empty();) {
          again = false;
          std::string first = piece.substr(0, piece.find(' '));
          const bool digits = !first.empty() && std::all_of(first.begin(), first.end(), [](unsigned char c) { return std::isdigit(c); });
          if (digits) { count = std::atoi(first.c_str()); counted = true; }
          for (const auto& [w, n] : numberWords) if (first == w) { count = n; counted = true; }
          bool drop = digits;
          for (const char* d : dropped) if (first == d) drop = true;
          if (drop) { piece = first.size() < piece.size() ? trim(piece.substr(first.size())) : ""; again = true; }
        }
        if (piece == subject) continue;
        RequestedPhrase ph; ph.text = piece; ph.count = std::max(1, count); ph.count_explicit = counted;
        if (piece.empty()) { if (counted) { ph.text = std::to_string(count); ph.kind = RequestedPhrase::Kind::Quantity; out.push_back(ph); } continue; }
        const std::string first = piece.substr(0, piece.find(' '));
        const std::string last = piece.substr(piece.rfind(' ') == std::string::npos ? 0 : piece.rfind(' ') + 1);
        int words = 1; for (char c : piece) if (c == ' ') ++words;
        bool skip = false; for (const char* n : notAThing) if (first == n) skip = true;
        if (skip || words > 5) continue;
        bool quality = false; for (const char* q : qualities) if (last == q) quality = true;
        bool degree = false; for (const char* d : degreeWords) if (first == d) degree = true;
        bool motion = false; for (const char* m : motionWords) if (first == m) motion = true;
        if (quality) ph.kind = RequestedPhrase::Kind::Property;
        else if (motion) ph.kind = RequestedPhrase::Kind::Behaviour;
        else if (degree && words == 1) ph.kind = RequestedPhrase::Kind::Uncertain;   // "high", "more": a degree of nothing named
        else if (degree && words == 2) ph.kind = RequestedPhrase::Kind::Property;    // "high ceilings" is a quality of the ceilings, not a part list
        else ph.kind = RequestedPhrase::Kind::Component;
        bool seen = false; for (const auto& o : out) if (o.text == ph.text) seen = true;
        if (!seen) out.push_back(ph);
      }
    }
  }
  return out;
}

/** The Component phrases only, as plain text; what the validator requires to be present as parts. */
inline std::vector<std::string> namedComponents(const std::string& prompt) {
  std::vector<std::string> out;
  for (const auto& p : requestedPhrases(prompt)) if (p.kind == RequestedPhrase::Kind::Component) out.push_back(p.text);
  return out;
}

/** The anchor for a sentence. Deterministic; no model is involved. */
inline RequestAnchor anchorFor(const std::string& prompt) {
  RequestAnchor a;
  a.requested_subject = requestedPhrase(prompt);
  a.requested_phrases = requestedPhrases(prompt);
  for (const auto& p : a.requested_phrases) if (p.kind == RequestedPhrase::Kind::Component) a.named_components.push_back(p.text);
  // the head from the same phrase as the name (2026-10-30); the interpreter reads it only when the sentence gives no
  // phrase at all, and then the name is its head too
  a.head = anchor_detail::headOf(a.requested_subject);
  if (a.head.empty()) {
    nexa::intent::Interpreter interpreter;
    nexa::intent::IntentCompiler compiler(interpreter);
    const auto compiled = compiler.compile(prompt);
    if (compiled.ok && !compiled.document.head.empty()) a.head = compiled.document.head;
  }
  if (a.requested_subject.empty()) a.requested_subject = a.head;
  a.operates = anchor_detail::asksToSeeItWork(prompt);
  // N7K: a count the sentence states for the thing's stacked heights. Read from the person's own words, the same way
  // retrieval reads it, so the request's own number is available to the validator.
  {
    const auto words = nexa::knowledge::detail::wordsOf(prompt);
    static const std::pair<const char*, int> numbers[] = {{"one", 1}, {"two", 2}, {"three", 3}, {"four", 4}, {"five", 5}, {"six", 6}, {"seven", 7}, {"eight", 8}, {"nine", 9}, {"ten", 10}, {"single", 1}, {"double", 2}};
    auto isLevelNoun = [](const std::string& w) {
      return w == "storey" || w == "storeys" || w == "story" || w == "stories" || w == "floor" || w == "floors"
          || w == "level" || w == "levels" || w == "deck" || w == "decks";
    };
    std::set<int> totals;                       // every DISTINCT total the sentence states
    for (std::size_t i = 1; i < words.size(); ++i) {
      if (!isLevelNoun(words[i])) continue;
      const std::string& before = words[i - 1];

      // An ordinal beside the noun names ONE level; it is not a count of them. "the second floor" says a second floor
      // exists, not that the building has two. Recorded as an identity, never as a total. Collapsing the two is how a
      // sentence ends up with a level count taken from whatever number last sat beside the word "floor".
      const bool bareDigits = !before.empty() && std::all_of(before.begin(), before.end(), [](unsigned char c) { return std::isdigit(c); });
      if (!bareDigits && nexa::planning::vocabulary::storeyOrdinal(before + " " + words[i])) {
        const std::string named = before + " " + words[i];
        if (std::find(a.named_level_ordinals.begin(), a.named_level_ordinals.end(), named) == a.named_level_ordinals.end())
          a.named_level_ordinals.push_back(named);
        continue;
      }
      for (const auto& [word, n] : numbers) if (before == word) totals.insert(n);
      if (bareDigits && before.size() <= 3) {
        const int n = std::atoi(before.c_str()); if (n > 0) totals.insert(n);   // "3 storeys" is a count, "3rd floor" is not
      }
    }

    if (totals.size() > 1) {
      std::string list; for (int n : totals) { if (!list.empty()) list += " and "; list += std::to_string(n); }
      a.level_conflict = "the request states " + list + " stacked levels in the same sentence";
      a.explicit_total_levels = *totals.rbegin();
      a.level_count = a.explicit_total_levels;
    } else if (totals.size() == 1) {
      a.explicit_total_levels = *totals.begin();
      a.level_count = a.explicit_total_levels;
    }

    // Identities the sentence named. They IMPLY a total only when none was stated; they never override one.
    const int named = static_cast<int>(a.named_level_ordinals.size());
    if (named > 0) {
      if (!a.explicit_total_levels) a.level_count = named;
      else if (named > *a.explicit_total_levels && a.level_conflict.empty()) {
        std::string list; for (const auto& n : a.named_level_ordinals) { if (!list.empty()) list += ", "; list += n; }
        a.level_conflict = "the request states " + std::to_string(*a.explicit_total_levels) + " stacked levels but names "
                         + std::to_string(named) + ": " + list;
      }
    }
  }
  return a;
}

/**
 * The anchor for a thing NEXA understands: its first sentence's, with the number of floors the person has said since
 * (`level_count_said`; 2026-10-23, the owner's run of 22:55: "remove first floor") winning over the first sentence's.
 * Every reader of the request's number of floors goes through this, so a floor taken away is not put back by planning,
 * asked about, or refused as fewer than asked. The identities the first sentence named stay, as many as there are floors.
 */
inline RequestAnchor anchorFor(const nexa::knowledge::PhysicalGraph& g) {
  RequestAnchor a = anchorFor(g.source_prompt);
  // A number of floors a word of the brief means, when the sentence states none and names none (2026-10-30, the owner's
  // second brief: "duplex", two floors joined by a stair inside, as a published source defines it). A number the sentence
  // states, or floors it names, win over it; the person's word since wins over both (below).
  if (!a.level_count && g.brief.level_count > 0) {
    a.level_count = g.brief.level_count;
    // the source by its publisher only (the whole title and link stay in the understanding)
    const std::string who = g.brief.level_source.substr(0, g.brief.level_source.find(", \""));
    a.level_basis = "\"" + g.brief.level_word + "\", " + (g.brief.level_by == "document" ? "as " + who + " defines it"
                                                                                       : "as NEXA's model read it (not checked by a person)");
  }
  if (g.level_count_said > 0) {
    a.level_basis.clear();
    a.level_count = g.level_count_said;
    a.explicit_total_levels = g.level_count_said;
    a.level_conflict.clear();
    if (a.named_level_ordinals.size() > static_cast<std::size_t>(g.level_count_said)) a.named_level_ordinals.resize(static_cast<std::size_t>(g.level_count_said));
  }
  // what the first sentence named and the person has since taken away is answered by their newer word, as the
  // construction gate counts it (since 2026-10-19 18:51); it is no longer asked for (2026-10-23: after "remove first
  // floor" the check said "the request itself names 'first floor'; no part answers to it")
  if (!g.taken_away.empty()) {
    auto taken = [&](const std::string& phrase) {
      return std::any_of(g.taken_away.begin(), g.taken_away.end(), [&](const nexa::knowledge::TakenAway& t) { return nexa::knowledge::detail::answersTo(t.part, phrase); });
    };
    a.named_components.erase(std::remove_if(a.named_components.begin(), a.named_components.end(), taken), a.named_components.end());
    a.requested_phrases.erase(std::remove_if(a.requested_phrases.begin(), a.requested_phrases.end(), [&](const RequestedPhrase& p) { return taken(p.text); }), a.requested_phrases.end());
  }
  return a;
}

}  // namespace nexa::application
