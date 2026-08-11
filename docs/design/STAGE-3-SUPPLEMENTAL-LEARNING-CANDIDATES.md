# Stage 3 supplemental learning candidates — inference, projection and human evidence

**Added:** 8 August 2026  
**Status:** CANDIDATE FOR OWNER REVIEW — not part of the approved v0.4 design  
**Basis:** [`../experiments/runs/CROSS-STAGE-LEARNING-GAP-AUDIT-v1.md`](../experiments/runs/CROSS-STAGE-LEARNING-GAP-AUDIT-v1.md)

These candidates fill learning gaps exposed by the failed synthetic suites. They do not replace the approved assertion envelope, status dimensions, authority model, identity rules, capability chain or reconciliation rule.

## Candidate rules

### 1. Evidence class is explicit

Every claimed finding identifies whether its support is:

- analytic derivation;
- source-code inspection;
- synthetic sensitivity or counterexample;
- human-lab observation;
- field observation; or
- authoritative external record.

One class cannot silently inherit the force of another. A simulation result cannot become a measured human threshold; prediction accuracy cannot become world validity.

### 2. Recorded commitment and inferred preference remain distinct

An observed choice or reaction may create an `InferenceCandidate` with method, alternatives shown, proposal policy, uncertainty and evidence. It does not revise a normative commitment until the authorized person confirms the interpretation or an explicitly governed policy permits the transition.

### 3. Proposal policy has provenance

Candidate selection, ordering, omissions, diversity and optimization objective are recorded because they may affect what the person notices and how later preferences are expressed. A proposal path is part of the evidence for an inference, not invisible interface plumbing.

### 4. Projection completeness is relative

A projection declares:

- intention and active obligations considered;
- graph version and dependency boundary;
- conflicts and unknowns considered;
- selection and aggregation policy;
- displayed witness count;
- suppressed or aggregated obligation count; and
- a path to reveal the retained records.

No design promises a constant-size faithful output independent of the number of independently active obligations.

### 5. Dependency closure precedes relevance filtering

A fact can threaten a goal through a dependency path even when its direct parameter name differs from the goal parameter. Relevance evaluation operates over declared dependency closure and returns the explanation path. Missing or bounded closure is visible.

### 6. Conflict is never resolved by presentation order

Simultaneous incompatible witnesses remain a conflict set until an authorized resolution is recorded. Candidate order, most-recent record or display truncation cannot silently select truth.

### 7. Internal coherence and external validity are separate

A single authoritative source and deterministic lowering remove one class of copy divergence. They do not prove the source complete, the lowering correct, the physical model adequate, or the realized outcome fit for use. Each claim receives its own evaluation and evidence.

### 8. Human claims require human evidence

`intuitive`, `learnable`, `low effort`, `trustworthy`, `safe to operate`, `expertise-neutral` and `manipulation-resistant` are inadmissible as verified properties until tested under a declared human protocol. Until then they remain objectives or hypotheses.

## Stage 4 handoff

The frozen [`../experiments/STAGE-4-CORRECTIVE-SUPPLEMENTAL-SPEC-v1.0.md`](../experiments/STAGE-4-CORRECTIVE-SUPPLEMENTAL-SPEC-v1.0.md) will test the machine-checkable parts of these candidates: evidence-class custody, dependency closure, conflict preservation, proposal-policy recording, projection accounting and separation of coherence from validation. Human claims are separated into [`../experiments/STAGE-4-FUTURE-REPRESENTATIVE-USER-PROTOCOL-v0.1.md`](../experiments/STAGE-4-FUTURE-REPRESENTATIVE-USER-PROTOCOL-v0.1.md) and cannot be passed by a synthetic harness. Neither pointer admits these candidates into the approved v0.4 design.
