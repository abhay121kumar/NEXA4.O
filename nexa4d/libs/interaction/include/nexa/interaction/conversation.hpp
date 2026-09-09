// nexa::interaction — conversation: an ordinary instruction becomes a proposed change to the world.
//
//   sentence -> ModificationInterpreter (words -> what, which, how much)
//            -> target resolution (which parts, all of them when plural)
//            -> measure binding (what "wider" means for THIS part's shape)
//            -> dependency redirection (a value driven by a rule is changed through its source)
//            -> ModificationEngine proposal (consequences named, nothing applied)
//
// Measure binding is geometric reasoning, not object knowledge: a cylinder much wider than it is tall is a disc, so
// its thickness is its height; a cylinder much taller than it is wide is a rod, so its thickness is its radius. That
// same rule serves a seat, a leg, a wheel and a bone.
#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <optional>
#include <string>
#include <vector>

#include "nexa/creation/templates.hpp"          // the material-to-colour table: a material's colour is part of the material
#include "nexa/intent/modification_interpreter.hpp"
#include "nexa/interaction/modification.hpp"
#include "nexa/world/world.hpp"

namespace nexa::interaction {

struct Binding {
  bool ok = false;
  Id entity = kNoId;                 // where the number lives (after redirection)
  std::string path;                  // "component:geometry.radius", "state.height_m", "frame.position.z"
  double factor = 1.0, offset = 0.0; // dependent = factor * source + offset, when redirected; else 1, 0
  bool halve_absolute = false;       // the person spoke of a diameter or thickness; the property is a radius
  std::string words;                 // ordinary words for what will change
  std::string problem;
};

class Conversation {
 public:
  explicit Conversation(const World& world) : world_(world), resolver_(world), engine_(world) {}

  struct Outcome {
    bool understood = false;
    bool answer = false;               // a question was asked and answered; nothing changed and nothing needs saving
    nexa::intent::ModificationIntent intent;
    Proposal proposal;                 // ok when there is a change, a view command or a history command to carry out
    std::vector<std::string> explanation;
    std::string problem;               // ordinary words when nothing could be proposed
  };

