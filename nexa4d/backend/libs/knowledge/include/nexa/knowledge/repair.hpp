// nexa::knowledge — bounded repair, by field first and by document last.
//
// When the validator finds a fault the model can act on, the model is asked - at most twice - to correct its own
// answer. The cheap way is asked first: if every finding is about one field family (the parents of some parts, a few
// relationships, a behaviour, a size, the subject), the model is asked for that field alone, under a schema whose
// enumerations only admit the permitted ids. The reply is a few dozen tokens and cannot name a part that does not
// exist. The second packaged engine run priced the alternative: resending and regenerating the whole 1000-token
// document cost seven minutes a round and came back identical.
//
// Only when an answer could not be read, or its faults span families, is the section asked again - and a section
// is a bounded question, never the whole structure. After the last attempt the valid portion is kept, and everything that was removed is recorded twice: in the
// graph's uncertainties for the person, and in a list the assessment carries so a graph that lost data never reads
// like one that was right the first time. Nothing is renamed or invented on NEXA's side.
#pragma once

#include <map>
#include <set>
#include <string>
#include <vector>

#include "nexa/knowledge/graph.hpp"
#include "nexa/knowledge/relations.hpp"
#include "nexa/knowledge/validator.hpp"

namespace nexa::knowledge {

constexpr int kMaxRepairAttempts = 2;

enum class RepairFamily { Subject, Parts, Parents, Relationships, Behaviours, Dimensions, Mixed };
inline const char* name(RepairFamily f) {
  switch (f) {
    case RepairFamily::Subject: return "subject";
    case RepairFamily::Parts: return "parts";
    case RepairFamily::Parents: return "parents";
    case RepairFamily::Relationships: return "relationships";
    case RepairFamily::Behaviours: return "behaviours";
    case RepairFamily::Dimensions: return "dimensions";
    default: return "document";
  }
}

inline RepairFamily familyOf(const std::string& code) {
  static const std::map<std::string, RepairFamily> table = {
      {"SUBJECT_DRIFT", RepairFamily::Subject}, {"REQUESTED_PART_MISSING", RepairFamily::Parts},
      {"MISSING_PARENT", RepairFamily::Parents}, {"PARENT_IS_A_SYSTEM", RepairFamily::Parents}, {"SELF_PARENT", RepairFamily::Parents},
      {"HIERARCHY_CYCLE", RepairFamily::Parents}, {"NO_PART_HIERARCHY", RepairFamily::Parents},
      {"INVALID_RELATION_ENDPOINT", RepairFamily::Relationships}, {"SELF_RELATION", RepairFamily::Relationships},
      {"CONTRADICTORY_RELATION", RepairFamily::Relationships}, {"KINEMATIC_CONFLICT", RepairFamily::Relationships},
      {"MOVING_SUPPORT", RepairFamily::Relationships}, {"NESTING_CONFLICT", RepairFamily::Relationships}, {"ISOLATED_PARTS", RepairFamily::Relationships},
      {"OPENING_WITHOUT_HOST", RepairFamily::Relationships}, {"LEVEL_COUNT_EXCEEDED", RepairFamily::Dimensions},
      {"BEHAVIOUR_UNKNOWN_PART", RepairFamily::Behaviours}, {"NON_POSITIVE_PERIOD", RepairFamily::Behaviours}, {"PHASE_OUT_OF_RANGE", RepairFamily::Behaviours},
      {"DIMENSION_UNKNOWN_PART", RepairFamily::Dimensions}, {"ESTIMATE_PRESENTED_AS_FACT", RepairFamily::Dimensions},
      {"NON_FINITE_VALUE", RepairFamily::Dimensions}, {"NEGATIVE_DIMENSION", RepairFamily::Dimensions}, {"IMPLAUSIBLE_MAGNITUDE", RepairFamily::Dimensions}};
  auto it = table.find(code);
  return it == table.end() ? RepairFamily::Mixed : it->second;
}

/** The one family every finding belongs to, or Mixed. The cycle's own faults are Mixed: they need the whole behaviour document. */
inline RepairFamily familyOf(const std::vector<Diagnostic>& findings) {
  if (findings.empty()) return RepairFamily::Mixed;
  RepairFamily f = familyOf(findings.front().code);
  if (f == RepairFamily::Mixed) return f;
  for (const auto& d : findings) if (familyOf(d.code) != f) return RepairFamily::Mixed;
  // NON_POSITIVE_PERIOD is also raised for the cycle itself, which no behaviour list can fix
  if (f == RepairFamily::Behaviours) for (const auto& d : findings) if (d.where == "cycle") return RepairFamily::Mixed;
  return f;
}

struct RepairRequest {
  std::string instruction;      // the system message
  std::string user_message;     // the findings, the permitted ids and - for a whole-document repair - the document
  Json schema;                  // the field's own contract; null for a whole-document repair, which reuses the pass's
  RepairFamily family = RepairFamily::Mixed;
};

namespace detail {
inline std::string problemsText(const std::vector<Diagnostic>& findings) {
  std::string m = "Problems found:\n";
  for (const auto& d : findings) m += "- " + d.code + " at '" + d.where + "': " + d.detail + "\n";
  return m;
}
inline std::string partsText(const PhysicalGraph& g) {
  std::string m = "Parts, by id:\n";
  for (const auto& p : g.parts) m += "  " + p.id + " (" + p.name + ")\n";
  return m;
}
inline Json enumOf(const std::vector<std::string>& values) { Json e = Json::array(); for (const auto& v : values) e.push_back(v); return Json{{"type", "string"}, {"enum", e}}; }
inline Json enumOfAll(const char* const* first, std::size_t n) { Json e = Json::array(); for (std::size_t i = 0; i < n; ++i) e.push_back(first[i]); return Json{{"type", "string"}, {"enum", e}}; }
// N7R.1: the relation names are not listed here a second time; they come from relations.hpp, the one table
inline Json relationTypeEnum() { Json e = Json::array(); for (const auto& n : storedRelationNames()) e.push_back(n); return Json{{"type", "string"}, {"enum", e}}; }
inline const char* const kMotions[] = {"rotate", "translate", "open_close", "state_change", "flow"};
inline const char* const kAxes[] = {"x", "y", "z", "none"};
inline const char* const kMeasures[] = {"length", "width", "height", "diameter", "radius", "thickness", "bore", "stroke", "pitch", "mass", "angle"};
inline const char* const kUnits[] = {"m", "cm", "mm", "deg", "rad", "kg", "g"};
inline const char* const kProvenances[] = {"estimated", "unknown"};
}  // namespace detail

/**
 * A field-level repair: the smallest question that would fix every finding, under a schema that admits only the
 * permitted ids. `attempt` is 1-based. The request never hints at which id was meant; it lists the ids and asks.
 */
inline RepairRequest composeFieldRepair(RepairFamily family, const std::vector<Diagnostic>& findings, const PhysicalGraph& g, int attempt) {
  RepairRequest r; r.family = family;
  r.instruction = "Part of your previous answer did not hold together. Answer only the question below, using only the ids "
                  "listed. Do not add parts. Do not rename anything. Reply with the JSON document and nothing else.";
  std::string m = "Attempt " + std::to_string(attempt) + " of " + std::to_string(kMaxRepairAttempts) + ".\n";
  m += "The thing: " + (g.requested_subject.empty() ? g.subject : g.requested_subject) + ".\n";
  const std::vector<std::string> ids = g.partIds();
  std::set<std::string> wheres;
  for (const auto& d : findings) wheres.insert(d.where);

  switch (family) {
    case RepairFamily::Subject: {
      m += detail::problemsText(findings);
      m += "Give the subject: the thing the request asks for, named as an engineer names the thing itself - not what it does, not one of its parts.\n";
      r.schema = Json{{"type", "object"}, {"additionalProperties", false}, {"required", Json::array({"subject"})},
                      {"properties", Json{{"subject", Json{{"type", "string"}, {"minLength", 1}, {"maxLength", 80}}}}}};
      break;
    }
    case RepairFamily::Parts: {
      // the request named things the answer left out: ask for exactly those, under the systems already given
      r.instruction = "Your previous answer left out something the request itself names. Answer only the question below. "
                      "Do not rename anything already listed. Reply with the JSON document and nothing else.";
      std::vector<std::string> missing(wheres.begin(), wheres.end());
      m += detail::partsText(g) + detail::problemsText(findings);
      m += "The request names these, and none of them is among the parts: ";
      for (std::size_t i = 0; i < missing.size(); ++i) { if (i) m += ", "; m += missing[i]; }
      m += ".\nEach of them is added as a part, named exactly as the request names it. For each, give only the system it belongs under (by id): ";
      std::vector<std::string> systemIds; for (const auto& s : g.systems) systemIds.push_back(s.id);
      for (std::size_t i = 0; i < systemIds.size(); ++i) { if (i) m += ", "; m += systemIds[i]; }
      m += "\n";
      if (systemIds.empty()) systemIds.push_back("");
      // the 3B answered the open form by re-listing parts it already had; here the names are fixed and only the system is asked
      Json props = Json::object(); Json required = Json::array();
      for (const auto& phrase : missing) {
        props[phrase] = Json{{"type", "object"}, {"additionalProperties", false}, {"required", Json::array({"system"})}, {"properties", Json{{"system", detail::enumOf(systemIds)}}}};
        required.push_back(phrase);
      }
      r.schema = Json{{"type", "object"}, {"additionalProperties", false}, {"required", Json::array({"parts"})},
                      {"properties", Json{{"parts", Json{{"type", "object"}, {"additionalProperties", false}, {"required", required}, {"properties", props}}}}}};
      break;
    }
    case RepairFamily::Parents: {
      std::vector<std::string> ask;
      const bool all = wheres.count("parts") != 0;   // NO_PART_HIERARCHY names the whole part list
      for (const auto& p : g.parts) if (all || wheres.count(p.id)) ask.push_back(p.id);
      m += detail::partsText(g) + detail::problemsText(findings);
      m += "For each part below give its parent: the id of the part it is mounted in or on, or \"\" when it is mounted on the thing itself. "
           "The thing itself and its systems are not parents. A part cannot be its own parent or its own descendant.\nParts: ";
      for (std::size_t i = 0; i < ask.size(); ++i) { if (i) m += ", "; m += ask[i]; }
      m += "\n";
      Json props = Json::object(); Json required = Json::array();
      for (const auto& id : ask) {
        std::vector<std::string> allowed = {""};
        for (const auto& other : ids) if (other != id) allowed.push_back(other);
        props[id] = detail::enumOf(allowed); required.push_back(id);
      }
      r.schema = Json{{"type", "object"}, {"additionalProperties", false}, {"required", Json::array({"parents"})},
                      {"properties", Json{{"parents", Json{{"type", "object"}, {"additionalProperties", false}, {"required", required}, {"properties", props}}}}}};
      break;
    }
    case RepairFamily::Relationships: {
      m += detail::partsText(g) + detail::problemsText(findings);
      // parts connected to nothing are asked for by name: one relationship each, endpoints from the same enumeration
      std::vector<std::string> isolated;
      for (const auto& d : findings)
        if ((d.code == "ISOLATED_PARTS" || d.code == "OPENING_WITHOUT_HOST") && d.where.rfind("isolated|", 0) == 0) {
          std::string cur;
          for (char c : d.where.substr(9)) { if (c == ',') { if (!cur.empty()) isolated.push_back(cur); cur.clear(); } else cur += c; }
          if (!cur.empty()) isolated.push_back(cur);
        }
      std::size_t slots = wheres.size();
      if (!isolated.empty()) {
        slots = slots - 1 + isolated.size();
        m += "These parts are connected to nothing. A part with the role opening is an aperture in some other part: say which part it is cut into, or leave it out if you cannot tell. For each part listed, give one relationship that holds it or that it acts on: ";
        for (std::size_t i = 0; i < isolated.size(); ++i) { if (i) m += ", "; m += isolated[i]; }
        m += ".\n";
      }
      if (slots > isolated.size() || isolated.empty())
        m += "Replace the relationships named in the problems with ones that hold, using only the ids listed. Leave out any that cannot be said with these ids.\n";
      m += "Give at most " + std::to_string(slots) + ".\n";
      Json item{{"type", "object"}, {"additionalProperties", false}, {"required", Json::array({"from", "type", "to"})},
                {"properties", Json{{"from", detail::enumOf(ids)}, {"type", detail::relationTypeEnum()}, {"to", detail::enumOf(ids)},
                                    {"axis", detail::enumOfAll(detail::kAxes, 4)}}}};
      r.schema = Json{{"type", "object"}, {"additionalProperties", false}, {"required", Json::array({"relationships"})},
                      {"properties", Json{{"relationships", Json{{"type", "array"}, {"minItems", 0}, {"maxItems", static_cast<int>(slots)}, {"items", item}}}}}};
      break;
    }
    case RepairFamily::Behaviours: {
      m += detail::partsText(g) + detail::problemsText(findings);
      m += "Replace the behaviours named in the problems, using only the ids listed. Leave out any that cannot be said with these ids. "
           "Give at most " + std::to_string(wheres.size()) + ".\n";
      std::vector<std::string> drivers = {""}; drivers.insert(drivers.end(), ids.begin(), ids.end());
      Json item{{"type", "object"}, {"additionalProperties", false}, {"required", Json::array({"part", "kind", "axis"})},
                {"properties", Json{{"part", detail::enumOf(ids)}, {"kind", detail::enumOfAll(detail::kMotions, 5)}, {"axis", detail::enumOfAll(detail::kAxes, 4)},
                                    {"driven_by", detail::enumOf(drivers)}, {"period_s", Json{{"type", "number"}, {"exclusiveMinimum", 0}}},
                                    {"phase_fraction", Json{{"type", "number"}, {"minimum", 0}, {"maximum", 1}}}, {"amount", Json{{"type", "number"}}}}}};
      r.schema = Json{{"type", "object"}, {"additionalProperties", false}, {"required", Json::array({"behaviours"})},
                      {"properties", Json{{"behaviours", Json{{"type", "array"}, {"minItems", 0}, {"maxItems", static_cast<int>(wheres.size())}, {"items", item}}}}}};
      break;
    }
    case RepairFamily::Dimensions: {
      m += detail::partsText(g) + detail::problemsText(findings);
      m += "Replace the sizes named in the problems, using only the ids listed, in SI units, marked as estimates. Leave out any you do not know. "
           "Give at most " + std::to_string(wheres.size()) + ".\n";
      Json item{{"type", "object"}, {"additionalProperties", false}, {"required", Json::array({"part", "measure", "value", "unit", "provenance"})},
                {"properties", Json{{"part", detail::enumOf(ids)}, {"measure", detail::enumOfAll(detail::kMeasures, 11)}, {"value", Json{{"type", "number"}}},
                                    {"unit", detail::enumOfAll(detail::kUnits, 7)}, {"provenance", detail::enumOfAll(detail::kProvenances, 2)}}}};
      r.schema = Json{{"type", "object"}, {"additionalProperties", false}, {"required", Json::array({"dimensions"})},
                      {"properties", Json{{"dimensions", Json{{"type", "array"}, {"minItems", 0}, {"maxItems", static_cast<int>(wheres.size())}, {"items", item}}}}}};
      break;
    }
    default: break;
  }
  r.user_message = m;
  return r;
}

/**
 * Merges a field reply into the model's document for the pass, so the ordinary read-and-validate path judges the
 * result. Entries the findings named are removed; the reply's entries take their place. Returns false when the reply
 * does not carry the field asked for.
 */
inline bool applyFieldRepair(RepairFamily family, const Json& reply, const std::vector<Diagnostic>& findings, const PhysicalGraph& g, Json& document) {
  if (!reply.is_object() || !document.is_object()) return false;
  std::set<std::string> wheres, ids;
  for (const auto& d : findings) wheres.insert(d.where);
  for (const auto& p : g.parts) ids.insert(p.id);
  auto strOf = [](const Json& j, const char* k) { return j.contains(k) && j.at(k).is_string() ? j.at(k).get<std::string>() : std::string{}; };

  switch (family) {
    case RepairFamily::Subject: {
      if (!reply.contains("subject") || !reply.at("subject").is_string()) return false;
      document["subject"] = reply.at("subject");
      return true;
    }
    case RepairFamily::Parts: {
      // the parts document is {"parts": [{system, name}]}; the reply is {"parts": {phrase: {system}}} for the phrases asked
      // about, and each becomes a part named by the request's own words, added to the document, never replacing it
      if (!reply.contains("parts") || !reply.at("parts").is_object()) return false;
      if (!document.contains("parts") || !document.at("parts").is_array()) document["parts"] = Json::array();
      std::set<std::string> systems, names;
      for (const auto& s : g.systems) systems.insert(s.id);
      for (const auto& p : document.at("parts")) if (p.is_object()) { std::string n = strOf(p, "name"); for (auto& c : n) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); names.insert(n); }
      bool added = false;
      for (auto it = reply.at("parts").begin(); it != reply.at("parts").end(); ++it) {
        if (!wheres.count(it.key()) || !it.value().is_object()) continue;
        const std::string system = strOf(it.value(), "system");
        std::string key = it.key(); for (auto& c : key) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (names.count(key) || (!systems.empty() && !systems.count(system))) continue;
        document["parts"].push_back(Json{{"system", system}, {"name", it.key()}});
        names.insert(key); added = true;
      }
      return added;
    }
    case RepairFamily::Parents: {
      // the hierarchy document is {"parents": {id: parent}}; the reply has the same shape for the parts asked about
      if (!reply.contains("parents") || !reply.at("parents").is_object()) return false;
      if (!document.contains("parents") || !document.at("parents").is_object()) document["parents"] = Json::object();
      for (auto it = reply.at("parents").begin(); it != reply.at("parents").end(); ++it)
        if (it.value().is_string() && ids.count(it.key())) document["parents"][it.key()] = it.value();
      return true;
    }
    case RepairFamily::Relationships: {
      if (!reply.contains("relationships") || !reply.at("relationships").is_array()) return false;
      Json kept = Json::array();
      if (document.contains("relationships") && document.at("relationships").is_array())
        for (const Json& x : document.at("relationships")) {
          const std::string from = strOf(x, "from"), to = strOf(x, "to"), type = strOf(x, "type");
          const bool faulty = wheres.count(from + "|" + type + "|" + to) || !ids.count(from) || !ids.count(to) || from == to;
          if (!faulty) kept.push_back(x);
        }
      for (const Json& x : reply.at("relationships")) kept.push_back(x);
      document["relationships"] = kept;
      return true;
    }
    case RepairFamily::Behaviours: {
      if (!reply.contains("behaviours") || !reply.at("behaviours").is_array()) return false;
      Json kept = Json::array();
      if (document.contains("behaviours") && document.at("behaviours").is_array())
        for (const Json& x : document.at("behaviours")) {
          const std::string part = strOf(x, "part"), driver = strOf(x, "driven_by");
          const bool faulty = wheres.count(part) || !ids.count(part) || (!driver.empty() && !ids.count(driver));
          if (!faulty) kept.push_back(x);
        }
      for (const Json& x : reply.at("behaviours")) kept.push_back(x);
      document["behaviours"] = kept;
      return true;
    }
    case RepairFamily::Dimensions: {
      if (!reply.contains("dimensions") || !reply.at("dimensions").is_array()) return false;
      Json kept = Json::array();
      if (document.contains("dimensions") && document.at("dimensions").is_array())
        for (const Json& x : document.at("dimensions")) {
          const std::string part = strOf(x, "part");
          if (!(wheres.count(part) || !ids.count(part))) kept.push_back(x);
        }
      for (const Json& x : reply.at("dimensions")) kept.push_back(x);
      document["dimensions"] = kept;
      return true;
    }
    default: return false;
  }
}

