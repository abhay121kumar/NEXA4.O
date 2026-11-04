// nexa::intent — the built-in interpreter. It reads the person's sentence and says what was asked for.
//
// This is the default intent producer, because no language model is configured on the machines this runs on and the
// product has to understand ordinary words anyway. It is deterministic, has no dependencies, works offline, and is
// cheap: one pass over the words. Where it cannot understand something it lists the words it could not place rather
// than guessing.
//
// What it knows is the mechanics of an ordinary request in English: request verbs, articles, numbers and number
// words, units, quantity compounds ("three-legged"), materials, size words, motion verbs, state words, clause
// boundaries. What it does not know is objects. It has no idea what a stool is; that knowledge lives in capability
// providers, as the roadmap requires. This keeps the interpreter generic: it reads a sentence about a stadium with
// exactly the same code it reads a sentence about a bone.
#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "nexa/intent/document.hpp"
#include "nexa/intent/provider.hpp"

namespace nexa::intent {

class Interpreter final : public IIntentProvider {
 public:
  ProviderResult interpret(const std::string& prompt) override {
    IntentDocument d = read(prompt);
    return {true, d.toJson(false), {}, {}};
  }

  static IntentDocument read(const std::string& prompt) {
    IntentDocument d;
    d.source_prompt = prompt;
    std::vector<Tok> toks = tokenise(prompt);
    if (toks.empty()) return d;
    toks = mergeNumbers(toks);

    std::size_t i = stripRequestPhrase(toks);
    // a sentence that opens with a greeting or a question word, and never asks to make anything, asks for nothing
    if (i == 0 && !toks.empty() && nonRequestOpeners().count(toks[0].text)) { d.limitations.push_back("this does not ask me to make anything"); return d; }
    i = stripDeterminers(toks, i);
    // "create only ground floor house", "make just a stool": "only" or "just" between the request and the thing says that
    // nothing more is asked for; it is not "a car, only the engine", which shows one part (the owner's run of 2026-10-24
    // 17:44 was refused "I could not tell what to make from that")
    while (i > 0 && i + 1 < toks.size() && (toks[i].text == "only" || toks[i].text == "just")) i = stripDeterminers(toks, i + 1);

    // ---- the noun phrase: what is being asked for
    std::size_t npEnd = i;
    while (npEnd < toks.size() && !isBoundary(toks, npEnd)) npEnd++;
    readNounPhrase(toks, i, npEnd, d);

    // ---- everything after it: clauses that qualify the request
    std::size_t k = npEnd;
    while (k < toks.size()) {
      const std::string& w = toks[k].text;
      if (w == ",") { k++; continue; }
      if (w == "and") { k++; continue; }
      if (w == "with" || w == "including" || w == "plus") { k = readFeatures(toks, k + 1, d); continue; }
      if (w == "for") { k = readFor(toks, k + 1, d); continue; }
      // "where" with nothing after it is a sentence cut short (2026-10-24, "... house where"): said, never part of the thing
      if (w == "where" && k + 1 == toks.size()) { d.unrecognised.push_back(w); k++; continue; }
      if (w == "that" || w == "which" || w == "who" || w == "where") { k = readRelativeClause(toks, k + 1, d); continue; }
      if (w == "at" && k + 1 < toks.size() && toks[k + 1].number) { k = readRate(toks, k + 1, d); continue; }
      if (w == "hide" || w == "hiding" || w == "without" || w == "remove" || w == "removing") { k = readVisibility(toks, k + 1, false, d); continue; }
      if (w == "only" || w == "just" || w == "isolate" || w == "isolating") { k = readVisibility(toks, k + 1, true, d); continue; }
      if (w == "show" || w == "showing" || w == "see") { k = readShow(toks, k + 1, d); continue; }
      if (isApprox(w) || toks[k].number) {
        std::size_t next = readDimension(toks, k, d);
        if (next > k) { k = next; continue; }
      }
      if (auto v = motionVerb(w)) { addMotion(d, d.head.empty() ? d.subject : d.head, v->base); k++; continue; }
      if (!isStopWord(w) && !toks[k].number) d.unrecognised.push_back(w);
      k++;
    }

    finish(d);
    return d;
  }

  /** The singular of one word, by the rule the interpreter reads heads with ("shelves" -> "shelf"); for a reader of the
   *  request's head that does not run the whole interpreter (request_anchor.hpp, 2026-10-30). */
  static std::string singularOf(const std::string& w) { return singular(w); }

 private:
  struct Tok { std::string text; bool number = false; double value = 0.0; };

  // ---------------------------------------------------------------- vocabulary (mechanics of a request, not objects)

