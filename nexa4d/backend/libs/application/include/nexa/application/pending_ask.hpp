// nexa::application — the question NEXA asked, and the person's next words read as its answer (plan
// docs/roadmap/ASK-NOT-GUESS-ENGINEERING-PLAN-2026-10-19.md, step 1).
//
// When a sentence adds a part but does not say what must be known first - for an opening, which floor and which side -
// the reader asks one question and hands back a PendingAsk: the sentence as said, what is missing, the choices NEXA
// found (the floors by name; front, back, left, right) and one example sentence that would apply. The composition
// root (the Studio, the CLI) keeps it until the person's next words, and reads those words here first:
//
//   "yes" / "ok"              -> the example sentence
//   "first floor, back"       -> the floor and the side found in them, folded into the sentence as said:
//                                "add 2 windows" + "first floor, back" -> "add 2 windows on the First Floor at the back"
//   "2nd floor"               -> the storey counted from the ground when no floor carries that order
//   "add a kitchen ..."       -> nothing of the question is in them: empty, and the words are a sentence of their own
//
// A completed sentence is read by the amendment reader exactly as if typed; what it still lacks is asked next, one
// question at a time (Google's conversation design; Alexa's slot elicitation - the answer may be a value or a whole
// sentence). Pure functions; no world, no model.
#pragma once

#include <algorithm>
#include <cctype>
#include <optional>
#include <string>
#include <vector>

#include "nexa/planning/vocabulary.hpp"

