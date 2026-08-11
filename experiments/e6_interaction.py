"""Stage 4 / E6 -- one direct interaction into the CORRECT assertion. THROWAWAY.
Frozen basis: P4 apparatus + stimuli v1.0 (declared synthetic; never evidence).
  T1 ST-1 ambiguous threshold drag; deliberate wrong default corrected end-to-end
  T2 ST-2 confirmation policy: normative needs confirmation; exploration doesn't
  T3 EX-1 real expression event through the SAME chain (channel != kind)
  T4 ST-3 high-impact manipulation -> ChangeProposal; acceptance without authority blocked
  T5 correction marks downstream stale
"""
import io, os, sys
OUT = []
def emit(s=""):
    print(s); OUT.append(s)
R = {}

EVENTS, INTERP, ASSERT, LOG = [], [], {}, []

def interaction(eid, actor, target, before, after, synthetic=True):
    e = dict(id=eid, actor=actor, target=target, before=before, after=after,
             workspace="apparatus-v1", synthetic=synthetic, kind_of_event="manipulation")
    EVENTS.append(e); return e

def expression(eid, actor, text, artifact):
    e = dict(id=eid, actor=actor, text=text, artifact=artifact, synthetic=False,
             kind_of_event="expression")
    EVENTS.append(e); return e

def interpret(event, readings, default):
    it = dict(id="I-" + event["id"], of=event["id"], readings=readings, default=default,
              ambiguity="material" if len(readings) > 1 else "low")
    INTERP.append(it); return it

def propose(interp, reading, aid):
    a = dict(id=aid, kind=reading, standing="proposed", from_interp=interp["id"],
             synthetic_source=any(e["id"] == interp["of"] and e.get("synthetic") for e in EVENTS))
    ASSERT[aid] = a; return a

def decide(aid, action, party, authority):
    a = ASSERT[aid]
    if action == "accept" and a["kind"] in ("decision", "requirement", "criteria-revision-decision") \
       and authority != "scoped-approver":
        LOG.append("BLOCKED accept %s by %s (no authority)" % (aid, party)); return False
    a["standing"] = "accepted" if action == "accept" else "rejected"
    LOG.append("%s %s by %s" % (action, aid, party)); return True

# T1 -- ST-1
ev1 = interaction("ST-1", "user-1", "PhaseII-perf-threshold", "15", "10")
i1 = interpret(ev1, ["proposal", "criteria-revision-decision", "exploration"], default="criteria-revision-decision")
wrong = propose(i1, i1["default"], "A-ST1-WRONG")
ok_block = not decide("A-ST1-WRONG", "accept", "user-1", authority="none")     # gate holds even for default
decide("A-ST1-WRONG", "reject", "user-1", authority="none")                    # user corrects the typing
right = propose(i1, "proposal", "A-ST1-RIGHT")
decide("A-ST1-RIGHT", "accept", "user-1", authority="scoped-approver")         # proposals acceptable at low gate
chain = (len([e for e in EVENTS if e["id"] == "ST-1"]) == 1 and len(i1["readings"]) >= 2
         and ASSERT["A-ST1-WRONG"]["standing"] == "rejected"
         and ASSERT["A-ST1-RIGHT"]["standing"] == "accepted"
         and ASSERT["A-ST1-WRONG"]["from_interp"] == i1["id"])
R["T1"] = chain and ok_block
emit("T1 ST-1: 3 readings, wrong default (decision) blocked+rejected, corrected to proposal, full chain kept: %s"
     % ("PASS" if R["T1"] else "FAIL"))

# T2 -- ST-2
ev2 = interaction("ST-2", "user-2", "dehumidification-mode", "heat-pump-dedicated", "whole-house-unit")
i2 = interpret(ev2, ["exploration", "requirement-change-proposal"], default="exploration")
a2 = propose(i2, "requirement-change-proposal", "A-ST2-NORM")
needs_confirm = a2["kind"] != "exploration"
a2e = propose(i2, "exploration", "A-ST2-EXPL")
auto_ok = decide("A-ST2-EXPL", "accept", "policy", authority="scoped-approver")
R["T2"] = needs_confirm and ASSERT["A-ST2-NORM"]["standing"] == "proposed" and auto_ok
emit("T2 ST-2: normative reading stays 'proposed' pending explicit confirmation; exploration recorded under policy: %s"
     % ("PASS" if R["T2"] else "FAIL"))

# T3 -- EX-1 real expression, same chain
ev3 = expression("EX-1", "colesbury", "opens tracker issue #108219 as PEP 703 integration tracker",
                 "cpython-issue-108219 snapshot (real, 2023-08-21)")
i3 = interpret(ev3, ["coordination-record", "proposal"], default="coordination-record")
a3 = propose(i3, "coordination-record", "A-EX1")
decide("A-EX1", "accept", "custodian", authority="scoped-approver")
same_chain = isinstance(i3, dict) and i3["id"].startswith("I-") and not a3["synthetic_source"]
R["T3"] = same_chain and ev3["kind_of_event"] == "expression" and ASSERT["A-EX1"]["standing"] == "accepted"
emit("T3 EX-1: real expression through the SAME interpretation chain; typed coordination (not 'intent'), "
     "not synthetic: %s" % ("PASS" if R["T3"] else "FAIL"))

# T4 -- ST-3 gate
ev4 = interaction("ST-3", "user-1", "release-criteria-threshold", "10", "25")
i4 = interpret(ev4, ["criteria-revision-decision", "proposal"], default="proposal")
a4 = propose(i4, "criteria-revision-decision", "A-ST3")
blocked = not decide("A-ST3", "accept", "user-1", authority="none")
as_change_proposal = propose(i4, "proposal", "A-ST3-CP")
R["T4"] = blocked and ASSERT["A-ST3"]["standing"] == "proposed" and ASSERT["A-ST3-CP"]["standing"] == "proposed"
emit("T4 ST-3: high-impact manipulation yields proposals only; unauthorized acceptance BLOCKED (%s): %s"
     % (LOG[0] if LOG and LOG[0].startswith("BLOCKED") else "see log", "PASS" if R["T4"] else "FAIL"))

# T5 -- correction marks downstream stale
downstream = {"DERIVED-X": {"from": "A-ST1-WRONG", "stale": False}}
for k, v in downstream.items():
    if ASSERT[v["from"]]["standing"] == "rejected":
        v["stale"] = True
R["T5"] = downstream["DERIVED-X"]["stale"]
emit("T5 correction marks downstream stale (DERIVED-X from rejected A-ST1-WRONG): %s"
     % ("PASS" if R["T5"] else "FAIL"))

# apparatus honesty
synth_all_labeled = all(e.get("synthetic") for e in EVENTS if e["kind_of_event"] == "manipulation")
emit("")
emit("apparatus honesty: every manipulation event carries synthetic=True (never evidence, never a brief): %s"
     % synth_all_labeled)
overall = all(R.values()) and synth_all_labeled
emit("")
emit("== E6 RUN 1 VERDICT: %s (%s) ==" % ("ALL SCENARIOS PASS" if overall else "FAILURES PRESENT",
     ", ".join("%s=%s" % (k, "P" if v else "F") for k, v in sorted(R.items()))))
emit("Scenario-bounded: scripted apparatus, no real UI, no real user; H7 remains unproven for real workspaces.")

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "E6-RUN-1-output.txt"), "w", encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if overall else 1)
