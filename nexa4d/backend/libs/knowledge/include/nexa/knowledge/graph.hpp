// nexa::knowledge — the typed physical graph.
//
// What a local model says about a thing arrives as JSON at the adapter boundary and becomes these types there. Nothing
// past that boundary handles JSON: the validator, the application and the interface all work on values with names.
//
// Six bounded passes build one graph. The subject and systems (A1) come back in seconds and are shown at once, the
// essential parts (A2) follow; hierarchy (B1),
// relationships (B2) and sizes (B3) follow, each with the known part ids enumerated in its contract so nothing can
// be named that does not exist; behaviour (C) is asked only of things that operate. A graph therefore has a `completed` set saying which passes have landed, and consumers must not read a
// field that has not.
//
// Sizes carry provenance. A model has measured nothing, so anything it says is at best `estimated`; `user_stated`,
// `retrieved_reference`, `provider_default` and `derived` are for NEXA to set later, from sources that earn them. The
// interface shows an estimate as an estimate. A number with no provenance is a bug.
#pragma once

#include <cctype>
#include <cstdint>
#include <limits>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "nexa/foundation/serialization.hpp"

namespace nexa::knowledge {

using nexa::foundation::Json;

// Where a statement came from. UserStated: the sentence. RetrievedReference: a licensed local source, selected by the
// model. ModelInferred: the model alone. Derived: NEXA computed it. Estimated: a model's guess at a size. Unknown.
enum class Provenance { UserStated, RetrievedReference, ProviderDefault, Derived, ModelInferred, Estimated, Unknown };
enum class Shape { Box, Cylinder, Sphere, Cone, Torus, Disc, Tube, Plate, Rod, Profile, Unknown };
// What kind of thing a part is in the construction of the whole - generic construction concepts, never a category.
// A "ground floor" may be a level (a storey), a space (a room) or a structural element (a slab); the role keeps that apart.
enum class PartRole { StructuralElement, Space, Level, Surface, Opening, Circulation, Equipment, Mechanism, AnatomicalStructure, Unknown };
enum class Axis { X, Y, Z, None };
// Functional: attached_to, contains, supports, rotates_about, slides_in, drives, seals_against, conducts_to, connects,
// supplies. Spatial: adjacent_to, above, below, intersects, aligned_with, opens_through (a door through a wall).
enum class RelationType { AttachedTo, Contains, Supports, RotatesAbout, SlidesIn, Drives, SealsAgainst, ConductsTo, AdjacentTo,
                          Above, Below, Intersects, AlignedWith, OpensThrough, Connects, Supplies, RealizedBy };
enum class Motion { Rotate, Translate, OpenClose, StateChange, Flow };
enum class Measure { Length, Width, Height, Diameter, Radius, Thickness, Bore, Stroke, Pitch, Mass, Angle };
// Semantic needs (N2): how a part's material behaves, and the precision the whole thing needs. NEXA's planner derives
// what it must be able to build from these; a model never names build operations.
enum class MaterialBehaviour { Rigid, Flexible, SoftTissue, Fluid, Granular, Unknown };
enum class Precision { Coarse, Fitted, Machined, Unknown };
enum class Unit { M, Cm, Mm, Deg, Rad, Kg, G };
// The passes, each a bounded question with the known ids enumerated in its contract. Hierarchy, relationships and
// sizes used to be one 1600-token structure document; a 14-part answer did not fit and the whole pass was lost.
// Systems is A1 (the subject and its systems, seconds); Outline is A2 (the parts under those systems).
enum class Pass { Systems, Outline, Hierarchy, Relationships, Dimensions, Behaviour };

// What a named system turned out to BE (the representation repair of 2026-09-13). Pass A1 asks for "the groupings an
// engineer names before listing parts", and a model may answer with a functional grouping ("Structural Frame") or with
// a PHYSICAL AGGREGATE - a thing with extent that is made of parts ("Walls", "Roof", "Foundation"). Pass A2's contract
// then says a system is never a part, so an aggregate named as a system could never become one, and the thing itself
// was lost: all three 7B runs of the frozen home named Walls as a system, listed only 'siding' under it, and produced
// no wall. The three states are kept apart so the gap can be named and, later, filled.
//
//   NotPhysical     a functional grouping. It organises parts and is not a thing itself
//   Materialized    a physical aggregate whose parts include the thing itself
//   Unmaterialized  a physical aggregate with NOTHING under it that is the thing - the gap that must be filled
enum class Materialization { NotPhysical, Materialized, Unmaterialized };
inline const char* name(Materialization m) {
  switch (m) { case Materialization::Materialized: return "materialized"; case Materialization::Unmaterialized: return "unmaterialized"; default: return "not_physical"; }
}
inline std::optional<Materialization> materializationFrom(const std::string& s) {
  if (s == "materialized") return Materialization::Materialized;
  if (s == "unmaterialized") return Materialization::Unmaterialized;
  if (s == "not_physical") return Materialization::NotPhysical;
  return std::nullopt;
}

struct PhysicalSystem {
  std::string id, name, purpose;
  // Set by classifySystems() (materialization.hpp), never by a model. `note` says in ordinary words how it was decided.
  Materialization materialization = Materialization::NotPhysical;
  std::string note;
  std::vector<std::string> materialised_by;   // the part ids that make the aggregate a thing, when it is one
};

/** Where a person put some of a part's copies (N8 step 5): how many, on which storey (its part id, or empty), on which
 *  side, in the person's own word (front, back, left, right, or a compass point; empty when not said). The copies
 *  beyond these follow the builder's convention. */
struct PartPlacement { int count = 1; std::string level, side; };

struct PhysicalPart {
  std::string id, name, system, parent, material;
  int count = 1;
  Shape shape = Shape::Unknown;
  PartRole role = PartRole::Unknown;                   // asked in pass B3; Unknown until then, and a spatial plan needs it
  MaterialBehaviour material_behaviour = MaterialBehaviour::Unknown;   // asked in pass B3 (N2)
  Provenance provenance = Provenance::ModelInferred;   // RetrievedReference when a licensed source offered this part and the model kept it
  std::string source;                                  // that source's name; empty for the model alone
  std::string claim_id;                                // N4: the normalised claim it came from, when retrieved
  // Whether anyone SAID how many: the person ("add four windows", "there are six"), the request ("two hinges"), or the
  // model by listing the part more than once. A count nobody stated is the capability's convention to choose, and the
  // sketch and the build must choose it the same way (2026-10-02: the sketch drew a window on every side, the build
  // drew the one window the knowledge pack's "window" stood for). Last, so every existing {..} initialiser still reads.
  bool count_stated = false;
  std::vector<PartPlacement> placed;                   // N8 step 5: where the person put some of its copies; last, for the same reason
  // The inverse of `placed` (owner's run 2026-10-19 18:51: "remove 1 window in front of house ground floor"): copies the
  // person took away, by floor and side. `count` is what is left; the builder lays out count + taken copies exactly as
  // before and leaves these out, so taking one window away moves no other window.
  std::vector<PartPlacement> taken;
  // NEXA added this part because the thing needs it and nobody named it (completion), whatever its provenance - a part
  // a licensed source lists and the model never said is as much NEXA's assumption as one NEXA worked out, and the person
  // is told so after the build (owner's process of 2026-10-22). Written only when true; last, for the same reason.
  bool added_by_nexa = false;
};

struct PhysicalRelation {
  std::string from, to, note;
  RelationType type = RelationType::AttachedTo;
  Axis axis = Axis::None;
  Provenance provenance = Provenance::ModelInferred;
  std::string source;
  std::string claim_id;
};

struct PhysicalDimension {
  std::string part;
  Measure measure = Measure::Length;
  double value = 0.0;
  Unit unit = Unit::M;
  Provenance provenance = Provenance::Unknown;
  // Who stated the number, when it was not the model: "the request", or a person's amendment quoted. Empty for the
  // model's own numbers - which is why a user_stated size WITHOUT a source is caught as an estimate dressed as fact.
  std::string source;
  // Every dimension is stored in metres, kilograms or degrees as well, so nothing downstream converts twice.
  double si() const {
    switch (unit) {
      case Unit::Cm: return value / 100.0;
      case Unit::Mm: return value / 1000.0;
      case Unit::G: return value / 1000.0;
      case Unit::Rad: return value * 57.29577951308232;
      default: return value;
    }
  }
};

struct PhysicalBehaviour {
  std::string part, driven_by, note;
  Motion kind = Motion::Rotate;
  Axis axis = Axis::None;
  std::optional<double> amount, period_s, phase_fraction;
  Provenance provenance = Provenance::ModelInferred;
  std::string source;
  std::string claim_id;
};

/** A whole part the person took away ("remove the roof", 2026-10-19), kept with the relations it had: the builder's
 *  gate is judged again with it put back, so a requirement it met is met by the person's word, not refilled by NEXA. */
struct TakenAway { PhysicalPart part; std::vector<PhysicalRelation> relations; std::string source; };

/**
 * What the person's brief asks the design to hold that the sentence's own reader does not (2026-10-30, the owner's second
 * brief and direction of 12:10: gather, keep it as relations, decide). One kind of occupied space and how many of it ("3
 * BHK": three of one kind, one each of two more); the other names the meaning gives the kind, so a space the answer calls
 * by one of them counts as it; the words it was read from and who gave their meaning - a document by its publisher, title
 * and link, with its own sentence, or NEXA's model, marked so. Read from the first sentence (application/brief_programme.hpp).
 */
struct BriefSpace {
  std::string kind;
  int count = 0;
  std::vector<std::string> names;            // the kind first, then the other names its meaning gives it
  std::string said, word;                    // the words of the sentence, and the word whose meaning brought it
  std::string meaning_by, source, quote;     // document | model | person; who, and their own sentence
  std::string count_basis;                   // why the count is what it is when no number was said ("separate toilet": one, named once)
};
/** How the brief says kinds of space stand to each other (2026-10-30, checkpoint D of the owner's ruling of 20:30): one of
 *  the stored relations of relations.hpp, in its stored direction, so the plan and the checks read the same predicate.
 *  "store beside kitchen": adjacent_to(store, kitchen), near, a shared wall not asked; "separate toilet": `denied`, no
 *  space contains the toilet - a room of its own. `from` is empty for a relation said of one kind. */
struct BriefRelation {
  std::string predicate, from, to;
  bool denied = false, shares_wall = false;
  std::string said, words;                   // the person's words, and the relation words among them
  std::string source, basis;                 // who gave the relation words' meaning, and their own words
  std::string says;                          // the line that says it, in the vocabulary's words
};
/** Something else the brief says that bounds the design (2026-10-30, checkpoint D): who it is for, the money, the land, a
 *  road beside it, which way it faces - typed, with the person's own words and who gave each word's meaning. `role` is the
 *  brief vocabulary's role id (data); the fields a role does not use stay empty. */
struct BriefFact {
  std::string role, said, word;              // the vocabulary's role; the words of the sentence; the word whose meaning placed it
  std::string meaning_by, source, quote;     // document | model | person | vocabulary; who, and their own sentence
  std::string kind;                          // a kind of part, for a role that has kinds and is not the design's spaces
  int count = 0;
  double amount = 0.0;                       // a sum of money, in `currency`
  std::string currency, currency_basis, bound;   // why a currency nobody said was taken; at most, about, at least
  bool currency_said = false;
  std::string measure;                       // extent, area, length, count, amount, direction, side
  std::vector<double> values_said, values_si;    // a size as said, and in metres (square metres for an area)
  std::string unit_said;
  bool unit_missing = false;
  std::string side, direction;               // a road's side (empty: not said); the compass direction faced
  double bearing = 0.0;
  std::string read_as, written_out_of;       // a word read as one it is one letter off; the word whose written-out words it came from
};
/** Where the thing is built (2026-10-30, checkpoint E): a listed place the person named - in the brief, or answering
 *  NEXA's question - with the country it is in, the list that names it, and the person's own words. Empty when nobody
 *  said: then nothing local (rates, rules) applies, and the account says so. */
struct BriefPlace {
  std::string name, in, source, said;
  bool empty() const { return name.empty(); }
};
struct BriefRead {
  std::vector<BriefSpace> spaces;
  std::vector<BriefRelation> relations;      // checkpoint D
  std::vector<BriefFact> facts;              // checkpoint D: what else the brief says, not designed from yet (said to the person)
  BriefPlace place;                          // checkpoint E
  std::vector<double> site_m;                // the plot's two plan sizes in metres, when the brief gives them (checkpoint G: the house fits it)
  // how many storeys a word of the brief means, and from whom ("duplex": 2, a document's definition), with a second
  // meaning a source gives (said to the person, never built); 0 when no word of the brief says a number of storeys
  int level_count = 0;
  std::string level_word, level_said, level_by, level_source, level_quote, level_other, level_other_source;
  // the architectural language a word of the brief names (2026-11-05: "modern", a style id of the style catalogue),
  // the word, the words it was read from, and who gave the meaning; empty when no word names one
  std::string style, style_word, style_said, style_by, style_source;
  /** Nothing the design is asked to hold: no spaces, no relations between them, no number of storeys, no style (the
   *  facts alone ask nothing of the design yet, so a brief of only those plans as it did). */
  bool empty() const { return spaces.empty() && relations.empty() && level_count == 0 && style.empty(); }
  bool anything() const { return !empty() || !facts.empty() || !place.empty(); }
};

struct CycleStage { std::string name, describes; double at_fraction = 0.0; };
struct Cycle { std::string name; double duration_s = 0.0; std::vector<CycleStage> stages; };

struct PhysicalGraph {
  // `subject` is what the model called the thing, once it has been checked against `requested_subject` - the noun
  // phrase NEXA took from the sentence itself. When the model's name is about something else, the requested one stands.
  std::string subject, requested_subject, purpose, source_prompt;
  std::vector<PhysicalSystem> systems;
  std::vector<PhysicalPart> parts;
  std::vector<PhysicalRelation> relationships;
  std::vector<PhysicalDimension> dimensions;
  std::vector<PhysicalBehaviour> behaviours;
  std::vector<std::string> states, uncertainties;
  // Build operations a model offered anyway ("revolve", "gear teeth"): recorded for the person and IGNORED. What NEXA
  // needs is derived by its planner from roles, relations, motions, material behaviour and precision (N2).
  std::vector<std::string> ignored_operations;
  Precision precision = Precision::Unknown;
  std::optional<Cycle> cycle;
  std::set<Pass> completed;
  std::vector<TakenAway> taken_away;   // whole parts the person took away, newest last (written only when there are some)
  // How many floors the person has said there are since the first sentence (2026-10-23, the owner's run of 22:55: "remove
  // first floor"): their newer word wins over the number the first sentence gave, wherever that number is read. 0 when
  // the person has said nothing of it since (written only then).
  int level_count_said = 0;
  // What the person's brief asks the design to hold (2026-10-30), read once from the first sentence by the planning
  // service's brief reader and kept here, so the plan, admission and the account read the same facts (written only when
  // something was read)
  BriefRead brief;

