// nexa::knowledge — the model contracts, carried inside the binary.
//
// The authoritative copies live in backend/schemas/intent/*.json and are what a person edits (subject v1, parts v1, hierarchy v1,
// relationships v1, dimensions v1, behaviour v2). They are repeated here because a packaged application loads nothing
// by path at run time: an asset the cook did not see is silently missing, and a schema that is silently missing means a
// model constrained by nothing. A unit test compares this text with the files and fails the moment they drift, so
// there is exactly one truth with two copies rather than two truths.
//
// Every contract after the subject is a template: wherever it names a part it carries a placeholder enumeration, and
// withIds() fills it from the graph at run time. That is what makes a dangling reference impossible by construction,
// and it is why these contracts hold no `pattern` for ids - llama.cpp's grammar turned "^$|^[a-z]...$" into a literal
// '^' before every id and a literal '$' for "none", which cost the first packaged runs every parent they had.
#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "nexa/foundation/serialization.hpp"
#include "nexa/knowledge/graph.hpp"
#include "nexa/knowledge/relations.hpp"

namespace nexa::knowledge::contracts {

using nexa::foundation::Json;

inline const char* subjectSchemaText() {
  return R"JSON({
  "$schema": "https://json-schema.org/draft/2020-12/schema",
  "$id": "nexa/physical-subject/v1",
  "title": "Physical subject and systems (pass A1)",
  "description": "The first, fastest answer, and the first thing a person sees: what the thing is, and the three to five major systems an engineer names before listing parts. Nothing else - no parts, no purpose, no prose - so it comes back in seconds on a small local model. Parts follow in pass A2 under a contract that enumerates these systems.",
  "type": "object",
  "additionalProperties": false,
  "required": ["subject", "systems"],
  "properties": {
    "subject": {"type": "string", "minLength": 1, "maxLength": 80,
                "description": "The thing itself, named as an engineer names it: 'single-cylinder four-stroke engine', never what it does."},
    "systems": {"type": "array", "minItems": 1, "maxItems": 5,
                "description": "The major groupings. A system groups parts and is never itself a part.",
                "items": {"type": "string", "minLength": 1, "maxLength": 40}}
  }
}
)JSON";
}

inline const char* partsSchemaText() {
  return R"JSON({
  "$schema": "https://json-schema.org/draft/2020-12/schema",
  "$id": "nexa/physical-parts/v1",
  "title": "Physical parts (pass A2)",
  "description": "The essential parts of the thing, each assigned to one of the systems pass A1 named - the dozen or so parts that make it what it is and make it work, not every fastener and not the accessories around it. System ids are enumerated (NEXA fills $defs.systemId at run time), so a part cannot be filed under a system that does not exist. NEXA derives part ids from the names. Distinct parts stay distinct: an intake valve and an exhaust valve are two parts. Stages of a cycle, materials and operations are not parts.",
  "type": "object",
  "additionalProperties": false,
  "required": ["parts"],
  "properties": {
    "parts": {
      "type": "array",
      "minItems": 1,
      "maxItems": 25,
      "items": {
        "type": "object",
        "additionalProperties": false,
        "required": ["system", "name"],
        "properties": {
          "system": { "$ref": "#/$defs/systemId" },
          "name": { "type": "string", "minLength": 1, "maxLength": 40 }
        }
      }
    }
  },
  "$defs": {
    "systemId": { "type": "string", "enum": ["<system id>"] }
  }
}
)JSON";
}

