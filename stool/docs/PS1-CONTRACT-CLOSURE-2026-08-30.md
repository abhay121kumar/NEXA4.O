# PS1 closure — bounded proof contract frozen

**Status:** CLOSED — `DEMONSTRATED`  
**Date:** 30 August 2026  
**Artifacts:** `experiments/ps001/ps1-contract/`

## What was frozen (before any implementation)

`PS001-PROOF-CONTRACT-v1.0.json` — SHA-256
`D93583CD85A34AEB8D889D05D8A8438B89E170E6EA66AAF7C400A1E7DE16C3F6`;
controls-freeze aggregate
`00E5E6D26CFE048C9A833FAB2A0E4C6E16CC711F8C2346DD881299C767A9B0C9`.

The contract fixes, exactly as the roadmap requires: the human-purpose class
(literal live expression **withheld until PS11**); the minimum article boundary
(floor, base disc, column, seat disc, materials/mass, load proxy, conventions);
typed value statuses; the six-word output vocabulary with typed HOLD reasons;
**seven frozen formulas with full custody** (cylinder volume, mass, total mass,
centre of mass, quasi-static tipping margin, friction sufficiency, verdict rule
with a typed declared margin threshold of 5 N·m); the independent-verification
obligation (separate implementation, 1e-9 relative tolerance, disagreement fails
closed); the no-authored-answers derivation rules with a declared candidate
variable space; a **35-attack adversarial registry** covering every roadmap
family (PS2: 7, PS4: 7, PS5: 6, PS6: 5, PS7: 5, PS9: 5); the 4D experience
requirements on Unreal Engine C++ per the owner's standing decision (never
described as 3D; 30 fps and 2 s recompute budgets); the prohibited-claims list;
the closure statement; and the hard stop.

## Verification and detection power

Validator: 15/15 tests; the frozen contract validates
(`{"sections": 16, "formulas": 7, "attacks": 35, "status": "VALID"}`).
Fault injection (D-drive scratch only): 4/4 injected validator faults caught by
named red tests, 0 crashes — including disabling the authored-conclusion key
scan, un-enforcing attack coverage, allowing vocabulary drift, and allowing the
live expression to leak.

**Honesty note:** the base suite first exposed a real validator defect — a bare
numeric threshold crashed with `AttributeError` instead of refusing cleanly. A
crash is not detection; it was fixed and the suite rerun green before freezing.

## Exit

PS1 is closed. Per standing rule v2, advance to PS2 (owned benchmark-article
reality). Nothing in this closure authorizes any physical, safety, or compliance
claim.
