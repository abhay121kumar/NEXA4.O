#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

#include "nexa/foundation/serialization.hpp"

namespace nexa::intent {

using nexa::foundation::Json;

struct IntentDocument {
  std::string schema = "nexa.intent.v1";
  std::string source_prompt;
  std::string subject;
  std::string purpose;
  std::string scale;
  std::vector<std::string> requested_parts;
  std::vector<std::string> relationships;
  std::vector<std::string> behaviours;
  std::vector<std::string> temporal_expectations;
  std::vector<std::string> assumptions;
  std::vector<std::string> missing_information;
  std::vector<std::string> limitations;
  // "make it taller", "make it house without roof": the sentence talks about something that already exists, so it is
  // a change to that thing, not a request to make one. Kept as a flag (and said in `limitations`) so the application
  // can hand such a sentence to the reader of changes instead of refusing it as a request (2026-10-14).
  bool about_existing_thing = false;
  double confidence = 0.0;
  // Optional structure a model may return alongside the words, so motion and named states do not have to be guessed
  // back out of prose. Both are absent from older documents and neither is required.
  //   motions: [{"part": "crankshaft", "type": "Rotate", "variable": "angle_deg", "params": {"rate_deg_per_s": 720}}]
  //   states:  ["under construction", "in use"]
  Json motions = Json::array();
  std::vector<std::string> states;
  // Structure the built-in interpreter extracts from the sentence itself (a model may return the same shape):
  //   head:        the head noun of what is asked for, singular: "stool", "van", "bone"
  //   context:     what the head belongs to when the sentence says "X of Y": "human hand"
  //   descriptors: ordinary adjectives kept for the provider: ["simple", "small", "modern", "round"]
  //   materials:   ["wood"]
  //   quantities:  [{"kind":"part-count","part":"leg","count":3}, {"kind":"capacity","count":300,"of":"children"},
  //                 {"kind":"rate","value":5000,"unit":"rpm"}]
  //   dimensions:  [{"measure":"height","value_m":0.45,"approximate":true,"text":"about 45 cm high"}]
  //   visibility:  [{"part":"soft tissue","visible":false}]
  //   unrecognised: words the interpreter could not place, so nobody has to guess what was ignored
  std::string head, context;
  std::vector<std::string> descriptors, materials, unrecognised;
  Json quantities = Json::array(), dimensions = Json::array(), visibility = Json::array();

  Json toJson(bool include_source_prompt = true) const {
    Json j{{"schema", schema}, {"subject", subject}, {"purpose", purpose}, {"scale", scale},
           {"requested_parts", requested_parts}, {"relationships", relationships},
           {"behaviours", behaviours}, {"temporal_expectations", temporal_expectations},
           {"assumptions", assumptions}, {"missing_information", missing_information},
           {"limitations", limitations}, {"confidence", confidence},
           {"motions", motions}, {"states", states},
           {"head", head}, {"context", context}, {"descriptors", descriptors}, {"materials", materials},
           {"quantities", quantities}, {"dimensions", dimensions}, {"visibility", visibility},
           {"unrecognised", unrecognised}};
    if (include_source_prompt) j["source_prompt"] = source_prompt;
    if (about_existing_thing) j["about_existing_thing"] = true;   // only when set: every other document's JSON stays as it was
    return j;
  }

