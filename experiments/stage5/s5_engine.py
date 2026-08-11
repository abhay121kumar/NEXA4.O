"""Stage 5 — executable contract engine.

This is not production code and selects no technology. It is the smallest
apparatus that makes the contracts *checkable*: every operation is a contract
call made by a named responsibility, the engine enforces the declared producer
boundary, and an invalid operation returns an explicit refusal rather than
raising.

Boundary bypass detection: a call whose acting responsibility is not the
clause's declared producer is recorded as a BYPASS. Step 11 requires that no
walkthrough needs one.
"""

from __future__ import annotations

from dataclasses import dataclass, field
from datetime import datetime
import math
from typing import Any, Optional

from s5_contracts import ALL_CLAUSES, SEPARATION_CONSTRAINTS

CLAUSE_BY_ID = {clause.id: clause for clause in ALL_CLAUSES}


@dataclass(frozen=True)
class Record:
    id: str
    kind: str
    payload: dict
    actor: str
    clause: str
    record_time: str


@dataclass
class Ledger:
    records: list = field(default_factory=list)
    audit: list = field(default_factory=list)
    bypasses: list = field(default_factory=list)
    refusals: list = field(default_factory=list)
    _seq: int = 0

    def append(self, kind, payload, actor, clause, record_time) -> Record:
        self._seq += 1
        record = Record("%s-%04d" % (kind[:3].upper(), self._seq), kind, dict(payload),
                        actor, clause, record_time)
        self.records.append(record)
        return record

    def of_kind(self, kind) -> list:
        return [r for r in self.records if r.kind == kind]

    def by_id(self, rid) -> Optional[Record]:
        for record in self.records:
            if record.id == rid:
                return record
        return None


def refusal(reason, detail=None) -> dict:
    return {"outcome": "refused", "reason": reason, "detail": detail or {},
            "record": None, "verdict": None}


def undetermined(reason, detail=None) -> dict:
    return {"outcome": "undetermined", "reason": reason, "detail": detail or {},
            "record": None, "verdict": None}


def ok(detail=None, record=None, verdict=None) -> dict:
    return {"outcome": "ok", "reason": "", "detail": detail or {},
            "record": record, "verdict": verdict}


