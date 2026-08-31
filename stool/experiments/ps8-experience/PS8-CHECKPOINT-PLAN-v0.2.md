# PS8 checkpoint plan v0.2 — 4D time-aware experience (UE 5.8.2, C++)

**Supersedes** PS8-CHECKPOINT-PLAN-v0.1.md (kept as history), whose body
still bound v1.1 artifacts and asserted a PS3-ledger wiring absent from the
input manifest (review 2026-08-31, third pass).  
**Status:** READY TO IMPLEMENT · **Design:** PS8-SYSTEM-DESIGN-v1.1.md

> **Rev A (31 Aug, fourth review):** manifest v1.2 replaces v1.1 (the
> authored display-numbers file is removed from the package — downgraded to
> an audit note; exact-set restated as a loader allowlist); pin v1.1 status
> is PIN CANDIDATE until compiled into L0; display duties reduced to derived
> values only (below).

## Binding inputs (the only data PS8 may touch)

- `PS8-INPUT-MANIFEST-v1.2.json` — recipe declared, **loader-allowlist**
  rule (only listed paths may ever be opened; a request for an undeclared
  path is refused; no directory scan), canonical-root rule, single-buffer
  verify-then-parse rule. 8 files, aggregate `DCED7C1C…386D6D4C`.
- Manifest SHA-256 (PIN CANDIDATE, `PS8-MANIFEST-PIN-v1.1.json`):
  `7E74C47A745C817113001AF140487D2EFE9C0ED9D6F9354A81A1801ADAD7280A`.
  **The compiled trust anchor does not exist until this value is a constant
  in the L0 custody layer — implementing and testing that constant is the
  FIRST L0 coding task.** Chain controls freeze v1.4: `6D5E09CB…F27469E3`.
- No PS3 artifact is consumed; PS8 makes NO ledger claims. Interaction
  becoming recorded events is PS9's checkpoint, stated as future scope only.

## Agreement anchors (split, per review)

| Projection | Anchor artifact | Values |
|---|---|---|
| Baseline, t=1 | `STABILITY-STATE-v1.3.json` | S1 +102.833512009, S2 −9.851400491 N·m + verdicts |
| Proposal, t=1 | `PROPOSAL-STATE-v1.3.json` `before_after` | S1 117.685, S2 +5.000001 N·m + verdict pairs |

Agreement rule (the FULL frozen tolerance, absolute AND relative):
`abs(a−b) <= max(1e-12, 1e-9 * max(abs(a), abs(b)))`.
Disagreement → DISAGREEMENT banner; frozen value shown; projected value
flagged; never averaged; never hidden.

## Honest display requirements (Rev A: DERIVED at runtime, never copied)

PS8-HONEST-DISPLAY-NUMBERS-v1.0.json is an AUDIT NOTE only — no generator or
independent verifier exists for it, so its values may not be runtime facts
(a hash proves byte integrity, not derivation). The application instead:

- **derives** threshold clearance at runtime: proposal margin (from the
  verified PROPOSAL-STATE) minus the contract threshold (from the verified
  contract) — displayed with: "applies only under exact authored benchmark
  assumptions. Not robustness. Not safety. Not certification.";
- **reads** the partial sensitivity from the verified PS5 artifact and
  labels it "with masses held constant" — never "total base-widening
  sensitivity";
- displays friction as: "µ MISSING — sliding sufficiency remains
  undetermined (INFORMATION_REQUEST)";
- **omits** the full-rebuild derivative and numeric required-µ values from
  the first application (valid audit calculations; they become runtime facts
  only after admission through a formal formula and independent
  recomputation).
- Verdict words are a canonical mapping from the domain enum
  (BOUNDED_SCENARIO_SATISFIED / NOT_SATISFIED / UNDERDETERMINED / HOLD /
  DISAGREEMENT / INFORMATION_REQUEST) — presentation may style them, never
  rephrase them.

## Runtime rules (loop safety, per review)

Only a user/domain input event creates a recompute; a recompute result
updates projection state only; a projection/observer callback can never
create another input event; no automatic retry; one bounded evaluation per
state generation. Computation is SYNCHRONOUS on the game thread until a
retained performance receipt proves it insufficient (the whole margin
evaluation is a handful of arithmetic operations).

## Order of work

1. Custody layer (L0), tests first: pinned-manifest load, single-buffer
   verify-then-parse, canonical-root/exact-set enforcement, red-banner
   refusal path.
2. Domain layer (L1): typed records, margin(t) projector, agreement checker
   with the full tolerance, canonical verdict mapping.
3. Scene: fixed overlay set created once (force arrow, COM marker, boundary
   ring, margin display) with transform updates only; orbit camera; timeline
   scrub; baseline/proposal switch with split anchors.
4. Automation tests headless; fault injection with the v1.3-style registry/
   driver/receipt; freeze; recorded run; closure with a human-observation
   record for what cannot be automated honestly.