inline const char* hierarchySchemaText() {
  return R"JSON({
  "$schema": "https://json-schema.org/draft/2020-12/schema",
  "$id": "nexa/physical-hierarchy/v1",
  "title": "Physical hierarchy (pass B1)",
  "description": "For every part of the outline, the part it is mounted in or on, or the empty string for a part mounted on the thing itself. Ids are enumerated: NEXA fills $defs.partId and $defs.parentId from the outline at run time and lists one property per part, so an answer cannot name a part that does not exist, cannot name a system, and cannot name the thing itself. This template carries placeholders; contracts::hierarchySchema(graph) instantiates it. A part must not be its own parent or its own descendant - that is checked after reading.",
  "type": "object",
  "additionalProperties": false,
  "required": ["parents"],
  "properties": {
    "parents": {
      "type": "object",
      "additionalProperties": false,
      "required": ["<part id>"],
      "properties": {
        "<part id>": { "$ref": "#/$defs/parentId" }
      }
    }
  },
  "$defs": {
    "partId": { "type": "string", "enum": ["<part id>"] },
    "parentId": { "type": "string", "enum": ["", "<part id>"] }
  }
}
)JSON";
}

inline const char* relationshipsSchemaText() {
  return R"JSON({
  "$schema": "https://json-schema.org/draft/2020-12/schema",
  "$id": "nexa/physical-relationships/v2",
  "title": "Physical relationships (pass B2)",
  "description": "How the outline's parts are held together and what acts on what. Version 2 (checkpoint N2) removed the model-authored list of build operations: what NEXA needs in order to build a thing is derived from the structure by NEXA's planner, never authored by a model. Endpoints are enumerated part ids (NEXA fills $defs.partId at run time), so a relationship cannot name a system, the thing itself, or a part that does not exist. At least one relationship, because a set of parts with nothing said about how they connect is a list, not a system; at most forty, so the answer fits a small model's room. Direction matters: 'piston slides_in cylinder', 'connecting_rod rotates_about crankshaft'.",
  "type": "object",
  "additionalProperties": false,
  "required": ["relationships"],
  "properties": {
    "relationships": {
      "type": "array",
      "minItems": 1,
      "maxItems": 40,
      "items": {
        "type": "object",
        "additionalProperties": false,
        "required": ["from", "type", "to"],
        "properties": {
          "from": { "$ref": "#/$defs/partId" },
          "type": {
            "type": "string",
            "enum": ["attached_to", "contains", "supports", "rotates_about", "slides_in", "drives", "seals_against", "conducts_to", "adjacent_to", "above", "below", "intersects", "aligned_with", "opens_through", "connects", "supplies"]
          },
          "to": { "$ref": "#/$defs/partId" },
          "axis": { "type": "string", "enum": ["x", "y", "z", "none"] }
        }
      }
    }
  },
  "$defs": {
    "partId": { "type": "string", "enum": ["<part id>"] }
  }
}
)JSON";
}

