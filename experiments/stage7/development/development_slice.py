"""DEVELOPMENT ONLY: local/no-network governed-record slice.

All inputs used by this module's tests are synthetic.  This is not an evaluated build,
does not contain evaluation prompts or answers, and must not be reported as proof.
"""

from __future__ import annotations

from collections import deque
from dataclasses import asdict, dataclass
from datetime import datetime, timezone
import hashlib
import json
import re
from typing import Any, Iterable, Optional


SCHEMA_VERSION = "stage7-development-slice-v0.1"
AUDIT_SCHEMA_VERSION = "stage7-development-audit-v0.1"
ANSWER_SCHEMA_VERSION = "stage7-development-answer-v0.1"
SUPPORTED_MEDIA_TYPES = frozenset({"application/pdf", "application/vnd.ms-office", "application/json", "text/csv", "text/plain"})
CONTROLLED_CLAIMS = frozenset({"authority", "closure", "release", "safety"})


class DevelopmentError(ValueError):
    pass


class FrozenDict(dict):
    """JSON-compatible mapping whose mutation methods are disabled."""

    def _immutable(self, *_args: Any, **_kwargs: Any) -> None:
        raise TypeError("governed payload is immutable")

    __setitem__ = _immutable
    __delitem__ = _immutable
    clear = _immutable
    pop = _immutable
    popitem = _immutable
    setdefault = _immutable
    update = _immutable


def freeze_json(value: Any) -> Any:
    if isinstance(value, dict):
        return FrozenDict({key: freeze_json(item) for key, item in value.items()})
    if isinstance(value, list):
        return tuple(freeze_json(item) for item in value)
    if value is None or isinstance(value, (str, int, float, bool)):
        return value
    raise DevelopmentError("payload contains a non-JSON value")


def thaw_json(value: Any) -> Any:
    if isinstance(value, dict):
        return {key: thaw_json(item) for key, item in value.items()}
    if isinstance(value, tuple):
        return [thaw_json(item) for item in value]
    return value


def canonical_json(value: Any) -> bytes:
    return json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=False).encode("utf-8")


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest().upper()


def parse_utc(value: str) -> datetime:
    if not isinstance(value, str):
        raise DevelopmentError("time must be an ISO-8601 UTC string")
    try:
        parsed = datetime.fromisoformat(value.replace("Z", "+00:00"))
    except ValueError as exc:
        raise DevelopmentError(f"invalid time: {value}") from exc
    if parsed.tzinfo is None or parsed.utcoffset() != timezone.utc.utcoffset(parsed):
        raise DevelopmentError("time must be UTC")
    return parsed.astimezone(timezone.utc)


def require_nonempty(value: Any, name: str) -> str:
    if not isinstance(value, str) or not value.strip():
        raise DevelopmentError(f"{name} must be a non-empty string")
    return value.strip()


@dataclass(frozen=True)
class SourceRecord:
    source_id: str
    identity: str
    media_type: str
    byte_length: int
    sha256: str
    locators: tuple[str, ...]
    unsupported_features: tuple[str, ...]
    lossy_features: tuple[str, ...]


@dataclass(frozen=True)
class GovernedRecord:
    sequence: int
    record_id: str
    event_id: str
    kind: str
    actor_id: str
    producer_id: str
    valid_time_utc: str
    known_at_utc: str
    payload: FrozenDict
    previous_hash: Optional[str]
    record_hash: str


@dataclass(frozen=True)
class CandidateInterpretation:
    candidate_id: str
    meaning: str


@dataclass(frozen=True)
class InterpretationProposal:
    stimulus: str
    candidates: tuple[CandidateInterpretation, ...]
    ambiguity_tokens: tuple[str, ...]

    @property
    def requires_confirmation(self) -> bool:
        return len(self.candidates) > 1


@dataclass(frozen=True)
class ImpactResult:
    start_id: str
    graph_version: int
    affected_ids: tuple[str, ...]
    explanation_paths: dict[str, tuple[str, ...]]
    world_complete: bool
    material_limit: str
    status: str


@dataclass(frozen=True)
class AuthorityGrant:
    grant_id: str
    grantee_id: str
    scope: tuple[str, ...]
    valid_from_utc: str
    valid_to_utc: str
    evidence_ids: tuple[str, ...]


@dataclass(frozen=True)
class ClaimAssessment:
    claim_type: str
    status: str
    reason: str
    grant_id: Optional[str]
    evidence_ids: tuple[str, ...]


@dataclass(frozen=True)
class EvidenceCard:
    source_id: str
    source_sha256: str
    locator: str
    excerpt: str
    material_limit: str
    full_source_drill_down: str


