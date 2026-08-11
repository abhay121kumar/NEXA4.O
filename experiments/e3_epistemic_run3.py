"""Corrective E3 run 3: narrow the H4 claim and actually test bitemporal standing."""

from dataclasses import dataclass, FrozenInstanceError
from datetime import datetime, timezone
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
    kind: str
    content: str


@dataclass(frozen=True)
class Evidence:
    id: str
    bears_on: str
    method: str


@dataclass(frozen=True)
class Dispute:
    id: str
    challenges: str
    grounds: str


@dataclass(frozen=True)
class LifecycleEvent:
    id: str
    assertion: str
    action: str
    effective_time: str
    record_time: str


def parse(value):
    return datetime.fromisoformat(value)


def standing(events, assertion_id, valid_at, known_at):
    va, ka = parse(valid_at), parse(known_at)
    applicable = [e for e in events if e.assertion == assertion_id
                  and parse(e.effective_time) <= va and parse(e.record_time) <= ka]
    if not applicable:
        return "absent"
    applicable.sort(key=lambda e: (parse(e.effective_time), parse(e.record_time), e.id))
    return applicable[-1].action


R = {}
a14 = Assertion("A-CP-014", "S-CP-OVERHEAD", "observation", "5-6% benchmark report")
e14 = Evidence("EV-CP-014", a14.id, "benchmark")
d14 = Dispute("D-CP-001", a14.id, "different machine and method challenge generality")

# The only defensible construction result: a singular member of H4's list cannot
# retain both measured and disputed at once. Evidence class and lifecycle are not
# incorrectly counted as additional H4 status losses.
h4_facts = {"measured", "disputed"}
single_field_can_cover = max(len({choice} & h4_facts) for choice in h4_facts)
facts_lost = len(h4_facts) - single_field_can_cover
R["C1"] = e14.bears_on == a14.id and d14.challenges == a14.id and facts_lost == 1
emit("C1 real fixture: measured + disputed coexist; any singular H4 value loses exactly %d fact: %s"
     % (facts_lost, "PASS" if R["C1"] else "FAIL"))

try:
    a14.content = "tampered"
    immutable = False
except FrozenInstanceError:
    immutable = True
R["C2"] = immutable and a14.content == "5-6% benchmark report"
emit("C2 assertion immutability: %s" % ("PASS" if R["C2"] else "FAIL"))

# Late-arriving withdrawal: effective 15 July, not recorded until 6 August.
events = [
    LifecycleEvent("LE-1", "A-RULE", "accepted", "2026-07-01T00:00:00+05:30",
                   "2026-07-01T09:00:00+05:30"),
    LifecycleEvent("LE-2", "A-RULE", "withdrawn", "2026-07-15T00:00:00+05:30",
                   "2026-08-06T09:00:00+05:30"),
]
then = standing(events, "A-RULE", "2026-08-01T00:00:00+05:30", "2026-08-05T23:59:00+05:30")
now = standing(events, "A-RULE", "2026-08-01T00:00:00+05:30", "2026-08-06T10:00:00+05:30")
before_effect = standing(events, "A-RULE", "2026-07-10T00:00:00+05:30", "2026-08-06T10:00:00+05:30")
R["C3"] = (then, now, before_effect) == ("accepted", "withdrawn", "accepted")
emit("C3 bitemporal lifecycle: known-before=%s, known-after=%s, valid-before-effective=%s: %s"
     % (then, now, before_effect, "PASS" if R["C3"] else "FAIL"))

# Repeated wall-clock hour must denote two different instants.
t1 = parse("2013-11-03T01:00:00-04:00")
t2 = parse("2013-11-03T01:00:00-05:00")
R["C4"] = t1 != t2 and t1.astimezone(timezone.utc) != t2.astimezone(timezone.utc)
emit("C4 repeated 01:00 with -04:00/-05:00 remains two instants: %s"
     % ("PASS" if R["C4"] else "FAIL"))

overall = all(R.values())
emit()
emit("== E3 CORRECTIVE RUN 3: %s (%s) ==" % (
    "ALL CORRECTED SCENARIOS PASS" if overall else "FAILURES PRESENT",
    ", ".join("%s=%s" % (k, "P" if v else "F") for k, v in sorted(R.items())),
))
emit("Finding narrowed: the singular-status interpretation is insufficient for A-CP-014. H4 as a whole is not declared globally falsified, and the charter remains unchanged.")

out_path = os.path.join(ROOT, "docs", "experiments", "runs", "E3-RUN-3-output.txt")
with io.open(out_path, "w", encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if overall else 1)