inline const char* dimensionsSchemaText() {
  return R"JSON({
  "$schema": "https://json-schema.org/draft/2020-12/schema",
  "$id": "nexa/physical-dimensions/v2",
  "title": "Physical dimensions, materials, shapes, roles and material behaviour (pass B3)",
  "description": "What the model can suggest about the parts' sizes, materials, nearest primitive shapes, roles, how each material behaves and the precision the thing needs, and what it could not decide. Version 2 (checkpoint N2): material behaviour and precision are semantic needs from which NEXA derives what it must be able to build; the model never names build operations. Asked last, after structure and motion, because a person can look at a hierarchy without sizes but not at sizes without a hierarchy. Every part id is enumerated (NEXA fills $defs.partId at run time). Sizes carry provenance, and a model may only ever say 'estimated' or 'unknown' - it has measured nothing. Bounded so the answer fits a small model's room.",
  "type": "object",
  "additionalProperties": false,
  "required": ["dimensions", "materials", "shapes", "roles", "material_behaviours", "precision", "uncertainties"],
  "properties": {
    "dimensions": {
      "type": "array",
      "maxItems": 12,
      "description": "The sizes that fix the thing's proportions, in SI units, each labelled as an estimate.",
      "items": {
        "type": "object",
        "additionalProperties": false,
        "required": ["part", "measure", "value", "unit", "provenance"],
        "properties": {
          "part": { "$ref": "#/$defs/partId" },
          "measure": { "type": "string", "enum": ["length", "width", "height", "diameter", "radius", "thickness", "bore", "stroke", "pitch", "mass", "angle"] },
          "value": { "type": "number" },
          "unit": { "type": "string", "enum": ["m", "cm", "mm", "deg", "rad", "kg", "g"] },
          "provenance": { "type": "string", "enum": ["estimated", "unknown"], "description": "A model has measured nothing, so these are the only two values it may use." }
        }
      }
    },
    "materials": {
      "type": "array",
      "maxItems": 40,
      "items": {
        "type": "object",
        "additionalProperties": false,
        "required": ["part", "material"],
        "properties": {
          "part": { "$ref": "#/$defs/partId" },
          "material": { "type": "string", "minLength": 1, "maxLength": 40 }
        }
      }
    },
    "shapes": {
      "type": "array",
      "maxItems": 40,
      "description": "The nearest primitive for each part, for the day geometry is built from this.",
      "items": {
        "type": "object",
        "additionalProperties": false,
        "required": ["part", "shape"],
        "properties": {
          "part": { "$ref": "#/$defs/partId" },
          "shape": { "type": "string", "enum": ["box", "cylinder", "sphere", "cone", "torus", "disc", "tube", "plate", "rod", "profile", "unknown"] }
        }
      }
    },
    "roles": {
      "type": "object",
      "additionalProperties": false,
      "description": "What kind of thing each part is in the construction of the whole: structural_element (a part that carries load or encloses: a chassis rail, a hull plate, a mast), space (a volume people or things occupy: a cabin, a hold), level (one of the stacked heights of a thing: a deck), surface (a finish or covering on another part: paint, cladding), opening (an aperture cut into another part: a hatch, a porthole), circulation (a part people use to move between levels: a ladder, a gangway, a ramp), equipment (fixtures, appliances, pipes, wiring), mechanism (a part that moves or drives), anatomical_structure, or unknown. One entry per part id (NEXA fills the keys at run time), so no part is left without a role; 'unknown' is the honest answer when the model cannot say.",
      "required": ["<part id>"],
      "properties": { "<part id>": { "$ref": "#/$defs/role" } }
    },
    "material_behaviours": {
      "type": "object",
      "additionalProperties": false,
      "description": "How each part's material behaves: rigid (concrete, steel, timber, glass), flexible (a hose, a spring, a cable), soft_tissue (muscle, skin, an organ), fluid (water, oil, air in a duct), granular (soil, gravel, sand), or unknown. One entry per part id (NEXA fills the keys at run time).",
      "required": ["<part id>"],
      "properties": { "<part id>": { "$ref": "#/$defs/material_behaviour" } }
    },
    "precision": {
      "type": "string",
      "enum": ["coarse", "fitted", "machined", "unknown"],
      "description": "The precision the thing as a whole needs to work: coarse (a large structure, a park), fitted (furniture, a bicycle frame), machined (an engine, a gearbox, an instrument), or unknown."
    },
    "uncertainties": {
      "type": "array",
      "maxItems": 8,
      "description": "What the model could not decide about how the thing is put together. An empty list is the honest answer when nothing is in doubt.",
      "items": { "type": "string", "minLength": 1, "maxLength": 160 }
    }
  },
  "$defs": {
    "partId": { "type": "string", "enum": ["<part id>"] },
    "role": { "type": "string", "enum": ["structural_element", "space", "level", "surface", "opening", "circulation", "equipment", "mechanism", "anatomical_structure", "unknown"] },
    "material_behaviour": { "type": "string", "enum": ["rigid", "flexible", "soft_tissue", "fluid", "granular", "unknown"] }
  }
}
)JSON";
}

