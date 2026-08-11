"""Stage 4 / E3 -- Mixed epistemic statuses. THROWAWAY CODE.

Implements the minimal v0.4 record model and runs pre-written checks C1-C6
from docs/experiments/STAGE-4-EXPERIMENT-PLAN.md (frozen before this file
was written). Output: console + docs/experiments/runs/E3-RUN-1-output.txt
"""

import dataclasses
import io
import os
import sys
from dataclasses import dataclass, field

OUT = []


def emit(line=""):
    print(line)
    OUT.append(line)


# ---------------------------------------------------------------- record model
@dataclass(frozen=True)
class Assertion:
    id: str
    subject: str
    kind: str            # outcome|requirement|preference|assumption|proposal|decision|observation|responsibility
    polarity: str        # normative|factual
    content: str
    scope: str
    party: str
    authority_basis: str
    source_artifact: str          # retained artifact + sha prefix
    valid_time: str = "unstated"
    record_time: str = "2026-08-06"


@dataclass(frozen=True)
class Evidence:
    id: str
    bears_on: str
    relation: str        # supports|challenges
    method_class: str    # measurement|benchmark|simulation|...|documented-statement
    detail: str
    artifact: str


@dataclass(frozen=True)
class Dispute:
    id: str
    challenges: str
    by: str
    grounds: str
    proposed_alternative: str
    resolution: str      # resolved(...) | not-established-in-bounded-corpus


@dataclass(frozen=True)
class LifecycleEvent:
    id: str
    assertion: str
    action: str          # proposed|recorded|accepted|rejected|superseded|withdrawn
    by: str
    authority_basis: str
    effective_time: str
    record_time: str


@dataclass
class Store:
    assertions: dict = field(default_factory=dict)
    evidence: list = field(default_factory=list)
    disputes: list = field(default_factory=list)
    events: list = field(default_factory=list)
    evaluations: list = field(default_factory=list)   # none created in E3

    def add_assertion(self, a):
        if a.id in self.assertions:
            raise ValueError("duplicate id -- records are immutable, revise instead")
        self.assertions[a.id] = a

    def standing(self, aid):
        acts = [e.action for e in self.events if e.assertion == aid]
        return acts[-1] if acts else "absent"

    def evidence_for(self, aid):
        return [e for e in self.evidence if e.bears_on == aid]

    def disputes_for(self, aid):
        return [d for d in self.disputes if d.challenges == aid]


S = Store()

# ---------------------------------------------------------------- fixtures F1-F5
S.add_assertion(Assertion(
    "A-NZ-001", "S-NZ-HOUSEHOLD-BALANCE", "requirement", "normative",
    "normal-household electricity consumed over the test year must not exceed roof-PV generation",
    "NZERTF Year 1; household loads only (garage & instrumentation excluded)",
    "NIST", "facility owner / requirements setter",
    "bsc-rr-1401-view-snapshot b8f06fc8"))
S.evidence.append(Evidence("EV-01", "A-NZ-001", "supports", "documented-statement",
    "'Only electricity for normal household use is subject to the net-zero energy use requirement.'",
    "bsc-rr-1401-view-snapshot b8f06fc8"))
S.events.append(LifecycleEvent("LE-01", "A-NZ-001", "recorded", "project", "custody", "2011", "2026-08-05"))
S.events.append(LifecycleEvent("LE-02", "A-NZ-001", "accepted", "NIST", "facility owner", "2011", "2026-08-05"))

S.add_assertion(Assertion(
    "A-NZ-ASM-01", "S-NZ-OCCUPANCY", "assumption", "factual",
    "a virtual family of four occupies the facility on the published schedule",
    "NZERTF both test years", "NIST", "research operator",
    "nist-data-portal-snapshot 53424a33"))
S.evidence.append(Evidence("EV-02", "A-NZ-ASM-01", "supports", "documented-statement",
    "portal describes simulated occupancy", "nist-data-portal-snapshot 53424a33"))
S.events.append(LifecycleEvent("LE-03", "A-NZ-ASM-01", "recorded", "project", "custody", "2013", "2026-08-05"))

S.add_assertion(Assertion(
    "A-NZ-SIM-01", "S-NZ-DEFROST-ENERGY", "observation", "factual",
    "original detailed model predicted 0 kWh heat-pump defrost energy for Year 1",
    "model world; original (unmodified) model; Year 1 period",
    "NIST authors", "publication authors",
    "stage-4 pmc6506832 snapshot 51ad30f3"))
