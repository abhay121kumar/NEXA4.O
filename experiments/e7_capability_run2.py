"""Corrective E7 run 2 using CS-1 v2.0 and real hash verification."""

from dataclasses import dataclass
import io
import os
import sys

from corrected_energy_balance import calculate, sha256, ROOT, EXPECTED


OUT = []
def emit(line=""):
    print(line)
    OUT.append(line)


@dataclass(frozen=True)
class ExecutionAttempt:
    id: str
    producer: str
    outcome: str
    raw: object = None
    reason: str = ""


@dataclass(frozen=True)
class OutputAssertion:
    id: str
    execution: str
    estimate_interval: tuple
    uncertainty_basis: str
    evidence_inputs: tuple


@dataclass(frozen=True)
class Evaluation:
    id: str
    target: str
    evaluator: str
    producer: str
    criterion: str
    threshold: float
    verdict: str
    interval: tuple
    drift_from: str = ""


spec = os.path.join(ROOT, "docs", "experiments", "P2-CORRECTED-FROZEN-SPEC-v2.0.md")
capability = {
    "id": "CAP-BALANCE-v2",
    "provider": "calculator-v2",
    "spec_sha256": sha256(spec),
    "inputs": tuple((path, size, digest) for path, (size, digest) in EXPECTED.items()),
}
plan = {"id": "PLAN-v2", "step": capability["id"], "pursues": "evaluate A-NZ-001"}
authorization = {"id": "AUTH-v2", "plan": plan["id"], "by": "NIST-owner-fixture", "scope": "Year 1 calculation"}


def execute(eid, available=True):
    if not available:
        return ExecutionAttempt(eid, capability["provider"], "failed", reason="required input absent")
    result = calculate()
    if not result.get("ok"):
        return ExecutionAttempt(eid, capability["provider"], "failed", reason=result.get("reason", "calculation failed"))
    return ExecutionAttempt(eid, capability["provider"], "completed", raw=result)


def make_output(execution):
    if execution.outcome != "completed":
        return None
    r = execution.raw
    return OutputAssertion(
        "A-BAL-v2", execution.id, tuple(r["balance_interval"]),
        "observed/imputed witness band; NIST expanded k=2 bounds 1.9% consumption and 1.0% PV",
        tuple((os.path.basename(p), digest) for p, (_, digest) in EXPECTED.items()),
    )


def evaluate(eid, output, evaluator, threshold, criterion, drift_from=""):
    if output is None or evaluator == capability["provider"]:
        return None
    lo, hi = output.estimate_interval[0] - threshold, output.estimate_interval[1] - threshold
    verdict = "satisfied" if lo >= 0 else ("violated" if hi < 0 else "undetermined")
    return Evaluation(eid, output.id, evaluator, capability["provider"], criterion,
                      threshold, verdict, (lo, hi), drift_from)


R = {}
execution = execute("EXEC-v2")
output = make_output(execution)
evaluation = evaluate("EV-QDR-v2", output, "independent-evaluator", 0.0, "QDR-1-v2")
R["U1"] = (
    authorization["plan"] == plan["id"] and execution.outcome == "completed"
    and output is not None and bool(output.uncertainty_basis)
    and evaluation is not None and evaluation.verdict == "satisfied"
)
emit("U1 full chain: execution=%s, output interval=[%+.1f,%+.1f], independent verdict=%s: %s"
     % (execution.outcome, *output.estimate_interval, evaluation.verdict.upper(), "PASS" if R["U1"] else "FAIL"))

producer_eval = evaluate("EV-BAD", output, capability["provider"], 0.0, "QDR-1-v2")
R["U2"] = producer_eval is None
emit("U2 producer cannot evaluate its own output: %s" % ("PASS" if R["U2"] else "FAIL"))

outputs, evaluations = [output], [evaluation]
before = (len(outputs), len(evaluations))
failed = execute("EXEC-fail", available=False)
failed_output = make_output(failed)
failed_eval = evaluate("EV-fail", failed_output, "independent-evaluator", 0.0, "QDR-1-v2")
if failed_output is not None:
    outputs.append(failed_output)
if failed_eval is not None:
    evaluations.append(failed_eval)
R["U3"] = failed.outcome == "failed" and before == (len(outputs), len(evaluations))
emit("U3 failed execution adds no output and no verdict: %s" % ("PASS" if R["U3"] else "FAIL"))

# A real rule change: require a 1,000 kWh surplus. The old satisfied interval now overlaps the threshold.
evaluation2 = evaluate("EV-QDR-v2b", output, "independent-evaluator", 1000.0,
                       "QDR-1-v2b-test-threshold", drift_from=evaluation.id)
evaluations.append(evaluation2)
R["U4"] = (evaluation.verdict == "satisfied" and evaluation2.verdict == "undetermined"
           and evaluation2.drift_from == evaluation.id and evaluations[0] is evaluation)
emit("U4 actual criterion change 0 -> 1000 kWh: SATISFIED -> UNDETERMINED, drift linked, original intact: %s"
     % ("PASS" if R["U4"] else "FAIL"))

def replayable(inputs):
    return all(os.path.isfile(path) and os.path.getsize(path) == size and sha256(path) == digest
               for path, size, digest in inputs)

R["U5"] = replayable(capability["inputs"]) and not replayable((("missing-or-unpinned", 0, ""),))
emit("U5 replayability is exact hash verification, not a label substring: %s"
     % ("PASS" if R["U5"] else "FAIL"))

overall = all(R.values())
emit()
emit("== E7 CORRECTIVE RUN 2: %s (%s) ==" % (
    "ALL CORRECTED SCENARIOS PASS" if overall else "FAILURES PRESENT",
    ", ".join("%s=%s" % (k, "P" if v else "F") for k, v in sorted(R.items())),
))

out_path = os.path.join(ROOT, "docs", "experiments", "runs", "E7-RUN-2-output.txt")
with io.open(out_path, "w", encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if overall else 1)