class Engine:
    """Contract router. Operations are registered per clause id."""

    def __init__(self):
        self.ledger = Ledger()
        self.graph_version = 1
        self.edges = []           # (source, target, kind, graph_version, retired)
        self.grants = []          # dicts
        self.baselines = []
        self.stale = set()
        self._handlers = {}
        # Bootstrap authority is explicit test-fixture data, not a truthy string
        # supplied by the caller.  A product would obtain this from its governance
        # record; this apparatus only needs a bounded root to exercise the chain.
        self.authority_bases = {
            "AUTH-ROOT": {
                "id": "AUTH-ROOT",
                "party": "operations-authority",
                "scope": ("*",),
                "valid_from": "2020-01-01",
                "valid_to": "2030-12-31",
            }
        }
        self._register()

    # ---------------------------------------------------------------- core
    def call(self, clause_id: str, acting: str, **kwargs) -> dict:
        clause = CLAUSE_BY_ID.get(clause_id)
        if clause is None:
            return refusal("unknown-clause", {"clause": clause_id})

        bypass = clause.producer != acting
        if bypass:
            detail = {"clause": clause_id, "declared_producer": clause.producer,
                      "acting": acting}
            self.ledger.bypasses.append(detail)
            result = refusal("boundary-producer-mismatch", detail)
            result["clause"] = clause_id
            result["acting"] = acting
            result["boundary_bypass"] = True
            self.ledger.audit.append({"clause": clause_id, "acting": acting,
                                      "outcome": result["outcome"],
                                      "reason": result["reason"], "bypass": True})
            self.ledger.refusals.append({"clause": clause_id,
                                         "outcome": result["outcome"],
                                         "reason": result["reason"]})
            return result

        handler = self._handlers.get(clause_id)
        if handler is None:
            return refusal("clause-not-implemented", {"clause": clause_id})

        try:
            result = handler(**kwargs)
        except Exception as exc:                      # INV-16: never crash outward
            result = refusal("internal-error-contained",
                             {"exception": "%s: %s" % (type(exc).__name__, exc)})

        result = dict(result)
        result["clause"] = clause_id
        result["acting"] = acting
        result["boundary_bypass"] = bypass
        self.ledger.audit.append({"clause": clause_id, "acting": acting,
                                  "outcome": result["outcome"],
                                  "reason": result["reason"], "bypass": bypass})
        if result["outcome"] in ("refused", "undetermined"):
            self.ledger.refusals.append({"clause": clause_id,
                                         "outcome": result["outcome"],
                                         "reason": result["reason"]})
        return result

    def _register(self):
        self._handlers.update({
            "C01.1": self.admit_source_event,
            "C01.2": self.refuse_bad_digest,
            "C02.1": self.interpret_event,
            "C02.2": self.refuse_undeclared_operation,
            "C03.1": self.append_assertion,
            "C03.2": self.attach_evidence,
            "C03.3": self.admit_quantity,
            "C04.1": self.project_state,
            "C04.2": self.project_conflict,
            "C05.1": self.record_dispute,
            "C05.2": self.record_reconciliation,
            "C06.1": self.register_edge,
            "C06.2": self.traverse_impact,
            "C07.1": self.assemble_change_set,
            "C07.2": self.create_baseline,
            "C08.1": self.assess_release,
            "C08.2": self.decide_release,
            "C09.1": self.issue_grant,
            "C09.2": self.evaluate_grant,
            "C10.1": self.describe_capability,
            "C10.2": self.form_plan,
            "C11.1": self.execute_capability,
            "C11.2": self.refuse_execution,
            "C12.1": self.evaluate_result,
            "C12.2": self.record_verdict_drift,
            "C13.1": self.project_workspace,
            "C13.2": self.lift_interaction,
            "C14.1": self.issue_record,
            "C15.1": self.admit_observation,
            "C15.2": self.raise_dependency,
            "C16.1": self.replay,
            "C16.2": self.detect_duplicate,
        })

    # ------------------------------------------------------------ C01
    def admit_source_event(self, artifact, digest, declared_digest=None, party=None,
                           record_time="T0"):
        if not artifact or not digest:
            return refusal("source-event-incomplete")
        if declared_digest is not None and declared_digest != digest:
            return refusal("digest-mismatch", {"computed": digest,
                                               "declared": declared_digest})
        if not party:
            return refusal("custody-party-missing")
        existing = [r for r in self.ledger.of_kind("SourceEvent")
                    if r.payload.get("digest") == digest]
        if existing:
            return ok({"duplicate_of": existing[0].id, "created": False},
                      record=existing[0])
        record = self.ledger.append("SourceEvent",
                                    {"artifact": artifact, "digest": digest,
                                     "party": party}, party, "C01.1", record_time)
        return ok({"created": True}, record=record)

    def refuse_bad_digest(self, digest, declared_digest, **_):
        if digest == declared_digest:
            return ok({"match": True})
        return refusal("digest-mismatch", {"computed": digest, "declared": declared_digest})

    # ------------------------------------------------------------ C02
    def interpret_event(self, event_id, candidates, policy_version, omissions=(),
                        selected=None, claimed_authority=None, record_time="T0"):
        if not candidates:
            return undetermined("no-candidate-reading")
        if not policy_version:
            return refusal("interpretation-policy-missing")
        retained = any(r.kind == "InteractionEvent" and r.payload.get("event") == event_id
                       for r in self.ledger.records) or any(
                           r.kind == "SourceEvent" and r.payload.get("artifact") == event_id
                           for r in self.ledger.records)
        if not retained:
            return refusal("interpretation-event-not-retained", {"event": event_id})
        if selected is not None and selected not in candidates:
            return refusal("interpretation-selection-not-a-candidate",
                           {"selected": selected, "candidates": list(candidates)})
        record = self.ledger.append(
            "InterpretationRecord",
            {"event": event_id, "candidate_order": list(candidates),
             "policy_version": policy_version, "omissions": list(omissions),
             "selected": selected, "claimed_authority": claimed_authority,
             "authority_is_a_claim_only": True},
            "R02", "C02.1", record_time)
        return ok({"candidates": len(candidates), "governed_state_written": False},
                  record=record)

    def refuse_undeclared_operation(self, event_id, declared_operation=None, **_):
        if declared_operation:
            return ok({"declared_operation": declared_operation})
        return undetermined("no-declared-operation", {"event": event_id})

    # ------------------------------------------------------------ C03
    def append_assertion(self, subject, kind, polarity, content, scope, party,
                         source_entry=None, authority_basis=None, valid_time="unknown",
                         record_time="T0", quantity=None):
        missing = [n for n, v in (("subject", subject), ("kind", kind),
                                  ("polarity", polarity), ("content", content),
                                  ("scope", scope), ("party", party)) if not v]
        if missing:
            return refusal("envelope-incomplete", {"missing": missing})
        if polarity == "normative" and not authority_basis:
            return refusal("normative-requires-authority-basis")
        if not isinstance(source_entry, dict) or not source_entry.get("bears_on"):
            return refusal("source-entry-link-missing")
        source_event_id = source_entry.get("source_event_id")
        source_event = self.ledger.by_id(source_event_id) if source_event_id else None
        if source_event is None or source_event.kind != "SourceEvent":
            return refusal("source-entry-event-not-retained",
                           {"source_event_id": source_event_id})
        if source_entry.get("bears_on") != subject:
            return refusal("source-entry-subject-mismatch",
                           {"bears_on": source_entry.get("bears_on"), "subject": subject})
        if not source_entry.get("interpretation"):
            return refusal("source-entry-interpretation-missing")
        if quantity is not None:
            check = self.admit_quantity(quantity=quantity)
            if check["outcome"] != "ok":
                return check
        entry = self.ledger.append(
            "SourceEntry",
            {"source_event": source_event_id, "bears_on": subject,
             "interpretation": source_entry["interpretation"]},
            party, "C03.1", record_time)
        record = self.ledger.append(
            "Assertion",
            {"subject": subject, "kind": kind, "polarity": polarity, "content": content,
             "scope": scope, "party": party, "authority_basis": authority_basis,
             "valid_time": valid_time, "source_entry": entry.id,
             "quantity": quantity}, party, "C03.1", record_time)
        self.ledger.append("LifecycleEvent",
                           {"assertion": record.id, "action": "recorded"},
                           party, "C03.1", record_time)
        return ok({"source_link_resolves": self.ledger.by_id(entry.id) is not None,
                   "source_entry_id": entry.id},
                  record=record)

    def attach_evidence(self, assertion_id, evidence_class, origin, method_class,
                        record_time="T0"):
        allowed = {"synthetic": ("synthetic counterexample/sensitivity",),
                   "retained-document": ("authoritative external record",),
                   "derivation": ("analytic derivation",),
                   "human-subject": ("human-lab observation",),
                   "field-deployment": ("field observation",),
                   "source-code": ("source-code inspection",)}
        if origin not in allowed:
            return refusal("unknown-evidence-origin", {"origin": origin})
        if evidence_class not in allowed[origin]:
            return refusal("evidence-class-not-supported-by-origin",
                           {"origin": origin, "class": evidence_class})
        target = self.ledger.by_id(assertion_id)
        if target is None:
            return refusal("evidence-target-missing")
        before = self.standing(assertion_id)
        record = self.ledger.append("EvidenceRecord",
                                    {"bears_on": assertion_id,
                                     "evidence_class": evidence_class,
                                     "origin": origin, "method_class": method_class},
                                    "R05", "C03.2", record_time)
        return ok({"lifecycle_standing_unchanged": self.standing(assertion_id) == before},
                  record=record)

    def admit_quantity(self, quantity, **_):
        if not isinstance(quantity, dict):
            return refusal("quantity-not-structured")
        magnitude, unit = quantity.get("magnitude"), quantity.get("unit")
        if unit in (None, ""):
            return refusal("quantity-unit-missing")
        if not isinstance(magnitude, (int, float)) or isinstance(magnitude, bool):
            return refusal("quantity-not-numeric", {"magnitude": repr(magnitude)})
        if math.isnan(magnitude) or math.isinf(magnitude):
            return refusal("quantity-not-finite", {"magnitude": repr(magnitude)})
        return ok({"magnitude": magnitude, "unit": unit})

    def standing(self, assertion_id):
        events = [r for r in self.ledger.of_kind("LifecycleEvent")
                  if r.payload.get("assertion") == assertion_id]
        return events[-1].payload["action"] if events else "absent"

    # ------------------------------------------------------------ C04
    def project_state(self, claims, relations, subject, valid_at=None, known_at=None,
                      layer=None):
        missing = [n for n, v in (("valid_at", valid_at), ("known_at", known_at),
                                  ("layer", layer)) if v is None]
        if missing:
            return undetermined("request-qualification", {"missing": missing})

        visible_rel = [r for r in relations if r["record_time"] <= known_at]
        corrected = {r["to"]: r["effective_valid_from"] for r in visible_rel
                     if r["kind"] == "corrects" and r.get("effective_valid_from")}
        applicable = []
        for claim in claims:
            if claim["subject"] != subject or claim["layer"] != layer:
                continue
            if claim["record_time"] > known_at:
                continue
            effective = corrected.get(claim["id"], claim["valid_from"])
            if effective <= valid_at:
                applicable.append((effective, claim))
        if not applicable:
            return undetermined("no-claim-in-scope", {"subject": subject, "layer": layer})

        ids = {c["id"] for _e, c in applicable}
        displaced = {}
        for relation in visible_rel:
            if relation["kind"] == "corrects":
                continue
            if relation["from"] in ids and relation["to"] in ids:
                displaced[relation["from"]] = relation
        standing = [(e, c) for e, c in applicable if c["id"] not in displaced]
        positions = sorted({(c["location"], c["configuration"]) for _e, c in standing})
        if len(positions) > 1:
            return ok({"status": "conflict",
                       "members": sorted(c["id"] for _e, c in standing),
                       "positions": [list(p) for p in positions],
                       "selection_basis": None,
                       "reason": "no relation authorizes selection"})
        effective, chosen = sorted(standing, key=lambda item: item[1]["id"])[0]
        return ok({"status": "determined", "claim": chosen["id"],
                   "location": chosen["location"],
                   "configuration": chosen["configuration"],
                   "valid_at": valid_at, "known_at": known_at, "layer": layer,
                   "authorizing_relations": sorted(r["id"] for r in displaced.values()),
                   "selection_basis": ("relation" if displaced else "sole-witness")})

    def project_conflict(self, **kwargs):
        return self.project_state(**kwargs)

    # ------------------------------------------------------------ C05
    def record_dispute(self, assertion_id, by, grounds, alternative=None,
                       resolution="open", record_time="T0"):
        target = self.ledger.by_id(assertion_id)
        if target is None:
            return refusal("dispute-target-missing")
        before = self.standing(assertion_id)
        record = self.ledger.append("Dispute",
                                    {"challenges": assertion_id, "by": by,
                                     "grounds": grounds, "alternative": alternative,
                                     "resolution": resolution},
                                    by, "C05.1", record_time)
        return ok({"target_unchanged": self.ledger.by_id(assertion_id).payload == target.payload,
                   "lifecycle_unchanged": self.standing(assertion_id) == before},
                  record=record)

    def record_reconciliation(self, left_id, right_id, rule, authority=None,
                              record_time="T0"):
        if not authority:
            return refusal("reconciliation-requires-authority")
        left, right = self.ledger.by_id(left_id), self.ledger.by_id(right_id)
        if left is None or right is None:
            return refusal("reconciliation-side-missing")
        record = self.ledger.append("Reconciliation",
                                    {"left": left_id, "right": right_id, "rule": rule,
                                     "authority": authority},
                                    "R06", "C05.2", record_time)
        return ok({"both_sides_intact": (self.ledger.by_id(left_id) is not None
                                         and self.ledger.by_id(right_id) is not None)},
                  record=record)

    # ------------------------------------------------------------ C06
    def register_edge(self, source, target, kind, party, basis, record_time="T0"):
        if not (source and target and kind):
            return refusal("edge-incomplete")
        self.graph_version += 1
        self.edges.append({"source": source, "target": target, "kind": kind,
                           "graph_version": self.graph_version, "retired": False})
        record = self.ledger.append("DependencyEdge",
                                    {"source": source, "target": target, "kind": kind,
                                     "graph_version": self.graph_version,
                                     "party": party, "basis": basis},
                                    party, "C06.1", record_time)
        return ok({"graph_version": self.graph_version}, record=record)

    def traverse_impact(self, start, goal, included_kinds, graph_version=None,
                        evaluations=(), display_budget=None):
        version = graph_version or self.graph_version
        active = [e for e in self.edges
                  if e["kind"] in included_kinds and not e["retired"]
                  and e["graph_version"] <= version]
        found, queue, seen = [], [(start, (start,))], {start}
        while queue:
            node, path = queue.pop(0)
            for edge in active:
                if edge["source"] != node:
                    continue
                extended = path + (edge["target"],)
                found.append(extended)
                if edge["target"] not in seen:
                    seen.add(edge["target"])
                    queue.append((edge["target"], extended))
        affected = sorted({p[-1] for p in found} - {start})
        reaching_goal = [list(p) for p in found if p[-1] == goal]
        newly_stale = []
        for evaluation in evaluations:
            if evaluation.get("depends_on") in affected or evaluation.get("depends_on") == start:
                self.stale.add(evaluation["id"])
                newly_stale.append(evaluation["id"])
        total = len(affected)
        shown = affected if display_budget is None else affected[:display_budget]
        return ok({"graph_version": version,
                   "included_edge_kinds": sorted(included_kinds),
                   "affected": affected, "affected_total": total,
                   "displayed": len(shown), "suppressed": total - len(shown),
                   "paths_to_goal": reaching_goal,
                   "stale_marked": sorted(newly_stale),
                   "stale_not_false": True,
                   "world_complete": False,
                   "completeness": "relative to graph version %d and declared edge kinds"
                                   % version})

    # ------------------------------------------------------------ C07
    def assemble_change_set(self, proposals, party, record_time="T0"):
        if not proposals:
            return refusal("change-set-empty")
        missing = [proposal for proposal in proposals
                   if self.ledger.by_id(proposal) is None]
        if missing:
            return refusal("change-set-proposal-missing", {"missing": missing})
        record = self.ledger.append("ChangeSet",
                                    {"members": list(proposals), "accepted": False},
                                    party, "C07.1", record_time)
        return ok({"members": len(proposals), "is_acceptance": False}, record=record)

    def create_baseline(self, decision, subject, party, record_time="T0"):
        decision_id = decision.get("decision_id") if isinstance(decision, dict) else None
        retained = self.ledger.by_id(decision_id) if decision_id else None
        if (retained is None or retained.kind != "ReleaseDecision"
                or retained.payload.get("release") != "permitted"):
            return refusal("baseline-requires-permitted-decision",
                           {"decision_id": decision_id})
        prior = [b for b in self.baselines if b["subject"] == subject]
        version = len(prior) + 1
        baseline = {"subject": subject, "version": version, "decision": decision_id}
        self.baselines.append(baseline)
        record = self.ledger.append("Baseline", baseline, party, "C07.2", record_time)
        return ok({"version": version, "prior_versions_queryable": len(prior)},
                  record=record)

    # ------------------------------------------------------------ C08
    def assess_release(self, criteria_registry, dispositions, waivers=None, instant=None,
                       record_time="T0"):
        waivers = waivers or {}
        if not criteria_registry:
            return undetermined("criteria-registry-empty")
        if not instant:
            return undetermined("release-assessment-time-missing")
        evaluated, unevaluated, violated, waived = [], [], [], []
        for criterion in criteria_registry:
            waiver = waivers.get(criterion)
            if isinstance(waiver, dict):
                decision = self.evaluate_grant(grant=waiver.get("grant"),
                                               action="waive:%s" % criterion,
                                               instant=instant, record_time=record_time)
                if (decision["outcome"] == "ok" and decision["detail"].get("covers")
                        and waiver.get("reason")):
                    waived.append(criterion)
                    continue
            verdict = dispositions.get(criterion)
            if verdict is None:
                unevaluated.append(criterion)
            elif verdict not in ("satisfied", "violated", "undetermined"):
                unevaluated.append(criterion)
            else:
                evaluated.append(criterion)
                if verdict == "violated":
                    violated.append(criterion)
        if violated:
            release, reason = "blocked", "a required criterion is violated"
        elif unevaluated:
            release, reason = "undetermined", "required criteria have no disposition"
        else:
            release, reason = "ready", "every required criterion is satisfied or waived"
        detail = {"release_readiness": release, "reason": reason,
                  "criteria_required": sorted(criteria_registry),
                  "criteria_unevaluated": sorted(unevaluated),
                  "criteria_violated": sorted(violated),
                  "criteria_waived": sorted(waived), "instant": instant}
        record = self.ledger.append("ReleaseAssessment", detail, "R09", "C08.1",
                                    record_time)
        detail["assessment_id"] = record.id
        return ok(detail, record=record)

    def decide_release(self, assessment, grant, action, instant):
        if not isinstance(assessment, dict):
            return refusal("assessment-missing")
        assessment_id = assessment.get("assessment_id")
        retained = self.ledger.by_id(assessment_id) if assessment_id else None
        if retained is None or retained.kind != "ReleaseAssessment":
            return refusal("assessment-not-retained", {"assessment_id": assessment_id})
        # The retained assessment, not a caller-modified copy, decides release.
        readiness = retained.payload.get("release_readiness")
        if readiness != "ready":
            detail = {"release": "blocked" if readiness == "blocked" else "undetermined",
                      "reason": retained.payload.get("reason"),
                      "unevaluated": retained.payload.get("criteria_unevaluated"),
                      "assessment_id": assessment_id, "baseline_created": False}
            record = self.ledger.append("ReleaseDecision", detail, "R09", "C08.2", instant)
            detail["decision_id"] = record.id
            return ok(detail, record=record)
        decision = self.evaluate_grant(grant=grant, action=action, instant=instant)
        if decision["outcome"] != "ok" or not decision["detail"].get("covers"):
            detail = {"release": "blocked",
                      "reason": "authority %s" % (decision.get("reason")
                                                   or decision["detail"].get("why")),
                      "assessment_id": assessment_id, "baseline_created": False}
        else:
            detail = {"release": "permitted", "reason": "assessed ready and authority covers",
                      "assessment_id": assessment_id, "grant": grant.get("id"),
                      "baseline_created": False}
        record = self.ledger.append("ReleaseDecision", detail, "R09", "C08.2", instant)
        detail["decision_id"] = record.id
        return ok(detail, record=record)

    # ------------------------------------------------------------ C09
    def issue_grant(self, grant_id, grantor, scope, consequence_class, valid_from,
                    valid_to, grantor_authority=None, record_time="T0"):
        basis = self.authority_bases.get(grantor_authority)
        if basis is None or basis.get("party") != grantor:
            return refusal("grantor-authority-not-retained")
        if not scope or not isinstance(scope, (list, tuple)):
            return refusal("grant-scope-ambiguous")
        if valid_from is None or valid_to is None:
            return refusal("grant-must-be-time-bounded")
        if not self._within(valid_from, basis["valid_from"], basis["valid_to"]) \
                or not self._within(valid_to, basis["valid_from"], basis["valid_to"]):
            return refusal("grant-outside-grantor-authority-window")
        if any(not self._scope_covers(basis["scope"], action) for action in scope):
            return refusal("grant-outside-grantor-authority-scope")
        if any(g["id"] == grant_id for g in self.grants):
            return refusal("grant-id-already-issued", {"grant": grant_id})
        grant = {"id": grant_id, "grantor": grantor, "scope": list(scope),
                 "consequence_class": consequence_class, "valid_from": valid_from,
                 "valid_to": valid_to, "revoked": False,
                 "grantor_authority": grantor_authority}
        self.grants.append(grant)
        record = self.ledger.append("AuthorityGrant", grant, grantor, "C09.1", record_time)
        return ok({"grant": grant_id}, record=record)

    @staticmethod
    def _scope_covers(scope, action):
        return "*" in scope or action in scope

    @staticmethod
    def _parse_time(value):
        if not isinstance(value, str) or not value:
            return None
        try:
            return datetime.fromisoformat(value.replace("Z", "+00:00"))
        except ValueError:
            return None

    def _within(self, instant, valid_from, valid_to):
        point, start, end = (self._parse_time(value)
                             for value in (instant, valid_from, valid_to))
        if point is None or start is None or end is None:
            return False
        try:
            return start <= point <= end
        except TypeError:  # offset-aware and offset-free values must not be mixed
            return False

    def _issued_grant(self, supplied):
        if not isinstance(supplied, dict) or not supplied.get("id"):
            return None
        for grant in self.grants:
            if grant["id"] == supplied["id"]:
                return grant if grant == supplied else None
        return None

    def evaluate_grant(self, grant, action, instant, record_time="T0"):
        retained = self._issued_grant(grant)
        detail = {"covers": False, "action": action, "instant": instant}
        if retained is None:
            detail["why"] = "grant was not issued or does not match its retained record"
        elif retained.get("revoked"):
            detail["why"] = "grant revoked"
        elif not self._within(instant, retained.get("valid_from"), retained.get("valid_to")):
            detail.update({"why": "grant not valid at the stated instant",
                           "window": [retained.get("valid_from"), retained.get("valid_to")]})
        elif not self._scope_covers(retained.get("scope", ()), action):
            detail.update({"why": "action outside grant scope",
                           "scope": retained.get("scope")})
        else:
            detail.update({"covers": True, "grant": retained["id"]})
        record = self.ledger.append("AuthorityDecision", detail, "R08", "C09.2", record_time)
        detail["authority_decision_id"] = record.id
        return ok(detail, record=record)

    # ------------------------------------------------------------ C10 / C11 / C12
    def describe_capability(self, capability_id, version, source_digest, terms,
                            assumptions, record_time="T0"):
        if not source_digest:
            return refusal("capability-source-digest-missing")
        record = self.ledger.append("CapabilityDescription",
                                    {"capability": capability_id, "version": version,
                                     "source_digest": source_digest,
                                     "terms": list(terms),
                                     "assumptions": list(assumptions)},
                                    "R10", "C10.1", record_time)
        return ok({"capability": capability_id}, record=record)

    def form_plan(self, steps, required_grants, record_time="T0"):
        if not steps:
            return refusal("plan-empty")
        unversioned = [s for s in steps if not s.get("version")]
        if unversioned:
            return refusal("plan-step-missing-capability-version",
                           {"steps": [s.get("capability") for s in unversioned]})
        record = self.ledger.append("ExecutionPlan",
                                    {"steps": steps, "required_grants": required_grants,
                                     "authorized": False},
                                    "R10", "C10.2", record_time)
        return ok({"steps": len(steps), "inert_until_authorized": True}, record=record)

    def execute_capability(self, executor, authorization, required_terms, declared_terms,
                           inputs, assumptions=(), resolution=None, record_time="T0"):
        authorization_id = authorization.get("authority_decision_id") \
            if isinstance(authorization, dict) else None
        authorization_record = self.ledger.by_id(authorization_id) if authorization_id else None
        if (authorization_record is None or authorization_record.kind != "AuthorityDecision"
                or not authorization_record.payload.get("covers")
                or not str(authorization_record.payload.get("action", "")).startswith("execute:")):
            return refusal("execution-not-authorized")
        required_units = {"mdot_e": "kg/s", "V_e": "m/s", "mdot_0": "kg/s",
                          "V_0": "m/s", "p_e": "Pa", "p_0": "Pa", "A_e": "m^2"}
        missing_inputs = sorted(set(required_units) - set(inputs))
        if missing_inputs:
            return refusal("execution-input-missing", {"missing": missing_inputs})
        for symbol, value in sorted(inputs.items()):
            check = self.admit_quantity(quantity=value)
            if check["outcome"] != "ok":
                return refusal("input-%s" % check["reason"], {"symbol": symbol})
            if symbol in required_units and value.get("unit") != required_units[symbol]:
                return refusal("input-unit-mismatch", {"symbol": symbol,
                                                       "expected": required_units[symbol],
                                                       "actual": value.get("unit")})
        missing = sorted(set(required_terms) - set(declared_terms))
        if missing:
            return refusal("required-term-missing", {"missing": missing,
                                                     "note": "dimensions cannot detect this"})
        conflicts = []
        if "equal-mass-flow" in assumptions:
            if inputs["mdot_e"]["magnitude"] != inputs["mdot_0"]["magnitude"]:
                conflicts.append({"assumption": "equal-mass-flow",
                                  "mdot_e": inputs["mdot_e"]["magnitude"],
                                  "mdot_0": inputs["mdot_0"]["magnitude"]})
        values = {k: v["magnitude"] for k, v in inputs.items()}
        if conflicts:
            if resolution is None:
                return refusal("assumption-evidence-conflict", {"conflicts": conflicts})
            resolution_id = resolution.get("authority_decision_id") \
                if isinstance(resolution, dict) else None
            resolution_record = self.ledger.by_id(resolution_id) if resolution_id else None
            if (resolution_record is None or resolution_record.kind != "AuthorityDecision"
                    or not resolution_record.payload.get("covers")
                    or not str(resolution_record.payload.get("action", "")).startswith("resolve:")):
                return refusal("assumption-resolution-not-authorized", {"conflicts": conflicts})
            if resolution.get("selects") == "specification":
                values["mdot_e"] = values["mdot_0"]
            elif resolution.get("selects") != "inputs":
                return refusal("unusable-resolution", {"conflicts": conflicts})
        result = (values["mdot_e"] * values["V_e"] - values["mdot_0"] * values["V_0"]
                  + (values["p_e"] - values["p_0"]) * values["A_e"])
        if math.isnan(result) or math.isinf(result):
            return refusal("non-finite-output")
        record = self.ledger.append("ExecutionResult",
                                    {"executor": executor, "result_N": result,
                                     "terms": sorted(declared_terms),
                                     "assumptions": sorted(assumptions),
                                    "authorization": authorization_id,
                                    "resolution": (resolution or {}).get("id")},
                                    executor, "C11.1", record_time)
        return ok({"result_N": result, "executor": executor}, record=record)

    def refuse_execution(self, reason, **_):
        return refusal(reason, {"result_emitted": False, "verdict_emitted": False})

    def evaluate_result(self, evaluator, result_record, criteria_id, criteria_version,
                        threshold, record_time="T0"):
        if result_record is None or self.ledger.by_id(result_record.id) is not result_record:
            return refusal("no-result-to-evaluate")
        if (not isinstance(threshold, (int, float)) or isinstance(threshold, bool)
                or not math.isfinite(threshold)):
            return refusal("evaluation-threshold-not-finite")
        producer = result_record.payload.get("executor")
        if evaluator == producer:
            return refusal("self-evaluation-blocked", {"identity": evaluator})
        value = result_record.payload.get("result_N")
        verdict = "satisfied" if value is not None and value >= threshold else "violated"
        record = self.ledger.append("EvaluationVerdict",
                                    {"evaluator": evaluator, "target": result_record.id,
                                     "criteria": criteria_id,
                                     "criteria_version": criteria_version,
                                     "verdict": verdict, "threshold": threshold},
                                    evaluator, "C12.1", record_time)
        return ok({"verdict": verdict, "evaluator": evaluator}, record=record,
                  verdict=verdict)

    def record_verdict_drift(self, earlier_verdict_id, old_version, new_version,
                             record_time="T0"):
        target = self.ledger.by_id(earlier_verdict_id)
        if target is None:
            return refusal("drift-target-missing")
        if old_version == new_version:
            return ok({"drift": False, "reason": "criteria version unchanged"})
        self.stale.add(earlier_verdict_id)
        record = self.ledger.append("VerdictDrift",
                                    {"verdict": earlier_verdict_id,
                                     "from_version": old_version,
                                     "to_version": new_version,
                                     "earlier_marked": "stale"},
                                    "R12", "C12.2", record_time)
        return ok({"drift": True, "earlier_marked": "stale", "earlier_deleted": False,
                   "earlier_still_queryable": self.ledger.by_id(earlier_verdict_id) is not None},
                  record=record)

    # ------------------------------------------------------------ C13
    def project_workspace(self, projection, blocking_conditions=(), simplified=False,
                          disclose=True):
        if not isinstance(projection, dict):
            return refusal("projection-missing")
        missing = [name for name in ("valid_at", "known_at", "layer")
                   if not projection.get(name)]
        if missing:
            return undetermined("request-qualification", {"missing": missing})
        hidden = list(blocking_conditions) if (simplified and not disclose) else []
        if hidden:
            return refusal("simplified-view-hides-blocking-condition", {"hidden": hidden})
        return ok({"read_only": True, "governed_state_written": False,
                   "disclosed_blocking_conditions": sorted(blocking_conditions),
                   "qualifiers_shown": {k: projection.get(k)
                                        for k in ("valid_at", "known_at", "layer")}})

    def lift_interaction(self, event_id, mode, declared_operation, candidates,
                         workspace_version=None,
                         record_time="T0"):
        if not declared_operation:
            return undetermined("no-declared-operation", {"event": event_id})
        if not workspace_version:
            return refusal("workspace-version-missing", {"event": event_id})
        if not candidates:
            return undetermined("no-candidate-reading", {"event": event_id})
        writes = False                      # no mode may write governed state
        record = self.ledger.append("InteractionEvent",
                                    {"event": event_id, "mode": mode,
                                     "declared_operation": declared_operation,
                                     "candidate_order": list(candidates),
                                     "workspace_version": workspace_version},
                                    "R13", "C13.2", record_time)
        return ok({"writes_governed_state": writes,
                   "effect_kind": ("proposal" if declared_operation == "propose-change"
                                   else "read-only"),
                   "candidates": len(candidates)}, record=record)

    # ------------------------------------------------------------ C14 / C15 / C16
    def issue_record(self, baseline_version, inputs_digest, rule_versions, authority,
                     unconvertible=(), record_time="T0"):
        if not authority or not authority.get("covers"):
            return refusal("issuing-not-authorized")
        record = self.ledger.append("IssuedRecord",
                                    {"baseline_version": baseline_version,
                                     "inputs_digest": inputs_digest,
                                     "rule_versions": list(rule_versions),
                                     "unconvertible_reported": list(unconvertible)},
                                    "R14", "C14.1", record_time)
        return ok({"traceable": bool(inputs_digest and rule_versions),
                   "loss_reported": list(unconvertible)}, record=record)

    def admit_observation(self, measured_property, value_kind, bearing_rules,
                          expectation=None, observed=None, u_observed=None,
                          u_expected=None, coverage_k=2.0, record_time="T0"):
        bearing = bearing_rules.get(measured_property)
        presence = "unknown"
        if value_kind == "explicit-absence":
            presence = "absent"
        elif value_kind == "explicit-presence":
            presence = "present"
        elif value_kind == "zero" and bearing in ("zero-implies-absent", "both"):
            presence = "absent"
        elif value_kind == "nonzero" and bearing in ("nonzero-implies-present", "both"):
            presence = "present"
        detail = {"presence": presence, "measured_property": measured_property,
                  "bearing_rule": bearing}
        if expectation is not None and observed is not None:
            u_d = math.sqrt((u_observed or 0.0) ** 2 + (u_expected or 0.0) ** 2)
            difference = observed - expectation
            limit = coverage_k * u_d
            established = abs(difference) > limit
            detail.update({"difference": difference, "limit": limit,
                           "discrepancy_established": established,
                           "not_established_means": "not proof of equality"})
            if established:
                record = self.ledger.append("Discrepancy",
                                            {"observed": observed,
                                             "expected": expectation,
                                             "difference": difference},
                                            "R05", "C15.1", record_time)
                detail["discrepancy_record"] = record.id
        return ok(detail)

    def raise_dependency(self, discrepancy_id, source, target, kind, party,
                         prior_impact_version=None, record_time="T0"):
        discrepancy = self.ledger.by_id(discrepancy_id) if discrepancy_id else None
        if discrepancy is None or discrepancy.kind != "Discrepancy":
            return refusal("dependency-requires-established-discrepancy")
        result = self.register_edge(source=source, target=target, kind=kind,
                                    party=party, basis="discrepancy:%s" % discrepancy_id,
                                    record_time=record_time)
        if result["outcome"] != "ok":
            return result
        return ok({"new_graph_version": result["detail"]["graph_version"],
                   "prior_impact_version": prior_impact_version,
                   "prior_assessment_rewritten": False,
                   "prior_assessment_marked": "graph-version-relative"},
                  record=result["record"])

    def replay(self, entries, recompute):
        outcomes = [recompute(entry) for entry in entries]
        original = [entry["outcome"] for entry in entries]
        divergent = [i for i, (a, b) in enumerate(zip(original, outcomes)) if a != b]
        return ok({"replayed": len(entries), "divergent_indices": divergent,
                   "deterministic": not divergent,
                   "divergence_reported": bool(divergent)})

    def detect_duplicate(self, digest, artifact="a", party="p", record_time="T0"):
        first = self.admit_source_event(artifact=artifact, digest=digest, party=party,
                                        record_time=record_time)
        second = self.admit_source_event(artifact=artifact, digest=digest, party=party,
                                         record_time=record_time)
        created = [r for r in self.ledger.of_kind("SourceEvent")
                   if r.payload.get("digest") == digest]
        duplicate = second["detail"].get("created") is False
        audit = self.ledger.append("AuditEntry",
                                   {"kind": "duplicate-delivery", "digest": digest,
                                    "first": first["record"].id,
                                    "second_created": second["detail"].get("created")},
                                   party, "C16.2", record_time)
        return ok({"deliveries": 2, "records_created": len(created),
                   "duplicate_detected": duplicate, "audit_entry": audit.id}, record=audit)


def separation_violations(component_of: dict) -> list:
    """Return separation constraints broken by a responsibility->component map."""
    broken = []
    for left, right, invariant, why in SEPARATION_CONSTRAINTS:
        if component_of.get(left) and component_of.get(left) == component_of.get(right):
            broken.append({"pair": [left, right], "invariant": invariant, "why": why,
                           "component": component_of[left]})
    return broken