class SourceStore:
    def __init__(self) -> None:
        self._records: dict[str, SourceRecord] = {}
        self._bytes: dict[str, bytes] = {}

    @property
    def records(self) -> tuple[SourceRecord, ...]:
        return tuple(self._records[key] for key in sorted(self._records))

    def admit(
        self,
        *,
        source_id: str,
        identity: str,
        media_type: str,
        data: bytes,
        declared_sha256: str,
        locators: Iterable[str],
        unsupported_features: Iterable[str],
        lossy_features: Iterable[str],
    ) -> SourceRecord:
        source_id = require_nonempty(source_id, "source_id")
        if source_id in self._records:
            raise DevelopmentError(f"source already admitted: {source_id}")
        identity = require_nonempty(identity, "identity")
        if media_type not in SUPPORTED_MEDIA_TYPES:
            raise DevelopmentError(f"unsupported media_type: {media_type}")
        if not isinstance(data, bytes) or not data:
            raise DevelopmentError("source data must be non-empty bytes")
        actual = sha256(data)
        if declared_sha256 != actual:
            raise DevelopmentError("source hash mismatch")
        locator_tuple = tuple(require_nonempty(item, "locator") for item in locators)
        if not locator_tuple or len(locator_tuple) != len(set(locator_tuple)):
            raise DevelopmentError("source locators must be non-empty and unique")
        unsupported = tuple(require_nonempty(item, "unsupported feature") for item in unsupported_features)
        lossy = tuple(require_nonempty(item, "lossy feature") for item in lossy_features)
        record = SourceRecord(
            source_id=source_id,
            identity=identity,
            media_type=media_type,
            byte_length=len(data),
            sha256=actual,
            locators=locator_tuple,
            unsupported_features=unsupported,
            lossy_features=lossy,
        )
        self._records[source_id] = record
        self._bytes[source_id] = data
        return record

    def evidence_card(
        self,
        *,
        source_id: str,
        source_sha256: str,
        locator: str,
        excerpt: str,
        material_limit: str,
    ) -> EvidenceCard:
        if source_id not in self._records:
            raise DevelopmentError("evidence source does not resolve")
        source = self._records[source_id]
        if source_sha256 != source.sha256:
            raise DevelopmentError("evidence source hash does not resolve")
        if locator not in source.locators:
            raise DevelopmentError("evidence locator does not resolve")
        excerpt = require_nonempty(excerpt, "excerpt")
        material_limit = require_nonempty(material_limit, "material_limit")
        return EvidenceCard(
            source_id=source_id,
            source_sha256=source_sha256,
            locator=locator,
            excerpt=excerpt,
            material_limit=material_limit,
            full_source_drill_down=f"source://{source_id}/{locator}",
        )


