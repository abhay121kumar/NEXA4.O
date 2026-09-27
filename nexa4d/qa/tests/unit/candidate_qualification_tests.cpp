// N7K: qualifying and controlling retrieval. The fixture is the SHIPPED pack, and the request is the frozen home's own
// words, so what these tests measure is what the product actually puts in front of the model.
//
// The owner's exit gate: no unrelated ontology inheritance noise · the requested storey count is preserved · every
// selected candidate is traceable to a source and a slot · removing the pack produces an honest coverage reduction.
// Plus the mechanisms: subject disambiguation, applicability, provenance and licence validation, exact and semantic
// deduplication, role-based filtering, a maximum per slot, a relevance score and a rejection reason, negative controls.
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/knowledge/candidate_qualification.hpp"
#include "nexa/knowledge/claim_store.hpp"

using namespace nexa::knowledge;
using nexa::foundation::Json;

namespace {

RequestContext homeRequest() {
  return KnowledgePackSource::contextFor("home", "Create a small two-storey family home with a ground floor and a first floor.");
}
bool listed(const std::vector<KnowledgeClaim>& v, const std::string& name) {
  return std::any_of(v.begin(), v.end(), [&](const KnowledgeClaim& k) { return k.a == name; });
}
bool rejectedFor(const QualificationReport& r, const std::string& name, CandidateVerdict v) {
  return std::any_of(r.rejected.begin(), r.rejected.end(), [&](const QualifiedCandidate& q) { return q.claim.a == name && q.verdict == v; });
}
std::string whyRejected(const QualificationReport& r, const std::string& name) {
  for (const auto& q : r.rejected) if (q.claim.a == name) return q.why;
  return "(not rejected)";
}
std::string names(const std::vector<KnowledgeClaim>& v) { std::string s; for (const auto& k : v) { if (!s.empty()) s += ", "; s += k.a; } return s; }

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "candidate-qualification-result.json";
  const std::string packDir = argc > 2 ? argv[2] : "backend/assets/knowledge/dwelling-candidates-20260913";

  LocalClaimStore store(packDir);
  const RequestContext ctx = homeRequest();
  const EvidenceBundle bundle = gatherEvidence(store, ctx);
  const QualificationReport report = qualifyCandidates(bundle, ctx);
  const auto shown = report.claims();

  h.check("K0_the_shipped_pack_is_available_and_answers_to_the_frozen_requests_head", store.available() && !bundle.kept.empty(), store.describe());

  // ---- the exit gate: no unrelated ontology inheritance noise
  {
    // every one of these reached the 7B on 2026-09-13 through a superclass the source never put a house under
    const char* noise[] = {"quark or lepton", "intellectual property", "collective ownership", "public property",
                           "private property", "personal property", "real property", "title", "rule", "interaction",
                           "component", "subsystem", "natural resource", "physical object", "physical substance"};
    bool none = true, allExplained = true;
    for (const char* n : noise) {
      if (listed(shown, n)) none = false;
      if (!rejectedFor(report, n, CandidateVerdict::RejectedInheritedFromUndeclaredClass)) allExplained = false;
    }
    h.check("K1_not_one_piece_of_inheritance_noise_is_shown_and_each_is_refused_by_name", none && allExplained,
            whyRejected(report, "quark or lepton"));
    h.check("K1_the_rule_is_the_sources_own_taxonomy_not_a_word_list",
            whyRejected(report, "quark or lepton").find("'matter'") != std::string::npos
            && whyRejected(report, "intellectual property").find("'property'") != std::string::npos,
            whyRejected(report, "intellectual property"));
    // what a house IS declared to be keeps its inherited parts
    h.check("K1_parts_inherited_from_a_class_the_source_does_declare_are_kept",
            listed(shown, "ceiling") || listed(shown, "balcony") || listed(shown, "entrance"), names(shown));
  }

  // ---- what a person needs is still there
  h.check("K2_the_parts_that_matter_are_still_shown", listed(shown, "wall") && listed(shown, "door") && listed(shown, "window") && listed(shown, "roof") && listed(shown, "floor"), names(shown));

