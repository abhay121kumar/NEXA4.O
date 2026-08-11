"""Corrective E1 run 2: test the original run's provenance and envelope claims."""

from dataclasses import fields
import io
import os
import re
import sys

import core_model


ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = []
def emit(line=""):
    print(line)
    OUT.append(line)


registry_path = os.path.join(ROOT, "docs", "experiments", "P1-BRIEF-REGISTRY.md")
audit_path = os.path.join(ROOT, "docs", "experiments", "P1-PROVENANCE-AUDIT.md")
code_path = os.path.join(ROOT, "experiments", "e1_representation.py")
with open(registry_path, encoding="utf-8") as fh:
    registry = fh.read()
with open(audit_path, encoding="utf-8") as fh:
    audit = fh.read()
with open(code_path, encoding="utf-8") as fh:
    original_code = fh.read()

ids = sorted(set(re.findall(r"^\| (B-[PS]\d{2}) \|", registry, re.M)))
R = {}
R["P1-count"] = len(ids) == 20
R["P1-real"] = "P1 COMPLETION CLAIM FAILED" not in audit
emit("P1 candidate rows=%d; verified 20-real-brief prerequisite=%s" % (len(ids), R["P1-real"]))

actual_fields = {f.name for f in fields(core_model.Assertion)}
required_envelope = {
    "id", "subject", "kind", "polarity", "content", "scope", "valid_time",
    "record_time", "party", "authority_basis", "source_entry", "interpretation",
}
missing = sorted(required_envelope - actual_fields)
R["envelope"] = not missing
emit("shared envelope required fields missing from run-1 apparatus: %s -> %s"
     % (missing, "PASS" if R["envelope"] else "FAIL"))

generic_source_count = original_code.count('REG = "P1-BRIEF-REGISTRY.md')
per_source_links = len(re.findall(r"https?://", original_code))
R["assertion-provenance"] = generic_source_count == 0 and per_source_links >= 20
emit("assertion-level source mapping: generic_registry=%d exact_urls=%d -> %s"
     % (generic_source_count, per_source_links, "PASS" if R["assertion-provenance"] else "FAIL"))

# S1 explicitly includes references and direct instructions. The run-1 apparatus has
# no source-event/interpretation records and no instruction/reference fixture check.
has_entry_model = hasattr(core_model, "SourceEvent") and hasattr(core_model, "Interpretation")
has_instruction_test = "direct instruction" in original_code.lower()
has_reference_test = "reference" in original_code.lower() and "source_artifact" not in original_code.lower()
R["S1-expression-coverage"] = has_entry_model and has_instruction_test and has_reference_test
emit("S1 direct-instruction/reference entry coverage present=%s -> %s"
     % ((has_entry_model, has_instruction_test, has_reference_test),
        "PASS" if R["S1-expression-coverage"] else "FAIL"))

# The only conclusion still reproducible from run 1: the reduced dataclass rejects a
# domain-private field. Execute the rejection; do not infer it from source-code text.
try:
    core_model.Assertion(
        id="FIREWALL-CONTROL", subject="candidate", kind="requirement",
        polarity="normative", content="control", scope="fixture", party="tester",
        authority_basis="test", source_artifact="corrective-run",
        seat_count=2800,
    )
    rejected_private_field = False
except TypeError:
    rejected_private_field = True
R["bounded-shape"] = rejected_private_field
emit("bounded reduced-shape firewall scenario remains reproducible: %s"
     % ("PASS" if R["bounded-shape"] else "FAIL"))

overall = all(R.values())
emit()
emit("== E1 CORRECTIVE RUN 2: %s (%s) ==" % (
    "PASS" if overall else "FAIL — REAL-BRIEF AND ENVELOPE OBLIGATIONS OPEN",
    ", ".join("%s=%s" % (k, "P" if v else "F") for k, v in sorted(R.items())),
))
emit("Run 1 is narrowed to: 20 hand-entered principal summaries fit a reduced envelope. Charter S1 is not satisfied.")

out_path = os.path.join(ROOT, "docs", "experiments", "runs", "E1-RUN-2-output.txt")
with io.open(out_path, "w", encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if overall else 1)
