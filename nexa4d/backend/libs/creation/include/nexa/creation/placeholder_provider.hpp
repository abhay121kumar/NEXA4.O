// nexa::creation — the placeholder assembly provider.
//
// This provider has no knowledge of anything. It repeats the parts the sentence already named, laid out on a
// deterministic grid at a placeholder size, and it must never be mistaken for creation.
//
// It was called GenericAssemblyProvider, and that name did real damage: a breadth proof registered it, drove eight
// categories through it, and reported "8 of 8" - while the shipped application and the CLI registered only the
// hand-written Stool template and could not make any of those eight. The name described the pipeline being
// domain-neutral, which is true, and was read as the product being able to create, which is false. Everything a
// person would call knowledge - what an engine is made of, how big a chair is, which parts move - comes from the
// person's own sentence or from nowhere at all.
//
// It stays because a coarse structure is worth showing while real creation is being built, and because it is a
// useful comparison baseline. It is not in the default registry, and its output may not count towards breadth,
// creation quality, or any product acceptance gate.
//
// Everything it builds comes from the intent's own words:
//
//   requested_parts   -> one part each, under the requested thing
//   relationships     -> a link, when both ends name parts that exist
//   motions           -> a motion on the named part, with its variable and parameters
//   states            -> named states, spread evenly across the timeline
//
// What it refuses to do is invent. It does not know how big a chair is, so it lays parts out on a deterministic grid
// at a placeholder size and says so in the plan's assumptions. It does not parse prose into motion: a motion has to
// arrive as structure. Anything it cannot carry is written into the plan's limitations, where the person can see it.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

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

class PlaceholderAssemblyProvider final : public IPlanningProvider {
 public:
  CapabilityDescriptor describe() const override {
    return {"placeholder-assembly", "1",
            {"semantic-parts", "links", "named-states", "structured-motion", "progressive"},
            true, true};
  }

  // Suitability is judged on the shape of the request, never on what the thing is. A request with a subject and
  // named parts is squarely in scope; a subject alone can still be made as one thing; without a subject, nothing.
  double suitability(const IntentDocument& intent) const override {
    if (intent.subject.empty() || intent.purpose.empty()) return 0.0;
    if (!intent.requested_parts.empty()) return 0.6;
    return 0.35;
  }

  PlanResult plan(const IntentDocument& intent) override {
    if (intent.subject.empty()) return {false, {}, "NO_SUBJECT", "the request does not say what to make"};
    keys_.clear();   // owner-found defect 2026-09-07: part keys from a previous plan leaked into the next one
    CreationPlan p;
    p.purpose = intent.purpose;
    p.strategy = "parametric-assembly";

    p.entities.push_back({"root", intent.subject, "physical.assembly", "",
                          Json{{"bounding", boundingFor(intent.requested_parts.size())}}});

    std::size_t index = 0;
    for (const auto& part : intent.requested_parts) {
      const std::string key = "part_" + std::to_string(index);
      p.entities.push_back({key, part, "physical.part", "root", componentsFor(index)});
      keys_.push_back({key, part});
      index++;
    }

    for (const auto& text : intent.relationships) {
      const auto ends = endpointsIn(text);
      if (ends.size() < 2) { p.limitations.push_back("I could not tell which parts this connects: " + text); continue; }
      p.relations.push_back({"related", ends[0], ends[1], Json{{"described_as", text}}});
    }

    p.behaviours = Json::array();
    if (intent.motions.is_array())
      for (const Json& m : intent.motions) {
        if (!m.is_object()) continue;
        const std::string part = m.value("part", std::string{});
        const std::string key = keyForPart(part);
        if (key.empty()) { p.limitations.push_back("I could not find the part this motion belongs to: " + part); continue; }
        Json behaviour{{"target_key", key},
                       {"type", m.value("type", std::string("Rotate"))},
                       {"state_var", m.value("variable", std::string("phase"))},
                       {"initial", m.value("initial", 0.0)}};
        behaviour["params"] = m.contains("params") && m.at("params").is_object() ? m.at("params") : Json::object();
        p.behaviours.push_back(behaviour);
      }

    // Behaviour described only in words is not turned into motion: saying so is more use than guessing.
    for (const auto& text : intent.behaviours)
      p.limitations.push_back("I have not made this happen yet, it is only described: " + text);

    if (!intent.states.empty()) {
      Json states = Json::array();
      const double step = 10.0;
      for (std::size_t i = 0; i < intent.states.size(); ++i)
        states.push_back({{"name", intent.states[i]}, {"t", static_cast<double>(i) * step}});
      p.timeline = Json{{"duration_s", static_cast<double>(intent.states.size()) * step}, {"states", states}};
    }

    p.assumptions.push_back("Part sizes are placeholders until you tell me the dimensions.");
    p.assumptions.push_back("Parts are laid out on a grid, not arranged the way the real thing is arranged.");
    for (const auto& a : intent.assumptions) p.assumptions.push_back(a);
    for (const auto& missing : intent.missing_information) p.limitations.push_back("I still need to know: " + missing);
    return {true, p, {}, {}};
  }

 private:
  struct PartKey { std::string key, text; };

  static Json boundingFor(std::size_t parts) {
    const double side = 0.6 + 0.25 * static_cast<double>(parts);
    return Json{{"x", side}, {"y", side}, {"z", 0.8}};
  }

  // A deterministic grid at a placeholder size. Not a claim about the real thing's shape, and recorded as such.
  static Json componentsFor(std::size_t index) {
    const int columns = 5;
    const double x = -0.6 + 0.3 * static_cast<double>(index % columns);
    const double y = 0.3 * static_cast<double>(index / columns);
    return Json{{"geometry", {{"primitive", "box"}, {"x", 0.2}, {"y", 0.2}, {"z", 0.2}}},
                {"material", {{"name", "placeholder"}}},
                {"placement", {{"x", x}, {"y", y}, {"z", 0.0}}}};
  }

  static std::string fold(const std::string& in) {
    std::string out;
    for (unsigned char c : in) if (std::isalnum(c)) out += static_cast<char>(std::tolower(c)); else out += ' ';
    return out;
  }

  std::string keyForPart(const std::string& text) const {
    const std::string want = fold(text);
    for (const auto& k : keys_) if (fold(k.text) == want) return k.key;
    for (const auto& k : keys_) {
      const std::string have = fold(k.text);
      if (!have.empty() && want.find(have) != std::string::npos) return k.key;
    }
    return {};
  }

  // Which planned parts a sentence mentions, in the order they appear. Structural text matching, not understanding.
  std::vector<std::string> endpointsIn(const std::string& text) const {
    const std::string folded = fold(text);
    std::vector<std::pair<std::size_t, std::string>> hits;
    for (const auto& k : keys_) {
      const std::string have = fold(k.text);
      if (have.empty()) continue;
      const std::size_t at = folded.find(have);
      if (at != std::string::npos) hits.push_back({at, k.key});
    }
    std::sort(hits.begin(), hits.end());
    std::vector<std::string> out;
    for (const auto& hit : hits) if (std::find(out.begin(), out.end(), hit.second) == out.end()) out.push_back(hit.second);
    return out;
  }

  std::vector<PartKey> keys_;
};

}  // namespace nexa::creation
