// nexa::application::brief - reading any brief (checkpoint G1 of docs/roadmap/NEXA-DESIGN-FROM-ANY-BRIEF-PLAN-2026-10-29.md).
//
// A brief is what a person asks for, with what bounds it: "a house for a family of 4 on a 60 by 30 feet plot beside the
// road, budget 30 lakh". This file reads every number of a sentence with its unit and what it is about, and the words
// without numbers that still bound the thing (which way it faces, a road beside it).
//
// It holds no word and no number about any kind of thing (rule 3 of the plan; qa/tools/check-no-domain-literals.py fails
// the native suites when it does):
//   - units, number words, grammar words, compass directions, the roles a word can have and the reply's small words are
//     a data file with sources (backend/assets/knowledge/vocabulary/brief-vocabulary-v1.json);
//   - what a word of a brief means is ASKED of NEXA's local model in a closed form (every answer from a list the data
//     file gives), checked by NEXA's own rules, and saved with where it came from (builds/learning/brief-words.json, or
//     NEXA_BRIEF_WORDS) to be read from then on. This is model-assisted labelling kept in a local word list: no model is
//     trained and the saved meaning is the model's proposal, marked so (the review of 2026-10-29);
//   - a word NEXA has not learned is said plainly as not understood, never guessed;
//   - a word a published source defines (backend/assets/knowledge/vocabulary/brief-word-definitions-v1.json, 2026-10-30) is
//     read by that source's meaning before the model's, and is never asked of the model;
//   - a kind of space named with no number is one of it when named in the singular ("separate toilet"), and how the brief
//     says kinds stand to each other ("store beside kitchen") is read with the vocabulary's relation words, each one of
//     the knowledge layer's stored relations (2026-10-30, checkpoint D of the owner's ruling of 20:30).
// What the design takes from a brief - occupied spaces by kind and how many, how many storeys a word means - is kept by
// brief_programme.hpp (2026-10-30); the rest of what is read (the land, the money, the people) is not designed from yet,
// and the reply says so.
#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "nexa/application/understanding_amendment.hpp"   // the reader's own lower-casing, singular and edit distance: one implementation
#include "nexa/foundation/log_paths.hpp"
#include "nexa/foundation/logger.hpp"
#include "nexa/foundation/serialization.hpp"
#include "nexa/intent/model_provider.hpp"
#include "nexa/knowledge/relations.hpp"   // the stored relations a brief's relation words mean (checkpoint D, 2026-10-30)
#include "nexa/application/place.hpp"     // the places a brief can name (checkpoint E, 2026-10-30)

namespace nexa::application::brief {

using nexa::foundation::Json;

// ================================================================ the vocabulary: data, with sources

struct Unit { std::string id, dimension, currency, source; double factor = 1.0; };
struct Scale { std::string id, source, alone_dimension, alone_currency, alone_basis; double factor = 1.0; };
struct Role {
  std::string id, means, says, takes, source;
  std::string request_reads_it_as;   // what the request's own reader already reads for this role (said once, not twice)
  std::string design_reads_it_as;    // what the design takes from it (2026-10-30: occupied spaces by kind; data, never typed here)
  std::vector<std::string> accepts;
  bool is_the_thing = false, has_kinds = false, names_a_size = false, alias_of_unit = false, ignored = false;
  bool holds_the_thing = false;      // the piece of earth the thing stands on: its size is the plot, never the thing's own (data)
  bool takesDimension(const std::string& d) const { return std::find(accepts.begin(), accepts.end(), d) != accepts.end(); }
};
// Words that say how kinds of space stand to each other ("beside", "next to") or how one kind stands to all the others
// ("separate"), as the vocabulary gives them (2026-10-30, checkpoint D of the owner's ruling of 20:30, answers 6, 7 and
// 12): each the name of one of the knowledge layer's stored relations (relations.hpp), so the brief, the plan and the
// checks read the same predicate. `between`: said between two kinds; otherwise said of one, and `denies` names the
// relation no other space stands in to it. `swap`: the person's order is the other way round from the stored one.
struct RelationWords {
  std::vector<std::string> words;   // the phrase, word by word
  std::string means, denies, says, source, basis;
  bool between = true, swap = false, shares_wall = false;
};
struct ClosedExample { std::string request, word; Json answer; };
struct ClosedForm {
  int max_tokens = 0, kind_max = 0, also_max = 0, count_max = 0;
  std::string instruction, user, written_out;
  std::vector<ClosedExample> examples;
  // the first question: the word written out in plain words (an abbreviation, a code, a slip), before its role is chosen
  int spell_max = 0;
  std::string spell_instruction, spell_user;
  std::vector<ClosedExample> spell_examples;
};

struct Vocabulary {
  std::vector<Role> roles;
  std::map<std::string, Unit> units, units_by_id;      // a unit's words (one or more, space-separated) -> the unit
  std::map<std::string, Scale> scales, scales_by_id;
  std::size_t longest_unit = 1;                         // words in the longest unit phrase
  std::map<std::string, double> ones, tens;
  std::set<std::string> ordinal_suffixes, extent_joins, range_joins, of_words, and_words, function_words;
  std::map<std::string, std::string> bounds, sides, said, si;
  std::string entrance_side;                            // the side a thing faces with ("front"): data of the sides list
  std::map<std::string, double> directions;
  std::vector<std::string> symbols;                     // words of no letter or digit, longest first
  std::vector<std::string> measures;
  std::vector<RelationWords> relations;                 // longest phrase first
  std::map<std::string, std::string> source_titles;     // a source's id -> its title, for saying who gave a meaning
  place::Places places;                                 // where a thing can be built (checkpoint E): loadPlaces, its own data file
  ClosedForm closed;
  /** Reads the places file beside the vocabulary (backend/assets/knowledge/vocabulary, kPlacesFile); false when it cannot. */
  bool loadPlaces(const std::filesystem::path& placesFile) { places = place::Places::load(placesFile); return places.loaded(); }
  std::string file, version;
  std::vector<std::string> problems;

  bool loaded() const { return problems.empty() && !roles.empty(); }
  const Role* role(const std::string& id) const { for (const auto& r : roles) if (r.id == id) return &r; return nullptr; }
  std::string word(const std::string& key) const { const auto it = said.find(key); return it == said.end() ? key : it->second; }

  static Vocabulary fromJson(const Json& j) {
    Vocabulary v;
    auto strings = [](const Json& a) { std::vector<std::string> out; if (a.is_array()) for (const auto& x : a) if (x.is_string()) out.push_back(x.get<std::string>()); return out; };
    auto addSymbol = [&](const std::string& w) {
      if (w.empty() || std::any_of(w.begin(), w.end(), [](unsigned char c) { return std::isalnum(c); })) return;
      if (std::find(v.symbols.begin(), v.symbols.end(), w) == v.symbols.end()) v.symbols.push_back(w);
    };
    try {
      v.version = std::to_string(j.value("version", 0));
      for (const auto& r : j.at("roles")) {
        Role x; x.id = r.value("id", std::string()); x.means = r.value("means", std::string()); x.says = r.value("says", std::string());
        x.takes = r.value("takes", std::string()); x.source = r.value("source", std::string()); x.accepts = strings(r.value("accepts", Json::array()));
        x.is_the_thing = r.value("is_the_thing", false); x.has_kinds = r.value("has_kinds", false); x.names_a_size = r.value("names_a_size", false);
        x.alias_of_unit = r.value("alias_of_unit", false); x.ignored = r.value("ignored", false); x.holds_the_thing = r.value("holds_the_thing", false);
        x.request_reads_it_as = r.value("request_reads_it_as", std::string());
        x.design_reads_it_as = r.value("design_reads_it_as", std::string());
        if (!x.id.empty()) v.roles.push_back(x);
      }
      for (const auto& u : j.at("units")) {
        Unit x; x.id = u.value("id", std::string()); x.dimension = u.value("dimension", std::string()); x.currency = u.value("currency", std::string());
        x.source = u.value("source", std::string()); x.factor = u.value("factor", 1.0);
        v.units_by_id[x.id] = x;
        for (const auto& w : strings(u.value("words", Json::array()))) {
          v.units[w] = x; addSymbol(w);
          v.longest_unit = std::max<std::size_t>(v.longest_unit, static_cast<std::size_t>(std::count(w.begin(), w.end(), ' ')) + 1);
        }
      }
      for (const auto& s : j.at("scales")) {
        Scale x; x.id = s.value("id", std::string()); x.source = s.value("source", std::string()); x.factor = s.value("factor", 1.0);
        if (s.contains("alone_means")) { const Json& a = s.at("alone_means"); x.alone_dimension = a.value("dimension", std::string()); x.alone_currency = a.value("currency", std::string()); x.alone_basis = a.value("basis", std::string()); }
        v.scales_by_id[x.id] = x;
        for (const auto& w : strings(s.value("words", Json::array()))) v.scales[w] = x;
      }
      const Json& n = j.at("number_words");
      for (auto it = n.at("ones").begin(); it != n.at("ones").end(); ++it) v.ones[it.key()] = it.value().get<double>();
      for (auto it = n.at("tens").begin(); it != n.at("tens").end(); ++it) v.tens[it.key()] = it.value().get<double>();
      for (const auto& s : strings(n.value("ordinal_suffixes", Json::array()))) v.ordinal_suffixes.insert(s);
      const Json& g = j.at("grammar");
      for (const auto& s : strings(g.at("extent_joins"))) { v.extent_joins.insert(s); addSymbol(s); }
      for (const auto& s : strings(g.at("range_joins"))) { v.range_joins.insert(s); addSymbol(s); }
      for (const auto& s : strings(g.at("of"))) v.of_words.insert(s);
      for (const auto& s : strings(g.at("and"))) { v.and_words.insert(s); addSymbol(s); }
      for (const auto& s : strings(g.at("function_words"))) v.function_words.insert(s);
      for (auto it = g.at("bounds").begin(); it != g.at("bounds").end(); ++it) v.bounds[it.key()] = it.value().get<std::string>();
      for (auto it = j.at("sides").at("words").begin(); it != j.at("sides").at("words").end(); ++it) v.sides[it.key()] = it.value().get<std::string>();
      v.entrance_side = j.at("sides").value("entrance", std::string());
      for (auto it = j.at("directions").at("words").begin(); it != j.at("directions").at("words").end(); ++it) v.directions[it.key()] = it.value().get<double>();
      for (auto it = j.at("said").begin(); it != j.at("said").end(); ++it) v.said[it.key()] = it.value().get<std::string>();
      for (auto it = j.at("dimensions").begin(); it != j.at("dimensions").end(); ++it) if (it.value().contains("si")) v.si[it.key()] = it.value().at("si").get<std::string>();
      v.measures = strings(j.at("measures"));
      if (j.contains("sources") && j.at("sources").is_array())
        for (const auto& s : j.at("sources")) if (s.is_object()) v.source_titles[s.value("id", std::string())] = s.value("title", std::string());
      // the relation words (checkpoint D): each must name a relation the knowledge layer stores, or the vocabulary is refused
      // (every list of the section is read; an entry that denies a relation is said of one kind, any other between two)
      if (j.contains("relations") && j.at("relations").is_object()) {
        for (auto list = j.at("relations").begin(); list != j.at("relations").end(); ++list) {
          if (!list.value().is_array()) continue;
          for (const auto& e : list.value()) {
            if (!e.is_object()) continue;
            RelationWords x; x.between = !e.contains("denies");
            x.means = e.value("means", std::string()); x.denies = e.value("denies", std::string()); x.says = e.value("says", std::string());
            x.source = e.value("source", std::string()); x.basis = e.value("basis", std::string());
            x.swap = e.value("swap", false); x.shares_wall = e.value("shares_wall", false);
            const std::string named = x.between ? x.means : x.denies;
            if (!nexa::knowledge::specNamed(named)) { v.problems.push_back("the relation words name \"" + named + "\", which is not a relation the knowledge layer stores"); continue; }
            for (const auto& phrase : strings(e.value("words", Json::array()))) {
              RelationWords p = x; std::stringstream ss(phrase);
              for (std::string w; ss >> w;) p.words.push_back(w);
              if (!p.words.empty()) v.relations.push_back(p);
            }
          }
        }
        std::stable_sort(v.relations.begin(), v.relations.end(), [](const RelationWords& a, const RelationWords& b) { return a.words.size() > b.words.size(); });
      }
      const Json& c = j.at("closed_question");
      v.closed.max_tokens = c.value("max_tokens", 0); v.closed.kind_max = c.value("kind_max_length", 0);
      v.closed.also_max = c.value("also_max_items", 0); v.closed.count_max = c.value("count_max", 0);
      v.closed.instruction = c.value("instruction", std::string()); v.closed.user = c.value("user", std::string());
      if (c.contains("examples")) for (const auto& e : c.at("examples")) v.closed.examples.push_back({e.value("request", std::string()), e.value("word", std::string()), e.value("answer", Json::object())});
      v.closed.written_out = c.value("written_out", std::string());
      if (c.contains("spell_out")) {
        const Json& s = c.at("spell_out");
        v.closed.spell_max = s.value("max_length", 0); v.closed.spell_instruction = s.value("instruction", std::string()); v.closed.spell_user = s.value("user", std::string());
        if (s.contains("examples")) for (const auto& e : s.at("examples")) v.closed.spell_examples.push_back({e.value("request", std::string()), e.value("word", std::string()), e.value("answer", Json::object())});
      }
    } catch (const std::exception& e) {
      v.problems.push_back(std::string("the vocabulary could not be read: ") + e.what());
    }
    std::sort(v.symbols.begin(), v.symbols.end(), [](const std::string& a, const std::string& b) { return a.size() > b.size(); });
    if (v.roles.empty() && v.problems.empty()) v.problems.push_back("the vocabulary names no roles");
    return v;
  }
  static Vocabulary load(const std::filesystem::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) { Vocabulary v; v.file = file.string(); v.problems.push_back("not found: " + file.string()); return v; }
    std::stringstream ss; ss << in.rdbuf();
    Json j; try { j = Json::parse(ss.str()); } catch (const std::exception& e) { Vocabulary v; v.file = file.string(); v.problems.push_back(std::string("not JSON: ") + e.what()); return v; }
    Vocabulary v = fromJson(j); v.file = file.string();
    return v;
  }
};