namespace nexa::application {

struct PendingAsk {
  std::string sentence;                 // what the person said, as said
  std::vector<std::string> missing;     // "level", "side", "count" - in the order the reader needs them (keys, never shown)
  std::vector<std::string> floors;      // the floors by name, in their order from the ground
  std::vector<std::string> sides;       // the sides the host has ("front", "back", "left", "right")
  std::string example;                  // one sentence that would apply; "yes" takes it
  bool open() const { return !sentence.empty(); }
  std::string what() const { std::string s; for (const auto& m : missing) s += (s.empty() ? "" : ", ") + m; return s; }
};

namespace asking {

inline std::string foldWords(const std::string& s) {
  std::string out;
  for (unsigned char c : s) out += std::isalnum(c) ? static_cast<char>(std::tolower(c)) : ' ';
  return out;
}
inline std::vector<std::string> wordsOf(const std::string& folded) {
  std::vector<std::string> w; std::string cur;
  for (char c : folded) { if (c == ' ') { if (!cur.empty()) w.push_back(cur); cur.clear(); } else cur += c; }
  if (!cur.empty()) w.push_back(cur);
  return w;
}
inline bool isAssent(const std::vector<std::string>& w) {
  static const char* const one[] = {"yes", "ok", "okay", "sure", "yeah", "yep", "fine", "please"};
  static const char* const two[] = {"do it", "go ahead", "yes please", "please do", "do that", "that one", "yes do", "ok do"};
  if (w.empty() || w.size() > 3) return false;
  std::string joined; for (const auto& x : w) joined += (joined.empty() ? "" : " ") + x;
  for (const char* o : one) if (joined == o) return true;
  for (const char* t : two) if (joined == t || joined == std::string(t) + " it") return true;
  return false;
}
/** "front", "back" (also "rear"), "left", "right", "north", "south", "east", "west" - the first found, or empty. */
inline std::string sideIn(const std::vector<std::string>& w) {
  for (const auto& x : w) {
    if (x == "front" || x == "back" || x == "left" || x == "right" || x == "north" || x == "south" || x == "east" || x == "west") return x;
    if (x == "rear") return "back";
  }
  return {};
}
inline std::string sideClause(const std::string& side) { return side == "front" || side == "back" ? " at the " + side : " on the " + side + " side"; }

/** The floor the words name, from the ask's floors (in their order from the ground): by name, by "ground" / "upstairs" /
 *  "downstairs" / "top", or by an ordinal in words or digits - a floor whose name carries that order first, else the
 *  storey counted from the ground. Empty when the words name no floor. */
inline std::string floorIn(const PendingAsk& ask, const std::string& folded, const std::vector<std::string>& w) {
  namespace voc = nexa::planning::vocabulary;
  if (ask.floors.empty()) return {};
  for (const auto& f : ask.floors) { const std::string ff = foldWords(f); if (!ff.empty() && (" " + folded + " ").find(" " + ff + " ") != std::string::npos) return f; }
  for (const auto& x : w) {
    if (x == "ground" || x == "downstairs" || x == "bottom" || x == "lowest") return ask.floors.front();
    if (x == "upstairs" || x == "top" || x == "upper" || x == "highest") return ask.floors.size() == 2 || x != "upstairs" ? ask.floors.back() : std::string();
  }
  const std::optional<double> said = voc::storeyOrdinal(folded);
  if (!said) return {};
  for (const auto& f : ask.floors) { const auto o = voc::storeyOrdinal(f); if (o && *o == *said) return f; }
  if (*said >= 100) return ask.floors.back();
  const int idx = static_cast<int>(*said) - 1;   // "2nd floor" counted from the ground: the second one up
  if (idx >= 0 && idx < static_cast<int>(ask.floors.size())) return ask.floors[static_cast<std::size_t>(idx)];
  return {};
}

/** The count the words give, when the ask lacks one ("two", "2"); 0 when none. An ordinal ("2nd") is not a count. */
inline int countIn(const std::vector<std::string>& w) {
  static const std::pair<const char*, int> words[] = {{"one", 1}, {"two", 2}, {"three", 3}, {"four", 4}, {"five", 5}, {"six", 6}, {"seven", 7}, {"eight", 8}, {"nine", 9}, {"ten", 10}, {"eleven", 11}, {"twelve", 12}};
  for (const auto& x : w) {
    for (const auto& [k, v] : words) if (x == k) return v;
    if (!x.empty() && x.size() <= 2 && std::all_of(x.begin(), x.end(), [](unsigned char c) { return std::isdigit(c) != 0; })) return std::stoi(x);
  }
  return 0;
}

}  // namespace asking

/**
 * The person's next words, read as the answer to `ask`. Returns the completed sentence to read again, or an empty
 * string when the words answer nothing of the question (they are then a sentence of their own, and the question is
 * dropped). `found` says what was taken from the words, for the log.
 */
inline std::string answerAsk(const PendingAsk& ask, const std::string& said, std::string* found = nullptr) {
  using namespace asking;
  if (!ask.open()) return {};
  const std::string folded = foldWords(said);
  const auto w = wordsOf(folded);
  if (isAssent(w)) { if (found) *found = "the example"; return ask.example; }
  auto needs = [&](const char* m) { return std::find(ask.missing.begin(), ask.missing.end(), m) != ask.missing.end(); };
  // the place of a part NEXA put where it could, not knowing where it goes (2026-10-22): words that begin with a place
  // word are that place - "on the walls" after "add a chimni" is "add a chimni on the walls"
  if (needs("place") && !w.empty()) {
    static const char* const placeWords[] = {"on", "onto", "in", "into", "inside", "under", "below", "above", "over", "beside", "next", "at", "between"};
    for (const char* pw : placeWords)
      if (w.front() == pw) {
        if (found) *found = "the place '" + folded + "'";
        std::string words; for (const auto& x : w) words += (words.empty() ? "" : " ") + x;
        return ask.sentence + " " + words;
      }
  }
  const std::string floor = needs("level") ? floorIn(ask, folded, w) : std::string();
  const std::string side = needs("side") ? sideIn(w) : std::string();
  const int count = needs("count") ? countIn(w) : 0;
  if (floor.empty() && side.empty() && count == 0) return {};
  // the words must be an answer, not a new instruction that happens to hold a side word ("make the back wall taller")
  for (const auto& x : w) if (x == "make" || x == "add" || x == "put" || x == "remove" || x == "delete" || x == "take" || x == "show" || x == "create") return {};
  std::string out = ask.sentence;
  if (count > 0) {
    // "add windows" -> "add 2 windows": the count goes after the first word of the sentence
    const auto sp = out.find(' ');
    out = sp == std::string::npos ? out + " " + std::to_string(count) : out.substr(0, sp) + " " + std::to_string(count) + out.substr(sp);
  }
  if (!floor.empty()) out += " on the " + floor;
  if (!side.empty()) out += sideClause(side);
  if (found) {
    std::string f;
    if (count > 0) f += "count " + std::to_string(count);
    if (!floor.empty()) f += (f.empty() ? "" : ", ") + std::string("floor ") + floor;
    if (!side.empty()) f += (f.empty() ? "" : ", ") + std::string("side ") + side;
    *found = f;
  }
  return out;
}

}  // namespace nexa::application