/**
 * A relationship repair asked during the behaviour pass: the fault (a crankshaft "rotating about" a rod that slides)
 * is only visible once motion is known, and the document in hand is the behaviour document, so the fix lands in the
 * graph the structure pass already gave. Faulty relationships go; the reply's take their place.
 */
inline bool applyRelationshipRepairToGraph(const Json& reply, const std::vector<Diagnostic>& findings, PhysicalGraph& g);
namespace repair_detail_n7r1 {
/** After a repair lands, the whole set is normalised again: a repair may re-introduce a contradiction. */
inline void renormalise(PhysicalGraph& g) {
  const auto rep = normalizeRelations(g.relationships);
  for (const auto& c : rep.contradictions) g.uncertainties.push_back("rejected as contradictory: " + c);
}
}  // namespace repair_detail_n7r1
inline bool applyRelationshipRepairToGraph(const Json& reply, const std::vector<Diagnostic>& findings, PhysicalGraph& g) {
  if (!reply.is_object() || !reply.contains("relationships") || !reply.at("relationships").is_array()) return false;
  std::set<std::string> wheres;
  for (const auto& d : findings) wheres.insert(d.where);
  std::vector<PhysicalRelation> kept;
  for (const auto& r : g.relationships) if (!wheres.count(detail::relationWhere(r))) kept.push_back(r);
  for (const Json& x : reply.at("relationships")) {
    PhysicalRelation rel;
    rel.from = detail::str(x, "from"); rel.to = detail::str(x, "to");
    auto t = relationFrom(detail::str(x, "type")); if (!t) continue; rel.type = *t;
    if (auto a = axisFrom(detail::str(x, "axis"))) rel.axis = *a;
    kept.push_back(rel);
  }
  g.relationships = kept;
  repair_detail_n7r1::renormalise(g);
  return true;
}