// ================================================================ what NEXA learned a word means

struct WordMeaning {
  std::string role, kind, unit, measure;
  int count = 0;
  std::vector<std::string> also;
  std::string written_out;        // the word in plain words, as the model wrote it out before choosing its role
  std::string by;                 // model | person | document
  std::string source;             // the model's identity, the person's sentence, or the document and page
  std::string learned_at, from_sentence, answer;
  // A document's meaning (2026-10-30): its own sentence, the other names it gives the same kind, and a second meaning a
  // source gives the word (said to the person, never built). Empty for a meaning the model learned.
  std::vector<std::string> same_as;
  std::string quote, other_meaning, other_source;
  Json toJson() const {
    Json j{{"role", role}, {"kind", kind}, {"unit", unit}, {"measure", measure}, {"count", count}, {"also", also}, {"written_out", written_out}, {"by", by},
           {"source", source}, {"learned_at", learned_at}, {"from_sentence", from_sentence}, {"answer", answer}};
    if (!same_as.empty()) j["same_as"] = same_as;
    if (!quote.empty()) j["quote"] = quote;
    if (!other_meaning.empty()) { j["other_meaning"] = other_meaning; j["other_source"] = other_source; }
    return j;
  }
  static WordMeaning fromJson(const Json& j) {
    WordMeaning m;
    m.written_out = j.value("written_out", std::string());
    m.role = j.value("role", std::string()); m.kind = j.value("kind", std::string()); m.unit = j.value("unit", std::string());
    m.measure = j.value("measure", std::string()); m.count = j.value("count", 0); m.by = j.value("by", std::string());
    m.source = j.value("source", std::string()); m.learned_at = j.value("learned_at", std::string());
    m.from_sentence = j.value("from_sentence", std::string()); m.answer = j.value("answer", std::string());
    if (j.contains("also") && j.at("also").is_array()) for (const auto& a : j.at("also")) if (a.is_string()) m.also.push_back(a.get<std::string>());
    if (j.contains("same_as") && j.at("same_as").is_array()) for (const auto& a : j.at("same_as")) if (a.is_string()) m.same_as.push_back(a.get<std::string>());
    m.quote = j.value("quote", std::string()); m.other_meaning = j.value("other_meaning", std::string()); m.other_source = j.value("other_source", std::string());
    return m;
  }
};

namespace detail {
// the same lower-casing, singular and edit distance the request anchor and the amendment reader use (one implementation;
// the audit of 2026-10-29 found copies of them here and removed them)
using nexa::application::anchor_detail::lower;
using nexa::application::amendment_detail::singular;
using nexa::application::amendment_detail::editDistance;
inline bool letter(unsigned char c) { return std::isalpha(c) || c >= 0x80; }
/** Whether `word` is a short form of `text`: at least two letters, the first of them the first letter of `text`, and
 *  every letter standing in `text` in the same order ("sft" of "square feet", "cr" of "crores"; not "l" of "rupees",
 *  not "s" alone, not "ft" of "square feet"). Letters in order alone are not enough (the review of 2026-10-29: "s"
 *  passed for "square feet"); a one-letter short form is one the vocabulary lists, never one learned. */
inline bool abbreviates(const std::string& word, const std::string& text) {
  std::string letters;
  for (unsigned char c : word) if (std::isalpha(c)) letters += static_cast<char>(std::tolower(c));
  std::size_t first = 0;
  while (first < text.size() && !std::isalpha(static_cast<unsigned char>(text[first]))) ++first;
  if (letters.size() < 2 || first >= text.size() || letters.front() != static_cast<char>(std::tolower(static_cast<unsigned char>(text[first])))) return false;
  std::size_t at = 0;
  for (const char c : letters) {
    const std::size_t k = text.find(c, at);
    if (k == std::string::npos) return false;
    at = k + 1;
  }
  return true;
}
/** Lowercase letters and single spaces only ("Two-unit dwelling!" -> "two unit dwelling"), cut to `max` characters. */
inline std::string plainWords(std::string s, int max) {
  s = lower(s);
  for (auto& c : s) if (!std::isalpha(static_cast<unsigned char>(c))) c = ' ';
  std::string out;
  for (char c : s) { if (c == ' ' && (out.empty() || out.back() == ' ')) continue; out += c; }
  while (!out.empty() && out.back() == ' ') out.pop_back();
  if (max > 0 && static_cast<int>(out.size()) > max) out.resize(static_cast<std::size_t>(max));
  return out;
}
/** A number as a person writes it: no trailing zeros, at most two decimals. */
inline std::string plain(double v) {
  char b[48]; std::snprintf(b, sizeof b, "%.2f", v);
  std::string s = b;
  while (!s.empty() && s.back() == '0') s.pop_back();
  if (!s.empty() && s.back() == '.') s.pop_back();
  return s;
}
/** Thousands grouped with commas: 3,000,000. */
inline std::string grouped(double v) {
  std::string whole = plain(std::floor(std::fabs(v))), out;
  for (std::size_t i = 0; i < whole.size(); ++i) { if (i && (whole.size() - i) % 3 == 0) out += ','; out += whole[i]; }
  const double frac = std::fabs(v) - std::floor(std::fabs(v));
  if (frac > 0.0) { const std::string f = plain(frac); out += f.substr(f.find('.')); }
  return (v < 0 ? "-" : "") + out;
}
}  // namespace detail

struct LearnedWords {
  std::map<std::string, WordMeaning> words;
  // What published sources define a word to mean (2026-10-30, the owner's direction of 12:10: gather, then decide), read
  // before what the model learned: a source's sentence is better evidence than the model's labelling. Shipped data
  // (backend/assets/knowledge/vocabulary, kBriefDefinitionsFile), loaded by loadDefinitions and never saved with the
  // learned words.
  std::map<std::string, WordMeaning> defined;
  std::filesystem::path file;

  /** <repo>/builds/learning/brief-words.json, where NEXA keeps what it has learned on this machine; NEXA_BRIEF_WORDS overrides. */
  static std::filesystem::path defaultFile(const std::filesystem::path& hint = {}) {
    if (const char* p = std::getenv("NEXA_BRIEF_WORDS"); p && *p) return p;
    return nexa::foundation::logRoot(hint).parent_path() / "builds" / "learning" / "brief-words.json";
  }
  bool load(const std::filesystem::path& f) {
    file = f; words.clear();
    std::ifstream in(f, std::ios::binary); if (!in) return false;
    std::stringstream ss; ss << in.rdbuf();
    try {
      const Json j = Json::parse(ss.str());
      if (j.contains("words") && j.at("words").is_object()) for (auto it = j.at("words").begin(); it != j.at("words").end(); ++it) words[it.key()] = WordMeaning::fromJson(it.value());
      return true;
    } catch (...) { return false; }
  }
  bool save() const {
    if (file.empty()) return false;
    std::error_code ec; std::filesystem::create_directories(file.parent_path(), ec);
    Json w = Json::object(); for (const auto& [k, m] : words) w[k] = m.toJson();
    const std::filesystem::path part = file.string() + ".part";
    { std::ofstream out(part, std::ios::binary | std::ios::trunc); if (!out) return false; out << Json{{"schema", "nexa.learned-brief-words.v1"}, {"words", w}}.dump(1); }
    std::filesystem::rename(part, file, ec);
    return !ec;
  }
  /** Reads the definitions file: each word's meaning by the source it quotes (by "document", the source named with its
   *  publisher, title, date and link, and the page the quote stands on; by the source's own `by` when it says who it is -
   *  "person" for the owner's ruling on their own words, 2026-10-30). False when the file cannot be read; nothing learned
   *  is touched. */
  bool loadDefinitions(const std::filesystem::path& f) {
    std::ifstream in(f, std::ios::binary); if (!in) return false;
    std::stringstream ss; ss << in.rdbuf();
    try {
      const Json j = Json::parse(ss.str());
      std::map<std::string, std::string> sources, sourceBy;
      if (j.contains("sources") && j.at("sources").is_array())
        for (const auto& s : j.at("sources")) {
          const std::string date = s.value("date", std::string()), id = s.value("id", std::string());
          sources[id] = s.value("publisher", std::string()) + ", \"" + s.value("title", std::string()) + "\"" + (date.empty() ? std::string() : ", " + date) + ", " + s.value("url", std::string());
          sourceBy[id] = s.value("by", std::string());
        }
      if (!j.contains("definitions") || !j.at("definitions").is_array()) return false;
      for (const auto& d : j.at("definitions")) {
        WordMeaning m = WordMeaning::fromJson(d);
        const std::string word = d.value("word", std::string());
        if (word.empty() || m.role.empty()) continue;
        const std::string sourceId = d.value("source", std::string()), page = d.value("page", std::string());
        const auto by = sourceBy.find(sourceId);
        m.by = by != sourceBy.end() && !by->second.empty() ? by->second : std::string("document");
        const auto s = sources.find(sourceId);
        m.source = (s == sources.end() ? sourceId : s->second) + (page.empty() ? std::string() : ", " + page);
        if (!m.other_meaning.empty()) {
          const auto o = sources.find(m.other_source);
          const std::string otherQuote = d.value("other_quote", std::string());
          m.other_source = (o == sources.end() ? m.other_source : o->second) + (otherQuote.empty() ? std::string() : ": \"" + otherQuote + "\"");
        }
        defined[word] = m;
      }
      return true;
    } catch (...) { return false; }
  }
  /** Whether a meaning is known for exactly this word, by a source or by learning. */
  bool knows(const std::string& word) const { return defined.count(word) > 0 || words.count(word) > 0; }
  /** The meaning of `word`: a source's first, then as learned; else its singular; else one letter off a defined or learned
   *  word of five letters or more, when exactly one is that close (a slip: "memeber"). `readAs` says which word was used. */
  const WordMeaning* find(const std::string& word, std::string* readAs = nullptr) const {
    if (const auto it = defined.find(word); it != defined.end()) return &it->second;
    if (const auto it = words.find(word); it != words.end()) return &it->second;
    const std::string one = detail::singular(word);
    if (const auto it = defined.find(one); it != defined.end()) { if (readAs && one != word) *readAs = one; return &it->second; }
    if (const auto it = words.find(one); it != words.end()) { if (readAs && one != word) *readAs = one; return &it->second; }
    if (word.size() < 5) return nullptr;
    const WordMeaning* found = nullptr; std::string as;
    for (const auto* known : {&defined, &words})
      for (const auto& [k, m] : *known)
        if (k.size() >= 5 && k != as && (detail::editDistance(word, k) <= 1 || detail::editDistance(one, k) <= 1)) { if (found) return nullptr; found = &m; as = k; }
    if (found && readAs) *readAs = as;
    return found;
  }
};

