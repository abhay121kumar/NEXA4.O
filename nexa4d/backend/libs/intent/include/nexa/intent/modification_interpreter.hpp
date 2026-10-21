// nexa::intent — reading an ordinary instruction to change something that already exists.
//
//   "make the seat wider"          "raise the seat by 10 cm"       "set the height to 60 cm"
//   "make the legs thicker"        "make the seat 40 cm across"    "move the ring up by 5 cm"
//   "remove the foot ring"         "rename the seat to top"        "hide the ring"   "show everything"
//
// The sentence is read into a small structure: what to do, to which part, which measure, and how much. It does not
// touch the world and it does not know what a seat is. Turning "wider" into the right property of the right part
// needs the world, and happens in nexa::interaction. As with the creation interpreter, what it cannot place it names.
#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "nexa/foundation/serialization.hpp"

namespace nexa::intent {

using nexa::foundation::Json;

struct ModificationIntent {
  bool understood = false;
  std::string verb;              // "resize", "raise", "lower", "move", "remove", "rename", "hide", "show", "isolate",
                                 // "show-all", "material", "colour", "reshape", "ask", "undo", "redo"
  std::string target;            // "seat", "legs", "it"
  bool target_is_whole = false;  // "it", "the whole thing", "everything"
  bool target_plural = false;    // "the legs"
  std::string measure;           // "width", "height", "length", "thickness", "size", "elevation"
  std::string amount_kind;       // "scale", "delta", "absolute", or "" when none was given
  double amount = 0.0;           // factor, metres, or metres
  int direction = 0;             // +1 bigger/up, -1 smaller/down, 0 unspecified
  std::string reference;         // for move: "the library"
  std::string placement;         // "beside", "above", "below", "behind", "in-front"
  std::string new_name;          // for rename
  std::string new_material;      // "make the seat oak"
  std::string new_colour;        // "paint the seat black"
  std::string new_shape;         // "make the seat square"
  std::string question;          // for "ask": "material", "measure", "count", "parts", "size"
  std::vector<std::string> unrecognised;
  std::string trailing_word;     // a word where a change was expected, kept so it can be named
  std::string problem;           // ordinary words when it could not be understood