  static const std::set<std::string>& determiners() {
    static const std::set<std::string> s = {"a", "an", "the", "some", "my", "our", "another", "this", "these", "those"};
    return s;
  }
  static const std::set<std::string>& nonRequestOpeners() {
    static const std::set<std::string> s = {"hello", "hi", "hey", "thanks", "thank", "how", "what", "why", "where", "when", "who", "is", "are", "do", "does", "ok", "okay", "yes", "no"};
    return s;
  }
  static const std::set<std::string>& pronouns() {
    static const std::set<std::string> s = {"it", "them", "this", "that", "something", "anything", "one", "me", "us"};
    return s;
  }
  static const std::vector<std::vector<std::string>>& requestPhrases() {
    static const std::vector<std::vector<std::string>> s = {
      {"let", "me", "look", "at"}, {"let", "me", "see"}, {"i", "would", "like", "to", "see"}, {"i", "would", "like"},
      {"i'd", "like"}, {"can", "you", "make"}, {"could", "you", "make"}, {"can", "you", "build"}, {"could", "you", "build"},
      {"show", "me"}, {"give", "me"}, {"make", "me"}, {"build", "me"}, {"draw", "me"}, {"i", "want"}, {"i", "need"},
      {"please"}, {"make"}, {"build"}, {"design"}, {"create"}, {"draw"}, {"model"}, {"generate"}, {"construct"}, {"produce"}, {"sketch"}};
    return s;
  }
  static const std::set<std::string>& boundaryWords() {
    static const std::set<std::string> s = {",", "with", "for", "that", "which", "who", "where", "and", "to", "at", "holding", "holds",
                                            "showing", "including", "plus", "hide", "hiding", "without", "remove", "removing",
                                            "only", "just", "isolate", "isolating", "show", "see", "so", "then"};
    return s;
  }
  static const std::set<std::string>& stopWords() {
    static const std::set<std::string> s = {"a", "an", "the", "it", "its", "this", "that", "is", "are", "be", "to", "of", "in",
                                            "on", "and", "or", "please", "me", "i", "want", "like", "so", "very", "also", "then",
                                            "as", "how", "behaves", "behave", "works", "work", "runs", "run", "moves", "move",
                                            "does", "do", "would", "could", "can", "you", "what", "when", "while", "them", "us"};
    return s;
  }
  static const std::map<std::string, std::string>& materials() {
    static const std::map<std::string, std::string> s = {
      {"wooden", "wood"}, {"wood", "wood"}, {"timber", "wood"}, {"oak", "oak"}, {"pine", "pine"}, {"teak", "teak"}, {"walnut", "walnut"},
      {"steel", "steel"}, {"stainless", "steel"}, {"iron", "iron"}, {"metal", "metal"}, {"metallic", "metal"},
      {"aluminium", "aluminium"}, {"aluminum", "aluminium"}, {"brass", "brass"}, {"copper", "copper"}, {"titanium", "titanium"},
      {"plastic", "plastic"}, {"glass", "glass"}, {"concrete", "concrete"}, {"stone", "stone"}, {"brick", "brick"},
      {"marble", "marble"}, {"leather", "leather"}, {"fabric", "fabric"}, {"rubber", "rubber"}, {"carbon", "carbon fibre"}};
    return s;
  }
  static const std::set<std::string>& descriptorWords() {
    static const std::set<std::string> s = {"small", "large", "big", "tiny", "huge", "little", "simple", "modern", "contemporary",
                                            "traditional", "classic", "basic", "sturdy", "light", "heavy", "tall", "short", "low",
                                            "wide", "narrow", "round", "square", "rectangular", "curved", "flat", "compact",
                                            "minimal", "plain", "ornate", "detailed", "rough", "smooth", "single", "double", "human",
                                            "adult", "child", "childs", "childrens", "commercial", "domestic", "industrial", "portable"};
    return s;
  }
  static const std::set<std::string>& sizeWords() {
    static const std::set<std::string> s = {"small", "large", "big", "tiny", "huge", "little", "compact"};
    return s;
  }
  static const std::map<std::string, std::string>& dimensionWords() {
    static const std::map<std::string, std::string> s = {
      {"high", "height"}, {"tall", "height"}, {"height", "height"}, {"wide", "width"}, {"width", "width"},
      {"long", "length"}, {"length", "length"}, {"deep", "depth"}, {"depth", "depth"}, {"thick", "thickness"},
      {"thickness", "thickness"}, {"diameter", "diameter"}, {"across", "diameter"}, {"radius", "radius"}};
    return s;
  }
  // length units in metres; other measurable units carry their own name
  static const std::map<std::string, double>& lengthUnits() {
    static const std::map<std::string, double> s = {
      {"mm", 0.001}, {"millimetre", 0.001}, {"millimetres", 0.001}, {"millimeter", 0.001}, {"millimeters", 0.001},
      {"cm", 0.01}, {"centimetre", 0.01}, {"centimetres", 0.01}, {"centimeter", 0.01}, {"centimeters", 0.01},
      {"m", 1.0}, {"metre", 1.0}, {"metres", 1.0}, {"meter", 1.0}, {"meters", 1.0},
      {"km", 1000.0}, {"kilometre", 1000.0}, {"kilometres", 1000.0},
      {"inch", 0.0254}, {"inches", 0.0254}, {"in", 0.0254}, {"ft", 0.3048}, {"foot", 0.3048}, {"feet", 0.3048}};
    return s;
  }
  static const std::set<std::string>& rateUnits() {
    static const std::set<std::string> s = {"rpm", "km/h", "kph", "mph", "hz", "knots"};
    return s;
  }
  static const std::map<std::string, double>& numberWords() {
    static const std::map<std::string, double> s = {
      {"zero", 0}, {"one", 1}, {"two", 2}, {"three", 3}, {"four", 4}, {"five", 5}, {"six", 6}, {"seven", 7}, {"eight", 8},
      {"nine", 9}, {"ten", 10}, {"eleven", 11}, {"twelve", 12}, {"thirteen", 13}, {"fourteen", 14}, {"fifteen", 15},
      {"sixteen", 16}, {"seventeen", 17}, {"eighteen", 18}, {"nineteen", 19}, {"twenty", 20}, {"thirty", 30}, {"forty", 40},
      {"fifty", 50}, {"sixty", 60}, {"seventy", 70}, {"eighty", 80}, {"ninety", 90}, {"single", 1}, {"double", 2}, {"triple", 3}};
    return s;
  }
  static const std::map<std::string, double>& multiplierWords() {
    static const std::map<std::string, double> s = {{"hundred", 100}, {"thousand", 1000}, {"million", 1000000}, {"dozen", 12}};
    return s;
  }
  struct Motion { std::string base, state; };
  // every form of a motion word maps to its base verb and to the state name the motion leaves behind
  static const std::map<std::string, Motion>& motionWords() {
    static const std::map<std::string, Motion> s = [] {
      std::map<std::string, Motion> m;
      auto add = [&m](const char* base, const char* state, std::initializer_list<const char*> forms) {
        for (const char* f : forms) m[f] = Motion{base, state};
      };
      add("turn", "turned", {"turn", "turns", "turning"});
      add("spin", "spinning", {"spin", "spins", "spinning"});
      add("rotate", "rotated", {"rotate", "rotates", "rotating"});
      add("extend", "extended", {"extend", "extends", "extending"});
      add("retract", "retracted", {"retract", "retracts", "retracting"});
      add("open", "open", {"open", "opens", "opening"});
      add("close", "closed", {"close", "closes", "closing"});
      add("slide", "slid", {"slide", "slides"});
      add("swing", "swung", {"swing", "swings", "swinging"});
      add("oscillate", "oscillating", {"oscillate", "oscillates", "oscillating"});
      add("fold", "folded", {"fold", "folds", "folding"});
      add("unfold", "unfolded", {"unfold", "unfolds", "unfolding"});
      add("lift", "raised", {"lift", "lifts", "lifting", "raise", "raises", "raising"});
      add("lower", "lowered", {"lower", "lowers", "lowering"});
      add("tilt", "tilted", {"tilt", "tilts", "tilting"});
      add("bend", "bent", {"bend", "bends", "bending"});
      add("pump", "pumping", {"pump", "pumps", "pumping"});
      add("reciprocate", "reciprocating", {"reciprocate", "reciprocates", "reciprocating"});
      add("vibrate", "vibrating", {"vibrate", "vibrates", "vibrating"});
      add("flow", "flowing", {"flow", "flows", "flowing"});
      return m;
    }();
    return s;
  }
  static const std::set<std::string>& stateWords() {
    static const std::set<std::string> s = {"empty", "full", "open", "closed", "extended", "retracted", "finished", "complete",
                                            "completed", "running", "stopped", "idle", "occupied", "unoccupied", "assembled",
                                            "disassembled", "exploded", "raised", "lowered", "folded", "unfolded", "on", "off",
                                            "loaded", "unloaded", "day", "night", "new", "worn", "built", "unbuilt"};
    return s;
  }

