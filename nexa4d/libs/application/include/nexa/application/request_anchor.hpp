// nexa::application — what the sentence asked for, fixed before any model has spoken.
//
// The first packaged engine run came back with the subject "Operating cycle": the model answered about what the
// thing does and NEXA displayed it as the thing. So the subject now starts from the sentence itself, deterministically,
// and the model may refine that name but may not replace it. Two things are taken from the sentence:
//
//   requested_subject   the noun phrase after the verb and before the first clause: "single-cylinder four-stroke engine"
//   head                its singular head noun, from the same interpreter the template path uses: "engine"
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
  std::optional<int> level_count;  // N7K: a count the sentence states for the thing's stacked heights ("two-storey" -> 2)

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
  static const char* lead[] = {"please ", "could you ", "can you ", "would you ", "i want ", "i would like ", "i'd like ", "i need ",
                               "let's ", "let us ", "lets ", "create ", "make ", "build ", "design ", "show ", "give ", "construct ",
                               "model ", "draw ", "generate ", "produce ", "sketch ", "assemble ", "me ", "us ", "a ", "an ", "the ",
                               "some ", "one "};
  for (bool again = true; again;) {
    again = false;
    for (const char* l : lead) if (startsWith(s, l)) { s = s.substr(std::strlen(l)); again = true; }
  }
  static const char* cut[] = {", ", " and ", " with ", " that ", " which ", " showing ", " so ", " for ", " using ", " where ",
                              " to ", " in ", " on ", " at ", " then ", ";", " - "};
  std::size_t best = std::string::npos;
  for (const char* c : cut) { const std::size_t at = s.find(c); if (at != std::string::npos && at < best) best = at; }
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
  nexa::intent::Interpreter interpreter;
  nexa::intent::IntentCompiler compiler(interpreter);
  const auto compiled = compiler.compile(prompt);
  if (compiled.ok && !compiled.document.head.empty()) a.head = compiled.document.head;
  if (a.head.empty()) {
    // the last word of the phrase, made singular the plain way
    std::string last; for (char c : a.requested_subject) { if (c == ' ') last.clear(); else last += c; }
    if (last.size() > 3 && last.back() == 's' && last[last.size() - 2] != 's') last.pop_back();
    a.head = last;
  }
  if (a.requested_subject.empty()) a.requested_subject = a.head;
  a.operates = anchor_detail::asksToSeeItWork(prompt);
  // N7K: a count the sentence states for the thing's stacked heights. Read from the person's own words, the same way
  // retrieval reads it, so the request's own number is available to the validator.
  {
    const auto words = nexa::knowledge::detail::wordsOf(prompt);
    static const std::pair<const char*, int> numbers[] = {{"one", 1}, {"two", 2}, {"three", 3}, {"four", 4}, {"five", 5}, {"six", 6}, {"seven", 7}, {"eight", 8}, {"nine", 9}, {"ten", 10}, {"single", 1}, {"double", 2}};
    for (std::size_t i = 1; i < words.size(); ++i) {
      const auto& noun = words[i];
      if (noun != "storey" && noun != "storeys" && noun != "story" && noun != "stories" && noun != "deck" && noun != "decks" && noun != "level" && noun != "levels") continue;
      const auto& number = words[i - 1];
      for (const auto& [word, n] : numbers) if (number == word) a.level_count = n;
      if (number.size() <= 3 && !number.empty() && std::all_of(number.begin(), number.end(), [](unsigned char c) { return std::isdigit(c); })) {
        const int n = std::atoi(number.c_str()); if (n > 0) a.level_count = n;
      }
    }
  }
  return a;
}

}  // namespace nexa::application
