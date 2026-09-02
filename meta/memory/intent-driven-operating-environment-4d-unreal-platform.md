# Standing owner decision — 4D experience with Unreal Engine C++

**Date:** 30 August 2026 · **Decider:** Nandha (owner) · **Record:**
`docs/research/purpose-to-reality/OWNER-DIRECTION-4D-EXPERIENCE-UNREAL-CPP-2026-08-30.md`

## The decision

1. **NEXA's display/experience is always described and built as 4D, never 3D.**
   Owner's words (substance verbatim): "our vision is 4d not 3d… 4d is display
   with unreal engine power in c++." 4D = time-aware accountable state:
   geometry/state(t) + loads(t) + motion/contact(t) + user change events(t) +
   recomputed results(t) + preserved before/after history. A 3D snapshot is one
   frame of that, not the vision.
2. **Platform fixed: Unreal Engine with C++** for the interactive application/
   experience layer of this project (the product-slice track). Boundaries:
   Unreal is projection and interaction only — never the authoritative semantic
   record, never the scientific verifier; independent deterministic
   recomputation stays mandatory so visuals cannot certify themselves.
3. Forward documents write 4D directly; already-hashed documents were corrected
   by appended banners with their pre-banner SHA-256 preserved (the three
   proof-sample/roadmap docs carry these banners).

## Same-day housekeeping decision

All F-35-related .md/PDF material was separated into its own track so nothing
mixes with the stool product-slice work:
- docs → `docs/research/f35-engine-track/` (51 documents)
- evidence → `evidence/f35-engine-track/recorded-reality-run-2/` (3 sources + 2 manifests)
- byte-identity verified per file in `F35-TRACK-RELOCATION-MAP-v1.0.json`
  (Stage-7 held-out relocation precedent); frozen manifests recording old paths
  stay valid history, the map is the authoritative pointer.

**Why:** the F-35 purpose chain ended at final gate v1.3 in
`HOLD(NO_EVIDENCE_DERIVED_SOLUTION_METHOD)`; the owner authorized product-slice
preparation (gate option 1), and the proposed first proof is PS-001 (owned
work-stool stability article) with roadmap PS0–PS11.

## PS-001 execution state (updated 30 Aug 2026, later same day)

