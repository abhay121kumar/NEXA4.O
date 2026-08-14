"""Public synthetic C9 skeleton. It validates readiness; it never creates a seal."""

from __future__ import annotations
import re
from typing import Any

SHA256 = re.compile(r"^[A-F0-9]{64}$")
GATES = tuple(f"C{i}" for i in range(9))

class PreflightError(ValueError): pass

def validate(payload: Any) -> dict[str, Any]:
    if not isinstance(payload,dict): raise PreflightError("preflight must be an object")
    blockers=[]
    gates=payload.get("gates")
    if not isinstance(gates,dict): raise PreflightError("gates must be an object")
    for gate in GATES:
        item=gates.get(gate)
        if not isinstance(item,dict): blockers.append(f"MISSING_GATE_RECORD:{gate}"); continue
        if item.get("passed") is not True: blockers.append(f"GATE_NOT_PASSED:{gate}")
        if not item.get("artifact") or not item.get("signoff"): blockers.append(f"MISSING_GATE_SIGNOFF:{gate}")
    custody=payload.get("external_custody")
    if not isinstance(custody,dict): raise PreflightError("external_custody must be an object")
    if not custody.get("pointer_artifact"): blockers.append("EXTERNAL_CUSTODY_POINTER_ARTIFACT_MISSING")
    if not custody.get("custodian_receipt_artifact"): blockers.append("CUSTODY_RECEIPT_ARTIFACT_MISSING")
    if custody.get("pointer_resolved") is not True: blockers.append("EXTERNAL_CUSTODY_POINTER_UNRESOLVED")
    if custody.get("custodian_receipts_resolved") is not True: blockers.append("CUSTODY_RECEIPTS_UNRESOLVED")
    if not SHA256.fullmatch(custody.get("canonical_digest", "")): blockers.append("CUSTODY_DIGEST_INVALID")
    build=payload.get("evaluated_build_identity")
    if not isinstance(build,dict) or not build.get("version") or not SHA256.fullmatch(build.get("sha256", "")): blockers.append("EVALUATED_BUILD_IDENTITY_MISSING")
    benchmark = payload.get("benchmark_reconciliation")
    if not isinstance(benchmark,dict):
        blockers.append("C6_BENCHMARK_RECONCILIATION_MISSING")
    else:
        if not benchmark.get("registry_artifact"): blockers.append("C6_BENCHMARK_REGISTRY_ARTIFACT_MISSING")
        if not SHA256.fullmatch(benchmark.get("registry_sha256", "")): blockers.append("C6_BENCHMARK_REGISTRY_DIGEST_INVALID")
        if benchmark.get("validated_against_manifest") is not True: blockers.append("C6_BENCHMARK_RECONCILIATION_NOT_VALIDATED")
    required_artifacts=("reviewer_record","participant_enrolment","privacy_protocol","recruitment_authorization","human_run_authorization")
    artifacts=payload.get("artifacts")
    if not isinstance(artifacts,dict): raise PreflightError("artifacts must be an object")
    for name in required_artifacts:
        if artifacts.get(name) is not True: blockers.append(f"MISSING_ARTIFACT:{name}")
    declaration=payload.get("no_prior_evaluation")
    if not isinstance(declaration,dict) or declaration.get("declared") is not True or not declaration.get("actor") or not declaration.get("at_utc"):
        blockers.append("NO_PRIOR_EVALUATION_DECLARATION_MISSING")
    if payload.get("seal_requested") is not False:
        raise PreflightError("skeleton must not request or create a C9 seal")
    blockers=sorted(set(blockers))
    return {"schema_version":"stage7-c9-preflight-report-v0.1","status":"READY_FOR_SEAL_DECISION" if not blockers else "FAIL_CLOSED","ready":not blockers,"seal_created":False,"blocker_codes":blockers}