  // ---------------------------------------------------------------- tokens

  static std::string lower(std::string s) { for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }

  static bool parseNumber(const std::string& raw, double& out) {
    std::string s;
    for (char c : raw) if (c != ',') s += c;
    if (s.empty()) return false;
    std::size_t digits = 0;
    for (char c : s) if (std::isdigit(static_cast<unsigned char>(c))) digits++;
    if (digits == 0) return false;
    char* end = nullptr;
    const double v = std::strtod(s.c_str(), &end);
    if (!end || *end != '\0') return false;
    out = v;
    return true;
  }

  static std::vector<Tok> tokenise(const std::string& prompt) {
    std::vector<Tok> out;
    std::string cur;
    auto flush = [&] {
      if (cur.empty()) return;
      // trailing punctuation belongs to the sentence, not the word
      while (!cur.empty() && (cur.back() == '.' || cur.back() == '!' || cur.back() == '?' || cur.back() == ';' || cur.back() == ':' || cur.back() == '"' || cur.back() == '\'')) cur.pop_back();
      while (!cur.empty() && (cur.front() == '"' || cur.front() == '\'' || cur.front() == '(')) cur.erase(cur.begin());
      if (!cur.empty()) {
        Tok t; t.text = lower(cur);
        double v = 0.0;
        // "45cm" -> "45" "cm"
        std::size_t split = 0;
        while (split < t.text.size() && (std::isdigit(static_cast<unsigned char>(t.text[split])) || t.text[split] == '.' || t.text[split] == ',')) split++;
        if (split > 0 && split < t.text.size() && std::isalpha(static_cast<unsigned char>(t.text[split])) && parseNumber(t.text.substr(0, split), v)) {
          Tok n; n.text = t.text.substr(0, split); n.number = true; n.value = v; out.push_back(n);
          Tok u; u.text = t.text.substr(split); out.push_back(u);
        } else {
          if (parseNumber(t.text, v)) { t.number = true; t.value = v; }
          out.push_back(t);
        }
      }
      cur.clear();
    };
    for (char c : prompt) {
      if (std::isspace(static_cast<unsigned char>(c))) { flush(); continue; }
      if (c == ',') {
        // a comma inside a number is a thousands separator; anywhere else it is a boundary
        if (!cur.empty() && std::isdigit(static_cast<unsigned char>(cur.back()))) { cur += c; continue; }
        flush(); out.push_back(Tok{",", false, 0.0}); continue;
      }
      cur += c;
    }
    flush();
    return out;
  }

