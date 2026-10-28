// nexa::creation — parametric object templates: where knowledge of physical things lives.
//
// The roadmap puts it this way: the planner is domain-neutral, and special knowledge lives in replaceable capability
// providers. A template is exactly one such piece of knowledge. It knows what a stool is made of, how its parts sit,
// which sizes make sense, how one size drives another, and how the thing goes together over time. It reads the
// person's request through the intent document: the height they asked for, how many legs, what material, whether
// they said "round" or "square". Where they said nothing it uses a sensible default and writes that down as an
// assumption, so nothing is silently invented.
//
// The core never asks "is this a stool?". The template says which words it answers to; the provider picks the
// template that answers; everything downstream sees only a plan.
#pragma once

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "nexa/intent/document.hpp"
#include "nexa/planning/capability.hpp"

namespace nexa::creation {

using nexa::foundation::Json;
using nexa::intent::IntentDocument;
using nexa::planning::CapabilityDescriptor;
using nexa::planning::CreationPlan;
using nexa::planning::IPlanningProvider;
using nexa::planning::PlanResult;
using nexa::planning::PlannedEntity;
using nexa::planning::PlannedRelation;

constexpr double kPi = 3.14159265358979323846;
inline double rad(double deg) { return deg * kPi / 180.0; }

// One number a template needs. "from" says where in the request it may come from:
//   "dimension:height"      a stated dimension of that measure (metres), for the thing as a whole
//   "dimension:diameter|width" the first of several measures that was stated
//   "dimension:diameter|width@seat" also accepts that measure when it was stated for the named part
//   "count:leg"             a part count for that part
struct ParameterSpec {
  std::string name;
  double value = 0.0;            // the default
  double min = 0.0, max = 0.0;   // sensible physical range; a request outside it is brought inside and said so
  std::string from;
  bool integer = false;
  std::string unit = "m";        // for wording only
};

struct ResolvedParameters {
  std::map<std::string, double> values;
  std::string material;
  std::vector<std::string> assumptions;   // defaults used, in ordinary words
  std::vector<std::string> adjustments;   // requests brought inside a sensible range, in ordinary words
  double value(const std::string& name) const { auto it = values.find(name); return it == values.end() ? 0.0 : it->second; }
  bool has(const std::string& name) const { return values.count(name) != 0; }
};

class IObjectTemplate {
 public:
  virtual ~IObjectTemplate() = default;
  virtual std::string name() const = 0;                          // "stool"
  virtual std::vector<std::string> answersTo() const = 0;        // head nouns this template makes
  virtual std::vector<ParameterSpec> parameters() const = 0;
  virtual std::string defaultMaterial() const = 0;
  virtual std::vector<std::string> knownParts() const = 0;       // parts a person may ask for by name
  virtual void build(const ResolvedParameters& p, const IntentDocument& intent, CreationPlan& plan) const = 0;
};

// Ordinary material names to a colour the renderer can show. Colour is presentation; the name is what is stored.
inline Json colourFor(const std::string& material) {
  static const std::map<std::string, std::vector<double>> table = {
    {"wood", {0.72, 0.53, 0.32}}, {"oak", {0.76, 0.60, 0.42}}, {"pine", {0.85, 0.72, 0.50}}, {"teak", {0.60, 0.42, 0.26}},
    {"walnut", {0.42, 0.30, 0.20}}, {"steel", {0.62, 0.64, 0.66}}, {"iron", {0.35, 0.36, 0.38}}, {"metal", {0.66, 0.67, 0.70}},
    {"aluminium", {0.78, 0.80, 0.82}}, {"brass", {0.78, 0.62, 0.30}}, {"copper", {0.72, 0.45, 0.30}}, {"titanium", {0.60, 0.62, 0.66}},
    {"plastic", {0.85, 0.85, 0.88}}, {"glass", {0.36, 0.50, 0.62}}, {"concrete", {0.62, 0.62, 0.60}}, {"stone", {0.55, 0.54, 0.50}},
    {"brick", {0.62, 0.32, 0.24}}, {"marble", {0.92, 0.92, 0.90}}, {"leather", {0.40, 0.25, 0.15}}, {"fabric", {0.55, 0.50, 0.60}},
    {"rubber", {0.15, 0.15, 0.16}}, {"carbon fibre", {0.18, 0.18, 0.20}}, {"bone", {0.92, 0.88, 0.78}}, {"plain", {0.75, 0.75, 0.75}},
    {"tile", {0.62, 0.32, 0.26}}, {"shingle", {0.35, 0.30, 0.28}}, {"asphalt", {0.25, 0.25, 0.27}}, {"plaster", {0.93, 0.90, 0.85}},
    {"render", {0.90, 0.88, 0.82}}, {"timber", {0.70, 0.52, 0.32}},
    // inside the home (2026-10-27): the colours a person reads a system by - cold water blue, waste grey-brown, a
    // cable orange - and the colours of what is in a room
    {"water", {0.16, 0.42, 0.88}}, {"waste", {0.44, 0.38, 0.33}}, {"cable", {0.92, 0.42, 0.08}}, {"pvc", {0.60, 0.60, 0.62}},
    {"skin", {0.87, 0.70, 0.56}}, {"cloth", {0.30, 0.42, 0.62}}, {"linen", {0.93, 0.92, 0.86}}, {"white", {0.95, 0.95, 0.95}},
    // the second pass (2026-10-28): a floor tile that is not a roof tile, and a lamp that glows while looking inside
    {"ceramic", {0.80, 0.82, 0.80}}, {"lamp", {0.98, 0.95, 0.85}}};
  auto it = table.find(material);
  const auto& c = it == table.end() ? table.at("plain") : it->second;
  return Json::array({c[0], c[1], c[2]});
}

// Placement helpers used by templates. Metres and degrees.
inline Json placement(double x, double y, double z, double rotX = 0.0, double rotY = 0.0, double rotZ = 0.0) {
  return Json{{"x", x}, {"y", y}, {"z", z}, {"rotation", Json::array({rotX, rotY, rotZ})}};
}
inline Json cylinder(double radius, double height) { return Json{{"primitive", "cylinder"}, {"radius", radius}, {"height", height}}; }
inline Json box(double x, double y, double z) { return Json{{"primitive", "box"}, {"x", x}, {"y", y}, {"z", z}}; }
inline Json torus(double major, double minor) { return Json{{"primitive", "torus"}, {"major_radius", major}, {"minor_radius", minor}}; }
inline Json material(const std::string& name) { return Json{{"name", name}, {"color", colourFor(name)}}; }
inline Json dependency(const std::string& sourceKey, const std::string& sourcePath, const std::string& dependentKey,
                       const std::string& dependentPath, double factor, double offset) {
  return Json{{"source_key", sourceKey}, {"source_path", sourcePath}, {"dependent_key", dependentKey},
              {"dependent_path", dependentPath}, {"factor", factor}, {"offset", offset}};
}
inline Json keyframe(const std::string& targetKey, double t, const std::string& var, double value) {
  return Json{{"target_key", targetKey}, {"t", t}, {"var", var}, {"value", value}};
}
inline Json namedState(const std::string& name, double t) { return Json{{"name", name}, {"t", t}}; }

inline std::string numberWords(double v, const std::string& unit) {
  std::string s;
  if (unit == "m") {
    if (v < 1.0) { s = std::to_string(static_cast<int>(std::llround(v * 100.0))) + " cm"; }
    else { s = std::to_string(v); while (s.size() > 1 && s.back() == '0') s.pop_back(); if (s.back() == '.') s.pop_back(); s += " m"; }
  } else {
    s = std::to_string(static_cast<int>(std::llround(v)));
    if (!unit.empty()) s += " " + unit;
  }
  return s;
}

// The provider: picks the template that answers to the head noun, resolves its numbers from the request, builds.
class TemplateProvider final : public IPlanningProvider {
 public:
  void add(std::shared_ptr<IObjectTemplate> t) { templates_.push_back(std::move(t)); }
  std::size_t size() const { return templates_.size(); }

