# PS8 checkpoint plan — 4D time-aware experience (Unreal Engine 5.8.2, C++)

**Status:** READY TO IMPLEMENT — environment PROVISIONED and toolchain
compile-proven (see PS8-ENVIRONMENT-SETUP-v0.2.md); inputs frozen as
PS8-INPUT-MANIFEST-v1.0.json (v1.2 chain artifacts ONLY); detailed design in
PS8-SYSTEM-DESIGN-v1.0.md  
**Date:** 30 August 2026, updated 31 August · Same discipline as PS1–PS7:
versioned, frozen, detection-proven where automatable, independently
recomputed, closed by record.

## What PS8 builds

A UE 5.8 C++ project (name: `NexaStool4D`) living under `stool/experiments/
ps8-experience/` (project files on D:; DerivedDataCache/Intermediate pointed at
E: to protect D: space). It is a **projection of the frozen artifacts** —
PS2 definition, PS5 stability state, PS7 proposals — loaded from their JSON
bytes with SHA-256 verified at startup (fail-closed: hash mismatch = red
banner, no scene).

### The 4D contract to satisfy (frozen PS1 `experience_requirements_4d`)

| Requirement | Machine-checkable form |
|---|---|
| Inspect from any angle | orbit/pan/zoom camera |
| Stable subject identity | every actor carries the article/component id from the definition |
| Play/pause/scrub/replay the load scenario over time | timeline t ∈ [0,1] interpolating scenario load 0→F_h; margin(t) recomputed per frame from the frozen formula |
| Force/contact/COM/stability-boundary overlays | arrows/discs drawn FROM the loaded numbers, never hand-placed |
| Baseline/proposal switch, synchronized before/after | side-by-side or toggle, both driven by their own verified JSON |
| Drill to explanation/evidence | on-screen panel: margin terms, formula id, artifact SHA |
| Assumptions/uncertainty/HOLD prominent | µ INFORMATION_REQUEST banner always visible; verdict text carries "conditional on no-sliding assumption" |
| ≥30 fps, recompute ≤2.0 s | stat capture in test session |

### Verdict-source rule (the hard boundary)

The UE app displays `margin(t)` computed in its C++ code ONLY as a projection;
at t=1 the displayed margin/verdict MUST agree numerically within the frozen
tolerance (relative 1e-9) with the frozen **STABILITY-STATE-v1.1.json** values,
and the HUD names the frozen artifact SHA as the verdict source. If the
projected number and the frozen number disagree → the app shows DISAGREEMENT,
never the projected value alone. The time scrub is a time-indexed quasi-static
sequence (load interpolation is a visualization convention, not dynamics).
**PS8 consumes ONLY the corrected v1.1 artifacts** (chain freeze
`1C1FA650…E58771`; see REVIEW-RESPONSE-AND-CHAIN-v1.1-2026-08-31.md) — the
baseline/proposal switch shows PS001-PROPOSAL-1 (base radius 0.209887 m); the
column-mass abstract direction appears only as a HOLD explanation, never as a
proposal.

### Detection power (automatable part)

- C++ unit tests (UE Automation framework, headless `-ExecCmds="Automation
  RunTests Nexa"`): JSON hash binding refusal, margin(t=1) equality vs frozen
  values, identity stability, µ-banner presence in the HUD model.
- Fault injection on scratch copies: tampered JSON → red; margin formula sign
  flip in the projection → red (equality test); banner suppression → red.
- What cannot be automated honestly (visual look, interaction feel) is
  recorded as HUMAN-OBSERVATION, not asserted as machine-verified.

### Attacks inherited

A-PS9-01..05 partially land here (direct edit bypasses history; wrong-part
identity on selection; stale calculation after change) — PS8 wires the PS3
event ledger in read-only mode; write-path interaction is PS9's checkpoint.

## Order of work once the engine is installed

1. Verify install (machine check), record engine version + install path hash
   anchor in PS8 freeze.
2. Generate the C++ project; strip to minimal modules; commit-style snapshot.
3. Data layer first (JSON load + SHA verify + typed model) — fully testable
   headless before any visuals.
4. Scene + timeline + overlays; then automation tests; then fault injection;
   freeze; run (a recorded interactive session + headless test run); closure.