  bool has(Pass p) const { return completed.count(p) != 0; }
  /** The structure is known once both how the parts nest and how they connect have landed. */
  bool hasStructure() const { return has(Pass::Hierarchy) && has(Pass::Relationships); }
  const PhysicalPart* part(const std::string& id) const {
    for (const auto& p : parts) if (p.id == id) return &p;
    return nullptr;
  }
  const PhysicalSystem* system(const std::string& id) const {
    for (const auto& s : systems) if (s.id == id) return &s;
    return nullptr;
  }
  std::vector<std::string> partIds() const {
    std::vector<std::string> out; out.reserve(parts.size());
    for (const auto& p : parts) out.push_back(p.id);
    return out;
  }
};

// ---- names <-> enums. The strings are the schema's own enum values, so the two cannot drift silently: a value the
// schema allows that these do not know is a validation error, not a crash.

inline std::optional<Provenance> provenanceFrom(const std::string& s) {
  if (s == "user_stated") return Provenance::UserStated;
  if (s == "retrieved_reference") return Provenance::RetrievedReference;
  if (s == "provider_default") return Provenance::ProviderDefault;
  if (s == "derived") return Provenance::Derived;
  if (s == "model_inferred") return Provenance::ModelInferred;
  if (s == "estimated") return Provenance::Estimated;
  if (s == "unknown") return Provenance::Unknown;
  return std::nullopt;
}
inline const char* name(Provenance p) {
  switch (p) {
    case Provenance::UserStated: return "user_stated";
    case Provenance::RetrievedReference: return "retrieved_reference";
    case Provenance::ProviderDefault: return "provider_default";
    case Provenance::Derived: return "derived";
    case Provenance::ModelInferred: return "model_inferred";
    case Provenance::Estimated: return "estimated";
    default: return "unknown";
  }
}
inline std::optional<Shape> shapeFrom(const std::string& s) {
  static const std::pair<const char*, Shape> table[] = {
    {"box", Shape::Box}, {"cylinder", Shape::Cylinder}, {"sphere", Shape::Sphere}, {"cone", Shape::Cone},
    {"torus", Shape::Torus}, {"disc", Shape::Disc}, {"tube", Shape::Tube}, {"plate", Shape::Plate},
    {"rod", Shape::Rod}, {"profile", Shape::Profile}, {"unknown", Shape::Unknown}};
  for (const auto& [k, v] : table) if (s == k) return v;
  return std::nullopt;
}
inline const char* name(Shape s) {
  switch (s) {
    case Shape::Box: return "box"; case Shape::Cylinder: return "cylinder"; case Shape::Sphere: return "sphere";
    case Shape::Cone: return "cone"; case Shape::Torus: return "torus"; case Shape::Disc: return "disc";
    case Shape::Tube: return "tube"; case Shape::Plate: return "plate"; case Shape::Rod: return "rod";
    case Shape::Profile: return "profile"; default: return "unknown";
  }
}
inline const char* const kPartRoleNames[] = {"structural_element", "space", "level", "surface", "opening", "circulation", "equipment", "mechanism", "anatomical_structure", "unknown"};
inline std::optional<PartRole> roleFrom(const std::string& s) {
  for (int i = 0; i < 10; ++i) if (s == kPartRoleNames[i]) return static_cast<PartRole>(i);
  return std::nullopt;
}
inline const char* name(PartRole r) { return kPartRoleNames[static_cast<int>(r)]; }
inline std::optional<Axis> axisFrom(const std::string& s) {
  if (s == "x") return Axis::X;
  if (s == "y") return Axis::Y;
  if (s == "z") return Axis::Z;
  if (s == "none" || s.empty()) return Axis::None;
  return std::nullopt;
}
inline const char* name(Axis a) { switch (a) { case Axis::X: return "x"; case Axis::Y: return "y"; case Axis::Z: return "z"; default: return "none"; } }
inline std::optional<RelationType> relationFrom(const std::string& s) {
  static const std::pair<const char*, RelationType> table[] = {
    {"attached_to", RelationType::AttachedTo}, {"contains", RelationType::Contains}, {"supports", RelationType::Supports},
    {"rotates_about", RelationType::RotatesAbout}, {"slides_in", RelationType::SlidesIn}, {"drives", RelationType::Drives},
    {"seals_against", RelationType::SealsAgainst}, {"conducts_to", RelationType::ConductsTo}, {"adjacent_to", RelationType::AdjacentTo},
    {"above", RelationType::Above}, {"below", RelationType::Below}, {"intersects", RelationType::Intersects}, {"aligned_with", RelationType::AlignedWith},
    {"opens_through", RelationType::OpensThrough}, {"connects", RelationType::Connects}, {"supplies", RelationType::Supplies},
    {"realized_by", RelationType::RealizedBy}};
  for (const auto& [k, v] : table) if (s == k) return v;
  return std::nullopt;
}
inline const char* name(RelationType r) {
  switch (r) {
    case RelationType::AttachedTo: return "attached_to"; case RelationType::Contains: return "contains";
    case RelationType::Supports: return "supports"; case RelationType::RotatesAbout: return "rotates_about";
    case RelationType::SlidesIn: return "slides_in"; case RelationType::Drives: return "drives";
    case RelationType::SealsAgainst: return "seals_against"; case RelationType::ConductsTo: return "conducts_to";
    case RelationType::Above: return "above"; case RelationType::Below: return "below"; case RelationType::Intersects: return "intersects";
    case RelationType::AlignedWith: return "aligned_with"; case RelationType::OpensThrough: return "opens_through";
    case RelationType::Connects: return "connects"; case RelationType::Supplies: return "supplies";
    case RelationType::RealizedBy: return "realized_by";
    default: return "adjacent_to";
  }
}
inline std::optional<Motion> motionFrom(const std::string& s) {
  if (s == "rotate") return Motion::Rotate;
  if (s == "translate") return Motion::Translate;
  if (s == "open_close") return Motion::OpenClose;
  if (s == "state_change") return Motion::StateChange;
  if (s == "flow") return Motion::Flow;
  return std::nullopt;
}
inline const char* name(Motion m) {
  switch (m) {
    case Motion::Rotate: return "rotate"; case Motion::Translate: return "translate"; case Motion::OpenClose: return "open_close";
    case Motion::StateChange: return "state_change"; default: return "flow";
  }
}
inline std::optional<Measure> measureFrom(const std::string& s) {
  static const std::pair<const char*, Measure> table[] = {
    {"length", Measure::Length}, {"width", Measure::Width}, {"height", Measure::Height}, {"diameter", Measure::Diameter},
    {"radius", Measure::Radius}, {"thickness", Measure::Thickness}, {"bore", Measure::Bore}, {"stroke", Measure::Stroke},
    {"pitch", Measure::Pitch}, {"mass", Measure::Mass}, {"angle", Measure::Angle}};
  for (const auto& [k, v] : table) if (s == k) return v;
  return std::nullopt;
}
inline const char* name(Measure m) {
  switch (m) {
    case Measure::Length: return "length"; case Measure::Width: return "width"; case Measure::Height: return "height";
    case Measure::Diameter: return "diameter"; case Measure::Radius: return "radius"; case Measure::Thickness: return "thickness";
    case Measure::Bore: return "bore"; case Measure::Stroke: return "stroke"; case Measure::Pitch: return "pitch";
    case Measure::Mass: return "mass"; default: return "angle";
  }
}
inline std::optional<MaterialBehaviour> materialBehaviourFrom(const std::string& s) {
  if (s == "rigid") return MaterialBehaviour::Rigid; if (s == "flexible") return MaterialBehaviour::Flexible; if (s == "soft_tissue") return MaterialBehaviour::SoftTissue;
  if (s == "fluid") return MaterialBehaviour::Fluid; if (s == "granular") return MaterialBehaviour::Granular; if (s == "unknown") return MaterialBehaviour::Unknown;
  return std::nullopt;
}
inline const char* name(MaterialBehaviour m) {
  switch (m) { case MaterialBehaviour::Rigid: return "rigid"; case MaterialBehaviour::Flexible: return "flexible"; case MaterialBehaviour::SoftTissue: return "soft_tissue";
               case MaterialBehaviour::Fluid: return "fluid"; case MaterialBehaviour::Granular: return "granular"; default: return "unknown"; }
}
inline std::optional<Precision> precisionFrom(const std::string& s) {
  if (s == "coarse") return Precision::Coarse; if (s == "fitted") return Precision::Fitted; if (s == "machined") return Precision::Machined; if (s == "unknown") return Precision::Unknown;
  return std::nullopt;
}
inline const char* name(Precision p) { switch (p) { case Precision::Coarse: return "coarse"; case Precision::Fitted: return "fitted"; case Precision::Machined: return "machined"; default: return "unknown"; } }
inline std::optional<Unit> unitFrom(const std::string& s) {
  if (s == "m") return Unit::M;
  if (s == "cm") return Unit::Cm;
  if (s == "mm") return Unit::Mm;
  if (s == "deg") return Unit::Deg;
  if (s == "rad") return Unit::Rad;
  if (s == "kg") return Unit::Kg;
  if (s == "g") return Unit::G;
  return std::nullopt;
}
inline const char* name(Unit u) {
  switch (u) { case Unit::M: return "m"; case Unit::Cm: return "cm"; case Unit::Mm: return "mm"; case Unit::Deg: return "deg";
               case Unit::Rad: return "rad"; case Unit::Kg: return "kg"; default: return "g"; }
}
inline const char* name(Pass p) {
  switch (p) {
    case Pass::Systems: return "systems"; case Pass::Outline: return "outline"; case Pass::Hierarchy: return "hierarchy"; case Pass::Relationships: return "relationships";
    case Pass::Dimensions: return "dimensions"; default: return "behaviour";
  }
}

// ---- JSON boundary. Reading is tolerant of a missing optional and strict about a wrong value: an unknown enum
// string is reported, not defaulted, because a default would hide exactly the kind of drift these strings exist to catch.

struct ReadOutcome { bool ok = false; std::vector<std::string> problems; };

namespace detail {
inline std::string str(const Json& j, const char* key) { return j.contains(key) && j.at(key).is_string() ? j.at(key).get<std::string>() : std::string{}; }
/**
 * A material field that says the model does not know is no material (2026-10-02, RAID I7: the 7B gave six parts of
 * every home the material "uncertainties" - the name of another field - while listing "material of <part>" among its
 * unknowns; the card showed "(uncertainties)" as a material and the roof drew white instead of its default tile).
 */
inline bool saysNotKnown(const std::string& material) {
  std::string w; for (unsigned char c : material) if (!std::isspace(c)) w += static_cast<char>(std::tolower(c));
  return w == "uncertainties" || w == "uncertainty" || w == "unknown" || w == "notknown" || w == "none" || w == "n/a"
      || w == "na" || w == "unspecified" || w == "tbd";
}
inline void strings(const Json& j, const char* key, std::vector<std::string>& out) {
  if (!j.contains(key) || !j.at(key).is_array()) return;
  for (const Json& v : j.at(key)) if (v.is_string()) out.push_back(v.get<std::string>());
}
/** A list that is a set: repeats removed, first-seen order kept (a model repeats 'attach' for every joint). */
inline void unique(std::vector<std::string>& v) {
  std::set<std::string> seen; std::vector<std::string> out;
  for (auto& x : v) if (seen.insert(x).second) out.push_back(std::move(x));
  v = std::move(out);
}
/**
 * A model names parts in words; NEXA gives them ids. "Connecting Rod" -> connecting_rod, "Cylinder head" ->
 * cylinder_head. Deterministic, so the same outline always yields the same ids and the later passes can refer to them.
 * The result always matches the contracts' slug pattern ^[a-z][a-z0-9_]{0,58}[a-z0-9]$.
 */
inline std::string slugify(const std::string& name) {
  std::string s; bool gap = false;
  for (unsigned char c : name) {
    if (std::isalnum(c)) { if (gap && !s.empty()) s += '_'; s += static_cast<char>(std::tolower(c)); gap = false; }
    else gap = true;
  }
  if (s.size() > 60) s.resize(60);
  while (!s.empty() && s.back() == '_') s.pop_back();
  if (!s.empty() && std::isdigit(static_cast<unsigned char>(s.front()))) s = "p_" + s;
  if (s.size() == 1) s += "_1";
  return s;
}
/** slugify, made unique within one outline: a second "Valve" becomes valve_2. */
inline std::string uniqueSlug(const std::string& name, std::set<std::string>& used, const char* fallback) {
  std::string base = slugify(name);
  if (base.empty()) base = fallback;
  std::string id = base;
  for (int n = 2; used.count(id); ++n) id = base + "_" + std::to_string(n);
  used.insert(id);
  return id;
}
template <class T, class F>
inline bool enumField(const Json& j, const char* key, T& out, F parse, std::vector<std::string>& problems, const std::string& where) {
  if (!j.contains(key)) return true;
  const std::string s = j.at(key).is_string() ? j.at(key).get<std::string>() : std::string{};
  auto v = parse(s);
  if (!v) { problems.push_back(where + ": " + key + " '" + s + "' is not a value NEXA knows"); return false; }
  out = *v;
  return true;
}
}  // namespace detail

/** Pass A1: the subject and its systems, names only, ids derived. Replaces systems and parts; `requested_subject` is untouched. */
inline ReadOutcome readSubject(const Json& j, PhysicalGraph& g) {
  ReadOutcome r;
  if (!j.is_object()) { r.problems.push_back("subject: not an object"); return r; }
  g.subject = detail::str(j, "subject");
  g.purpose.clear(); g.systems.clear(); g.parts.clear(); g.uncertainties.clear();
  std::set<std::string> used;
  if (j.contains("systems") && j.at("systems").is_array())
    for (const Json& s : j.at("systems")) {
      if (!s.is_string() || s.get<std::string>().empty()) { r.problems.push_back("subject: a system has no name"); continue; }
      const std::string sysName = s.get<std::string>();
      bool same = false;
      for (const auto& e : g.systems) if (detail::slugify(e.name) == detail::slugify(sysName)) same = true;
      if (same) continue;                                   // the same system named twice is one system
      { PhysicalSystem sys; sys.id = detail::uniqueSlug(sysName, used, "system"); sys.name = sysName; g.systems.push_back(sys); }
    }
  g.completed.insert(Pass::Systems);
  r.ok = r.problems.empty();
  return r;
}

/**
 * Pass A2: the essential parts, each under one of the systems A1 named; the contract enumerates the system ids, so a
 * part filed elsewhere is a problem, not a new system. The same name twice is not two parts: twice in one system
 * ("Hinge, Hinge") is two of the same part; under two systems it is one part, kept where it was first named.
 */
inline ReadOutcome readParts(const Json& j, PhysicalGraph& g) {
  ReadOutcome r;
  if (!j.is_object() || !j.contains("parts") || !j.at("parts").is_array()) { r.problems.push_back("parts: no parts list"); return r; }
  g.parts.clear();
  std::set<std::string> used;
  for (const auto& s : g.systems) used.insert(s.id);
  for (const Json& p : j.at("parts")) {
    const std::string sysId = detail::str(p, "system"), partName = detail::str(p, "name");
    if (partName.empty()) { r.problems.push_back("parts: a part has no name"); continue; }
    if (!g.system(sysId)) { r.problems.push_back("parts: part '" + partName + "' is filed under '" + sysId + "', which is not a system"); continue; }
    PhysicalPart* same = nullptr;
    for (auto& existing : g.parts) if (detail::slugify(existing.name) == detail::slugify(partName)) { same = &existing; break; }
    if (same) {
      if (same->system == sysId) { same->count += 1; same->count_stated = true; }   // listed twice: the model said two
      else g.uncertainties.push_back("'" + partName + "' was listed under two systems; it is one part, kept under " + (g.system(same->system) ? g.system(same->system)->name : same->system) + ".");
      continue;
    }
    PhysicalPart part;
    part.name = partName; part.id = detail::uniqueSlug(partName, used, "part"); part.system = sysId;
    g.parts.push_back(part);
  }
  g.completed.insert(Pass::Outline);
  r.ok = r.problems.empty();
  return r;
}

/** Pass B1. For each part the outline named, the part it is mounted in or on. A key the outline never named is a problem. */
inline ReadOutcome readHierarchy(const Json& j, PhysicalGraph& g) {
  ReadOutcome r;
  if (!j.is_object() || !j.contains("parents") || !j.at("parents").is_object()) { r.problems.push_back("hierarchy: no parents object"); return r; }
  for (auto it = j.at("parents").begin(); it != j.at("parents").end(); ++it) {
    PhysicalPart* target = nullptr;
    for (auto& existing : g.parts) if (existing.id == it.key()) { target = &existing; break; }
    if (!target) { r.problems.push_back("hierarchy: part '" + it.key() + "' was not in the outline"); continue; }
    target->parent = it.value().is_string() ? it.value().get<std::string>() : std::string{};
  }
  g.completed.insert(Pass::Hierarchy);
  r.ok = r.problems.empty();
  return r;
}

/** Pass B2. How the parts connect, and the operations NEXA would need. Replaces any earlier relationships. */
inline ReadOutcome readRelationships(const Json& j, PhysicalGraph& g) {
  ReadOutcome r;
  if (!j.is_object()) { r.problems.push_back("relationships: not an object"); return r; }
  g.relationships.clear();
  if (j.contains("relationships") && j.at("relationships").is_array())
    for (const Json& x : j.at("relationships")) {
      PhysicalRelation rel;
      rel.from = detail::str(x, "from"); rel.to = detail::str(x, "to"); rel.note = detail::str(x, "note");
      detail::enumField(x, "type", rel.type, relationFrom, r.problems, "relationship");
      detail::enumField(x, "axis", rel.axis, axisFrom, r.problems, "relationship");
      bool same = false;    // the same relationship said twice is one relationship
      for (const auto& e : g.relationships) if (e.from == rel.from && e.to == rel.to && e.type == rel.type) same = true;
      if (!same) g.relationships.push_back(rel);
    }
  // N2: a model may still offer build operations (an old contract, a stubborn model). They carry no authority: they
  // are recorded for the person and never become a requirement. The detection control injects "gear_teeth" here.
  std::vector<std::string> offered; detail::strings(j, "required_capabilities", offered); detail::unique(offered);
  if (!offered.empty()) {
    std::string list; for (const auto& o : offered) { if (!list.empty()) list += ", "; list += o; g.ignored_operations.push_back(o); }
    detail::unique(g.ignored_operations);
    g.uncertainties.push_back("the answer offered build operations (" + list + "); NEXA ignores them and derives what it needs from the structure");
  }
  g.completed.insert(Pass::Relationships);
  r.ok = r.problems.empty();
  return r;
}

/**
 * Pass B3. Sizes with provenance, materials, nearest shapes, and what the model could not decide.
 *
 * Every field is optional here, and that is deliberate: protocol v4 asks B3 as two documents (B3a sizes and roles,
 * B3b materials and shapes) and both are read by this one function. A document carrying only half the fields must
 * leave the other half exactly as it was - which is why the sizes are cleared only when new sizes have arrived. It
 * read `g.dimensions.clear()` unconditionally, so the second half of a split pass would have erased the first.
 */
inline ReadOutcome readDimensions(const Json& j, PhysicalGraph& g) {
  ReadOutcome r;
  if (!j.is_object()) { r.problems.push_back("dimensions: not an object"); return r; }
  if (j.contains("dimensions") && j.at("dimensions").is_array()) g.dimensions.clear();
  if (j.contains("dimensions") && j.at("dimensions").is_array())
    for (const Json& d : j.at("dimensions")) {
      PhysicalDimension dim;
      dim.part = detail::str(d, "part");
      dim.value = d.contains("value") && d.at("value").is_number() ? d.at("value").get<double>() : std::numeric_limits<double>::quiet_NaN();
      detail::enumField(d, "measure", dim.measure, measureFrom, r.problems, "dimension of " + dim.part);
      detail::enumField(d, "unit", dim.unit, unitFrom, r.problems, "dimension of " + dim.part);
      detail::enumField(d, "provenance", dim.provenance, provenanceFrom, r.problems, "dimension of " + dim.part);
      g.dimensions.push_back(dim);
    }
  auto partNamed = [&](const std::string& id) -> PhysicalPart* { for (auto& p : g.parts) if (p.id == id) return &p; return nullptr; };
  if (j.contains("materials") && j.at("materials").is_array())
    for (const Json& m : j.at("materials")) {
      PhysicalPart* p = partNamed(detail::str(m, "part"));
      if (!p) { r.problems.push_back("materials: part '" + detail::str(m, "part") + "' was not in the outline"); continue; }
      const std::string said = detail::str(m, "material");
      if (!detail::saysNotKnown(said)) p->material = said;
    }
  if (j.contains("shapes") && j.at("shapes").is_array())
    for (const Json& sh : j.at("shapes")) {
      PhysicalPart* p = partNamed(detail::str(sh, "part"));
      if (!p) { r.problems.push_back("shapes: part '" + detail::str(sh, "part") + "' was not in the outline"); continue; }
      detail::enumField(sh, "shape", p->shape, shapeFrom, r.problems, "shape of " + p->id);
    }
  if (j.contains("roles") && j.at("roles").is_object())
    for (auto it = j.at("roles").begin(); it != j.at("roles").end(); ++it) {
      PhysicalPart* p = partNamed(it.key());
      if (!p) { r.problems.push_back("roles: part '" + it.key() + "' was not in the outline"); continue; }
      if (!it.value().is_string()) { r.problems.push_back("roles: role of '" + it.key() + "' is not a string"); continue; }
      if (auto role = roleFrom(it.value().get<std::string>())) p->role = *role; else r.problems.push_back("role of " + p->id + ": '" + it.value().get<std::string>() + "' is not a role");
    }
  else if (j.contains("roles") && j.at("roles").is_array())   // the list form of the first roles contract
    for (const Json& ro : j.at("roles")) {
      PhysicalPart* p = partNamed(detail::str(ro, "part"));
      if (!p) { r.problems.push_back("roles: part '" + detail::str(ro, "part") + "' was not in the outline"); continue; }
      detail::enumField(ro, "role", p->role, roleFrom, r.problems, "role of " + p->id);
    }
  if (j.contains("material_behaviours") && j.at("material_behaviours").is_object())   // N2: semantic needs, closed keyed form
    for (auto it = j.at("material_behaviours").begin(); it != j.at("material_behaviours").end(); ++it) {
      PhysicalPart* p = partNamed(it.key());
      if (!p) { r.problems.push_back("material_behaviours: part '" + it.key() + "' was not in the outline"); continue; }
      if (!it.value().is_string()) { r.problems.push_back("material_behaviours: entry of '" + it.key() + "' is not a string"); continue; }
      if (auto mb = materialBehaviourFrom(it.value().get<std::string>())) p->material_behaviour = *mb; else r.problems.push_back("material behaviour of " + p->id + ": '" + it.value().get<std::string>() + "' is not a value NEXA knows");
    }
  if (j.contains("precision")) detail::enumField(j, "precision", g.precision, precisionFrom, r.problems, "precision");
  detail::strings(j, "uncertainties", g.uncertainties);   // what the model could not decide belongs beside what it did
  g.completed.insert(Pass::Dimensions);
  r.ok = r.problems.empty();
  return r;
}

/** Pass C. */
inline ReadOutcome readBehaviour(const Json& j, PhysicalGraph& g) {
  ReadOutcome r;
  if (!j.is_object()) { r.problems.push_back("behaviour: not an object"); return r; }
  g.behaviours.clear(); g.states.clear(); g.cycle.reset();
  if (j.contains("behaviours") && j.at("behaviours").is_array())
    for (const Json& b : j.at("behaviours")) {
      PhysicalBehaviour beh;
      beh.part = detail::str(b, "part"); beh.driven_by = detail::str(b, "driven_by"); beh.note = detail::str(b, "note");
      detail::enumField(b, "kind", beh.kind, motionFrom, r.problems, "behaviour of " + beh.part);
      detail::enumField(b, "axis", beh.axis, axisFrom, r.problems, "behaviour of " + beh.part);
      if (b.contains("amount") && b.at("amount").is_number()) beh.amount = b.at("amount").get<double>();
      if (b.contains("period_s") && b.at("period_s").is_number()) beh.period_s = b.at("period_s").get<double>();
      if (b.contains("phase_fraction") && b.at("phase_fraction").is_number()) beh.phase_fraction = b.at("phase_fraction").get<double>();
      if (b.contains("provenance")) detail::enumField(b, "provenance", beh.provenance, provenanceFrom, r.problems, "behaviour of " + beh.part);
      beh.source = detail::str(b, "source"); beh.claim_id = detail::str(b, "claim_id");
      // the same motion said twice is one motion: a 7B filled a 22-slot list with the same five behaviours four times over
      bool same = false;
      for (const auto& e : g.behaviours) if (e.part == beh.part && e.kind == beh.kind && e.axis == beh.axis) same = true;
      if (!same) g.behaviours.push_back(beh);
    }
  detail::strings(j, "states", g.states);
  if (j.contains("cycle") && j.at("cycle").is_object()) {
    const Json& c = j.at("cycle");
    Cycle cy; cy.name = detail::str(c, "name");
    cy.duration_s = c.contains("duration_s") && c.at("duration_s").is_number() ? c.at("duration_s").get<double>() : 0.0;
    if (c.contains("stages") && c.at("stages").is_array())
      for (const Json& s : c.at("stages"))
        cy.stages.push_back({detail::str(s, "name"), detail::str(s, "describes"),
                             s.contains("at_fraction") && s.at("at_fraction").is_number() ? s.at("at_fraction").get<double>() : -1.0});
    g.cycle = cy;
  }
  g.completed.insert(Pass::Behaviour);
  r.ok = r.problems.empty();
  return r;
}

/** The whole graph as one document, for saving. This is NEXA's own form, not a model contract. */
inline Json toJson(const PhysicalGraph& g) {
  Json j;
  j["schema"] = "nexa.physical-graph.v1";
  j["subject"] = g.subject; j["requested_subject"] = g.requested_subject; j["purpose"] = g.purpose; j["source_prompt"] = g.source_prompt;
  j["completed"] = Json::array();
  for (Pass p : g.completed) j["completed"].push_back(name(p));
  j["systems"] = Json::array();
  for (const auto& s : g.systems) j["systems"].push_back({{"id", s.id}, {"name", s.name}, {"purpose", s.purpose},
                                                          {"materialization", name(s.materialization)}, {"note", s.note}, {"materialised_by", s.materialised_by}});
  auto partJson = [](const PhysicalPart& p) {
    Json x{{"id", p.id}, {"name", p.name}, {"system", p.system}, {"parent", p.parent},
           {"material", p.material}, {"count", p.count}, {"count_stated", p.count_stated}, {"shape", name(p.shape)}, {"role", name(p.role)}, {"material_behaviour", name(p.material_behaviour)}, {"claim_id", p.claim_id},
           {"provenance", name(p.provenance)}, {"source", p.source}};
    // written only when a person placed (or took away) copies, so every document written before is unchanged
    if (!p.placed.empty()) { x["placed"] = Json::array(); for (const auto& pl : p.placed) x["placed"].push_back({{"count", pl.count}, {"level", pl.level}, {"side", pl.side}}); }
    if (!p.taken.empty()) { x["taken"] = Json::array(); for (const auto& pl : p.taken) x["taken"].push_back({{"count", pl.count}, {"level", pl.level}, {"side", pl.side}}); }
    if (p.added_by_nexa) x["added_by_nexa"] = true;
    return x;
  };
  auto relationJson = [](const PhysicalRelation& r) {
    return Json{{"from", r.from}, {"type", name(r.type)}, {"to", r.to}, {"axis", name(r.axis)}, {"note", r.note},
                {"provenance", name(r.provenance)}, {"source", r.source}, {"claim_id", r.claim_id}};
  };
  j["parts"] = Json::array();
  for (const auto& p : g.parts) j["parts"].push_back(partJson(p));
  j["relationships"] = Json::array();
  for (const auto& r : g.relationships) j["relationships"].push_back(relationJson(r));
  if (!g.taken_away.empty()) {
    j["taken_away"] = Json::array();
    for (const auto& t : g.taken_away) {
      Json x{{"part", partJson(t.part)}, {"relations", Json::array()}, {"source", t.source}};
      for (const auto& r : t.relations) x["relations"].push_back(relationJson(r));
      j["taken_away"].push_back(x);
    }
  }
  if (g.level_count_said > 0) j["level_count_said"] = g.level_count_said;
  if (g.brief.anything()) {
    Json spaces = Json::array();
    for (const auto& s : g.brief.spaces) {
      Json x{{"kind", s.kind}, {"count", s.count}, {"names", s.names}, {"said", s.said}, {"word", s.word}, {"meaning_by", s.meaning_by}, {"source", s.source}, {"quote", s.quote}};
      if (!s.count_basis.empty()) x["count_basis"] = s.count_basis;
      spaces.push_back(x);
    }
    j["brief"] = {{"spaces", spaces}, {"level_count", g.brief.level_count}, {"level_word", g.brief.level_word}, {"level_said", g.brief.level_said},
                  {"level_by", g.brief.level_by}, {"level_source", g.brief.level_source}, {"level_quote", g.brief.level_quote},
                  {"level_other", g.brief.level_other}, {"level_other_source", g.brief.level_other_source}};
    if (!g.brief.style.empty())   // 2026-11-05: the style a word of the brief names
      j["brief"]["style"] = {{"id", g.brief.style}, {"word", g.brief.style_word}, {"said", g.brief.style_said}, {"by", g.brief.style_by}, {"source", g.brief.style_source}};
    // checkpoint D (2026-10-30): how the kinds stand to each other, and what else the brief says (written only when there are some)
    if (!g.brief.relations.empty()) {
      Json rel = Json::array();
      for (const auto& r : g.brief.relations)
        rel.push_back({{"predicate", r.predicate}, {"from", r.from}, {"to", r.to}, {"denied", r.denied}, {"shares_wall", r.shares_wall},
                       {"said", r.said}, {"words", r.words}, {"source", r.source}, {"basis", r.basis}, {"says", r.says}});
      j["brief"]["relations"] = rel;
    }
    if (!g.brief.facts.empty()) {
      Json facts = Json::array();
      for (const auto& f : g.brief.facts) {
        Json x{{"role", f.role}, {"said", f.said}, {"word", f.word}, {"meaning_by", f.meaning_by}, {"source", f.source}, {"quote", f.quote}, {"measure", f.measure}};
        if (!f.kind.empty()) x["kind"] = f.kind;
        if (f.count) x["count"] = f.count;
        if (!f.currency.empty()) { x["amount"] = f.amount; x["currency"] = f.currency; x["currency_said"] = f.currency_said; x["currency_basis"] = f.currency_basis; }
        if (!f.bound.empty()) x["bound"] = f.bound;
        if (!f.values_said.empty()) { x["values_said"] = f.values_said; x["values_si"] = f.values_si; x["unit_said"] = f.unit_said; x["unit_missing"] = f.unit_missing; }
        if (!f.side.empty()) x["side"] = f.side;
        if (!f.direction.empty()) { x["direction"] = f.direction; x["bearing"] = f.bearing; }
        if (!f.read_as.empty()) x["read_as"] = f.read_as;
        if (!f.written_out_of.empty()) x["written_out_of"] = f.written_out_of;
        facts.push_back(x);
      }
      j["brief"]["facts"] = facts;
    }
    if (!g.brief.place.empty())   // checkpoint E: where it is built
      j["brief"]["place"] = {{"name", g.brief.place.name}, {"in", g.brief.place.in}, {"source", g.brief.place.source}, {"said", g.brief.place.said}};
    if (g.brief.site_m.size() == 2) j["brief"]["site_m"] = g.brief.site_m;   // checkpoint G: the plot it stands in
  }
  j["dimensions"] = Json::array();
  for (const auto& d : g.dimensions)
    j["dimensions"].push_back({{"part", d.part}, {"measure", name(d.measure)}, {"value", d.value}, {"unit", name(d.unit)},
                               {"provenance", name(d.provenance)}, {"source", d.source}, {"si", d.si()}});
  j["behaviours"] = Json::array();
  for (const auto& b : g.behaviours) {
    Json x{{"part", b.part}, {"kind", name(b.kind)}, {"axis", name(b.axis)}, {"driven_by", b.driven_by}, {"note", b.note},
           {"provenance", name(b.provenance)}, {"source", b.source}, {"claim_id", b.claim_id}};
    if (b.amount) x["amount"] = *b.amount;
    if (b.period_s) x["period_s"] = *b.period_s;
    if (b.phase_fraction) x["phase_fraction"] = *b.phase_fraction;
    j["behaviours"].push_back(x);
  }
  j["states"] = g.states; j["uncertainties"] = g.uncertainties; j["ignored_operations"] = g.ignored_operations; j["precision"] = name(g.precision);
  if (g.cycle) {
    Json c{{"name", g.cycle->name}, {"duration_s", g.cycle->duration_s}, {"stages", Json::array()}};
    for (const auto& s : g.cycle->stages) c["stages"].push_back({{"name", s.name}, {"at_fraction", s.at_fraction}, {"describes", s.describes}});
    j["cycle"] = c;
  }
  return j;
}

/** Reads a saved graph back. Accepts only NEXA's own form, in which ids are already present. */
inline ReadOutcome fromJson(const Json& j, PhysicalGraph& g) {
  ReadOutcome r;
  if (!j.is_object() || detail::str(j, "schema") != "nexa.physical-graph.v1") { r.problems.push_back("not a nexa.physical-graph.v1 document"); return r; }
  g = PhysicalGraph{};
  g.source_prompt = detail::str(j, "source_prompt");
  g.subject = detail::str(j, "subject"); g.requested_subject = detail::str(j, "requested_subject"); g.purpose = detail::str(j, "purpose");
  if (j.contains("systems") && j.at("systems").is_array())
    for (const Json& s : j.at("systems")) {
      PhysicalSystem sys; sys.id = detail::str(s, "id"); sys.name = detail::str(s, "name"); sys.purpose = detail::str(s, "purpose");
      sys.note = detail::str(s, "note");
      // absent in documents written before the repair: such a system is simply unclassified, which is not_physical
      if (auto m = materializationFrom(detail::str(s, "materialization"))) sys.materialization = *m;
      if (s.contains("materialised_by") && s.at("materialised_by").is_array())
        for (const Json& b : s.at("materialised_by")) if (b.is_string()) sys.materialised_by.push_back(b.get<std::string>());
      g.systems.push_back(sys);
    }
  auto readPlacements = [](const Json& p, const char* key, std::vector<PartPlacement>& out) {
    if (p.contains(key) && p.at(key).is_array())
      for (const Json& pl : p.at(key))
        if (pl.is_object()) out.push_back({pl.contains("count") && pl.at("count").is_number_integer() ? pl.at("count").get<int>() : 1, detail::str(pl, "level"), detail::str(pl, "side")});
  };
  auto readPart = [&](const Json& p, PhysicalPart& part) {
      part.id = detail::str(p, "id"); part.name = detail::str(p, "name"); part.system = detail::str(p, "system");
      part.parent = detail::str(p, "parent"); part.material = detail::str(p, "material");
      if (detail::saysNotKnown(part.material)) part.material.clear();   // answers saved before 2026-10-02 hold "uncertainties"
      if (p.contains("count") && p.at("count").is_number_integer()) part.count = p.at("count").get<int>();
      // saved before 2026-10-02: a count above one was said by someone (listed twice, or a person's number); one was not
      if (p.contains("count_stated") && p.at("count_stated").is_boolean()) part.count_stated = p.at("count_stated").get<bool>();
      else part.count_stated = part.count > 1;
      detail::enumField(p, "shape", part.shape, shapeFrom, r.problems, "saved part " + part.id);
      if (p.contains("role")) detail::enumField(p, "role", part.role, roleFrom, r.problems, "saved part " + part.id);
      if (p.contains("material_behaviour")) detail::enumField(p, "material_behaviour", part.material_behaviour, materialBehaviourFrom, r.problems, "saved part " + part.id);
      if (p.contains("provenance")) detail::enumField(p, "provenance", part.provenance, provenanceFrom, r.problems, "saved part " + part.id);
      part.source = detail::str(p, "source"); part.claim_id = detail::str(p, "claim_id");
      readPlacements(p, "placed", part.placed);
      readPlacements(p, "taken", part.taken);
      part.added_by_nexa = p.contains("added_by_nexa") && p.at("added_by_nexa").is_boolean() && p.at("added_by_nexa").get<bool>();
  };
  auto readRelation = [&](const Json& x, PhysicalRelation& rel) {
      rel.from = detail::str(x, "from"); rel.to = detail::str(x, "to"); rel.note = detail::str(x, "note");
      detail::enumField(x, "type", rel.type, relationFrom, r.problems, "saved relationship");
      detail::enumField(x, "axis", rel.axis, axisFrom, r.problems, "saved relationship");
      if (x.contains("provenance")) detail::enumField(x, "provenance", rel.provenance, provenanceFrom, r.problems, "saved relationship");
      rel.source = detail::str(x, "source"); rel.claim_id = detail::str(x, "claim_id");
  };
  if (j.contains("parts") && j.at("parts").is_array())
    for (const Json& p : j.at("parts")) { PhysicalPart part; readPart(p, part); g.parts.push_back(part); }
  if (j.contains("relationships") && j.at("relationships").is_array())
    for (const Json& x : j.at("relationships")) { PhysicalRelation rel; readRelation(x, rel); g.relationships.push_back(rel); }
  if (j.contains("taken_away") && j.at("taken_away").is_array())
    for (const Json& t : j.at("taken_away")) {
      if (!t.is_object() || !t.contains("part") || !t.at("part").is_object()) continue;
      TakenAway ta; readPart(t.at("part"), ta.part); ta.source = detail::str(t, "source");
      if (t.contains("relations") && t.at("relations").is_array()) for (const Json& x : t.at("relations")) { PhysicalRelation rel; readRelation(x, rel); ta.relations.push_back(rel); }
      g.taken_away.push_back(ta);
    }
  if (j.contains("level_count_said") && j.at("level_count_said").is_number_integer()) g.level_count_said = j.at("level_count_said").get<int>();
  if (j.contains("brief") && j.at("brief").is_object()) {
    const Json& b = j.at("brief");
    if (b.contains("spaces") && b.at("spaces").is_array())
      for (const Json& s : b.at("spaces")) {
        if (!s.is_object()) continue;
        BriefSpace x; x.kind = detail::str(s, "kind"); x.said = detail::str(s, "said"); x.word = detail::str(s, "word");
        x.meaning_by = detail::str(s, "meaning_by"); x.source = detail::str(s, "source"); x.quote = detail::str(s, "quote");
        x.count_basis = detail::str(s, "count_basis");
        x.count = s.contains("count") && s.at("count").is_number_integer() ? s.at("count").get<int>() : 0;
        detail::strings(s, "names", x.names);
        if (!x.kind.empty() && x.count > 0) g.brief.spaces.push_back(x);
      }
    auto flag = [](const Json& o, const char* key) { return o.contains(key) && o.at(key).is_boolean() && o.at(key).get<bool>(); };
    auto number = [](const Json& o, const char* key) { return o.contains(key) && o.at(key).is_number() ? o.at(key).get<double>() : 0.0; };
    auto numbers = [](const Json& o, const char* key, std::vector<double>& out) { if (o.contains(key) && o.at(key).is_array()) for (const auto& x : o.at(key)) if (x.is_number()) out.push_back(x.get<double>()); };
    if (b.contains("relations") && b.at("relations").is_array())
      for (const Json& item : b.at("relations")) {
        if (!item.is_object()) continue;
        BriefRelation x; x.predicate = detail::str(item, "predicate"); x.from = detail::str(item, "from"); x.to = detail::str(item, "to");
        x.denied = flag(item, "denied"); x.shares_wall = flag(item, "shares_wall");
        x.said = detail::str(item, "said"); x.words = detail::str(item, "words"); x.source = detail::str(item, "source"); x.basis = detail::str(item, "basis"); x.says = detail::str(item, "says");
        if (!x.predicate.empty() && !x.to.empty()) g.brief.relations.push_back(x);
      }
    if (b.contains("facts") && b.at("facts").is_array())
      for (const Json& f : b.at("facts")) {
        if (!f.is_object()) continue;
        BriefFact x; x.role = detail::str(f, "role"); x.said = detail::str(f, "said"); x.word = detail::str(f, "word");
        x.meaning_by = detail::str(f, "meaning_by"); x.source = detail::str(f, "source"); x.quote = detail::str(f, "quote"); x.measure = detail::str(f, "measure");
        x.kind = detail::str(f, "kind"); x.count = f.contains("count") && f.at("count").is_number_integer() ? f.at("count").get<int>() : 0;
        x.amount = number(f, "amount"); x.currency = detail::str(f, "currency"); x.currency_said = flag(f, "currency_said"); x.currency_basis = detail::str(f, "currency_basis");
        x.bound = detail::str(f, "bound"); numbers(f, "values_said", x.values_said); numbers(f, "values_si", x.values_si);
        x.unit_said = detail::str(f, "unit_said"); x.unit_missing = flag(f, "unit_missing");
        x.side = detail::str(f, "side"); x.direction = detail::str(f, "direction"); x.bearing = number(f, "bearing");
        x.read_as = detail::str(f, "read_as"); x.written_out_of = detail::str(f, "written_out_of");
        if (!x.role.empty()) g.brief.facts.push_back(x);
      }
    if (b.contains("place") && b.at("place").is_object()) {
      const Json& where = b.at("place");
      g.brief.place.name = detail::str(where, "name"); g.brief.place.in = detail::str(where, "in");
      g.brief.place.source = detail::str(where, "source"); g.brief.place.said = detail::str(where, "said");
    }
    numbers(b, "site_m", g.brief.site_m);
    g.brief.level_count = b.contains("level_count") && b.at("level_count").is_number_integer() ? b.at("level_count").get<int>() : 0;
    g.brief.level_word = detail::str(b, "level_word"); g.brief.level_said = detail::str(b, "level_said"); g.brief.level_by = detail::str(b, "level_by");
    g.brief.level_source = detail::str(b, "level_source"); g.brief.level_quote = detail::str(b, "level_quote");
    g.brief.level_other = detail::str(b, "level_other"); g.brief.level_other_source = detail::str(b, "level_other_source");
    if (b.contains("style") && b.at("style").is_object()) {
      const Json& st = b.at("style");
      g.brief.style = detail::str(st, "id"); g.brief.style_word = detail::str(st, "word"); g.brief.style_said = detail::str(st, "said");
      g.brief.style_by = detail::str(st, "by"); g.brief.style_source = detail::str(st, "source");
    }
  }
  if (j.contains("dimensions") && j.at("dimensions").is_array())
    for (const Json& d : j.at("dimensions")) {
      PhysicalDimension dim;
      dim.part = detail::str(d, "part");
      dim.value = d.contains("value") && d.at("value").is_number() ? d.at("value").get<double>() : std::numeric_limits<double>::quiet_NaN();
      detail::enumField(d, "measure", dim.measure, measureFrom, r.problems, "saved dimension of " + dim.part);
      detail::enumField(d, "unit", dim.unit, unitFrom, r.problems, "saved dimension of " + dim.part);
      detail::enumField(d, "provenance", dim.provenance, provenanceFrom, r.problems, "saved dimension of " + dim.part);
      dim.source = detail::str(d, "source");
      g.dimensions.push_back(dim);
    }
  // a file saved before N2 carries "required_capabilities" the model authored: kept only as ignored operations
  detail::strings(j, "required_capabilities", g.ignored_operations);
  detail::strings(j, "ignored_operations", g.ignored_operations);
  detail::unique(g.ignored_operations);
  if (j.contains("precision")) detail::enumField(j, "precision", g.precision, precisionFrom, r.problems, "saved precision");
  detail::strings(j, "uncertainties", g.uncertainties);
  Json behaviour = Json::object();
  for (const char* k : {"behaviours", "states", "cycle"}) if (j.contains(k)) behaviour[k] = j.at(k);
  ReadOutcome c = readBehaviour(behaviour, g);
  r.problems.insert(r.problems.end(), c.problems.begin(), c.problems.end());
  g.completed.clear();
  if (j.contains("completed") && j.at("completed").is_array())
    for (const Json& p : j.at("completed")) {
      const std::string s = p.is_string() ? p.get<std::string>() : "";
      if (s == "systems") g.completed.insert(Pass::Systems);
      else if (s == "outline") { g.completed.insert(Pass::Outline); g.completed.insert(Pass::Systems); }   // an outline always carried its systems
      else if (s == "hierarchy") g.completed.insert(Pass::Hierarchy);
      else if (s == "relationships") g.completed.insert(Pass::Relationships);
      else if (s == "dimensions") g.completed.insert(Pass::Dimensions);
      else if (s == "behaviour") g.completed.insert(Pass::Behaviour);
      else if (s == "structure") { g.completed.insert(Pass::Hierarchy); g.completed.insert(Pass::Relationships); g.completed.insert(Pass::Dimensions); }   // files saved before the passes were split
    }
  r.ok = r.problems.empty();
  return r;
}

}  // namespace nexa::knowledge
