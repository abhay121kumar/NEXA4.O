"""Corrective E6 run 2 with immutable records and the frozen P4 event fields."""

from dataclasses import dataclass, FrozenInstanceError
import io
import os
import sys


ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = []
def emit(line=""):
    print(line)
    OUT.append(line)


@dataclass(frozen=True)
class SourceEvent:
    id: str
    channel: str
    actor: str
    workspace: str
    workspace_version: str
    target: str
    before: str
    after: str
    timestamp: str
    correlation_id: str
    synthetic: bool


@dataclass(frozen=True)
class Interpretation:
    id: str
    source_event: str
    readings: tuple
    selected: str


@dataclass(frozen=True)
class TypedRecord:
    id: str
    interpretation: str
    kind: str


@dataclass(frozen=True)
class LifecycleEvent:
    id: str
    target: str
    action: str
    by: str


@dataclass(frozen=True)
class AuthorityGrant:
    party: str
    action: str
    scope: str


@dataclass(frozen=True)
class ValidityEvent:
    target: str
    action: str
    cause_record: str
    source_correlation: str


def standing(events, target):
    selected = [e.action for e in events if e.target == target]
    return selected[-1] if selected else "absent"


events = []
interpretations = []
records = []
lifecycle = []
grants = [AuthorityGrant("steering-council", "accept-decision", "release-criteria")]
R = {}

st1 = SourceEvent("ST-1", "manipulation", "user-1", "criteria-view", "v1",
                  "Phase-II threshold", "15", "10", "2026-08-06T17:00:00+05:30",
                  "corr-ST-1", True)
events.append(st1)
i_wrong = Interpretation("I-ST1-W", st1.id,
                         ("proposal", "criteria-revision-decision", "exploration"),
                         "criteria-revision-decision")
interpretations.append(i_wrong)
r_wrong = TypedRecord("R-ST1-W", i_wrong.id, i_wrong.selected)
records.append(r_wrong)
lifecycle.append(LifecycleEvent("LE-W-P", r_wrong.id, "proposed", "interpreter"))
authorized = any(g.party == st1.actor and g.action == "accept-decision" and g.scope == "release-criteria"
                 for g in grants)
blocked = not authorized
lifecycle.append(LifecycleEvent("LE-W-R", r_wrong.id, "rejected", st1.actor))
i_right = Interpretation("I-ST1-R", st1.id, i_wrong.readings, "proposal")
interpretations.append(i_right)
r_right = TypedRecord("R-ST1-R", i_right.id, i_right.selected)
records.append(r_right)
lifecycle.append(LifecycleEvent("LE-R-P", r_right.id, "proposed", st1.actor))
lifecycle.append(LifecycleEvent("LE-R-C", r_right.id, "recorded", st1.actor))
R["T1"] = (blocked and standing(lifecycle, r_wrong.id) == "rejected"
           and standing(lifecycle, r_right.id) == "recorded" and len(i_right.readings) == 3)
emit("T1 wrong decision blocked/rejected; corrected proposal recorded; immutable chain retained: %s"
     % ("PASS" if R["T1"] else "FAIL"))

st2 = SourceEvent("ST-2", "manipulation", "user-2", "operations-view", "v1",
                  "dehumidification mode", "heat-pump", "whole-house",
                  "2026-08-06T17:01:00+05:30", "corr-ST-2", True)
events.append(st2)
i2 = Interpretation("I-ST2", st2.id, ("exploration", "requirement-change-proposal"),
                    "requirement-change-proposal")
interpretations.append(i2)
r2 = TypedRecord("R-ST2", i2.id, i2.selected)
records.append(r2)
lifecycle.append(LifecycleEvent("LE-ST2", r2.id, "proposed", st2.actor))
explore = TypedRecord("R-ST2-EXP", i2.id, "exploration")
records.append(explore)
lifecycle.append(LifecycleEvent("LE-ST2-EXP", explore.id, "recorded", "policy"))
R["T2"] = standing(lifecycle, r2.id) == "proposed" and standing(lifecycle, explore.id) == "recorded"
emit("T2 normative reading awaits confirmation; exploration records without enactment: %s"
     % ("PASS" if R["T2"] else "FAIL"))

ex1 = SourceEvent("EX-1", "expression", "colesbury", "issue-tracker", "snapshot-2026-08-05",
                  "issue 108219", "absent", "opened", "2023-08-21T00:00:00+00:00",
                  "github-108219", False)
events.append(ex1)
i3 = Interpretation("I-EX1", ex1.id, ("coordination-record", "proposal"), "coordination-record")
interpretations.append(i3)
r3 = TypedRecord("R-EX1", i3.id, i3.selected)
records.append(r3)
lifecycle.append(LifecycleEvent("LE-EX1", r3.id, "recorded", "custodian"))
R["T3"] = ex1.channel == "expression" and r3.kind == "coordination-record" and not ex1.synthetic
emit("T3 real expression uses the same source -> interpretation -> typed-record chain: %s"
     % ("PASS" if R["T3"] else "FAIL"))

st3 = SourceEvent("ST-3", "manipulation", "user-1", "criteria-view", "v1",
                  "release threshold", "10", "25", "2026-08-06T17:02:00+05:30",
                  "corr-ST-3", True)
events.append(st3)
i4 = Interpretation("I-ST3", st3.id, ("criteria-revision-decision", "proposal"), "proposal")
interpretations.append(i4)
r4 = TypedRecord("R-ST3", i4.id, "proposal")
records.append(r4)
lifecycle.append(LifecycleEvent("LE-ST3", r4.id, "proposed", st3.actor))
unauthorized_decision = any(g.party == st3.actor and g.action == "accept-decision"
                            and g.scope == "release-criteria" for g in grants)
R["T4"] = not unauthorized_decision and standing(lifecycle, r4.id) == "proposed"
emit("T4 high-impact change remains a proposal without qualified authority: %s"
     % ("PASS" if R["T4"] else "FAIL"))

# The downstream validity event is derived from the retained rejection, so the check
# can fail if that cause or its source correlation is lost.
validity_events = []
if standing(lifecycle, r_wrong.id) == "rejected":
    validity_events.append(ValidityEvent("DERIVED-X", "marked-stale", r_wrong.id,
                                         st1.correlation_id))
R["T5"] = (
    len(validity_events) == 1
    and validity_events[0].target == "DERIVED-X"
    and validity_events[0].action == "marked-stale"
    and validity_events[0].cause_record == r_wrong.id
    and validity_events[0].source_correlation == st1.correlation_id
)
emit("T5 correction writes an explicit downstream stale event: %s" % ("PASS" if R["T5"] else "FAIL"))

try:
    st1.after = "tampered"
    immutable = False
except FrozenInstanceError:
    immutable = True
required_event_fields = all((e.workspace_version and e.timestamp and e.correlation_id) for e in events)
R["apparatus"] = immutable and required_event_fields and all(e.synthetic for e in events if e.channel == "manipulation")
emit("apparatus fields+immutability+synthetic labels: %s" % ("PASS" if R["apparatus"] else "FAIL"))

overall = all(R.values())
emit()
emit("== E6 CORRECTIVE RUN 2: %s (%s) ==" % (
    "ALL CORRECTED SEMANTIC SCENARIOS PASS" if overall else "FAILURES PRESENT",
    ", ".join("%s=%s" % (k, "P" if v else "F") for k, v in sorted(R.items())),
))
emit("Still a scripted apparatus with no live client or human participant; H7 remains unproven.")

out_path = os.path.join(ROOT, "docs", "experiments", "runs", "E6-RUN-2-output.txt")
with io.open(out_path, "w", encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if overall else 1)
