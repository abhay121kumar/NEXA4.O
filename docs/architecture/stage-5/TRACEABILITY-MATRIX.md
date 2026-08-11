# Stage 5 clause-level traceability matrix

> **Historical v0.1 record — superseded for approval.** Use the
> [v0.2 traceability matrix](v0.2/TRACEABILITY-MATRIX-v0.2.md). This file is
> retained below for provenance, not current approval.

**Status:** FROZEN BASELINE v0.1 - Stage 5 open pending owner review
**Generated from:** [`STAGE-5-MACHINE-RESULT.json`](STAGE-5-MACHINE-RESULT.json) (SHA-256 `6CD6E3A855E6D83F6EBF09E65C575E64`)
**Run package:** [`STAGE-5-RUN-PACKAGE.json`](STAGE-5-RUN-PACKAGE.json)

> Every figure in this document is read out of the machine result. It is not transcribed by hand.


**32 of 32 clauses traced.** Untraced clauses: **none**.

Trace tokens are resolved, not assumed. `CF-`/`FA-`/`UD-` tokens must exist in the evidence ledger with verified citations; `P0-P8` and `H1-H10` must appear in the locked charter file; `INV-` tokens resolve transitively through the invariant's own evidence.

Charter tokens located in the locked file: `H1`, `H10`, `H2`, `H3`, `H4`, `H5`, `H6`, `H7`, `H8`, `H9`, `P0`, `P1`, `P2`, `P3`, `P4`, `P5`, `P6`, `P7`, `P8`