inline const char* behaviourSchemaText() {
  return R"JSON({
  "$schema": "https://json-schema.org/draft/2020-12/schema",
  "$id": "nexa/physical-behaviour/v2",
  "title": "Physical behaviour (pass C)",
  "description": "Asked only when the thing operates, moves or changes - a classroom is never asked. Which parts move, how, what drives them, and the named stages of one complete cycle. Part ids and drivers are enumerated (NEXA fills $defs.partId and $defs.driverId at run time), so a behaviour cannot belong to a part that does not exist or be driven by a system. Version 2 replaced a pattern-typed driver whose grammar forced a literal '^' before every id. Bounded so the answer fits a small model's room. This is what makes a result 4D rather than a still model.",
  "type": "object",
  "additionalProperties": false,
  "required": ["behaviours", "cycle"],
  "properties": {
    "behaviours": {
      "type": "array",
      "minItems": 1,
      "maxItems": 20,
      "items": {
        "type": "object",
        "additionalProperties": false,
        "required": ["part", "kind", "axis"],
        "properties": {
          "part": { "$ref": "#/$defs/partId" },
          "kind": { "type": "string", "enum": ["rotate", "translate", "open_close", "state_change", "flow"] },
          "axis": { "type": "string", "enum": ["x", "y", "z", "none"] },
          "amount": { "type": "number", "description": "Degrees for a rotation, metres for a translation." },
          "period_s": { "type": "number", "exclusiveMinimum": 0 },
          "phase_fraction": { "type": "number", "minimum": 0, "maximum": 1, "description": "Where in the cycle it starts, so the parts of one mechanism stay in step." },
          "driven_by": { "$ref": "#/$defs/driverId", "description": "The part whose motion causes this one; empty for a prime mover." }
        }
      }
    },
    "states": {
      "type": "array",
      "maxItems": 12,
      "description": "Named conditions the thing can be in, if any: open, closed, running, cold.",
      "items": { "type": "string", "minLength": 1, "maxLength": 60 }
    },
    "cycle": {
      "type": "object",
      "additionalProperties": false,
      "required": ["name", "duration_s", "stages"],
      "description": "One complete operating cycle, stage by stage and in order.",
      "properties": {
        "name": { "type": "string", "minLength": 1, "maxLength": 80 },
        "duration_s": { "type": "number", "exclusiveMinimum": 0 },
        "stages": {
          "type": "array",
          "minItems": 1,
          "maxItems": 12,
          "items": {
            "type": "object",
            "additionalProperties": false,
            "required": ["name", "at_fraction"],
            "properties": {
              "name": { "type": "string", "minLength": 1, "maxLength": 60 },
              "at_fraction": { "type": "number", "minimum": 0, "maximum": 1 },
              "describes": { "type": "string", "maxLength": 120 }
            }
          }
        }
      }
    }
  },
  "$defs": {
    "partId": { "type": "string", "enum": ["<part id>"] },
    "driverId": { "type": "string", "enum": ["", "<part id>"] }
  }
}
)JSON";
}

// ---- the templates as JSON, for the drift test and for instantiation
inline Json subjectSchema() { return Json::parse(subjectSchemaText()); }
inline Json partsTemplate() { return Json::parse(partsSchemaText()); }
inline Json hierarchyTemplate() { return Json::parse(hierarchySchemaText()); }
inline Json relationshipsTemplate() { return Json::parse(relationshipsSchemaText()); }
inline Json dimensionsTemplate() { return Json::parse(dimensionsSchemaText()); }
inline Json behaviourTemplate() { return Json::parse(behaviourSchemaText()); }

/**
 * Fills a template's placeholder enumerations with the graph's part ids. $defs.partId admits exactly the ids;
 * $defs.parentId and $defs.driverId admit the ids and "" (mounted on the thing itself / a prime mover). A "parents"
 * object gets one required property per part. Called with at least one part - the outline contract guarantees it.
 */