// ================================================================ the reading

struct Token {
  enum class Kind { Word, Number, Symbol, Stop };
  Kind kind = Kind::Word;
  std::string text;
  double value = 0.0;
  bool ordinal = false;
  bool joined = false;   // written onto the word before it with a hyphen ("two-storey": "storey")
};

struct Item {
  std::string role;                      // a role id of the vocabulary
  std::string measure;                   // extent, area, count, amount, direction, side, or a size the vocabulary lists
  std::string about;                     // the words it is about, as written
  bool about_said = true;
  std::string kind;
  int count = 0;
  std::vector<double> values_said, values_si;
  std::string unit_said;
  bool unit_missing = false;
  double amount = 0.0;
  std::string currency;
  bool currency_said = false;
  std::string currency_basis;            // why a currency nobody said was taken
  std::string bound;                     // at most, about, at least, exactly: as the vocabulary names the word said
  std::string direction, side;
  double bearing = 0.0;
  std::string meaning_by;                // where what the words mean came from
  std::string read_as;                   // a word read as a learned one it is one letter off
  bool from_also = false;                // brought by a word that names more than one kind ("one of each")
  std::string written_out_of;            // the person's word whose written-out words (the model's) it was read from ("roadside")
  std::string said;                      // the words of the sentence it was read from
  std::string count_basis;               // why the count is what it is when no number was said ("separate toilet": one, named once)

  Json toJson() const {
    Json j{{"role", role}, {"measure", measure}, {"about", about}, {"about_said", about_said}, {"said", said}, {"meaning_by", meaning_by}};
    if (!kind.empty()) j["kind"] = kind;
    if (count) j["count"] = count;
    if (!count_basis.empty()) j["count_basis"] = count_basis;
    if (!values_said.empty()) j["values_said"] = values_said;
    if (!values_si.empty()) j["values_si"] = values_si;
    if (!unit_said.empty()) j["unit_said"] = unit_said;
    if (unit_missing) j["unit_missing"] = true;
    if (!currency.empty()) { j["amount"] = amount; j["currency"] = currency; j["currency_said"] = currency_said; if (!currency_basis.empty()) j["currency_basis"] = currency_basis; }
    if (!bound.empty()) j["bound"] = bound;
    if (!direction.empty()) { j["direction"] = direction; j["bearing"] = bearing; }
    if (!side.empty()) j["side"] = side;
    if (!read_as.empty()) j["read_as"] = read_as;
    if (from_also) j["from_also"] = true;
    if (!written_out_of.empty()) j["written_out_of"] = written_out_of;
    return j;
  }
};

/** A part of the sentence that could not be read, with the numbers it held (none for a word with no number). */
struct Unread { std::string text; std::vector<double> values; };

/** How the person's words say two kinds of space stand to each other ("store beside kitchen"), or one kind to all the
 *  others ("separate toilet"): a stored relation of knowledge/relations.hpp, in its stored direction (checkpoint D,
 *  2026-10-30). `from` is empty for one said of one kind: then no space stands in `predicate` to `to`. */
struct Relation {
  std::string predicate, from, to;
  bool denied = false, shares_wall = false;
  std::string said, words;                     // the person's words, and the relation words among them
  std::string says;                            // the reply's line for it, from the vocabulary ({from}, {to}, {kind})
  std::string source, basis;                   // who gave the relation words' meaning, and their own words
  Json toJson() const {
    Json j{{"predicate", predicate}, {"to", to}, {"said", said}, {"words", words}, {"source", source}, {"basis", basis}};
    if (!from.empty()) j["from"] = from;
    if (denied) j["denied"] = true;
    if (shares_wall) j["shares_wall"] = true;
    return j;
  }
};

struct Brief {
  std::vector<Item> items;
  std::vector<Relation> relations;           // how the kinds of space named stand to each other (checkpoint D)
  place::PlaceRead place;                    // where it is built, when the words name a listed place (checkpoint E)
  std::vector<std::string> unknown_words;    // words NEXA has not learned yet
  std::vector<std::string> not_understood;   // what was said and could not be read, in plain words
  std::vector<Unread> unread;                // the same, with the numbers each held
  Json toJson() const {
    Json a = Json::array(); for (const auto& i : items) a.push_back(i.toJson());
    Json r = Json::array(); for (const auto& x : relations) r.push_back(x.toJson());
    Json j{{"items", a}, {"unknown_words", unknown_words}, {"not_understood", not_understood}};
    if (!relations.empty()) j["relations"] = r;
    if (!place.empty()) j["place"] = Json{{"name", place.name}, {"in", place.in}, {"said", place.said}, {"source", place.source}};
    return j;
  }
};

namespace detail {

struct Quantity {
  std::vector<double> said;                // two for an extent or a range
  bool extent = false, range = false;
  std::string unit_word; Unit unit; bool has_unit = false;
  std::string currency; bool currency_said = false;
  const Scale* scale = nullptr;
  std::string bound;
  std::size_t begin = 0, end = 0;          // tokens [begin, end)
  // a scale with no unit and no currency means what the vocabulary says it means alone ("30 lakh" is money); two numbers
  // joined ("17 x 95") are an extent, a length whose unit was not said, never a count
  std::string dimension() const {
    if (!currency.empty()) return "money";
    if (has_unit) return unit.dimension;
    if (scale && !scale->alone_dimension.empty()) return scale->alone_dimension;
    if (extent) return "length";
    return "count";
  }
};

/** Tokens of a lowered sentence. Words keep inner hyphens and a full stop between letters ("sq.ft"); a word followed by
 *  "+" and digits is one word ("g+1", a code to learn); digits and the letters after them are two tokens ("30lakh"),
 *  unless the letters are an ordinal suffix; a full stop between a word and a number does not end the sentence. */
inline std::vector<Token> tokens(const std::string& s, const Vocabulary& v, const LearnedWords& w) {
  std::vector<Token> out;
  auto startsAt = [&](std::size_t i, const std::string& p) { return s.compare(i, p.size(), p) == 0; };
  auto isUnitWord = [&](const std::string& word) { return v.units.count(word) > 0; };
  std::size_t i = 0;
  while (i < s.size()) {
    const unsigned char c = static_cast<unsigned char>(s[i]);
    if (std::isspace(c)) { ++i; continue; }
    if (std::isdigit(c)) {
      std::string digits; bool dot = false; std::size_t k = i;
      while (k < s.size()) {
        const char d = s[k];
        if (std::isdigit(static_cast<unsigned char>(d))) { digits += d; ++k; continue; }
        if (d == ',' && k + 1 < s.size() && std::isdigit(static_cast<unsigned char>(s[k + 1])) && !digits.empty()) { ++k; continue; }
        if (d == '.' && !dot && k + 1 < s.size() && std::isdigit(static_cast<unsigned char>(s[k + 1]))) { digits += d; dot = true; ++k; continue; }
        break;
      }
      Token t; t.kind = Token::Kind::Number; t.text = digits; t.value = std::atof(digits.c_str());
      std::size_t e = k; while (e < s.size() && std::isalpha(static_cast<unsigned char>(s[e]))) ++e;
      if (e > k && v.ordinal_suffixes.count(s.substr(k, e - k))) { t.ordinal = true; t.text += s.substr(k, e - k); k = e; }
      out.push_back(t); i = k; continue;
    }
    if (letter(c)) {
      bool symbolHere = false;
      for (const auto& y : v.symbols) if (static_cast<unsigned char>(y[0]) >= 0x80 && startsAt(i, y)) { symbolHere = true; break; }
      if (!symbolHere) {
        std::size_t k = i; std::string word;
        while (k < s.size()) {
          const unsigned char d = static_cast<unsigned char>(s[k]);
          bool own = letter(d);
          if (own && d >= 0x80) for (const auto& y : v.symbols) if (startsAt(k, y)) { own = false; break; }
          if (own) { word += static_cast<char>(d); ++k; continue; }
          if ((d == '-' || d == '\'' || d == '.') && k + 1 < s.size() && std::isalpha(static_cast<unsigned char>(s[k + 1])) && !word.empty()) { word += static_cast<char>(d); ++k; continue; }
          break;
        }
        // letters then digits: one word only when the whole is a unit's word ("m2") or a learned word; a code with "+"
        if (k < s.size() && std::isdigit(static_cast<unsigned char>(s[k]))) {
          std::size_t e = k; while (e < s.size() && std::isdigit(static_cast<unsigned char>(s[e]))) ++e;
          const std::string whole = word + s.substr(k, e - k);
          if (isUnitWord(whole) || w.knows(whole)) { word = whole; k = e; }
        } else if (k + 1 < s.size() && s[k] == '+' && std::isdigit(static_cast<unsigned char>(s[k + 1]))) {
          std::size_t e = k + 1; while (e < s.size() && std::isdigit(static_cast<unsigned char>(s[e]))) ++e;
          word += s.substr(k, e - k); k = e;
        }
        if (!word.empty()) { Token t; t.text = word; out.push_back(t); i = k; continue; }
      }
    }
    bool sym = false;
    for (const auto& y : v.symbols) if (startsAt(i, y)) { Token t; t.kind = Token::Kind::Symbol; t.text = y; out.push_back(t); i += y.size(); sym = true; break; }
    if (sym) continue;
    if (c == '.') {
      // not the end of a sentence between a word and a number ("approx. 30")
      std::size_t k = i + 1; while (k < s.size() && s[k] == ' ') ++k;
      const bool beforeNumber = k < s.size() && std::isdigit(static_cast<unsigned char>(s[k]));
      if (!(beforeNumber && !out.empty() && out.back().kind == Token::Kind::Word)) { Token t; t.kind = Token::Kind::Stop; t.text = "."; out.push_back(t); }
      ++i; continue;
    }
    if (c == ',' || c == ';' || c == ':' || c == '!' || c == '?' || c == '(' || c == ')') { Token t; t.kind = Token::Kind::Stop; t.text = std::string(1, static_cast<char>(c)); out.push_back(t); ++i; continue; }
    // a mark the vocabulary does not know ("+", "/", "#"): no word, and words on either side of it do not belong together
    // (the held-out exam, 2026-10-29: "G + 1" read the 1 as one storey of "g"; with the mark in between they are apart)
    { Token t; t.kind = Token::Kind::Stop; t.text = std::string(1, static_cast<char>(c)); out.push_back(t); }
    ++i;
  }
  return out;
}

}  // namespace detail

