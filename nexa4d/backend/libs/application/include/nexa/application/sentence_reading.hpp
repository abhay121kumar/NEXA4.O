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
 * with words on both sides.
 */
inline Teaching readTeaching(const nexa::knowledge::PhysicalGraph& g, const std::string& sentence, TaughtWords& taught, const BuiltSizes* built = nullptr) {
  using namespace reading_detail;
  Teaching t;
  const auto w = wordsOf(sentence);
  std::size_t m = w.size();
  for (std::size_t k = 1; k + 1 < w.size(); ++k) if (w[k] == "means" || w[k] == "mean") { m = k; break; }
  if (m >= w.size()) return t;
  // "I mean" is a definition only after "by X" or "when I say X"; elsewhere it corrects what came before ("remove the
  // roof, i mean the top") and is not a teaching
  if (w[m] == "mean" && !(w[0] == "by" || ((w[0] == "when" || w[0] == "if") && w.size() > 2 && w[1] == "i"))) return t;
  std::size_t from = 0, to = m;
  if (w[0] == "by") from = 1;
  if (to >= from + 2 && w[to - 1] == "i") --to;                         // "by take back i mean undo"
  if (from + 1 < to && (w[from] == "when" || w[from] == "if") && w[from + 1] == "i") from += 2;
  if (from < to && w[from] == "say") ++from;                           // "when i say take back i mean undo"
  if (from >= to) return t;
  t.is_teaching = true;
  t.phrase = joined(w, from, to);
  const std::string rest = joined(w, m + 1, w.size());
  std::string outcome;
  std::string instruction = readsAsInstruction(g, rest, built, outcome) ? rest : instructionWithin(g, rest, built);
  if (instruction.empty()) {
    // the explanation names no instruction of its own; its last action word may be the meaning ("... you need to undo")
    const auto rw = wordsOf(rest);
    for (std::size_t k = rw.size(); k-- > 0;) if (nexa::intent::ModificationInterpreter::isActionWord(rw[k]) && readsAsInstruction(g, joined(rw, k, rw.size()), built, outcome)) { instruction = joined(rw, k, rw.size()); break; }
  }
  if (instruction.empty()) {
    t.reply = "NEXA could not find something it can do in \"" + rest + "\", so \"" + t.phrase + "\" is not kept. Say it as an instruction, for example: "
            + t.phrase + " means take that back.";
    return t;
  }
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
  { nexa::knowledge::PhysicalGraph trial = g; if (amendUnderstandingImpl(trial, sentence, built, 1).understood) return out; }
  if (const std::string rw = taught.rewrite(sentence); !rw.empty() && rw != sentence) {
    out.sentence = rw; out.note = "Read as you taught: \"" + rw + "\".";
    NEXA_LOG_INFO("Sentence reading : \"" + sentence + "\" read through taught words as \"" + rw + "\"");
    return out;
  }
  if (const std::string inner = instructionWithin(g, sentence, built); !inner.empty()) { out.sentence = inner; out.note = "Read as \"" + inner + "\"."; }
  return out;
}

}  // namespace nexa::application