  static IntentDocument fromJson(const Json& j, std::string prompt) {
    IntentDocument d;
    d.source_prompt = std::move(prompt);
    d.schema = j.value("schema", "");
    d.subject = j.value("subject", "");
    d.purpose = j.value("purpose", "");
    d.scale = j.value("scale", "");
    auto strings = [&j](const char* key) {
      if (!j.contains(key) || !j.at(key).is_array()) return std::vector<std::string>{};
      return j.at(key).get<std::vector<std::string>>();
    };
    d.requested_parts = strings("requested_parts");
    d.relationships = strings("relationships");
    d.behaviours = strings("behaviours");
    d.temporal_expectations = strings("temporal_expectations");
    d.assumptions = strings("assumptions");
    d.missing_information = strings("missing_information");
    d.limitations = strings("limitations");
    d.about_existing_thing = j.value("about_existing_thing", false);
    d.confidence = j.value("confidence", 0.0);
    if (j.contains("motions") && j.at("motions").is_array()) d.motions = j.at("motions");
    d.states = strings("states");
    d.head = j.value("head", "");
    d.context = j.value("context", "");
    d.descriptors = strings("descriptors");
    d.materials = strings("materials");
    d.unrecognised = strings("unrecognised");
    if (j.contains("quantities") && j.at("quantities").is_array()) d.quantities = j.at("quantities");
    if (j.contains("dimensions") && j.at("dimensions").is_array()) d.dimensions = j.at("dimensions");
    if (j.contains("visibility") && j.at("visibility").is_array()) d.visibility = j.at("visibility");
    return d;
  }

  std::vector<std::string> validate() const {
    std::vector<std::string> errors;
    if (schema != "nexa.intent.v1") errors.push_back("UNSUPPORTED_INTENT_SCHEMA");
    if (source_prompt.empty()) errors.push_back("EMPTY_SOURCE_PROMPT");
    if (subject.empty()) errors.push_back("MISSING_SUBJECT");
    if (purpose.empty()) errors.push_back("MISSING_PURPOSE");
    if (confidence < 0.0 || confidence > 1.0) errors.push_back("CONFIDENCE_OUT_OF_RANGE");
    return errors;
  }

  // Semantic projection excludes wording so paraphrases can be compared without pretending their text is equal.
  // Two paraphrases of one request rarely produce the same ordering, casing or spacing, and their confidence
  // numbers differ, so none of that may decide equivalence: fields are normalised and collections are compared as
  // sets. What remains is the request itself.
  // "scale" is display text ("about 45 cm high" and "about 45 centimetres tall" are the same request), so it is
  // not part of the meaning; the structured dimensions are. Object arrays are compared as sets of their contents.
  std::string semanticCanonical() const {
    Json j{{"schema", schema}, {"subject", normalise(subject)}, {"head", normalise(head)}, {"context", normalise(context)},
           {"purpose", normalise(purpose)}, {"requested_parts", normaliseAll(requested_parts)},
           {"relationships", normaliseAll(relationships)}, {"behaviours", normaliseAll(behaviours)},
           {"temporal_expectations", normaliseAll(temporal_expectations)},
           {"assumptions", normaliseAll(assumptions)}, {"missing_information", normaliseAll(missing_information)},
           {"limitations", normaliseAll(limitations)}, {"motions", sortedDumps(motions)}, {"states", normaliseAll(states)},
           {"descriptors", normaliseAll(descriptors)}, {"materials", normaliseAll(materials)},
           {"quantities", sortedDumps(quantities)}, {"dimensions", sortedDumps(dimensions)}, {"visibility", sortedDumps(visibility)}};
    return j.dump();
  }

  bool equivalentTo(const IntentDocument& other) const { return semanticCanonical() == other.semanticCanonical(); }

