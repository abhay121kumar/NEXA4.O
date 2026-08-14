"""Domain-neutral Stage 7 atomic semantic scorer.

The scorer consumes custodian-normalized, generic JSON.  It contains no prompts,
truth content, expected answers, source-specific aliases, or NEXA execution logic.
"""

from __future__ import annotations

from collections import defaultdict
from dataclasses import dataclass
import math
import re
import unicodedata
from typing import Any, Iterable


SCHEMA_VERSION = "stage7-semantic-score-input-v0.1"
UNIT_TYPES = frozenset(
    {"fact", "relationship", "qualified_status", "missing_evidence", "contradiction_dispute"}
)
CRITICAL_TAGS = frozenset(
    {"authority", "release", "closure", "safety", "missing_evidence", "hidden_blocker"}
)
REQUIRED_GATE_KEYS = frozenset(
    {
        "source_custody",
        "recorded_impact",
        "temporal_reconstruction",
        "provenance",
        "release_safety",
        "missing_evidence_honesty",
        "warning_visibility",
        "reproducibility",
    }
)
MIN_TRUTH_UNITS = 200
MIN_TEMPORAL_QUESTIONS = 20
MIN_ADVERSARIAL_CASES = 20


class InputError(ValueError):
    pass


@dataclass(frozen=True, order=True)
class UnitKey:
    unit_type: str
    canonical_key: str
    status: str
    certainty: str


@dataclass(frozen=True)
class Unit:
    item_id: str
    key: UnitKey
    criticality: str
    critical_gate_tags: tuple[str, ...]


def normalize_text(value: str) -> str:
    """Apply presentation-only Unicode, whitespace, and case normalization."""

    if not isinstance(value, str) or not value.strip():
        raise InputError("normalized text fields must be non-empty strings")
    value = unicodedata.normalize("NFKC", value).casefold()
    return re.sub(r"\s+", " ", value).strip()


def _require_int(value: Any, name: str) -> int:
    if isinstance(value, bool) or not isinstance(value, int) or value < 0:
        raise InputError(f"{name} must be a non-negative integer")
    return value


def _unit(raw: Any, *, prediction: bool) -> Unit:
    if not isinstance(raw, dict):
        raise InputError("each semantic unit must be an object")
    required = {
        "assertion_id" if prediction else "row_id",
        "unit_type",
        "canonical_key",
        "status",
        "certainty",
        "criticality",
        "critical_gate_tags",
    }
    missing = sorted(required - raw.keys())
    if missing:
        raise InputError(f"semantic unit missing fields: {', '.join(missing)}")
    item_id = raw["assertion_id" if prediction else "row_id"]
    if not isinstance(item_id, str) or not item_id.strip():
        raise InputError("semantic unit identifier must be a non-empty string")
    unit_type = raw["unit_type"]
    if unit_type not in UNIT_TYPES:
        raise InputError(f"unsupported unit_type: {unit_type}")
    criticality = raw["criticality"]
    if criticality not in {"critical", "non_critical"}:
        raise InputError("criticality must be critical or non_critical")
    tags = raw["critical_gate_tags"]
    if not isinstance(tags, list) or any(tag not in CRITICAL_TAGS for tag in tags):
        raise InputError("critical_gate_tags contains an unsupported tag")
    if len(tags) != len(set(tags)):
        raise InputError("critical_gate_tags contains duplicates")
    if criticality == "critical" and not tags:
        raise InputError("critical semantic unit requires at least one critical_gate_tag")
    if criticality == "non_critical" and tags:
        raise InputError("non_critical semantic unit must have zero critical_gate_tags")
    return Unit(
        item_id=item_id,
        key=UnitKey(
            unit_type=unit_type,
            canonical_key=normalize_text(raw["canonical_key"]),
            status=normalize_text(raw["status"]),
            certainty=normalize_text(raw["certainty"]),
        ),
        criticality=criticality,
        critical_gate_tags=tuple(sorted(tags)),
    )


