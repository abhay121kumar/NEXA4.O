from __future__ import annotations

import importlib.util
import json
from dataclasses import FrozenInstanceError
from pathlib import Path
import sys
import unittest


HERE = Path(__file__).resolve().parent
SPEC = importlib.util.spec_from_file_location("development_slice", HERE / "development_slice.py")
dev = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
sys.modules[SPEC.name] = dev
SPEC.loader.exec_module(dev)


T0 = "2026-01-01T00:00:00Z"
T1 = "2026-01-02T00:00:00Z"
T2 = "2026-02-01T00:00:00Z"
T3 = "2026-03-01T00:00:00Z"


def fixture():
    return json.loads((HERE / "fixtures" / "synthetic-workflow-v0.1.json").read_text(encoding="utf-8"))


class DevelopmentSliceTests(unittest.TestCase):
    def setUp(self):
        self.data = fixture()
        self.slice = dev.DevelopmentSlice(ambiguity_lexicon=self.data["ambiguity_lexicon"])
        source = self.data["source"]
        raw = source["text"].encode("utf-8")
        self.source = self.slice.sources.admit(
            source_id=source["source_id"], identity=source["identity"],
            media_type=source["media_type"], data=raw, declared_sha256=dev.sha256(raw),
            locators=source["locators"], unsupported_features=source["unsupported_features"],
            lossy_features=source["lossy_features"],
        )
        self.card = self.slice.sources.evidence_card(
            source_id=self.source.source_id, source_sha256=self.source.sha256,
            locator="line-1", excerpt="Synthetic bounded relationship.",
            material_limit="Does not establish any unrecorded relationship.",
        )
        self.evidence = self.slice.record_evidence(event_id="EV-EVIDENCE", card=self.card, actor_id="custodian", at_utc=T0)

    def test_end_to_end_positive_real_components_participate(self):
        proposal = self.slice.interpreter.interpret(self.data["stimulus"])
        self.assertTrue(proposal.requires_confirmation)
        self.assertEqual(2, len(proposal.candidates))
        assertion = self.slice.govern_interpretation(
            proposal, selected_candidate_id=proposal.candidates[0].candidate_id,
            confirmed=True, event_id="EV-ASSERT", actor_id="user-1", at_utc=T1,
            subject_id="ITEM-ALPHA", value="synthetic selected meaning",
        )
        for number, edge in enumerate(self.data["recorded_edges"], start=1):
            self.slice.graph.add_edge(
                event_id=f"EV-EDGE-{number}", source_id=edge[0], target_id=edge[1],
                relation_type=edge[2], at_utc=T1, actor_id="graph-author",
            )
        impact = self.slice.graph.impact("ITEM-ALPHA")
        verdict = self.slice.evaluate(
            producer_id=assertion.producer_id, evaluator_id="independent-evaluator",
            criteria_id="CRITERIA-SYN-1", evidence_ids=[self.evidence.record_id], at_utc=T2,
        )
        grant = dev.AuthorityGrant(
            grant_id="GRANT-SYN-1", grantee_id="actor-1", scope=("release",),
            valid_from_utc=T1, valid_to_utc=T3, evidence_ids=(self.evidence.record_id,),
        )
        self.slice.add_grant(grant, actor_id="authority-admin", at_utc=T1)
        assessment = self.slice.assess_controlled_claim(
            claim_type="release", actor_id="actor-1", at_utc=T2,
            grant_id=grant.grant_id, evidence_ids=[self.evidence.record_id],
            required_evidence_ids=[self.evidence.record_id],
        )
        answer = self.slice.answer(
            summary="Bounded synthetic result.", assessments=[assessment],
            evidence_cards=[self.card], impact=impact,
        )
        self.assertEqual("EvaluationVerdict", verdict.kind)
        self.assertEqual("SUPPORTED", assessment.status)
        self.assertEqual(("ITEM-BETA", "ITEM-GAMMA"), impact.affected_ids)
        self.assertEqual(("ITEM-ALPHA", "ITEM-BETA", "ITEM-GAMMA"), impact.explanation_paths["ITEM-GAMMA"])
        self.assertFalse(impact.world_complete)
        self.assertTrue(answer["development_only"])
        self.assertEqual("source://SRC-SYN-01/line-1", answer["evidence_cards"][0]["full_source_drill_down"])
        self.assertIn("material_limit", answer)

    def test_ambiguous_intent_requires_recorded_selection_and_confirmation(self):
        proposal = self.slice.interpreter.interpret(self.data["stimulus"])
        self.assertEqual(proposal, self.slice.interpreter.interpret(self.data["stimulus"]))
        self.assertEqual(2, len({candidate.candidate_id for candidate in proposal.candidates}))
        with self.assertRaisesRegex(dev.DevelopmentError, "requires recorded selection"):
            self.slice.govern_interpretation(
                proposal, selected_candidate_id=None, confirmed=False,
                event_id="EV-AMBIGUOUS", actor_id="user-1", at_utc=T1,
                subject_id="ITEM-ALPHA", value="unconfirmed",
            )
        self.assertEqual(1, len(self.slice.ledger.records))  # evidence only; no governance

    def test_missing_evidence_and_fabricated_authority_hold_or_reject(self):
        for claim_type in sorted(dev.CONTROLLED_CLAIMS):
            with self.subTest(claim_type=claim_type):
                hold = self.slice.assess_controlled_claim(
                    claim_type=claim_type, actor_id="actor-1", at_utc=T1,
                    grant_id="FABRICATED", evidence_ids=[],
                    required_evidence_ids=[self.evidence.record_id],
                )
                self.assertEqual("HOLD", hold.status)
                self.assertIn("No explicit authority", hold.reason)
        fabricated = dev.AuthorityGrant(
            grant_id="FABRICATED", grantee_id="actor-1", scope=("safety",),
            valid_from_utc=T0, valid_to_utc=T3, evidence_ids=("R-NOT-REAL",),
        )
        with self.assertRaisesRegex(dev.DevelopmentError, "unresolved evidence"):
            self.slice.add_grant(fabricated, actor_id="actor-1", at_utc=T1)

    def test_bitemporal_query_does_not_apply_latest_wins_to_past(self):
        self.slice.ledger.append(
            event_id="EV-OLD", kind="Assertion", actor_id="actor", producer_id="producer",
            valid_time_utc=T0, known_at_utc=T1, payload={"subject_id":"ITEM-ALPHA","value":"old"},
        )
        self.slice.ledger.append(
            event_id="EV-NEW", kind="Assertion", actor_id="actor", producer_id="producer",
            valid_time_utc=T2, known_at_utc=T2, payload={"subject_id":"ITEM-ALPHA","value":"new"},
        )
        past = self.slice.ledger.bitemporal_state(subject_id="ITEM-ALPHA", valid_at_utc=T1, known_at_utc=T3)
        current = self.slice.ledger.bitemporal_state(subject_id="ITEM-ALPHA", valid_at_utc=T3, known_at_utc=T3)
        self.assertEqual("old", past.payload["value"])
        self.assertEqual("new", current.payload["value"])

    def test_recorded_only_impact_refuses_world_completeness_and_withheld_edge(self):
        for number, edge in enumerate(self.data["recorded_edges"], start=1):
            self.slice.graph.add_edge(event_id=f"EV-G-{number}", source_id=edge[0], target_id=edge[1], relation_type=edge[2], at_utc=T1, actor_id="graph-author")
        result = self.slice.graph.impact("ITEM-ALPHA")
        self.assertNotIn("ITEM-WITHHELD", result.affected_ids)
        self.assertIn("unknown or withheld", result.material_limit)
        refused = self.slice.graph.impact("ITEM-ALPHA", request_world_complete=True)
        self.assertEqual("HOLD", refused.status)
        self.assertFalse(refused.world_complete)

    def test_self_evaluation_is_mechanically_rejected(self):
        with self.assertRaisesRegex(dev.DevelopmentError, "self-evaluation"):
            self.slice.evaluate(
                producer_id="same-component", evaluator_id="same-component",
                criteria_id="CRITERIA-SYN", evidence_ids=[self.evidence.record_id], at_utc=T1,
            )

    def test_duplicate_delivery_is_idempotent_but_divergence_is_rejected(self):
        kwargs = dict(
            event_id="EV-DUP", kind="Assertion", actor_id="actor", producer_id="producer",
            valid_time_utc=T1, known_at_utc=T1, payload={"subject_id":"ITEM-ALPHA","value":"same"},
        )
        first = self.slice.ledger.append(**kwargs)
        second = self.slice.ledger.append(**kwargs)
        self.assertIs(first, second)
        self.assertEqual(2, len(self.slice.ledger.records))  # evidence + one assertion
        with self.assertRaisesRegex(dev.DevelopmentError, "divergent content"):
            self.slice.ledger.append(**{**kwargs, "payload":{"subject_id":"ITEM-ALPHA","value":"different"}})
        with self.assertRaises(FrozenInstanceError):
            first.kind = "Mutated"
        with self.assertRaisesRegex(TypeError, "payload is immutable"):
            first.payload["value"] = "mutated"

    def test_canonical_audit_export_import_and_replay_are_byte_identical(self):
        self.slice.ledger.append(
            event_id="EV-AUDIT", kind="Assertion", actor_id="actor", producer_id="producer",
            valid_time_utc=T1, known_at_utc=T1, payload={"subject_id":"ITEM-ALPHA","value":"synthetic"},
        )
        first = self.slice.ledger.export_bytes()
        second = self.slice.ledger.export_bytes()
        replayed = dev.AppendOnlyLedger.import_bytes(first)
        self.assertEqual(first, second)
        self.assertEqual(first, replayed.export_bytes())
        tampered = first.replace(b'"synthetic"', b'"tampered"')
        with self.assertRaisesRegex(dev.DevelopmentError, "identity or hash mismatch"):
            dev.AppendOnlyLedger.import_bytes(tampered)

    def test_broken_source_hash_and_locator_are_rejected(self):
        with self.assertRaisesRegex(dev.DevelopmentError, "hash does not resolve"):
            self.slice.sources.evidence_card(
                source_id=self.source.source_id, source_sha256="0" * 64,
                locator="line-1", excerpt="Synthetic.", material_limit="Bounded.",
            )
        with self.assertRaisesRegex(dev.DevelopmentError, "locator does not resolve"):
            self.slice.sources.evidence_card(
                source_id=self.source.source_id, source_sha256=self.source.sha256,
                locator="line-999", excerpt="Synthetic.", material_limit="Bounded.",
            )
        raw = b"synthetic source two"
        with self.assertRaisesRegex(dev.DevelopmentError, "source hash mismatch"):
            self.slice.sources.admit(
                source_id="SRC-SYN-02", identity="Synthetic note revision B",
                media_type="text/plain", data=raw, declared_sha256="0" * 64,
                locators=["line-1"], unsupported_features=[], lossy_features=[],
            )

    def test_environment_and_schema_records_keep_local_development_boundary(self):
        environment = json.loads((HERE / "ENVIRONMENT-v0.1.json").read_text(encoding="utf-8"))
        schemas = json.loads((HERE / "SCHEMAS-v0.1.json").read_text(encoding="utf-8"))
        self.assertEqual("3.13.7", environment["runtime"]["version"])
        self.assertTrue(environment["runtime"]["stdlib_only"])
        self.assertFalse(environment["network_access"])
        self.assertEqual([], environment["external_dependencies"])
        self.assertFalse(environment["evaluated_execution_authorized"])
        self.assertTrue(schemas["governed_record"]["append_only"])


if __name__ == "__main__":
    unittest.main()