  Json toJson() const {
    return Json{{"understood", understood}, {"verb", verb}, {"target", target}, {"target_is_whole", target_is_whole},
                {"target_plural", target_plural}, {"measure", measure}, {"amount_kind", amount_kind}, {"amount", amount},
                {"direction", direction}, {"reference", reference}, {"placement", placement}, {"new_name", new_name},
                {"new_material", new_material}, {"new_colour", new_colour}, {"new_shape", new_shape},
                {"question", question}, {"unrecognised", unrecognised}, {"problem", problem}};
  }
};

class ModificationInterpreter {
 public:
  static ModificationIntent read(const std::string& sentence) {
    ModificationIntent m;
    std::vector<Tok> toks = tokenise(sentence);
    if (toks.empty()) { m.problem = "nothing was said"; return m; }
    std::size_t i = 0;
    while (i < toks.size() && (toks[i].text == "please" || toks[i].text == "can" || toks[i].text == "could" || toks[i].text == "you" || toks[i].text == "now")) i++;
    if (i >= toks.size()) { m.problem = "nothing was asked"; return m; }

    const std::string& v = toks[i].text;

    // ---- taking it back: "undo", "undo that", "take that back", "put it back again"
    if (v == "undo" || v == "revert") { m.verb = "undo"; m.understood = true; return m; }
    if (v == "redo") { m.verb = "redo"; m.understood = true; return m; }
    // "take back" alone is the same as "take that back" (owner's run 2026-10-19 18:56: it went to the local model for 40 s)
    auto backAt = [&](std::size_t k) { return k < toks.size() && toks[k].text == "back"; };
    if (v == "take" && (backAt(i + 1) || backAt(i + 2))) { m.verb = "undo"; m.understood = true; return m; }
    if (v == "put" && (backAt(i + 1) || backAt(i + 2))) { m.verb = "redo"; m.understood = true; return m; }

    // ---- questions. Being able to ask about the thing is part of exploring it, not a change to it.
    if (v == "how" || v == "what" || v == "which" || v == "is" || v == "are") {
      std::size_t k = i + 1;
      if (v == "how" && k < toks.size() && (toks[k].text == "many" || toks[k].text == "much")) {
        k++;
        m.question = "count";
        readTarget(toks, k, m);
        if (m.target.empty()) { m.problem = "say what to count"; return m; }
        m.verb = "ask"; m.understood = true; return m;
      }
      if (v == "how" && k < toks.size()) {
        auto base = baseAdjectives().find(toks[k].text);
        if (base != baseAdjectives().end()) {
          m.measure = base->second; k++;
          if (k < toks.size() && (toks[k].text == "is" || toks[k].text == "are")) k++;
          readTarget(toks, k, m);
          if (m.target.empty()) { m.target = "it"; m.target_is_whole = true; }
          m.question = "measure"; m.verb = "ask"; m.understood = true; return m;
        }
      }
      // "what is it made of" / "what is the seat made of"
      for (std::size_t n = i; n < toks.size(); ++n) if (toks[n].text == "made") {
        std::size_t t = i + 1;
        if (t < toks.size() && (toks[t].text == "is" || toks[t].text == "are")) t++;
        std::vector<Tok> upToMade(toks.begin(), toks.begin() + static_cast<std::ptrdiff_t>(n));
        if (t < upToMade.size()) readTarget(upToMade, t, m);
        m.trailing_word.clear();
        if (m.target.empty()) { m.target = "it"; m.target_is_whole = true; }
        m.question = "material"; m.verb = "ask"; m.understood = true; return m;
      }
      // "what parts are there" / "what is in it"
      for (std::size_t n = i; n < toks.size(); ++n) if (toks[n].text == "parts" || toks[n].text == "pieces") {
        m.question = "parts"; m.verb = "ask"; m.target = "it"; m.target_is_whole = true; m.understood = true; return m;
      }
      if (v == "how" && k < toks.size() && (toks[k].text == "big" || toks[k].text == "large")) {
        k++;
        if (k < toks.size() && (toks[k].text == "is" || toks[k].text == "are")) k++;
        readTarget(toks, k, m);
        if (m.target.empty()) { m.target = "it"; m.target_is_whole = true; }
        m.question = "size"; m.verb = "ask"; m.understood = true; return m;
      }
      m.problem = "I can say how big something is, what it is made of, and how many parts it has";
      return m;
    }

    // ---- "bigger", "a bit taller", "wider": said on its own, about the whole thing
    {
      std::size_t k = i;
      double factorUp = 1.2, factorDown = 0.8;
      std::string strength;
      while (k < toks.size() && strengthWords().count(toks[k].text)) { strength += toks[k].text + " "; k++; }
      if (strength.find("much") != std::string::npos || strength.find("far") != std::string::npos || strength.find("lot") != std::string::npos || strength.find("way") != std::string::npos) { factorUp = 1.5; factorDown = 0.6; }
      if (strength.find("bit") != std::string::npos || strength.find("little") != std::string::npos || strength.find("slightly") != std::string::npos) { factorUp = 1.1; factorDown = 0.9; }
      auto cmp = k < toks.size() ? comparatives().find(toks[k].text) : comparatives().end();
      if (cmp != comparatives().end() && k + 1 >= toks.size()) {
        m.target = "it"; m.target_is_whole = true;
        m.measure = cmp->second.measure; m.direction = cmp->second.direction;
        m.verb = m.measure == "elevation" ? (m.direction > 0 ? "raise" : "lower") : "resize";
        if (m.measure == "elevation") { m.amount_kind = "delta"; m.amount = m.direction > 0 ? 0.10 : -0.10; }
        else { m.amount_kind = "scale"; m.amount = m.direction > 0 ? factorUp : factorDown; }
        m.understood = true; return m;
      }
    }

    // ---- "paint the seat black", "colour it red"
    if (v == "paint" || v == "colour" || v == "color") {
      std::size_t k = readTarget(toks, i + 1, m);
      if (m.target.empty()) { m.target = "it"; m.target_is_whole = true; }
      while (k < toks.size() && (determiners().count(toks[k].text) || toks[k].text == "in")) k++;
      if (k < toks.size() && colours().count(toks[k].text)) { m.verb = "colour"; m.new_colour = toks[k].text; m.understood = true; return m; }
      if (k < toks.size() && materials().count(toks[k].text)) { m.verb = "material"; m.new_material = materials().at(toks[k].text); m.understood = true; return m; }
      const std::string unknown = k < toks.size() ? toks[k].text : m.trailing_word;
      m.problem = unknown.empty() ? "say what colour" : "I do not know the colour \"" + unknown + "\"";
      if (!unknown.empty()) m.unrecognised.push_back(unknown);
      return m;
    }

    // ---- show everything / show all
    if ((v == "show" || v == "reveal") && i + 1 < toks.size() && (toks[i + 1].text == "everything" || toks[i + 1].text == "all")) {
      m.verb = "show-all"; m.understood = true; return m;
    }
    if (v == "hide" || v == "remove" || v == "delete" || v == "show" || v == "isolate" || v == "reveal") {
      // "show only the legs" -> isolate
      std::size_t k = i + 1;
      if (v == "show" && k < toks.size() && (toks[k].text == "only" || toks[k].text == "just")) { m.verb = "isolate"; k++; }
      else m.verb = (v == "hide") ? "hide" : (v == "remove" || v == "delete") ? "remove" : (v == "isolate") ? "isolate" : "show";
      readTarget(toks, k, m);
      if (m.target.empty()) { m.problem = "say which part"; return m; }
      m.understood = true; return m;
    }
    if (v == "only" || v == "just") { m.verb = "isolate"; std::size_t k = i + 1; readTarget(toks, k, m); m.understood = !m.target.empty(); if (!m.understood) m.problem = "say which part"; return m; }
    if (v == "rename" || v == "call") {
      std::size_t k = i + 1;
      k = readTarget(toks, k, m);
      if (k < toks.size() && (toks[k].text == "to" || toks[k].text == "as")) k++;
      std::string name;
      for (; k < toks.size(); ++k) { if (determiners().count(toks[k].text)) continue; if (!name.empty()) name += ' '; name += toks[k].text; }
      if (m.target.empty() || name.empty()) { m.problem = "say which part and what to call it"; return m; }
      m.verb = "rename"; m.new_name = name; m.understood = true; return m;
    }
    if (v == "move" || v == "put" || v == "place" || v == "shift") {
      std::size_t k = readTarget(toks, i + 1, m);
      if (m.target.empty()) { m.problem = "say which part to move"; return m; }
      // "move X up/down/left/right by N" -> a positional change; "move X beside Y" -> relative placement
      if (k < toks.size() && (toks[k].text == "up" || toks[k].text == "down" || toks[k].text == "higher" || toks[k].text == "lower")) {
        m.verb = (toks[k].text == "up" || toks[k].text == "higher") ? "raise" : "lower"; m.measure = "elevation"; m.direction = m.verb == "raise" ? 1 : -1; k++;
        readAmount(toks, k, m);
        if (m.amount_kind.empty()) { m.amount_kind = "delta"; m.amount = 0.10; }
        m.understood = true; return m;
      }
      std::string place;
      if (k < toks.size()) {
        const std::string& p = toks[k].text;
        if (p == "beside" || p == "next") { place = "beside"; k += (p == "next" && k + 1 < toks.size() && toks[k + 1].text == "to") ? 2 : 1; }
        else if (p == "above" || p == "over" || p == "on" || p == "onto") { place = "above"; k++; if (k < toks.size() && toks[k].text == "top") k++; if (k < toks.size() && toks[k].text == "of") k++; }
        else if (p == "below" || p == "under" || p == "beneath") { place = "below"; k++; }
        else if (p == "behind") { place = "behind"; k++; }
        else if (p == "in" && k + 2 < toks.size() && toks[k + 1].text == "front" && toks[k + 2].text == "of") { place = "in-front"; k += 3; }
        else if (p == "to" && k + 1 < toks.size() && toks[k + 1].text == "the" ) { place = "beside"; k++; }
      }
      if (place.empty()) { m.problem = "say where to move it, for example: beside the table"; return m; }
      m.verb = "move"; m.placement = place;
      std::string ref;
      for (; k < toks.size() && toks[k].text != "by"; ++k) { if (determiners().count(toks[k].text)) continue; if (!ref.empty()) ref += ' '; ref += toks[k].text; }
      if (k < toks.size() && toks[k].text == "by") { std::size_t j = k + 1; readAmount(toks, j, m); }
      if (ref.empty()) { m.problem = "say what to move it next to"; return m; }
      m.reference = ref; m.understood = true; return m;
    }
    // ---- one mechanism for every way of asking for a change of size (2026-10-02: the owner's "Increase the height of
    //      the ground-floor walls by 0.5 m" was answered 'I do not know the word "increase"'). A direction from the verb
    //      ("increase", "reduce", "widen", "add"), the measure from a noun ("the height of"), a comparative ("taller")
    //      or the verb itself ("widen"), the part by name, the amount by "by"/"to"/a bare size - in whatever order the
    //      words come. "raise"/"lower" with a measure noun are changes of size; without one they move the part (below).
    if (changeVerbs().count(v) || ((v == "raise" || v == "lift" || v == "lower" || v == "drop") && measureNounAhead(toks, i + 1))
        || (v == "add" && i + 1 < toks.size() && toks[i + 1].number)) {
      return readChange(toks, i, m);
    }
    if (v == "raise" || v == "lift" || v == "lower" || v == "drop") {
      std::size_t k = readTarget(toks, i + 1, m);
      m.verb = (v == "raise" || v == "lift") ? "raise" : "lower"; m.measure = "elevation"; m.direction = m.verb == "raise" ? 1 : -1;
      readAmount(toks, k, m);
      if (m.amount_kind.empty()) { m.amount_kind = "delta"; m.amount = 0.10; }
      if (m.target.empty()) { m.problem = "say which part"; return m; }
      m.understood = true; return m;
    }
    if (v == "make" || v == "set" || v == "change" || v == "turn") {
      std::size_t k = i + 1;
      // "set the height of the seat to 60 cm"  /  "set the seat's height to 60 cm"  /  "make the seat wider"
      // first: is there a measure noun right after the verb ("set the height ...")?
      std::size_t save = k;
      while (k < toks.size() && determiners().count(toks[k].text)) k++;
      auto mn = measureNouns().find(k < toks.size() ? toks[k].text : std::string{});
      if (mn != measureNouns().end()) {
        m.measure = mn->second; k++;
        if (k < toks.size() && toks[k].text == "of") { k++; k = readTarget(toks, k, m); }
        if (m.target.empty()) { m.target = "it"; m.target_is_whole = true; }
        if (k < toks.size() && toks[k].text == "to") k++;
        readAmount(toks, k, m);
        if (m.amount_kind.empty()) { m.problem = "say the new " + m.measure; return m; }
        m.verb = "resize"; m.understood = true; return m;
      }
      k = save;
      k = readTarget(toks, k, m);
      if (m.target.empty()) { m.problem = "say which part"; return m; }
      // possessive form: "the seat's height"
      if (k < toks.size()) {
        auto mn2 = measureNouns().find(toks[k].text);
        if (mn2 != measureNouns().end()) { m.measure = mn2->second; k++; if (k < toks.size() && toks[k].text == "to") k++; }
      }
      // material: "make the seat oak" ; colour: "make it black" ; shape: "make the seat square"
      if (k < toks.size() && materials().count(toks[k].text)) { m.verb = "material"; m.new_material = materials().at(toks[k].text); m.understood = true; return m; }
      if (k < toks.size() && colours().count(toks[k].text)) { m.verb = "colour"; m.new_colour = toks[k].text; m.understood = true; return m; }
      if (k < toks.size() && shapes().count(toks[k].text)) { m.verb = "reshape"; m.new_shape = shapes().at(toks[k].text); m.understood = true; return m; }
      // comparative: "wider", "much taller", "a bit thicker", "smaller"
      if (k < toks.size() && (toks[k].text == "a" || toks[k].text == "much" || toks[k].text == "slightly" || toks[k].text == "far" || toks[k].text == "way" || toks[k].text == "bit" || toks[k].text == "little" || toks[k].text == "lot")) {
        double factorUp = 1.2, factorDown = 0.8;
        std::string strength;
        while (k < toks.size() && (toks[k].text == "a" || toks[k].text == "much" || toks[k].text == "slightly" || toks[k].text == "far" || toks[k].text == "way" || toks[k].text == "bit" || toks[k].text == "little" || toks[k].text == "lot")) { strength += toks[k].text + " "; k++; }
        if (strength.find("much") != std::string::npos || strength.find("far") != std::string::npos || strength.find("lot") != std::string::npos || strength.find("way") != std::string::npos) { factorUp = 1.5; factorDown = 0.6; }
        if (strength.find("bit") != std::string::npos || strength.find("little") != std::string::npos || strength.find("slightly") != std::string::npos) { factorUp = 1.1; factorDown = 0.9; }
        if (k < toks.size()) { auto cmp = comparatives().find(toks[k].text); if (cmp != comparatives().end()) { m.measure = cmp->second.measure; m.direction = cmp->second.direction; m.verb = m.measure == "elevation" ? (m.direction > 0 ? "raise" : "lower") : "resize"; m.amount_kind = "scale"; m.amount = m.direction > 0 ? factorUp : factorDown; if (m.measure == "elevation") { m.amount_kind = "delta"; m.amount = (factorUp > 1.3 ? 0.25 : factorUp > 1.15 ? 0.10 : 0.05); } m.understood = true; return m; } }
      }
      if (k < toks.size()) {
        auto cmp = comparatives().find(toks[k].text);
        if (cmp != comparatives().end()) {
          m.measure = cmp->second.measure; m.direction = cmp->second.direction;
          m.verb = m.measure == "elevation" ? (m.direction > 0 ? "raise" : "lower") : "resize";
          k++;
          readAmount(toks, k, m);   // "wider by 5 cm"
          if (m.amount_kind.empty()) { if (m.measure == "elevation") { m.amount_kind = "delta"; m.amount = 0.10; } else { m.amount_kind = "scale"; m.amount = m.direction > 0 ? 1.2 : 0.8; } }
          m.understood = true; return m;
        }
        // "twice as wide", "half as tall"
        if ((toks[k].text == "twice" || toks[k].text == "double" || toks[k].text == "half") && k + 2 < toks.size() && toks[k + 1].text == "as") {
          auto cmp2 = comparatives().find(toks[k + 2].text);
          auto base = baseAdjectives().find(toks[k + 2].text);
          if (cmp2 != comparatives().end() || base != baseAdjectives().end()) {
            m.measure = cmp2 != comparatives().end() ? cmp2->second.measure : base->second;
            m.amount_kind = "scale"; m.amount = toks[k].text == "half" ? 0.5 : 2.0; m.direction = m.amount > 1.0 ? 1 : -1; m.verb = "resize"; m.understood = true; return m;
          }
        }
        // "40 cm across", "60 cm tall"; and "50 cm taller", "0.5 m higher": an amount BEFORE a comparative is a change by
        // that much (N8's kill sentence "Make the first floor 50 cm taller", 2026-10-03; until then the amount was read
        // as a size and "taller" after it was never looked at, so the sentence was refused on the word "floor")
        if (readAmount(toks, k, m) && !m.amount_kind.empty()) {
          std::size_t j = k; while (j < toks.size() && strengthWords().count(toks[j].text)) j++;
          auto cmp3 = j < toks.size() ? comparatives().find(toks[j].text) : comparatives().end();
          if (cmp3 != comparatives().end()) {
            m.measure = cmp3->second.measure; m.direction = cmp3->second.direction;
            if (m.amount_kind == "absolute") { m.amount_kind = "delta"; if (m.direction < 0 && m.amount > 0) m.amount = -m.amount; }
            m.verb = m.measure == "elevation" ? (m.direction > 0 ? "raise" : "lower") : "resize";
            m.understood = true; return m;
          }
          if (m.measure.empty() && k < toks.size()) { auto base = baseAdjectives().find(toks[k].text); if (base != baseAdjectives().end()) m.measure = base->second; }
        }
        if (!m.measure.empty() && !m.amount_kind.empty()) { m.verb = "resize"; m.understood = true; return m; }
      }
      // A word where the change should be is named, rather than being swallowed into the part's name.
      if (!m.trailing_word.empty()) {
        m.problem = "I do not know \"" + m.trailing_word + "\" as something to change";
        m.unrecognised.push_back(m.trailing_word);
        return m;
      }
      m.problem = m.measure.empty() ? "say what to change about the " + m.target + ", for example: wider, taller, 40 cm across" : "say the new " + m.measure;
      return m;
    }
    m.problem = "I do not know the word \"" + v + "\" as something to do";
    m.unrecognised.push_back(v);
    return m;
  }

