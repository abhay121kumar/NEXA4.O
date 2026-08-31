# Fourth review response — final gate corrections

**Date:** 31 August 2026 · Each finding reproduced before acceptance.

## Verification of the findings

| Finding | My reproduction | Disposition |
|---|---|---|
| 1. Display-numbers JSON is authored evidence (no generator/verifier pair) | Confirmed by construction — the values were computed in a scratch script and typed into a manifest-frozen JSON: exactly the historical failure shape (hash proves bytes, not derivation) | ACCEPTED |
| 2. Classifier accepts a mixed crash (expected FAIL + unrelated ERROR) | Reproduced with synthetic output: v1.3 returned DETECTED with suite error_count = 1. Retained receipt checked: all 8 real cases had error_count = 0, exit 1 — the 8/8 result survives the stricter rule; the classifier claim did not | ACCEPTED |
| 3. "Exact set" self-contradiction (allowlist vs directory scan) | Confirmed: the declared root holds hundreds of non-PS8 files; a literal scan would refuse every startup | ACCEPTED |
| 4. "Trust-anchored" premature — pin not compiled anywhere | Confirmed: no L0 code exists | ACCEPTED |
| 5. stool/ untracked in git | Confirmed (`?? stool/`) | ACCEPTED |

## Corrections implemented

1. **PS8-INPUT-MANIFEST-v1.2** (aggregate `DCED7C1C…386D6D4C`, 8 files):
   the display-numbers JSON is removed from the authoritative package and
   downgraded to an audit note. PS8 derives clearance at runtime (proposal
   margin − contract threshold, both from verified artifacts), reads the
   partial sensitivity from the verified PS5 artifact ("masses held
   constant"), displays "µ MISSING — sliding sufficiency remains
   undetermined", and omits the full-rebuild derivative and numeric
   required-µ values until they are admitted through a formal formula and
   independently recomputed.
2. **fault_driver_v14 + FAULT-RUN-RECEIPT-v1.4**: DETECTED iff mutation
   applied AND target hash changed AND exit ≠ 0 AND total error_count == 0
   AND skip_count == 0 AND every expected test ran AND failed by assertion;
   every case log now carries `output_sha256`. Re-run: 8/8 under the exact
   contract. Controls freeze v1.4 `6D5E09CB…F27469E3` (no PS4–PS7 numerical
   re-execution — result-producing code and inputs unchanged; run-v1.3
   artifacts remain authoritative).
3. **Allowlist semantics** stated identically in manifest v1.2, plan v0.2
   Rev A and design v1.1 Rev A: only manifest-listed paths may ever be
   opened; a request for an undeclared path is refused; unrelated files
   under the root are ignored; no directory scan. The design's refusal test
   is now "attempt to load undeclared path → refusal".
4. **Pin status honest** (`PS8-MANIFEST-PIN-v1.1.json`): MANIFEST VERIFIED ·
   PIN CANDIDATE PREPARED (`7E74C47A745C817113001AF140487D2EFE9C0ED9D6F935
   4A81A1801ADAD7280A`) · COMPILED TRUST ANCHOR NOT YET IMPLEMENTED —
   compiling and testing that constant is the first L0 task.
5. **Git baseline**: stool/ committed on `updated_vision`
   (c18fe30 + b10cf9e); UE-generated dirs ignored; `stool/** -text` in
   .gitattributes so EOL conversion can never rewrite hash-frozen bytes.

## Frozen coding contract

The review's L0–L3 contract is adopted verbatim into
PS8-CHECKPOINT-PLAN-v0.2 Rev A / PS8-SYSTEM-DESIGN-v1.1 Rev A. No further
conceptual redesign: next action is L0 custody code, tests first, beginning
with the compiled-pin test.
