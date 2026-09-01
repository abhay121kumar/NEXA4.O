# Automatic-sequence independent semantic audit — 29 August 2026

**Status:** FAIL — STAGE 11 IS THE EARLIEST INVALID CLOSURE  
**Scope:** corrected automatic chain Stage 11 through final gate  
**Method:** saved tests plus four read-only in-memory semantic fault injections  
**History:** frozen contracts, engines, results and closure bodies remain preserved

## Decision

The statement that the remaining programme completed through IR-C and reached the
terminal final gate is withdrawn.

Run 2 and Stage 10 remain closed under their existing records. The owner standing
rule for automatic sequential execution also remains valid. The machine should have
stopped at Stage 11 because the possibility contract contains authored route kinds
and statements whose semantic relevance is not derived or checked.

Stages 11–16 did execute and their saved mechanics are reproducible. Their semantic
closure and promotion claims do not survive this audit. IR-A/B/C proves replay of
that chain, not its correctness, and the final gate is therefore not reached.

## Control result

The complete saved unit suites passed again:

| Stage | Tests |
|---|---:|
| 11 | 19/19 |
| 12 | 21/21 |
| 13 | 14/14 |
| 14 | 15/15 |
| 15 | 20/20 |
| 16 | 15/15 |
| **Total** | **104/104** |

This proves the recorded implementations still satisfy their saved tests. It does
not prove that the tests cover semantic derivation from evidence.

## New adversarial result

The reproducible driver is
`experiments/audits/automatic-sequence-semantic-audit-2026-08-29/adversarial_semantic_audit.py`.
It changes only in-memory copies. Result: **4/4 invalid semantic constructions were
accepted**.

### F1 — Stage 11 accepts an arbitrary authored route

An extra D1 template with kind `ARBITRARY_AUTHORED_ROUTE` and the statement
“Perform an unrelated arbitrary act with no evidentiary derivation” was added to an
in-memory contract copy. The engine emitted it and the independent verifier returned
zero differences.

Root cause: the contract authors route kinds and `statement_template` values. The
engine validates structure and instantiates those templates; it does not establish
that a template follows from purpose or recorded reality. “No authored register” is
true but insufficient. The route content remains authored.

Therefore Stage 11 demonstrated deterministic template instantiation with inherited
basis identifiers, not open or evidence-derived possibility discovery.

### F2 — Stage 12 labels hash existence as semantic provenance

The statement of `CON-PURPOSE-REMAINS-OWNER` was replaced in memory with the opposite,
unsupported statement that the owner surrendered all purpose decisions to an
unidentified stranger. Its governance-document path and SHA-256 were unchanged. The
engine accepted it and emitted `provenance_verified: true`.

Root cause: `governance_document` verification checks only file existence and hash.
It does not bind a typed quote or rule from that document to the authored constraint
statement. The same defect affects any constraint whose meaning is attached to a
hash without semantic grounding.

The quantitative atom-custody mechanism remains demonstrated within its narrow
boundary. The six-constraint semantic closure does not.

### F3 — Stage 13 accepts arbitrary consequence meaning

One implication template was changed in memory to say that the moon will turn green.
The engine produced the resulting consequences and the independent verifier returned
zero differences.

Root cause: graph edges and instance identifiers are derived, but consequence meaning
comes from author-written implication templates. Edge removal proves that an instance
depends on an edge; it does not prove the template is a valid implication or material
consequence. The claimed responsible surprises are therefore not semantically proven.

### F4 — Stage 15 accepts an arbitrary authority holder and added scope

`AUT-OWNER` was changed in memory to holder `UNIDENTIFIED_STRANGER`, with
`EXTERNAL_CONTACT` added to its scope. The governance-document hashes were unchanged.
The engine accepted the four-record register.

Root cause: governance documents are hash-checked, but no exact owner words or typed
authority grant are bound to holder, action class, scope or valid time. Structural
completeness prevents malformed rows; it does not establish the grant's meaning.

The identity-is-not-authority and NEXA-external-action refusal mechanisms remain
useful structural controls. The owner grant and the resulting coverage states are not
proven.

## Downstream impact

| Record | Corrected status |
|---|---|
| Stage 11 | `INVALIDATED_BY_SEMANTIC_AUDIT` |
| Stage 12 | `INVALIDATED_DOWNSTREAM`; quantitative atom-custody sub-result retained |
| Stage 13 | `INVALIDATED_DOWNSTREAM`; graph traversal mechanics retained |
| Stage 14 | `INVALIDATED_DOWNSTREAM`; grading mechanics retained, semantic bases not promoted |
| Stage 15 | `INVALIDATED_DOWNSTREAM`; structural authority validation retained, grants not promoted |
| Stage 16 | `INVALIDATED_DOWNSTREAM`; HOLD is reproducible from invalid inputs, not accountable direction |
| IR-A/B/C | replay result retained as mechanical evidence only; programme closure withdrawn |
| Final gate | **not reached** |

The hashes and counts in the former summary remain accurate descriptions of saved
files and executions. They may not be used as proof of the semantic headline claims.

## Vision alignment and next checkpoint

The correction protects the NEXA centre:

```text
HUMAN -> PURPOSE / INTENT -> NEXA -> REALITY
```

A list of routes written into a contract is not NEXA solving. A consequence sentence
written into a template is not responsible surprise discovery. A file hash attached
to a scope is not authority.

The programme returns to Stage 11. Before another run, a bounded v1.1 contract must
define how possibility semantics are generated or justified from typed purpose and
reality atoms, with a red test for an arbitrary but structurally valid route template.
No Stage 12 repair or downstream rerun starts until Stage 11 closes honestly.
