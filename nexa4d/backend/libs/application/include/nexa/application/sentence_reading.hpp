// nexa::application — reading a sentence the rules did not read whole (owner's run of 2026-10-19 18:51; plan
// docs/roadmap/OWNER-RUN-2026-10-19-1851-GAPS-PLAN.md sections 3.4 and 3.6). One set of functions for the Studio and
// the CLI; no world, no model.
//
//   instructionWithin   "no i wanted do it, remove the roof i want to see how it look, after then i will take back"
//                       -> "remove the roof": each clause from its first action word (the sentence reader's own
//                       words), the first one the rules read, shortened to the fewest words that read the same.
//                       A clause with a negation before its action word is never acted on: "do not remove the
//                       roof" is not "remove the roof" (negation cannot be resolved reliably; it is not guessed).
//   readTeaching        "take back means what ever previous recent pompt i have given you need to undo" -> the
//                       person is teaching a phrase: what it means is found with instructionWithin; kept by
//                       TaughtWords on this machine, and read from then on when a sentence is not read otherwise.
#pragma once

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "nexa/application/ask_decider.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/foundation/log_paths.hpp"
#include "nexa/foundation/logger.hpp"
#include "nexa/foundation/serialization.hpp"
#include "nexa/intent/modification_interpreter.hpp"

namespace nexa::application {

namespace reading_detail {
inline std::vector<std::string> wordsOf(const std::string& s) {
  std::vector<std::string> out; std::string cur;
  for (unsigned char c : s) {
    if (std::isalnum(c) || c == '.' || c == '%') cur += static_cast<char>(std::tolower(c));
    else if (!cur.empty()) { out.push_back(cur); cur.clear(); }
  }
  if (!cur.empty()) out.push_back(cur);
  // a full stop that ends a word is not part of it ("roof." -> "roof"); one inside a number is ("0.5")
  for (auto& w : out) while (!w.empty() && w.back() == '.') w.pop_back();
  out.erase(std::remove_if(out.begin(), out.end(), [](const std::string& w) { return w.empty(); }), out.end());
  return out;
}
inline std::string joined(const std::vector<std::string>& w, std::size_t from, std::size_t to) {
  std::string s; for (std::size_t i = from; i < to && i < w.size(); ++i) s += (s.empty() ? "" : " ") + w[i];
  return s;
}
/** Clauses: split at , ; ! ? and a full stop that ends a sentence, and before "then" ("after then i will take back"). */
inline std::vector<std::vector<std::string>> clausesOf(const std::string& sentence) {
  std::vector<std::string> pieces; std::string cur;
  for (std::size_t i = 0; i < sentence.size(); ++i) {
    const char c = sentence[i];
    const bool stop = c == ',' || c == ';' || c == '!' || c == '?' || (c == '.' && (i + 1 >= sentence.size() || sentence[i + 1] == ' '));
    if (stop) { pieces.push_back(cur); cur.clear(); } else cur += c;
  }
  pieces.push_back(cur);
  std::vector<std::vector<std::string>> out;
  for (const auto& p : pieces) {
    std::vector<std::string> clause;
    for (const auto& w : wordsOf(p)) {
      if (w == "then" && !clause.empty()) { out.push_back(clause); clause.clear(); continue; }
      clause.push_back(w);
    }
    if (!clause.empty()) out.push_back(clause);
  }
  return out;
}
/** A word that turns the action after it into its opposite ("do not", "don't", "never"). "no" alone is not one: it
 *  answers what came before ("no, remove the roof"). */
inline bool negation(const std::string& w) {
  return w == "not" || w == "never" || w == "dont" || w == "don" || w == "didn" || w == "didnt" || w == "doesn" || w == "doesnt"
      || w == "cannot" || w == "shouldn" || w == "shouldnt" || w == "wont" || w == "nothing" || w == "stop";
}
/** What a reading of a sentence comes to, to compare two readings. */
inline std::string outcomeOf(const Amendment& a) {
  std::string s = std::string(a.applied ? "applied|" : "not|") + a.answer + "|" + a.problem + "|" + a.ask.what();
  for (const auto& e : a.explanation) s += "|" + e;
  return s;
}
/** Whether the rules read `words` as something to do (a change, a question back, a final reply - never an answer),
 *  or as taking back or putting back. `outcome` is what it came to. */
inline bool readsAsInstruction(const nexa::knowledge::PhysicalGraph& g, const std::string& words, const BuiltSizes* built, std::string& outcome) {
  const auto m = nexa::intent::ModificationInterpreter::read(words);
  if (m.understood && (m.verb == "undo" || m.verb == "redo")) { outcome = m.verb; return true; }
  nexa::knowledge::PhysicalGraph trial = g;
  const Amendment a = amendUnderstandingImpl(trial, words, built, 1);
  outcome = outcomeOf(a);
  // an answer to a question is not an instruction ("what ever ... you need to undo" is answered, and means "undo")
  return a.applied || a.ask.open() || (a.understood && a.reply_is_final && a.answer.empty());
}
}  // namespace reading_detail

/**
 * The instruction inside a sentence the rules did not read whole; empty when there is none. Each clause is tried from
 * its first action word; the first clause the rules read is the one, shortened from its end to the fewest words that
 * read exactly the same ("remove the roof i want to see how it look" -> "remove the roof").
 */
inline std::string instructionWithin(const nexa::knowledge::PhysicalGraph& g, const std::string& sentence, const BuiltSizes* built = nullptr) {
  using namespace reading_detail;
  const std::string whole = joined(wordsOf(sentence), 0, wordsOf(sentence).size());
  for (const auto& clause : clausesOf(sentence)) {
    std::size_t k = 0;
    while (k < clause.size() && !nexa::intent::ModificationInterpreter::isActionWord(clause[k])) ++k;
    if (k >= clause.size()) continue;
    bool negated = false; for (std::size_t n = 0; n < k; ++n) if (negation(clause[n])) negated = true;
    if (negated) { NEXA_LOG_INFO("Sentence reading : \"" + joined(clause, 0, clause.size()) + "\" is negated before its action; not acted on"); continue; }
    const std::string candidate = joined(clause, k, clause.size());
    if (candidate == whole) continue;   // the sentence itself was already read and was not an instruction
    std::string outcome;
    if (!readsAsInstruction(g, candidate, built, outcome)) continue;
    // the fewest words that read the same
    std::size_t end = clause.size();
    while (end > k + 1) { std::string shorter; if (!readsAsInstruction(g, joined(clause, k, end - 1), built, shorter) || shorter != outcome) break; --end; }
    const std::string found = joined(clause, k, end);
    NEXA_LOG_INFO("Sentence reading : the instruction in \"" + sentence + "\" is \"" + found + "\"");
    return found;
  }
  return {};
}

/** Phrases the person taught ("take back means undo"), kept on this machine: phrase -> what it means, both as said. */
struct TaughtWords {
  std::map<std::string, std::string> meaning;

