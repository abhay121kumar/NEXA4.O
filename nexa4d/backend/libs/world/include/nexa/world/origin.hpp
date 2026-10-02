// nexa::world — the origin record: where every entity in a world came from (checkpoint N3).
//
// An entity is one of: what the person said, what a licensed source claimed, what a model hypothesised, what NEXA
// derived from those with a rule, a default a provider filled in, an assumption a provider added, or a piece a provider
// generated to realise a semantic part. A world saved before this record existed carries `legacy_unknown` - never a
// fabricated origin. The record is a component ("origin"), not fields on Entity, so it travels through change sets,
// undo, save and load like every other component, and so a later revision can widen it without touching Entity.
//
//   origin_id            unique within the world's plan: "<provider>/<plan key>"
//   origin_kind          one of the eight kinds below
//   semantic_entity_id   the plan key of the semantic part this entity IS (a part) or REALISES (a piece, an assumption);
//                        "root" for the thing itself
//   source_claim_ids     retrieved claims that support it (N4 fills these)
//   provider_id/version  the capability that made it
//   assumption_id        for provider assumptions: which assumption ("assumed-openings", "assumed-roof")
//   confidence           0..1, declared by the producer from the provenance
//   generation_revision  which build of the plan produced it (a rebuild after a modification is a new revision)
//
// The audit is how "no stray or untraceable entity passes validation" is checked: every entity has a record, and every
// generated piece or assumption names a semantic entity that exists in the same world.
#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "nexa/foundation/properties.hpp"
#include "nexa/world/world.hpp"

namespace nexa::world {

enum class OriginKind { UserStated, RetrievedClaim, ModelHypothesis, ValidatedDerivation, ProviderDefault, ProviderAssumption, GeneratedPiece, LegacyUnknown };
constexpr int kOriginKinds = 8;

inline const char* name(OriginKind k) {
  switch (k) {
    case OriginKind::UserStated: return "user_stated"; case OriginKind::RetrievedClaim: return "retrieved_claim"; case OriginKind::ModelHypothesis: return "model_hypothesis";
    case OriginKind::ValidatedDerivation: return "validated_derivation"; case OriginKind::ProviderDefault: return "provider_default"; case OriginKind::ProviderAssumption: return "provider_assumption";
    case OriginKind::GeneratedPiece: return "generated_piece"; default: return "legacy_unknown";
  }
}
inline std::optional<OriginKind> originKindFrom(const std::string& s) {
  for (int i = 0; i < kOriginKinds; ++i) if (s == name(static_cast<OriginKind>(i))) return static_cast<OriginKind>(i);
  return std::nullopt;
}
/** A semantic kind: the entity IS a semantic part (or the thing itself), not something made to realise one. */
inline bool isSemantic(OriginKind k) { return k == OriginKind::UserStated || k == OriginKind::RetrievedClaim || k == OriginKind::ModelHypothesis || k == OriginKind::ValidatedDerivation; }

struct OriginRecord {
  static constexpr const char* kComponentType = "origin";
  std::string origin_id;
  OriginKind kind = OriginKind::LegacyUnknown;
  std::string semantic_entity_id;
  std::vector<std::string> source_claim_ids;
  std::string provider_id, provider_version, assumption_id;
  double confidence = 0.0;
  int generation_revision = 0;

  /** The knowledge module's provenance words -> an origin kind. Unknown provenance is a model hypothesis of low confidence, never a fabricated certainty. */
  static OriginKind kindFromProvenance(const std::string& provenance) {
    if (provenance == "user_stated") return OriginKind::UserStated;
    if (provenance == "retrieved_reference") return OriginKind::RetrievedClaim;
    if (provenance == "derived") return OriginKind::ValidatedDerivation;
    if (provenance == "provider_default") return OriginKind::ProviderDefault;
    return OriginKind::ModelHypothesis;   // model_inferred, estimated, unknown
  }
  static double defaultConfidence(OriginKind k, const std::string& provenance = {}) {
    switch (k) {
      case OriginKind::UserStated: return 1.0; case OriginKind::RetrievedClaim: return 0.8; case OriginKind::ValidatedDerivation: return 0.7;
      case OriginKind::ModelHypothesis: return provenance == "unknown" ? 0.3 : 0.5; case OriginKind::ProviderDefault: return 0.4;
      case OriginKind::ProviderAssumption: return 0.3; case OriginKind::GeneratedPiece: return 0.6; default: return 0.0;
    }
  }