 private:
  struct Tok { std::string text; bool number = false; double value = 0.0; };
  struct Comparative { std::string measure; int direction; };

  /** Verbs that change a size: the direction they carry, and the measure when the verb names one ("widen"). */
  static const std::map<std::string, Comparative>& changeVerbs() {
    static const std::map<std::string, Comparative> s = {
      {"increase", {"", 1}}, {"enlarge", {"size", 1}}, {"expand", {"size", 1}}, {"grow", {"size", 1}}, {"extend", {"length", 1}},
      {"widen", {"width", 1}}, {"broaden", {"width", 1}}, {"lengthen", {"length", 1}}, {"thicken", {"thickness", 1}},
      {"heighten", {"height", 1}}, {"deepen", {"depth", 1}}, {"boost", {"", 1}},
      {"decrease", {"", -1}}, {"reduce", {"", -1}}, {"lessen", {"", -1}}, {"shrink", {"size", -1}}, {"narrow", {"width", -1}},
      {"shorten", {"length", -1}}, {"thin", {"thickness", -1}}};
    return s;
  }
  /** "raise the height of ...": a measure noun within the next few words, before any amount. */
  static bool measureNounAhead(const std::vector<Tok>& toks, std::size_t k) {
    for (std::size_t n = k; n < toks.size() && n < k + 3; ++n) { if (toks[n].number) return false; if (measureNouns().count(toks[n].text)) return true; }
    return false;
  }
  /**
   * "<verb> [the] [<measure> of] [the] <part> [taller] [by|to <amount>]", "add <amount> to the <measure> of the <part>".
   * The pieces may come in any of these orders; each is read once, from the same tables the rest of this reader uses.
   */
  static ModificationIntent& readChange(const std::vector<Tok>& toks, std::size_t i, ModificationIntent& m) {
    const std::string& v = toks[i].text;
    const auto cv = changeVerbs().find(v);
    m.direction = cv != changeVerbs().end() ? cv->second.direction : (v == "lower" || v == "drop") ? -1 : 1;
    if (cv != changeVerbs().end() && !cv->second.measure.empty()) m.measure = cv->second.measure;
    std::size_t k = i + 1;
    // "add 0.5 m to the height of the walls": the amount comes first, and it is a change by that much
    bool amountRead = false;
    if (v == "add" && k < toks.size() && toks[k].number) {
      readAmount(toks, k, m);
      if (m.amount_kind == "absolute") m.amount_kind = "delta";
      amountRead = !m.amount_kind.empty();
      if (k < toks.size() && (toks[k].text == "to" || toks[k].text == "onto")) k++;
    }
    // "the height of the walls" / "the walls' height" / "the walls"
    while (k < toks.size() && determiners().count(toks[k].text)) k++;
    auto mn = measureNouns().find(k < toks.size() ? toks[k].text : std::string{});
    if (mn != measureNouns().end()) { m.measure = mn->second; k++; if (k < toks.size() && toks[k].text == "of") k++; }
    k = readTarget(toks, k, m);
    if (k < toks.size()) { auto mn2 = measureNouns().find(toks[k].text); if (mn2 != measureNouns().end()) { m.measure = mn2->second; k++; } }
    if (m.target.empty()) { m.target = "it"; m.target_is_whole = true; }
    // "50 cm taller", "0.5 m higher", "a bit wider by 20 %": an amount BEFORE the comparative is a change by that much
    // (N8's kill sentence, "Make the first floor 50 cm taller", 2026-10-03; until then the amount was read as the new
    // size and the comparative after it was never seen)
    bool amountBeforeComparative = false;
    if (!amountRead && k < toks.size() && toks[k].number) {
      std::size_t probe = k; ModificationIntent peek = m;
      readAmount(toks, probe, peek);
      std::size_t after = probe; while (after < toks.size() && strengthWords().count(toks[after].text)) after++;
      if (!peek.amount_kind.empty() && after < toks.size() && comparatives().count(toks[after].text)) { readAmount(toks, k, m); amountRead = true; amountBeforeComparative = true; }
    }
    // "taller", "a bit wider": the measure and the direction from the comparative, the strength from its qualifier
    double factorUp = 1.2, factorDown = 0.8;
    {
      std::string strength;
      while (k < toks.size() && strengthWords().count(toks[k].text)) { strength += toks[k].text + " "; k++; }
      if (strength.find("much") != std::string::npos || strength.find("far") != std::string::npos || strength.find("lot") != std::string::npos || strength.find("way") != std::string::npos) { factorUp = 1.5; factorDown = 0.6; }
      if (strength.find("bit") != std::string::npos || strength.find("little") != std::string::npos || strength.find("slightly") != std::string::npos) { factorUp = 1.1; factorDown = 0.9; }
      auto cmp = k < toks.size() ? comparatives().find(toks[k].text) : comparatives().end();
      if (cmp != comparatives().end()) { m.measure = cmp->second.measure; m.direction = cmp->second.direction; k++; }
    }
    if (!amountRead) readAmount(toks, k, m);   // "by 0.5 m", "to 3 m", "by 20%", "half", "twice", "3 m"
    if (amountBeforeComparative && m.amount_kind == "absolute") { m.amount_kind = "delta"; if (m.direction < 0 && m.amount > 0) m.amount = -m.amount; }
    if (m.amount_kind.empty()) { m.amount_kind = "scale"; m.amount = m.direction > 0 ? factorUp : factorDown; }
    if (m.measure.empty()) m.measure = "size";
    m.verb = m.measure == "elevation" ? (m.direction > 0 ? "raise" : "lower") : "resize";
    m.understood = true;
    return m;
  }

