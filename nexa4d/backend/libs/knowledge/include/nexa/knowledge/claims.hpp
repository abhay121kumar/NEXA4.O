// nexa::knowledge — the claim contract (checkpoint N4): one retrieved physical statement with everything that lets a
// person check it, and the pipeline's first two steps.
//
//   SourceAdapter  -> RawClaim        what one source document says, in the source's own terms
//   normalize()    -> NormalizedClaim the same statement in NEXA's terms, with the full contract:
//                     claim_id, subject, predicate, object/value, scope, applicability conditions, source URL/document,
//                     source version, source hash, licence, retrieved date, confidence, known limitations
//
// A source DECLARES what kind of knowledge it carries (taxonomy only, part-whole, spatial, functional, structural,
// dimensional, behavioural). The declaration is what lets the store refuse to let a parts-only source satisfy a
// structural gate. Nothing here fetches anything: adapters read documents already on disk; retrieval is local and free.
// A claim that lacks its source, licence, version, hash or retrieved date is INVALID and never enters a store.
#pragma once

#include <algorithm>
#include <cctype>
#include <optional>
#include <utility>
#include <set>
#include <string>
#include <vector>

#include "nexa/foundation/serialization.hpp"

namespace nexa::knowledge {

using nexa::foundation::Json;

/**
 * What KIND of statement a claim is (checkpoint N7A.2R). This governs what the claim may do, and it is the difference
 * between a candidate and a requirement:
 *
 *   LexicalAlias        "a home is a house" - a word, not a fact about physics
 *   Taxonomy            "a house is a building" - a kind-of statement
 *   CandidateComponent  "a house has a door" - EXISTENTIAL or typical: some/most do. It may PROPOSE a part. It may
 *                       never by itself make a completeness gate pass: not every dwelling must have each item
 *   PredicateDefinition "an element may host another element" - the MEANING of a relation. It says nothing about any
 *                       particular kind of thing and may never be read as evidence about a dwelling
 *   ObservedAssertion   "this building has 3 storeys" - about an instance, not a kind
 *   NormativeRequirement "a usable multi-level structure requires a vertical-circulation solution" - UNIVERSAL: it may
 *                       raise an expectation. Its `basis` must name the standard, code or rule that makes it normative
 *   ProviderPolicy      a requirement NEXA's own capability declares (labelled as NEXA's, never as external knowledge)
 *   ProviderDefault     what a capability fills an unresolved slot with (a staircase for vertical circulation)
 *   DerivedInference    a conclusion NEXA computed; it carries its premises and rule, and can never be stronger than
 *                       its weakest premise
 */
enum class ClaimClass { LexicalAlias, Taxonomy, CandidateComponent, PredicateDefinition, ObservedAssertion,
                        NormativeRequirement, ProviderPolicy, ProviderDefault, DerivedInference };

inline const char* name(ClaimClass c) {
  switch (c) {
    case ClaimClass::LexicalAlias: return "lexical_alias"; case ClaimClass::Taxonomy: return "taxonomy";
    case ClaimClass::CandidateComponent: return "candidate_component"; case ClaimClass::PredicateDefinition: return "predicate_definition";
    case ClaimClass::ObservedAssertion: return "observed_assertion"; case ClaimClass::NormativeRequirement: return "normative_requirement";
    case ClaimClass::ProviderPolicy: return "provider_policy"; case ClaimClass::ProviderDefault: return "provider_default";
    default: return "derived_inference";
  }
}
inline std::optional<ClaimClass> claimClassFrom(const std::string& s) {
  for (int i = 0; i <= static_cast<int>(ClaimClass::DerivedInference); ++i) if (s == name(static_cast<ClaimClass>(i))) return static_cast<ClaimClass>(i);
  return std::nullopt;
}
/** Existential or instance-level: it describes what some things have, never what every thing must have. */
inline bool isExistential(ClaimClass c) { return c == ClaimClass::CandidateComponent || c == ClaimClass::ObservedAssertion; }
/** May this class raise an expectation a validator can fail an answer against? Only a universal statement may. */
inline bool mayRaiseRequirement(ClaimClass c) { return c == ClaimClass::NormativeRequirement; }
/** May this class be shown to the model as a candidate part or relation? A predicate definition describes no thing. */
inline bool mayProposeCandidate(ClaimClass c) { return c != ClaimClass::PredicateDefinition; }

/** How NEXA reached a conclusion of its own, with everything a person needs to check the step. */
struct InferenceRecord {
  std::vector<std::string> premise_claim_ids, premise_licences;
  std::vector<ClaimClass> premise_classes;
  std::string rule, conclusion;
  std::vector<std::string> applicability, exceptions;
  double confidence = 0.0;
  /** The strongest class this inference may claim: never stronger than its weakest premise. */
  ClaimClass strength() const {
    for (auto c : premise_classes) if (isExistential(c)) return ClaimClass::CandidateComponent;
    for (auto c : premise_classes) if (c == ClaimClass::PredicateDefinition) return ClaimClass::CandidateComponent;
    return premise_classes.empty() ? ClaimClass::CandidateComponent : ClaimClass::NormativeRequirement;
  }
  std::vector<std::string> problems() const {
    std::vector<std::string> out;
    if (premise_claim_ids.empty()) out.push_back("an inference with no premises");
    if (rule.empty()) out.push_back("an inference with no rule");
    if (conclusion.empty()) out.push_back("an inference with no conclusion");
    if (premise_classes.size() != premise_claim_ids.size()) out.push_back("every premise must carry its class");
    if (premise_licences.size() != premise_claim_ids.size()) out.push_back("every premise must carry its own licence");
    return out;
  }
  Json toJson() const {
    Json classes = Json::array(); for (auto c : premise_classes) classes.push_back(name(c));
    return Json{{"premise_claim_ids", premise_claim_ids}, {"premise_classes", classes}, {"premise_licences", premise_licences},
                {"rule", rule}, {"conclusion", conclusion}, {"applicability", applicability}, {"exceptions", exceptions}, {"confidence", confidence}};
  }
  static InferenceRecord fromJson(const Json& j) {
    InferenceRecord r;
    auto strs = [&](const char* k, std::vector<std::string>& v) { if (j.contains(k) && j.at(k).is_array()) for (const auto& s : j.at(k)) if (s.is_string()) v.push_back(s.get<std::string>()); };
    strs("premise_claim_ids", r.premise_claim_ids); strs("premise_licences", r.premise_licences); strs("applicability", r.applicability); strs("exceptions", r.exceptions);
    if (j.contains("premise_classes") && j.at("premise_classes").is_array()) for (const auto& s : j.at("premise_classes")) if (s.is_string()) if (auto c = claimClassFrom(s.get<std::string>())) r.premise_classes.push_back(*c);
    r.rule = j.value("rule", ""); r.conclusion = j.value("conclusion", ""); r.confidence = j.value("confidence", 0.0);
    return r;
  }
};

enum class SourceCapability { TaxonomyOnly, PartWhole, Spatial, Functional, Structural, Dimensional, Behavioural };
inline const char* name(SourceCapability c) {
  switch (c) {
    case SourceCapability::TaxonomyOnly: return "taxonomy_only"; case SourceCapability::PartWhole: return "part_whole"; case SourceCapability::Spatial: return "spatial";
    case SourceCapability::Functional: return "functional"; case SourceCapability::Structural: return "structural"; case SourceCapability::Dimensional: return "dimensional";
    default: return "behavioural";
  }
}
inline std::optional<SourceCapability> sourceCapabilityFrom(const std::string& s) {
  for (int i = 0; i <= static_cast<int>(SourceCapability::Behavioural); ++i) if (s == name(static_cast<SourceCapability>(i))) return static_cast<SourceCapability>(i);
  return std::nullopt;
}
using SourceCapabilities = std::set<SourceCapability>;

/** Who said it, under what licence, which version, and what kind of knowledge it is fit to carry. */
struct SourceDescriptor {
  std::string name, licence, url, version, hash, retrieved_utc;
  SourceCapabilities capabilities;
  std::vector<std::string> known_limitations;
  bool complete() const { return !name.empty() && !licence.empty() && !version.empty() && !hash.empty() && !retrieved_utc.empty(); }
  Json toJson() const {
    Json caps = Json::array(); for (auto c : capabilities) caps.push_back(nexa::knowledge::name(c));
    return Json{{"name", name}, {"licence", licence}, {"url", url}, {"version", version}, {"hash", hash}, {"retrieved_utc", retrieved_utc}, {"capabilities", caps}, {"known_limitations", known_limitations}};
  }
  static SourceDescriptor fromJson(const Json& j) {
    SourceDescriptor d; d.name = j.value("name", ""); d.licence = j.value("licence", ""); d.url = j.value("url", ""); d.version = j.value("version", ""); d.hash = j.value("hash", ""); d.retrieved_utc = j.value("retrieved_utc", "");
    if (j.contains("capabilities") && j.at("capabilities").is_array()) for (const auto& c : j.at("capabilities")) if (c.is_string()) if (auto k = sourceCapabilityFrom(c.get<std::string>())) d.capabilities.insert(*k);
    if (j.contains("known_limitations") && j.at("known_limitations").is_array()) for (const auto& s : j.at("known_limitations")) if (s.is_string()) d.known_limitations.push_back(s.get<std::string>());
    return d;
  }
};

/** What an adapter read from one source document, before NEXA's normalisation. */
struct RawClaim {
  std::string source;             // SourceDescriptor::name
  std::string subject;            // the source's own label for the thing ("house")
  std::string predicate;          // NEXA predicate: has_part | is_a | relation:<type> | motion:<kind> | function | has_dimension
  std::string object;             // the source's own label for the other thing / the value as text
  std::string object_id;          // the source's identifier for the object (Q131257), if any
  std::string subject_id;
  std::string part_a;             // relation:<type> / function / motion:<kind>: the part the statement is about (object is the other part, the function, or unused)
  std::string scope;              // "direct", "inherited from class 'building'", "reverse of part-of", ...
  std::vector<std::string> applicability;   // conditions in the store's small language ("storeys >= 2", "word:residential"); empty = always
  bool negated = false;           // the source says it is NOT so
  ClaimClass claim_class = ClaimClass::CandidateComponent;   // N7A.2R: what kind of statement this is
  std::string basis;              // NormativeRequirement only: the standard, code or rule that makes it normative
  double confidence = 0.5;        // the adapter's estimate for this kind of statement from this source
  std::string document_url;       // the URL or document this row came from (evidence-level, never the page's)
  std::string evidence_licence;   // the licence of THIS item when it differs from the source's (an example dataset inside a spec page)
  std::vector<std::string> known_limitations;
  Json payload = Json::object();  // the row as read, verbatim, for a person
};

struct NormalizedClaim {
  std::string claim_id;           // "<source>/<subject_id or subject>/<predicate>/<object_id or object>[/scope]", unique in a pack
  std::string subject, subject_id, predicate, object, object_id;
  std::string part_a;             // for relation/function/motion predicates: the part the statement is about
  Json value;                     // for has_dimension: {"measure","si"}; null otherwise
  std::string scope;
  std::vector<std::string> applicability;
  bool negated = false;
  std::string source, source_url, source_version, source_hash, licence, retrieved_utc;
  ClaimClass claim_class = ClaimClass::CandidateComponent;   // N7A.2R
  std::string basis;                        // why a NormativeRequirement is normative
  std::optional<InferenceRecord> inference; // DerivedInference only
  double confidence = 0.5;
  std::vector<std::string> known_limitations;
  SourceCapabilities source_capabilities;   // copied from the descriptor so a claim carries what its source is fit for