  CapabilityDescriptor describe() const override {
    std::vector<std::string> features = {"parametric-assembly", "real-geometry", "dependency-rules", "assembly-sequence"};
    for (const auto& t : templates_) features.push_back("object:" + t->name());
    return {"parametric-templates", "1", features, true, true};
  }

  // Suitability is whether a template answers to what was asked for. The head noun decides; the subject phrase is
  // a fallback ("bar stool" answers to "stool"). Nothing here knows what any of the words mean.
  double suitability(const IntentDocument& intent) const override {
    return find(intent) ? 0.9 : 0.0;
  }

  PlanResult plan(const IntentDocument& intent) override {
    const IObjectTemplate* t = find(intent);
    if (!t) return {false, {}, "CAPABILITY_UNAVAILABLE", "I do not know how to make a " + (intent.subject.empty() ? std::string("thing like that") : intent.subject) + " yet"};
    ResolvedParameters p = resolve(*t, intent);
    CreationPlan plan;
    plan.purpose = intent.purpose;
    plan.strategy = "parametric-assembly";
    t->build(p, intent, plan);
    for (const auto& a : p.assumptions) plan.assumptions.push_back(a);
    for (const auto& a : p.adjustments) plan.assumptions.push_back(a);
    // parts asked for that this template cannot make are said, not dropped
    const auto known = t->knownParts();
    for (const auto& part : intent.requested_parts) {
      bool ok = false;
      for (const auto& k : known) if (k == part || k + "s" == part || part.find(k) != std::string::npos) ok = true;
      if (!ok) plan.limitations.push_back("I do not know how to add a " + part + " to a " + t->name() + " yet");
    }
    for (const auto& w : intent.unrecognised) plan.limitations.push_back("I did not understand the word \"" + w + "\"");
    return {true, plan, {}, {}};
  }

