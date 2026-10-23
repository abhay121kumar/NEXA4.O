// nexa::application — a sentence the rules do not read, asked of the local model in a CLOSED form (N8 step 5).
//
// The rule reader is the first and only judge of a sentence about the thing on screen. When it does not understand one
// ("I'd like the upstairs a bit higher"), the model is asked ONE bounded question whose every answer is a choice from a
// list built from what NEXA understands: what to do (resize, reshape, add, or none of these), which part (the ids of the
// parts there are, or none), which measure, which way, how much, in which unit. No free text comes back. The answer is
// turned into a plain sentence the rules DO read ("make the First Floor 50 cm taller"), and that sentence goes through
// the same reader, planning and admission as anything typed - so the model can never start a new thing, name a part
// that does not exist, or change anything the rules would not (risk R4, the N7 rule).
//
// Small models answer closed keyed forms completely and open ones partly (memory note, 2026-09-12): every key is
// required and every value an enum or a bounded number. The question is short so the answer is a few dozen tokens -
// seconds on this CPU, not minutes. Blocking: call `askClosed` on a worker thread; the rest is pure.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "nexa/application/understanding_amendment.hpp"
#include "nexa/foundation/serialization.hpp"
#include "nexa/intent/model_provider.hpp"
#include "nexa/intent/modification_interpreter.hpp"
#include "nexa/knowledge/graph.hpp"
#include "nexa/knowledge/relations.hpp"
#include "nexa/planning/vocabulary.hpp"