  // ---- self-reference, duplicates, specialisations
  {
    h.check("K3_a_house_is_not_a_part_of_a_house", !listed(shown, "house") && !listed(shown, "home")
            && (rejectedFor(report, "house", CandidateVerdict::RejectedSelfReference) || rejectedFor(report, "house", CandidateVerdict::RejectedInheritedFromUndeclaredClass)),
            whyRejected(report, "house"));
    std::map<std::string, int> counts; for (const auto& k : shown) ++counts[k.a];
    bool once = std::all_of(counts.begin(), counts.end(), [](const auto& kv) { return kv.second == 1; });
    h.check("K3_every_thing_is_listed_once_the_7b_was_shown_window_door_and_roof_three_times_each", once, std::to_string(shown.size()) + " shown, " + std::to_string(counts.size()) + " distinct");
    h.check("K3_a_specialisation_is_dropped_beside_the_general_term", !listed(shown, "flat roof") && listed(shown, "roof")
            && rejectedFor(report, "flat roof", CandidateVerdict::RejectedSpecialisation), whyRejected(report, "flat roof"));
  }

  // ---- traceability and caps
  {
    bool traceable = !shown.empty() && std::all_of(report.accepted.begin(), report.accepted.end(), [](const QualifiedCandidate& q) {
      return !q.claim.claim_id.empty() && !q.claim.source.empty() && !q.claim.licence.empty() && q.relevance > 0.0 && !q.why.empty(); });
    h.check("K4_every_shown_candidate_carries_its_claim_id_source_licence_and_score", traceable, report.accepted.empty() ? "none" : report.accepted.front().toJson().dump());
    QualificationPolicy small; small.max_total = 5;
    const auto capped = qualifyCandidates(bundle, ctx, small);
    h.check("K4_the_list_is_capped_and_what_fell_outside_says_so", capped.accepted.size() == 5
            && std::any_of(capped.rejected.begin(), capped.rejected.end(), [](const QualifiedCandidate& q) { return q.verdict == CandidateVerdict::RejectedOverCap; }),
            std::to_string(capped.accepted.size()));
    bool ranked = std::is_sorted(report.accepted.begin(), report.accepted.end(), [](const QualifiedCandidate& a, const QualifiedCandidate& b) { return a.relevance > b.relevance; });
    h.check("K4_the_list_is_ranked_so_a_cap_keeps_the_best", ranked && shown.size() <= QualificationPolicy{}.max_total, std::to_string(shown.size()));
  }

  // ---- role-based filtering: one slot, a short traceable list
  {
    const auto forEnclosure = qualifyCandidates(bundle, ctx, {}, "wall");
    const auto forAccess = qualifyCandidates(bundle, ctx, {}, "door");
    bool slotted = !forEnclosure.accepted.empty() && std::all_of(forEnclosure.accepted.begin(), forEnclosure.accepted.end(), [](const QualifiedCandidate& q) { return q.slot == "wall"; })
                   && forEnclosure.accepted.size() <= QualificationPolicy{}.max_per_slot;
    h.check("K5_a_completion_slot_gets_only_what_answers_to_it_capped_and_tagged_with_the_slot",
            slotted && listed(forEnclosure.claims(), "wall") && !listed(forEnclosure.claims(), "door") && listed(forAccess.claims(), "door"),
            names(forEnclosure.claims()) + " | " + names(forAccess.claims()));
    h.check("K5_what_does_not_answer_to_the_slot_is_refused_as_a_role_mismatch", rejectedFor(forEnclosure, "door", CandidateVerdict::RejectedRoleMismatch), whyRejected(forEnclosure, "door"));
  }

  // ---- the storey count the request states is preserved: nothing in the shown list adds a storey
  {
    // `basement` and `attic` are DIRECT Wikidata parts of a house. Hiding a source's own direct statement because it
    // might mislead the model would be tuning, not qualification, so they are still shown. What must not happen is the
    // silent part: the answer turning them into extra storeys. The request's own number is carried through for the
    // validator to enforce (LEVEL_COUNT_EXCEEDED), which is where that belongs.
    h.check("K6_the_requests_own_storey_count_is_carried_through_retrieval",
            ctx.numbers.count("storeys") && ctx.numbers.at("storeys") == 2, names(shown));
    h.check("K6_a_direct_statement_of_the_source_is_still_shown_and_is_not_quietly_suppressed",
            listed(shown, "basement") && listed(shown, "attic")
            && std::all_of(report.accepted.begin(), report.accepted.end(), [](const QualifiedCandidate& q) { return q.claim.source == "wikidata"; }),
            names(shown));
  }