/**
 * A section re-ask: the same bounded question again, with the findings, when the answer could not be read at all or
 * its faults span families. Sections are small by design (an outline is names; a hierarchy is one parent per part),
 * so asking one again costs seconds, not the minutes a whole structure document did. The pass's own schema is reused.
 */
inline RepairRequest composeSectionRepair(const Json& previous, const std::vector<Diagnostic>& findings, const PhysicalGraph& g, int attempt) {
  RepairRequest r; r.family = RepairFamily::Mixed;
  r.instruction = "Your previous answer to this question did not hold together. Answer the same question again, in the same "
                  "schema, correcting the problems listed. Use only the ids listed. Do not add parts. Do not rename anything. "
                  "Reply with the JSON document and nothing else.";
  std::string m = "Attempt " + std::to_string(attempt) + " of " + std::to_string(kMaxRepairAttempts) + ".\n";
  m += "The thing: " + (g.requested_subject.empty() ? g.subject : g.requested_subject) + ".\n";
  if (!g.parts.empty()) m += detail::partsText(g);
  m += detail::problemsText(findings);
  if (previous.is_object() && !previous.empty()) m += "Your previous answer:\n" + previous.dump(1) + "\n";
  r.user_message = m;
  return r;
}

/** What keepTheValidPortion did: the graph that stands, and each removal in plain words. */
struct Kept {
  PhysicalGraph graph;
  std::vector<std::string> removed;
};