  foundation::PropertyBag toProps() const {
    foundation::PropertyBag b;
    b.set("origin_id", origin_id); b.set("origin_kind", std::string(name(kind))); b.set("semantic_entity_id", semantic_entity_id);
    foundation::Json claims = foundation::Json::array(); for (const auto& c : source_claim_ids) claims.push_back(c);
    b.set("source_claim_ids", claims);
    b.set("provider_id", provider_id); b.set("provider_version", provider_version); b.set("assumption_id", assumption_id);
    b.set("confidence", confidence); b.set("generation_revision", static_cast<std::int64_t>(generation_revision));
    return b;
  }
  /** The same record as plan JSON: what a provider writes into PlannedEntity.components["origin"]. */
  foundation::Json toJson() const {
    return foundation::Json{{"origin_id", origin_id}, {"origin_kind", name(kind)}, {"semantic_entity_id", semantic_entity_id}, {"source_claim_ids", source_claim_ids},
                            {"provider_id", provider_id}, {"provider_version", provider_version}, {"assumption_id", assumption_id}, {"confidence", confidence}, {"generation_revision", generation_revision}};
  }
  static std::optional<OriginRecord> fromJson(const foundation::Json& j) {
    if (!j.is_object()) return std::nullopt;
    OriginRecord r;
    r.origin_id = j.value("origin_id", std::string()); auto k = originKindFrom(j.value("origin_kind", std::string())); if (!k) return std::nullopt; r.kind = *k;
    r.semantic_entity_id = j.value("semantic_entity_id", std::string());
    if (j.contains("source_claim_ids") && j.at("source_claim_ids").is_array()) for (const auto& c : j.at("source_claim_ids")) if (c.is_string()) r.source_claim_ids.push_back(c.get<std::string>());
    r.provider_id = j.value("provider_id", std::string()); r.provider_version = j.value("provider_version", std::string()); r.assumption_id = j.value("assumption_id", std::string());
    r.confidence = j.value("confidence", 0.0); r.generation_revision = j.value("generation_revision", 0);
    return r;
  }
  static std::optional<OriginRecord> fromComponent(const Component& c) {
    if (c.type != kComponentType) return std::nullopt;
    OriginRecord r;
    auto str = [&](const char* key) { const auto* s = c.props.get<std::string>(key); return s ? *s : std::string(); };
    r.origin_id = str("origin_id"); auto k = originKindFrom(str("origin_kind")); if (!k) return std::nullopt; r.kind = *k;
    r.semantic_entity_id = str("semantic_entity_id"); r.provider_id = str("provider_id"); r.provider_version = str("provider_version"); r.assumption_id = str("assumption_id");
    if (const auto* p = c.props.find("confidence")) foundation::propertyNumber(*p, r.confidence);
    if (const auto* p = c.props.find("generation_revision")) { double v = 0.0; if (foundation::propertyNumber(*p, v)) r.generation_revision = static_cast<int>(v); }
    if (const auto* p = c.props.find("source_claim_ids")) if (const auto* j = std::get_if<foundation::Json>(p)) if (j->is_array()) for (const auto& s : *j) if (s.is_string()) r.source_claim_ids.push_back(s.get<std::string>());
    return r;
  }
  /** One sentence for a person: "assumed by storey-envelope (assumed-openings) to realise 'walls'". */
  // Said to a person, so in a person's words: NEXA did it, never the id of the code inside NEXA that did it, and never
  // "realise" (2026-10-02: the owner read "storey-envelope generated it to realise the Walls"). The provider id and the
  // assumption id stay on the record itself, for the engineering detail.
  std::string describe(const std::string& semanticName) const {
    switch (kind) {
      case OriginKind::UserStated: return "You asked for it.";
      case OriginKind::RetrievedClaim: return "A licensed source listed it and the model kept it.";
      case OriginKind::ModelHypothesis: return "The model said the " + semanticName + " is part of it; nothing has checked that yet.";
      case OriginKind::ValidatedDerivation: return "NEXA worked it out from what the model said each part is and from the parts' names.";
      case OriginKind::ProviderDefault: return "NEXA filled it in with a usual value; nobody said it.";
      case OriginKind::ProviderAssumption: return "NEXA assumed it for the " + semanticName + "; nothing you or the model said named it.";
      case OriginKind::GeneratedPiece: return "NEXA made it as a piece of the " + semanticName + ".";
      default: return "Made before NEXA recorded origins; where it came from is not known.";
    }
  }
};

inline std::optional<OriginRecord> originOf(const World& w, Id entity) {
  if (!w.hasEntity(entity)) return std::nullopt;
  for (Id c : w.componentsOf(entity, OriginRecord::kComponentType)) if (auto r = OriginRecord::fromComponent(w.component(c))) return r;
  return std::nullopt;
}

/** The world-level check: every entity has an origin; every piece and assumption realises a semantic entity that exists. */
struct OriginAudit {
  std::size_t entities = 0;
  std::size_t by_kind[kOriginKinds] = {};
  std::vector<Id> without_origin;      // no origin component at all
  std::vector<Id> dangling;            // a piece or assumption whose semantic entity is not in this world
  bool clean() const { return without_origin.empty() && dangling.empty(); }
  foundation::Json toJson() const {
    foundation::Json kinds = foundation::Json::object(); for (int i = 0; i < kOriginKinds; ++i) kinds[name(static_cast<OriginKind>(i))] = by_kind[i];
    return foundation::Json{{"entities", entities}, {"by_kind", kinds}, {"without_origin", without_origin}, {"dangling", dangling}, {"clean", clean()}};
  }
};

inline OriginAudit auditOrigins(const World& w) {
  OriginAudit a;
  std::map<std::string, int> semanticIds;   // semantic_entity_id -> how many semantic entities carry it
  std::vector<std::pair<Id, std::string>> realisers;
  for (const auto& [id, e] : w.entities()) {
    ++a.entities;
    auto r = originOf(w, id);
    if (!r) { a.without_origin.push_back(id); continue; }
    ++a.by_kind[static_cast<int>(r->kind)];
    if (isSemantic(r->kind)) ++semanticIds[r->semantic_entity_id];
    else if (r->kind == OriginKind::GeneratedPiece || r->kind == OriginKind::ProviderAssumption || r->kind == OriginKind::ProviderDefault) realisers.push_back({id, r->semantic_entity_id});
  }
  for (const auto& [id, sem] : realisers) if (sem.empty() || !semanticIds.count(sem)) a.dangling.push_back(id);
  return a;
}

}  // namespace nexa::world