  static const std::set<std::string>& determiners() {
    static const std::set<std::string> s = {"a", "an", "the", "this", "that", "these", "those", "my", "its", "all", "every", "each", "both", "whole", "entire"};
    return s;
  }
  static const std::map<std::string, Comparative>& comparatives() {
    static const std::map<std::string, Comparative> s = {
      {"wider", {"width", 1}}, {"broader", {"width", 1}}, {"narrower", {"width", -1}}, {"slimmer", {"width", -1}},
      {"taller", {"height", 1}}, {"higher", {"elevation", 1}}, {"shorter", {"height", -1}}, {"lower", {"elevation", -1}},
      {"longer", {"length", 1}}, {"thicker", {"thickness", 1}}, {"thinner", {"thickness", -1}}, {"fatter", {"thickness", 1}},
      {"bigger", {"size", 1}}, {"larger", {"size", 1}}, {"smaller", {"size", -1}}, {"deeper", {"depth", 1}}, {"shallower", {"depth", -1}}};
    return s;
  }
  static const std::map<std::string, std::string>& baseAdjectives() {
    static const std::map<std::string, std::string> s = {
      {"wide", "width"}, {"across", "width"}, {"broad", "width"}, {"tall", "height"}, {"high", "height"}, {"long", "length"},
      {"thick", "thickness"}, {"big", "size"}, {"large", "size"}, {"deep", "depth"}, {"diameter", "width"}, {"in", "width"}};
    return s;
  }
  static const std::map<std::string, std::string>& measureNouns() {
    static const std::map<std::string, std::string> s = {
      {"height", "height"}, {"width", "width"}, {"length", "length"}, {"thickness", "thickness"}, {"size", "size"},
      {"diameter", "width"}, {"depth", "depth"}, {"radius", "radius"}};
    return s;
  }
  static const std::map<std::string, std::string>& materials() {
    static const std::map<std::string, std::string> s = {
      {"wooden", "wood"}, {"wood", "wood"}, {"oak", "oak"}, {"pine", "pine"}, {"steel", "steel"}, {"metal", "metal"}, {"plastic", "plastic"},
      {"glass", "glass"}, {"brass", "brass"}, {"copper", "copper"}, {"stone", "stone"}, {"concrete", "concrete"}, {"leather", "leather"}};
    return s;
  }
  static const std::map<std::string, double>& lengthUnits() {
    static const std::map<std::string, double> s = {
      {"mm", 0.001}, {"millimetre", 0.001}, {"millimetres", 0.001}, {"cm", 0.01}, {"centimetre", 0.01}, {"centimetres", 0.01},
      {"centimeter", 0.01}, {"centimeters", 0.01}, {"m", 1.0}, {"metre", 1.0}, {"metres", 1.0}, {"meter", 1.0}, {"meters", 1.0},
      {"inch", 0.0254}, {"inches", 0.0254}, {"ft", 0.3048}, {"foot", 0.3048}, {"feet", 0.3048}};
    return s;
  }
  static const std::map<std::string, double>& numberWords() {
    static const std::map<std::string, double> s = {{"one", 1}, {"two", 2}, {"three", 3}, {"four", 4}, {"five", 5}, {"six", 6}, {"seven", 7}, {"eight", 8}, {"nine", 9}, {"ten", 10}, {"twenty", 20}, {"thirty", 30}, {"forty", 40}, {"fifty", 50}, {"hundred", 100}};
    return s;
  }