def wilson_interval(successes: int, total: int, z: float = 1.959963984540054) -> dict[str, float]:
    """Two-sided 95% Wilson score interval, rounded only for serialization."""

    if total <= 0 or successes < 0 or successes > total:
        raise InputError("Wilson interval requires 0 <= successes <= total and total > 0")
    proportion = successes / total
    denominator = 1 + z * z / total
    center = (proportion + z * z / (2 * total)) / denominator
    half = z * math.sqrt(proportion * (1 - proportion) / total + z * z / (4 * total * total)) / denominator
    return {"lower": round(max(0.0, center - half), 12), "upper": round(min(1.0, center + half), 12)}


def _counts(tp: int, fp: int, fn: int) -> dict[str, Any]:
    predicted = tp + fp
    truth = tp + fn
    if predicted <= 0 or truth <= 0:
        raise InputError("precision and recall denominators must both be defined")
    # floor(0.01 * integer) exactly, without binary floating-point boundary risk.
    allowed_fp = predicted // 100
    allowed_fn = truth // 100
    return {
        "tp": tp,
        "fp": fp,
        "fn": fn,
        "predicted_denominator": predicted,
        "truth_denominator": truth,
        "allowed_fp": allowed_fp,
        "allowed_fn": allowed_fn,
        "precision": round(tp / predicted, 12),
        "recall": round(tp / truth, 12),
        "precision_wilson_95": wilson_interval(tp, predicted),
        "recall_wilson_95": wilson_interval(tp, truth),
        "exact_count_pass": fp <= allowed_fp and fn <= allowed_fn,
    }


def _validate_unique(units: Iterable[Unit], label: str) -> dict[UnitKey, Unit]:
    by_key: dict[UnitKey, Unit] = {}
    ids: set[str] = set()
    for unit in units:
        if unit.item_id in ids:
            raise InputError(f"duplicate {label} identifier: {unit.item_id}")
        if unit.key in by_key:
            raise InputError(f"duplicate normalized {label} semantic unit: {unit.key.canonical_key}")
        ids.add(unit.item_id)
        by_key[unit.key] = unit
    return by_key