  Outcome say(const std::string& sentence) const {
    Outcome out;
    out.intent = nexa::intent::ModificationInterpreter::read(sentence);
    if (!out.intent.understood) { out.problem = out.intent.problem.empty() ? "I did not understand that" : out.intent.problem; return out; }
    out.understood = true;
    const auto& m = out.intent;

    // ---- taking a change back: whoever holds the history does it, not the world
    if (m.verb == "undo" || m.verb == "redo") {
      out.proposal.ok = true;
      out.proposal.history = {true, m.verb == "redo"};
      out.proposal.explanation.push_back(m.verb == "undo" ? "Taking that back." : "Putting that back.");
      out.explanation = out.proposal.explanation;
      return out;
    }

    if (m.verb == "show-all") {
      out.proposal.ok = true; out.proposal.view = {true, false, false, kNoId};
      out.proposal.explanation.push_back("Showing everything again.");
      out.explanation = out.proposal.explanation; return out;
    }

    // ---- which parts
    std::vector<Id> targets;
    if (m.target_is_whole || m.target == "it") {
      for (Id r : world_.roots()) targets.push_back(r);
      if (targets.empty()) { out.problem = "there is nothing here yet"; return out; }
    } else if (m.target_plural) {
      targets = resolver_.resolveAll(m.target);
      if (targets.empty()) { out.problem = "nothing here is called " + m.target; out.proposal.error_code = "TARGET_NOT_FOUND"; return out; }
    } else {
      Resolution r = resolver_.resolve(m.target);
      if (!r.ok) {
        out.problem = r.detail; out.proposal.error_code = r.error_code; out.proposal.candidates = r.candidates;
        if (r.error_code == "AMBIGUOUS_TARGET") { out.problem += ". Which one: "; for (std::size_t i = 0; i < r.candidates.size(); ++i) { if (i) out.problem += ", "; out.problem += r.candidates[i].name; } }
        return out;
      }
      targets.push_back(r.entity);
    }

    // ---- a question about what is here
    if (m.verb == "ask") return answerQuestion(m, targets, out);

    // ---- what to do
    if (m.verb == "remove" || m.verb == "rename" || m.verb == "hide" || m.verb == "show" || m.verb == "isolate" || m.verb == "move") {
      return simpleVerb(m, targets, out);
    }
    if (m.verb == "material" || m.verb == "colour") return changeMaterial(m, targets, out, sentence);
    if (m.verb == "reshape") return reshape(m, targets, out, sentence);

    // resize, raise, lower: a number changes on each target
    WorldChangeSet changes;
    changes.description = sentence;
    std::vector<std::string> lines;
    std::vector<Id> touched;
    for (Id target : targets) {
      std::string measure = m.measure;
      if (m.verb == "raise" || m.verb == "lower") measure = "elevation";
      if (measure == "size") {
        // every dimension of the shape, scaled together; an absolute size has no single meaning
        if (m.amount_kind != "scale") { out.problem = "say how much bigger or smaller, for example: twice as big"; return out; }
        // a whole thing whose size is governed by one number grows through that number, and its parts follow
        if (world_.entity(target).state.has("height_m")) {
          auto v = world_.readNumber(target, "state.height_m");
          if (v) {
            Binding b; b.ok = true; b.entity = target; b.path = "state.height_m";
            appendNumberOp(changes, b, *v * m.amount, touched);
            lines.push_back("Making " + world_.entity(target).name + (m.amount > 1.0 ? " bigger" : " smaller") + ": " + inWords(*v) + " to " + inWords(*v * m.amount) + ".");
            continue;
          }
        }
        for (const char* key : {"x", "y", "z", "radius", "height", "major_radius", "minor_radius"}) {
          const std::string path = std::string("component:geometry.") + key;
          auto v = world_.readNumber(target, path);
          if (!v) continue;
          Binding b = redirect(target, path);
          if (!b.ok) continue;
          appendNumberOp(changes, b, *v * m.amount, touched);
        }
        lines.push_back("Making " + world_.entity(target).name + (m.amount > 1.0 ? " bigger." : " smaller."));
        continue;
      }
      BindingWithSource b = bind(target, measure);
      if (!b.ok) { out.problem = b.problem; return out; }
      // A person who names one part and one of its own measures wants that part changed. If a rule drives that
      // measure from elsewhere, the part is given its own value and the rule is detached, and they are told. When
      // they speak of the whole thing, of all such parts, or of where a part sits, the rule is the right way in.
      std::string detachNote;
      if (b.redirected && !m.target_is_whole && !m.target_plural && measure != "elevation" && targets.size() == 1) {
        changes.ops.push_back(nexa::transactions::ops::removeDependency(b.rule));
        detachNote = " " + world_.entity(target).name + " now has its own " + lowerFirst(b.words) + " and no longer follows " + b.sourceWords + ".";
        b.entity = target; b.path = b.originalPath; b.factor = 1.0; b.offset = 0.0; b.redirected = false;
      }
      auto current = world_.readNumber(target, b.originalPath.empty() ? b.path : b.originalPath);
      if (!current) { out.problem = "I cannot find the " + measure + " of " + world_.entity(target).name; return out; }
      double wanted = *current;
      if (m.amount_kind == "scale") wanted = *current * m.amount;
      else if (m.amount_kind == "delta") wanted = *current + (b.halve_absolute ? m.amount / 2.0 : m.amount);
      else if (m.amount_kind == "absolute") wanted = b.halve_absolute ? m.amount / 2.0 : m.amount;
      appendNumberOp(changes, b, wanted, touched);
      const double shown = b.halve_absolute ? 2.0 : 1.0;
      lines.push_back(b.words + " of " + world_.entity(target).name + ": " + inWords(*current * shown) + " to " + inWords(wanted * shown) + (b.redirected ? ", by changing " + b.sourceWords : "") + "." + detachNote);
    }
    if (changes.ops.empty()) { out.problem = "there was nothing to change"; return out; }
    out.proposal = engine_.proposeChanges(changes, touched);
    for (auto it = lines.rbegin(); it != lines.rend(); ++it) out.proposal.explanation.insert(out.proposal.explanation.begin(), *it);
    out.explanation = out.proposal.explanation;
    if (!out.proposal.ok) out.problem = plainRefusal(out.proposal);
    return out;
  }