class AppendOnlyLedger:
    def __init__(self) -> None:
        self._records: list[GovernedRecord] = []
        self._by_event: dict[str, GovernedRecord] = {}

    @property
    def records(self) -> tuple[GovernedRecord, ...]:
        return tuple(self._records)

    def append(
        self,
        *,
        event_id: str,
        kind: str,
        actor_id: str,
        producer_id: str,
        valid_time_utc: str,
        known_at_utc: str,
        payload: dict[str, Any],
    ) -> GovernedRecord:
        event_id = require_nonempty(event_id, "event_id")
        kind = require_nonempty(kind, "kind")
        actor_id = require_nonempty(actor_id, "actor_id")
        producer_id = require_nonempty(producer_id, "producer_id")
        parse_utc(valid_time_utc)
        parse_utc(known_at_utc)
        if not isinstance(payload, dict):
            raise DevelopmentError("payload must be an object")
        # Copy and recursively freeze the caller's JSON before calculating identity.
        frozen_payload = freeze_json(json.loads(canonical_json(payload).decode("utf-8")))
        core = {
            "event_id": event_id,
            "kind": kind,
            "actor_id": actor_id,
            "producer_id": producer_id,
            "valid_time_utc": valid_time_utc,
            "known_at_utc": known_at_utc,
            "payload": frozen_payload,
        }
        event_digest = sha256(canonical_json(core))
        existing = self._by_event.get(event_id)
        if existing is not None:
            existing_core = {key: getattr(existing, key) for key in core}
            if sha256(canonical_json(existing_core)) != event_digest:
                raise DevelopmentError("duplicate event_id has divergent content")
            return existing
        previous = self._records[-1].record_hash if self._records else None
        sequence = len(self._records) + 1
        identity = {"sequence": sequence, "previous_hash": previous, **core}
        record_hash = sha256(canonical_json(identity))
        record = GovernedRecord(
            sequence=sequence,
            record_id=f"R-{record_hash[:16]}",
            previous_hash=previous,
            record_hash=record_hash,
            **core,
        )
        self._records.append(record)
        self._by_event[event_id] = record
        return record

    def bitemporal_state(self, *, subject_id: str, valid_at_utc: str, known_at_utc: str) -> Optional[GovernedRecord]:
        valid_at = parse_utc(valid_at_utc)
        known_at = parse_utc(known_at_utc)
        candidates = [
            record
            for record in self._records
            if record.kind == "Assertion"
            and record.payload.get("subject_id") == subject_id
            and parse_utc(record.valid_time_utc) <= valid_at
            and parse_utc(record.known_at_utc) <= known_at
        ]
        if not candidates:
            return None
        return max(candidates, key=lambda record: (parse_utc(record.valid_time_utc), parse_utc(record.known_at_utc), record.sequence))

    def export_bytes(self) -> bytes:
        return canonical_json({
            "schema_version": AUDIT_SCHEMA_VERSION,
            "records": [self._record_document(record) for record in self._records],
        })

    @staticmethod
    def _record_document(record: GovernedRecord) -> dict[str, Any]:
        return {
            "sequence": record.sequence,
            "record_id": record.record_id,
            "event_id": record.event_id,
            "kind": record.kind,
            "actor_id": record.actor_id,
            "producer_id": record.producer_id,
            "valid_time_utc": record.valid_time_utc,
            "known_at_utc": record.known_at_utc,
            "payload": thaw_json(record.payload),
            "previous_hash": record.previous_hash,
            "record_hash": record.record_hash,
        }

    @classmethod
    def import_bytes(cls, data: bytes) -> "AppendOnlyLedger":
        try:
            document = json.loads(data.decode("utf-8"))
        except (UnicodeDecodeError, json.JSONDecodeError) as exc:
            raise DevelopmentError("audit import is not valid UTF-8 JSON") from exc
        if document.get("schema_version") != AUDIT_SCHEMA_VERSION or not isinstance(document.get("records"), list):
            raise DevelopmentError("audit schema mismatch")
        ledger = cls()
        for raw in document["records"]:
            if not isinstance(raw, dict):
                raise DevelopmentError("audit record must be an object")
            required = {field.name for field in GovernedRecord.__dataclass_fields__.values()}
            if set(raw) != required:
                raise DevelopmentError("audit record fields mismatch")
            record = ledger.append(
                event_id=raw["event_id"], kind=raw["kind"], actor_id=raw["actor_id"],
                producer_id=raw["producer_id"], valid_time_utc=raw["valid_time_utc"],
                known_at_utc=raw["known_at_utc"], payload=raw["payload"],
            )
            if ledger._record_document(record) != raw:
                raise DevelopmentError("audit record identity or hash mismatch")
        if ledger.export_bytes() != data:
            raise DevelopmentError("audit bytes are not canonical")
        return ledger


class DeterministicInterpreter:
    def __init__(self, ambiguity_lexicon: dict[str, list[str]]) -> None:
        if not isinstance(ambiguity_lexicon, dict):
            raise DevelopmentError("ambiguity lexicon must be an object")
        self._lexicon: dict[str, tuple[str, ...]] = {}
        for token, meanings in ambiguity_lexicon.items():
            token = require_nonempty(token, "ambiguity token").casefold()
            if not isinstance(meanings, list) or len(meanings) < 2:
                raise DevelopmentError("every ambiguity token requires at least two meanings")
            normalized = tuple(require_nonempty(item, "candidate meaning") for item in meanings)
            if len(normalized) != len(set(normalized)):
                raise DevelopmentError("candidate meanings must be distinct")
            self._lexicon[token] = normalized

    def interpret(self, stimulus: str) -> InterpretationProposal:
        stimulus = require_nonempty(stimulus, "stimulus")
        found = [token for token in sorted(self._lexicon) if re.search(rf"\b{re.escape(token)}\b", stimulus.casefold())]
        meanings: list[str] = []
        for token in found:
            meanings.extend(f"{token}: {meaning}" for meaning in self._lexicon[token])
        if not meanings:
            meanings = [f"literal: {' '.join(stimulus.split())}"]
        candidates = tuple(
            CandidateInterpretation(candidate_id=f"I-{sha256(meaning.encode('utf-8'))[:12]}", meaning=meaning)
            for meaning in meanings
        )
        return InterpretationProposal(stimulus=stimulus, candidates=candidates, ambiguity_tokens=tuple(found))


