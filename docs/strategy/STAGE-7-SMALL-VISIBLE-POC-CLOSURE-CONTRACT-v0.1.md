# Stage 7 small visible PoC closure contract v0.1

**Status:** FROZEN BEFORE DEMO COMPLETION  
**Owner direction:** 14 August 2026  
**Scope:** non-evaluated, local, four-case proof of concept

## 1. Purpose

Stage 7 will close as a small visible proof of the NEXA workflow, not as formal
accuracy, scale, participant or production validation.

The demonstration must make this flow visible:

`question -> interpretation -> evidence search -> evidence assembly -> evidence panel -> human judgment`

NEXA does the searching and evidence assembly. The human performs the bounded
judgment. The human must not have to rediscover or read the entire corpus.

## 2. Frozen demonstration cases

Exactly four representative engineering cases are required:

1. **Direct fact:** locate and report one exact engineering fact.
2. **Relationship:** connect relevant facts or recorded relationships without
   inventing an unrecorded edge.
3. **Missing evidence:** return `HOLD` instead of supplying unsupported certainty.
4. **Authority/status/closure:** distinguish recorded status, document authority and
   closure authority without converting one into another.

These are fixed PoC cases, not a random sample and not an accuracy dataset.

## 3. Required visible workflow

For each case the interface must show:

- the user's question;
- NEXA's declared interpretation;
- the bounded search result or search-scope statement;
- the assembled answer or `HOLD`;
- source identity and source hash;
- exact page locator;
- document revision or an explicit `not established`;
- relevant record time or an explicit `not established`;
- authority boundary;
- a short evidence excerpt;
- limitations; and
- a human `PASS`, `FIX` or `HOLD` judgment with a short reason.

## 4. Honesty and implementation boundaries

- Use only public retained sources and project artifacts on
  `D:\personal project\NEXA-4`.
- Do not access, enumerate, search, hash or open external held-out custody.
- Do not use the sealed truth set, scorer, expected answers or evaluated output.
- Retrieval must be deterministic over an explicitly declared small demo index.
- The interface must not imply general free-form corpus search if it supports only
  the four representative cases.
- All demo output and human judgments remain inside the project D-drive.
- The demo is offline and creates no production or external-system effect.

## 5. PoC completion gate

Stage 7 may close as a PoC only when:

1. all four cases execute through the complete visible workflow;
2. every displayed source/hash/page/revision/time field resolves to the public source;
3. the missing-evidence case visibly returns `HOLD`;
4. the authority case does not invent approval, release, safety or closure;
5. a human can record `PASS`, `FIX` or `HOLD` for each panel;
6. the four judgments and audit events persist locally and can be reopened;
7. focused tests pass; and
8. a short closure record states exactly what worked, what failed and what remains
   unproven.

Any mismatched evidence locator, unsupported certainty, hidden hard-coded answer
presented as general search, external-custody access or broader accuracy claim blocks
PoC closure until corrected or honestly recorded as a failure.

## 6. Deferred, not destroyed

The following are preserved for a later product-validation stage and are neither
deleted nor reported as passed:

- the remaining 101 C4 review judgments and full truth-set validation;
- the 99% precision/recall acceptance claim;
- the 13 blocked/deferred C6 benchmark questions;
- nine-participant and private-record work under C8/C11;
- the C9 formal package seal;
- C10 evaluated machine execution; and
- C12 locked formal scoring and decision packet.

The existing formal evaluation artifacts remain versioned historical inputs. A later
decision may resume them under a fresh pre-registered package without changing the
meaning of this PoC closure.

## 7. Permitted closure statement

> Stage 7 demonstrated the complete NEXA evidence workflow on four fixed public
> engineering cases. Formal accuracy, scale, participant and production validation
> were deferred. No 99% performance or product-readiness claim was made.
