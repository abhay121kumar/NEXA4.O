// A stool: a seat on splayed legs, with a foot ring when it is tall enough to want one.
//
// Everything here is a consequence of a few numbers. Height, seat size, leg count and splay angle decide where each
// part sits and how long it is, and the same arithmetic is written into the plan as dependency rules, so changing the
// height later moves the seat, lengthens the legs and re-sizes the ring in one change. The assembly sequence is
// written into the timeline as named states and keyframes: parts laid out, legs fitted, seat fitted, finished.
#pragma once

#include <string>
#include <vector>

#include "nexa/creation/templates.hpp"

namespace nexa::creation::templates {

class Stool final : public IObjectTemplate {
 public:
  std::string name() const override { return "stool"; }
  std::vector<std::string> answersTo() const override { return {"stool", "footstool", "barstool"}; }
  std::string defaultMaterial() const override { return "wood"; }
  std::vector<std::string> knownParts() const override { return {"leg", "seat", "foot ring", "footring", "footrest", "ring"}; }

  std::vector<ParameterSpec> parameters() const override {
    return {
      {"height", 0.45, 0.25, 1.10, "dimension:height", false, "m"},
      {"seat width", 0.32, 0.20, 0.60, "dimension:diameter|width@seat", false, "m"},
      {"seat thickness", 0.03, 0.015, 0.08, "dimension:thickness@seat", false, "m"},
      {"number of legs", 3, 3, 6, "count:leg", true, ""},
      {"leg thickness", 0.036, 0.02, 0.09, "", false, "m"},
      {"leg splay", 8.0, 0.0, 15.0, "", false, "degrees"},
    };
  }

