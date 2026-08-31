# PS8 closure — 4D time-aware experience (Unreal Engine 5.8.2, C++)

**Status:** CLOSED for every machine-checkable duty — `DEMONSTRATED`; one
explicitly OPEN human-observation item (below).  
**Date:** 31 August 2026 · Controls freeze `PS8-CONTROLS-FREEZE-v1.0.json`,
aggregate `5FAAB9112E37A12B1A3FA3E02CB034D0745C59C1431D5AE20D63F768E36E590F`
(45 files) · Inputs: `PS8-INPUT-MANIFEST-v1.2.json` (v1.3 chain artifacts
only), pin `7E74C47A…AD7280A` **compiled into the binary** and proven by the
first custody test.

## What was built (four layers, dependencies downward only)

- **L0 Custody** — compiled manifest pin; self-tested SHA-256; strict JSON
  (duplicate keys / NaN / Infinity refused); pinned single-buffer
  verify-then-parse; loader allowlist; OS-final-path location custody
  (a real NTFS junction to a byte-identical outside file is refused);
  fail-closed outputs; exact schema (bytes/sha/recipe).
- **L1 Domain** — immutable typed records with the full 8-artifact
  provenance chain (PS6↔PS7↔geometry candidate binding); synchronous
  margin(t); split anchors (baseline↔STABILITY-STATE-v1.3,
  proposal↔PROPOSAL-STATE-v1.3); full abs+rel tolerance; verdicts
  RE-DERIVED in production (a forged verdict with a correct margin is
  DISAGREEMENT); runtime-derived clearance; canonical six-verdict map;
  non-finite inputs → DISAGREEMENT.
- **L2 Projection** — custody GATEWAY subsystem (Verified | Refused with a
  named reason and no retained records); pure scene/overlay descriptors as
  the only path from records to geometry; the stage actor and the four
  fixed overlays (force arrow ∝ applied load, COM marker, boundary ring,
  margin display).
- **L3 Interaction** — orbit/zoom, timeline scrub (quasi-static
  progression, not dynamics), baseline↔proposal switch; the HUD model is a
  pure function whose lines carry every honesty duty (µ INFORMATION_REQUEST
  always visible; the column-mass HOLD always visible; derived clearance
  with "Not robustness. Not safety. Not certification."; sensitivity
  labelled "masses held constant"; verdict source = frozen artifact SHAs;
  the authored-model boundary line); the red custody banner replaces the
  scene on refusal; one-directional event rule with a re-entrancy guard.

## Evidence (all retained under `ps8-experience/build-receipts/` and `fault-injection-L0/`)

- **21/21 automation tests** green (headless), including: the compiled-pin
  test, junction escape, forged-package refusals (forger who also rebinds
  the provenance-chain hashes), production verdict gate, DISAGREEMENT
  surfacing with the frozen value shown and the projected value flagged,
  HUD duty lines, gateway fail-closed states, purity/loop-rule checks.
- **9/9 C++ guard mutations detected** by named assertion failures across
  all four layers (registry + driver + machine receipt v1.2; sources
  byte-restored; post-restore clean control 21/21).
- **A real rendered session ran end-to-end**: the app bootstrapped, the
  compiled pin verified the manifest, the package verified, the scene was
  built from records, and the perf capture wrote its receipt from inside
  the running app. **Performance budget met**: avg 99.87 fps, worst frame
  66.42 fps against the 30 fps budget (low scalability; the
  default-scalability attempt at 21.93 fps is retained honestly — the
  contract states image quality is never evidence of correctness).
- Chain of trust for every displayed number: compiled pin → manifest →
  custody → provenance-bound records → recomputed projection → agreement
  gate → canonical verdict.

## OPEN item — human observation (cannot be automated honestly)

Visual look, interaction feel, and drill-down legibility await the owner's
own session. To run it: open `NexaStool4D.uproject` (double-click) and Play,
or launch
`UnrealEditor.exe "...\NexaStool4D.uproject" -game -windowed`.
Controls: mouse = orbit, wheel = zoom, ←/→ (or ↑/↓) = scrub time,
Tab = baseline ↔ proposal. What should be seen: the stool built solely from
the frozen definition; the force arrow growing with t; the margin readout
falling to −9.851 N·m on the baseline S2 at full load with verdict
BOUNDED_SCENARIO_NOT_SATISFIED; Tab showing PS001-PROPOSAL-1 (base radius
0.209887 m) reaching +5.000001 N·m with the derived-clearance honesty line;
the µ and HOLD notices always on screen. This record stays open until the
owner notes their observation; it gates nothing downstream mechanically.

## Boundaries (restated)

Authored benchmark model — the physics is a deterministic oracle inside the
declared assumptions, never real-world ground truth or safety; the visual
layer never supplies a verdict; no proposal can be accepted here
(acceptance is PS9's recorded human judgment); binary attestation/signing is
outside this bounded proof (custody protects inputs, not the executable).

## Exit

PS8 closed for machine scope. Next: **PS9 — accountable interaction**
(user actions become recorded events through the PS3 ledger; accepting
PS001-PROPOSAL-1 becomes a recorded human judgment), then PS10 (explanation,
responsibility and HOLD), then PS11 (the owner supplies one previously
unseen purpose expression; independent vertical-slice proof; hard stop).