inline Json withIds(Json schema, const std::vector<std::string>& ids) {
  Json idEnum = Json::array(); for (const auto& id : ids) idEnum.push_back(id);
  Json optionalEnum = Json::array({""}); for (const auto& id : ids) optionalEnum.push_back(id);
  if (schema.contains("$defs")) {
    Json& defs = schema["$defs"];
    if (defs.contains("partId")) defs["partId"]["enum"] = idEnum;
    if (defs.contains("parentId")) defs["parentId"]["enum"] = optionalEnum;
    if (defs.contains("driverId")) defs["driverId"]["enum"] = optionalEnum;
  }
  if (schema.contains("properties") && schema["properties"].contains("parents")) {
    Json props = Json::object(); Json required = Json::array();
    for (const auto& id : ids) { props[id] = Json{{"$ref", "#/$defs/parentId"}}; required.push_back(id); }
    schema["properties"]["parents"]["properties"] = props;
    schema["properties"]["parents"]["required"] = required;
  }
  // roles: one required entry per part, the same closed form - an open list came back for 6 of 16 parts
  if (schema.contains("properties") && schema["properties"].contains("roles") && schema["properties"]["roles"].value("type", "") == "object") {
    Json props = Json::object(); Json required = Json::array();
    for (const auto& id : ids) { props[id] = Json{{"$ref", "#/$defs/role"}}; required.push_back(id); }
    schema["properties"]["roles"]["properties"] = props;
    schema["properties"]["roles"]["required"] = required;
  }
  // material behaviours (N2): the same closed keyed form, one required entry per part
  if (schema.contains("properties") && schema["properties"].contains("material_behaviours") && schema["properties"]["material_behaviours"].value("type", "") == "object") {
    Json props = Json::object(); Json required = Json::array();
    for (const auto& id : ids) { props[id] = Json{{"$ref", "#/$defs/material_behaviour"}}; required.push_back(id); }
    schema["properties"]["material_behaviours"]["properties"] = props;
    schema["properties"]["material_behaviours"]["required"] = required;
  }
  // A ceiling a model can reach is a ceiling it will reach: the 3B filled forty relationship slots for eight parts and
  // ran out of room. So the per-list bounds follow the part count, never above the template's own maximum.
  const int n = static_cast<int>(ids.size());
  auto cap = [&](const char* key, int wanted) {
    if (!schema.contains("properties") || !schema["properties"].contains(key)) return;
    Json& list = schema["properties"][key];
    const int templateMax = list.value("maxItems", wanted);
    list["maxItems"] = std::min(templateMax, std::max(1, wanted));
  };
  cap("relationships", 3 * n);
  cap("materials", n);
  cap("shapes", n);
  cap("behaviours", 2 * n);
  return schema;
}

/** How many entries an instantiated list may hold - the same numbers withIds() set, for the caller sizing a token budget. */
inline int listBound(const Json& schema, const char* key) {
  if (!schema.contains("properties") || !schema["properties"].contains(key)) return 0;
  return schema["properties"][key].value("maxItems", 0);
}
/** The parts contract admits exactly the systems A1 named. */
inline Json partsSchema(const PhysicalGraph& g) {
  Json schema = partsTemplate();
  Json e = Json::array(); for (const auto& s : g.systems) e.push_back(s.id);
  schema["$defs"]["systemId"]["enum"] = e;
  return schema;
}
inline Json hierarchySchema(const PhysicalGraph& g) { return withIds(hierarchyTemplate(), g.partIds()); }
/** The relationship contract: endpoints are the graph's ids, and the predicate names come from the ONE canonical table (N7R.1). */
inline Json relationshipsSchema(const PhysicalGraph& g) {
  Json s = withIds(relationshipsTemplate(), g.partIds());
  Json names = Json::array(); for (const auto& n : storedRelationNames()) names.push_back(n);
  s["properties"]["relationships"]["items"]["properties"]["type"]["enum"] = names;
  return s;
}
inline Json dimensionsSchema(const PhysicalGraph& g) { return withIds(dimensionsTemplate(), g.partIds()); }