  void build(const ResolvedParameters& p, const IntentDocument& intent, CreationPlan& plan) const override {
    const double H = p.value("height");
    const double D = p.value("seat width");
    const double T = p.value("seat thickness");
    const int N = static_cast<int>(p.value("number of legs"));
    const double legR = p.value("leg thickness") / 2.0;
    const double splay = p.value("leg splay");
    // "a square stool" or "with a square seat": the shape word may sit on the thing or on the seat
    bool square = std::find(intent.descriptors.begin(), intent.descriptors.end(), "square") != intent.descriptors.end();
    for (const auto& part : intent.requested_parts) if (part.rfind("square ", 0) == 0) square = true;

    // the legs meet the seat a little inside its edge and reach the floor leaning outwards
    const double rTop = std::max(0.05, D / 2.0 - 0.045);
    const double legLength = (H - T) / std::cos(rad(splay));
    const double rBottom = rTop + (H - T) * std::tan(rad(splay));
    const double rMid = (rTop + rBottom) / 2.0;
    const bool ring = H >= 0.35 && N >= 3;
    const double ringZ = std::min(0.15, H * 0.35);
    const double ringR = rTop + (H - T - ringZ) * std::tan(rad(splay));

    // ---- the thing itself: its height is a state value everything else follows
    plan.entities.push_back({"root", intent.subject.empty() ? name() : intent.subject, "furniture.stool", "",
                             Json{{"bounding", {{"x", 2.0 * rBottom + 0.05}, {"y", 2.0 * rBottom + 0.05}, {"z", H}}},
                                  {"state", {{"height_m", H}, {"assembly_progress", 0.0}}}}});

    // ---- seat
    plan.entities.push_back({"seat", "seat", "furniture.part.seat", "root",
                             Json{{"geometry", square ? box(D, D, T) : cylinder(D / 2.0, T)},
                                  {"material", material(p.material)},
                                  {"placement", placement(0.0, 0.0, H - T / 2.0)},
                                  {"state", {{"assembly_z_m", 0.0}}}}});
    plan.dependencies.push_back(dependency("root", "state.height_m", "seat", "frame.position.z", 1.0, -T / 2.0));

    // ---- legs, evenly spaced, tops leaning in so the feet stand wider than the seat
    for (int i = 0; i < N; ++i) {
      const double phiDeg = 90.0 + 360.0 * i / N;
      const double c = std::cos(rad(phiDeg)), s = std::sin(rad(phiDeg));
      const std::string key = "leg_" + std::to_string(i + 1);
      // rotation: x, then y, then z about world axes. A negative tilt about y leans the top of a z-aligned
      // cylinder towards -x; the yaw then turns that lean towards the centre of the stool.
      plan.entities.push_back({key, "leg " + std::to_string(i + 1), "furniture.part.leg", "root",
                               Json{{"geometry", cylinder(legR, legLength)},
                                    {"material", material(p.material)},
                                    {"placement", placement(rMid * c, rMid * s, (H - T) / 2.0, 0.0, -splay, phiDeg)},
                                    {"state", {{"assembly_x_m", 0.0}, {"assembly_y_m", 0.0}}}}});
      plan.relations.push_back({"supports", key, "seat", Json{{"described_as", "the leg holds up the seat"}}});
      // how height drives each leg: its length, its height off the floor, and how far out its middle sits
      const double tanS = std::tan(rad(splay)), cosS = std::cos(rad(splay));
      plan.dependencies.push_back(dependency("root", "state.height_m", key, "component:geometry.height", 1.0 / cosS, -T / cosS));
      plan.dependencies.push_back(dependency("root", "state.height_m", key, "frame.position.z", 0.5, -T / 2.0));
      plan.dependencies.push_back(dependency("root", "state.height_m", key, "frame.position.x", 0.5 * tanS * c, (rTop - 0.5 * T * tanS) * c));
      plan.dependencies.push_back(dependency("root", "state.height_m", key, "frame.position.y", 0.5 * tanS * s, (rTop - 0.5 * T * tanS) * s));
      // assembly: each leg slides in from outside
      plan.timeline["keys"].push_back(keyframe(key, 0.0, "assembly_x_m", 0.22 * c));
      plan.timeline["keys"].push_back(keyframe(key, 0.0, "assembly_y_m", 0.22 * s));
      plan.timeline["keys"].push_back(keyframe(key, 2.5, "assembly_x_m", 0.0));
      plan.timeline["keys"].push_back(keyframe(key, 2.5, "assembly_y_m", 0.0));
    }

    // ---- foot ring
    if (ring) {
      plan.entities.push_back({"foot_ring", "foot ring", "furniture.part.foot_ring", "root",
                               Json{{"geometry", torus(ringR, 0.012)},
                                    {"material", material(p.material)},
                                    {"placement", placement(0.0, 0.0, ringZ)},
                                    {"state", {{"assembly_z_m", 0.0}}}}});
      for (int i = 0; i < N; ++i) plan.relations.push_back({"attached_to", "foot_ring", "leg_" + std::to_string(i + 1), Json{{"described_as", "the ring braces the legs"}}});
      const double tanS = std::tan(rad(splay));
      plan.dependencies.push_back(dependency("root", "state.height_m", "foot_ring", "component:geometry.major_radius", tanS, rTop - (T + ringZ) * tanS));
      plan.timeline["keys"].push_back(keyframe("foot_ring", 0.0, "assembly_z_m", -0.12));
      plan.timeline["keys"].push_back(keyframe("foot_ring", 2.5, "assembly_z_m", -0.12));
      plan.timeline["keys"].push_back(keyframe("foot_ring", 3.5, "assembly_z_m", 0.0));
    }

    // ---- the seat comes down last
    plan.timeline["keys"].push_back(keyframe("seat", 0.0, "assembly_z_m", 0.30));
    plan.timeline["keys"].push_back(keyframe("seat", 2.5, "assembly_z_m", 0.30));
    plan.timeline["keys"].push_back(keyframe("seat", 4.5, "assembly_z_m", 0.0));

    // ---- the sizes a stool can sensibly have, kept as a limit the person can bump into and be told about
    plan.constraints.push_back(Json{{"entity_key", "root"}, {"type", "Range"}, {"path", "state.height_m"},
                                    {"min", 0.25}, {"max", 1.10}, {"message", "a stool this height would not be a stool"}});

    plan.timeline["duration_s"] = 6.0;
    plan.timeline["states"] = Json::array({namedState("parts laid out", 0.0), namedState("legs fitted", 2.5),
                                           namedState("seat fitted", 4.5), namedState("finished", 6.0)});
  }
};

}  // namespace nexa::creation::templates