  /** May this claim raise an expectation the validator can fail an answer against? */
  bool raisesRequirement() const { return mayRaiseRequirement(claim_class); }
  /** May this claim be shown to the model as a candidate? */
  bool proposesCandidate() const { return mayProposeCandidate(claim_class); }

  /**
   * N7A.2R's negative rules, enforced at load. An existential statement may never become a universal requirement; a
   * predicate definition may never be evidence about a kind of thing; a normative claim must say what makes it
   * normative; an inference must carry premises, a rule and its premises' own licences, and may not exceed their strength.
   */
  std::vector<std::string> classProblems() const {
    std::vector<std::string> out;
    if (claim_class == ClaimClass::NormativeRequirement && basis.empty())
      out.push_back("a normative requirement must name the standard, code or rule that makes it normative");
    if (claim_class == ClaimClass::PredicateDefinition && !subject.empty() && subject != "*")
      out.push_back("a predicate definition describes a relation, not a subject: '" + subject + "' would read it as evidence about a kind of thing");
    if (claim_class == ClaimClass::DerivedInference) {
      if (!inference) out.push_back("a derived inference must carry its premises and rule");
      else {
        for (const auto& p : inference->problems()) out.push_back(p);
        if (mayRaiseRequirement(claim_class) && isExistential(inference->strength()))
          out.push_back("an inference from existential premises cannot be a universal requirement");
      }
    }
    if (inference && claim_class != ClaimClass::DerivedInference)
      out.push_back("only a derived inference may carry an inference record");
    return out;
  }