| Clause | Contract | Requirement | Evidence | Classification | Boundary | Open risk |
|---|---|---|---|---|---|---|
| `C01.1` | C01 | admit an external artifact as an immutable source event | P8, INV-03 | charter principle; cross-contract invariant (transitive) | untrusted input boundary; content is not parsed for governance here | - |
| `C01.2` | C01 | refuse an artifact whose digest does not match its declared value | CF-09 | Stage 4 confirmed finding | untrusted input boundary | - |
| `C02.1` | C02 | type a source or interaction event into candidate readings without committing | FA-11, CF-05 | Stage 4 confirmed finding; Stage 4 failed assumption | interpretation is advisory; it crosses no authority boundary | adequacy of candidate enumeration is unproven |
| `C02.2` | C02 | refuse to emit a typed output for an event with no declared operation | FA-11 | Stage 4 failed assumption | advisory boundary | - |
| `C03.1` | C03 | append an assertion with its full envelope and linked source entry | CF-01, CF-08, FA-01 | Stage 4 confirmed finding; Stage 4 failed assumption | governed record boundary; only R03 may append here | - |
| `C03.2` | C03 | attach evidence to an assertion without changing its lifecycle standing | CF-01, CF-08 | Stage 4 confirmed finding | governed record boundary | - |
| `C03.3` | C03 | refuse a quantity that is not finite or lacks a unit | CF-06, FA-07 | Stage 4 confirmed finding; Stage 4 failed assumption | governed record boundary | - |
| `C04.1` | C04 | answer a current-state question qualified by valid time, known-at time and layer | CF-03, FA-02 | Stage 4 confirmed finding; Stage 4 failed assumption | read boundary | - |
| `C04.2` | C04 | return a conflict set when incompatible witnesses have no authorizing relation | CF-02, FA-02 | Stage 4 confirmed finding; Stage 4 failed assumption | read boundary | - |
| `C05.1` | C05 | record a dispute against an assertion without altering it | CF-01, CF-02 | Stage 4 confirmed finding | governed record boundary | - |
| `C05.2` | C05 | record a reconciliation that explains a difference without deleting either side | CF-02, CF-09 | Stage 4 confirmed finding | governed record boundary | - |
| `C06.1` | C06 | register a typed dependency edge at a named graph version | CF-04, FA-12 | Stage 4 confirmed finding; Stage 4 failed assumption | governed record boundary | - |
| `C06.2` | C06 | traverse impact for a proposal and mark affected evaluations stale | CF-04, FA-12, FA-06 | Stage 4 confirmed finding; Stage 4 failed assumption | read boundary over governed records | unknown dependencies remain unknown until observed |
| `C07.1` | C07 | group proposals into a change set without accepting them | CF-05 | Stage 4 confirmed finding | governed record boundary | - |
| `C07.2` | C07 | create a new configuration baseline from a qualified decision | CF-05, CF-08, FA-06 | Stage 4 confirmed finding; Stage 4 failed assumption | governed record boundary; highest-consequence write | - |
| `C08.1` | C08 | assess a release gate over an enumerated criteria registry | FA-06, FA-07, CF-05 | Stage 4 confirmed finding; Stage 4 failed assumption | read boundary | - |
| `C08.2` | C08 | refuse release when any required evaluation, approval or authority is missing | FA-06, FA-07, CF-05 | Stage 4 confirmed finding; Stage 4 failed assumption | authority boundary | - |
| `C09.1` | C09 | issue a scoped, time-bounded authority grant | CF-05, FA-07 | Stage 4 confirmed finding; Stage 4 failed assumption | authority boundary; R08 may not itself release | - |
| `C09.2` | C09 | evaluate whether a grant covers an action at a stated time | CF-05, FA-07 | Stage 4 confirmed finding; Stage 4 failed assumption | authority boundary | - |
| `C10.1` | C10 | describe a capability with its declared inputs, terms, assumptions and limits | CF-06, FA-05 | Stage 4 confirmed finding; Stage 4 failed assumption | replaceable-capability boundary | - |
| `C10.2` | C10 | form an execution plan naming every capability and its required authority | CF-05 | Stage 4 confirmed finding | planning boundary | - |
| `C11.1` | C11 | gate execution on dimensions, required terms and assumption/evidence conflict | CF-06, CF-09, FA-04, FA-05 | Stage 4 confirmed finding; Stage 4 failed assumption | execution boundary; may not write governed assertions directly | - |
| `C11.2` | C11 | emit no result and no verdict when execution fails | CF-09 | Stage 4 confirmed finding | execution boundary | - |
| `C12.1` | C12 | evaluate a result against versioned criteria using a disjoint identity | CF-07, CF-09, FA-08 | Stage 4 confirmed finding; Stage 4 failed assumption | evaluation boundary; disjoint from execution | - |
| `C12.2` | C12 | record verdict drift when criteria change after an earlier verdict | CF-08, FA-06 | Stage 4 confirmed finding; Stage 4 failed assumption | evaluation boundary | - |
| `C13.1` | C13 | project governed records into a workspace view without write access | FA-11, UD-01, UD-02 | Stage 4 failed assumption; Stage 4 underdetermined finding (open risk) | untrusted presentation boundary | no human evidence exists for any view; H7 unproven |
| `C13.2` | C13 | lift a raw interaction into a typed candidate set, never into governed state | FA-11, UD-02 | Stage 4 failed assumption; Stage 4 underdetermined finding (open risk) | untrusted presentation boundary | - |
| `C14.1` | C14 | generate an issued record traceable to exact inputs, rules and baseline | P4, P8, INV-15 | charter principle; cross-contract invariant (transitive) | exit boundary; leaves the governed environment | exchange formats are a Stage 7 decision |
| `C15.1` | C15 | admit an observation and derive a discrepancy against an expectation | FA-03, CF-09 | Stage 4 confirmed finding; Stage 4 failed assumption | governed record boundary | - |
| `C15.2` | C15 | raise a new dependency when an observation reveals an unrecorded effect | FA-12, CF-04 | Stage 4 confirmed finding; Stage 4 failed assumption | governed record boundary | - |
| `C16.1` | C16 | replay a recorded sequence and detect any divergence | CF-08, P8 | Stage 4 confirmed finding; charter principle | read boundary over all records | - |
| `C16.2` | C16 | detect duplicate delivery of the same event without creating a second record | CF-08 | Stage 4 confirmed finding | ingestion boundary | - |

## Clauses carrying an explicit open risk

`C02.1`, `C06.2`, `C13.1`, `C14.1`

## Clauses with a benchmark dependency

`C04.1`, `C06.2`, `C10.2`, `C11.1`, `C12.1`, `C12.2`, `C13.1`, `C14.1`, `C16.1`, `C16.2`