  static std::string lower(std::string s) { for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }

  static std::vector<Tok> tokenise(const std::string& raw) {
    // Quotation marks are not words (2026-10-02: a sentence pasted in curly quotes read as the word "“make"): the
    // straight and the curly kinds (UTF-8 E2 80 9C/9D/98/99) and brackets become spaces before the words are cut.
    std::string sentence; sentence.reserve(raw.size());
    for (std::size_t n = 0; n < raw.size(); ++n) {
      const unsigned char c = static_cast<unsigned char>(raw[n]);
      if (c == 0xE2 && n + 2 < raw.size() && static_cast<unsigned char>(raw[n + 1]) == 0x80) {
        const unsigned char d = static_cast<unsigned char>(raw[n + 2]);
        if (d == 0x9C || d == 0x9D || d == 0x98 || d == 0x99) { sentence += ' '; n += 2; continue; }
      }
      sentence += (c == '"' || c == '(' || c == ')' || c == '[' || c == ']') ? ' ' : raw[n];
    }
    std::vector<Tok> out; std::string cur;
    auto flush = [&] {
      if (cur.empty()) return;
      while (!cur.empty() && (cur.back() == '.' || cur.back() == '!' || cur.back() == '?' || cur.back() == ',' || cur.back() == ';' || cur.back() == ':' || cur.back() == '\'')) cur.pop_back();
      while (!cur.empty() && cur.front() == '\'') cur.erase(cur.begin());
      if (cur.empty()) return;
      std::string w = lower(cur);
      // possessive: "seat's" -> "seat"
      if (w.size() > 2 && w.compare(w.size() - 2, 2, "'s") == 0) w = w.substr(0, w.size() - 2);
      // "45cm" -> "45" "cm"
      std::size_t split = 0;
      while (split < w.size() && (std::isdigit(static_cast<unsigned char>(w[split])) || w[split] == '.')) split++;
      if (split > 0 && split < w.size() && std::isalpha(static_cast<unsigned char>(w[split]))) {
        out.push_back(Tok{w.substr(0, split), true, std::atof(w.substr(0, split).c_str())});
        out.push_back(Tok{w.substr(split), false, 0.0});
      } else {
        Tok t; t.text = w;
        char* end = nullptr; const double v = std::strtod(w.c_str(), &end);
        if (end && *end == '\0' && !w.empty()) { t.number = true; t.value = v; }
        else { auto nw = numberWords().find(w); if (nw != numberWords().end()) { t.number = true; t.value = nw->second; } }
        // "50%" -> number with percent flag kept as text
        out.push_back(t);
      }
      cur.clear();
    };
    for (char c : sentence) { if (std::isspace(static_cast<unsigned char>(c))) flush(); else cur += c; }
    flush();
    return out;
  }

