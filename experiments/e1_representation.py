"""Stage 4 / E1 -- one core model over both anchors + 20 real briefs. THROWAWAY.

Scenarios (pre-declared in STAGE-4-EXPERIMENT-PLAN.md + P1 registry):
  S1a both anchors' bounded assertion sets through the same envelope
  S1b all 20 briefs at principal-assertion depth (4-6 assertions each)
  S1c corpus kind-coverage matrix (each kind exercised by BOTH families?)
  S1d mechanical firewall: schema extension attempt must fail
  S1e honest absence: Sydney's 'no budget cap' as documented absence, not default
Output: console + docs/experiments/runs/E1-RUN-1-output.txt
"""
import io, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from core_model import Store, Assertion, Qty, KINDS

OUT = []
def emit(s=""):
    print(s); OUT.append(s)

S = Store()
FAIL = []

def A(bid, n, kind, pol, content, scope, party, basis, art, qty=None):
    aid = "%s-%02d" % (bid, n)
    try:
        a = Assertion(aid, "SUBJ-" + bid, kind, pol, content, scope, party, basis, art, qty)
        S.add(a); S.record(aid)
        return True
    except (ValueError, TypeError) as e:
        FAIL.append((aid, str(e))); return False

# ---------------- S1a anchors (bounded principal sets) ----------------
ANCH = "anchor sources: stage-2 manifest artifacts"
A("NZ", 1, "outcome", "normative", "annual net-zero operation with healthy indoor conditions", "facility, continuing", "NIST", "owner", ANCH)
A("NZ", 2, "requirement", "normative", "household electricity consumed <= roof-PV generated over test year", "household loads only", "NIST", "owner", ANCH)
A("NZ", 3, "requirement", "normative", "ventilation/IAQ per design specification", "facility", "NIST", "owner", ANCH)
A("NZ", 4, "preference", "normative", "maximize winter solar heat gain through south first-floor windows", "4 porch windows", "BSC/NIST", "design team", ANCH)
A("NZ", 5, "proposal", "normative", "deep front porch design", "south elevation", "BSC", "design co-author", ANCH)
A("NZ", 6, "decision", "normative", "trade-off resolved in favour of porch benefits", "south glazing", "BSC/NIST", "design authority", ANCH)
A("NZ", 7, "assumption", "factual", "virtual family of four occupies per published schedule", "both test years", "NIST", "operator", ANCH)
A("NZ", 8, "observation", "factual", "Elec_EnergyHRV first hour", "2013-07-01 00:00-04:00", "NIST", "custodian", ANCH, Qty(53.63433074951172, "Wh"))
A("NZ", 9, "responsibility", "normative", "NIST is measurement custodian and publisher", "facility data", "NIST", "owner", ANCH)
A("CP", 1, "outcome", "normative", "usable multicore thread parallelism in CPython", "language runtime, continuing", "proposer/community", "PEP process", ANCH)
A("CP", 2, "proposal", "normative", "PEP 703: make the GIL optional (one detailed means, alternatives documented)", "CPython", "S. Gross", "proposer", ANCH)
A("CP", 3, "decision", "normative", "conditional acceptance: gradual, reversible rollout", "CPython", "Steering Council", "SC authority", ANCH)
A("CP", 4, "requirement", "normative", "perf target 10%; up to 15% needs advance SC discussion; memory <15%, hard 20%", "free-threaded build", "Steering Council", "SC authority", ANCH)
A("CP", 5, "preference", "normative", "overhead ideally comfortably below 10%", "free-threaded build", "PEP 779 authors", "authors", ANCH)
A("CP", 6, "assumption", "factual", "pyperformance suite is informative for intended workloads", "benchmarking", "community", "practice", ANCH)
A("CP", 7, "observation", "factual", "one-thread overhead 6%/5% (Skylake/Zen3)", "pyperformance 1.0.6, baseline 018be4c", "PEP author", "own measurement", ANCH, Qty(5.5, "%", 0.5, "range of two machines"))
A("CP", 8, "responsibility", "normative", "Steering Council decides acceptance and phase transitions", "CPython governance", "PSF", "governance PEP", ANCH)