  // "twenty thousand" -> 20000, "three hundred" -> 300, "a hundred" -> 100, "5,000" already handled
  static std::vector<Tok> mergeNumbers(const std::vector<Tok>& in) {
    std::vector<Tok> out;
    for (std::size_t i = 0; i < in.size(); ++i) {
      Tok t = in[i];
      auto nw = numberWords().find(t.text);
      auto mw = multiplierWords().find(t.text);
      if (!t.number && nw != numberWords().end()) { t.number = true; t.value = nw->second; t.text = in[i].text; }
      if (!t.number && mw != multiplierWords().end() && (out.empty() || !out.back().number)) {
        // "a hundred", "a dozen"
        bool articleBefore = !out.empty() && (out.back().text == "a" || out.back().text == "an");
        if (articleBefore) { out.pop_back(); t.number = true; t.value = mw->second; }
      }
      if (t.number && !out.empty() && out.back().number) {
        // combine with the previous number: "twenty thousand", "three hundred", "hundred and fifty" (without "and")
        Tok& prev = out.back();
        if (mw != multiplierWords().end()) { prev.value *= mw->second; prev.text += " " + t.text; continue; }
        if (nw != numberWords().end() && nw->second < 100 && std::fmod(prev.value, 100.0) == 0.0 && prev.value >= 100) { prev.value += t.value; prev.text += " " + t.text; continue; }
        if (nw != numberWords().end() && nw->second < 10 && prev.value >= 20 && prev.value < 100 && std::fmod(prev.value, 10.0) == 0.0) { prev.value += t.value; prev.text += " " + t.text; continue; }
      } else if (t.number && !out.empty() && out.back().number == false && mw != multiplierWords().end()) {
        // a bare multiplier after a non-number is not a number ("thousand" as a word)
      }
      if (!t.number && mw != multiplierWords().end() && !out.empty() && out.back().number) {
        out.back().value *= mw->second; out.back().text += " " + t.text; continue;
      }
      out.push_back(t);
    }
    return out;
  }

  // ---------------------------------------------------------------- the request

  static std::size_t stripRequestPhrase(const std::vector<Tok>& toks) {
    std::size_t i = 0;
    bool progressed = true;
    while (progressed && i < toks.size()) {
      progressed = false;
      for (const auto& phrase : requestPhrases()) {
        if (i + phrase.size() > toks.size()) continue;
        bool match = true;
        for (std::size_t k = 0; k < phrase.size(); ++k) if (toks[i + k].text != phrase[k]) { match = false; break; }
        if (match) { i += phrase.size(); progressed = true; break; }
      }
      // "could you build me a ..." : the person the thing is for is not the thing
      if (i > 0 && i < toks.size() && (toks[i].text == "me" || toks[i].text == "us")) { i++; progressed = true; }
    }
    return i;
  }

