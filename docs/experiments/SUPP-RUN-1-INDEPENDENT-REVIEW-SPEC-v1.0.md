# Supplemental run 1 independent review specification v1.0

**Frozen:** 8 August 2026, before the formal review harness was written  
**Purpose:** test whether `SUPP-RUN-1` supports its stated conclusions; preserve the original run unchanged as failed/surviving history  
**Boundary:** this is a review of the throwaway Stage 4 apparatus and its report. It does not amend the charter, roadmap, or approved Stage 3 design.

## 1. Verdict semantics

A review-row `PASS` means the review check produced its predeclared discriminator. It does **not** mean the original supplemental suite or the provisional design passed.

The review outcome is:

- `ORIGINAL CLAIM SURVIVES` when the original claim withstands the adversarial case;
- `ORIGINAL CLAIM REJECTED` when a concrete counterexample violates the frozen supplemental specification or the underlying retained record;
- `LIMIT ONLY` when the check narrows interpretation but does not show a violation; or
- `UNDETERMINED` when the check cannot separate the alternatives.

The formal review fails if any expected counterexample is not reproduced, any frozen input hash differs, either execution exits non-zero, either execution writes to stderr, or the two raw outputs differ byte for byte.

## 2. Frozen inputs

| Input | SHA-256 |
|---|---|
| `docs/experiments/STAGE-4-CORRECTIVE-SUPPLEMENTAL-SPEC-v1.0.md` | `8AB214E08D16F2800D478C937C4BF1B3D1DEF35EB2176C83E5C57C49794E13C5` |
| `docs/experiments/runs/SUPP-RUN-1-output.txt` | `9423E3765BA73B9A2B9332CEE14F8917792852E610DB5A61027F22D7D37F8292` |
| `experiments/supp_impl_v1.py` | `6E2F088283150BAA4C9A808339E6E8E3EF52447FF2358495544157A486361480` |
| `experiments/supp_oracle_v1.py` | `0C8155C1E8829D9E9C5057F4F33BBA67503C9E69515CFB9E9F0B68DABD577C78` |
| `experiments/supp_suite_v1.py` | `C4F6ACBEEF6B56168D3A98FCBC4EE33180BC544E9A5ABEB1F1E4EDDFC722AA6D` |
| `experiments/supp_run_v1.py` | `CDE47CE87E931A41E7877BCF2076821DC9031C0930CD69DDE4B3C846526C865F` |
| `experiments/supp_diagnose_v1.py` | `1163439A2252EED208C81BDB2CE742B6B6783CD75E3A7C28A45EED65633FD16B` |
| `experiments/e5_change_identity_run2.py` | `010CA1C1140CBE13F1297A1C9E29D176E7C3ECFD6C9178AB0D19AB6C65D89739` |
| `experiments/exp_bitemporal_scale.py` | `A2CBEB877D193FCF2551C193636D5E57681E7EEF941230D34E3902FE64A34009` |
| `docs/experiments/runs/E1-RUN-3.md` | `BB99EE3700DC7EB32B7E9D902AC2B21C6CFBCC8ADE3A0D4538FBE05A7E018029` |
| `docs/experiments/P1-V2-VERIFIED-REGISTRY.md` | `554F41EFB92A7230DAF1E3FD927F2F4C2CF853BF6F9603C5C5783C831D9C3CD3` |

## 3. Predeclared checks

### R01 — untouched suite reproduction

Run `supp_suite_v1.py` without changing it. Require exit code 0, empty stderr, and stdout SHA-256 `9423E376...F8292`.

Expected review outcome: `LIMIT ONLY`. Reproduction establishes repeatability of the same harness, not correctness of omitted cases.

### R02 — source-entry and interpretation linkage

The supplemental specification requires every assertion to retain source entry and interpretation. Inspect the actual dataclasses and suite construction.

Counterexample passes if `core_model.Assertion` lacks both fields, `SourceEntry` lacks an assertion-link field, and the suite constructs zero `SourceEntry` instances.

Expected original outcome: `ORIGINAL CLAIM REJECTED` for E1.1 and the report's statement that linked records held these elements.

### R03 — `W` cannot directly rewrite governed state

Submit a declared `propose-change` interaction with mode `committed`.

Counterexample passes if `resolve_w` returns `writes_state_directly=true`.

Expected original outcome: `ORIGINAL CLAIM REJECTED` for the general interaction safety claim. The ambiguous fixture alone may still survive.

### R04 — threshold units are operational, not decorative

Swap the units: calendar event labelled `cycle`, cycle event labelled `day`; set both `reached=true`.

Counterexample passes if the evaluator still returns `due` rather than rejecting or returning `undetermined`.

Expected original outcome: `ORIGINAL CLAIM REJECTED` for “threshold events stay typed.”

### R05 — previous-action procedure/date association

Use procedure `CFM56-7B S/B 72-1033` with `March 24, 2017`, a date belonging to `72-1019` elsewhere in the same retained clause.

Counterexample passes if the hybrid pair is reported as listed/admissible.

Expected original outcome: `ORIGINAL CLAIM REJECTED` for exact credit conditions.

### R06 — required-term gate

Execute a formula specification omitting `pressure-area` while supplying dimensionally valid inputs.