  // Plain-language account of what the system understood, what it assumed and what it still does not know.
  // Ordinary words only: no field names, no types, no engineering vocabulary.
  std::vector<std::string> explanation() const {
    std::vector<std::string> lines;
    if (!subject.empty()) lines.push_back("You asked for: " + subject + ".");
    if (!purpose.empty()) lines.push_back("What it is for: " + purpose + ".");
    if (!scale.empty()) lines.push_back("How big: " + scale + ".");
    if (!requested_parts.empty()) lines.push_back("Parts I will include: " + join(requested_parts) + ".");
    if (!descriptors.empty()) lines.push_back("Described as: " + join(descriptors) + ".");
    if (!materials.empty()) lines.push_back("Made of: " + join(materials) + ".");
    for (const auto& q : quantities) {
      if (!q.is_object()) continue;
      const std::string kind = q.value("kind", std::string{});
      if (kind == "part-count") lines.push_back("How many: " + numberText(q.value("count", 0.0)) + " " + plural(q.value("part", std::string{}), q.value("count", 0.0)) + ".");
      else if (kind == "capacity") lines.push_back("Room for: " + numberText(q.value("count", 0.0)) + " " + q.value("of", std::string{}) + ".");
      else if (kind == "rate") lines.push_back("Running at: " + numberText(q.value("value", 0.0)) + " " + q.value("unit", std::string{}) + ".");
    }
    for (const auto& m : motions) {
      if (!m.is_object() || !m.contains("verb")) continue;
      lines.push_back("What moves: the " + m.value("part", std::string("thing")) + " will " + m.value("verb", std::string{}) + ".");
    }
    for (const auto& v : visibility) {
      if (!v.is_object()) continue;
      lines.push_back(std::string(v.value("visible", true) ? "Shown: " : "Hidden: ") + v.value("part", std::string{}) + ".");
    }
    if (!states.empty()) lines.push_back("You can look at it: " + join(states) + ".");
    if (!unrecognised.empty()) lines.push_back("I did not understand these words: " + join(unrecognised) + ".");
    if (!relationships.empty()) lines.push_back("How the parts go together: " + join(relationships) + ".");
    if (!behaviours.empty()) lines.push_back("What it should do: " + join(behaviours) + ".");
    if (!temporal_expectations.empty()) lines.push_back("What you will see over time: " + join(temporal_expectations) + ".");
    if (!assumptions.empty()) lines.push_back("I assumed: " + join(assumptions) + ". Tell me if any of that is wrong.");
    if (!missing_information.empty()) lines.push_back("I still need to know: " + join(missing_information) + ".");
    if (!limitations.empty()) lines.push_back("I cannot do this part yet: " + join(limitations) + ".");
    return lines;
  }

  std::string explanationText() const {
    std::string out;
    for (const auto& l : explanation()) { out += l; out += '\n'; }
    return out;
  }

 private:
  static std::vector<std::string> sortedDumps(const Json& array) {
    std::vector<std::string> out;
    if (array.is_array()) for (const auto& item : array) {
      Json copy = item;
      if (copy.is_object()) copy.erase("text");   // how it was said, not what was meant
      out.push_back(normalise(copy.dump()));
    }
    std::sort(out.begin(), out.end());
    return out;
  }
  static std::string numberText(double v) {
    if (std::fabs(v - std::round(v)) < 1e-9) return std::to_string(static_cast<long long>(std::llround(v)));
    std::string s = std::to_string(v);
    while (s.size() > 1 && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
  }
  static std::string plural(const std::string& noun, double count) {
    if (std::fabs(count - 1.0) < 1e-9 || noun.empty()) return noun;
    if (noun.back() == 's' || noun.back() == 'x') return noun + "es";
    if (noun.size() > 1 && noun.back() == 'y' && std::string("aeiou").find(noun[noun.size() - 2]) == std::string::npos) return noun.substr(0, noun.size() - 1) + "ies";
    return noun + "s";
  }
  static std::string normalise(const std::string& in) {
    std::string out; bool space = false;
    for (unsigned char c : in) {
      if (std::isspace(c)) { space = !out.empty(); continue; }
      if (space) { out += ' '; space = false; }
      out += static_cast<char>(std::tolower(c));
    }
    return out;
  }
  static std::vector<std::string> normaliseAll(const std::vector<std::string>& in) {
    std::vector<std::string> out;
    out.reserve(in.size());
    for (const auto& s : in) out.push_back(normalise(s));
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
    return out;
  }
  static std::string join(const std::vector<std::string>& in) {
    std::string out;
    for (std::size_t i = 0; i < in.size(); ++i) {
      if (i) out += (i + 1 == in.size() ? " and " : ", ");
      out += in[i];
    }
    return out;
  }
};

}  // namespace nexa::intent