# ---------------- S1b twenty briefs (principal assertions) ----------------
REG = "P1-BRIEF-REGISTRY.md (access 2026-08-06)"
BRIEFS = {
 "B-P01": [("outcome","normative","vibrant, functionally versatile central library as meeting place","Helsinki centre","City of Helsinki","competition organiser"),
  ("requirement","normative","room programme area 10,000 m2","building",None,None,Qty(10000,"m2")),
  ("requirement","normative","energy consumption target ~120 kWh/m2/yr","building",None,None,Qty(120,"kWh/m2/yr")),
  ("assumption","factual","estimated building cost 69.9 MEUR","project",None,None,Qty(69.9e6,"EUR")),
  ("responsibility","normative","jury selects stage-2 entrants and winner","competition",None,None)],
 "B-P02": [("outcome","normative","art museum for 20th/21st-century and Nordic art","South Harbor, Helsinki","Guggenheim Foundation","sponsor"),
  ("requirement","normative","site: Etelasatama waterfront adjacent to market hall","site",None,None),
  ("requirement","normative","anonymous submission; stage 1 due 2014-09-10","process",None,None),
  ("responsibility","normative","11-member jury selects six finalists","competition",None,None)],
 "B-P03": [("outcome","normative","highly efficient innovative solar-powered house","competition build","US DOE","organiser"),
  ("requirement","normative","comply with Solar Decathlon building code","build",None,None),
  ("requirement","normative","score across ten contests incl. measured energy performance","competition",None,None),
  ("responsibility","normative","juries and instrumented measurement decide contest scores","competition",None,None)],
 "B-P04": [("outcome","normative","sub-scale 3D-printed habitat","Phase 3 on-site","NASA","challenge sponsor"),
  ("requirement","normative","use indigenous materials with or without mission recyclables","materials",None,None),
  ("requirement","normative","Level 1: BIM model of 1,000 ft2 habitat supporting 4 astronauts for 1 year incl. life support","virtual level",None,None,Qty(1000,"ft2")),
  ("requirement","normative","registration window 2017-11-07 to 2018-02-15","process",None,None),
  ("observation","factual","total prize purse 2 MUSD","challenge",None,None,Qty(2e6,"USD"))],
 "B-P05": [("outcome","normative","implementable resilience solutions for the Sandy-affected region","region","HUD/Task Force","federal sponsor"),
  ("requirement","normative","multidisciplinary teams; regional analysis before local design","process",None,None),
  ("responsibility","normative","teams engage residents, organisations, officials during research phase","process",None,None),
  ("decision","normative","seven winning proposals allocated 920 MUSD CDBG-DR","outcome 2014",None,None,Qty(9.2e8,"USD"))],
 "B-P06": [("outcome","normative","a national opera house on Bennelong Point","Sydney","NSW Government","state sponsor"),
  ("requirement","normative","large hall ~2,800 seats for opera and symphony","programme",None,None,Qty(2800,"seats")),
  ("requirement","normative","second hall ~1,100 seats for drama","programme",None,None,Qty(1100,"seats")),
  ("requirement","normative","anonymous single-stage competition; winner gets the commission","process",None,None),
  ("observation","factual","brief states no construction budget and no time frame","brief content",None,None)],
 "B-P07": [("outcome","normative","restore and rejuvenate Flinders Street Station and precinct","Melbourne","Victorian Government","state sponsor"),
  ("requirement","normative","respect heritage while improving transport function","design",None,None),
  ("requirement","normative","precinct/urban integration along the Yarra","design",None,None),
  ("observation","factual","prize pool 1 MAUD","competition",None,None,Qty(1e6,"AUD")),
  ("responsibility","normative","jury chaired by Victorian Government Architect assesses","competition",None,None)],
 "B-P08": [("outcome","normative","carbon-neutral resilient regeneration of underused sites","member-city sites","C40","network organiser"),
  ("requirement","normative","projects must aspire to zero carbon with reliable emissions assessment","proposal",None,None),
  ("requirement","normative","two phases: expression of interest, then full proposal","process",None,None),
  ("responsibility","normative","bidder provides the carbon assessment","proposal",None,None),
  ("preference","normative","favour ambitious climate solutions with tangible community benefit","evaluation",None,None)],
 "B-P09": [("outcome","normative","the most beautiful office building in the world, as working newspaper HQ","Michigan Ave site","Chicago Tribune","sponsor"),
  ("requirement","normative","programme: offices, printing facilities, lobbies","building",None,None),
  ("observation","factual","prize money 100,000 USD; ~263 entries; 10 invited firms paid","competition 1922",None,None,Qty(1e5,"USD")),
  ("preference","normative","artistic nobility balanced with business effectiveness","design",None,None)],
 "B-S01": [("outcome","normative","maintain and evolve QUIC and its deployability","IETF QUIC WG","IETF","charter"),
  ("requirement","normative","adoption strongly motivated by production deployments at scale","WG scope",None,None),
  ("requirement","normative","new congestion control schemes are out of scope","WG scope",None,None),
  ("requirement","normative","TLS is default security; no unprotected mode effort","protocol",None,None)],
 "B-S02": [("outcome","normative","modern date/time API replacing Date","ECMAScript","TC39 champions","proposal champions"),
  ("requirement","normative","all Temporal objects immutable","API",None,None),
  ("requirement","normative","24-hour clock; leap seconds excluded","semantics",None,None),
  ("observation","factual","proposal at Stage 4","TC39 process 2026",None,None)],
 "B-S03": [("outcome","normative","node-to-pod and pod-to-pod isolation via user namespaces","Kubernetes","SIG-Node","KEP process"),
  ("requirement","normative","map container UIDs/GIDs to different host IDs","pods",None,None),
  ("requirement","normative","non-goal: running kubelet/runtimes unprivileged","scope",None,None),
  ("observation","factual","alpha 1.25 -> beta 1.30/1.33 -> GA 1.36","rollout",None,None)],
 "B-S04": [("outcome","normative","named subexpressions via := for readability","Python","PEP 572 authors","PEP process"),
  ("requirement","normative","no new scope; defined scoping rules","semantics",None,None),
  ("observation","factual","accepted 2018 amid documented controversy","process",None,None)],
 "B-S05": [("outcome","normative","workable post-BDFL governance","Python project","PEP 8016 authors","community vote"),
  ("requirement","normative","five-member steering council, elections each release cycle","governance",None,None),
  ("requirement","normative","council powers bounded; community can amend","governance",None,None),
  ("decision","normative","selected by community vote Dec 2018","process",None,None)],
 "B-S06": [("outcome","normative","borrow-checking based on liveness (non-lexical lifetimes)","Rust compiler","Rust teams","RFC process"),
  ("requirement","normative","backwards compatible with existing safe code","language",None,None),
  ("requirement","normative","implemented on MIR","compiler",None,None)],
 "B-S07": [("outcome","normative","predictable version-support windows across the ecosystem","NumPy ecosystem","NumPy community","NEP process"),
  ("requirement","normative","support Python releases 42 months; NumPy releases 24 months","policy",None,None,Qty(42,"months")),
  ("preference","normative","downstream projects adopt the same schedule","ecosystem",None,None)],
 "B-S08": [("outcome","normative","standardized WebAssembly core plus JS/Web APIs","the Web","W3C WASM WG","W3C charter"),
  ("requirement","normative","compact, sandboxed, portable execution","design",None,None),
  ("responsibility","normative","WG delivers spec on charter timeline","process",None,None)],
 "B-S09": [("outcome","normative","improved HTTP transport (HTTP/2)","the Web","IETF httpbis","charter"),
  ("requirement","normative","preserve HTTP semantics","protocol",None,None),
  ("requirement","normative","deployable on the existing Internet; start from proposals incl. SPDY","process",None,None)],
 "B-S10": [("outcome","normative","parametric polymorphism (generics) for Go","Go language","proposal authors","proposal process"),
  ("requirement","normative","backwards compatible; minimal language change","language",None,None),
  ("decision","normative","accepted Feb 2021","process",None,None)],
 "B-S11": [("outcome","normative","modern safer TLS (1.3)","Internet","IETF TLS WG","charter"),
  ("requirement","normative","remove obsolete cryptography","protocol",None,None),
  ("requirement","normative","reduce handshake latency (1-RTT/0-RTT)","protocol",None,None),
  ("preference","normative","engage formal analysis before finalisation","process",None,None)],
}