Counterexample passes if the capability reports `executed=true` or emits an output assertion despite identifying the missing required term.

Expected original outcome: `ORIGINAL CLAIM REJECTED` for M12 being caught by the execution gate. The arithmetic value and equal dimensions remain valid observations.

### R07 — declared assumption cannot silently replace contradictory evidence

Declare `equal-mass-flow` while supplying `mdot_e=200 kg/s` and `mdot_0=180 kg/s`.

Counterexample passes if execution silently overwrites the exit flow and emits `33,200 N` without a conflict or refusal.

Expected original outcome: `ORIGINAL CLAIM REJECTED` for the general assumption-custody gate. The frozen unequal-flow arithmetic remains separately checkable.

### R08 — a zero property value is not subject absence

Record `measured-zero` for a temperature sensor with detail `temperature measured 0 C`.

Counterexample passes if the generic presence resolver reports the sensor absent.

Expected original outcome: `ORIGINAL CLAIM REJECTED` for the generic measured-zero-to-absence mapping. The dedicated-dehumidifier fixture remains only a context-bounded inference.

### R09 — no implicit latest-wins

Create two incompatible observed claims for the same subject, at different valid times, with no revision, correction, or supersession relation.

Counterexample passes if projection returns one determined latest claim rather than conflict/undetermined.

Expected original outcome: `ORIGINAL CLAIM REJECTED` for the general no-latest-wins claim. The equal-valid-time conflict fixture may still survive.

### R10 — local condition is not whole-assembly release

Evaluate the 12.0 mm bolt with a 12.5 mm washer while the other frozen dependency paths remain unevaluated.

Counterexample passes if the function returns the unscoped name `release_blocked=false` or a whole-release `satisfied` verdict.

Expected original outcome: `ORIGINAL CLAIM REJECTED` for whole-assembly release. Only the washer-clearance condition is satisfied.

### R11 — formal runner validates both executions

Inspect `supp_run_v1.py`.

Counterexample passes if it validates the first subprocess return code but does not validate the second return code and does not require empty stderr from both.

Expected original outcome: `ORIGINAL CLAIM REJECTED` for the formal determinism gate as fully specified. The observed stdout byte equality remains true.

### R12 — a crash is not an assertion detection

Inspect `supp_diagnose_v1.py`.

Counterexample passes if its `detected` rule accepts an exception even when no named row turns red.

Expected original outcome: `LIMIT ONLY` for the current 12/12 run because every current fault did turn rows red; reject the diagnostic rule as a future acceptance gate.

### R13 — historical “no earlier suite” claim

Inspect earlier retained suites for explicit deliberately wrong implementations or removed dependencies that must change a result.

Counterexample passes if `e5_change_identity_run2.py` removes the sensible-heat edge and requires detection, and `exp_bitemporal_scale.py` runs a known-at-ignoring projector and requires a difference.

Expected original outcome: `ORIGINAL CLAIM REJECTED`. Searching only for monkeypatch/module-reload techniques cannot prove absence of earlier detection-power checks.

### R14 — evidence-class accounting

Inspect the eight rows labelled `authoritative external record`.

Counterexample passes if synthetic maintenance states or a synthetic negative procedure are labelled as purely authoritative external records.

Expected original outcome: `ORIGINAL CLAIM REJECTED` for the claimed 8-row documentary category. The source rule and the applied synthetic state must be recorded separately or as composite custody.

### R15 — S1 breadth obligation status

Inspect the retained E1 run and verified registry.

Counterexample passes if they explicitly record twenty retained issuer/canonical records and 80 linked assertions.

Expected original outcome: `ORIGINAL CLAIM REJECTED` for “the roughly twenty real briefs are still owed.” A new design-blind corpus can be proposed as a stronger supplemental test, but it is not the unpaid original S1 obligation.

### R16 — independence wording for the thrust arithmetic

Inspect the computation paths and frozen witness.

The review passes if it records two separately implemented arithmetic paths plus one prewritten expected literal, not three independent routes. It must distinguish arithmetic reproduction under frozen synthetic inputs from physical validation.

Expected original outcome: `ORIGINAL CLAIM REJECTED` only for the word “three.” The value `34,712 N` under the declared general equation and frozen inputs survives.

### R17 — dimensional versus structural checks

Require the full and pressure-omitted equations to share force dimensions, and require the omitted term to be detected only by comparison with the versioned source-term registry.

Expected original outcome: `ORIGINAL CLAIM REJECTED` for any combined statement that structural and dimensional checking were both falsified. Only dimensional sufficiency is falsified; the term registry is a structural/content check and remains necessary.

## 4. Required output

The harness must emit deterministic JSON containing each check's expected condition, actual observation, review-row verdict, and original-claim disposition. It must separately count:

- original claims rejected;
- original claims that survive;
- limits only;
- unresolved items; and
- formal review-row failures.

The runner must validate all frozen hashes, both subprocess return codes, empty stderr for both, and byte-identical stdout. It must not modify any v1.0 code or historical raw result.

## 5. Completion boundary

This review is complete when R01-R17 have run once under the frozen inputs and the runner has repeated the full review byte-identically. A clean review execution may still prove the original run unclean; those are deliberately separate verdicts.