  /** <repo>/builds/learning/taught-words.json (NEXA_TAUGHT_WORDS overrides). */
  static std::filesystem::path defaultFile(const std::filesystem::path& hint = {}) {
    if (const char* p = std::getenv("NEXA_TAUGHT_WORDS"); p && *p) return p;
    const std::filesystem::path dir = nexa::foundation::logRoot(hint).parent_path() / "builds" / "learning";
    return dir / "taught-words.json";
  }
  bool load(const std::filesystem::path& file) {
    std::ifstream in(file, std::ios::binary); if (!in) return false;
    std::stringstream ss; ss << in.rdbuf();
    try {
      const auto j = nexa::foundation::Json::parse(ss.str());
      if (!j.is_object() || !j.contains("taught") || !j.at("taught").is_object()) return false;
      for (const auto& [k, v] : j.at("taught").items()) if (v.is_string()) meaning[k] = v.get<std::string>();
      return true;
    } catch (...) { return false; }
  }
  bool save(const std::filesystem::path& file) const {
    std::error_code ec; std::filesystem::create_directories(file.parent_path(), ec);
    nexa::foundation::Json j{{"schema", "nexa.taught-words/v1"}, {"taught", nexa::foundation::Json::object()}};
    for (const auto& [k, v] : meaning) j["taught"][k] = v;
    std::ofstream out(file, std::ios::binary | std::ios::trunc); if (!out) return false;
    out << j.dump(1); return static_cast<bool>(out);
  }
  /** The sentence with a taught phrase put as what it means: the whole sentence, else a phrase inside it (whole words).
   *  Empty when nothing taught is in it. */
  std::string rewrite(const std::string& sentence) const {
    using namespace reading_detail;
    const auto w = wordsOf(sentence);
    const std::string whole = joined(w, 0, w.size());
    if (auto it = meaning.find(whole); it != meaning.end()) return it->second;
    for (const auto& [phrase, said] : meaning) {
      const auto pw = wordsOf(phrase);
      for (std::size_t k = 0; !pw.empty() && k + pw.size() <= w.size(); ++k)
        if (std::equal(pw.begin(), pw.end(), w.begin() + static_cast<std::ptrdiff_t>(k)))
          return joined(w, 0, k) + (k == 0 ? "" : " ") + said + (k + pw.size() < w.size() ? " " + joined(w, k + pw.size(), w.size()) : "");
    }
    return {};
  }
};

/** What a sentence that teaches a phrase came to. `learned`: the phrase is new and kept. */
struct Teaching { bool is_teaching = false, learned = false; std::string phrase, meaning, reply; };

/**
 * "X means Y", "by X I mean Y": the person teaching a phrase. What Y says is found with instructionWithin (or Y read
 * whole); the phrase is kept only when NEXA does not already read it. Not a teaching when there is no "means"/"mean"
 * with words on both sides, or when nothing NEXA can do is in Y (2026-10-21: a complaint is not a lesson).
 */
inline Teaching readTeaching(const nexa::knowledge::PhysicalGraph& g, const std::string& sentence, TaughtWords& taught, const BuiltSizes* built = nullptr) {
  using namespace reading_detail;
  Teaching t;
  // The phrase is the words just before "means", in the clause that holds it, from after the last joining word before
  // it (owner's run of 2026-10-23 11:28: "hmm you don't know about the take bake ? so nexa save this into your model that
  // take bake means undo my previous suggestion" kept all twenty words before "means" as the phrase). A joining word
  // with nothing between it and "means" is part of the phrase ("scrap that means undo" teaches "scrap that").
  std::vector<std::string> w; std::size_t m = 0; bool found = false;
  for (const auto& clause : clausesOf(sentence)) {
    for (std::size_t k = 1; k + 1 < clause.size(); ++k) if (clause[k] == "means" || clause[k] == "mean") { w = clause; m = k; found = true; break; }
    if (found) break;
  }
  if (!found) return t;
  { std::size_t cut = 0;
    for (std::size_t k = 0; k + 1 < m; ++k) if (w[k] == "that" || w[k] == "so" || w[k] == "and" || w[k] == "but" || w[k] == "because") cut = k + 1;
    if (cut > 0) { w.erase(w.begin(), w.begin() + static_cast<std::ptrdiff_t>(cut)); m -= cut; } }
  // "I mean" is a definition only after "by X" or "when I say X"; elsewhere it corrects what came before ("remove the
  // roof, i mean the top") and is not a teaching
  if (w[m] == "mean" && !(w[0] == "by" || ((w[0] == "when" || w[0] == "if") && w.size() > 2 && w[1] == "i"))) return t;
  std::size_t from = 0, to = m;
  if (w[0] == "by") from = 1;
  if (to >= from + 2 && w[to - 1] == "i") --to;                         // "by take back i mean undo"
  if (from + 1 < to && (w[from] == "when" || w[from] == "if") && w[from + 1] == "i") from += 2;
  if (from < to && w[from] == "say") ++from;                           // "when i say take back i mean undo"
  if (from >= to) return t;
  const std::string phrase = joined(w, from, to);
  const std::string rest = joined(w, m + 1, w.size());
  std::string outcome;
  std::string instruction;
  if (readsAsInstruction(g, rest, built, outcome)) {
    // the fewest words that read the same: "undo my previous suggestion" means "undo" (2026-10-23), as instructionWithin
    // shortens what it finds
    const auto rw = wordsOf(rest);
    std::size_t end = rw.size();
    while (end > 1) { std::string shorter; if (!readsAsInstruction(g, joined(rw, 0, end - 1), built, shorter) || shorter != outcome) break; --end; }
    instruction = joined(rw, 0, end);
  } else instruction = instructionWithin(g, rest, built);
  if (instruction.empty()) {
    // the explanation names no instruction of its own; its last action word may be the meaning ("... you need to undo")
    const auto rw = wordsOf(rest);
    for (std::size_t k = rw.size(); k-- > 0;) if (nexa::intent::ModificationInterpreter::isActionWord(rw[k]) && readsAsInstruction(g, joined(rw, k, rw.size()), built, outcome)) { instruction = joined(rw, k, rw.size()); break; }
  }
  // a "means" with nothing NEXA can do after it is not a phrase being taught: "you are saying wrong i said one more means
  // total 2 chiminis but in the 4d model only 1 showing" is the person saying what they meant and what they see (owner's
  // run of 2026-10-21, answered "... is not kept. Say it as an instruction"); it is read as any other sentence
  if (instruction.empty()) {
    NEXA_LOG_INFO("Sentence reading : \"" + sentence + "\" has \"" + w[m] + "\" but nothing NEXA can do after it; not a phrase being taught");
    return t;
  }
  t.is_teaching = true;
  t.phrase = phrase;
  t.meaning = instruction;
  std::string phraseOutcome, meaningOutcome;
  const bool phraseReads = readsAsInstruction(g, t.phrase, built, phraseOutcome);
  readsAsInstruction(g, instruction, built, meaningOutcome);
  if (phraseReads && phraseOutcome == meaningOutcome) {
    t.reply = "NEXA already reads \"" + t.phrase + "\" as \"" + instruction + "\"" + (meaningOutcome == "undo" ? ": it takes back your last change." : meaningOutcome == "redo" ? ": it puts back what you took back." : ".");
    return t;
  }
  if (phraseReads) {
    t.reply = "NEXA already reads \"" + t.phrase + "\" as something else, so it keeps its own reading. Use other words for \"" + instruction + "\".";
    return t;
  }
  taught.meaning[t.phrase] = instruction;
  t.learned = true;
  t.reply = "From now on, \"" + t.phrase + "\" means \"" + instruction + "\". NEXA keeps this on this machine.";
  NEXA_LOG_INFO("Taught : \"" + t.phrase + "\" means \"" + instruction + "\"");
  return t;
}


/**
 * A sentence the rules do not read at all, read through a slip in one word (owner's run of 2026-10-23 11:28: "take
 * bake", "take nake" and "now take bake" were refused as 'I do not know the word "take"', a word NEXA knows). Each
 * word NEXA does not know is put, in turn, as a word it does know that is close in spelling:
 *   - a word of the reader's own phrases ("back", "away", "off", "out" - where the reader matches a word by its
 *     spelling, as in "take that back"): close when at least one of its letters stands where it is and no more than
 *     three differ, because the place in the sentence already narrows it to these few words;
 *   - any other word the reader knows ("bigger", "flat"): one letter off for a short word, two for a longer one, as
 *     the reader's own near-miss rule says.
 * A corrected sentence counts only when the rules read it. The closest one wins; two equally close corrections that
 * read differently settle nothing, and the sentence is left as it was. Returns the corrected sentence, or empty.
 * Generic: the candidates are the reader's vocabulary; no sentence or part is named here. A misspelt PART is not this
 * function's: the rules already answer it with a question, which stays until the owner rules on asking (2026-10-23).
 */
inline std::string slipRead(const nexa::knowledge::PhysicalGraph& g, const std::string& sentence, const BuiltSizes* built = nullptr) {
  using namespace reading_detail;
  const auto w = wordsOf(sentence);
  if (w.empty() || w.size() > 12) return {};   // a slip in a short instruction, not a reading of a long explanation
  static const std::vector<std::string> phraseWords = {"back", "away", "off", "out"};
  static const std::vector<std::string> fillers = {"the", "and", "now", "please", "that", "this", "you", "your", "can", "could", "would", "will", "for",
                                                   "with", "from", "all", "one", "more", "less", "again", "just", "not", "yes", "hmm", "okay"};
  std::vector<std::string> partWords;
  for (const auto& p : g.parts) for (const auto& x : wordsOf(p.name)) partWords.push_back(x);
  auto in = [](const std::vector<std::string>& v, const std::string& x) { return std::find(v.begin(), v.end(), x) != v.end(); };
  auto sameAt = [](const std::string& a, const std::string& b) { for (std::size_t i = 0; i < a.size() && i < b.size(); ++i) if (a[i] == b[i]) return true; return false; };
  struct Found { std::size_t d; std::string sentence, outcome; };
  std::vector<Found> found;
  for (std::size_t i = 0; i < w.size(); ++i) {
    const std::string& x = w[i];
    if (x.size() < 3 || std::any_of(x.begin(), x.end(), [](unsigned char c) { return std::isdigit(c) != 0; })) continue;
    if (nexa::intent::ModificationInterpreter::knowsWord(x) || in(phraseWords, x) || in(fillers, x) || in(partWords, x)) continue;
    auto tryWord = [&](const std::string& k, std::size_t d) {
      std::vector<std::string> v = w; v[i] = k;
      const std::string s = joined(v, 0, v.size());
      std::string outcome;
      if (readsAsInstruction(g, s, built, outcome)) found.push_back({d, s, outcome});
    };
    for (const auto& k : phraseWords) {
      const std::size_t d = amendment_detail::editDistance(x, k);
      if (d <= 3 && d < x.size() && sameAt(x, k)) tryWord(k, d);
    }
    const std::string near = nexa::intent::ModificationInterpreter::nearestKnownWord(x);
    if (!near.empty()) tryWord(near, amendment_detail::editDistance(x, near));
  }
  if (found.empty()) return {};
  std::sort(found.begin(), found.end(), [](const Found& a, const Found& b) { return a.d < b.d; });
  for (std::size_t k = 1; k < found.size() && found[k].d == found[0].d; ++k)
    if (found[k].outcome != found[0].outcome) { NEXA_LOG_INFO("Sentence reading : \"" + sentence + "\" has two equally close readings; neither is taken"); return {}; }
  NEXA_LOG_INFO("Sentence reading : \"" + sentence + "\" read through a slip as \"" + found[0].sentence + "\"");
  return found[0].sentence;
}

/**
 * A slip in the word that says WHERE or HOW MANY, in a sentence the rules read only by assuming it (owner's run of
 * 2026-10-23 11:28: in "add 20 windows in the fron 1st floor" the word "fron" was ignored, and the reply said NEXA chose
 * the side because nobody said one). `read` is what the rules made of `sentence`. A word NEXA does not know, one letter
 * from exactly one word of the kind NEXA had to assume (a side, a floor, a count - the reader's own answers to "where"
 * and "how many"), is read as that word, but only when the sentence then reads with that assumption gone; when two such
 * words in one sentence would each do it, neither is taken. Returns the corrected sentence, or empty.
 */
inline std::string slipFillsAssumption(const nexa::knowledge::PhysicalGraph& g, const std::string& sentence, const Amendment& read, const BuiltSizes* built = nullptr) {
  using namespace reading_detail;
  if (!read.applied || !read.assumed.open()) return {};
  static const std::map<std::string, std::vector<std::string>> kinds = {
      {"side", {"front", "back", "left", "right", "north", "south", "east", "west", "rear"}},
      {"level", {"ground", "first", "second", "third", "fourth", "top", "upper", "lower", "upstairs", "downstairs", "bottom"}},
      {"count", {"one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve"}}};
  std::vector<std::string> candidates;
  for (const auto& m : read.assumed.missing) if (const auto it = kinds.find(m); it != kinds.end()) candidates.insert(candidates.end(), it->second.begin(), it->second.end());
  if (candidates.empty()) return {};
  std::vector<std::string> partWords;
  for (const auto& p : g.parts) for (const auto& x : wordsOf(p.name)) partWords.push_back(x);
  auto in = [](const std::vector<std::string>& v, const std::string& x) { return std::find(v.begin(), v.end(), x) != v.end(); };
  const auto w = wordsOf(sentence);
  std::string found; int finds = 0;
  for (std::size_t i = 0; i < w.size(); ++i) {
    const std::string& x = w[i];
    if (x.size() < 3 || std::any_of(x.begin(), x.end(), [](unsigned char c) { return std::isdigit(c) != 0; })) continue;
    if (nexa::intent::ModificationInterpreter::knowsWord(x) || in(candidates, x) || in(partWords, x)) continue;
    std::string near; std::size_t nearD = 99; bool tie = false;
    for (const auto& k : candidates) {
      const std::size_t d = amendment_detail::editDistance(x, k);
      if (d < nearD) { nearD = d; near = k; tie = false; } else if (d == nearD && k != near) tie = true;
    }
    if (near.empty() || tie || nearD > 1) continue;
    std::vector<std::string> v = w; v[i] = near;
    const std::string s = joined(v, 0, v.size());
    nexa::knowledge::PhysicalGraph trial = g;
    const Amendment b = amendUnderstandingImpl(trial, s, built, 1);
    if (b.applied && (!b.assumed.open() || b.assumed.missing.size() < read.assumed.missing.size())) { found = s; ++finds; }
  }
  if (finds != 1) return {};
  NEXA_LOG_INFO("Sentence reading : \"" + sentence + "\" read through a slip as \"" + found + "\" - it says what NEXA would have assumed");
  return found;
}

/**
 * "one more X" or "another X" speaks of an X that exists (owner's run of 2026-10-23 14:19: after "add chimini", "add one
 * more cimini" added a new part called "cimini"). `trial` is `g` after the rules read `sentence` (`read`). When that
 * reading added exactly one new part, and the reader's own near-miss rule finds exactly one existing part whose name it
 * is a slip of, the sentence is read with that part's name - kept only when the rules then add to that part and make
 * no new one. Returns the corrected sentence, or empty. A thing with no such near part is still a new thing.
 */
inline std::string oneMoreOfAPart(const nexa::knowledge::PhysicalGraph& g, const nexa::knowledge::PhysicalGraph& trial, const std::string& sentence,
                                  const Amendment& read, const BuiltSizes* built = nullptr) {
  using namespace reading_detail;
  if (!read.applied) return {};
  const auto w = wordsOf(sentence);
  if (std::none_of(w.begin(), w.end(), [](const std::string& x) { return x == "more" || x == "another"; })) return {};
  const nexa::knowledge::PhysicalPart* added = nullptr; int newParts = 0;
  for (const auto& p : trial.parts) if (!g.part(p.id)) { added = &p; ++newParts; }
  if (newParts != 1 || !added) return {};
  const nexa::knowledge::PhysicalPart* meant = amendment_detail::nearestPart(g, added->name);
  if (!meant) return {};
  const auto said = wordsOf(added->name);
  if (said.empty()) return {};
  // the words of the new part's name, where they stand in the sentence, put as the existing part's name
  std::vector<std::string> v;
  bool replaced = false;
  for (std::size_t i = 0; i < w.size();) {
    if (!replaced && i + said.size() <= w.size() && std::equal(said.begin(), said.end(), w.begin() + static_cast<std::ptrdiff_t>(i))) {
      for (const auto& x : wordsOf(meant->name)) v.push_back(x);
      i += said.size(); replaced = true;
    } else v.push_back(w[i++]);
  }
  if (!replaced) return {};
  const std::string s = joined(v, 0, v.size());
  nexa::knowledge::PhysicalGraph again = g;
  const Amendment b = amendUnderstandingImpl(again, s, built, 1);
  const auto* before = g.part(meant->id); const auto* after = again.part(meant->id);
  bool anyNew = false; for (const auto& p : again.parts) if (!g.part(p.id)) anyNew = true;
  if (!b.applied || anyNew || !before || !after || after->count <= before->count) return {};
  NEXA_LOG_INFO("Sentence reading : \"" + sentence + "\" read as \"" + s + "\" - one more of the " + meant->name + ", whose name it is a slip of");
  return s;
}

/**
 * The sentence without NEXA's name where the person opens by speaking to it (owner's run of 2026-10-23 14:19: "nexa create
 * ground floor house only" was refused as "a nexa create ground floor house"). The name, after at most one word of
 * greeting ("hey", "hi", "hello", "ok", "okay"), and a comma or colon after it, are not part of what is asked. The rest
 * is returned as written. Left as said: a sentence that is only the name or a greeting, and one where the name comes
 * later ("good nexa").
 */
inline std::string withoutAddress(const std::string& sentence) {
  auto lower = [](std::string s) { for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; };
  std::size_t i = 0;
  auto skipSpace = [&] { while (i < sentence.size() && std::isspace(static_cast<unsigned char>(sentence[i]))) ++i; };
  auto word = [&](std::size_t at) { std::size_t e = at; while (e < sentence.size() && std::isalpha(static_cast<unsigned char>(sentence[e]))) ++e; return std::make_pair(lower(sentence.substr(at, e - at)), e); };
  skipSpace();
  auto [first, afterFirst] = word(i);
  std::size_t nameEnd = std::string::npos;
  if (first == "nexa") nameEnd = afterFirst;
  else if (first == "hey" || first == "hi" || first == "hello" || first == "ok" || first == "okay") {
    std::size_t j = afterFirst;
    while (j < sentence.size() && (std::isspace(static_cast<unsigned char>(sentence[j])) || sentence[j] == ',')) ++j;
    auto [second, afterSecond] = word(j);
    if (second == "nexa") nameEnd = afterSecond;
  }
  if (nameEnd == std::string::npos) return sentence;
  std::size_t rest = nameEnd;
  while (rest < sentence.size() && (std::isspace(static_cast<unsigned char>(sentence[rest])) || sentence[rest] == ',' || sentence[rest] == ':')) ++rest;
  if (rest >= sentence.size()) return sentence;   // only the name: nothing else was said
  return sentence.substr(rest);
}

/** What to read for a sentence, decided before anything is read (2026-10-19): the sentence itself; or it teaches a
 *  phrase (`teaching`); or a taught phrase or the instruction inside it is read instead (`sentence`, and `note` says so). */
struct SentenceToRead { std::string sentence, note; Teaching teaching; };

/**
 * One function for the Studio and the CLI. A teaching is recognised first - "take back means ... undo" must never be
 * taken as "take back" - then a sentence the rules read is read as it is; only a sentence they do not read is read
 * through a phrase the person taught, else through the instruction inside it.
 */
inline SentenceToRead sentenceToRead(const nexa::knowledge::PhysicalGraph& g, const std::string& sentence, TaughtWords& taught, const BuiltSizes* built = nullptr) {
  SentenceToRead out; out.sentence = sentence;
  out.teaching = readTeaching(g, sentence, taught, built);
  if (out.teaching.is_teaching) return out;
  const auto m = nexa::intent::ModificationInterpreter::read(sentence);
  if (m.understood && (m.verb == "undo" || m.verb == "redo")) return out;
  if (!nexa::intent::hypotheticalChange(sentence).empty()) return out;
  { nexa::knowledge::PhysicalGraph trial = g;
    const Amendment a = amendUnderstandingImpl(trial, sentence, built, 1);
    if (a.understood) {
      // A near miss of one part's name, or of a kind of thing NEXA knows, is read with the name it is a slip of - the
      // reader's own corrected sentence, applied on a copy first - and said; never asked first (owner's process of
      // 2026-10-22; the owner's run of 2026-10-23 22:55: "remove the rood" was answered "Did you mean the Roof? Say:
      // remove the Roof." and the owner said it again). The reader offers corrections only when asked at depth 0.
      if (!a.applied && a.answer.empty()) {
        nexa::knowledge::PhysicalGraph asked = g;
        const Amendment offered = amendUnderstandingImpl(asked, sentence, built, 0);
        if (offered.corrected && !offered.suggestion.empty() && offered.suggestion != sentence) {
          nexa::knowledge::PhysicalGraph check = g;
          if (amendUnderstandingImpl(check, offered.suggestion, built, 1).applied) {
            out.sentence = offered.suggestion; out.note = "Read as \"" + offered.suggestion + "\".";
            NEXA_LOG_INFO("Sentence reading : \"" + sentence + "\" read as \"" + offered.suggestion + "\" (a near miss of a name, corrected)");
            return out;
          }
        }
      }
      if (const std::string fixed = slipFillsAssumption(g, sentence, a, built); !fixed.empty()) { out.sentence = fixed; out.note = "Read as \"" + fixed + "\"."; }
      else if (const std::string meant = oneMoreOfAPart(g, trial, sentence, a, built); !meant.empty()) { out.sentence = meant; out.note = "Read as \"" + meant + "\"."; }
      return out;
    } }
  if (const std::string rw = taught.rewrite(sentence); !rw.empty() && rw != sentence) {
    out.sentence = rw; out.note = "Read as you taught: \"" + rw + "\".";
    NEXA_LOG_INFO("Sentence reading : \"" + sentence + "\" read through taught words as \"" + rw + "\"");
    return out;
  }
  if (const std::string inner = instructionWithin(g, sentence, built); !inner.empty()) { out.sentence = inner; out.note = "Read as \"" + inner + "\"."; return out; }
  if (const std::string slip = slipRead(g, sentence, built); !slip.empty()) { out.sentence = slip; out.note = "Read as \"" + slip + "\"."; }
  return out;
}

}  // namespace nexa::application
