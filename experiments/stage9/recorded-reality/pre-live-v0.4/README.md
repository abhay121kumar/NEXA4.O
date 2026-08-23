# Stage 9 recorded-reality controls v0.4

Frozen controls for one bounded Stage 9 repair rerun. They are frozen and hashed
before the run; the run-start receipt binds the freeze hash and proves the ordering.

`HUMAN -> PURPOSE / INTENT -> NEXA -> REALITY`

The retained sample is evidence about a bounded recorded reality. It is not NEXA's
architecture, ontology or required middle.

## What v0.4 repairs

1. **Located run outcome.** A cited run must record a positive outcome for the located
   item itself. A JSON run resolves the locator to its innermost enclosing object and
   that object must carry its own passing outcome; a passing whole-run summary is no
   longer sufficient. A JSONL run resolves the locator to exactly one outcome row.
2. **Bounded-hold scoping.** A retained `HOLD` may support only a token whose own
   wording admits a bounded hold, declared per claim in the frozen rules. Every other
   token requires a positive outcome. A hold is a bounded refusal, not a demonstration.
3. **Mechanical domain-erasure gate.** The universal contract files are scanned for the
   frozen sample and tool terms instead of a status field asserting the gate passed.
   Files exempted as sample population must genuinely contain sample vocabulary, so the
   exemption cannot hide a domain-laden contract file.
4. **Predicate coverage.** Every Lane-A assertion must declare the predicate terms its
   verbatim quotes carry, and each term must appear inside a quote rather than only in a
   paraphrase. An assertion whose grouping depends on reading a table layout must
   declare that interpretation explicitly.

## Contents

- `stage9_preflight.py` — fault detector and fail-closed capability grader
- `P5-GRADE-RULES-v0.4.json` — the five Point-5 claims, their required tokens, and the
  tokens that may rest on a bounded hold
- `DOMAIN-ERASURE-POLICY-v0.4.json` / `domain_erasure_v04.py` — the mechanical gate
- `fixtures/` — injected faults, adversarial grader cases and positive controls
- `test_stage9_preflight.py`, `test_domain_erasure_v04.py` — detection-power tests
- `verify_freeze.py` — identity and aggregate-recipe check for the freeze manifest
- `PREFLIGHT-RESULT-v0.4.json` — the retained measured result of running all of it

Every reported count is measured from a command that could have produced a different
number. The fixture carries positive controls as well as injected faults, so a clean
sweep cannot be produced by a checker that refuses everything.