namespace nexa::application {

using nexa::foundation::Json;

struct ClosedQuestion {
  std::string instruction, user;
  Json schema;
};

struct ClosedReading {
  bool ok = false;
  std::string sentence;     // what the person meant, as a sentence the rules read; empty when the model did not know
  std::string why;          // when not ok, in plain words
  double seconds = 0.0;     // how long the model took, for the measured table (ML lane)
  int tokens = 0;
  std::string raw;          // the model's answer as it came, for the log
};

namespace closed_detail {
inline Json enumOf(const std::vector<std::string>& values) { return Json{{"type", "string"}, {"enum", values}}; }
}  // namespace closed_detail

/** The one closed question for `sentence` about the thing `g` describes. */
inline ClosedQuestion closedQuestionFor(const nexa::knowledge::PhysicalGraph& g, const std::string& sentence) {
  using closed_detail::enumOf;
  ClosedQuestion q;
  std::vector<std::string> ids{"none"};
  // each part by its id, its name, and what it is in plain words; a storey also by where it stands among the storeys
  // (the 7B, measured 2026-10-03, found the right part but could not tell "the upstairs" from a length without this)
  std::vector<std::string> storeys; for (const auto& p : g.parts) if (p.role == nexa::knowledge::PartRole::Level) storeys.push_back(p.id);
  auto storeyWords = [&](const std::string& id) -> std::string {
    if (storeys.size() < 2) return "";
    int below = 0;
    for (const auto& r : g.relationships)
      if (r.type == nexa::knowledge::RelationType::Above && r.from == id && std::find(storeys.begin(), storeys.end(), r.to) != storeys.end()) ++below;
    return below == 0 ? ", the lowest storey" : below + 1 == static_cast<int>(storeys.size()) ? ", the top storey" : "";
  };
  std::string parts;
  for (const auto& p : g.parts) {
    ids.push_back(p.id);
    const std::string what = nexa::planning::vocabulary::plainRoleLabel(nexa::knowledge::name(p.role));
    parts += std::string(parts.empty() ? "" : "; ") + p.id + " = " + p.name + (what.empty() ? "" : " (" + what + storeyWords(p.id) + ")");
  }
  q.instruction = "A person said a sentence about a thing that is already built. Say what they want changed, choosing only from "
                  "the lists given. action: resize changes a size; reshape changes the shape (flat, round, square); add means more "
                  "copies of a listed part; remove takes a listed part away (count: how many of its copies, 0 for all of it); undo "
                  "takes back the last change the person made. measure: higher, taller, lower or shorter in height is height; longer is length; wider or "
                  "narrower is width; bigger, smaller or roomier is size. direction: more for bigger, taller, higher, longer, wider; "
                  "less for the opposite; set when an exact size is given. Choose action none only when the sentence is not about "
                  "changing a listed part. Reply with the JSON object and nothing else.";
  q.user = "The thing: " + (g.subject.empty() ? std::string("the thing") : g.subject) + ". Its parts (id and name): " + parts + ".\nThe sentence: \"" + sentence + "\"";
  q.schema = Json{{"type", "object"}, {"additionalProperties", false},
                  {"required", Json::array({"action", "part", "measure", "direction", "amount", "unit", "shape", "count"})},
                  {"properties", Json{{"action", enumOf({"resize", "reshape", "add", "remove", "undo", "none"})},
                                      {"part", enumOf(ids)},
                                      {"measure", enumOf({"length", "width", "height", "size", "none"})},
                                      {"direction", enumOf({"more", "less", "set", "none"})},
                                      {"amount", Json{{"type", "number"}, {"minimum", 0}, {"maximum", 1000}}},
                                      {"unit", enumOf({"m", "cm", "mm", "none"})},
                                      {"shape", enumOf({"flat", "round", "square", "none"})},
                                      {"count", Json{{"type", "integer"}, {"minimum", 0}, {"maximum", 24}}}}}};
  return q;
}

/**
 * The model's answer, checked against the same lists, turned into a sentence the rules read. Anything outside the lists
 * (an id that is not a part, an action that is not offered) is refused here, whatever the runtime let through.
 */
/** Whether `sentence` names something of this thing: a word of a part's name, said or one letter off ("flor"). */
inline bool namesSomethingHere(const nexa::knowledge::PhysicalGraph& g, const std::string& sentence) {
  const auto said = amendment_detail::wordsIn(amendment_detail::fold(sentence));
  for (const auto& p : g.parts)
    for (const auto& pw : amendment_detail::wordsIn(amendment_detail::fold(p.name)))
      for (const auto& w : said)
        if (w.size() >= 4 && pw.size() >= 4 && amendment_detail::editDistance(w, pw) <= 1) return true;
  return false;
}

/**
 * Whether the local model is worth asking what a sentence means (owner's run of 2026-10-21: "good i am checking that how
 * you respond" started the 7B model). Every reading the closed form can give is a change to a part of this thing, or
 * taking the last change back, so a sentence that names nothing of this thing and holds no word of changing - an
 * action, a size or a comparative ("I'd like the upstairs a bit higher"), a shape, a material, a colour, or a slip of
 * one ("biger") - holds nothing the model could find. Any other sentence is asked.
 */
inline bool worthAskingTheModel(const nexa::knowledge::PhysicalGraph& g, const std::string& sentence) {
  using nexa::intent::ModificationInterpreter;
  if (namesSomethingHere(g, sentence)) return true;
  for (const auto& w : amendment_detail::wordsIn(amendment_detail::fold(sentence))) {
    if (ModificationInterpreter::isActionWord(w)) return true;
    if (w.size() >= 3 && ModificationInterpreter::knowsWord(w)) return true;                      // not "in" (the reader's inch)
    if (w.size() >= 5 && !ModificationInterpreter::nearestKnownWord(w).empty()) return true;      // a slip of a word it knows
  }
  return false;
}
/** What the person hears when the model was not worth asking: what was said, what NEXA found, in plain words, and what
 *  can be said (the frozen control: "yes" when nothing was asked is said back, ACCEPTANCE-ASKING-HOME-v1). */
inline std::string nothingToAskAbout(const nexa::knowledge::PhysicalGraph& g, const std::string& sentence) {
  std::string s = "NEXA found nothing to change in \"" + sentence + "\": it asks for nothing to be changed and names no part of this "
                + (g.subject.empty() ? std::string("thing") : g.subject) + ", so nothing has changed. You can add a part, say where a part is, what it is, or how big it is.";
  if (!g.parts.empty()) s += " For example: make the " + g.parts.front().name + " 2 m long.";
  return s;
}

inline ClosedReading readClosedAnswer(const nexa::knowledge::PhysicalGraph& g, const std::string& answer, const std::string& sentence = {}) {
  ClosedReading r; r.raw = answer;
  Json j; try { j = Json::parse(answer); } catch (...) { r.why = "the model's answer was not readable"; return r; }
  if (!j.is_object()) { r.why = "the model's answer was not readable"; return r; }
  auto str = [&](const char* k) { return j.contains(k) && j.at(k).is_string() ? j.at(k).get<std::string>() : std::string(); };
  const std::string action = str("action"), partId = str("part"), measure = str("measure"), direction = str("direction"), unit = str("unit"), shape = str("shape");
  const double amount = j.contains("amount") && j.at("amount").is_number() ? j.at("amount").get<double>() : 0.0;
  const int count = j.contains("count") && j.at("count").is_number_integer() ? j.at("count").get<int>() : 0;
  const auto* part = g.part(partId);
  if (action == "none" || action.empty()) { r.why = "it found nothing to change in those words"; return r; }
  // taking back needs no part (2026-10-19: "take back" was read as nothing for want of this action)
  // ... but never when the model also names a part, or the words name something of this home: "ground flor" was read
  // as "take that back" with the part ground_floor (owner's run 2026-10-19 21:48) - a reading that contradicts the words
  if (action == "undo") {
    if (!partId.empty() && partId != "none") { r.why = "it named the " + (part ? part->name : partId) + ", which taking back has nothing to do with"; return r; }
    if (!sentence.empty() && namesSomethingHere(g, sentence)) { r.why = "the words name something of this " + (g.subject.empty() ? std::string("thing") : g.subject) + ", which taking back has nothing to do with"; return r; }
    r.sentence = "take that back"; r.ok = true; return r;
  }
  if (!part) { r.why = "the model did not name a part of this " + (g.subject.empty() ? std::string("thing") : g.subject); return r; }
  if (!(action == "resize" || action == "reshape" || action == "add" || action == "remove")) { r.why = "the model's answer was outside what NEXA offered"; return r; }
  auto number = [](double v) { char b[32]; std::snprintf(b, sizeof b, "%g", v); return std::string(b); };
  const std::string amountWords = amount > 0.0 && std::isfinite(amount) && unit != "none" && !unit.empty() ? number(amount) + " " + unit + " " : std::string();
  if (action == "reshape") {
    if (shape == "none" || shape.empty()) { r.why = "the model did not say which shape"; return r; }
    r.sentence = "make the " + part->name + " " + shape;
  } else if (action == "remove") {
    r.sentence = "remove " + (count > 0 && count < part->count ? std::to_string(count) + " " + (count > 1 ? amendment_detail::plural(part->name) : part->name) : "the " + part->name);
  } else if (action == "add") {
    r.sentence = "add " + (count > 1 ? std::to_string(count) : std::string("another")) + " " + part->name;
  } else {
    static const std::set<std::string> kMeasures{"length", "width", "height", "size"};
    if (!kMeasures.count(measure)) { r.why = "the model did not say which size to change"; return r; }
    const bool less = direction == "less";
    const std::string comparative = measure == "height" ? (less ? "shorter" : "taller") : measure == "length" ? (less ? "shorter" : "longer")
                                  : measure == "width" ? (less ? "narrower" : "wider") : (less ? "smaller" : "bigger");
    const std::string adjective = measure == "height" ? "tall" : measure == "length" ? "long" : measure == "width" ? "wide" : "";
    if (direction == "set" && !amountWords.empty() && !adjective.empty()) r.sentence = "make the " + part->name + " " + amountWords + adjective;
    else if (measure == "size") r.sentence = "make the " + part->name + " " + comparative;
    else r.sentence = "make the " + part->name + " " + amountWords + comparative;
  }
  r.ok = true;
  return r;
}

/** Blocking - seconds on this machine: ask the one closed question and read the answer. Call it on a worker thread. */
inline ClosedReading askClosed(nexa::intent::IStructuredTextModel& model, const nexa::knowledge::PhysicalGraph& g, const std::string& sentence) {
  const ClosedQuestion q = closedQuestionFor(g, sentence);
  const int before = model.maxTokens();
  model.setMaxTokens(120);   // the whole answer is under sixty tokens; a bound so a wandering answer cannot run on
  const nexa::intent::ModelResponse a = model.completeJson(q.instruction, q.user, q.schema);
  model.setMaxTokens(before);
  ClosedReading r;
  if (!a.ok) { r.why = "the local model did not answer (" + a.error_code + ")"; r.seconds = model.lastSeconds(); return r; }
  r = readClosedAnswer(g, a.text, sentence);
  r.seconds = model.lastSeconds(); r.tokens = model.lastTokens();
  return r;
}

/** What the person is told once the model has read their words, and the sentence offered to them (2026-10-14: one
 *  function for the Studio and the CLI). The reading goes through the same rules as anything typed, on a COPY of what
 *  NEXA understands: only a sentence the rules would apply (or answer) is offered, and nothing is applied here. */
struct ReadingOffer {
  bool offered = false;    // `sentence` is a sentence NEXA can carry out, offered for one click (or to be said)
  bool refusal = true;     // the reply is a refusal (shown as one)
  std::string sentence;    // the plain sentence the rules read, when offered
  std::string reply;
};
/** `askedWords`: what the person said; `howToMake`: "click it" where there is a button, "say it" in a terminal. */
inline ReadingOffer offerReading(const std::string& askedWords, const ClosedReading& r, const nexa::knowledge::PhysicalGraph& g, const BuiltSizes* built,
                                 const std::string& howToMake) {
  ReadingOffer o;
  if (!r.ok) { o.reply = "The local model could not tell what you meant by \"" + askedWords + "\" either: " + r.why + ". Nothing has changed."; return o; }
  // taking back or putting back changes the world, not what NEXA knows: offered as it is (2026-10-19)
  if (const auto m = nexa::intent::ModificationInterpreter::read(r.sentence); m.understood && (m.verb == "undo" || m.verb == "redo")) {
    o.offered = true; o.refusal = false; o.sentence = r.sentence;
    o.reply = "NEXA's reading of \"" + askedWords + "\": " + r.sentence + ", your last change. Nothing has changed yet; " + howToMake + " to make the change.";
    return o;
  }
  nexa::knowledge::PhysicalGraph trial = g;
  const Amendment a = amendUnderstanding(trial, r.sentence, built, true);
  if (!a.applied && a.answer.empty()) {
    o.reply = "The local model read \"" + askedWords + "\" as \"" + r.sentence + "\", but NEXA cannot do that: " + a.problem + " Nothing has changed.";
    return o;
  }
  o.offered = true; o.refusal = false; o.sentence = r.sentence;
  o.reply = "NEXA's reading of \"" + askedWords + "\": " + r.sentence + ". Nothing has changed yet; " + howToMake + " to make the change.";
  return o;
}

}  // namespace nexa::application