// ---- protocol v4: pass B3 split in two --------------------------------------------------------------------------
//
// B3 asked for sizes, roles, materials, shapes, material behaviour, precision and uncertainties in one document. On
// the owner's run of 2026-09-20 that document was given a ceiling of 1260 tokens and the call was still generating
// after 305 s - two thirds of the whole run, in one pass, with nothing on screen until it landed.
//
// The two halves are not equally urgent. ROLES decide what NEXA must be able to build: a part whose role is `space`
// is what makes the planner require spatial.space-layout/v1, and dimensions fix the proportions. Nothing can be
// built without them. Materials, nearest shapes and material behaviour change how the thing LOOKS and what physics
// it needs; a provider default covers them, and the world stands without them.
//
// So B3a asks for what must exist before anything can be built, and the world is raised the moment it lands. B3b
// refines it afterwards. Both halves are cut from the same template, so every field keeps the exact definition it
// had in v3 - the split changes when a field is asked for, never what it means.
inline Json sizesTemplate() {
  Json t = dimensionsTemplate();
  t["$id"] = "nexa/physical-sizes/v1";
  t["title"] = "Sizes and roles (pass B3a)";
  t["description"] = "What each part IS in the construction, and how big it is. Asked first of the two halves of B3 "
                     "because nothing can be built without it: a part's role decides which construction capability "
                     "NEXA must have, and the sizes fix the proportions. Every part id is enumerated.";
  t["required"] = Json::array({"dimensions", "roles", "precision"});
  for (const char* k : {"materials", "shapes", "material_behaviours", "uncertainties"}) t["properties"].erase(k);
  t["$defs"].erase("material_behaviour");
  return t;
}
inline Json materialsTemplate() {
  Json t = dimensionsTemplate();
  t["$id"] = "nexa/physical-materials/v1";
  t["title"] = "Materials, shapes and material behaviour (pass B3b)";
  t["description"] = "What each part is MADE OF and the nearest primitive to its shape, with what the model could "
                     "not decide. Asked after the world has already been raised from B3a: every field here refines "
                     "something that already stands, and a provider default covers any of it that does not arrive.";
  t["required"] = Json::array({"materials", "shapes", "material_behaviours", "uncertainties"});
  for (const char* k : {"dimensions", "roles", "precision"}) t["properties"].erase(k);
  t["$defs"].erase("role");
  return t;
}
inline Json sizesSchema(const PhysicalGraph& g) { return withIds(sizesTemplate(), g.partIds()); }
// withIds already caps materials and shapes to one entry per part, so nothing more is needed here. (An earlier
// version of this function capped them again, on my mistaken belief that the template's flat 40 reached the model.
// It never did: the measured 1260-token ceiling is 336 for dimensions + 512 for materials, shapes, roles and
// behaviours + 280 for uncertainties + 132 overhead, which is the capped arithmetic, not the uncapped.)
inline Json materialsSchema(const PhysicalGraph& g) { return withIds(materialsTemplate(), g.partIds()); }
inline Json behaviourSchema(const PhysicalGraph& g) { return withIds(behaviourTemplate(), g.partIds()); }

// ---- what the model is told, per pass. Short, because every token of instruction is a token the person waits for.
//
// PROTOCOL VERSION (N7R.3). v1 taught the frozen home's own answers inside the instructions ("an aperture cut into the part that holds it",
// "a part that joins two others is stated once per part it reaches", role examples of walls, foundations and staircases, and a repair line that said
// "use opens_through"). v2 defines what each predicate and role MEANS and takes any example from a category the frozen
// evaluation does not cover. Scores measured under v1 (the N7 runs and the N7A diagnostic) and under v2 are answers to
// different questions and are NOT directly comparable; every run records which it used.
inline const char* kModelProtocolVersion = "v4-split-b3";

