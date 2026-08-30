# Mechanical automation and genuine human-gate rule

**Status:** OWNER-DIRECTED STANDING WORKFLOW RULE  
**Directed:** 29 August 2026  
**Applies from:** Run-2 v1.1 semantic recheck onward

## Rule

NEXA research tooling must perform every deterministic validation it can legitimately
perform. A person is not a substitute for file, hash, schema, syntax, extraction,
counting or reproducibility code.

Before any human session begins, the tooling must automatically and fail-closed:

1. resolve every required project-local path inside the D-drive workspace;
2. verify required file existence, byte length and SHA-256 where frozen;
3. parse and validate required JSON/schema structure;
4. verify declared source identities against the custody manifest;
5. re-extract and verify exact quotations or other declared mechanical grounding;
6. reproduce declared corpus scans and counts; and
7. verify that the human-session input is the exact frozen candidate.

If a deterministic check fails, the tool stops with a named machine-readable reason.
It does not ask a person to run `Test-Path`, calculate a hash, inspect JSON syntax or
repeat another routine mechanical check.

## Legitimate human stops

A human stop is permitted only when the remaining question requires semantic
judgment, responsibility, authority, preference, consent or an owner promotion
decision that cannot honestly be computed from the admitted evidence and frozen
rules.

Whenever the process stops for a person, it must state:

- the exact judgment or authorization required;
- why the machine cannot legitimately decide it;
- what evidence and boundaries the person is judging; and
- what remains blocked until the answer is received.

Human review must not be created merely to certify that deterministic tooling ran.
Independent human review is retained where the research claim itself depends on a
semantic predicate-to-evidence judgment; it is not retained for filesystem ceremony.

## Run-2 application

For Run 2, the system automatically verifies the candidate, controls, source files,
hashes, JSON structure, custody bindings, exact quotations, corpus scans and
fail-closed promotion state. Abhay is asked only whether each predicate is a bounded
semantic restatement of its evidence and whether the combined boundaries prevent an
overclaim. The owner is asked only for the later Run-2 closure/promotion decision.

Stage 10 remains blocked until those two genuinely human decisions are preserved.