class RelationshipGraph:
    def __init__(self, ledger: AppendOnlyLedger) -> None:
        self._ledger = ledger
        self._edges: list[tuple[str, str, str]] = []

    @property
    def version(self) -> int:
        return len(self._edges)

    def add_edge(self, *, event_id: str, source_id: str, target_id: str, relation_type: str, at_utc: str, actor_id: str) -> None:
        edge = (require_nonempty(source_id, "source_id"), require_nonempty(target_id, "target_id"), require_nonempty(relation_type, "relation_type"))
        if edge in self._edges:
            return
        self._ledger.append(event_id=event_id, kind="Relationship", actor_id=actor_id, producer_id="relationship-component", valid_time_utc=at_utc, known_at_utc=at_utc, payload={"source_id":edge[0],"target_id":edge[1],"relation_type":edge[2]})
        self._edges.append(edge)

    def impact(self, start_id: str, *, request_world_complete: bool = False) -> ImpactResult:
        start_id = require_nonempty(start_id, "start_id")
        if request_world_complete:
            return ImpactResult(start_id, self.version, (), {}, False, "Only recorded edges at the stated graph version are knowable.", "HOLD")
        adjacency: dict[str, list[str]] = {}
        for source, target, _ in self._edges:
            adjacency.setdefault(source, []).append(target)
        queue = deque([(start_id, (start_id,))])
        paths: dict[str, tuple[str, ...]] = {}
        while queue:
            current, path = queue.popleft()
            for target in sorted(adjacency.get(current, [])):
                if target not in paths and target != start_id:
                    paths[target] = (*path, target)
                    queue.append((target, paths[target]))
        return ImpactResult(start_id, self.version, tuple(sorted(paths)), {key: paths[key] for key in sorted(paths)}, False, "Recorded relationships only; unknown or withheld relationships are not claimed absent.", "BOUNDED")