  /** The contract: every field a person needs to check the claim is present. */
  std::vector<std::string> missing() const {
    std::vector<std::string> m;
    if (claim_id.empty()) m.push_back("claim_id"); if (subject.empty()) m.push_back("subject"); if (predicate.empty()) m.push_back("predicate");
    if (object.empty() && value.is_null()) m.push_back("object/value"); if (source.empty()) m.push_back("source"); if (source_url.empty()) m.push_back("source_url");
    if (source_version.empty()) m.push_back("source_version"); if (source_hash.empty()) m.push_back("source_hash"); if (licence.empty()) m.push_back("licence");
    if (retrieved_utc.empty()) m.push_back("retrieved_utc"); if (!(confidence >= 0.0 && confidence <= 1.0)) m.push_back("confidence");
    for (const auto& p : classProblems()) m.push_back(p);
    return m;
  }
  bool valid() const { return missing().empty(); }
  bool fitFor(SourceCapability c) const { return source_capabilities.count(c) != 0; }

  Json toJson() const {
    Json caps = Json::array(); for (auto c : source_capabilities) caps.push_back(nexa::knowledge::name(c));
    Json j0{{"claim_class", name(claim_class)}, {"basis", basis}};
    if (inference) j0["inference"] = inference->toJson();
    j0.update(Json{{"claim_id", claim_id}, {"subject", subject}, {"subject_id", subject_id}, {"predicate", predicate}, {"object", object}, {"object_id", object_id}, {"part_a", part_a}, {"value", value},
                {"scope", scope}, {"applicability", applicability}, {"negated", negated}, {"source", source}, {"source_url", source_url}, {"source_version", source_version},
                {"source_hash", source_hash}, {"licence", licence}, {"retrieved_utc", retrieved_utc}, {"confidence", confidence}, {"known_limitations", known_limitations}, {"source_capabilities", caps}});
    return j0;
  }
  static NormalizedClaim fromJson(const Json& j) {
    NormalizedClaim c;
    c.claim_id = j.value("claim_id", ""); c.subject = j.value("subject", ""); c.subject_id = j.value("subject_id", ""); c.predicate = j.value("predicate", "");
    c.object = j.value("object", ""); c.object_id = j.value("object_id", ""); c.part_a = j.value("part_a", ""); if (j.contains("value")) c.value = j.at("value");
    c.scope = j.value("scope", ""); c.negated = j.value("negated", false);
    if (j.contains("applicability") && j.at("applicability").is_array()) for (const auto& a : j.at("applicability")) if (a.is_string()) c.applicability.push_back(a.get<std::string>());
    c.source = j.value("source", ""); c.source_url = j.value("source_url", ""); c.source_version = j.value("source_version", ""); c.source_hash = j.value("source_hash", "");
    c.licence = j.value("licence", ""); c.retrieved_utc = j.value("retrieved_utc", ""); c.confidence = j.value("confidence", 0.5);
    if (auto k = claimClassFrom(j.value("claim_class", ""))) c.claim_class = *k;
    c.basis = j.value("basis", "");
    if (j.contains("inference") && j.at("inference").is_object()) c.inference = InferenceRecord::fromJson(j.at("inference"));
    if (j.contains("known_limitations") && j.at("known_limitations").is_array()) for (const auto& s : j.at("known_limitations")) if (s.is_string()) c.known_limitations.push_back(s.get<std::string>());
    if (j.contains("source_capabilities") && j.at("source_capabilities").is_array()) for (const auto& s : j.at("source_capabilities")) if (s.is_string()) if (auto k = sourceCapabilityFrom(s.get<std::string>())) c.source_capabilities.insert(*k);
    return c;
  }
};

/** Reads one source's documents (already on disk) into raw claims. Never fetches. */
class ISourceAdapter {
 public:
  virtual ~ISourceAdapter() = default;
  virtual SourceDescriptor descriptor() const = 0;
  /** `documents`: file name -> parsed JSON, as the adapter expects them. Problems are returned, never thrown. */
  virtual std::vector<RawClaim> read(const std::vector<std::pair<std::string, Json>>& documents, std::vector<std::string>& problems) const = 0;
};

namespace claim_detail {
inline std::string slug(const std::string& s) {
  std::string o; for (unsigned char c : s) { if (std::isalnum(c)) o += static_cast<char>(std::tolower(c)); else if (!o.empty() && o.back() != '-') o += '-'; }
  while (!o.empty() && o.back() == '-') o.pop_back();
  return o.empty() ? "x" : o;
}
}  // namespace claim_detail

/** The normalisation step: a raw claim plus its source's descriptor become one claim under the full contract. */
inline NormalizedClaim normalize(const RawClaim& r, const SourceDescriptor& d) {
  NormalizedClaim c;
  c.subject = r.subject; c.subject_id = r.subject_id; c.predicate = r.predicate; c.object = r.object; c.object_id = r.object_id; c.part_a = r.part_a;
  c.claim_class = r.claim_class; c.basis = r.basis;
  c.scope = r.scope.empty() ? "direct" : r.scope; c.applicability = r.applicability; c.negated = r.negated; c.confidence = r.confidence;
  c.source = d.name; c.source_url = r.document_url.empty() ? d.url : r.document_url; c.source_version = d.version; c.source_hash = d.hash; c.retrieved_utc = d.retrieved_utc;
  // the licence belongs to THIS item: an example dataset inside a page keeps its own, and never inherits the page's
  c.licence = r.evidence_licence.empty() ? d.licence : r.evidence_licence;
  c.known_limitations = d.known_limitations; for (const auto& k : r.known_limitations) c.known_limitations.push_back(k);
  c.source_capabilities = d.capabilities;
  c.claim_id = d.name + "/" + (r.subject_id.empty() ? claim_detail::slug(r.subject) : r.subject_id) + "/" + claim_detail::slug(r.predicate) + "/" + (r.part_a.empty() ? "" : claim_detail::slug(r.part_a) + "/")
             + (r.object_id.empty() ? claim_detail::slug(r.object) : r.object_id) + (c.scope == "direct" ? "" : "/" + claim_detail::slug(c.scope)) + (r.negated ? "/not" : "");
  return c;
}

}  // namespace nexa::knowledge