/** The numbers a text states: digits, and the number words the vocabulary knows ("two", "twenty five", "twenty-five"). */
inline std::vector<double> numbersIn(const std::string& text, const Vocabulary& v) {
  std::vector<double> out;
  const LearnedWords none;
  std::vector<std::string> words;
  for (const Token& x : detail::tokens(detail::lower(text), v, none)) {
    if (x.kind == Token::Kind::Number && !x.ordinal) { out.push_back(x.value); continue; }
    if (x.kind != Token::Kind::Word) { words.push_back(std::string()); continue; }
    std::string part; std::stringstream ss(x.text);
    while (std::getline(ss, part, '-')) words.push_back(part);
  }
  for (std::size_t i = 0; i < words.size(); ++i) {
    if (const auto tens = v.tens.find(words[i]); tens != v.tens.end()) {
      double x = tens->second;
      if (i + 1 < words.size() && v.ones.count(words[i + 1]) && v.ones.at(words[i + 1]) < 10.0) x += v.ones.at(words[++i]);
      out.push_back(x);
    } else if (const auto ones = v.ones.find(words[i]); ones != v.ones.end()) out.push_back(ones->second);
  }
  return out;
}

/** Read `sentence`: every quantity with its unit and what it is about; words that bound the thing without a number.
 *  `throughWrittenOut`: also what a word's written-out words say that bounds the thing (false when reading those words
 *  themselves, so they are read once). */
