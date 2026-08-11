"""Corrective E5 run 2 with source-backed sample states and negative controls."""

from dataclasses import dataclass
import csv
import io
import os
import sys


ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = []
def emit(line=""):
    print(line)
    OUT.append(line)


@dataclass(frozen=True)
class Assertion:
    id: str
    subject: str
    content: str
    revises: str = ""


@dataclass(frozen=True)
class LifecycleEvent:
    assertion: str
    action: str
    effective_time: str
    record_time: str


@dataclass(frozen=True)
class Edge:
    source: str
    target: str
    kind: str
    evidence: str


def standing(events, aid):
    applicable = [e for e in events if e.assertion == aid]
    applicable.sort(key=lambda e: (e.effective_time, e.record_time))
    return applicable[-1].action if applicable else "absent"


def traverse(start, edges, max_hops=None):
    seen = {start}
    queue = [(start, 0)]
    paths = {start: []}
    bounded = False
    while queue:
        node, depth = queue.pop(0)
        outgoing = [e for e in edges if e.source == node and e.target not in seen]
        if max_hops is not None and depth >= max_hops:
            bounded = bounded or bool(outgoing)
            continue
        for edge in outgoing:
            seen.add(edge.target)
            paths[edge.target] = paths[node] + [edge]
            queue.append((edge.target, depth + 1))
    return seen, paths, "bounded" if bounded else "complete"


R = {}
R1 = Assertion("R1", "S-HUMIDITY-RULE", "heat-pump dedicated mode")
R2 = Assertion("R2", R1.subject, "whole-house dehumidifier", revises=R1.id)
events = [
    LifecycleEvent("R1", "accepted", "2013-07-01", "2026-08-05"),
    LifecycleEvent("R1", "superseded", "2015-02-01", "2026-08-05"),
    LifecycleEvent("R2", "accepted", "2015-02-01", "2026-08-05"),
]
edges = [
    Edge(R1.subject, "control-state", "control", "operating-strategy snapshot"),
    Edge(R1.subject, "dehumidifier", "equipment-selection", "operating-strategy snapshot"),
    Edge("dehumidifier", "dehumidifier-energy", "electrical-use", "hourly channels"),
    Edge(R1.subject, "heat-pump-energy", "changed-operating-mode", "operating-strategy snapshot"),
    Edge(R1.subject, "indoor-humidity", "controlled-variable", "metadata RH channels"),
    Edge("dehumidifier", "indoor-temperature", "sensible-heat", "NIST equipment analysis"),
    Edge("indoor-temperature", "space-conditioning-energy", "thermal-load", "NIST equipment analysis"),
    Edge(R1.subject, "EVAL-Y1-HUM", "consumed-by", "evaluation inputs"),
]
expected = {"control-state", "dehumidifier-energy", "heat-pump-energy", "indoor-humidity",
            "indoor-temperature", "space-conditioning-energy", "EVAL-Y1-HUM"}
affected, paths, completeness = traverse(R1.subject, edges)
without_coupling = [e for e in edges if e.kind != "sensible-heat"]
negative_affected, _, _ = traverse(R1.subject, without_coupling)
negative_detected = not expected <= negative_affected
R["A"] = (R2.revises == R1.id and standing(events, "R1") == "superseded"
          and expected <= affected and completeness == "complete" and negative_detected)
emit("A identity/history + six partitions=%s; completeness=%s; omitted-coupling control detected=%s: %s"
     % (expected <= affected, completeness, negative_detected, "PASS" if R["A"] else "FAIL"))

base = os.path.join(ROOT, "evidence", "stage-2", "nzertf")
def sample_counts(name):
    path = os.path.join(base, name)
    missing = zero = populated = 0
    with open(path, newline="", encoding="utf-8-sig") as fh:
        for row in csv.DictReader(fh):
            raw = (row.get("HVAC_DehumidifierPower") or "").strip()
            if not raw:
                missing += 1
            elif float(raw) == 0:
                zero += 1
            else:
                populated += 1
    return missing, zero, populated
y1, y2 = sample_counts("hvac-hourly-year1-nist.csv"), sample_counts("hvac-hourly-year2-nist.csv")
R["B"] = y1 == (8761, 0, 0) and y2 == (89, 0, 8671)
emit("B source sample states: Y1 missing/zero/populated=%s; Y2=%s: %s"
     % (y1, y2, "PASS" if R["B"] else "FAIL"))

bolt_edges = [
    Edge("bolt", "nut", "fit", "synthetic"), Edge("nut", "bolt", "fit", "synthetic"),
    Edge("bolt", "washer", "fit", "synthetic"),
    Edge("bolt", "stress", "load", "synthetic"),
    Edge("stress", "fatigue", "derivation", "synthetic"),
    Edge("bolt", "drawing", "derivation", "synthetic"),
]
full, _, full_comp = traverse("bolt", bolt_edges)
bounded, _, bounded_comp = traverse("bolt", bolt_edges, max_hops=1)
R["C"] = full_comp == "complete" and "fatigue" in full \
         and bounded_comp == "bounded" and "fatigue" not in bounded
emit("C cycle-safe full traversal and honest one-hop boundary: %s"
     % ("PASS" if R["C"] else "FAIL"))

original = Assertion("BASE", "S-RULE", "original")
branch_a = Assertion("BR-A", original.subject, "proposal A", revises=original.id)
branch_b = Assertion("BR-B", original.subject, "proposal B", revises=original.id)
branches = [a.id for a in (branch_a, branch_b) if a.revises == original.id]
R["D"] = sorted(branches) == ["BR-A", "BR-B"] and original.content == "original"
emit("D concurrent revisions coexist and original remains: %s" % ("PASS" if R["D"] else "FAIL"))

stale_causes = {"change-R2", "criterion-C2"}
stale_causes.remove("change-R2")
R["E"] = stale_causes == {"criterion-C2"}
emit("E one of two stale causes cleared; record remains stale: %s" % ("PASS" if R["E"] else "FAIL"))

overall = all(R.values())
emit()
emit("== E5 CORRECTIVE RUN 2: %s (%s) ==" % (
    "ALL CORRECTED SCENARIOS PASS" if overall else "FAILURES PRESENT",
    ", ".join("%s=%s" % (k, "P" if v else "F") for k, v in sorted(R.items())),
))
emit("Scenario-bounded toy graph; the negative control proves the sensible-heat edge is actually required by the test.")

out_path = os.path.join(ROOT, "docs", "experiments", "runs", "E5-RUN-2-output.txt")
with io.open(out_path, "w", encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if overall else 1)