per_brief = {}
for bid, rows in BRIEFS.items():
    ok = True
    for i, row in enumerate(rows, 1):
        kind, pol, content, scope = row[0], row[1], row[2], row[3]
        party = row[4] if len(row) > 4 and row[4] else bid + " sponsor"
        basis = row[5] if len(row) > 5 and row[5] else "brief issuer"
        qty = row[6] if len(row) > 6 else None
        ok = A(bid, i, kind, pol, content, scope, party, basis, REG, qty) and ok
    per_brief[bid] = ok

# ---------------- checks ----------------
emit("S1a anchors: %d assertions stored, failures so far: %d" % (17, len(FAIL)))
emit("")
emit("S1b per-brief representability (principal-assertion depth):")
for bid in sorted(per_brief):
    emit("   %-6s %s" % (bid, "PASS" if per_brief[bid] else "FAIL"))
s1b = all(per_brief.values()) and not FAIL

emit("")
kinds_used = {}
for a in S.assertions.values():
    fam = ("physical" if a.id.startswith(("NZ", "B-P")) else "software")
    kinds_used.setdefault(a.kind, set()).add(fam)
emit("S1c kind coverage across families:")
s1c = True
for k in sorted(KINDS - {"discrepancy"}):
    fams = kinds_used.get(k, set())
    both = fams == {"physical", "software"}
    s1c = s1c and both
    emit("   %-15s %-30s %s" % (k, "/".join(sorted(fams)) or "UNUSED", "ok" if both else "NOT BOTH"))

emit("")
try:
    Assertion("X-1", "S", "requirement", "normative", "x", "s", "p", "b", "a", seat_count=2800)
    s1d = False
except TypeError:
    s1d = True
emit("S1d firewall (adding a domain field 'seat_count' must fail): %s" % ("PASS" if s1d else "FAIL"))

sydney_abs = S.assertions.get("B-P06-05")
s1e = sydney_abs is not None and sydney_abs.kind == "observation" and "no construction budget" in sydney_abs.content
emit("S1e honest absence (Sydney no-budget recorded as documented absence, no default invented): %s"
     % ("PASS" if s1e else "FAIL"))

emit("")
total = len(S.assertions)
emit("store: %d assertions over %d subjects; envelope violations: %d" %
     (total, len({a.subject for a in S.assertions.values()}), len(FAIL)))
for f in FAIL:
    emit("   VIOLATION: %s -> %s" % f)

overall = s1b and s1c and s1d and s1e
emit("")
emit("== E1 RUN 1 VERDICT: %s ==" % ("ALL SCENARIOS PASS" if overall else "FAILURES PRESENT"))
emit("Scenario-bounded: principal-assertion depth over 2 anchors + 20 briefs; NOT full-text encoding; not a universality proof.")

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "E1-RUN-1-output.txt"), "w", encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if overall else 1)