  static std::size_t stripDeterminers(const std::vector<Tok>& toks, std::size_t i) {
    while (i < toks.size() && determiners().count(toks[i].text)) i++;
    return i;
  }

  static bool isApprox(const std::string& w) {
    return w == "about" || w == "around" || w == "roughly" || w == "approximately" || w == "nearly" || w == "some" || w == "circa";
  }

  static bool isBoundary(const std::vector<Tok>& toks, std::size_t k) {
    const std::string& w = toks[k].text;
    if (boundaryWords().count(w)) {
      // "about" and "around" only end the noun phrase when a number follows; otherwise they are ordinary words
      return true;
    }
    if (isApprox(w) && k + 1 < toks.size() && toks[k + 1].number) return true;
    if (toks[k].number && k + 1 < toks.size() && (lengthUnits().count(toks[k + 1].text) || rateUnits().count(toks[k + 1].text))) return true;
    return false;
  }

  static std::string singular(const std::string& w) {
    if (w.size() <= 3) return w;
    const std::string tail2 = w.substr(w.size() - 2), tail3 = w.substr(w.size() - 3);
    if (tail2 == "ss" || tail2 == "us" || tail2 == "is") return w;
    if (tail3 == "ies") return w.substr(0, w.size() - 3) + "y";
    if (tail3 == "ves" && w.size() > 4) return w.substr(0, w.size() - 3) + "f";      // shelves -> shelf
    if (w.size() > 4 && (w.compare(w.size() - 4, 4, "ches") == 0 || w.compare(w.size() - 4, 4, "shes") == 0 || w.compare(w.size() - 4, 4, "sses") == 0 || w.compare(w.size() - 3, 3, "xes") == 0)) return w.substr(0, w.size() - 2);
    if (w.back() == 's') return w.substr(0, w.size() - 1);
    return w;
  }

  // "three-legged" -> (3, "leg"); "four-cylinder" -> (4, "cylinder"); "two-bedroom" -> (2, "bedroom"); "single-storey" -> (1, "storey")
  static bool quantityCompound(const std::string& w, double& count, std::string& part) {
    const std::size_t dash = w.find('-');
    if (dash == std::string::npos || dash == 0 || dash + 1 >= w.size()) return false;
    const std::string left = w.substr(0, dash), right = w.substr(dash + 1);
    double v = 0.0;
    auto nw = numberWords().find(left);
    if (nw != numberWords().end()) v = nw->second;
    else if (!parseNumber(left, v)) return false;
    std::string p = right;
    static const std::map<std::string, std::string> agentNouns = {{"seater", "seat"}, {"wheeler", "wheel"}, {"decker", "deck"}, {"speaker", "speaker"}};
    auto agent = agentNouns.find(p);
    if (agent != agentNouns.end()) p = agent->second;
    else if (p.size() > 3 && p.compare(p.size() - 3, 3, "ged") == 0) p = p.substr(0, p.size() - 3);   // legged -> leg
    else if (p.size() > 3 && p.compare(p.size() - 3, 3, "led") == 0 && p != "sled") p = p.substr(0, p.size() - 2); // wheeled -> wheel
    else if (p.size() > 2 && p.compare(p.size() - 2, 2, "ed") == 0) p = p.substr(0, p.size() - 2);    // doored -> door
    count = v; part = singular(p);
    return true;
  }

  static const Motion* motionVerb(const std::string& w) {
    auto it = motionWords().find(w);
    return it == motionWords().end() ? nullptr : &it->second;
  }

  static bool isStopWord(const std::string& w) { return stopWords().count(w) != 0 || determiners().count(w) != 0 || w == ","; }

  static void addQuantityPartCount(IntentDocument& d, const std::string& part, double count) {
    for (auto& q : d.quantities)
      if (q.value("kind", std::string{}) == "part-count" && q.value("part", std::string{}) == part) { q["count"] = count; return; }
    d.quantities.push_back(Json{{"kind", "part-count"}, {"part", part}, {"count", count}});
  }
  static void addMotion(IntentDocument& d, const std::string& part, const std::string& verb) {
    for (const auto& m : d.motions) if (m.value("part", std::string{}) == part && m.value("verb", std::string{}) == verb) return;
    d.motions.push_back(Json{{"part", part}, {"verb", verb}});
  }
  static void addState(IntentDocument& d, const std::string& state) {
    if (std::find(d.states.begin(), d.states.end(), state) == d.states.end()) d.states.push_back(state);
  }
  static void addPart(IntentDocument& d, const std::string& part) {
    if (part.empty()) return;
    if (std::find(d.requested_parts.begin(), d.requested_parts.end(), part) == d.requested_parts.end()) d.requested_parts.push_back(part);
  }