 private:
  struct BindingWithSource : Binding { std::string originalPath, sourceWords; bool redirected = false; Id rule = kNoId; };

  static std::string lowerFirst(std::string s) { if (!s.empty()) s[0] = static_cast<char>(std::tolower(static_cast<unsigned char>(s[0]))); if (s.rfind("the ", 0) == 0) s = s.substr(4); return s; }

  static std::string trim(double v) {
    std::string s = std::to_string(v);
    while (s.size() > 1 && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
  }

  static std::string plainRefusal(const Proposal& p) {
    if (p.error_code == "CONSTRAINT_VIOLATION") {
      // the limit's own message is the best explanation: "a stool this height would not be a stool"
      const std::size_t colon = p.detail.find(": ");
      std::string msg = colon == std::string::npos ? p.detail : p.detail.substr(colon + 2);
      const std::size_t bracket = msg.find(" [");
      if (bracket != std::string::npos) msg = msg.substr(0, bracket);
      return "I did not do that: " + msg + ".";
    }
    return "I could not do that: " + p.detail;
  }

  // ---- questions: read out of the world, in the same words the rest of the conversation uses
  Outcome& answerQuestion(const nexa::intent::ModificationIntent& m, const std::vector<Id>& targets, Outcome& out) const {
    out.answer = true;
    const Id target = targets.front();
    const std::string name = world_.entity(target).name;
    if (m.question == "material") {
      std::vector<std::string> said;
      for (Id id : partsOf(target)) {
        const std::string mat = materialOf(id);
        if (mat.empty()) continue;
        const std::string line = world_.entity(id).name + ": " + mat;
        if (std::find(said.begin(), said.end(), line) == said.end()) said.push_back(line);
      }
      if (said.empty()) { out.problem = "nothing here says what it is made of"; out.answer = false; return out; }
      if (said.size() == 1) out.explanation.push_back(said.front() + ".");
      else {
        // when every part is the same, say it once
        std::string first;
        for (Id id : partsOf(target)) { const std::string mm = materialOf(id); if (!mm.empty()) { first = mm; break; } }
        bool all = !first.empty();
        for (Id id : partsOf(target)) { const std::string mm = materialOf(id); if (!mm.empty() && mm != first) all = false; }
        if (all) out.explanation.push_back(name + " is made of " + first + ".");
        else { out.explanation.push_back(name + " is made of:"); for (const auto& l : said) out.explanation.push_back("  " + l); }
      }
      return out;
    }
    if (m.question == "count") {
      const auto all = resolver_.resolveAll(m.target);
      out.explanation.push_back(all.empty() ? "There are none." : std::to_string(all.size()) + " " + m.target + ".");
      return out;
    }
    if (m.question == "parts") {
      const auto parts = partsOf(target);
      out.explanation.push_back(std::to_string(parts.size() - 1) + " parts make up " + name + ":");
      for (Id id : parts) if (id != target) out.explanation.push_back("  " + world_.entity(id).name);
      return out;
    }
    if (m.question == "size") {
      std::vector<std::string> got;
      for (const char* measure : {"height", "width", "length", "thickness"}) {
        BindingWithSource b = bind(target, measure);
        if (!b.ok) continue;
        auto v = world_.readNumber(target, b.originalPath.empty() ? b.path : b.originalPath);
        if (!v) continue;
        const std::string words = lowerFirst(b.words);
        std::string line = words + " " + inWords(b.halve_absolute ? *v * 2.0 : *v);
        if (std::find(got.begin(), got.end(), line) == got.end()) got.push_back(line);
      }
      if (got.empty()) { out.problem = "I cannot measure " + name; out.answer = false; return out; }
      std::string line = name + ":";
      for (std::size_t n = 0; n < got.size(); ++n) line += (n ? ", " : " ") + got[n];
      out.explanation.push_back(line + ".");
      return out;
    }
    // a single measure
    BindingWithSource b = bind(target, m.measure);
    if (!b.ok) { out.problem = b.problem; out.answer = false; return out; }
    auto v = world_.readNumber(target, b.originalPath.empty() ? b.path : b.originalPath);
    if (!v) { out.problem = "I cannot find the " + m.measure + " of " + name; out.answer = false; return out; }
    out.explanation.push_back(b.words + " of " + name + " is " + inWords(b.halve_absolute ? *v * 2.0 : *v) + ".");
    return out;
  }

  // ---- what a part is made of, and what colour it is
  Outcome& changeMaterial(const nexa::intent::ModificationIntent& m, const std::vector<Id>& targets, Outcome& out, const std::string& sentence) const {
    WorldChangeSet changes;
    changes.description = sentence;
    std::vector<Id> touched;
    std::vector<std::string> lines;
    const bool colourOnly = m.verb == "colour";
    const std::vector<double>* colour = colourOnly ? nexa::intent::ModificationInterpreter::colourFor(m.new_colour) : nullptr;
    std::vector<double> materialColour{0.75, 0.75, 0.75};
    if (!colourOnly) {
      const Json c = nexa::creation::colourFor(m.new_material);
      if (c.is_array() && c.size() == 3) materialColour = {c[0].get<double>(), c[1].get<double>(), c[2].get<double>()};
    }
    if (colourOnly && !colour) { out.problem = "I do not know the colour " + m.new_colour; return out; }
    for (Id target : targets) {
      for (Id part : partsOf(target)) {
        auto mats = world_.componentsOf(part, "material");
        if (mats.empty()) continue;
        if (colourOnly) {
          changes.ops.push_back(nexa::transactions::ops::setComponentPropertyByType(part, "material", "color", vec3Of((*colour)[0], (*colour)[1], (*colour)[2])));
          changes.ops.push_back(nexa::transactions::ops::setComponentPropertyByType(part, "material", "colour_name", nexa::foundation::Property{m.new_colour}));
        } else {
          changes.ops.push_back(nexa::transactions::ops::setComponentPropertyByType(part, "material", "name", nexa::foundation::Property{m.new_material}));
          changes.ops.push_back(nexa::transactions::ops::setComponentPropertyByType(part, "material", "color", vec3Of(materialColour[0], materialColour[1], materialColour[2])));
          changes.ops.push_back(nexa::transactions::ops::eraseComponentPropertyByType(part, "material", "colour_name"));
        }
        if (std::find(touched.begin(), touched.end(), part) == touched.end()) touched.push_back(part);
      }
    }
    if (changes.ops.empty()) { out.problem = "nothing here has a material to change"; return out; }
    const std::string what = world_.entity(targets.front()).name;
    lines.push_back(colourOnly ? what + " is now " + m.new_colour + "." : what + " is now made of " + m.new_material + ".");
    if (touched.size() > 1) lines.push_back("That covers " + std::to_string(touched.size()) + " parts.");
    out.proposal = engine_.proposeChanges(changes, touched);
    for (auto it = lines.rbegin(); it != lines.rend(); ++it) out.proposal.explanation.insert(out.proposal.explanation.begin(), *it);
    out.explanation = out.proposal.explanation;
    if (!out.proposal.ok) out.problem = plainRefusal(out.proposal);
    return out;
  }

  // ---- the shape of a part. A rule that drives a measurement the new shape does not have would be left dangling,
  // so that case is refused in plain words rather than quietly breaking the thing.
  Outcome& reshape(const nexa::intent::ModificationIntent& m, const std::vector<Id>& targets, Outcome& out, const std::string& sentence) const {
    const Id target = targets.front();
    const std::string name = world_.entity(target).name;
    auto geoms = world_.componentsOf(target, "geometry");
    if (geoms.empty()) { out.problem = name + " has no shape of its own to change"; return out; }
    const auto& g = world_.component(geoms.front()).props;
    const auto* primPtr = g.get<std::string>("primitive");
    std::string prim = primPtr ? *primPtr : "box";
    for (auto& ch : prim) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    if (prim == m.new_shape) { out.problem = name + " is already " + plainShape(m.new_shape); return out; }
    auto num = [&](const char* key) { double v = 0.0; const auto* p = g.find(key); return (p && nexa::foundation::propertyNumber(*p, v)) ? std::optional<double>(v) : std::nullopt; };

    // the same thing in a different shape: the sizes carry over
    Json shape;
    if (m.new_shape == "box") {
      if (prim == "cylinder" || prim == "capsule") { const double r = num("radius").value_or(0.05), h = num("height").value_or(0.05); shape = Json{{"x", r * 2.0}, {"y", r * 2.0}, {"z", h}}; }
      else if (prim == "sphere") { const double r = num("radius").value_or(0.05); shape = Json{{"x", r * 2.0}, {"y", r * 2.0}, {"z", r * 2.0}}; }
    } else if (m.new_shape == "cylinder") {
      if (prim == "box" || prim == "plane") { const double x = num("x").value_or(0.1), y = num("y").value_or(0.1), z = num("z").value_or(0.05); shape = Json{{"radius", std::max(x, y) / 2.0}, {"height", z}}; }
      else if (prim == "sphere") { const double r = num("radius").value_or(0.05); shape = Json{{"radius", r}, {"height", r * 2.0}}; }
    } else if (m.new_shape == "sphere") {
      if (prim == "cylinder" || prim == "capsule") shape = Json{{"radius", num("radius").value_or(0.05)}};
      else if (prim == "box") { const double x = num("x").value_or(0.1), y = num("y").value_or(0.1), z = num("z").value_or(0.1); shape = Json{{"radius", std::max({x, y, z}) / 2.0}}; }
    }
    if (shape.is_null()) { out.problem = "I cannot make " + name + " " + plainShape(m.new_shape) + " from " + plainShape(prim); return out; }

    // which measurements would disappear, and does any rule depend on one of them?
    std::vector<std::string> keptKeys;
    for (auto it = shape.begin(); it != shape.end(); ++it) keptKeys.push_back(it.key());
    for (const auto& [id, rule] : world_.dependencies()) {
      auto affected = [&](Id e, const std::string& path) {
        if (e != target || path.rfind("component:geometry.", 0) != 0) return false;
        const std::string key = path.substr(19);
        return std::find(keptKeys.begin(), keptKeys.end(), key) == keptKeys.end();
      };
      if (affected(rule.dependent_entity, rule.dependent_path) || affected(rule.source_entity, rule.source_path)) {
        out.problem = "I cannot make " + name + " " + plainShape(m.new_shape) + ": its " +
                      plainGeometryKey(rule.dependent_entity == target ? rule.dependent_path : rule.source_path) +
                      " is worked out from the rest of the thing, and a " + plainShape(m.new_shape) + " does not have one";
        out.proposal.error_code = "SHAPE_WOULD_BREAK_A_RULE";
        return out;
      }
    }

    WorldChangeSet changes;
    changes.description = sentence;
    changes.ops.push_back(nexa::transactions::ops::setComponentPropertyByType(target, "geometry", "primitive", nexa::foundation::Property{m.new_shape}));
    for (const char* key : {"x", "y", "z", "radius", "height", "major_radius", "minor_radius"})
      if (std::find(keptKeys.begin(), keptKeys.end(), std::string(key)) == keptKeys.end())
        changes.ops.push_back(nexa::transactions::ops::eraseComponentPropertyByType(target, "geometry", key));
    for (auto it = shape.begin(); it != shape.end(); ++it)
      changes.ops.push_back(nexa::transactions::ops::setComponentPropertyByType(target, "geometry", it.key(), nexa::foundation::Property{it.value().get<double>()}));
    std::vector<Id> touched{target};
    out.proposal = engine_.proposeChanges(changes, touched);
    out.proposal.explanation.insert(out.proposal.explanation.begin(), name + " is now " + plainShape(m.new_shape) + ", the same size as before.");
    out.explanation = out.proposal.explanation;
    if (!out.proposal.ok) out.problem = plainRefusal(out.proposal);
    return out;
  }

  static nexa::foundation::Property vec3Of(double x, double y, double z) { return nexa::foundation::Property{nexa::foundation::Vec3{x, y, z}}; }

  static std::string plainShape(const std::string& prim) {
    if (prim == "box") return "square";
    if (prim == "cylinder" || prim == "capsule") return "round";
    if (prim == "sphere") return "a ball";
    if (prim == "torus") return "a ring";
    if (prim == "plane") return "flat";
    return prim;
  }
  static std::string plainGeometryKey(const std::string& path) {
    const std::string key = path.rfind("component:geometry.", 0) == 0 ? path.substr(19) : path;
    if (key == "height") return "height";
    if (key == "radius") return "width";
    if (key == "x") return "width";
    if (key == "y") return "length";
    if (key == "z") return "thickness";
    return key;
  }
  std::string materialOf(Id entity) const {
    auto mats = world_.componentsOf(entity, "material");
    if (mats.empty()) return {};
    const auto& props = world_.component(mats.front()).props;
    const auto* name = props.get<std::string>("name");
    const auto* colour = props.get<std::string>("colour_name");
    if (!name) return colour ? *colour : std::string{};
    return colour ? *name + " painted " + *colour : *name;
  }
  // a part and everything inside it
  std::vector<Id> partsOf(Id entity) const {
    std::vector<Id> out{entity};
    for (std::size_t i = 0; i < out.size(); ++i)
      for (Id child : world_.entity(out[i]).children) out.push_back(child);
    return out;
  }

  Outcome& simpleVerb(const nexa::intent::ModificationIntent& m, const std::vector<Id>& targets, Outcome& out) const {
    if (m.verb == "hide" || m.verb == "isolate" || m.verb == "show") {
      out.proposal.ok = true;
      out.proposal.view = {true, m.verb == "isolate", false, targets.front()};
      if (m.verb == "hide") { out.proposal.view.isolate = false; out.proposal.view.hide = true; }
      out.proposal.targets = targets;
      out.proposal.explanation.push_back(m.verb == "isolate" ? "Showing only " + world_.entity(targets.front()).name + "." : m.verb == "hide" ? "Hiding " + world_.entity(targets.front()).name + "." : "Showing " + world_.entity(targets.front()).name + ".");
      out.explanation = out.proposal.explanation; return out;
    }
    ModificationRequest request;
    request.target_id = targets.front();
    if (m.verb == "remove") request.action = Action::Remove;
    else if (m.verb == "rename") { request.action = Action::Rename; request.text = m.new_name; }
    else if (m.verb == "move") {
      request.action = Action::Move; request.placement = m.placement; request.reference = m.reference;
      if (m.amount_kind == "delta" || m.amount_kind == "absolute") request.distance_m = std::fabs(m.amount);
    }
    request.target = world_.entity(targets.front()).name;
    out.proposal = engine_.propose(request);
    out.explanation = out.proposal.explanation;
    if (!out.proposal.ok) out.problem = out.proposal.detail.empty() ? plainRefusal(out.proposal) : out.proposal.detail;
    return out;
  }

  // "width" of this part, as a property path, from the shape it actually has
  BindingWithSource bind(Id entity, const std::string& measure) const {
    BindingWithSource b;
    const auto& e = world_.entity(entity);
    if (measure == "height" && e.state.has("height_m")) { b.ok = true; b.entity = entity; b.path = "state.height_m"; b.words = "The height"; return b; }
    // "raise it": a whole thing that stands on the floor and has a governing height grows; a part is lifted
    if (measure == "elevation" && e.parent == kNoId && e.state.has("height_m")) { b.ok = true; b.entity = entity; b.path = "state.height_m"; b.words = "The height"; return b; }
    if (measure == "elevation") { return redirectFrom(entity, "frame.position.z", "The height off the floor", false); }
    auto geoms = world_.componentsOf(entity, "geometry");
    if (geoms.empty()) {
      if (measure == "height") return redirectFrom(entity, "frame.position.z", "The height", false);
      b.problem = world_.entity(entity).name + " has no shape of its own to change"; return b;
    }
    const auto& g = world_.component(geoms.front()).props;
    const auto* primPtr = g.get<std::string>("primitive");
    // older worlds spell shapes "Box" and "Cylinder"; the renderer lowercases them and so does this
    std::string prim = primPtr ? *primPtr : "box";
    for (auto& ch : prim) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    auto num = [&](const char* key) { double v = 0.0; const auto* p = g.find(key); return (p && nexa::foundation::propertyNumber(*p, v)) ? std::optional<double>(v) : std::nullopt; };
    if (prim == "cylinder" || prim == "capsule") {
      const double r = num("radius").value_or(0.05), h = num("height").value_or(0.1);
      const bool disc = r > h;                              // a seat, a wheel, a coin
      if (measure == "width" || measure == "radius") return redirectFrom(entity, "component:geometry.radius", "The width", measure == "width");
      if (measure == "thickness") return disc ? redirectFrom(entity, "component:geometry.height", "The thickness", false) : redirectFrom(entity, "component:geometry.radius", "The thickness", true);
      if (measure == "height" || measure == "length") return disc ? redirectFrom(entity, "frame.position.z", "The height", false) : redirectFrom(entity, "component:geometry.height", measure == "height" ? "The height" : "The length", false);
      if (measure == "depth") return redirectFrom(entity, "component:geometry.radius", "The depth", true);
    } else if (prim == "box" || prim == "plane") {
      if (measure == "width") return redirectFrom(entity, "component:geometry.x", "The width", false);
      if (measure == "length" || measure == "depth") return redirectFrom(entity, "component:geometry.y", "The length", false);
      if (measure == "height" || measure == "thickness") return redirectFrom(entity, prim == "plane" ? "frame.position.z" : "component:geometry.z", measure == "height" ? "The height" : "The thickness", false);
    } else if (prim == "sphere") {
      if (measure == "width" || measure == "height" || measure == "length" || measure == "thickness" || measure == "depth") return redirectFrom(entity, "component:geometry.radius", "The size", true);
    } else if (prim == "torus") {
      if (measure == "width" || measure == "length" || measure == "depth") return redirectFrom(entity, "component:geometry.major_radius", "The width", true);
      if (measure == "thickness") return redirectFrom(entity, "component:geometry.minor_radius", "The thickness", true);
      if (measure == "height") return redirectFrom(entity, "frame.position.z", "The height", false);
    }
    b.problem = "I do not know what " + measure + " means for " + world_.entity(entity).name; return b;
  }

  // A value that a rule drives from somewhere else is changed there, or the rule would put it straight back.
  BindingWithSource redirectFrom(Id entity, const std::string& path, const std::string& words, bool halve) const {
    BindingWithSource b;
    b.ok = true; b.entity = entity; b.path = path; b.originalPath = path; b.words = words; b.halve_absolute = halve;
    for (const auto& [id, rule] : world_.dependencies()) {
      if (rule.dependent_entity == entity && rule.dependent_path == path && rule.factor != 0.0) {
        b.entity = rule.source_entity; b.path = rule.source_path; b.factor = rule.factor; b.offset = rule.offset; b.redirected = true; b.rule = id;
        b.sourceWords = "the " + world_.entity(rule.source_entity).name + "'s " + plainPath(rule.source_path);
        break;
      }
    }
    return b;
  }
  Binding redirect(Id entity, const std::string& path) const { return redirectFrom(entity, path, "", false); }

  static std::string plainPath(const std::string& path) {
    if (path.rfind("state.", 0) == 0) { std::string v = path.substr(6); std::replace(v.begin(), v.end(), '_', ' '); if (v.size() > 2 && v.compare(v.size() - 2, 2, " m") == 0) v = v.substr(0, v.size() - 2); return v; }
    return path;
  }

  // the wanted value is for the ORIGINAL path; through a redirection it becomes a value for the source
  void appendNumberOp(WorldChangeSet& changes, const Binding& b, double wantedOriginal, std::vector<Id>& touched) const {
    const double value = (b.factor != 1.0 || b.offset != 0.0) ? (wantedOriginal - b.offset) / b.factor : wantedOriginal;
    for (const auto& op : changes.ops) if (op.target == b.entity && op.path == b.path) return;   // legs share one source: once is enough
    changes.ops.push_back(nexa::transactions::ops::setNumber(b.entity, b.path, value));
    if (std::find(touched.begin(), touched.end(), b.entity) == touched.end()) touched.push_back(b.entity);
  }

  const World& world_;
  TargetResolver resolver_;
  ModificationEngine engine_;
};

}  // namespace nexa::interaction