inline Brief read(const std::string& sentence, const Vocabulary& v, const LearnedWords& w, bool throughWrittenOut = true) {
  using detail::Quantity;
  using K = Token::Kind;
  Brief b;
  if (!v.loaded()) return b;
  std::vector<Token> t = detail::tokens(detail::lower(sentence), v, w);

  auto learned = [&](const std::string& word, std::string* as = nullptr) -> const WordMeaning* { return w.find(word, as); };
  auto roleOf = [&](const WordMeaning* m) -> const Role* { return m ? v.role(m->role) : nullptr; };
  auto unitAlias = [&](const std::string& word) -> std::optional<std::string> {
    const WordMeaning* m = learned(word); const Role* r = roleOf(m);
    if (r && r->alias_of_unit && !m->unit.empty() && m->unit != "none") return m->unit;
    return std::nullopt;
  };
  // a hyphenated word the vocabulary and the learned words do not know as a whole is its parts ("three-storey")
  {
    std::vector<Token> split;
    for (const auto& x : t) {
      const bool known = v.directions.count(x.text) || v.units.count(x.text) || w.knows(x.text) || v.ones.count(x.text) || v.tens.count(x.text);
      if (x.kind != K::Word || x.text.find('-') == std::string::npos || known) { split.push_back(x); continue; }
      std::string part; std::stringstream ss(x.text); bool first = true;
      while (std::getline(ss, part, '-')) if (!part.empty()) { Token y; y.text = part; y.joined = !first; first = false; split.push_back(y); }
    }
    t.swap(split);
  }
  // The vocabulary's relation words, found before anything else reads those words (checkpoint D, 2026-10-30): at each
  // place the longest phrase the vocabulary lists ("shares a wall with" before "with"). A phrase said between two kinds
  // of space is no word of its own for the rest of the reading; one said of one kind ("separate") stays in its phrase
  // ("2 separate toilets": the number still reaches its noun) and is never a word to learn.
  std::map<std::size_t, const RelationWords*> relationAt, relationOf;   // where a phrase starts; every word of one
  for (std::size_t i = 0; i < t.size();) {
    const RelationWords* found = nullptr;
    for (const auto& r : v.relations) {
      if (i + r.words.size() > t.size()) continue;
      bool all = true;
      for (std::size_t n = 0; n < r.words.size() && all; ++n) all = t[i + n].kind == K::Word && t[i + n].text == r.words[n];
      if (all) { found = &r; break; }   // the longest first: the vocabulary keeps them in that order
    }
    if (!found) { ++i; continue; }
    relationAt[i] = found;
    for (std::size_t n = 0; n < found->words.size(); ++n) relationOf[i + n] = found;
    i += found->words.size();
  }
  // where it is built, by the names of the places NEXA's data lists (checkpoint E): the place's words are read as the place,
  // never as words of their own to learn
  std::set<std::size_t> placeWords;
  b.place = place::placeIn(sentence, v.places);
  if (!b.place.empty()) {
    std::vector<std::string> name; { std::stringstream ss(detail::lower(b.place.name)); for (std::string x; ss >> x;) name.push_back(x); }
    for (std::size_t i = 0; i + name.size() <= t.size(); ++i) {
      bool all = !name.empty();
      for (std::size_t n = 0; n < name.size() && all; ++n) all = t[i + n].kind == K::Word && t[i + n].text == name[n];
      if (all) { for (std::size_t n = 0; n < name.size(); ++n) placeWords.insert(i + n); break; }
    }
  }
  // the later words of a name of several words that a meaning gives its kind ("store room", a document's other name for
  // the store): one name, read whole at its first word, never words of their own
  std::set<std::size_t> nameRest;
  for (std::size_t k = 0; k < t.size(); ++k) {
    if (t[k].kind != K::Word || relationOf.count(k)) continue;
    const WordMeaning* m = learned(t[k].text); const Role* r = roleOf(m);
    if (!m || !r || !r->has_kinds || r->design_reads_it_as.empty()) continue;
    for (const auto& name : m->same_as) {
      std::vector<std::string> parts; { std::stringstream ss(name); for (std::string p; ss >> p;) parts.push_back(p); }
      if (parts.size() < 2 || k + parts.size() > t.size() || detail::singular(parts.front()) != detail::singular(t[k].text)) continue;
      bool all = true;
      for (std::size_t n = 1; n < parts.size() && all; ++n) all = t[k + n].kind == K::Word && detail::singular(t[k + n].text) == detail::singular(parts[n]);
      if (all) for (std::size_t n = 1; n < parts.size(); ++n) nameRest.insert(k + n);
    }
  }
  auto isWord = [&](std::size_t i, const std::set<std::string>& set) { return i < t.size() && t[i].kind == K::Word && set.count(t[i].text) > 0; };
  auto isNumberWord = [&](std::size_t i) { return i < t.size() && t[i].kind == K::Word && (v.ones.count(t[i].text) || v.tens.count(t[i].text)); };
  auto isScale = [&](std::size_t i) -> const Scale* {
    if (i >= t.size() || t[i].kind != K::Word) return nullptr;
    if (const auto it = v.scales.find(t[i].text); it != v.scales.end()) return &it->second;
    if (const auto a = unitAlias(t[i].text)) if (const auto it = v.scales_by_id.find(*a); it != v.scales_by_id.end()) return &it->second;
    return nullptr;
  };
  // the longest unit at i: its words, its unit, how many tokens
  auto unitAt = [&](std::size_t i, Unit& u, std::string& said) -> std::size_t {
    for (std::size_t n = std::min(v.longest_unit, t.size() - std::min(i, t.size())); n >= 1; --n) {
      std::string phrase;
      bool ok = true;
      for (std::size_t k = i; k < i + n; ++k) { if (t[k].kind == K::Number || t[k].kind == K::Stop) { ok = false; break; } phrase += (k > i ? " " : "") + t[k].text; }
      if (!ok) continue;
      if (const auto it = v.units.find(phrase); it != v.units.end()) { u = it->second; said = phrase; return n; }
      if (n == 1) if (const auto a = unitAlias(phrase)) if (const auto it = v.units_by_id.find(*a); it != v.units_by_id.end()) { u = it->second; said = phrase; return 1; }
    }
    return 0;
  };
  auto isContent = [&](std::size_t i) {
    if (i >= t.size() || t[i].kind != K::Word) return false;
    if (nameRest.count(i) || placeWords.count(i)) return false;
    if (const auto r = relationOf.find(i); r != relationOf.end() && r->second->between) return false;
    const std::string& x = t[i].text;
    if (v.function_words.count(x) || v.ones.count(x) || v.tens.count(x) || v.scales.count(x) || v.sides.count(x) || v.directions.count(x)
        || v.bounds.count(x) || v.extent_joins.count(x) || v.range_joins.count(x) || v.of_words.count(x) || v.and_words.count(x)) return false;
    Unit u; std::string said; if (unitAt(i, u, said)) return false;
    if (isScale(i)) return false;
    return true;
  };

  // ---- quantities
  std::vector<Quantity> qs;
  auto numberAt = [&](std::size_t i, double& value) -> std::size_t {
    if (i < t.size() && t[i].kind == K::Number && !t[i].ordinal) { value = t[i].value; return 1; }
    if (isNumberWord(i)) {
      std::size_t n = 0; value = 0;
      if (v.tens.count(t[i].text)) { value = v.tens.at(t[i].text); n = 1; if (i + 1 < t.size() && v.ones.count(t[i + 1].text) && v.ones.at(t[i + 1].text) < 10.0) { value += v.ones.at(t[i + 1].text); n = 2; } }
      else { value = v.ones.at(t[i].text); n = 1; }
      return n;
    }
    return 0;
  };
  // the hundreds place: the smallest scale the vocabulary lists, so "one hundred twenty five" is one number
  double hundreds = 0.0;
  for (const auto& entry : v.scales_by_id) { const Scale& s = entry.second; if (s.factor > 1.0 && (hundreds <= 0.0 || s.factor < hundreds)) hundreds = s.factor; }
  auto isHundreds = [&](std::size_t i) { const Scale* s = isScale(i); return s != nullptr && hundreds > 0.0 && s->factor == hundreds; };
  // a part of a number: digits, or number words below a hundred with their hundreds ("five hundred and twenty")
  auto partAt = [&](std::size_t i, double& value, bool& inWords) -> std::size_t {
    inWords = false;
    const std::size_t n = numberAt(i, value);
    if (!n || t[i].kind == K::Number) return n;   // digits: a scale after them belongs to the group
    inWords = true;
    if (!isHundreds(i + n)) return n;
    value *= hundreds;
    std::size_t k = i + n + 1;
    if (isWord(k, v.and_words) && isNumberWord(k + 1)) ++k;   // "one hundred and twenty"
    double rest = 0;
    const std::size_t m = isNumberWord(k) ? numberAt(k, rest) : 0;
    if (m && rest < hundreds) { value += rest; return k + m - i; }
    return n + 1;
  };
  for (std::size_t i = 0; i < t.size();) {
    Quantity q; q.begin = i;
    std::size_t j = i;
    Unit cur; std::string curSaid;
    if (const std::size_t n = unitAt(j, cur, curSaid); n && cur.dimension == "money") {
      double probe = 0; if (numberAt(j + n, probe)) { q.currency = cur.currency; q.currency_said = true; q.unit_word = curSaid; j += n; }
    }
    double value = 0; bool inWords = false;
    std::size_t n = partAt(j, value, inWords);
    if (!n) { ++i; continue; }
    j += n;
    double factor = 1.0;
    while (const Scale* s = isScale(j)) { factor *= s->factor; q.scale = s; ++j; }
    double total = value * factor;
    // The rest of the same number (2026-10-29, the review of the brief's account: "one lakh thirty thousand" was read as
    // two numbers, 100,000 and 30,000). A whole number is groups, each a part times its scales, every group's scale
    // smaller than the one before ("1 lakh 30 thousand", "2 crore 50 lakh"); after them, the hundreds and below in words
    // ("two thousand five hundred", "5 hundred twenty five"). Digits with no scale of their own after a scale stay apart
    // ("1 lakh 30"), and so does a number word after a larger scale ("30 lakh two floors"): either reading is a guess.
    for (double order = factor; order > 1.0;) {
      double groupPart = 0; bool groupInWords = false;
      const std::size_t groupLength = partAt(j, groupPart, groupInWords);
      if (!groupLength) break;
      std::size_t groupEnd = j + groupLength; double groupScale = 1.0; const Scale* groupLast = nullptr;
      while (const Scale* s = isScale(groupEnd)) { groupScale *= s->factor; groupLast = s; ++groupEnd; }
      const double groupValue = groupPart * groupScale;
      const bool smallerScale = groupScale > 1.0 && groupScale < order && groupValue < order;
      const bool hundredsInWords = !(groupScale > 1.0) && groupInWords && groupValue < order && (groupPart >= hundreds || order == hundreds);
      if (!smallerScale && !hundredsInWords) break;
      total += groupValue; j = groupEnd; order = groupScale;
      // a sum in lakh or crore keeps the scale that says what it means alone (money), whichever group carried it
      if (groupLast && !groupLast->alone_dimension.empty() && (!q.scale || q.scale->alone_dimension.empty())) q.scale = groupLast;
    }
    q.said.push_back(total);
    auto unitAfter = [&](std::size_t& at) {
      Unit u; std::string said;
      if (const std::size_t m = unitAt(at, u, said)) {
        if (u.dimension == "money") { if (q.currency.empty()) { q.currency = u.currency; q.currency_said = true; q.unit_word = said; } }
        else if (!q.has_unit) { q.unit = u; q.has_unit = true; q.unit_word = said; }
        at += m; return true;
      }
      return false;
    };
    unitAfter(j);
    // an extent: a number, a join, a number ("60 by 30 feet", "60ft x 30ft")
    if (j < t.size() && (isWord(j, v.extent_joins) || (t[j].kind == K::Symbol && v.extent_joins.count(t[j].text)))) {
      double second = 0;
      if (const std::size_t m = numberAt(j + 1, second)) { q.said.push_back(second * factor); q.extent = true; j += 1 + m; unitAfter(j); }
    } else if (j < t.size() && (isWord(j, v.range_joins) || (t[j].kind == K::Symbol && v.range_joins.count(t[j].text)))) {
      double high = 0;
      if (const std::size_t m = numberAt(j + 1, high)) {
        j += 1 + m; double f2 = 1.0; const Scale* s2 = nullptr; while (const Scale* s = isScale(j)) { f2 *= s->factor; s2 = s; ++j; }
        if (s2 && !q.scale) { q.scale = s2; factor = f2; q.said[0] = value * factor; }
        q.said.push_back(high * (s2 ? f2 : factor)); q.range = true; unitAfter(j);
      }
    }
    // a bound said just before ("within 30 lakh", "max Rs 30 lakh")
    if (q.begin > 0 && t[q.begin - 1].kind == K::Word && v.bounds.count(t[q.begin - 1].text)) q.bound = v.bounds.at(t[q.begin - 1].text);
    q.end = j;
    qs.push_back(q);
    i = j;
  }

  // ---- what each quantity is about
  std::set<std::size_t> heads;   // tokens used as what a quantity is about
  auto clauseEdge = [&](std::size_t k) { return t[k].kind == K::Stop || isWord(k, v.and_words) || (t[k].kind == K::Symbol && v.and_words.count(t[k].text)); };
  // a word that names one measure (length, breadth, area) and is directly followed by a number is that number's
  // ("ground plus 3 length 44": "length" is 44's); a size word of no measure ("total") stays with the number before it
  auto namesAMeasure = [&](std::size_t k) {
    const WordMeaning* m = learned(t[k].text); const Role* r = roleOf(m);
    return r && r->names_a_size && m && !m->measure.empty() && m->measure != "none";
  };
  // ... unless the word stands right after a quantity that is complete on its own - one with a unit, a scale or a
  // currency ("96 lakh total one bedroom": "total" is the sum's, "one" is the bedroom's; "3 length 44": 3 is bare)
  auto complete = [](const Quantity& q) { return q.has_unit || q.scale != nullptr || !q.currency.empty(); };
  auto ownsTheNumberAfter = [&](std::size_t k, const Quantity& q) {
    double next = 0;
    return k + 1 < t.size() && numberAt(k + 1, next) && namesAMeasure(k) && !(k == q.end && complete(q));
  };
  auto groupRight = [&](const Quantity& q) {
    std::vector<std::size_t> g;
    // a number written onto a word with a hyphen counts that word, not the head of the phrase ("two-storey family home")
    if (q.end < t.size() && t[q.end].joined && isContent(q.end)) { g.push_back(q.end); return g; }
    for (std::size_t k = q.end; k < t.size() && !clauseEdge(k); ++k) {
      if (!isContent(k) || ownsTheNumberAfter(k, q)) break;
      g.push_back(k);
    }
    return g;
  };
  // "family of 4", "plot of 1200 sq ft", "length 44": the word before the number owns it, before anything after it does.
  // 0: nothing before it owns it; 1: "of" stands before it (the words before "of" are its); 2: the one word naming a
  // measure before it is its, and no other (`at`)
  auto boundToTheLeft = [&](const Quantity& q, std::size_t& at) -> int {
    std::size_t k = q.begin;
    if (k > 0 && t[k - 1].kind == K::Word && v.bounds.count(t[k - 1].text)) --k;
    if (k > 0 && isWord(k - 1, v.of_words)) return 1;
    // a word naming one measure before the number, unless a number before it already read that word
    if (k > 0 && isContent(k - 1) && !heads.count(k - 1) && namesAMeasure(k - 1)) { at = k - 1; return 2; }
    return 0;
  };
  // the words before the number, back to the clause's edge or to a word another number already read ("two floor
  // length 99": "floor" is two's, so 99 reaches "length" only)
  auto groupLeft = [&](const Quantity& q) {
    std::vector<std::size_t> g;
    std::size_t k = q.begin;
    if (k > 0 && t[k - 1].kind == K::Word && v.bounds.count(t[k - 1].text)) --k;
    if (k > 0 && isWord(k - 1, v.of_words)) --k;
    while (k > 0 && isContent(k - 1) && !clauseEdge(k - 1) && !heads.count(k - 1)) { --k; g.insert(g.begin(), k); }
    return g;
  };
  auto words = [&](const std::vector<std::size_t>& g) { std::string s; for (auto k : g) s += (s.empty() ? "" : " ") + t[k].text; return s; };
  auto spanText = [&](std::size_t from, std::size_t to) { std::string s; for (std::size_t k = from; k < to && k < t.size(); ++k) s += (s.empty() ? "" : " ") + t[k].text; return s; };
  auto unknown = [&](const std::string& word) { if (std::find(b.unknown_words.begin(), b.unknown_words.end(), word) == b.unknown_words.end()) b.unknown_words.push_back(word); };
  auto saidOnce = [&](const std::string& s, const std::vector<double>& values = {}) {
    if (std::find(b.not_understood.begin(), b.not_understood.end(), s) != b.not_understood.end()) return;
    b.not_understood.push_back(s); b.unread.push_back({s, values});
  };

  for (const Quantity& q : qs) {
    const std::string dim = q.dimension();
    std::size_t ownerAt = 0;
    const int bound = boundToTheLeft(q, ownerAt);
    std::vector<std::size_t> g; bool rightSide = false;
    (void)ownerAt;   // the measure word is the last of the left group ("land measuring 32 by 25": the land's, measured)
    if (bound != 0) g = groupLeft(q);
    else { g = groupRight(q); rightSide = !g.empty(); if (g.empty()) g = groupLeft(q); }
    if (g.empty() && bound != 0) { g = groupRight(q); rightSide = !g.empty(); }
    // what the words of the group mean: the word nearest the number that can take it is what it is about (a number
    // names the noun after it, "one bedroom ground plus 2" is one bedroom; a noun before a number is the nearest one,
    // "house plot size 57 x 99" is the plot's), and the words beyond that one belong to what comes next
    std::vector<std::size_t> nearestFirst = g;
    if (!rightSide) std::reverse(nearestFirst.begin(), nearestFirst.end());
    const WordMeaning* chosen = nullptr; std::size_t chosenAt = 0; std::string chosenAs;
    const WordMeaning* size = nullptr; std::size_t sizeAt = 0;
    bool anyUnknown = false;
    std::size_t used = g.size();
    // a sum whose only meaning so far is its scale's alone meaning (lakh, crore: money), with no currency and no unit
    const bool scaleAlone = q.currency.empty() && !q.has_unit && q.scale && !q.scale->alone_dimension.empty() && dim == q.scale->alone_dimension;
    // what keeps such a sum money, besides a bound before it: a word for money just before it ("budget 45 lakh family of
    // four"); and a counting word that owns a number of its own after "of" ("family of four") is not what the sum counts.
    // Both found by the held-out exam's totals after the first form of the rule (2026-10-29, 23:05): one brief lost its
    // money and its family that way.
    const bool moneyJustBefore = q.begin > 0 && t[q.begin - 1].kind == K::Word && [&] { const Role* before = roleOf(learned(t[q.begin - 1].text)); return before && before->takesDimension("money"); }();
    auto ownsANumberAfterOf = [&](std::size_t k) { double owned = 0; return k + 2 < t.size() && isWord(k + 1, v.of_words) && numberAt(k + 2, owned) > 0; };
    std::optional<std::size_t> ambiguousAt;
    for (std::size_t idx = 0; idx < nearestFirst.size(); ++idx) {
      const std::size_t k = nearestFirst[idx];
      std::string as; const WordMeaning* m = learned(t[k].text, &as); const Role* r = roleOf(m);
      if (!m && relationOf.count(k)) continue;   // a relation word said of the kind after it ("2 separate toilets"), read below
      if (!m) { unknown(t[k].text); anyUnknown = true; continue; }
      if (!r || r->ignored) continue;
      if (r->names_a_size) { if (!size && dim != "money") { size = m; sizeAt = k; } continue; }   // a sum of money has no length or area
      // Such a sum named right after by a word that counts things and takes no money ("30 lakh residents"): an amount of
      // money, or that many of them? Said, never guessed (the review of 2026-10-29: it was read as INR 3,000,000 because
      // the scale's money meaning was given before the noun was looked at). A bound before it ("under 30l duplex") or a
      // word for money owning it ("budget 30 lakh") keeps it money, as the vocabulary's alone meaning says.
      if (scaleAlone && rightSide && q.bound.empty() && !moneyJustBefore && !ownsANumberAfterOf(k) && !r->takesDimension(dim) && r->takesDimension("count")) { ambiguousAt = k; break; }
      const bool fits = r->takesDimension(dim) || (dim == "count" && r->takesDimension("money"));
      if (fits) { chosen = m; chosenAt = k; chosenAs = as; used = idx + 1; break; }
    }
    if (ambiguousAt) {
      heads.insert(*ambiguousAt);
      saidOnce("\"" + spanText(q.begin, *ambiguousAt + 1) + "\": " + v.word("money_or_count"), q.said);
      continue;
    }
    if (chosen) { if (rightSide) g.resize(used); else g.erase(g.begin(), g.end() - static_cast<std::ptrdiff_t>(used)); }
    // every word read with this number is used once ("2 member family": not "member" again); a word the number cannot
    // take is not its ("95 lac land measuring 16 by 10": the land is the 16 by 10's), but a size word qualifying the
    // number stays with it ("96 lakh total")
    for (const std::size_t k : g) {
      if (chosen) { heads.insert(k); continue; }
      const Role* r = roleOf(learned(t[k].text));
      if (r && r->names_a_size) heads.insert(k);
    }
    const std::size_t from = rightSide ? q.begin : (g.empty() ? q.begin : g.front()), to = rightSide ? g.back() + 1 : q.end;
    Item it; it.said = spanText(from, to);
    const Role* role = roleOf(chosen);
    if (!role && size) role = roleOf(size);
    if (!role && !anyUnknown) {
      // nothing said that can take this number (no word, or only words that cannot): what the number alone means -
      // money by its currency, or by what its scale alone means (said as an assumption) - when one role alone takes it
      std::string d = dim, cur = q.currency, basis;
      if (cur.empty() && !q.has_unit && q.scale && !q.scale->alone_currency.empty()) { cur = q.scale->alone_currency; basis = q.scale->alone_basis; }
      const Role* only = nullptr; int n = 0;
      for (const auto& r : v.roles) if (r.takesDimension(d) && !r.names_a_size && !r.is_the_thing) { only = &r; ++n; }
      if (n == 1 && !cur.empty()) {
        it.role = only->id; it.about_said = false; it.meaning_by = "vocabulary";
        it.measure = "amount"; it.amount = q.said[0]; it.currency = cur; it.currency_said = q.currency_said; it.currency_basis = basis; it.bound = q.bound;
        b.items.push_back(it);
      } else saidOnce("\"" + it.said + "\": " + v.word(g.empty() ? "nothing_about" : "not_that"), q.said);
      continue;
    }
    if (!role) {
      saidOnce("\"" + it.said + "\": " + v.word("not_learned"), q.said);
      continue;
    }
    it.role = role->id;
    it.meaning_by = chosen ? chosen->by : size->by;
    if (!chosenAs.empty()) it.read_as = chosenAs;
    it.about = chosen ? t[chosenAt].text : (g.size() > 1 ? words(g) : std::string());
    it.about_said = chosen != nullptr;
    if (chosen) heads.insert(chosenAt);
    if (size) heads.insert(sizeAt);
    it.bound = q.bound;
    const std::string d = (dim == "count" && role->takesDimension("money") && !role->takesDimension("count")) ? std::string("money") : dim;
    if (d == "money") {
      it.measure = "amount"; it.amount = q.said[0]; it.currency = q.currency; it.currency_said = q.currency_said;
      if (it.currency.empty() && q.scale && !q.scale->alone_currency.empty()) { it.currency = q.scale->alone_currency; it.currency_basis = q.scale->alone_basis; }
    } else if (d == "count" && !role->names_a_size) {
      // a count is the whole number the person said: one that is not whole ("4.4 people") or that no count can hold is said
      // as not understood, never rounded into another number (the review of 2026-10-29: "4.4 people" became 4)
      const double statedCount = q.said[0];
      if (std::fabs(statedCount - std::round(statedCount)) > 1e-9 || statedCount < 0.0 || statedCount > static_cast<double>(std::numeric_limits<int>::max())) {
        saidOnce("\"" + it.said + "\": " + v.word("not_whole"), q.said);
        continue;
      }
      it.measure = "count"; it.count = static_cast<int>(std::llround(statedCount));
      // the kind of the word it was read as, when it was read as another ("bedrom": a bedroom, never a "bedrom")
      if (role->has_kinds) it.kind = chosen && !chosen->kind.empty() ? chosen->kind : detail::singular(chosenAs.empty() ? t[chosenAt].text : chosenAs);
    } else {
      it.values_said = q.said;
      it.measure = q.extent ? "extent" : (size && !size->measure.empty() && size->measure != "none" ? size->measure : (q.has_unit && q.unit.dimension == "area" ? "area" : "length"));
      if (q.has_unit) { it.unit_said = q.unit_word; for (double x : q.said) it.values_si.push_back(x * q.unit.factor); }
      else it.unit_missing = true;
    }
    b.items.push_back(it);
    // a word that names more than one kind brings one of each of the others ("also")
    if (chosen && role->has_kinds) for (const auto& a : chosen->also) {
      Item x; x.role = role->id; x.measure = "count"; x.count = 1; x.kind = a; x.about = t[chosenAt].text; x.from_also = true; x.meaning_by = chosen->by; x.said = it.said;
      b.items.push_back(x);
    }
  }

  // ---- words with no number that still bound the thing: which way it faces, a road beside it, a count the word itself says
  auto clauseOf = [&](std::size_t k, std::size_t& from, std::size_t& to) {
    from = k; while (from > 0 && t[from - 1].kind != K::Stop) --from;
    to = k; while (to < t.size() && t[to].kind != K::Stop) ++to;
  };
  // two words are joined when function words alone stand between them ("road on the left"); a word of its own in
  // between - a content word, a number, a side, a direction ("the street one floor front", "on back front towards
  // east") - makes them two phrases
  auto linkedBetween = [&](std::size_t a, std::size_t c) {
    const std::size_t lo = std::min(a, c) + 1, hi = std::max(a, c);
    for (std::size_t y = lo; y < hi; ++y) {
      if (t[y].kind != K::Word || isContent(y) || isNumberWord(y)) return false;
      if (v.sides.count(t[y].text) || v.directions.count(t[y].text)) return false;
    }
    return true;
  };
  // in this order, so a compass word that says which way the thing faces is never also taken as the side of a road:
  // first the words that take a compass direction, then the sides joined to the directions left ("front towards
  // south"), then the words that take a side, then the counts words say themselves
  std::set<std::size_t> directionsUsed, oriented, countedBySelf;
  enum class Pass { Direction, Side, Count };
  auto wordsPass = [&](Pass pass) {
  for (std::size_t k = 0; k < t.size(); ++k) {
    if (!isContent(k) || heads.count(k)) continue;
    std::string as; const WordMeaning* m = learned(t[k].text, &as); const Role* r = roleOf(m);
    if (!m && relationOf.count(k)) continue;   // a relation word, read with the kinds of space below
    if (!m) { unknown(t[k].text); continue; }
    if (!r || r->ignored) continue;
    std::size_t from = 0, to = 0; clauseOf(k, from, to);
    const bool takesDirection = r->takes == "direction", takesSide = r->takes == "side";
    if ((pass == Pass::Direction && takesDirection) || (pass == Pass::Side && takesSide)) {
      bool merged = false;
      for (const auto& prior : b.items) if (prior.role == r->id && prior.said == spanText(from, to)) merged = true;
      if (merged) continue;
      Item it; it.role = r->id; it.about = t[k].text; it.meaning_by = m->by; it.read_as = as; it.said = spanText(from, to);
      auto linked = [&](std::size_t x) { return linkedBetween(k, x); };
      std::size_t best = t.size(); std::size_t bestGap = t.size();
      for (std::size_t x = from; x < to; ++x) {
        if (directionsUsed.count(x) || oriented.count(x) || !linked(x)) continue;
        const bool fitsDir = v.directions.count(t[x].text) > 0, fitsSide = v.sides.count(t[x].text) > 0;
        if (!(fitsDir || (takesSide && fitsSide))) continue;
        const std::size_t gap = x > k ? x - k : k - x;
        if (gap < bestGap) { bestGap = gap; best = x; }
      }
      if (takesDirection) {
        it.measure = "direction";
        if (best == t.size()) { saidOnce("\"" + t[k].text + "\": " + v.word("no_direction")); continue; }
        it.direction = t[best].text; it.bearing = v.directions.at(t[best].text); directionsUsed.insert(best);
      } else {
        it.measure = "side";
        if (best != t.size()) { it.side = v.sides.count(t[best].text) ? v.sides.at(t[best].text) : t[best].text; directionsUsed.insert(best); }   // empty: not said
      }
      b.items.push_back(it);
      continue;
    }
    if (pass == Pass::Count && m->count > 0 && r->takesDimension("count") && !r->names_a_size) {
      Item it; it.role = r->id; it.measure = "count"; it.count = m->count; it.about = t[k].text; it.meaning_by = m->by; it.read_as = as; it.said = t[k].text;
      if (r->has_kinds) it.kind = !m->kind.empty() ? m->kind : detail::singular(t[k].text);
      b.items.push_back(it); countedBySelf.insert(k);
    } else if (pass == Pass::Count && m->count == 0 && r->takesDimension("count") && !r->names_a_size
               && std::any_of(t[k].text.begin(), t[k].text.end(), [](unsigned char c) { return std::isdigit(c); })) {
      // a word with a number written in it ("g+2") whose learned meaning says no count: a number the person wrote, not read
      saidOnce("\"" + t[k].text + "\": " + v.word("no_count"));
    } else if (pass == Pass::Count && m->count == 0 && r->takesDimension("count") && !r->names_a_size && !numbersIn(m->written_out, v).empty()) {
      // a word whose meaning, in the model's own written-out words, holds a number ("duplex", written out "two unit
      // dwelling") but which was learned with no count: how many it means is not known, and that is said (the held-out
      // exam, 2026-10-29: such words were read as nothing and nothing was said). The number is never taken from those
      // words: "g+3" is written out "ground three" and means four storeys
      saidOnce("\"" + t[k].text + "\": " + v.word("no_count_meant"));
    }
  }
  };
  wordsPass(Pass::Direction);
  // a side joined to a compass direction no facing word took ("front towards south", "back to the west") says which
  // way that side looks, never where a road is; the side the thing faces with (the sides list's entrance) joined to a
  // direction is the way it faces
  {
    const Role* facingRole = nullptr; for (const auto& r : v.roles) if (r.takes == "direction") facingRole = &r;
    for (std::size_t s = 0; s < t.size(); ++s) {
      if (t[s].kind != K::Word || !v.sides.count(t[s].text)) continue;
      std::size_t from = 0, to = 0; clauseOf(s, from, to);
      std::size_t best = t.size(), bestGap = t.size();
      for (std::size_t x = from; x < to; ++x) {
        if (x == s || !v.directions.count(t[x].text) || directionsUsed.count(x) || !linkedBetween(s, x)) continue;
        const std::size_t gap = x > s ? x - s : s - x;
        if (gap < bestGap) { bestGap = gap; best = x; }
      }
      if (best == t.size()) continue;
      oriented.insert(s); oriented.insert(best);
      if (facingRole && !v.entrance_side.empty() && v.sides.at(t[s].text) == v.entrance_side) {
        Item it; it.role = facingRole->id; it.measure = "direction"; it.about = t[s].text; it.meaning_by = "vocabulary"; it.said = spanText(from, to);
        it.direction = t[best].text; it.bearing = v.directions.at(t[best].text);
        b.items.push_back(it); directionsUsed.insert(best);
      }
    }
  }
  wordsPass(Pass::Side);
  wordsPass(Pass::Count);

  // ---- the architectural language a word names (2026-11-05, the owner's references): a role that takes a style, read
  //      from the word's learned meaning ("modern": the style id "modern"), once a sentence; its words are the clause
  for (std::size_t k = 0; k < t.size(); ++k) {
    if (!isContent(k) || heads.count(k)) continue;
    std::string as; const WordMeaning* m = learned(t[k].text, &as); const Role* r = roleOf(m);
    if (!m || !r || r->ignored || r->takes != "style") continue;
    if (std::any_of(b.items.begin(), b.items.end(), [&](const Item& x) { return x.role == r->id; })) continue;
    std::size_t from = 0, to = 0; clauseOf(k, from, to);
    Item it; it.role = r->id; it.measure = "style"; it.kind = !m->kind.empty() ? m->kind : t[k].text; it.about = t[k].text;
    it.meaning_by = m->by; it.read_as = as; it.said = spanText(from, to);
    b.items.push_back(it);
  }

  // ---- kinds of space named with no number, and how the brief says they stand to each other (checkpoint D of the owner's
  // ruling of 2026-10-30, 20:30: "separate toilet" and "store beside kitchen" were not read at all). A kind named in the
  // singular with no number is one of it, and the reply says why; in the plural with no number, how many is said as not
  // understood, never guessed. A kind already counted is the same one named again ("store beside kitchen" after "1
  // kitchen"), never one more. Between two kinds of one clause, the vocabulary's relation words say how they stand, typed
  // as the stored relation they mean; another word of its own there is said as not understood, and so is a relation word
  // whose clause names a kind of space but gives it no other to stand to, or no kind to be said of.
  {
    struct Named { std::size_t at = 0, end = 0; std::string kind; };
    std::vector<Named> named;
    std::set<std::string> counted;   // kinds a number, a word's own count or a word that brings others already counted
    for (const auto& it : b.items) { const Role* r = v.role(it.role); if (r && r->has_kinds && !it.kind.empty()) counted.insert(it.kind); }
    for (std::size_t k = 0; k < t.size(); ++k) {
      if (!isContent(k) || relationOf.count(k)) continue;
      std::string as; const WordMeaning* m = learned(t[k].text, &as); const Role* r = roleOf(m);
      // kinds of space only: the roles whose kinds the design reads as regions (data); a part named in passing is not one
      if (!m || !r || r->ignored || !r->has_kinds || r->design_reads_it_as.empty()) continue;
      Named n; n.at = k; n.end = k + 1; while (nameRest.count(n.end)) ++n.end;
      n.kind = !m->kind.empty() ? m->kind : detail::singular(as.empty() ? t[k].text : as);
      named.push_back(n);
      if (heads.count(k) || countedBySelf.count(k) || counted.count(n.kind)) continue;
      std::size_t from = 0, to = 0; clauseOf(k, from, to);
      counted.insert(n.kind);
      if (detail::singular(t[k].text) != t[k].text) { saidOnce("\"" + spanText(from, to) + "\": " + v.word("how_many_not_said")); continue; }
      Item it; it.role = r->id; it.measure = "count"; it.count = 1; it.kind = n.kind; it.about = t[k].text; it.meaning_by = m->by; it.read_as = as;
      it.said = spanText(from, to); it.count_basis = v.word("named_once");
      b.items.push_back(it);
      for (const auto& a : m->also) {   // a word that brings others with it: one of each, as with a number
        if (!counted.insert(a).second) continue;
        Item x; x.role = r->id; x.measure = "count"; x.count = 1; x.kind = a; x.about = t[k].text; x.from_also = true; x.meaning_by = m->by; x.said = it.said;
        b.items.push_back(x);
      }
    }
    auto sameClause = [&](std::size_t a, std::size_t c) { for (std::size_t y = std::min(a, c); y < std::max(a, c); ++y) if (clauseEdge(y)) return false; return true; };
    auto phraseOf = [&](std::size_t at) { return spanText(at, at + relationAt.at(at)->words.size()); };
    auto sourceOf = [&](const RelationWords& r) { const auto s = v.source_titles.find(r.source); return s == v.source_titles.end() || s->second.empty() ? r.source : s->second; };
    std::set<std::size_t> used;   // relation phrases read with two kinds or one
    // between two kinds named one after the other in one clause: the relation words there, and nothing else of its own
    for (std::size_t n = 0; n + 1 < named.size(); ++n) {
      const Named& a = named[n]; const Named& c = named[n + 1];
      if (!sameClause(a.at, c.at)) continue;
      std::size_t at = t.size(); bool other = false, number = false, twice = false;
      for (std::size_t y = a.end; y < c.at; ++y) {
        if (const auto r = relationAt.find(y); r != relationAt.end() && r->second->between) { if (at != t.size()) twice = true; at = y; y += r->second->words.size() - 1; continue; }
        if (relationOf.count(y)) continue;                                   // said of the kind after it: read below
        if (t[y].kind == K::Number || isNumberWord(y)) { number = true; continue; }
        if (isContent(y)) other = true;
      }
      if (number) continue;   // a number between ("2 bedrooms 1 toilet"): two asks, not one said of the other
      if (at == t.size() && !other) continue;   // nothing between but grammar ("a kitchen with a store"): nothing said of them
      if (at == t.size() || other || twice) { saidOnce("\"" + spanText(a.at, c.end) + "\": " + v.word("not_a_relation")); if (at != t.size()) used.insert(at); continue; }
      const RelationWords& r = *relationAt.at(at);
      Relation x; x.predicate = r.means; x.from = a.kind; x.to = c.kind; if (r.swap) std::swap(x.from, x.to);
      x.shares_wall = r.shares_wall; x.said = spanText(a.at, c.end); x.words = phraseOf(at); x.says = r.says; x.source = sourceOf(r); x.basis = r.basis;
      b.relations.push_back(x); used.insert(at);
    }
    // said of one kind ("separate toilet"): the kind after it in its clause, or else the one before it, with only grammar
    // words or a number between
    auto onlyGrammarBetween = [&](std::size_t lo, std::size_t hi) {
      for (std::size_t y = lo; y < hi; ++y) if (isContent(y) || relationOf.count(y)) return false;
      return true;
    };
    for (const auto& [at, r] : relationAt) {
      if (r->between || used.count(at)) continue;
      const std::size_t after = at + r->words.size();
      const Named* of = nullptr;
      for (const auto& n : named) if (n.at >= after && sameClause(at, n.at) && onlyGrammarBetween(after, n.at)) { of = &n; break; }
      if (!of) for (auto n = named.rbegin(); n != named.rend(); ++n) if (n->end <= at && sameClause(n->at, at) && onlyGrammarBetween(n->end, at)) { of = &*n; break; }
      if (!of) { std::size_t from = 0, to = 0; clauseOf(at, from, to); saidOnce("\"" + spanText(from, to) + "\": " + v.word("no_kind")); continue; }
      Relation x; x.predicate = r->denies; x.to = of->kind; x.denied = true; x.said = spanText(std::min(at, of->at), std::max(after, of->end));
      x.words = phraseOf(at); x.says = r->says; x.source = sourceOf(*r); x.basis = r->basis;
      b.relations.push_back(x); used.insert(at);
    }
    // a relation word between nothing: said when its clause names a kind of space (a room it could be said of), and left as
    // grammar otherwise ("a plot adjacent to the road" names no room)
    for (const auto& [at, r] : relationAt) {
      if (!r->between || used.count(at)) continue;
      bool roomInClause = false; for (const auto& n : named) if (sameClause(at, n.at)) roomInClause = true;
      if (!roomInClause) continue;
      std::size_t from = 0, to = 0; clauseOf(at, from, to);
      saidOnce("\"" + spanText(from, to) + "\": " + v.word("no_pair"));
    }
  }

  // ---- a word read through the words NEXA's model wrote it out as. A word whose own role bounds nothing may still say,
  // in those words, which way the thing faces or that a road is beside it ("roadside", learned as the land and written
  // out "next to the road": the held-out exam, 2026-10-29, missed 35 roads that way and said nothing). What those words
  // say that bounds the thing is read from them - never a number, the values are the person's - unless the person's own
  // words gave it already; they are read once, never through their own written-out words again.
  if (throughWrittenOut) {
    for (std::size_t k = 0; k < t.size(); ++k) {
      if (!isContent(k)) continue;
      const WordMeaning* m = learned(t[k].text); const Role* r = roleOf(m);
      if (!m || !r || r->ignored || !r->takes.empty() || m->written_out.empty() || m->written_out == t[k].text) continue;
      for (const Item& x : read(m->written_out, v, w, false).items) {
        const Role* xr = v.role(x.role);
        if (!xr || xr->takes.empty() || !x.values_said.empty() || x.count != 0 || !x.currency.empty()) continue;
        if (std::any_of(b.items.begin(), b.items.end(), [&](const Item& y) { return y.role == x.role; })) continue;
        Item it = x; it.written_out_of = t[k].text; it.meaning_by = m->by;
        std::size_t from = 0, to = 0; clauseOf(k, from, to); it.said = spanText(from, to);
        b.items.push_back(it);
      }
    }
  }

  // ---- two sizes of a thing not named, said one after the other ("length 60 and breadth 30"): one extent
  for (std::size_t i = 0; i + 1 < b.items.size(); ++i) {
    Item& a = b.items[i]; const Item& c = b.items[i + 1];
    const Role* ra = v.role(a.role); const Role* rc = v.role(c.role);
    if (!ra || !rc || !ra->names_a_size || !rc->names_a_size || a.about_said || c.about_said || a.values_said.size() != 1 || c.values_said.size() != 1 || a.unit_missing != c.unit_missing) continue;
    a.measure = "extent"; a.values_said.push_back(c.values_said[0]);
    if (!c.values_si.empty()) a.values_si.push_back(c.values_si[0]);
    a.said += " " + v.word("and") + " " + c.said;
    b.items.erase(b.items.begin() + static_cast<std::ptrdiff_t>(i) + 1);
  }
  return b;
}