  static void readNounPhrase(const std::vector<Tok>& toks, std::size_t from, std::size_t to, IntentDocument& d) {
    std::vector<std::string> subjectWords, contextWords;
    bool afterOf = false;
    double pendingCount = 0.0; bool havePending = false;
    // "make it bigger" talks about something that already exists; that is a change, not a thing to make
    if (from < to && pronouns().count(toks[from].text)) { d.about_existing_thing = true; d.limitations.push_back("this sounds like a change to something that already exists"); return; }
    for (std::size_t k = from; k < to; ++k) {
      const Tok& t = toks[k];
      if (t.text == "of") { afterOf = true; continue; }
      if (afterOf) { if (!determiners().count(t.text) && !descriptorWords().count(t.text)) contextWords.push_back(t.text); else if (descriptorWords().count(t.text)) contextWords.push_back(t.text); continue; }
      double count = 0.0; std::string part;
      if (quantityCompound(t.text, count, part)) { addQuantityPartCount(d, part, count); addPart(d, part); continue; }
      if (t.number) { pendingCount = t.value; havePending = true; continue; }
      auto mat = materials().find(t.text);
      if (mat != materials().end()) { if (std::find(d.materials.begin(), d.materials.end(), mat->second) == d.materials.end()) d.materials.push_back(mat->second); continue; }
      if (descriptorWords().count(t.text)) { d.descriptors.push_back(t.text); continue; }
      if (determiners().count(t.text)) continue;
      if (havePending) { addQuantityPartCount(d, singular(t.text), pendingCount); addPart(d, singular(t.text)); havePending = false; continue; }
      subjectWords.push_back(t.text);
    }
    // a pronoun is not a thing
    if (subjectWords.size() == 1 && pronouns().count(subjectWords.front())) subjectWords.clear();
    if (subjectWords.empty()) return;
    std::string subject;
    for (std::size_t k = 0; k < subjectWords.size(); ++k) { if (k) subject += ' '; subject += subjectWords[k]; }
    d.head = singular(subjectWords.back());
    // the subject reads as a phrase with a singular head: "landing gear assembly", "delivery van", "bone"
    subjectWords.back() = d.head;
    subject.clear();
    for (std::size_t k = 0; k < subjectWords.size(); ++k) { if (k) subject += ' '; subject += subjectWords[k]; }
    d.subject = subject;
    if (!contextWords.empty()) {
      for (std::size_t k = 0; k < contextWords.size(); ++k) { if (k) d.context += ' '; d.context += contextWords[k]; }
    }
  }

  // "with sliding side doors and the wheels turning" ; "with a kitchen and a bathroom" ; "with three legs"
  static std::size_t readFeatures(const std::vector<Tok>& toks, std::size_t k, IntentDocument& d) {
    std::vector<std::string> item;
    double pendingCount = 0.0; bool havePending = false;
    auto flushItem = [&] {
      if (item.empty()) { havePending = false; return; }
      // a trailing motion word says what this part does
      std::string verb;
      if (item.size() > 1) if (const Motion* m = motionVerb(item.back())) { verb = m->base; item.pop_back(); }
      std::string name;
      for (std::size_t n = 0; n < item.size(); ++n) { if (n) name += ' '; name += (n + 1 == item.size() ? singular(item[n]) : item[n]); }
      if (havePending) addQuantityPartCount(d, singular(item.back()), pendingCount);
      addPart(d, name);
      if (!verb.empty()) addMotion(d, singular(item.back()), verb);
      item.clear(); havePending = false;
    };
    while (k < toks.size()) {
      const std::string& w = toks[k].text;
      if (w == "," || w == "and") { flushItem(); k++; if (k < toks.size() && (toks[k].text == "show" || toks[k].text == "showing" || toks[k].text == "hide" || toks[k].text == "for" || toks[k].text == "that" || toks[k].text == "which" || toks[k].text == "at" || toks[k].text == "only")) return k; continue; }
      if (w == "for" || w == "that" || w == "which" || w == "at" || w == "hide" || w == "without" || w == "show" || w == "showing" || w == "only" || w == "just") { flushItem(); return k; }
      if (determiners().count(w)) { k++; continue; }
      // "a seat 35 cm across" : a size stated for this part, not a count of 35
      const std::size_t numberAt = isApprox(w) ? k + 1 : k;
      if (numberAt < toks.size() && toks[numberAt].number && numberAt + 1 < toks.size() && lengthUnits().count(toks[numberAt + 1].text)) {
        std::string part;
        for (std::size_t n = 0; n < item.size(); ++n) { if (n) part += ' '; part += (n + 1 == item.size() ? singular(item[n]) : item[n]); }
        const std::size_t next = readDimension(toks, k, d);
        if (next > k) { if (!part.empty()) d.dimensions.back()["part"] = part; k = next; continue; }
      }
      if (toks[k].number) { pendingCount = toks[k].value; havePending = true; k++; continue; }
      item.push_back(w);
      k++;
    }
    flushItem();
    return k;
  }