  // the noun phrase after the verb, up to a comparative, amount, or preposition
  static std::size_t readTarget(const std::vector<Tok>& toks, std::size_t k, ModificationIntent& m) {
    std::vector<std::string> words;
    bool plural = false, saidIt = false, sawThis = false;
    while (k < toks.size()) {
      const std::string& w = toks[k].text;
      if ((w == "this" || w == "that") && words.empty()) sawThis = true;   // "make this taller": the thing pointed at
      if (toks[k].number) {
        // "leg 2" is a name; "40 cm" is an amount. A number that is not followed by a unit belongs to the name.
        const bool unitFollows = k + 1 < toks.size() && (lengthUnits().count(toks[k + 1].text) || toks[k + 1].text == "%" || toks[k + 1].text == "percent");
        if (!words.empty() && !unitFollows) { words.push_back(w); k++; continue; }
        break;
      }
      if (comparatives().count(w) || baseAdjectives().count(w) || measureNouns().count(w) || materials().count(w) ||
          colours().count(w) || shapes().count(w) || notPartOfAName().count(w)) break;
      if (w == "to" || w == "by" || w == "beside" || w == "next" || w == "above" || w == "below" || w == "behind" || w == "under" || w == "over" || w == "in" || w == "on" || w == "up" || w == "down" || w == "as" || w == "twice" || w == "double" || w == "half" || w == "much" || w == "slightly" || w == "little" || w == "bit" || w == "a" && k + 1 < toks.size() && (toks[k + 1].text == "bit" || toks[k + 1].text == "little" || toks[k + 1].text == "lot")) break;
      if (w == "it" || w == "everything" || w == "thing" || w == "object") { m.target_is_whole = true; saidIt = true; if (w != "thing" && w != "object") { k++; continue; } }
      if (w == "all" || w == "every" || w == "each" || w == "both") { plural = true; k++; continue; }
      if (determiners().count(w)) { k++; continue; }
      words.push_back(w); k++;
    }
    if (words.empty()) { if (m.target_is_whole || sawThis) { m.target = "it"; m.target_is_whole = true; } return k; }
    // "make it wobble": the thing was already named as the whole, so what follows is a word to be named, not a part
    if (saidIt) { m.target = "it"; m.target_is_whole = true; m.trailing_word = words.back(); return k; }
    std::string t;
    for (std::size_t n = 0; n < words.size(); ++n) { if (n) t += ' '; t += words[n]; }
    // a plural head noun means all of them
    const std::string& last = words.back();
    if (last.size() > 3 && last.back() == 's' && last[last.size() - 2] != 's' && last[last.size() - 2] != 'u') plural = true;
    m.target = t; m.target_plural = plural; m.target_is_whole = false;
    // "make the seat wobble": the last word is not part of the name of anything if a name came before it
    if (words.size() > 1) m.trailing_word = words.back();
    return k;
  }