/** The line that says a relation, in the vocabulary's words for it ({from}, {to}; {kind}: the kind said of one). */
inline std::string relationLine(const Relation& x) {
  std::string s = x.says;
  auto put = [&](const std::string& key, const std::string& value) { for (std::size_t at = s.find(key); at != std::string::npos; at = s.find(key, at + value.size())) s.replace(at, key.size(), value); };
  put("{from}", x.from); put("{to}", x.to); put("{kind}", x.to);
  return s;
}

/** The reply's lines, one per thing read, from each role's words in the vocabulary. */
inline std::vector<std::string> lines(const Brief& b, const Vocabulary& v) {
  std::vector<std::string> out;
  for (const auto& it : b.items) {
    if (it.from_also) continue;
    const Role* r = v.role(it.role);
    if (!r || r->says.empty()) continue;
    std::string values;
    if (!it.values_said.empty()) {
      for (std::size_t k = 0; k < it.values_said.size(); ++k) values += (k ? " " + v.word("by") + " " : std::string()) + detail::plain(it.values_said[k]);
      if (it.unit_missing) values += ", " + v.word("unit_not_said");
      else {
        values += " " + it.unit_said;
        const std::string dim = it.measure == "area" ? "area" : "length";
        if (const auto si = v.si.find(dim); si != v.si.end()) {
          std::string conv; for (std::size_t k = 0; k < it.values_si.size(); ++k) conv += (k ? " " + v.word("by") + " " : std::string()) + detail::plain(it.values_si[k]) + " " + si->second;
          if (!conv.empty() && it.unit_said != si->second) values += " (" + conv + ")";
        }
      }
      if (!it.about_said) values += ", " + v.word("of_what_not_said");
    }
    std::string amount;
    if (!it.currency.empty()) {
      amount = it.currency + " " + detail::grouped(it.amount);
      if (!it.currency_said) amount += " (" + (it.currency_basis.empty() ? v.word("currency_not_said") : v.word("currency_assumed") + " " + it.currency) + ")";
    } else if (it.measure == "amount") amount = detail::grouped(it.amount) + " (" + v.word("currency_not_said") + ")";
    std::string kind = it.kind;
    if (it.count > 1 && !kind.empty() && kind.back() != 's') kind += "s";
    std::string s = r->says;
    auto put = [&](const std::string& key, const std::string& value) { for (std::size_t at = s.find(key); at != std::string::npos; at = s.find(key, at + value.size())) s.replace(at, key.size(), value); };
    put("{values}", values); put("{about}", it.about); put("{count}", std::to_string(it.count)); put("{kind}", kind);
    put("{amount}", amount); put("{direction}", it.direction); put("{side}", it.side.empty() ? v.word("side_not_said") : it.side);
    if (!it.bound.empty()) s += " (" + it.bound + ")";
    // why a count no number gave is what it is, and a word read as another it is one letter off - never silently (checkpoint
    // D: "store" was read as a learned "storey" and nothing said so); a plural read as its singular is the same word
    if (!it.count_basis.empty()) s += " (" + it.count_basis + ")";
    if (!it.read_as.empty() && it.read_as != it.about && it.read_as != detail::singular(it.about)) s += " (\"" + it.about + "\" " + v.word("read_as") + " \"" + it.read_as + "\")";
    while (s.find("  ") != std::string::npos) s.erase(s.find("  "), 1);
    while (!s.empty() && s.back() == ' ') s.pop_back();
    out.push_back(s);
  }
  // how the kinds of space stand to each other, in the vocabulary's words for each relation (checkpoint D)
  for (const auto& x : b.relations) if (const std::string s = relationLine(x); !s.empty()) out.push_back(s);
  // where it is built (checkpoint E)
  if (!b.place.empty()) out.push_back(v.word("built_in") + " " + b.place.name + (b.place.in.empty() ? std::string() : ", " + b.place.in) + " (\"" + b.place.said + "\")");
  return out;
}