inline const char* subjectInstruction() {
  return "Name the thing the request asks for, as an engineer names the thing itself - not what it does - and its major "
         "systems: the three to five groupings an engineer names before listing parts. Nothing else. Reply with the JSON "
         "document and nothing else.";
}
inline const char* partsInstruction() {
  return "You are given a physical thing and its systems, by id. List its essential parts, each under one of those "
         "systems, the way an engineer lists them: the dozen or so parts that make it what it is and make it work - not "
         "every fastener, and not the accessories around it. Include the parts the request does not mention. Distinct "
         "parts stay distinct - an intake valve and an exhaust valve are two parts. A system is never a part; the stages "
         "of a cycle, materials and operations are not parts. Short plain names. Reply with the JSON document and nothing else.";
}
inline const char* hierarchyInstruction() {
  return "You are given the parts of a physical thing, by id. For each part, give the id of the part it is mounted in "
         "or on, or \"\" when it is mounted on the thing itself. The thing itself and its systems are not parents. A "
         "part cannot be its own parent or its own descendant. Reply with the JSON document and nothing else.";
}
inline const char* relationshipsInstruction() {
  return "You are given the parts of a physical thing, by id. Say how they are held together and what acts on what: "
         "what is attached to what, what supports what (the carrier first, then what rests on it), what slides in what, "
         "what rotates about what, what drives what; and where they are: what is above or below what, what opens "
         "through what (an aperture first, then the part it is cut into), what connects what (a part that joins two "
         "others is stated once per thing it reaches). Direction matters: the moving, upper or inserted part comes "
         "first; the part it moves in, rests on or passes through comes second. Use only the ids you are given. "
         "Reply with the JSON document and nothing else.";
}
inline const char* dimensionsInstruction() {
  return "You are given the parts of a physical thing, by id. Suggest the sizes that fix its proportions, in SI units, "
         "marked as estimates; the material of each part where you know it; the nearest primitive shape of each part; "
         "and, for every part by id, its role in the construction: structural_element (a part that carries load or "
         "encloses, such as a chassis rail or a hull plate), space (a volume people or things occupy, such as a cabin), "
         "level (one of the stacked heights of a thing, such as a deck of a ship), surface (a finish or covering on "
         "another part, such as paint or cladding), opening (an aperture cut into another part, such as a hatch or a "
         "porthole), circulation (a part people use to move between levels, such as a ladder or a gangway), equipment "
         "(fixtures, pipes, wiring, appliances), mechanism (a part that moves or drives), anatomical_structure, or "
         "unknown; for every part by id, how its material behaves: rigid, flexible, soft_tissue, fluid, granular or "
         "unknown; and the precision the thing as a whole needs: coarse (a large structure), fitted (furniture, a "
         "bicycle frame), machined (an engine, an instrument), or unknown. "
         "Anything you could not decide goes in uncertainties. Use only the ids you are given. Reply with the "
         "JSON document and nothing else.";
}
inline const char* sizesInstruction() {
  return "You are given the parts of a physical thing, by id. For every part by id, give its role in the "
         "construction: structural_element (a part that carries load or encloses, such as a chassis rail or a hull "
         "plate), space (a volume people or things occupy, such as a cabin), level (one of the stacked heights of a "
         "thing, such as a deck of a ship), surface (a finish or covering on another part, such as paint or "
         "cladding), opening (an aperture cut into another part, such as a hatch or a porthole), circulation (a part "
         "people use to move between levels, such as a ladder or a gangway), equipment (fixtures, pipes, wiring, "
         "appliances), mechanism (a part that moves or drives), anatomical_structure, or unknown. Suggest the sizes "
         "that fix the thing's proportions, in SI units, marked as estimates. Give the precision the thing as a "
         "whole needs: coarse (a large structure), fitted (furniture, a bicycle frame), machined (an engine, an "
         "instrument), or unknown. Use only the ids you are given. Reply with the JSON document and nothing else.";
}
inline const char* materialsInstruction() {
  return "You are given the parts of a physical thing, by id. Give the material of each part where you know it; the "
         "nearest primitive shape of each part; and, for every part by id, how its material behaves: rigid, "
         "flexible, soft_tissue, fluid, granular or unknown. Anything you could not decide goes in uncertainties. "
         "Use only the ids you are given. Reply with the JSON document and nothing else.";
}

inline const char* behaviourInstruction() {
  return "You are given the parts of a physical thing that operates, by id. Say which parts move and how - rotate, "
         "translate, open and close - what drives each, and the named stages of one complete operating cycle in "
         "order. Use only the ids you are given. Reply with the JSON document and nothing else.";
}

}  // namespace nexa::knowledge::contracts