S.evidence.append(Evidence("EV-03", "A-NZ-SIM-01", "supports", "simulation",
    "article: model 'did not predict any of the 423 kWh of energy used ... for defrost cycles'",
    "stage-4 pmc6506832 snapshot 51ad30f3"))
S.events.append(LifecycleEvent("LE-04", "A-NZ-SIM-01", "recorded", "project", "custody", "2017", "2026-08-06"))

S.add_assertion(Assertion(
    "A-NZ-OBS-0001", "S-ELEC-HRV-ENERGY", "observation", "factual",
    "Elec_EnergyHRV = 53.63433074951172 Wh cumulative since midnight",
    "channel Elec_EnergyHRV; hour ending 2013-07-01 00:00:00-04:00",
    "NIST", "measurement custodian",
    "electrical-hourly-year1 6f85c746 (matches NIST published hash)",
    valid_time="2013-07-01T00:00:00-04:00"))
S.evidence.append(Evidence("EV-04", "A-NZ-OBS-0001", "supports", "measurement",
    "instrumented channel; metadata retained; file hash matches NIST list",
    "electrical-hourly-year1 6f85c746"))
S.events.append(LifecycleEvent("LE-05", "A-NZ-OBS-0001", "recorded", "project", "custody",
                               "2013-07-01", "2026-08-05"))

S.add_assertion(Assertion(
    "A-CP-014", "S-CP-OVERHEAD", "observation", "factual",
    "one-thread overhead 6% (Intel Skylake) / 5% (AMD Zen 3)",
    "pyperformance 1.0.6; baseline 018be4c; historical PEP 703 revision",
    "PEP 703 author", "proposer reporting own measurements",
    "pep-0703 pinned rst 8dfe19b2 / 5dfac740"))
S.evidence.append(Evidence("EV-05", "A-CP-014", "supports", "benchmark",
    "overhead table in pinned PEP revision", "pep-0703 rst"))
S.events.append(LifecycleEvent("LE-06", "A-CP-014", "recorded", "project", "custody", "2023", "2026-08-05"))

S.add_assertion(Assertion(
    "A-CP-020", "S-CP-OVERHEAD", "observation", "factual",
    "overhead 11% (Cascade Lake); 14% after cycle-GC adjustment; 15% best estimate",
    "Faster CPython measurements; different machine and method",
    "Faster CPython team", "team reporting own measurements",
    "discussion-26503 snapshot"))
S.evidence.append(Evidence("EV-06", "A-CP-020", "supports", "benchmark",
    "figures stated in acceptance discussion", "discussion-26503 snapshot"))
S.events.append(LifecycleEvent("LE-07", "A-CP-020", "recorded", "project", "custody", "2023", "2026-08-05"))

S.disputes.append(Dispute("D-CP-001", "A-CP-014", "Faster CPython team",
    "generality/applicability: different machine, comparison method, adjustments",
    "A-CP-020", "not-established-in-bounded-corpus"))

results = {}

# ---------------------------------------------------------------- C1 simultaneity
ev = S.evidence_for("A-CP-014")
dp = S.disputes_for("A-CP-014")
st = S.standing("A-CP-014")
c1 = (len(ev) == 1 and ev[0].method_class == "benchmark"
      and len(dp) == 1 and st == "recorded" and len(S.evaluations) == 0)
results["C1"] = c1
emit("C1 simultaneity: %s" % ("PASS" if c1 else "FAIL"))
emit("   A-CP-014 holds AT ONCE: evidence=benchmark | disputed=%s | standing=%s | borrowed verdicts=%d"
     % (bool(dp), st, len(S.evaluations)))

# ---------------------------------------------------------------- C2 flattening loss
H4 = {"proposed", "assumed", "derived", "simulated", "tested", "measured", "proven", "disputed"}

def facts(aid):
    """The separate facts the record holds, phrased in H4's own vocabulary where possible."""
    a = S.assertions[aid]
    out = set()
    for e in S.evidence_for(aid):
        out.add({"measurement": "measured", "benchmark": "measured",
                 "simulation": "simulated", "documented-statement": "documented"}[e.method_class])
    if S.disputes_for(aid):
        out.add("disputed")
    if a.kind == "assumption":
        out.add("assumed")
    if a.kind == "requirement":
        out.add("accepted-requirement")     # no H4 word exists for this
    return out