  // words that are never part of what a thing is called: "how many legs are there", "what is it made of"
  static const std::set<std::string>& notPartOfAName() {
    static const std::set<std::string> s = {"is", "are", "was", "were", "there", "made", "of", "please", "then", "now", "and"};
    return s;
  }
  static const std::set<std::string>& strengthWords() {
    static const std::set<std::string> s = {"a", "much", "slightly", "far", "way", "bit", "little", "lot", "somewhat"};
    return s;
  }
  // Colour is how a thing looks; the material it is made of is a different question, and both are kept.
  static const std::map<std::string, std::vector<double>>& colourTable() {
    static const std::map<std::string, std::vector<double>> s = {
      {"black", {0.03, 0.03, 0.03}}, {"white", {0.90, 0.90, 0.90}}, {"grey", {0.50, 0.50, 0.50}}, {"gray", {0.50, 0.50, 0.50}},
      {"red", {0.60, 0.08, 0.08}}, {"green", {0.10, 0.45, 0.15}}, {"blue", {0.10, 0.20, 0.60}}, {"yellow", {0.85, 0.75, 0.10}},
      {"orange", {0.85, 0.40, 0.05}}, {"brown", {0.35, 0.22, 0.12}}, {"pink", {0.90, 0.55, 0.65}}, {"purple", {0.35, 0.12, 0.50}},
      {"cream", {0.92, 0.88, 0.76}}, {"silver", {0.75, 0.76, 0.78}}, {"gold", {0.80, 0.66, 0.22}}};
    return s;
  }
  static const std::set<std::string>& colours() {
    static const std::set<std::string> s = [] { std::set<std::string> out; for (const auto& [k, v] : colourTable()) out.insert(k); return out; }();
    return s;
  }
  static const std::map<std::string, std::string>& shapes() {
    static const std::map<std::string, std::string> s = {
      {"square", "box"}, {"rectangular", "box"}, {"boxy", "box"}, {"box", "box"},
      {"round", "cylinder"}, {"circular", "cylinder"}, {"cylindrical", "cylinder"}, {"disc", "cylinder"},
      {"spherical", "sphere"}, {"ball", "sphere"},
      {"flat", "plate"}, {"plate", "plate"}, {"slab", "plate"}};   // "make the roof flat": a flat thing is a plate
    return s;
  }

 public:
  // the colour a colour word means, for whoever applies it
  static const std::vector<double>* colourFor(const std::string& word) {
    auto it = colourTable().find(word);
    return it == colourTable().end() ? nullptr : &it->second;
  }

  /** The words that start a request to do something ("make", "add", "widen"): a sentence beginning with one is a request
   *  even when it ends in a question mark ("make the roof flat?"). */
  static bool isActionWord(const std::string& word) {
    const std::string w = lower(word);
    return actionWords().count(w) != 0 || changeVerbs().count(w) != 0;
  }

  /**
   * The one word this reader knows that `word` is a slip of - one letter off for a short word, two for a longer one
   * ("biger" -> "bigger", "mkae" -> "make") - from the reader's own vocabulary and any `more` the caller reads too.
   * Empty when the word is known already, when nothing is that close, or when two words are equally close: then the
   * person is asked, never guessed for (2026-10-02: "make the wall biger" was answered 'I do not know "biger"').
   */
  /** Whether `word` is one this reader reads (a verb, a comparative, a measure, a material, a colour, a shape). */
  static bool knowsWord(const std::string& word) {
    const std::string w = lower(word);
    for (const auto& k : vocabulary()) if (k == w) return true;
    return false;
  }

  static std::string nearestKnownWord(const std::string& word, const std::vector<std::string>& more = {}) {
    const std::string w = lower(word);
    if (w.size() < 3 || std::any_of(w.begin(), w.end(), [](unsigned char c) { return std::isdigit(c) != 0; })) return {};
    std::vector<std::string> known(more.begin(), more.end());
    for (const auto& k : vocabulary()) known.push_back(k);
    for (const auto& k : known) if (k == w) return {};
    const std::size_t allowed = w.size() <= 5 ? 1 : 2;
    std::string best; std::size_t bestD = allowed + 1; bool tie = false;
    for (const auto& k : known) {
      if (k.size() < 3) continue;
      const std::size_t d = distance(w, k);
      if (d < bestD) { bestD = d; best = k; tie = false; } else if (d == bestD && k != best) tie = true;
    }
    return bestD <= allowed && !tie ? best : std::string();
  }