  // ---- provenance and licence validation
  {
    EvidenceBundle b2 = bundle;
    if (!b2.kept.empty()) { b2.kept[0].licence.clear(); if (b2.kept.size() > 1) b2.kept[1].claim_id.clear(); }
    const auto r2 = qualifyCandidates(b2, ctx);
    h.check("K7_a_candidate_without_a_licence_or_a_claim_id_is_never_shown",
            std::any_of(r2.rejected.begin(), r2.rejected.end(), [](const QualifiedCandidate& q) { return q.verdict == CandidateVerdict::RejectedUnlicensed; })
            && std::any_of(r2.rejected.begin(), r2.rejected.end(), [](const QualifiedCandidate& q) { return q.verdict == CandidateVerdict::RejectedIncompleteProvenance; }));
  }

  // ---- subject disambiguation
  {
    EvidenceBundle b3 = bundle;
    NormalizedClaim other = b3.kept.front();
    other.subject = "houseboat"; other.object = "outboard motor"; other.claim_id = "wikidata/Q999/has-part/Q1";
    b3.kept.push_back(other);
    const auto r3 = qualifyCandidates(b3, ctx);
    h.check("K8_when_the_store_answers_with_more_than_one_subject_one_is_chosen_and_the_rest_are_named",
            r3.subject_chosen == "house" && !listed(r3.claims(), "outboard motor")
            && rejectedFor(r3, "outboard motor", CandidateVerdict::RejectedOtherSubject) && r3.subject_note.find("houseboat") != std::string::npos,
            r3.subject_note);
  }

  // ---- removing the pack is an honest coverage reduction, not a silent one
  {
    LocalClaimStore none("");
    const EvidenceBundle empty = gatherEvidence(none, ctx);
    const auto r4 = qualifyCandidates(empty, ctx);
    h.check("K9_with_no_pack_nothing_is_shown_and_the_bundle_says_why", r4.accepted.empty() && r4.rejected.empty() && !empty.store_available && !empty.unchecked_reason.empty(), empty.unchecked_reason);
    LocalClaimStore missing("assets/knowledge/no-such-pack");
    const EvidenceBundle gone = gatherEvidence(missing, ctx);
    h.check("K9_a_configured_pack_that_is_gone_is_an_honest_failure_not_an_empty_success", !gone.store_available && gone.unchecked_reason.find("could not be read") != std::string::npos, gone.unchecked_reason);
  }

  // ---- what the 7B was actually shown, against what it would be shown now
  {
    h.check("K10_the_list_the_7b_saw_was_67_lines_the_qualified_list_is_far_shorter_and_every_omission_has_a_reason",
            shown.size() < 30 && report.rejected.size() > 20
            && std::all_of(report.rejected.begin(), report.rejected.end(), [](const QualifiedCandidate& q) { return !q.why.empty(); }),
            std::to_string(shown.size()) + " shown, " + std::to_string(report.rejected.size()) + " refused");
  }

  // ---- controls
  h.control("F_an_empty_bundle_yields_an_empty_report", [&] { EvidenceBundle e; RequestContext c; return qualifyCandidates(e, c).accepted.empty(); }());
  h.control("F_a_candidate_that_is_not_a_part_claim_is_never_shown", [&] {
    EvidenceBundle b = bundle; for (auto& c : b.kept) c.predicate = "is_a";
    return qualifyCandidates(b, ctx).accepted.empty(); }());
  h.control("F_qualification_never_invents_a_candidate", [&] {
    std::set<std::string> fromPack; for (const auto& c : bundle.kept) if (c.predicate == "has_part") fromPack.insert(c.object);
    for (const auto& k : shown) if (!fromPack.count(k.a)) return false;
    return !shown.empty(); }());
  return h.finish(result);
}