 private:
  const IObjectTemplate* find(const IntentDocument& intent) const {
    const std::string head = intent.head.empty() ? intent.subject : intent.head;
    if (head.empty()) return nullptr;
    for (const auto& t : templates_) for (const auto& word : t->answersTo()) if (word == head) return t.get();
    for (const auto& t : templates_) for (const auto& word : t->answersTo()) {
      // "bar stool" -> the last word is the thing
      const std::string& s = intent.subject;
      if (s.size() >= word.size() && s.compare(s.size() - word.size(), word.size(), word) == 0) return t.get();
    }
    return nullptr;
  }

  static ResolvedParameters resolve(const IObjectTemplate& t, const IntentDocument& intent) {
    ResolvedParameters out;
    for (const ParameterSpec& spec : t.parameters()) {
      double v = spec.value;
      bool stated = false;
      if (spec.from.rfind("dimension:", 0) == 0) {
        // several measures may be accepted, separated by |; "@part" also accepts a size stated for that part
        std::string measures = spec.from.substr(10);
        std::string part;
        if (const std::size_t at = measures.find('@'); at != std::string::npos) { part = measures.substr(at + 1); measures.erase(at); }
        std::size_t start = 0;
        while (!stated && start <= measures.size()) {
          const std::size_t bar = measures.find('|', start);
          const std::string measure = measures.substr(start, bar == std::string::npos ? std::string::npos : bar - start);
          for (const auto& d : intent.dimensions) {
            const std::string forPart = d.value("part", std::string{});
            if (d.value("measure", std::string{}) == measure && (forPart.empty() || forPart == part)) { v = d.value("value_m", v); stated = true; break; }
          }
          if (bar == std::string::npos) break;
          start = bar + 1;
        }
      } else if (spec.from.rfind("count:", 0) == 0) {
        const std::string part = spec.from.substr(6);
        for (const auto& q : intent.quantities)
          if (q.value("kind", std::string{}) == "part-count" && q.value("part", std::string{}) == part) { v = q.value("count", v); stated = true; break; }
      }
      if (spec.integer) v = std::round(v);
      if (spec.max > spec.min) {
        if (v < spec.min) { out.adjustments.push_back("a " + t.name() + " cannot have " + spec.name + " of " + numberWords(v, spec.unit) + "; I used " + numberWords(spec.min, spec.unit)); v = spec.min; }
        if (v > spec.max) { out.adjustments.push_back("a " + t.name() + " cannot have " + spec.name + " of " + numberWords(v, spec.unit) + "; I used " + numberWords(spec.max, spec.unit)); v = spec.max; }
      }
      if (!stated && !spec.from.empty()) out.assumptions.push_back("you did not say the " + spec.name + ", so I used " + numberWords(v, spec.unit));
      out.values[spec.name] = v;
    }
    out.material = intent.materials.empty() ? t.defaultMaterial() : intent.materials.front();
    if (intent.materials.empty()) out.assumptions.push_back("you did not name a material, so I used " + t.defaultMaterial());
    return out;
  }

  std::vector<std::shared_ptr<IObjectTemplate>> templates_;
};

}  // namespace nexa::creation