  // "for 300 children" -> capacity ; "for a family of four" -> purpose text ; "for sitting on" -> purpose text
  static std::size_t readFor(const std::vector<Tok>& toks, std::size_t k, IntentDocument& d) {
    if (k < toks.size() && toks[k].number && k + 1 < toks.size() && !lengthUnits().count(toks[k + 1].text)) {
      d.quantities.push_back(Json{{"kind", "capacity"}, {"count", toks[k].value}, {"of", toks[k + 1].text}});
      d.purpose = "for " + numberText(toks[k].value) + " " + toks[k + 1].text;
      return k + 2;
    }
    std::string text;
    while (k < toks.size() && toks[k].text != "," && toks[k].text != "with" && toks[k].text != "that" && toks[k].text != "which" && toks[k].text != "and") {
      if (!text.empty()) text += ' ';
      text += toks[k].text; k++;
    }
    if (!text.empty()) d.purpose = "for " + text;
    return k;
  }

  // "that holds twenty thousand people" ; "that extends and retracts" ; "which opens and closes"
  static std::size_t readRelativeClause(const std::vector<Tok>& toks, std::size_t k, IntentDocument& d) {
    std::vector<std::string> motions;
    while (k < toks.size() && toks[k].text != "," && toks[k].text != "with" && toks[k].text != "for" && toks[k].text != "show" && toks[k].text != "showing" && toks[k].text != "hide" && toks[k].text != "at") {
      const std::string& w = toks[k].text;
      if ((w == "holds" || w == "hold" || w == "seats" || w == "seat" || w == "carries" || w == "carry" || w == "fits" || w == "fit" || w == "takes" || w == "accommodates") && k + 1 < toks.size() && toks[k + 1].number) {
        const std::string of = k + 2 < toks.size() ? toks[k + 2].text : std::string("people");
        d.quantities.push_back(Json{{"kind", "capacity"}, {"count", toks[k + 1].value}, {"of", of}});
        if (d.purpose.empty()) d.purpose = "for " + numberText(toks[k + 1].value) + " " + of;
        k += 3; continue;
      }
      if (const Motion* m = motionVerb(w)) { motions.push_back(w); addMotion(d, d.head.empty() ? d.subject : d.head, m->base); k++; continue; }
      if (w == "and" || isStopWord(w)) { k++; continue; }
      d.unrecognised.push_back(w); k++;
    }
    // two opposed motions describe two states worth looking at
    if (motions.size() >= 2) for (const auto& w : motions) if (const Motion* m = motionVerb(w)) addState(d, m->state);
    return k;
  }

  // "at 5000 rpm"
  static std::size_t readRate(const std::vector<Tok>& toks, std::size_t k, IntentDocument& d) {
    if (k + 1 < toks.size() && rateUnits().count(toks[k + 1].text)) {
      d.quantities.push_back(Json{{"kind", "rate"}, {"value", toks[k].value}, {"unit", toks[k + 1].text}});
      d.temporal_expectations.push_back("how it behaves at " + numberText(toks[k].value) + " " + toks[k + 1].text);
      return k + 2;
    }
    return readDimension(toks, k, d);
  }

  // "[about] 45 cm high" ; "45 centimetres tall" ; "2 m in diameter" ; "a height of 45 cm"
  static std::size_t readDimension(const std::vector<Tok>& toks, std::size_t k, IntentDocument& d) {
    std::size_t start = k;
    bool approx = false;
    if (k < toks.size() && isApprox(toks[k].text)) { approx = true; k++; }
    if (k >= toks.size() || !toks[k].number) return start;
    if (k + 1 >= toks.size()) return start;
    auto unit = lengthUnits().find(toks[k + 1].text);
    if (unit == lengthUnits().end()) return start;
    const double metres = toks[k].value * unit->second;
    std::string measure = "size";
    std::size_t next = k + 2;
    if (next < toks.size()) {
      auto dw = dimensionWords().find(toks[next].text);
      if (dw != dimensionWords().end()) { measure = dw->second; next++; }
      else if (toks[next].text == "in" && next + 1 < toks.size()) {
        auto dw2 = dimensionWords().find(toks[next + 1].text);
        if (dw2 != dimensionWords().end()) { measure = dw2->second; next += 2; }
      }
    }
    std::string text;
    for (std::size_t n = start; n < next; ++n) { if (!text.empty()) text += ' '; text += toks[n].text; }
    d.dimensions.push_back(Json{{"measure", measure}, {"value_m", metres}, {"approximate", approx}, {"text", text}});
    return next;
  }

