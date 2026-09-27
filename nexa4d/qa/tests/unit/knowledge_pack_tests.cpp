// Checkpoint N4: grounded knowledge. The claim contract; a store that refuses a claim without its source, licence,
// version, hash or retrieved date; retrieval that is local and free; the applicability filter; contradictions that
// become uncertainty; a parts-only source that cannot satisfy a structural gate; the honest coverage failure when a
// configured store is missing; and the physical separation of runtime knowledge from frozen evaluation truth.
//
//   argv[1]  result json
//   argv[2]  tests/fixtures/knowledge/wikidata-probe-20260912 (SPARQL result documents saved by the read-only probe)
//   argv[3]  a scratch directory
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/knowledge/adapters/bot_ontology.hpp"
#include "nexa/knowledge/adapters/wikidata_sparql.hpp"
#include "nexa/knowledge/claim_store.hpp"
#include "nexa/knowledge/validator.hpp"
#include "nexa/transactions/transaction_log.hpp"
#include "nexa/world/origin.hpp"

using namespace nexa::knowledge;
using nexa::foundation::Json;

namespace {

std::vector<std::pair<std::string, Json>> readProbe(const std::string& dir) {
  std::vector<std::pair<std::string, Json>> docs; std::vector<std::filesystem::path> files;
  for (const auto& e : std::filesystem::directory_iterator(dir)) if (e.is_regular_file() && e.path().extension() == ".json") files.push_back(e.path());
  std::sort(files.begin(), files.end());
  for (const auto& f : files) { std::ifstream in(f); docs.push_back({f.filename().string(), Json::parse(in)}); }
  return docs;
}
bool has(const std::vector<std::string>& v, const std::string& x) { return std::find(v.begin(), v.end(), x) != v.end(); }
struct LogSink final : nexa::creation::IWorldSink {
  nexa::world::World world{"test"}; nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs); }
};

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "knowledge-pack-result.json";
  const std::string probeDir = argc > 2 ? argv[2] : "";
  const std::string scratch = argc > 3 ? argv[3] : "scratch";
  const std::string botDir = argc > 4 ? argv[4] : "";
  const std::string shippedPack = argc > 5 ? argv[5] : "";
  std::filesystem::create_directories(scratch);

  // ---- the adapter and the contract: documents already on disk become claims with every field a person needs
  adapters::WikidataSparqlAdapter adapter("coverage probe 20260912-190849", "fnv1a64:test", "2026-09-12T13:38:49Z");
  const auto docs = readProbe(probeDir);
  std::vector<std::string> problems;
  const auto raw = adapter.read(docs, problems);
  const auto d = adapter.descriptor();
  // N7K: the adapter reads part-whole statements AND the classes the source declares for the subject (P279), because
  // qualification refuses a part inherited through a class the source never put this thing under.
  h.check("W1_the_adapter_reads_part_whole_and_taxonomy_statements_from_the_saved_documents",
          !raw.empty() && std::all_of(raw.begin(), raw.end(), [](const RawClaim& r) { return (r.predicate == "has_part" || r.predicate == "is_a") && !r.subject.empty() && !r.object.empty(); })
          && std::any_of(raw.begin(), raw.end(), [](const RawClaim& r) { return r.predicate == "is_a" && r.claim_class == ClaimClass::Taxonomy; }),
          std::to_string(raw.size()));
  bool series = false, name = false; for (const auto& p : problems) { if (p.find("television") != std::string::npos || p.find("House M.D.") != std::string::npos) series = true; if (p.find("family name") != std::string::npos) name = true; }
  bool onlyHouse = std::all_of(raw.begin(), raw.end(), [](const RawClaim& r) { return r.subject == "house"; });
  h.check("W1_a_television_series_and_a_family_name_with_the_same_label_are_left_out_and_said", series && onlyHouse, problems.empty() ? "" : problems.front());
  const KnowledgePack pack = buildPack(adapter, docs, "wikidata-test", "1", "2026-09-13T11:00:00Z");
  h.check("W2_every_claim_carries_the_full_contract", !pack.claims.empty() && std::all_of(pack.claims.begin(), pack.claims.end(), [](const NormalizedClaim& c) { return c.valid(); }) && pack.sources.size() == 1 && pack.sources[0].complete());
  std::vector<std::string> directParts; for (const auto& c : pack.claims) if (c.scope == "direct") directParts.push_back(c.object);
  h.check("W2_direct_parts_of_a_house_are_what_wikidata_lists", has(directParts, "door") && has(directParts, "window") && has(directParts, "wall") && has(directParts, "roof") && has(directParts, "floor") && !has(directParts, "staircase"));
  h.check("W2_the_source_is_declared_fit_for_part_whole_and_taxonomy_only", d.capabilities.count(SourceCapability::PartWhole) && d.capabilities.count(SourceCapability::TaxonomyOnly) && !d.capabilities.count(SourceCapability::Structural));

  // ---- the store: refuses what lacks the contract or cites evaluation truth; loads what is valid; is local
  const std::string packPath = scratch + "/wikidata-test.json";
  { std::ofstream o(packPath, std::ios::binary | std::ios::trunc); o << pack.toJson().dump(1); }
  LocalClaimStore store(packPath);
  h.check("W3_a_pack_on_disk_loads_locally_and_is_available", store.available() && store.claimCount() == pack.claims.size() && store.describe() == "wikidata-test@1", store.problems().empty() ? "" : store.problems().front());
  {
    Json broken = pack.toJson();
    broken["claims"][0].erase("licence"); broken["claims"][1]["source_url"] = "tests/reference_truth/HOME-REFERENCE-TRUTH-v1.json"; broken["claims"][2]["source"] = "someone-else";
    const KnowledgePack p = KnowledgePack::fromJson(broken);
    bool lacks = false, circular = false, undeclared = false; for (const auto& pr : p.problems) { if (pr.find("lacks licence") != std::string::npos) lacks = true; if (pr.find("circular") != std::string::npos) circular = true; if (pr.find("does not declare") != std::string::npos) undeclared = true; }
    h.check("W3_a_claim_without_its_licence_or_citing_evaluation_truth_or_an_undeclared_source_is_refused_by_name", lacks && circular && undeclared && p.claims.size() == pack.claims.size() - 3);
  }
  { LocalClaimStore missing(scratch + "/no-such-pack.json");
    h.check("W3_a_configured_store_that_is_missing_is_not_available_and_says_why", !missing.available() && !missing.configured().empty() && !missing.problems().empty()); }

  // ---- retrieval, applicability, conflicts, the bundle
  { RequestContext ctx; ctx.head = "house"; ctx.phrase = "small two-storey family house"; ctx.words = {"small", "two", "storey", "family", "house"}; ctx.numbers["storeys"] = 2;
    const EvidenceBundle b = gatherEvidence(store, ctx);
    h.check("W4_retrieval_finds_the_claims_about_the_head_noun_plural_tolerant", !b.kept.empty() && b.store_available && Retriever(store).about("houses").size() == Retriever(store).about("house").size() && Retriever(store).about("engine").empty());
    const auto parts = b.externalComponents(); const auto cands = b.candidateComponents();
    // N7A.2R: Wikidata's part list is EXISTENTIAL - "a house has a door" says some or most do, never that every
    // dwelling must. It may propose parts and may raise no expectation. Until this checkpoint it raised one, and the
    // N4 house run failed external coverage on 'room' and 'majlis' because a typical part list was read as a requirement.
    h.check("W4_an_existential_part_list_proposes_parts_and_raises_no_expectation", parts.empty() && has(cands, "door") && has(cands, "wall"),
            [&] { std::string s; for (const auto& p : cands) s += p + ","; return s; }());
    h.check("W4_a_parts_only_source_raises_no_structural_relation_expectation", b.externalRelations().empty());
    const auto candidates = b.asCandidates();
    h.check("W4_candidates_carry_their_claim_id_source_and_licence", !candidates.empty() && std::all_of(candidates.begin(), candidates.end(), [](const KnowledgeClaim& k) { return !k.claim_id.empty() && k.source == "wikidata" && !k.licence.empty(); }));
    h.check("W4_a_thing_the_store_knows_nothing_about_says_so", gatherEvidence(store, RequestContext{"engine", "engine", {}, {}}).unchecked_reason.find("knows nothing about 'engine'") != std::string::npos); }
  {
    // applicability: a claim that needs storeys >= 3 does not apply to a two-storey request; an unstated number leaves it applicable; an unreadable condition drops it
    NormalizedClaim base = pack.claims.front();
    NormalizedClaim tall = base; tall.claim_id = "x/tall"; tall.object = "lift"; tall.applicability = {"storeys >= 3"};
    NormalizedClaim any = base; any.claim_id = "x/any"; any.object = "porch"; any.applicability = {"storeys >= 3"};
    NormalizedClaim odd = base; odd.claim_id = "x/odd"; odd.object = "moat"; odd.applicability = {"if it rains"};
    RequestContext two; two.head = "house"; two.numbers["storeys"] = 2; RequestContext unstated; unstated.head = "house";
    const auto r2 = ApplicabilityFilter().apply({tall, odd}, two); const auto ru = ApplicabilityFilter().apply({any}, unstated);
    h.check("W5_applicability_drops_what_the_request_does_not_meet_keeps_the_unstated_and_refuses_what_it_cannot_judge",
            r2.kept.empty() && r2.dropped.size() == 2 && r2.dropped[0].why.find("storeys = 2") != std::string::npos && r2.dropped[1].why.find("cannot judge") != std::string::npos && ru.kept.size() == 1);
  }
  {
    // conflicts: one source affirms, another denies -> an uncertainty, and neither claim is kept
    Json two = pack.toJson();
    Json other = two["sources"][0]; other["name"] = "other-source"; two["sources"].push_back(other);
    Json denial = two["claims"][0]; denial["claim_id"] = "other-source/house/has-part/door/not"; denial["source"] = "other-source"; denial["negated"] = true; denial["object"] = two["claims"][0]["object"];
    two["claims"].push_back(denial);
    const std::string p2 = scratch + "/two-sources.json"; { std::ofstream o(p2, std::ios::binary | std::ios::trunc); o << two.dump(1); }
    LocalClaimStore s2(p2); RequestContext ctx; ctx.head = "house";
    const EvidenceBundle b = gatherEvidence(s2, ctx);
    const std::string contested = two["claims"][0]["object"].get<std::string>();
    bool kept = std::any_of(b.kept.begin(), b.kept.end(), [&](const NormalizedClaim& c) { return c.object == contested && c.scope == "direct"; });
    h.check("W6_a_contradiction_between_sources_becomes_uncertainty_and_neither_side_is_taken_as_fact", b.conflicts.size() == 1 && !kept && b.conflicts[0].description.find("NEXA takes neither as fact") != std::string::npos, b.conflicts.empty() ? "no conflict" : b.conflicts[0].description);
  }

  // ---- the validator gates: a missing store fails honestly; a present parts-only store raises part gates and no structural gate
  Validator v({"box"});
  PhysicalGraph g; g.subject = "house"; g.requested_subject = "house";
  { PhysicalSystem s; s.id = "structure"; s.name = "Structure"; g.systems.push_back(s); }
  auto part = [&](const char* id, PartRole role) { PhysicalPart p; p.id = id; p.name = id; p.system = "structure"; p.role = role; g.parts.push_back(p); };
  part("wall", PartRole::StructuralElement); part("roof", PartRole::StructuralElement); part("window", PartRole::Opening); part("floor", PartRole::Level);
  g.relationships = {{"window", "wall", "", RelationType::OpensThrough, Axis::None}};
  g.completed = {Pass::Systems, Pass::Outline, Pass::Hierarchy, Pass::Relationships};
  Expectations asked; asked.requested_head = "house"; asked.requested_subject = "house";
  { Expectations none = asked; const auto r = v.validate(g, true, none);
    h.check("W7_with_nothing_configured_external_coverage_stays_not_checked", r.assessment.of(Dimension::ExternalKnowledgeCoverage) == Outcome::NotChecked); }
  { Expectations gone = asked; gone.external_source_available = false; gone.external_unchecked_reason = "the configured knowledge store could not be read: no pack at x"; const auto r = v.validate(g, true, gone);
    bool said = false; for (const auto& dg : r.diagnostics) if (dg.code == "NO_KNOWLEDGE_STORE" && dg.detail.find("no pack at x") != std::string::npos) said = true;
    h.check("W7_removing_a_configured_store_is_an_honest_coverage_failure", r.assessment.of(Dimension::ExternalKnowledgeCoverage) == Outcome::Fail && said && r.assessment.of(Dimension::ReferenceIntegrity) == Outcome::Pass); }
  { KnowledgePackSource src(packPath); src.lookup("house", "small two-storey family house");
    Expectations with = asked; with.external_source_available = src.available(); with.external_components = src.externalComponents(); with.external_relations = src.externalRelations();
    const auto r = v.validate(g, true, with);
    bool doorMissing = false, relationMissing = false; for (const auto& dg : r.diagnostics) { if (dg.code == "EXTERNAL_PART_MISSING" && dg.where == "door") doorMissing = true; if (dg.code == "EXTERNAL_RELATION_MISSING") relationMissing = true; }
    h.check("W7_a_present_existential_store_fails_no_answer_and_leaves_coverage_honestly_not_checked",
            r.assessment.of(Dimension::ExternalKnowledgeCoverage) == Outcome::NotChecked && !doorMissing && !relationMissing
            && with.external_components.empty() && with.external_relations.empty()
            && r.assessment.of(Dimension::PhysicalSystemCompleteness) == Outcome::NotChecked, r.assessment.summary()); }
  { // the mechanism is intact: a UNIVERSAL requirement still fails an answer that lacks it. Only the class changed.
    Expectations with = asked; with.external_source_available = true; with.external_components = {"door"};
    const auto r = v.validate(g, true, with);
    bool doorMissing = false; for (const auto& dg : r.diagnostics) if (dg.code == "EXTERNAL_PART_MISSING" && dg.where == "door") doorMissing = true;
    h.check("W7_a_universal_requirement_still_fails_an_answer_that_lacks_it", doorMissing && r.assessment.of(Dimension::ExternalKnowledgeCoverage) == Outcome::Fail); }
  { // a source that IS fit for structure may raise a relation gate: the file-format source declares it
    Expectations with = asked; with.external_source_available = true; with.external_relations = {{"window", "opens_through", "wall"}, {"floor", "supports", "roof"}};
    const auto r = v.validate(g, true, with);
    int missing = 0; for (const auto& dg : r.diagnostics) if (dg.code == "EXTERNAL_RELATION_MISSING") ++missing;
    h.check("W7_a_structural_source_raises_only_the_relation_the_answer_lacks", missing == 1 && r.assessment.of(Dimension::ExternalKnowledgeCoverage) == Outcome::Fail); }

  // ---- the claim id travels: a part the model kept from a candidate carries it into the plan, the world and its origin
  {
    KnowledgePackSource src(packPath); const auto cands = src.lookup("house", "house");
    std::string doorClaim; for (const auto& c : cands) if (c.a == "door") doorClaim = c.claim_id;
    PhysicalGraph home; home.subject = "house"; home.requested_subject = "house";
    { PhysicalSystem s; s.id = "envelope"; s.name = "Envelope"; home.systems.push_back(s); }
    auto hp = [&](const char* id, PartRole role, const char* parent = "") { PhysicalPart p; p.id = id; p.name = id; p.system = "envelope"; p.role = role; p.parent = parent; home.parts.push_back(p); };
    hp("ground_floor", PartRole::Level); hp("first_floor", PartRole::Level); hp("walls", PartRole::StructuralElement, "ground_floor"); hp("door", PartRole::Opening, "walls");
    home.parts.back().provenance = Provenance::RetrievedReference; home.parts.back().source = "wikidata"; home.parts.back().claim_id = doorClaim;
    home.relationships = {{"first_floor", "ground_floor", "", RelationType::Above, Axis::Z}, {"door", "walls", "", RelationType::OpensThrough, Axis::None}, {"walls", "first_floor", "", RelationType::Supports, Axis::None}};
    home.completed = {Pass::Systems, Pass::Outline, Pass::Hierarchy, Pass::Relationships, Pass::Dimensions};
    nexa::application::WorldPlanningService service(std::make_shared<nexa::application::SemanticPlanner>(), nexa::creation::standardRegistry());
    const auto o = service.plan(v.validate(home, true, asked));
    LogSink sink; nexa::creation::UserEdits none; nexa::creation::SynthesisState state; nexa::creation::Synthesiser synth(o.plan, sink, none);
    for (const auto& x : synth.runAll(state)) if (!x.ok) throw std::runtime_error(x.detail);
    nexa::foundation::Id doorId = nexa::foundation::kNoId; for (const auto& [id, e] : sink.world.entities()) if (e.name == "door") doorId = id;
    const auto origin = nexa::world::originOf(sink.world, doorId);
    h.check("W8_a_retrieved_part_carries_its_claim_id_into_the_worlds_origin_record", !doorClaim.empty() && o.ok && origin && origin->kind == nexa::world::OriginKind::RetrievedClaim
            && origin->source_claim_ids.size() == 1 && origin->source_claim_ids[0] == doorClaim, origin ? origin->toJson().dump() : doorClaim);
  }

  // ---- the house run of 2026-09-13 15:44: claim ids must survive save and load (they did not), on parts and relationships
  {
    PhysicalGraph g2; g2.subject = "house"; g2.requested_subject = "house";
    PhysicalPart p; p.id = "door"; p.name = "door"; p.provenance = Provenance::RetrievedReference; p.source = "wikidata"; p.claim_id = "wikidata/Q3947/has-part/Q36794"; g2.parts.push_back(p);
    PhysicalPart w; w.id = "wall"; w.name = "wall"; g2.parts.push_back(w);
    PhysicalRelation rel; rel.from = "door"; rel.to = "wall"; rel.type = RelationType::OpensThrough; rel.provenance = Provenance::RetrievedReference; rel.source = "s"; rel.claim_id = "s/house/relation-opens-through/door/wall"; g2.relationships.push_back(rel);
    PhysicalGraph back; auto rd = fromJson(toJson(g2), back);
    h.check("W9_claim_ids_survive_save_and_load_on_parts_and_relationships", rd.ok && back.part("door")->claim_id == p.claim_id && back.relationships[0].claim_id == rel.claim_id);
  }

  // ---- N7A.2R: a candidate is not a requirement, and an inference is never stronger than its weakest premise.
  // `name` is a local bool in this function, so every class name below is qualified.
  {
    auto base = [](const std::string& id, ClaimClass k) {
      NormalizedClaim c; c.claim_id = id; c.subject = "house"; c.predicate = "has_part"; c.object = "door"; c.claim_class = k;
      c.source = "s"; c.source_url = "https://example.org/s"; c.source_version = "1"; c.source_hash = "h"; c.licence = "CC0";
      c.retrieved_utc = "2026-09-13T00:00:00Z"; c.source_capabilities = {SourceCapability::PartWhole, SourceCapability::Structural};
      c.confidence = 0.9; return c;
    };
    auto says = [](const NormalizedClaim& c, const char* w) { for (const auto& m : c.missing()) if (m.find(w) != std::string::npos) return true; return false; };

    const auto candidate = base("s/candidate", ClaimClass::CandidateComponent);
    h.check("R1_an_existential_claim_proposes_a_candidate_and_never_raises_a_requirement",
            candidate.valid() && candidate.proposesCandidate() && !candidate.raisesRequirement() && isExistential(ClaimClass::CandidateComponent));

    auto normative = base("s/normative", ClaimClass::NormativeRequirement);
    h.check("R2_a_normative_requirement_that_does_not_say_what_makes_it_normative_is_refused", !normative.valid() && says(normative, "makes it normative"));
    normative.basis = "NEXA provider policy: a usable multi-level structure requires a vertical-circulation solution";
    h.check("R2_with_its_basis_named_it_is_valid_and_may_raise_a_requirement", normative.valid() && normative.raisesRequirement());

    auto predicate = base("s/predicate", ClaimClass::PredicateDefinition);
    h.check("R3_a_predicate_definition_about_a_kind_of_thing_is_refused_as_evidence", !predicate.valid() && says(predicate, "evidence about a kind of thing"));
    predicate.subject = "*";
    h.check("R3_a_subjectless_predicate_definition_is_valid_and_proposes_nothing", predicate.valid() && !predicate.proposesCandidate() && !predicate.raisesRequirement());

    // the exact inference the owner's review of 2026-09-13 rejected, kept as a frozen negative test
    InferenceRecord inf;
    inf.premise_claim_ids = {"wikidata/Q12511/part-of/Q41176", "wikidata/Q3947/subclass-of/Q41176"};
    inf.premise_classes = {ClaimClass::CandidateComponent, ClaimClass::Taxonomy};
    inf.premise_licences = {"CC0 1.0", "CC0 1.0"};
    inf.rule = "stairs can be part of a building; a house is a building; therefore a multi-storey house requires a staircase";
    inf.conclusion = "every multi-storey dwelling requires a staircase";
    auto invalid = base("s/stairs-required", ClaimClass::DerivedInference); invalid.object = "staircase"; invalid.inference = inf;
    h.check("R4_an_inference_from_an_existential_premise_can_never_be_a_universal_requirement",
            inf.strength() == ClaimClass::CandidateComponent && !mayRaiseRequirement(ClaimClass::DerivedInference) && invalid.valid() && !invalid.raisesRequirement(),
            std::string("strength=") + nexa::knowledge::name(inf.strength()));

    InferenceRecord bare; bare.rule = "because";
    auto bareClaim = base("s/bare", ClaimClass::DerivedInference); bareClaim.inference = bare;
    bool noPremises = false, noConclusion = false;
    for (const auto& p : bare.problems()) { if (p.find("no premises") != std::string::npos) noPremises = true; if (p.find("no conclusion") != std::string::npos) noConclusion = true; }
    h.check("R4_an_inference_without_premises_or_a_conclusion_is_refused_and_both_are_named", !bareClaim.valid() && noPremises && noConclusion);
    auto stray = base("s/stray", ClaimClass::CandidateComponent); stray.inference = inf;
    h.check("R4_only_a_derived_inference_may_carry_an_inference_record", !stray.valid());
    auto half = base("s/half", ClaimClass::DerivedInference); half.inference = inf; half.inference->premise_licences.clear();
    h.check("R4_every_premise_must_carry_its_own_licence", !half.valid());
  }
  {
    // The licence belongs to the EVIDENCE ITEM, not to the page it sits on: a worked example or dataset published
    // alongside a permissively licensed vocabulary may carry its own, stricter licence. The mechanism is tested here;
    // whether any particular page does that is a question for the retrieval that reads it, and is never assumed.
    SourceDescriptor sd; sd.name = "bot"; sd.licence = "CC BY 1.0"; sd.url = "https://w3id.org/bot"; sd.version = "0.3.2"; sd.hash = "h"; sd.retrieved_utc = "2026-09-13T00:00:00Z";
    RawClaim def; def.source = "bot"; def.subject = "*"; def.predicate = "relation:has_sub_element"; def.object = "element"; def.claim_class = ClaimClass::PredicateDefinition;
    RawClaim example = def; example.subject = "a building in an example dataset"; example.claim_class = ClaimClass::ObservedAssertion;
    example.evidence_licence = "CC BY-SA 4.0, as that example states for itself";
    const auto c1 = normalize(def, sd), c2 = normalize(example, sd);
    h.check("R5_an_evidence_item_keeps_its_own_licence_and_never_inherits_the_pages",
            c1.licence == "CC BY 1.0" && c2.licence.find("CC BY-SA 4.0") != std::string::npos, c2.licence);
  }
  {
    // the real Wikidata pack, end to end: no expectation, candidates carried with their class
    RequestContext ctx; ctx.head = "house"; ctx.phrase = "small two-storey family house";
    const EvidenceBundle b = gatherEvidence(store, ctx);
    const auto cands = b.asCandidates();
    bool everyCandidateExistential = !cands.empty() && std::all_of(cands.begin(), cands.end(), [](const KnowledgeClaim& k) { return k.claim_class == "candidate_component"; });
    h.check("R6_the_wikidata_pack_raises_nothing_and_every_candidate_carries_its_class",
            b.externalComponents().empty() && b.externalRelations().empty() && everyCandidateExistential,
            b.toJson()["kept_by_class"].dump());
  }

  // ---- N7A.3: the BOT vocabulary. It is pinned by its own document, and it states no fact about any kind of thing.
  if (!botDir.empty()) {
    std::ifstream in(botDir + "/bot.ttl", std::ios::binary);
    std::stringstream ss; ss << in.rdbuf(); const std::string ttl = ss.str();
    adapters::BotOntologyAdapter bot("fnv1a64:test", "2026-09-13T13:19:41Z");
    std::vector<std::string> botProblems;
    const auto botRaw = bot.readTurtle(ttl, botProblems);
    h.check("B1_the_version_and_licence_are_read_out_of_the_document_itself",
            bot.declaredVersion() == "0.3.2" && bot.declaredLicence() == "https://creativecommons.org/licenses/by/1.0/",
            bot.declaredVersion() + " | " + bot.declaredLicence());

    bool everyClaimIsADefinition = !botRaw.empty(), hasSubElement = false, saysDeprecated = false, conflationRecorded = false, hostsElementIngested = false;
    for (const auto& r : botRaw) {
      if (r.claim_class != ClaimClass::PredicateDefinition || r.subject != "*") everyClaimIsADefinition = false;
      if (r.predicate == "relation:has_sub_element") { hasSubElement = true; for (const auto& k : r.known_limitations) if (k.find("subcomposition") != std::string::npos) conflationRecorded = true; }
      if (r.predicate == "relation:hosts_element") hostsElementIngested = true;
    }
    for (const auto& p : botProblems) if (p.find("hostsElement") != std::string::npos && p.find("deprecated") != std::string::npos) saysDeprecated = true;
    h.check("B1_every_bot_claim_is_a_subjectless_predicate_definition", everyClaimIsADefinition, std::to_string(botRaw.size()) + " definitions");
    h.check("B2_the_stable_hosting_term_is_read_and_its_conflation_with_subcomposition_is_carried", hasSubElement && conflationRecorded);
    h.check("B2_the_deprecated_term_is_refused_by_name_and_never_ingested", saysDeprecated && !hostsElementIngested,
            botProblems.empty() ? "" : botProblems.front());

    // a pack built from it proposes nothing and requires nothing - it is vocabulary with a citation
    const auto bd = bot.descriptor();
    KnowledgePack botPack; botPack.pack_id = "bot-0.3.2"; botPack.version = "1"; botPack.built_utc = "2026-09-13T00:00:00Z"; botPack.sources = {bd};
    for (const auto& r : botRaw) botPack.claims.push_back(normalize(r, bd));
    const std::string botPath = scratch + "/bot-pack.json";
    { std::ofstream o(botPath, std::ios::binary | std::ios::trunc); o << botPack.toJson().dump(1); }
    LocalClaimStore botStore(botPath);
    RequestContext ctx; ctx.head = "house"; ctx.phrase = "small two-storey family house";
    const EvidenceBundle b = gatherEvidence(botStore, ctx);
    h.check("B3_a_bot_pack_loads_and_carries_its_licence_and_version",
            botStore.available() && botStore.claimCount() == botPack.claims.size() && !botStore.sources().empty()
            && botStore.sources()[0].licence == "https://creativecommons.org/licenses/by/1.0/" && botStore.sources()[0].version == "0.3.2",
            botStore.problems().empty() ? "" : botStore.problems().front());
    h.check("B3_it_proposes_nothing_about_a_house_and_requires_nothing",
            b.externalComponents().empty() && b.externalRelations().empty() && b.candidateComponents().empty() && b.asCandidates().empty());

    // and the guard that made this safe: a definition given a subject is refused at load
    { Json j = botPack.toJson();
      for (auto& c : j["claims"]) c["subject"] = "house";
      const KnowledgePack tampered = KnowledgePack::fromJson(j);
      bool refusedForSubject = false; for (const auto& p : tampered.problems) if (p.find("evidence about a kind of thing") != std::string::npos) refusedForSubject = true;
      h.check("B4_bot_vocabulary_given_a_subject_is_refused_at_load_and_cannot_become_dwelling_evidence",
              tampered.claims.empty() && refusedForSubject, tampered.problems.empty() ? "" : tampered.problems.front()); }
  }

  // ---- N7A.3: the pack NEXA actually ships. It must answer a request for a "home", propose parts, and raise NOTHING.
  if (!shippedPack.empty()) {
    LocalClaimStore shipped(shippedPack);
    // sources() builds and RETURNS A NEW VECTOR. Taking pointers into that temporary left them dangling the moment the
    // loop ended, and this check then passed or failed depending on what reused the freed memory - it failed about one
    // run in three. The descriptors are copied instead. (Found 2026-09-18 by running the suite six times.)
    SourceDescriptor wd, bd;
    bool haveWikidata = false, haveBot = false;
    for (const auto& s : shipped.sources()) {
      if (s.name == "wikidata") { wd = s; haveWikidata = true; }
      if (s.name == "bot") { bd = s; haveBot = true; }
    }
    h.check("P1_the_shipped_pack_loads_with_both_sources_pinned_by_licence_version_and_hash",
            shipped.available() && haveWikidata && haveBot && wd.licence.find("CC0") != std::string::npos
            && bd.licence == "https://creativecommons.org/licenses/by/1.0/" && bd.version == "0.3.2" && !wd.hash.empty() && !bd.hash.empty(),
            shipped.describe() + (shipped.problems().empty() ? "" : " | " + shipped.problems().front()));

    RequestContext home; home.head = "home"; home.phrase = "small two-storey family home"; home.words = {"small", "two", "storey", "family", "home"}; home.numbers["storeys"] = 2;
    const EvidenceBundle hb = gatherEvidence(shipped, home);
    const auto hcands = hb.candidateComponents();
    h.check("P2_a_request_for_a_home_reaches_the_house_claims_through_a_recorded_alias",
            !hb.kept.empty() && has(hcands, "door") && has(hcands, "wall") && has(hcands, "window"),
            std::to_string(hb.kept.size()) + " kept");
    h.check("P2_and_it_still_raises_no_expectation_of_any_kind",
            hb.externalComponents().empty() && hb.externalRelations().empty(),
            "if this ever fails, a candidate has become a requirement and the gate can be passed by retrieval alone");

    // the unsourced alias must say, in the pack, that it is NEXA's own
    std::ifstream pin(shippedPack + "/wikidata-house-candidates.json");
    const KnowledgePack shippedWikidata = KnowledgePack::fromJson(Json::parse(pin), shippedPack);
    const std::string aliasSource = shippedWikidata.alias_sources.count("house") ? shippedWikidata.alias_sources.at("house") : "";
    std::vector<std::string> aliases;
    if (shippedWikidata.subject_aliases.count("house")) aliases = shippedWikidata.subject_aliases.at("house");
    h.check("P3_every_alias_is_present_and_the_unsourced_ones_are_declared_as_nexas_own",
            has(aliases, "home") && has(aliases, "accommodation") && has(aliases, "living house")
            && aliasSource.find("wikidata Q3947") != std::string::npos
            && aliasSource.find("NOT stated by any external source") != std::string::npos,
            aliasSource);

    // and a thing the pack knows nothing about is still answered honestly
    h.check("P4_a_thing_the_shipped_pack_knows_nothing_about_says_so",
            gatherEvidence(shipped, RequestContext{"engine", "engine", {}, {}}).unchecked_reason.find("knows nothing about 'engine'") != std::string::npos);
  }

  // ---- controls
  h.control("F_a_claim_without_its_contract_is_invalid", [] { NormalizedClaim c; c.subject = "house"; c.predicate = "has_part"; c.object = "door"; return !c.valid() && c.missing().size() >= 6; }());
  h.control("F_a_candidate_can_never_settle_a_completeness_gate", [] { NormalizedClaim c; c.claim_class = ClaimClass::CandidateComponent; return !c.raisesRequirement() && !mayRaiseRequirement(ClaimClass::Taxonomy) && !mayRaiseRequirement(ClaimClass::PredicateDefinition) && !mayRaiseRequirement(ClaimClass::ProviderDefault); }());
  h.control("F_the_null_source_is_not_configured_and_raises_nothing", [] { NullKnowledgeSource n; return !n.configured() && n.externalComponents().empty() && n.externalRelations().empty(); }());
  return h.finish(result);
}