// ================================================================ learning a word with NEXA's own model

struct WordQuestion { std::string instruction, user; Json schema; };

/** The first question: `word` written out in plain words (an abbreviation spelled out, a code read out, a slip
 *  corrected), so the role is chosen for what the word says, not for how it is written. One bounded text. */
inline WordQuestion spellQuestion(const std::string& word, const std::string& sentence, const Vocabulary& v) {
  WordQuestion q;
  std::string examples;
  for (const auto& e : v.closed.spell_examples) examples += "request \"" + e.request + "\", word \"" + e.word + "\" -> " + e.answer.dump() + "\n";
  q.instruction = v.closed.spell_instruction;
  q.user = v.closed.spell_user;
  auto put = [&](const std::string& key, const std::string& value) { if (const auto at = q.user.find(key); at != std::string::npos) q.user.replace(at, key.size(), value); };
  put("{examples}", examples); put("{sentence}", sentence); put("{word}", word);
  q.schema = Json{{"type", "object"}, {"additionalProperties", false}, {"required", Json::array({"means"})},
                  {"properties", Json{{"means", Json{{"type", "string"}, {"maxLength", v.closed.spell_max}}}}}};
  return q;
}
/** The words of the first answer: lowercase letters and spaces only; empty when there was none. */
inline std::string spelled(const std::string& text, const Vocabulary& v) {
  Json j; try { j = Json::parse(text); } catch (...) { return {}; }
  if (!j.is_object() || !j.contains("means") || !j.at("means").is_string()) return {};
  return detail::plainWords(j.at("means").get<std::string>(), v.closed.spell_max);
}