  // "hide the soft tissue" ; "without the roof" ; "only the skeleton"
  static std::size_t readVisibility(const std::vector<Tok>& toks, std::size_t k, bool visible, IntentDocument& d) {
    std::vector<std::string> words;
    while (k < toks.size() && toks[k].text != "," && toks[k].text != "and" && toks[k].text != "with" && toks[k].text != "for") {
      if (!determiners().count(toks[k].text)) words.push_back(toks[k].text);
      k++;
    }
    if (words.empty()) return k;
    std::string name;
    for (std::size_t n = 0; n < words.size(); ++n) { if (n) name += ' '; name += (n + 1 == words.size() ? singular(words[n]) : words[n]); }
    d.visibility.push_back(Json{{"part", name}, {"visible", visible}});
    return k;
  }

  // "show it empty and full" ; "show the school empty and occupied" ; "show how it behaves" ; "show it under construction and finished"
  static std::size_t readShow(const std::vector<Tok>& toks, std::size_t k, IntentDocument& d) {
    if (k < toks.size() && toks[k].text == "how") {
      d.temporal_expectations.push_back("how it behaves over time");
      d.behaviours.push_back("behaves over time");
      while (k < toks.size() && toks[k].text != "at" && toks[k].text != "," && toks[k].text != "with") k++;
      return k;
    }
    std::vector<std::string> pending;
    while (k < toks.size() && toks[k].text != "with" && toks[k].text != "for" && toks[k].text != "hide" && toks[k].text != "at") {
      const std::string& w = toks[k].text;
      if (w == "under" && k + 1 < toks.size()) { addState(d, "under " + toks[k + 1].text); k += 2; continue; }
      if (stateWords().count(w)) { addState(d, w); k++; continue; }
      if (const Motion* m = motionVerb(w)) { if (w.size() > 3 && w.compare(w.size() - 3, 3, "ing") == 0) addMotion(d, pending.empty() ? (d.head.empty() ? d.subject : d.head) : singular(pending.back()), m->base); k++; continue; }
      if (w == "and" || w == "," || w == "it" || w == "them" || determiners().count(w) || w == "states" || w == "state" || w == "both") { k++; continue; }
      pending.push_back(w); k++;
    }
    return k;
  }

  static std::string numberText(double v) {
    if (std::fabs(v - std::round(v)) < 1e-9) return std::to_string(static_cast<long long>(std::llround(v)));
    std::string s = std::to_string(v);
    while (s.size() > 1 && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
  }

  static void finish(IntentDocument& d) {
    if (d.subject.empty()) { d.confidence = 0.0; return; }
    if (d.purpose.empty()) d.purpose = "to have a " + d.subject + " as described";
    // scale reads back what was said about size
    std::vector<std::string> scaleBits;
    for (const auto& s : d.descriptors) if (sizeWords().count(s)) scaleBits.push_back(s);
    for (const auto& dim : d.dimensions) scaleBits.push_back(dim.value("text", std::string{}));
    for (const auto& q : d.quantities) if (q.value("kind", std::string{}) == "capacity") scaleBits.push_back(numberText(q.value("count", 0.0)) + " " + q.value("of", std::string{}));
    for (std::size_t k = 0; k < scaleBits.size(); ++k) { if (k) d.scale += ", "; d.scale += scaleBits[k]; }
    if (d.dimensions.empty()) {
      d.missing_information.push_back("the overall size");
      d.assumptions.push_back("sizes not given are set to sensible defaults for a " + d.subject);
    }
    if (d.materials.empty()) d.assumptions.push_back("no material was named, so a plain one is used");
    // confidence: how much of the sentence was placed
    double c = 0.45;
    if (!d.dimensions.empty()) c += 0.12;
    if (!d.quantities.empty()) c += 0.12;
    if (!d.materials.empty()) c += 0.08;
    if (!d.requested_parts.empty()) c += 0.08;
    if (!d.motions.empty() || !d.states.empty()) c += 0.08;
    c -= 0.12 * static_cast<double>(d.unrecognised.size());
    d.confidence = std::min(0.95, std::max(0.05, c));
  }
};

}  // namespace nexa::intent
