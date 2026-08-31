"""Detection-power tests for the PS3 universal core: round-trip, append-only
hash-chained history, fail-closed schema, the decision gate, the unconditional
release refusal, and the mechanical domain-erasure scan."""

from __future__ import annotations

import importlib.util
import re
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
SPEC = importlib.util.spec_from_file_location("core_v10", HERE / "core_v10.py")
CORE = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
SPEC.loader.exec_module(CORE)


def quantity(value, unit="m", status="DECLARED_BENCHMARK_ASSUMPTION", **extra):
    return {"value": value, "unit": unit, "status": status,
            "provenance": "test", **extra}


def build_log() -> "CORE.EventLog":
    log = CORE.EventLog()
    log.append({"record_id": "EXP-1", "kind": "HUMAN_EXPRESSION",
                "content": {"verbatim": "an incomplete wish"}})
    log.append({"record_id": "PUR-1", "kind": "INTERPRETED_PURPOSE",
                "content": {"interpretation": "a bounded reading",
                            "expression_record_id": "EXP-1"}})
    log.append({"record_id": "Q-1", "kind": "QUANTITY",
                "content": quantity(0.2)})
    log.append({"record_id": "Q-2", "kind": "QUANTITY",
                "content": quantity(0.4, status="DERIVED",
                                    formula_id="F-X", operand_ids=["Q-1"])})
    log.append({"record_id": "REL-1", "kind": "RELATIONSHIP",
                "content": {"from_record_id": "Q-2", "to_record_id": "Q-1",
                            "relation": "derived_from"}})
    log.append({"record_id": "PROP-1", "kind": "PROPOSAL",
                "content": {"state": "PROPOSED", "delta": "change Q-1"}})
    return log


class PS3CoreTests(unittest.TestCase):
    # --- round-trip and history ---

    def test_roundtrip_preserves_and_verifies(self) -> None:
        log = build_log()
        restored = CORE.roundtrip(log.events())
        self.assertEqual(len(log.events()), len(restored))

    def test_chain_tamper_is_detected(self) -> None:
        log = build_log()
        events = log.events()
        events[2]["record"]["content"]["value"] = 999.0
        with self.assertRaises(CORE.CoreError):
            CORE.EventLog.verify_serialized(events)

    def test_event_removal_is_detected(self) -> None:
        log = build_log()
        events = log.events()
        del events[1]
        with self.assertRaises(CORE.CoreError):
            CORE.EventLog.verify_serialized(events)

    def test_duplicate_record_id_is_refused(self) -> None:
        log = build_log()
        with self.assertRaises(CORE.CoreError):
            log.append({"record_id": "Q-1", "kind": "QUANTITY",
                        "content": quantity(1.0)})

    # --- fail-closed schema ---

    def test_unknown_kind_is_refused(self) -> None:
        log = CORE.EventLog()
        with self.assertRaises(CORE.CoreError):
            log.append({"record_id": "X", "kind": "VIBES", "content": {}})

    def test_derived_quantity_without_formula_is_refused(self) -> None:
        log = CORE.EventLog()
        with self.assertRaises(CORE.CoreError):
            log.append({"record_id": "Q-BAD", "kind": "QUANTITY",
                        "content": quantity(1.0, status="DERIVED")})

    def test_missing_quantity_with_value_is_refused(self) -> None:
        log = CORE.EventLog()
        with self.assertRaises(CORE.CoreError):
            log.append({"record_id": "Q-BAD", "kind": "QUANTITY",
                        "content": quantity(1.0, status="MISSING")})

    def test_possibility_without_derivation_basis_is_refused(self) -> None:
        log = CORE.EventLog()
        with self.assertRaises(CORE.CoreError):
            log.append({"record_id": "POS-BAD", "kind": "POSSIBILITY",
                        "content": {"statement": "an authored idea"}})

    def test_hold_without_reason_is_refused(self) -> None:
        log = CORE.EventLog()
        with self.assertRaises(CORE.CoreError):
            log.append({"record_id": "H-BAD", "kind": "HOLD", "content": {}})

    def test_purpose_must_cite_expression(self) -> None:
        log = CORE.EventLog()
        with self.assertRaises(CORE.CoreError):
            log.append({"record_id": "PUR-BAD", "kind": "INTERPRETED_PURPOSE",
                        "content": {"interpretation": "floating"}})

    # --- decision gate ---

    def test_acceptance_requires_recorded_accept_judgment(self) -> None:
        log = build_log()
        with self.assertRaises(CORE.CoreError):
            log.accept_proposal("PROP-1", "no-such-judgment")
        log.append({"record_id": "JUD-1", "kind": "HUMAN_JUDGMENT",
                    "content": {"verdict": "CORRECT",
                                "target_record_id": "PROP-1"}})
        with self.assertRaises(CORE.CoreError):
            log.accept_proposal("PROP-1", "JUD-1")  # CORRECT is not ACCEPT
        log.append({"record_id": "JUD-2", "kind": "HUMAN_JUDGMENT",
                    "content": {"verdict": "ACCEPT",
                                "target_record_id": "PROP-1"}})
        accepted = log.accept_proposal("PROP-1", "JUD-2")
        self.assertEqual("ACCEPTED", accepted["record"]["content"]["state"])
        # the original proposal event is untouched
        self.assertEqual("PROPOSED", log.find("PROP-1")["content"]["state"])
        log.verify_chain()

    def test_judgment_targeting_other_record_is_refused(self) -> None:
        log = build_log()
        log.append({"record_id": "JUD-X", "kind": "HUMAN_JUDGMENT",
                    "content": {"verdict": "ACCEPT",
                                "target_record_id": "Q-1"}})
        with self.assertRaises(CORE.CoreError):
            log.accept_proposal("PROP-1", "JUD-X")

    def test_release_is_refused_unconditionally(self) -> None:
        log = build_log()
        with self.assertRaises(CORE.CoreError):
            log.release("PROP-1")

    # --- domain erasure (mechanical) ---

    def test_core_is_domain_and_platform_erased(self) -> None:
        forbidden = re.compile(
            r"(?i)\b(stool|seat|base|column|floor|plywood|steel|friction|lean|"
            r"tip|tipping|unreal|chaos|mesh|render|herschel|spire|f-35|f35|"
            r"f135|cad)\b")
        text = (HERE / "core_v10.py").read_text(encoding="utf-8")
        match = forbidden.search(text)
        self.assertIsNone(match,
                          msg=f"domain word in core: {match and match.group(0)}")


if __name__ == "__main__":
    unittest.main()
