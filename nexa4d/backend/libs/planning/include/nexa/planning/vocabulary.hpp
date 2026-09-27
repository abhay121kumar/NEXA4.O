// nexa::planning — word helpers and construction vocabulary shared by planners and providers.
//
// The knowledge module has its own word helpers for validating what a model said; the planning module cannot include
// knowledge (planning is domain-neutral and sits below it), and a construction provider cannot include the
// application. So the few word operations that planning and providers need live here: lower-casing, splitting into
// words, plural-tolerant word equality, slugs, and the ordinals a storey name carries (basement, ground, first, 2nd,
// level 3). None of this names a category: "ground floor" is construction vocabulary, not "home".
#pragma once

#include <cctype>
#include <initializer_list>
#include <optional>
#include <string>
#include <vector>

namespace nexa::planning::vocabulary {

inline std::string lower(std::string s) { for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }

/** Lower-case alphanumeric words; underscores and hyphens split words ("ground_floor" -> ground, floor). */
inline std::vector<std::string> wordsOf(const std::string& s) {
  std::vector<std::string> out; std::string cur;
  for (unsigned char c : s) {
    if (std::isalnum(c)) cur += static_cast<char>(std::tolower(c));
    else if (!cur.empty()) { out.push_back(cur); cur.clear(); }
  }
  if (!cur.empty()) out.push_back(cur);
  return out;
}

/** Plural-tolerant equality of two lower-case words: wall/walls, box/boxes, storey/storeys. */
inline bool sameWord(const std::string& a, const std::string& b) {
  return a == b || a + "s" == b || a == b + "s" || a + "es" == b || a == b + "es";
}

/** Whether any word of `text` answers to any of the given words. */
inline bool hasWord(const std::string& text, std::initializer_list<const char*> words) {
  const auto have = wordsOf(text);
  for (const char* w : words) for (const auto& h : have) if (sameWord(w, h)) return true;
  return false;
}

/** "Connecting Rod" -> connecting_rod: the same slug the knowledge module makes, so ids agree across modules. */
inline std::string slugify(const std::string& name) {
  std::string s; bool gap = false;
  for (unsigned char c : name) {
    if (std::isalnum(c)) { if (gap && !s.empty()) s += '_'; s += static_cast<char>(std::tolower(c)); gap = false; }
    else gap = true;
  }
  if (s.size() > 60) s.resize(60);
  while (!s.empty() && s.back() == '_') s.pop_back();
  if (!s.empty() && std::isdigit(static_cast<unsigned char>(s.front()))) s = "p_" + s;
  if (s.size() == 1) s += "_1";
  return s;
}

/** The storey an ordinal name denotes; nullopt when the name carries none. Lower numbers are lower storeys. */
inline std::optional<double> storeyOrdinal(const std::string& name) {
  static const std::pair<const char*, double> table[] = {
      {"cellar", -1}, {"basement", -1}, {"lower", -0.5}, {"ground", 0}, {"first", 1}, {"second", 2}, {"third", 3}, {"fourth", 4},
      {"fifth", 5}, {"sixth", 6}, {"seventh", 7}, {"eighth", 8}, {"ninth", 9}, {"tenth", 10}, {"upper", 50}, {"top", 100},
      {"attic", 100}, {"loft", 100}, {"penthouse", 100}};
  for (const auto& w : wordsOf(name)) {
    for (const auto& [k, v] : table) if (w == k) return v;
    // "1st", "2nd", "3rd", "4th", "level 2"
    std::string digits; for (char c : w) { if (std::isdigit(static_cast<unsigned char>(c))) digits += c; else break; }
    if (!digits.empty() && digits.size() <= 2 && (digits.size() == w.size() || w.substr(digits.size()) == "st" || w.substr(digits.size()) == "nd" || w.substr(digits.size()) == "rd" || w.substr(digits.size()) == "th"))
      return std::stod(digits);
  }
  return std::nullopt;
}

/** "ground floor", "first floor", "2nd storey", "level 3": a storey by its name. */
inline bool isStoreyName(const std::string& name) {
  if (!storeyOrdinal(name)) return false;
  for (const auto& w : wordsOf(name))
    if (w == "floor" || w == "floors" || w == "storey" || w == "storeys" || w == "story" || w == "stories" || w == "level" || w == "levels") return true;
  return false;
}

}  // namespace nexa::planning::vocabulary