emit("")
emit("C2 flattening loss under single H4 enum:")
total_loss = 0
for aid in S.assertions:
    f = facts(aid)
    legal = f & H4
    best = max(len(legal & {x}) for x in H4) if legal else 0  # single label covers at most 1 fact
    covered = 1 if legal else 0
    loss = len(f) - covered
    total_loss += max(loss, 0)
    label = (sorted(legal)[0] if legal else "NO LEGAL VALUE")
    emit("   %-14s facts=%-38s single-label=%-14s facts lost=%d"
         % (aid, "/".join(sorted(f)), label, max(loss, 0)))
c2 = total_loss >= 1
results["C2"] = c2
emit("   => information lost across store: %d fact(s): %s" % (total_loss, "PASS" if c2 else
     "FAIL -- single field sufficed: DESIGN'S MULTI-DIMENSION CLAIM FALSIFIED"))

# ---------------------------------------------------------------- C3 separation
by_kind = {k: [a.id for a in S.assertions.values() if a.kind == k] for k in
           {"requirement", "assumption", "observation"}}
by_method = {}
for e in S.evidence:
    by_method.setdefault(e.method_class, []).append(e.bears_on)
disputed = [d.challenges for d in S.disputes]
c3 = (by_kind["requirement"] == ["A-NZ-001"]
      and by_kind["assumption"] == ["A-NZ-ASM-01"]
      and set(by_method["simulation"]) == {"A-NZ-SIM-01"}
      and set(by_method["measurement"]) == {"A-NZ-OBS-0001"}
      and set(by_method["benchmark"]) == {"A-CP-014", "A-CP-020"}
      and disputed == ["A-CP-014"])
results["C3"] = c3
emit("")
emit("C3 separation (intended/assumed/simulated/measured/disputed distinct + queryable): %s"
     % ("PASS" if c3 else "FAIL"))

# ---------------------------------------------------------------- C4 immutability
emit("")
mut_blocked = False
try:
    S.assertions["A-NZ-001"].content = "tampered"
except dataclasses.FrozenInstanceError:
    mut_blocked = True
before = S.assertions["A-NZ-001"].content
S.events.append(LifecycleEvent("LE-08", "A-NZ-001", "superseded", "NIST", "facility owner",
                               "2015", "2026-08-06"))
after_standing = S.standing("A-NZ-001")
history = [e.action for e in S.events if e.assertion == "A-NZ-001"]
c4 = (mut_blocked and S.assertions["A-NZ-001"].content == before
      and after_standing == "superseded"
      and history == ["recorded", "accepted", "superseded"])
results["C4"] = c4
emit("C4 immutability + event-projected standing: %s" % ("PASS" if c4 else "FAIL"))
emit("   in-place edit blocked=%s | original content intact=%s | standing now=%s | history=%s"
     % (mut_blocked, S.assertions["A-NZ-001"].content == before, after_standing, history))

# ---------------------------------------------------------------- C5 coexistence
same_subj = [a.id for a in S.assertions.values() if a.subject == "S-CP-OVERHEAD"]
c5 = sorted(same_subj) == ["A-CP-014", "A-CP-020"]
results["C5"] = c5
emit("")
emit("C5 coexistence of contradicting reports on one subject, no dedup: %s (%s)"
     % ("PASS" if c5 else "FAIL", same_subj))

# ---------------------------------------------------------------- C6 v0.4 discipline
d = S.disputes[0]
c6 = (d.resolution == "not-established-in-bounded-corpus" and len(S.evaluations) == 0
      and S.standing("A-CP-014") == "recorded")
results["C6"] = c6
emit("")
emit("C6 v0.4 discipline (no borrowed acceptance, no 2023-vs-2025 comparison, custody-honest dispute): %s"
     % ("PASS" if c6 else "FAIL"))

# ---------------------------------------------------------------- verdict
emit("")
overall = all(results.values())
emit("== E3 RUN 1 VERDICT: %s  (%s) ==" % ("ALL CHECKS PASS" if overall else "FAILURES PRESENT",
     ", ".join("%s=%s" % (k, "P" if v else "F") for k, v in sorted(results.items()))))
emit("NOTE: a pass does not convert any hypothesis into fact (roadmap standing rule).")

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "E3-RUN-1-output.txt"),
             "w", encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if overall else 1)