 private:
  // every word this reader reads, from its own tables: one list, so a near miss is measured against what is read
  static const std::vector<std::string>& vocabulary() {
    static const std::vector<std::string> s = [] {
      std::vector<std::string> out;
      for (const auto& [k, v] : comparatives()) out.push_back(k);
      for (const auto& [k, v] : baseAdjectives()) out.push_back(k);
      for (const auto& [k, v] : measureNouns()) out.push_back(k);
      for (const auto& [k, v] : materials()) out.push_back(k);
      for (const auto& [k, v] : shapes()) out.push_back(k);
      for (const auto& [k, v] : changeVerbs()) out.push_back(k);
      for (const auto& k : colours()) out.push_back(k);
      for (const auto& k : actionWords()) out.push_back(k);
      return out;
    }();
    return s;
  }
  static const std::set<std::string>& actionWords() {
    static const std::set<std::string> s = {"make", "set", "change", "turn", "raise", "lift", "lower", "drop", "move", "put", "place", "shift",
                                            "paint", "colour", "color", "show", "reveal", "hide", "remove", "delete", "isolate", "rename", "call",
                                            "undo", "redo", "revert", "take", "add"};
    return s;
  }
  static std::size_t distance(const std::string& a, const std::string& b) {
    std::vector<std::size_t> prev(b.size() + 1), cur(b.size() + 1);
    for (std::size_t j = 0; j <= b.size(); ++j) prev[j] = j;
    for (std::size_t i = 1; i <= a.size(); ++i) {
      cur[0] = i;
      for (std::size_t j = 1; j <= b.size(); ++j) cur[j] = std::min({prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + (a[i - 1] == b[j - 1] ? 0 : 1)});
      std::swap(prev, cur);
    }
    return prev[b.size()];
  }

 public:

 private:

  // "by 10 cm", "to 60 cm", "40 cm", "50%", "by half", "twice"
  static bool readAmount(const std::vector<Tok>& toks, std::size_t& k, ModificationIntent& m) {
    std::size_t j = k;
    std::string mode;
    if (j < toks.size() && (toks[j].text == "by" || toks[j].text == "to")) { mode = toks[j].text; j++; }
    if (j < toks.size() && toks[j].text == "about") j++;
    if (j < toks.size() && toks[j].number) {
      const double v = toks[j].value; j++;
      if (j < toks.size() && (toks[j].text == "%" || toks[j].text == "percent")) {
        m.amount_kind = "scale"; m.amount = mode == "to" ? v / 100.0 : 1.0 + (m.direction < 0 ? -v : v) / 100.0; j++; k = j; return true;
      }
      if (j < toks.size() && lengthUnits().count(toks[j].text)) {
        const double metres = v * lengthUnits().at(toks[j].text); j++;
        if (mode == "by") { m.amount_kind = "delta"; m.amount = m.direction < 0 ? -metres : metres; }
        else { m.amount_kind = "absolute"; m.amount = metres; }
        k = j; return true;
      }
      if (mode == "by" || mode == "to") { m.amount_kind = mode == "by" ? "delta" : "absolute"; m.amount = v; k = j; return true; }
      k = j; m.amount_kind = "absolute"; m.amount = v; return true;
    }
    if (j < toks.size() && toks[j].text == "half") { m.amount_kind = "scale"; m.amount = 0.5; k = j + 1; return true; }
    if (j < toks.size() && (toks[j].text == "twice" || toks[j].text == "double")) { m.amount_kind = "scale"; m.amount = 2.0; k = j + 1; return true; }
    if (j < toks.size() && toks[j].text == "%") { k = j + 1; return false; }
    return false;
  }
};

/**
 * N8 step 4: a sentence that ASKS what a change would do - "what would change if I make the first floor 50 cm taller?",
 * "what happens if the roof is flat", "what if I add a chimney on the roof" - gives back the change it asks about, in
 * the person's own words ("make the first floor 50 cm taller"), so it can be tried on a copy and answered without
 * changing anything. Empty when the sentence is not such a question. Question grammar only: no part, no measure.
 */
inline std::string hypotheticalChange(const std::string& sentence) {
  std::string s = sentence;
  while (!s.empty() && (std::isspace(static_cast<unsigned char>(s.back())) || s.back() == '?' || s.back() == '.')) s.pop_back();
  std::size_t at = 0; while (at < s.size() && std::isspace(static_cast<unsigned char>(s[at]))) ++at;
  std::string lower; for (std::size_t i = at; i < s.size(); ++i) lower += static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
  static const char* kFrames[] = {"what would change if ", "what would happen if ", "what will change if ", "what will happen if ",
                                  "what changes if ", "what happens if ", "what if "};
  std::size_t skip = std::string::npos;
  for (const char* f : kFrames) { const std::string frame = f; if (lower.rfind(frame, 0) == 0) { skip = frame.size(); break; } }
  if (skip == std::string::npos) return {};
  // who would say it is not part of the change: "if I make ...", "if we were to add ...", "if you put ..."
  static const char* kWho[] = {"i were to ", "we were to ", "you were to ", "i ", "we ", "you "};
  for (const char* w : kWho) { const std::string who = w; if (lower.compare(skip, who.size(), who) == 0) { skip += who.size(); break; } }
  std::string inner = s.substr(at + skip);
  while (!inner.empty() && std::isspace(static_cast<unsigned char>(inner.front()))) inner.erase(inner.begin());
  return inner;
}

}  // namespace nexa::intent