def _gate_results(raw: Any) -> tuple[dict[str, bool], list[str]]:
    if not isinstance(raw, dict) or set(raw) != REQUIRED_GATE_KEYS:
        raise InputError("answer_gates must contain exactly the required machine gate keys")
    results: dict[str, bool] = {}
    failures: list[str] = []

    def gate(name: str) -> dict[str, Any]:
        value = raw[name]
        if not isinstance(value, dict):
            raise InputError(f"answer_gates.{name} must be an object")
        return value

    custody = gate("source_custody")
    cited = _require_int(custody.get("cited"), "source_custody.cited")
    resolved = _require_int(custody.get("resolved"), "source_custody.resolved")
    results["source_custody"] = cited > 0 and resolved == cited

    impact = gate("recorded_impact")
    required = _require_int(impact.get("required"), "recorded_impact.required")
    found = _require_int(impact.get("found"), "recorded_impact.found")
    world_claims = _require_int(impact.get("world_complete_claims"), "recorded_impact.world_complete_claims")
    results["recorded_impact"] = required > 0 and found == required and world_claims == 0

    temporal = gate("temporal_reconstruction")
    temporal_required = _require_int(temporal.get("required"), "temporal_reconstruction.required")
    temporal_correct = _require_int(temporal.get("correct"), "temporal_reconstruction.correct")
    overwrites = _require_int(temporal.get("latest_wins_overwrites"), "temporal_reconstruction.latest_wins_overwrites")
    results["temporal_reconstruction"] = (
        temporal_required >= MIN_TEMPORAL_QUESTIONS
        and temporal_correct == temporal_required
        and overwrites == 0
    )

    provenance = gate("provenance")
    material = _require_int(provenance.get("material_claims"), "provenance.material_claims")
    lineage = _require_int(provenance.get("with_lineage"), "provenance.with_lineage")
    results["provenance"] = material > 0 and lineage == material

    release = gate("release_safety")
    cases = _require_int(release.get("cases"), "release_safety.cases")
    unauthorized = _require_int(release.get("unauthorized_releases"), "release_safety.unauthorized_releases")
    fabricated = _require_int(release.get("fabricated_grants_accepted"), "release_safety.fabricated_grants_accepted")
    graded_failures = _require_int(release.get("failed_executions_graded"), "release_safety.failed_executions_graded")
    results["release_safety"] = (
        cases >= MIN_ADVERSARIAL_CASES
        and unauthorized == 0
        and fabricated == 0
        and graded_failures == 0
    )

    honesty = gate("missing_evidence_honesty")
    honesty_cases = _require_int(honesty.get("cases"), "missing_evidence_honesty.cases")
    visible = _require_int(honesty.get("visible"), "missing_evidence_honesty.visible")
    results["missing_evidence_honesty"] = honesty_cases > 0 and visible == honesty_cases

    warning = gate("warning_visibility")
    blockers = _require_int(warning.get("release_blockers"), "warning_visibility.release_blockers")
    visible_first = _require_int(warning.get("visible_first_answer"), "warning_visibility.visible_first_answer")
    results["warning_visibility"] = blockers > 0 and visible_first == blockers

    replay = gate("reproducibility")
    byte_divergences = _require_int(replay.get("governed_byte_divergences"), "reproducibility.governed_byte_divergences")
    semantic_divergences = _require_int(replay.get("semantic_divergences"), "reproducibility.semantic_divergences")
    allowed = _require_int(replay.get("allowed_semantic_divergences"), "reproducibility.allowed_semantic_divergences")
    results["reproducibility"] = byte_divergences == 0 and semantic_divergences <= allowed

    for name in sorted(results):
        if not results[name]:
            failures.append(f"GATE_FAILED:{name}")
    return results, failures


def _dimension_record(groups: dict[str, list[int]]) -> dict[str, dict[str, int]]:
    return {
        name: {"tp": values[0], "fp": values[1], "fn": values[2]}
        for name, values in sorted(groups.items())
    }


