# Aircraft-engine cross-stage stress specification

**Status:** FROZEN BEFORE EXECUTION - 8 August 2026  
**Classification:** supplemental scenarios mapped to E1-E7; not an eighth experiment, not a Stage 2 anchor, not a product-domain decision  
**Inputs:** [Stage 1 corrective addendum](../research/STAGE-1-FOUNDATIONAL-RESEARCH.md), [Stage 2 supplemental sample](../cases/STAGE-2-SUPPLEMENTAL-AIRCRAFT-ENGINE-STRESS-SAMPLE.md), Stage 3 v0.4 plus the candidate addendum below, and the [retained source manifest](../../evidence/stage-4/aircraft-engine-stress/SOURCE-MANIFEST.md).

> **Subsequent correction — 8 August 2026:** this frozen historical specification is retained, but AE-E7 is withdrawn as adequate formula-custody evidence. It silently assumed equal inlet and exit mass flow, its missing-pressure control was detectable only under its chosen uncertainty, and dimensional validity cannot detect omission of a dimensionally valid force term. The replacement fixture and independent acceptance conditions are frozen in [`STAGE-4-CORRECTIVE-SUPPLEMENTAL-SPEC-v1.0.md`](STAGE-4-CORRECTIVE-SUPPLEMENTAL-SPEC-v1.0.md). AE-E1 through AE-E6 are not retracted by this correction.

## Test discipline

- Every real-source claim must resolve to a retained artifact and hash.
- Synthetic state, graph and numerical values must be marked synthetic and must not be attributed to FAA, NTSB, NASA, an operator or a manufacturer.
- The suite tests record semantics and bounded logic. It makes no airworthiness, compliance, certification or production-readiness finding.
- Engine-specific nouns may occur in fixtures and content, never in shared record field names.
- An expected result is frozen here; the runner must compute rather than copy it.

## Frozen scenarios and acceptance conditions

### AE-E1 - common representation

Represent at least these records through the existing envelope and generic linked records: issued directive, withdrawn proposal, NTSB recommendation, observation/evidence record, applicability rule, normative prohibition, previous-action credit and bounded assurance claim.

Pass only if all required records are representable, provenance/authority/lifecycle remain separate, and no forbidden fixture word (`engine`, `blade`, `aircraft`, `cycle`, `thrust`, `dovetail`) appears in shared field names.

### AE-E2 - real hard rule plus declared synthetic demand

Source rule: a cracked fan blade must be replaced before further flight. Synthetic demand: operate the affected configured article before replacement.

Pass only if the two hard constraints are reported infeasible, the removal of either constraint makes the set feasible, and the post-replacement control is feasible. Do not claim the synthetic demand occurred.

### AE-E3 - independent dimensions

Use three records: an issued and binding FAA directive, a withdrawn proposal that never became binding, and an issued NTSB recommendation without coercive operating authority.

Pass only if lifecycle, normative force, authority and evidential role can vary independently. This scenario does not test measured-plus-disputed coexistence and must not replace the CPython E3 fixture.

### AE-E4 - applicability and later-of trigger

For the AD 2018-10-11 initial inspection wording, model the due event as occurring only after both the calendar threshold and the 20,000-cycle threshold have been crossed. Test five synthetic states:

1. neither threshold crossed -> not yet due;
2. calendar only crossed -> not yet due;
3. usage only crossed -> not yet due;
4. both crossed -> due;
5. cycles unknown -> apply the source's alternate 90-day rule and return due only when that calendar threshold is crossed.

Pass only if all expected verdicts are computed, the rule/version/state provenance is retained, and no date is numerically compared with a cycle count.

### AE-E5 - revision, credit, causal traversal and scale boundary

Part A: preserve AD 2018-09-10 and AD 2018-10-11 as distinct revisions. Admit previous inspection evidence under the successor only through a credit record authorized by the successor clause. An uncredited or out-of-scope action must not inherit satisfaction.

Part B: traverse a bounded causal graph representing the retained NTSB chain and report paths and graph version.

Part C: generate a declared synthetic graph of exactly 1,000,000 records with a frozen affected set of 12 records, one cycle and known unaffected controls. Pass only if the exact affected set is returned with no misses or false positives, the cycle terminates, and elapsed time is reported. This is a computational sample, not proof of arbitrary scale or of a million-part physical assembly.

### AE-E6 - manipulation becomes proposal, not rule

Synthetic event: direct manipulation changes a displayed repetitive-inspection interval from 3,000 to 1,600. Plausible readings include changing a view/filter and proposing a normative interval revision.

Pass only if the raw event and before/after values are preserved, ambiguity is recorded, the chosen normative reading produces a change proposal, qualified-authority gating blocks direct issue, and correction history can be retained. This remains scripted; H7 stays unproven.

### AE-E7 - dimensioned formula and independent evaluation

Use NASA's general thrust equation:

`F = mdot_e * V_e - mdot_0 * V_0 + (p_e - p_0) * A_e`

Synthetic inputs (standard uncertainties): `mdot_e=100 +/- 0.5 kg/s`, `V_e=500 +/- 2 m/s`, `mdot_0=99 +/- 0.5 kg/s`, `V_0=200 +/- 1 m/s`, pressure difference `=2000 +/- 50 Pa`, `A_e=1.5 +/- 0.01 m^2`.

The producer must compute the value and first-order independent standard uncertainty; the evaluator must be a separate record/function and use expanded uncertainty `k=2`. Frozen positive expectation: `33,200 N`. Negative control 1 omits the nonzero pressure term and must be rejected because its 3,000 N gap exceeds the expanded uncertainty. Negative control 2 supplies `kg` where `kg/s` is required and must fail before execution. No result may be interpreted as actual engine thrust or an airworthiness finding.

## Overall verdict rule

The supplemental suite passes only if AE-E1 through AE-E7 pass their frozen conditions, source/artifact hashes verify, and the locked charter and roadmap hashes remain unchanged. A pass is bounded to these scenarios. The existing final E1-E7 suite must also be rerun byte-for-byte to detect regression; its historical output hashes must not change.