/**
 * The fallback after the last attempt: keep what stands on its own. Relationships, behaviours and dimensions whose
 * every reference resolves are kept; the rest are dropped. A parent that is not a part is cleared. A subject that
 * drifted from the request gives way to the name the person used. Every removal is written into the graph's
 * uncertainties for the person and returned in `removed` for the assessment, so the loss is never silent. Parts and
 * systems are never dropped - they are the outline the person already saw.
 */
inline Kept keepTheValidPortion(PhysicalGraph g, const std::vector<Diagnostic>& findings) {
  Kept k;
  std::set<std::string> ids;
  for (const auto& p : g.parts) ids.insert(p.id);
  auto note = [&](const std::string& what) {
    g.uncertainties.push_back("Could not be made to hold together and was left out: " + what);
    k.removed.push_back(what);
  };

  for (const auto& d : findings)
    if (d.code == "SUBJECT_DRIFT" && !g.requested_subject.empty()) {
      k.removed.push_back("the model's name for it, '" + g.subject + "'; the name you asked for is kept");
      g.uncertainties.push_back("The model called this '" + g.subject + "'; the name you asked for is kept.");
      g.subject = g.requested_subject;
      break;
    }

  std::vector<PhysicalRelation> rels;
  for (const auto& r : g.relationships) {
    if (ids.count(r.from) && ids.count(r.to) && r.from != r.to) rels.push_back(r);
    else note(r.from + " " + name(r.type) + " " + r.to);
  }
  g.relationships = rels;

  std::vector<PhysicalBehaviour> behs;
  for (const auto& b : g.behaviours) {
    if (ids.count(b.part) && (b.driven_by.empty() || ids.count(b.driven_by))) behs.push_back(b);
    else note("the motion of " + b.part);
  }
  g.behaviours = behs;

  std::vector<PhysicalDimension> dims;
  for (const auto& d : g.dimensions) {
    if (ids.count(d.part) && d.provenance != Provenance::UserStated && d.provenance != Provenance::RetrievedReference) dims.push_back(d);
    else note("a size given for " + d.part);
  }
  g.dimensions = dims;

  std::set<std::string> systems;
  for (const auto& s : g.systems) systems.insert(s.id);
  for (auto& p : g.parts) {
    if (p.parent == p.id || (!p.parent.empty() && !ids.count(p.parent))) {
      note("where " + p.name + " is mounted");
      p.parent.clear();
    }
    if (!p.system.empty() && !systems.count(p.system)) { note("which system " + p.name + " belongs to"); p.system.clear(); }
  }
  // a cycle among parents cannot be kept: cut it at the parts the findings named
  for (const auto& d : findings)
    if (d.code == "HIERARCHY_CYCLE")
      for (auto& p : g.parts) if (p.id == d.where && !p.parent.empty()) { note("where " + p.name + " is mounted"); p.parent.clear(); }
  for (const auto& d : findings)
    if (d.code == "NO_PART_HIERARCHY") { k.removed.push_back("how the parts nest in one another; none could be placed"); break; }
  for (const auto& d : findings)
    if (d.code == "ISOLATED_PARTS") { k.removed.push_back("how these parts connect to the rest; they were left joined to nothing: " + d.where.substr(d.where.rfind("isolated|", 0) == 0 ? 9 : 0)); break; }
  for (const auto& d : findings)
    if (d.code == "OPENING_WITHOUT_HOST") { k.removed.push_back("what these openings pass through; they were left in nothing: " + d.where.substr(d.where.rfind("isolated|", 0) == 0 ? 9 : 0)); break; }
  for (const auto& d : findings)
    if (d.code == "REQUESTED_PART_MISSING") {
      note("'" + d.where + "', which the request names and the model never listed");
    }
  for (const auto& d : findings)
    if (d.code == "SYSTEM_AS_PART") {
      const PhysicalPart* p = g.part(d.where);
      k.removed.push_back("a decomposition of '" + (p ? p->name : d.where) + "', which was listed as a part and stays as listed");
    }

  k.graph = std::move(g);
  return k;
}

}  // namespace nexa::knowledge