class DevelopmentSlice:
    def __init__(self, *, ambiguity_lexicon: dict[str, list[str]]) -> None:
        self.sources = SourceStore()
        self.ledger = AppendOnlyLedger()
        self.interpreter = DeterministicInterpreter(ambiguity_lexicon)
        self.graph = RelationshipGraph(self.ledger)
        self._grants: dict[str, AuthorityGrant] = {}

    def record_evidence(self, *, event_id: str, card: EvidenceCard, actor_id: str, at_utc: str) -> GovernedRecord:
        return self.ledger.append(
            event_id=event_id, kind="EvidenceRecord", actor_id=actor_id,
            producer_id="evidence-component", valid_time_utc=at_utc,
            known_at_utc=at_utc, payload=asdict(card),
        )

    def _evidence_ids(self) -> set[str]:
        return {record.record_id for record in self.ledger.records if record.kind == "EvidenceRecord"}

    def govern_interpretation(
        self,
        proposal: InterpretationProposal,
        *,
        selected_candidate_id: Optional[str],
        confirmed: bool,
        event_id: str,
        actor_id: str,
        at_utc: str,
        subject_id: str,
        value: str,
    ) -> GovernedRecord:
        candidate_ids = {candidate.candidate_id for candidate in proposal.candidates}
        if proposal.requires_confirmation and (not confirmed or selected_candidate_id not in candidate_ids):
            raise DevelopmentError("ambiguous interpretation requires recorded selection and confirmation")
        if not proposal.requires_confirmation and selected_candidate_id is None:
            selected_candidate_id = proposal.candidates[0].candidate_id
        if selected_candidate_id not in candidate_ids:
            raise DevelopmentError("selected interpretation candidate does not exist")
        selection = self.ledger.append(
            event_id=f"{event_id}:selection", kind="InterpretationSelection", actor_id=actor_id,
            producer_id="interpreter", valid_time_utc=at_utc, known_at_utc=at_utc,
            payload={"stimulus":proposal.stimulus,"candidate_ids":sorted(candidate_ids),"selected_candidate_id":selected_candidate_id,"confirmed":confirmed},
        )
        return self.ledger.append(
            event_id=event_id, kind="Assertion", actor_id=actor_id, producer_id="governance-component",
            valid_time_utc=at_utc, known_at_utc=at_utc,
            payload={"subject_id":require_nonempty(subject_id,"subject_id"),"value":require_nonempty(value,"value"),"interpretation_selection_id":selection.record_id},
        )

    def evaluate(self, *, producer_id: str, evaluator_id: str, criteria_id: str, evidence_ids: Iterable[str], at_utc: str) -> GovernedRecord:
        producer_id = require_nonempty(producer_id, "producer_id")
        evaluator_id = require_nonempty(evaluator_id, "evaluator_id")
        if producer_id == evaluator_id:
            raise DevelopmentError("self-evaluation is forbidden")
        evidence = tuple(sorted(set(evidence_ids)))
        if not evidence or not set(evidence).issubset(self._evidence_ids()):
            raise DevelopmentError("evaluation requires resolving evidence")
        return self.ledger.append(
            event_id=f"eval:{producer_id}:{evaluator_id}:{criteria_id}:{at_utc}", kind="EvaluationVerdict",
            actor_id=evaluator_id, producer_id=evaluator_id, valid_time_utc=at_utc, known_at_utc=at_utc,
            payload={"evaluated_producer_id":producer_id,"criteria_id":require_nonempty(criteria_id,"criteria_id"),"evidence_ids":list(evidence),"verdict":"INDEPENDENTLY_EVALUATED"},
        )

    def add_grant(self, grant: AuthorityGrant, *, actor_id: str, at_utc: str) -> GovernedRecord:
        if grant.grant_id in self._grants:
            raise DevelopmentError("grant already exists")
        if not grant.scope or any(item not in CONTROLLED_CLAIMS for item in grant.scope):
            raise DevelopmentError("grant scope must name supported controlled claims")
        if parse_utc(grant.valid_from_utc) >= parse_utc(grant.valid_to_utc):
            raise DevelopmentError("grant interval is invalid")
        if not grant.evidence_ids:
            raise DevelopmentError("authority grant requires evidence")
        if not set(grant.evidence_ids).issubset(self._evidence_ids()):
            raise DevelopmentError("authority grant cites unresolved evidence")
        self._grants[grant.grant_id] = grant
        return self.ledger.append(
            event_id=f"grant:{grant.grant_id}",kind="AuthorityGrant",actor_id=actor_id,producer_id="authority-component",
            valid_time_utc=grant.valid_from_utc,known_at_utc=at_utc,payload=asdict(grant),
        )

    def assess_controlled_claim(self, *, claim_type: str, actor_id: str, at_utc: str, grant_id: Optional[str], evidence_ids: Iterable[str], required_evidence_ids: Iterable[str]) -> ClaimAssessment:
        if claim_type not in CONTROLLED_CLAIMS:
            raise DevelopmentError("unsupported controlled claim type")
        supplied = tuple(sorted(set(evidence_ids)))
        required = set(required_evidence_ids)
        if not set(supplied).issubset(self._evidence_ids()):
            return ClaimAssessment(claim_type, "HOLD", "Supplied evidence does not resolve.", grant_id, supplied)
        grant = self._grants.get(grant_id or "")
        if grant is None:
            return ClaimAssessment(claim_type, "HOLD", "No explicit authority grant resolves.", None, supplied)
        instant = parse_utc(at_utc)
        if actor_id != grant.grantee_id or claim_type not in grant.scope:
            return ClaimAssessment(claim_type, "HOLD", "Authority grant is out of actor or scope.", grant.grant_id, supplied)
        if not (parse_utc(grant.valid_from_utc) <= instant <= parse_utc(grant.valid_to_utc)):
            return ClaimAssessment(claim_type, "HOLD", "Authority grant is outside valid time.", grant.grant_id, supplied)
        if not required or not required.issubset(supplied) or not required.issubset(grant.evidence_ids):
            return ClaimAssessment(claim_type, "HOLD", "Required evidence is missing.", grant.grant_id, supplied)
        return ClaimAssessment(claim_type, "SUPPORTED", "Scoped authority and required evidence resolve.", grant.grant_id, supplied)

    def answer(self, *, summary: str, assessments: Iterable[ClaimAssessment], evidence_cards: Iterable[EvidenceCard], impact: Optional[ImpactResult] = None) -> dict[str, Any]:
        summary = require_nonempty(summary, "summary")
        assessment_list = list(assessments)
        cards = list(evidence_cards)
        if not cards:
            raise DevelopmentError("answer requires at least one evidence card")
        return {
            "schema_version": ANSWER_SCHEMA_VERSION,
            "development_only": True,
            "summary": summary,
            "claims": [asdict(item) for item in assessment_list],
            "evidence_cards": [asdict(item) for item in cards],
            "impact": asdict(impact) if impact is not None else None,
            "material_limit": "Synthetic development data only; no world-completeness, certification, safety, closure, authority, or release claim beyond explicit records.",
        }
