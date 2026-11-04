// nexa::application::place - where a thing is built, and which of NEXA's sources apply there (2026-10-30, checkpoint E of
// the owner's ruling of 20:30, docs/baseline/OWNER-RULING-2026-10-30-2030-WORD-FOR-WORD.md, answers 2 and 3).
//
// A place is read from the person's words - in a brief, or as the answer to NEXA's one question about it - by the names
// of the places NEXA's data lists (backend/assets/knowledge/vocabulary/places-v1.json: India's official list of states and
// union territories, and the places NEXA's documents say they are for), in whole words, ignoring case. Whether one of
// NEXA's sources applies there is decided by that source's own jurisdiction - a rate book's place, a document's
// "jurisdiction: ..." - never by a name written here:
//   - the place itself or the country it is in: the source applies;
//   - a model for the rules of a place ("a model for state bye-laws"): reference, never the rule of a site (answer 3);
//   - another place: it does not apply there;
//   - no place known: nothing local applies, and that is said - never assumed (answer 2: "Do not assume Odisha, Delhi or
//     another city for my house").
#pragma once

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "nexa/foundation/serialization.hpp"

namespace nexa::application::place {

using nexa::foundation::Json;

struct Place { std::string name, code, in, kind, source; };

struct Places {
  std::vector<Place> places;                            // the longest name first, so "West Bengal" is read before a shorter one
  std::vector<std::string> countries;
  std::map<std::string, std::string> source_titles;     // a source's id -> its publisher and title
  std::string file;
  bool loaded() const { return !places.empty(); }

