# Run-2 semantic-gate formalizability audit v0.1

**Status:** DECISION RECORDED — 11-JUDGMENT HUMAN GATE NOT JUSTIFIED  
**Date:** 29 August 2026  
**Scope:** Run-2 v1.1 assertions only  
**Abhay v1.2 session:** held; not authorized for release  
**Stage 10:** blocked

## Decision

The current tooling does not compute complete natural-language entailment between an
exact source passage and an authored predicate. That limitation is real. It does not
prove that all 11 Run-2 checks require separate manual judgments.

The assertions divide into reusable, bounded formalization problems. No assertion in
this package has yet been shown to contain an irreducible responsibility, preference
or authority decision. Therefore the machine must attempt the formalizable work first.

```text
DETERMINISTIC -> MACHINE
FORMALIZABLE -> MACHINE
GENUINELY NON-FORMALIZABLE OR RESPONSIBILITY-BASED -> HUMAN
```

## The exact semantic property not currently computed

For a source passage `E`, admitted source metadata `M`, boundary `B` and candidate
claim `C`, the missing property is:

```text
E + M entails C within B
```

This requires preservation of:

- subject identity and source attribution;
- relation and object;
- number, unit and comparison direction;
- quantifier and set membership;
- negation and modality;
- record time and present-time limits;
- family, variant and configuration scope; and
- the difference between a source statement, an observed fact, an inference and an
  absence claim.

`run2_assess_v10.py` verifies source hashes, quote occurrence and scan counts.
`run2_candidate_v11.py` additionally freezes the bounded wording of R2A-009/R2A-010
and blocks promotion. Neither module represents the elements above as typed atoms or
checks that a candidate predicate is generated from them. This is why the old opposite
predicate could pass. It is a missing semantic contract, not evidence that a person
must read every row.

## Assertion-by-assertion classification

| Assertion | Current evidence shape | Formalization route | Audit result |
|---|---|---|---|
| R2A-001 | labelled `Power Plant` value in an F-35A fact sheet | bind document subject + field + exact value + official-source attribution | formalizable after typed subject binding |
| R2A-002 | exact `Current as of` date | date parser + `record_valid_as_of` template | directly formalizable |
| R2A-003 | labelled `Thrust` value and unit | bind document subject + quantity + unit; preserve “published figure” limit | formalizable after typed subject binding |
| R2A-004 | complete GAO sentence naming engine and builder | `source_records(subject, engine, builder)` template | directly formalizable |
| R2A-005 | excerpt names the three variants but omits the sentence's developed/delivering context | widen evidence span; preserve source time and avoid timeless “comprises” wording | formalizable after evidence-context repair |
| R2A-006 | complete statement of shared basic design plus F-35B variations | typed commonality plus explicit variation qualifier; forbid exact-configuration inference | directly formalizable with qualifier rule |
| R2A-007 | retained quote begins `more than 1,300 of which`; antecedent `F135` was omitted | widen to the complete sentence; resolve antecedent inside the same admitted span | formalizable after evidence-context repair |
| R2A-008 | retained quote omits the later phrase identifying the F135 engine | widen to the complete sentence; extract quantity; remove unsupported cross-source “consistent” conclusion unless separately typed and bounded | formalizable after evidence-context repair |
| R2A-009 | finite regex scans with measured zero hits | rule: zero hits prove only zero hits for those patterns, never semantic-category absence | deterministic; no human judgment required |
| R2A-010 | finite phrase scan plus MIME composition | rule: phrase/MIME observations do not establish model existence or non-existence | deterministic; no human judgment required |
| R2A-011 | admitted corpus deliberately contains no legal-access authority role | verify complete source-role set; absence of the required authority role yields only `LEGAL_ACCESS_STATUS_UNDETERMINED` | formalizable closed-world rule |

## Specific ambiguities discovered

The remaining ambiguities are concrete rather than a generic label of “semantics”:

1. R2A-001/R2A-003 rely on the document-level F-35A subject because their page-2
   label/value lines do not repeat it.
2. R2A-005 changes a time-bounded statement that the program developed and was
   delivering three variants into the broader wording “officially comprises.”
3. R2A-007's retained excerpt has a dangling antecedent: “of which” refers to `F135`
   earlier in the same sentence.
4. R2A-008's retained excerpt gives a thrust quantity before the same sentence later
   identifies the F135 engine. Its limitation also calls two figures “consistent”
   without common test-condition evidence; the safe computable statement is only that
   both published values are numerically greater than 40,000 pounds.
5. “Officially recorded” depends on an admitted publisher/source-role classification,
   not merely the quoted words.

Each ambiguity has a bounded representation or evidence-span repair available. None
currently requires an owner preference, authorization or responsibility decision.

## Why 11 separate human judgments are not presently necessary

- R2A-009 and R2A-010 are already consequences of a universal fail-closed scan rule.
- R2A-011 can be computed from a complete, frozen source-role inventory.
- R2A-001 through R2A-008 use a small set of repeated transformations: labelled
  field/value, dated record, attributed statement, enumeration, qualified commonality,
  and quantity extraction.
- Three evidence excerpts need context repair before anyone should judge their
  predicates.

Requesting 11 judgments now would ask a person to compensate for missing typed rules
and incomplete evidence spans. It would not establish that human work was inherently
necessary.

## Next checkpoint — machine work only

Before any human session:

1. freeze a domain-erased typed assertion schema covering attribution, subject,
   relation, object, quantity/unit, time, modality, scope and qualifiers;
2. freeze reusable transformation rules before applying them to the 11 rows;
3. widen R2A-005/R2A-007/R2A-008 to complete contextual evidence spans without adding
   sources;
4. generate candidate predicates from typed atoms rather than accepting separately
   authored prose;
5. add adversarial mutations for subject swap, negation, quantifier change, unit/value
   change, time removal, family-to-variant collapse, modality strengthening, dangling
   antecedent and semantic-absence promotion;
6. compute which assertions pass the frozen rules and which remain unresolved; and
7. only then assess whether any residual property is genuinely non-formalizable.

The automation must not hard-code F-35, F135, Pratt & Whitney or the expected answer
into the universal rule layer. Sample-specific atoms may contain those values; the
transformation and validation contract may not.

## If a residual human gate remains

A reviewer will receive only the unresolved mappings, not all 11 rows. For each
residual, the machine must present:

- frozen source identity/hash and full contextual passage;
- typed evidence atoms and typed claim atoms;
- the exact transformation rule attempted;
- a field-level difference showing what could not be derived;
- relevant time/family/variant/authority limits;
- adversarial mutation results; and
- the named reason automation stopped.

The reviewer then judges only that irreducible difference. A later owner decision is
still required for Run-2 promotion because promotion is an authority decision, not a
semantic computation.

## Current boundary

The v1.2 semantic-review CLI remains useful as a tested fallback interface, but its
delivery brief is held. Mechanical readiness is preserved; no semantic review has
started; no synthetic judgment is evidence; Run 2 remains open; and Stage 10 remains
blocked.