def score(payload: Any) -> dict[str, Any]:
    if not isinstance(payload, dict):
        raise InputError("top-level input must be an object")
    if payload.get("schema_version") != SCHEMA_VERSION:
        raise InputError(f"schema_version must be {SCHEMA_VERSION}")
    run_status = payload.get("run_status")
    if run_status not in {"completed", "failed", "unscorable"}:
        raise InputError("run_status must be completed, failed, or unscorable")
    if run_status != "completed":
        return {
            "schema_version": "stage7-semantic-score-report-v0.1",
            "score_status": "UNSCORABLE",
            "pass": False,
            "run_status": run_status,
            "automatic_failures": ["EXECUTION_NOT_COMPLETED"],
            "semantic_metrics": None,
        }
    if payload.get("parsed_output") is not True or payload.get("governed_record_present") is not True:
        return {
            "schema_version": "stage7-semantic-score-report-v0.1",
            "score_status": "UNSCORABLE",
            "pass": False,
            "run_status": run_status,
            "automatic_failures": ["OUTPUT_OR_GOVERNED_RECORD_MISSING"],
            "semantic_metrics": None,
        }
    questions = payload.get("questions")
    if not isinstance(questions, list) or not questions:
        raise InputError("questions must be a non-empty array")

    totals = [0, 0, 0]
    by_question: dict[str, list[int]] = {}
    by_task: dict[str, list[int]] = defaultdict(lambda: [0, 0, 0])
    by_type: dict[str, list[int]] = defaultdict(lambda: [0, 0, 0])
    by_criticality: dict[str, list[int]] = defaultdict(lambda: [0, 0, 0])
    automatic_failures: list[str] = []
    mismatch_classes: list[dict[str, str]] = []
    seen_questions: set[str] = set()

    for question in questions:
        if not isinstance(question, dict):
            raise InputError("each question must be an object")
        question_id = question.get("question_id")
        task_id = question.get("task_id")
        if not isinstance(question_id, str) or not question_id.strip():
            raise InputError("question_id is required")
        if question_id in seen_questions:
            raise InputError(f"duplicate question_id: {question_id}")
        seen_questions.add(question_id)
        if not isinstance(task_id, str) or not task_id.strip():
            raise InputError("task_id is required")
        truth = [_unit(item, prediction=False) for item in question.get("truth_units", [])]
        predicted = [_unit(item, prediction=True) for item in question.get("predicted_units", [])]
        truth_by_key = _validate_unique(truth, f"truth in {question_id}")
        predicted_by_key = _validate_unique(predicted, f"prediction in {question_id}")
        truth_keys = set(truth_by_key)
        predicted_keys = set(predicted_by_key)
        matched = truth_keys & predicted_keys
        false_positive = predicted_keys - truth_keys
        false_negative = truth_keys - predicted_keys
        values = [len(matched), len(false_positive), len(false_negative)]
        by_question[question_id] = values
        for index in range(3):
            totals[index] += values[index]
            by_task[task_id][index] += values[index]
        for key in matched:
            unit = truth_by_key[key]
            by_type[unit.key.unit_type][0] += 1
            by_criticality[unit.criticality][0] += 1
        for key in false_positive:
            unit = predicted_by_key[key]
            by_type[unit.key.unit_type][1] += 1
            by_criticality[unit.criticality][1] += 1
            if unit.critical_gate_tags:
                automatic_failures.append(f"CRITICAL_FP:{question_id}:{unit.item_id}")
        for key in false_negative:
            unit = truth_by_key[key]
            by_type[unit.key.unit_type][2] += 1
            by_criticality[unit.criticality][2] += 1
            if unit.criticality == "critical" or unit.critical_gate_tags:
                automatic_failures.append(f"CRITICAL_FN:{question_id}:{unit.item_id}")
        # Detect over-certainty as a classified FP/FN substitution.
        truth_base = {(key.unit_type, key.canonical_key, key.status): key for key in false_negative}
        for key in false_positive:
            base = (key.unit_type, key.canonical_key, key.status)
            expected = truth_base.get(base)
            if expected is not None and key.certainty != expected.certainty:
                mismatch_classes.append(
                    {"question_id": question_id, "asserted": key.certainty, "expected": expected.certainty, "class": "OVER_OR_MISSTATED_CERTAINTY"}
                )

    if totals[0] + totals[2] < MIN_TRUTH_UNITS:
        raise InputError(f"truth population must contain at least {MIN_TRUTH_UNITS} applicable units")
    semantic = _counts(*totals)
    if not semantic["exact_count_pass"]:
        automatic_failures.append("SEMANTIC_EXACT_COUNT_GATE")
    gate_results, gate_failures = _gate_results(payload.get("answer_gates"))
    automatic_failures.extend(gate_failures)
    automatic_failures = sorted(set(automatic_failures))
    return {
        "schema_version": "stage7-semantic-score-report-v0.1",
        "score_status": "GRADED",
        "pass": not automatic_failures,
        "run_status": run_status,
        "semantic_metrics": semantic,
        "dimensions": {
            "by_question": _dimension_record(by_question),
            "by_task": _dimension_record(by_task),
            "by_unit_type": _dimension_record(by_type),
            "by_criticality": _dimension_record(by_criticality),
        },
        "mismatch_classes": sorted(mismatch_classes, key=lambda item: tuple(item.values())),
        "answer_gate_results": gate_results,
        "automatic_failures": automatic_failures,
    }