  static Places load(const std::filesystem::path& path) {
    Places p; p.file = path.string();
    std::ifstream in(path, std::ios::binary); if (!in) return p;
    std::stringstream ss; ss << in.rdbuf();
    try {
      const Json j = Json::parse(ss.str());
      if (j.contains("sources") && j.at("sources").is_array())
        for (const auto& s : j.at("sources")) p.source_titles[s.value("id", std::string())] = s.value("publisher", std::string()) + ", \"" + s.value("title", std::string()) + "\"";
      if (j.contains("countries") && j.at("countries").is_array())
        for (const auto& c : j.at("countries")) if (!c.value("name", std::string()).empty()) p.countries.push_back(c.value("name", std::string()));
      if (j.contains("places") && j.at("places").is_array())
        for (const auto& x : j.at("places")) {
          Place one; one.name = x.value("name", std::string()); one.code = x.value("code", std::string()); one.in = x.value("in", std::string());
          one.kind = x.value("kind", std::string()); one.source = x.value("source", std::string());
          if (!one.name.empty()) p.places.push_back(one);
        }
    } catch (...) { return Places{}; }
    std::stable_sort(p.places.begin(), p.places.end(), [](const Place& a, const Place& b) { return a.name.size() > b.name.size(); });
    return p;
  }
};

namespace detail {
inline std::string lower(std::string s) { for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }
/** Words of letters and digits, lower-cased, each with where it starts and ends in the text. */
struct Word { std::string text; std::size_t from = 0, to = 0; };
inline std::vector<Word> words(const std::string& s) {
  std::vector<Word> out; Word cur;
  for (std::size_t i = 0; i <= s.size(); ++i) {
    const bool letter = i < s.size() && std::isalnum(static_cast<unsigned char>(s[i]));
    if (letter) { if (cur.text.empty()) cur.from = i; cur.text += static_cast<char>(std::tolower(static_cast<unsigned char>(s[i]))); cur.to = i + 1; }
    else if (!cur.text.empty()) { out.push_back(cur); cur = Word{}; }
  }
  return out;
}
inline std::string trim(std::string s) {
  while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.pop_back();
  std::size_t i = 0; while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
  return s.substr(i);
}
}  // namespace detail

/** A place read from the person's words: its listed name and country, the source that lists it, and the words said with
 *  it (the place, and a town said just before it - kept as said, never matched). Empty when the words name no place. */
struct PlaceRead {
  std::string name, in, source, said;
  bool empty() const { return name.empty(); }
};

/** The place `sentence` names: the longest listed name standing in it as whole words. `said`: from the start of the part
 *  of the sentence the place stands in (between commas or full stops) - and the short part before it, of three words at
 *  most, when the place opens its own part ("Bhubaneswar, Odisha": a town said with it) - to the end of the place's name. */
inline PlaceRead placeIn(const std::string& sentence, const Places& places) {
  PlaceRead out;
  const std::vector<detail::Word> w = detail::words(sentence);
  for (const Place& p : places.places) {
    const std::vector<detail::Word> name = detail::words(p.name);
    if (name.empty() || name.size() > w.size()) continue;
    for (std::size_t i = 0; i + name.size() <= w.size(); ++i) {
      bool all = true;
      for (std::size_t k = 0; k < name.size() && all; ++k) all = w[i + k].text == name[k].text;
      if (!all) continue;
      const std::size_t start = w[i].from, end = w[i + name.size() - 1].to;
      auto partStart = [&](std::size_t at) { std::size_t s = at; while (s > 0 && sentence[s - 1] != ',' && sentence[s - 1] != '.' && sentence[s - 1] != ';') --s; return s; };
      std::size_t from = partStart(start);
      if (detail::trim(sentence.substr(from, start - from)).empty() && from > 0) {
        const std::size_t before = partStart(from - 1);
        if (detail::words(sentence.substr(before, from - 1 - before)).size() <= 3) from = before;   // a town said with it
      }
      out.name = p.name; out.in = p.in; out.source = p.source;
      out.said = detail::trim(sentence.substr(from, end - from));
      return out;
    }
  }
  return out;
}

enum class Fit { Applies, Reference, NotHere, Unknown };
struct Applicability {
  Fit fit = Fit::Unknown;
  std::string why;   // in plain words, for the account
};

/** A source's jurisdiction, as its own notes say it ("jurisdiction: England" -> "England"); empty when they say none. */
inline std::string jurisdictionOf(const std::vector<std::string>& notes) {
  const std::string key = "jurisdiction: ";
  for (const auto& n : notes) {
    const auto at = detail::lower(n).find(key);
    if (at == std::string::npos) continue;
    std::string j = detail::trim(n.substr(at + key.size()));
    if (detail::lower(j) == "none") return {};
    return j;
  }
  return {};
}

/** Whether a source of `jurisdiction` ("England", "Odisha", "India (a model for state bye-laws)") applies where the thing
 *  is built (`placeName` in `placeCountry`; empty when nobody said). */
inline Applicability applies(const std::string& jurisdiction, const std::string& placeName, const std::string& placeCountry) {
  Applicability a;
  const std::string bare = detail::trim(jurisdiction.substr(0, jurisdiction.find(" (")));
  const std::string note = jurisdiction.find(" (") == std::string::npos ? std::string() : jurisdiction.substr(jurisdiction.find(" (") + 2);
  const bool model = detail::lower(note).find("model") != std::string::npos;
  if (bare.empty()) { a.fit = Fit::Reference; a.why = "it is not the rule of any place"; return a; }
  if (model) { a.fit = Fit::Reference; a.why = "it is a model for the rules of " + bare + ", reference only, not the rule where anything is built"; return a; }
  if (placeName.empty()) { a.fit = Fit::Unknown; a.why = "where it is built is not known, and it is a rule of " + bare; return a; }
  const std::string b = detail::lower(bare);
  if (b == detail::lower(placeName) || (!placeCountry.empty() && b == detail::lower(placeCountry))) { a.fit = Fit::Applies; a.why = "a rule of " + bare + ", where it is built"; return a; }
  a.fit = Fit::NotHere; a.why = "a rule of " + bare + ", not of " + placeName;
  return a;
}

}  // namespace nexa::application::place