/** The closed question for `word` as it stands in `sentence`, with what it was written out as: every answer a choice
 *  from the vocabulary's lists. */
inline WordQuestion question(const std::string& word, const std::string& sentence, const Vocabulary& v, const std::string& writtenOut = {}) {
  WordQuestion q;
  std::vector<std::string> roleIds, unitIds{"none"}, measures(v.measures);
  measures.push_back("none");
  std::string roles, units;
  for (const auto& r : v.roles) { roleIds.push_back(r.id); roles += (roles.empty() ? "" : "; ") + r.id + " = " + r.means; }
  for (const auto& [id, u] : v.units_by_id) { unitIds.push_back(id); units += (units.empty() ? "" : ", ") + id; }
  for (const auto& [id, s] : v.scales_by_id) { unitIds.push_back(id); units += (units.empty() ? "" : ", ") + id; }
  std::string examples;
  for (const auto& e : v.closed.examples) examples += "request \"" + e.request + "\", word \"" + e.word + "\" -> " + e.answer.dump() + "\n";
  q.instruction = v.closed.instruction;
  q.user = v.closed.user;
  auto put = [&](const std::string& key, const std::string& value) { if (const auto at = q.user.find(key); at != std::string::npos) q.user.replace(at, key.size(), value); };
  const std::string written = writtenOut.empty() || writtenOut == word ? std::string() : " (" + v.closed.written_out + " \"" + writtenOut + "\")";
  put("{roles}", roles); put("{units}", units); put("{examples}", examples); put("{sentence}", sentence); put("{word}", word); put("{written}", written);
  // The answer's keys are written in the order the runtime makes the model write them, and that order is the keys'
  // alphabetical order (the JSON library sorts an object's keys). So the names sort in the order a person decides:
  // the role first, then the sort of thing, then the rest. With "also", "count" and "kind" before "role" (2026-10-29)
  // the model committed to an empty kind before choosing the role, and "bhk", written out "bedrooms", came back as people.
  const Json text{{"type", "string"}, {"maxLength", v.closed.kind_max}};
  q.schema = Json{{"type", "object"}, {"additionalProperties", false},
                  {"required", Json::array({"role", "sort", "together", "unit", "value", "which_size"})},
                  {"properties", Json{{"role", Json{{"type", "string"}, {"enum", roleIds}}},
                                      {"sort", text},
                                      {"together", Json{{"type", "array"}, {"maxItems", v.closed.also_max}, {"items", text}}},
                                      {"unit", Json{{"type", "string"}, {"enum", unitIds}}},
                                      {"value", Json{{"type", "integer"}, {"minimum", 0}, {"maximum", v.closed.count_max}}},
                                      {"which_size", Json{{"type", "string"}, {"enum", measures}}}}}};
  return q;
}

/** The model's answer, checked against the same lists: anything outside them is refused here, whatever the runtime let through. */
inline std::optional<WordMeaning> answer(const std::string& text, const Vocabulary& v, std::string& why) {
  Json j; try { j = Json::parse(text); } catch (...) { why = "the answer was not readable"; return std::nullopt; }
  if (!j.is_object()) { why = "the answer was not readable"; return std::nullopt; }
  WordMeaning m;
  m.role = j.value("role", std::string());
  if (!v.role(m.role)) { why = "the answer named no role of the list"; return std::nullopt; }
  auto clean = [&](const std::string& s) { return detail::plainWords(s, v.closed.kind_max); };
  m.kind = clean(j.value("sort", std::string()));
  if (j.contains("together") && j.at("together").is_array())
    for (const auto& a : j.at("together")) if (a.is_string() && static_cast<int>(m.also.size()) < v.closed.also_max) { const std::string c = clean(a.get<std::string>()); if (!c.empty() && c != m.kind) m.also.push_back(c); }
  m.count = j.contains("value") && j.at("value").is_number_integer() ? std::clamp(j.at("value").get<int>(), 0, v.closed.count_max) : 0;
  m.unit = j.value("unit", std::string());
  if (m.unit != "none" && !v.units_by_id.count(m.unit) && !v.scales_by_id.count(m.unit)) { why = "the answer named no unit of the list"; return std::nullopt; }
  m.measure = j.value("which_size", std::string());
  if (m.measure != "none" && std::find(v.measures.begin(), v.measures.end(), m.measure) == v.measures.end()) { why = "the answer named no size of the list"; return std::nullopt; }
  const Role* r = v.role(m.role);
  if (!r->has_kinds) m.also.clear();
  m.answer = text;
  return m;
}

struct LearnOutcome { std::vector<std::string> learned, failed; double seconds = 0.0; int tokens = 0; };

/** Blocking - seconds a word on this machine: learn every word of `words` not learned yet, and keep what was learned. */
inline LearnOutcome learn(nexa::intent::IStructuredTextModel& model, const std::vector<std::string>& words, const std::string& sentence,
                          const Vocabulary& v, LearnedWords& into, const std::string& modelIdentity) {
  LearnOutcome o;
  const int before = model.maxTokens();
  model.setMaxTokens(v.closed.max_tokens);
  for (const auto& word : words) {
    if (into.knows(word)) continue;   // a word a published source defines is never asked of the model (2026-10-30)
    // first what the word says, written out; then its role, for what it says (an empty first answer: the word as it is)
    std::string written;
    if (!v.closed.spell_instruction.empty()) {
      const WordQuestion s = spellQuestion(word, sentence, v);
      const nexa::intent::ModelResponse sa = model.completeJson(s.instruction, s.user, s.schema);
      o.seconds += model.lastSeconds(); o.tokens += model.lastTokens();
      if (sa.ok) written = spelled(sa.text, v);
    }
    // written out as a unit, a scale or a number word the vocabulary lists ("l" -> "lakh", "mtr" -> "metre"): the word is
    // another way to write it, by NEXA's own check against its data; the model is not asked which role it has
    if (!written.empty() && written != word) {
      std::string unitId;
      if (const auto u = v.units.find(written); u != v.units.end()) unitId = u->second.id;
      else if (const auto s = v.scales.find(written); s != v.scales.end()) unitId = s->second.id;
      const Role* alias = nullptr; for (const auto& r : v.roles) if (r.alias_of_unit) alias = &r;
      // only an abbreviation of that unit's words ("sft" of "square feet"), never a one-letter word the model wrote out as
      // something else ("l" as "rupees": the held-out exam, 2026-10-29)
      if (!unitId.empty() && alias && detail::abbreviates(word, written)) {
        WordMeaning m; m.role = alias->id; m.unit = unitId; m.written_out = written; m.by = "model"; m.source = modelIdentity; m.learned_at = nexa::foundation::runStamp(); m.from_sentence = sentence;
        m.answer = "written out as \"" + written + "\", a unit of the vocabulary";
        into.words[word] = m; o.learned.push_back(word);
        NEXA_LOG_INFO("Brief word learned : \"" + word + "\" (\"" + written + "\") -> " + alias->id + " " + unitId + " by " + modelIdentity + ", checked against the vocabulary");
        continue;
      }
    }
    const WordQuestion q = question(word, sentence, v, written);
    const nexa::intent::ModelResponse a = model.completeJson(q.instruction, q.user, q.schema);
    o.seconds += model.lastSeconds(); o.tokens += model.lastTokens();
    std::string why;
    std::optional<WordMeaning> m = a.ok ? answer(a.text, v, why) : std::nullopt;
    if (!a.ok) why = "the model did not answer (" + a.error_code + ")";
    if (!m) { o.failed.push_back(word + ": " + why); NEXA_LOG_WARNING("Brief word not learned : \"" + word + "\" - " + why); continue; }
    // a count is kept only when the model's own written-out words state it: "two storey house" for a word that says two.
    // Otherwise it is a number from elsewhere in the sentence ("members" learned as 4 from "for 4 members") or a guess
    // ("g+1" written out "ground", given 1): not kept, so the word is read as saying no count, and said as not understood
    if (m->count > 0) {
      const std::vector<double> stated = numbersIn(written, v);
      if (std::none_of(stated.begin(), stated.end(), [&](double x) { return std::lround(x) == m->count; })) {
        NEXA_LOG_INFO("Brief word count not kept : \"" + word + "\" - the model said " + std::to_string(m->count) + "; its own words \"" + written + "\" do not say it");
        m->count = 0;
      }
    }
    m->written_out = written;
    m->by = "model"; m->source = modelIdentity; m->learned_at = nexa::foundation::runStamp(); m->from_sentence = sentence;
    into.words[word] = *m;
    o.learned.push_back(word);
    NEXA_LOG_INFO("Brief word learned : \"" + word + "\"" + (written.empty() || written == word ? std::string() : " (\"" + written + "\")") + " -> " + m->role + (m->kind.empty() ? "" : " (" + m->kind + ")") + " by " + modelIdentity);
  }
  model.setMaxTokens(before);
  if (!o.learned.empty()) into.save();
  return o;
}

}  // namespace nexa::application::brief