Owner approved PS0 verbatim ("perfect yes i approve… cover one by one on that
folder from ps0 to ps11"). **PS0–PS7 are all CLOSED/DEMONSTRATED** — each with
frozen controls, fault-proven detection, independent recomputation. Owner then
ordered (30 Aug, evening) ONE folder named `stool` for everything PS-001 now
and future: track relocated byte-verified (77 files,
`stool/STOOL-TRACK-RELOCATION-MAP-v1.0.json`) — closure records in
`stool/docs/`, engines in `stool/experiments/ps{1..8}-*/`; tests rerun green
after the move. All future stool work goes under `stool/`. Key computed results: baseline S1 margin
+102.834 N·m SATISFIED, S2 −9.851 N·m NOT satisfied; PS6 derived (never
authored) two least-change fixes for S2 — base radius 0.209887 m or column
mass ×1.541520, both bisected to margin 5.000001 N·m, seat-height route proven
insufficient within bounds; PS7 issued PS001-PROPOSAL-1/-2 (status PROPOSAL
only) with computed before/after and mechanically enumerated adverse
consequences; µ stays an open INFORMATION_REQUEST throughout.

**PS8 environment PROVISIONED (31 Aug 2026):** UE 5.8.2 on E: (no symbols),
VS 2022 Game-dev-C++ on E:, prereqs present; office WiFi blocks Epic servers
(launcher needs mobile hotspot; engine works offline); NexaStool4D C++ project
in stool/experiments/ps8-experience compiled green (toolchain proven).

**Chain corrected to v1.1 (31 Aug 2026)** after an owner-delivered review I
verified claim-by-claim (`stool/docs/REVIEW-RESPONSE-AND-CHAIN-v1.1-2026-08-31.md`):
PS2 v1.0 violated DERIVED custody (9 values — retyped v1.1; engine now
enforces custody + formula output units); Proposal 2 (column ×1.5415) was
built on a synthetic density mislabelled F-MASS — demoted to non-promotable
ABSTRACT_DIRECTION HOLD(PHYSICAL_MEANS_UNSPECIFIED); only PS001-PROPOSAL-1
(base radius 0.209887 m) survives; d(margin)/dR = 1085.916935 (not 1088);
PS10=explanation/responsibility/HOLD, PS11=vertical slice + hard stop.
Binding language: the benchmark is an authored model — physics is a
deterministic oracle inside frozen assumptions, never real-world ground truth
or safety.

**Second review → chain v1.2 (31 Aug 2026, later):** v1.1 custody was proven
forgeable (F-COM + invented operands accepted — I reproduced it). v1.2:
contract v1.1 adds F-STACK-Z/F-EQ + semantic custody rule; article_engine_v12
is contract-hash-pinned and RESOLVES operands + RECOMPUTES every DERIVED
value; PS6 v1.2 drops the extra-contractual ONLY_ONE HOLD; fault injection now
retained in-repo (`stool/experiments/fault-injection/` registry+driver+
machine receipt, 7/7); the four closure docs were restored to original bytes
(corrections in CLOSURE-SUPERSESSION-RECORD-2026-08-31.md — closed records
are NEVER edited, supersede separately); count discipline: PS0–PS7 = 8
checkpoints. **Third review → chain v1.3 (31 Aug, later):** v1.2 custody proven bypassable
again (self-ref F-EQ, 2-node cycle, relation substitution, NaN/Inf, dup JSON
keys — all reproduced) and the fault classifier proven unsound (suite-wide
crash counted as detection). v1.3: article_engine_v13 admits DERIVED only at
the fixed ADMISSIBLE_RELATIONS table (acyclic by construction) + finite
numbers + strict JSON; fault driver v1.3 requires per-case named ASSERTION
failures (8/8, receipt retained); chain rerun v1.3 identical numerics
(controls freeze `8B4E5CA9…B22C`). PS8 binds `PS8-INPUT-MANIFEST-v1.1.json`
(trust-anchored; its own sha pinned outside itself in PS8-MANIFEST-PIN:
`3E83870C…4A14` — compile-time constant). Honest display numbers frozen
(clearance +1e-6 N·m; partial 1085.916935 vs full-rebuild 1472.871690 N·m/m;
required µ S1 0.055253 / S2 0.138132). Owner requires design-before-code:
`PS8-SYSTEM-DESIGN-v1.1.md` governs (simplified per review: custody GATEWAY
subsystem, factories, fixed overlay set created once — NO pool, SYNCHRONOUS
recompute — NO worker queue until a perf receipt demands it, canonical
verdict mapping, full abs+rel tolerance, split baseline/proposal anchors,
one-directional event rule). PS8 makes no PS3-ledger claims (that's PS9).

**Fourth review → final PS8 gate (31 Aug, latest):** display-numbers JSON was
authored evidence → removed from the package (audit note only; PS8 DERIVES
clearance at runtime, reads PS5 partial from the verified artifact, shows µ
MISSING); fault driver v1.4 (mixed-crash-sound: total error_count==0
required; logs hashed; 8/8 re-run); exact-set = loader ALLOWLIST (no
directory scan); pin is a CANDIDATE until compiled into L0 (first L0 test);
binding artifacts now: manifest v1.2 `DCED7C1C…6D4C`, pin candidate
`7E74C47A…280A`, controls freeze v1.4 `6D5E09CB…69E3`. stool/ committed to
git on updated_vision (c18fe30, b10cf9e) with `stool/** -text` so EOL
conversion can never rewrite frozen bytes. Reviewer's verdict: no more
conceptual redesign — next action is L0 custody code, tests first.

**L0 custody CLOSED (31 Aug, fifth review + v1.1 fix):** C++ layer in
NexaStool4D/Source/NexaStool4D/Custody — compiled pin (proven by first
test), self-tested SHA-256, strict JSON (dup-key/NaN refusals), pinned
single-buffer manifest load with recomputed aggregate + exact schema
(bytes integer≥0, sha 64-hex, recipe pinned), loader ALLOWLIST, and
OS-final-path location custody (GetFinalPathNameByHandle; real mklink /J
junction test with byte-identical outside target refused). Fail-closed
output clearing on refusal. 9/9 automation tests green (clean receipt, old
receipt retained); C++ mutation campaign 4/4 detected
(fault-injection-L0/ registry+driver+receipt; source byte-restored;
post-restore control 9/9). Test seam LoadWithExpectedSha exists for
post-pin guards; production only calls LoadPinned. **L1 v1.1 CLOSED (31 Aug, sixth review):** production verdict gate
re-derives verdicts (forged verdict + correct margin = DISAGREEMENT); full
8-artifact provenance chain incl. PS6↔PS7↔geometry candidate binding; typed
extraction (unit/status/custody/finite) + recomputed relationships in
production; identity set-equality; fail-closed friction/collections/schema
pins; non-finite → DISAGREEMENT; six-value verdict round-trip.
ForgedPackageRefusals forges REAL packages (mutation + provenance-chain
rebinding) and proves deep guards by name. 17/17 tests; mutations 7/7
(registry/driver/receipt v1.1).

**PS8 CLOSED for machine scope (31 Aug):** L2 (custody gateway subsystem,
pure descriptors, stage + 4 fixed overlays) and L3 (orbit/scrub/switch,
one-directional event rule with re-entrancy guard, pure HUD model with all
honesty duties, red banner, -NexaPerfCapture) complete. 21/21 tests; 9/9
mutations (registry/driver/receipt v1.2); real rendered session verified
end-to-end; perf budget MET (99.87 avg / 66.42 worst fps at low scalability;
21.93 default attempt retained honestly). PS8-CONTROLS-FREEZE-v1.0
aggregate `5FAAB911…E590F` (45 files). Closure
`stool/docs/PS8-EXPERIENCE-CLOSURE-2026-08-31.md` — one OPEN
human-observation item: owner runs the app (Play or -game; mouse orbit,
wheel zoom, arrows scrub, Tab switch) and notes what they see. **Owner UI rejection → visual overhaul + run command (1 Sep, latest):** owner
called the earlier UI "totally looking very bad"; the visual layer was
rebuilt (orange upholstered seat with buttons, procedural curved backrest,
chrome pedestal/lift/collar/footrest, studio backdrop) with presentation
parts excluded from all physics and reporting PRESENTATION ONLY on click.
Assistant then added: ONE production command `stool\nexa-stool.cmd`
(`low|medium|high|epic|verify`; pure ASCII + CRLF — LF-only made cmd.exe eat
each line's first char) and SMOOTH free-angle orbit (desired-pose easing,
pitch −89..+80, either mouse button drags, A/D/W/S keys, F reframe, settle
dead-zone, pawn input disabled). Two real defects found and fixed: (1)
evidence overlays (both COM markers) were OCCLUDED by the new opaque shell →
now drawn in SDPG_Foreground (true positions, draw order only) — presentation
may never hide evidence; (2) the HUD re-measured/re-wrapped all ~40 lines
with font metrics EVERY frame, costing ~20 ms game thread → wrapping now
cached by HudRevision+width (avg 57.6→69.7 fps, p99 24→43.9). Diagnosed with
an on-screen stat unit capture (GPU 15 ms vs game 20.75 ms, 189 draws).
Renderer moved off UE5 world defaults (Lumen/VSM/TSR off) as a product
viewer. HONEST PERF RESULT: avg 69.67, p99 43.90, min 28.35, ONE frame of
1043 below 30 → budget_met FALSE under the frozen MINIMUM rule; not
reinterpreted (a percentile rule would need a new contract).
Note: `stool/experiments/ps8-experience/PS8-RUN-AND-CAMERA-NOTE-v1.0.md`.

**Eighth review → PS8/PS9/PS10 v1.2 (31 Aug):** nine defects, all
fixed. One directional light + point fill (zero engine warnings); arrow
strictly proportional and absent at zero load; render check REWRITTEN as
frame-difference segmentation (app captures all/minus-base/minus-column/
minus-seat/minus-stool/t0 + projected boxes) — receipt PASSED with 3.49%
stool-only coverage, all 3 components separately visible, arrow localised,
zero arrow px at t=0; render and perf are SEPARATE modes and budget_met now
requires MIN fps (37.09 ≥ 30); HUD wraps/scrolls with a panel and the camera
frames the stool beside it; PS9 v1.2 ingest is ATOMIC (validate all →
persist once; refusal leaves ledger byte-identical) and demands every
material interaction class; REAL session captured via -NexaQualifySession
driving the real handlers → own route run-v1.1/REAL-SESSION-LEDGER-v1.1.json
(15 real events + request, session_kind MACHINE_QUALIFICATION; run-v1.0
superseded by a note as it was 9 API-demo events + 1 real start); requests
bind BOTH baseline and proposal definition hashes; PS10 v1.2 typed
(exact arity + ordered input-unit signatures + leaf-unit checks), fail-closed
(structural problems are findings, never crashes) and explains FOUR trails
(baseline + proposal × 2 scenarios, 49 nodes each, margins anchored live).
Campaign v1.8: 34/34 mutations + structural claim S1 (atomicity, behavioural
proof + retained probe). Freezes PS8 v1.2 A6B63A10…, PS9 v1.2 8E07E98A…,
PS10 v1.2 0DE93244…. Doc: stool/docs/REVIEW-8-RESPONSE-PS8-PS10-v1.2-2026-08-31.md.
PS11 still withheld until the owner observes the corrected app.

**Seventh review → PS8/PS9/PS10 v1.1 (superseded by v1.2 above):** stool made VISIBLE
(lights/materials/floor/bounds-camera; machine render-check receipt PASSED
with retained screenshot); full interaction (click-select→drill, Space
play/pause, R replay, E full-chain explanation in-app, synchronized
comparison); overlays fixed (arrow at DECLARED offset; dual labelled COMs);
build-once geometry; REAL session capture: app writes material events →
PS9 v1.1 ingest validates+appends to the hash-chained ledger (real capture
now in run-v1.0 ledger, 11 events, sha 32F7E854…); owner_resolve
ACCEPT/REJECT with identity-honesty note ("owner-declared local identity")
and evidence binding; PS10 v1.1 = complete 49-node derivation graphs (π,
volumes, terms, projections, restoring, overturning, margin) with EVERY
intermediate recomputed from leaves by the verifier + live-ledger open
acts. C++ 22/22; PS9v11 11/11; PS10v11 13/13; fault campaign v1.7 27/27.
Freezes: PS8 v1.1 F40542B3…, PS9 v1.1 DA5A7645…, PS10 v1.1 577BEEAD….
PS11 stays withheld per the review until the owner observes the corrected
app. NOTHING COMMITTED (owner's git rule).

**PS9 + PS10 first pass (superseded by v1.1 above):** PS9 interaction
ledger on the PS3 core (session bound to PS8 freeze+pin; identity-checked
acts; fail-closed acceptance gate; RELEASE refused; 12/12 tests; real ledger
run-v1.0 with acceptance-request-0010 in state PROPOSED, sha `56D141A4…`).
PS10 explanation/responsibility/HOLD (19-node verdict trails, every node
value+formula+source-sha+responsibility; authored nodes impossible; 4
OWNER_PENDING items; nothing-hidden HOLD report; 10/10 tests; run state
`DAE20AB7…`). Fault campaign v1.6: 20/20 Python guards + 9/9 C++ guards
detected. **PS11 waits ONLY on three owner inputs** (see
stool/docs/PS11-READINESS-AND-OWNER-INPUTS-2026-08-31.md): (1) one
previously unseen purpose sentence, (2) the PS8 observation from running
the app, (3) the acceptance judgment on acceptance-request-0010. µ stays an
optional open INFORMATION_REQUEST. Hard stop after PS11.

**L1 Domain first pass (superseded by v1.1 above):** StoolRecords (fail-closed typed records +
cross-binding re-checks), MarginProjector (masses recomputed from verified
definitions; margin(t); split anchors baseline↔STABILITY-STATE /
proposal↔PROPOSAL-STATE before_after; full abs+rel tolerance), derived
clearance, canonical verdict map, DISAGREEMENT surfacing. 15/15 tests green
(receipt retained). Two UE traps caught by the suite and fixed: float PI
macro (use UE_DOUBLE_PI) and case-insensitive FString== (use
Equals(CaseSensitive) for all vocabulary/schema/status comparisons). NEXT:
L2 Projection (custody gateway subsystem, scene factory from records, four
fixed overlays created once, timeline state; synchronous; no pool/queue)
then L3 Interaction + PS8 fault campaign/freeze/closure.

**Drive rule reaffirmed by owner the same day:** memory and all project material
on D: only; never C:.

**Git rule (31 Aug 2026, owner verbatim): "don't commit anything by
yourself, git commit and push everything i will take care so never ever
make commit."** — The assistant must NEVER run git commit/push in this
project again; stage nothing; the owner handles all version control.

**Drive-rule incident (31 Aug 2026):** a `run_in_background` shell command
wrote its output log to the harness's C: temp tasks folder — owner stopped the
work and ordered the file deleted (done). Standing consequence: NEVER use
`run_in_background` for shell commands in this project (its log always lands
on C:); run long commands in the foreground, or redirect output explicitly to
`D:\.tmp\...`; pass `-Log="D:\.tmp\..."` to UnrealBuildTool so UBT's default
C: log location is not used.

**UnrealBuildTool trace on C: — investigated 1 Sep 2026, NOT suppressible.**
UBT always writes `%LOCALAPPDATA%\UnrealBuildTool\Trace.uba` on every build.
Tested directly: `-NoUBA` does not stop it; redirecting `LOCALAPPDATA` does
not stop it; `-Session=` DOES stop it (C: file verified untouched) but the
build then fails — "UBA executor is not expected to be invoked from a
recursive UBT call", because UE 5.8 always routes through the accelerator,
which requires the global trace. Only remaining option is a directory
junction, offered as the explicit `nexa-stool.cmd offload-c` subcommand;
never do it silently, it modifies a location outside the project.

**Run logging (1 Sep 2026):** `stool/logs/nexa-run-<utc-epoch>.log` written by
`Diagnostics/NexaRunLogSubsystem`; deletion rules isolated in plain C++ in
`Diagnostics/NexaRunLog.cpp` so tests can drive them. Retention fails closed
on the folder guard and only ever matches `nexa-run-<digits>[-allowlisted
suffix].log|.json`. Windows PowerShell 5.1 `Get-Date -UFormat %s` counts from
LOCAL time — use `[DateTimeOffset]::UtcNow.ToUnixTimeSeconds()` or the
launcher's stamp drifts from the application's by the timezone offset.

**Occupant layer / 4D meaning (1 Sep 2026).** Owner rejected the earlier
visualization as "same like 3D toy tool". Agreed definition: 4D = state x
scenario x time x accountability, all four live. Agreed build order:
(1) occupant, (2) load cases DERIVED from the occupant, (3) 360-degree
stability rose, (4) motion across the travel, (5) the design's own timeline
with staleness. Owner rules set this session: anthropometry "(c) then (a)" -
solver refuses without a sourced dataset, then load a citable one; and
"show the pressure, refuse to score the comfort". Data = ANSUR II 2012
public release, percentiles recomputed here from raw rows, cross-checked
between two independently hosted copies. NEVER author a body dimension in
C++. Screen speaks plain language; identifiers/hashes go to the log only.

**Two traps to remember.** (1) render_check_v11.py finds evidence BY COLOUR
(green arrow, yellow ring, cyan/magenta COM) - any new overlay colour must
be disjoint from those four predicates or it corrupts the measurement;
guarded by NexaStool4D.Projection.OverlayPaletteIsDisjoint. (2) Machine
capture modes must SNAP the camera, never ease it - otherwise stool coverage
in the render check depends on frame rate (it swung 6.3% -> 0.7% purely
because new work slowed early frames).

**Intel iGPU driver crash (1 Sep 2026):** intermittent
EXCEPTION_ACCESS_VIOLATION in dxilconv.dll during the Bloom pass, no project
frames in the callstack. Mitigated by disabling bloom in DefaultEngine.ini.
Not our bug; not fixed, only avoided.
