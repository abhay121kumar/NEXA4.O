# P1 v2 — verified breadth registry

**Status:** FROZEN FOR E1 RUN 3 AND E2 RUN 3 · 6 August 2026

This replaces the failed completion claim of `P1-BRIEF-REGISTRY.md` without deleting
that historical registry. The corrected package contains 20 dated issuer/canonical
records: eight physical-facility records and twelve software/governance records. The
two Stage 2 anchor cases are not counted.

Every source is retained under `evidence/stage-4/p1-v2/` with a byte count and SHA-256
in its [`SOURCE-MANIFEST.md`](../../evidence/stage-4/p1-v2/SOURCE-MANIFEST.md).
[`P1-V2-FIXTURES.json`](P1-V2-FIXTURES.json) binds four principal assertions per
record to the retained file, exact hash, source section, and short marker found in that
source. This is principal-assertion coverage, not exhaustive full-text encoding.

## Physical-facility records

| ID | Issuing record | Party | Date | Bound assertions |
|---|---|---|---|---:|
| P02 | Rebuild by Design competition notice | HUD and Hurricane Sandy Rebuilding Task Force | 2013-07-29 | 4 |
| P03 | St Andrews Music Centre design contest notice | University of St Andrews | 2015-10-14 | 4 |
| P04 | Ross Pavilion international design contest notice | Ross Development Trust | 2017-02-10 | 4 |
| P05 | The Maltings cultural venue procurement notice | Northumberland County Council with The Maltings Trust | 2021-12-16 | 4 |
| P06 | Timespan redevelopment feasibility-study notice | Timespan through RIAS | 2024-09-13 | 4 |
| P07 | Dalintober zero-carbon housing design competition notice | Argyll Community Housing Association | 2021-04-15 | 4 |
| P08 | BRE Scotland office-pavilion notice | Clyde Gateway URC and BRE Scotland | 2016-03-07 | 4 |
| P09 | Tartu University building design contest | University of Tartu | 2023-07-25 | 4 |

## Software/governance records

| ID | Canonical record | Party | Document/snapshot date | Bound assertions |
|---|---|---|---|---:|
| S01 | IETF QUIC charter | IETF | snapshot 2026-08-06 | 4 |
| S02 | TC39 Temporal proposal | TC39 champions | Stage 4 snapshot 2026-08-06 | 4 |
| S03 | Kubernetes KEP-127 | Kubernetes SIG Node | snapshot 2026-08-06 | 4 |
| S04 | PEP 572 | Python proposal/governance process | 2018-02-28 | 4 |
| S05 | PEP 8016 | Python proposal/community process | 2018-11-01 | 4 |
| S06 | Rust RFC 2094 | Rust RFC/language process | 2017 | 4 |
| S07 | NumPy NEP 29 | NumPy community process | 2019-07-13 | 4 |
| S08 | W3C WebAssembly charter | W3C | 2017-08 | 4 |
| S09 | IETF HTTP charter | IETF | snapshot 2026-08-06 | 4 |
| S10 | Go type-parameters proposal | Go proposal/language process | 2021-08-20 | 4 |
| S11 | IETF TLS charter | IETF | snapshot 2026-08-06 | 4 |
| S12 | PEP 484 | Python proposal/governance process | 2014-09-29 | 4 |

## S1 entry and coverage boundary

- the 80 brief assertions use the complete provisional envelope, including source entry
  and interpretation links;
- proposal assertions supply partial-solution coverage;
- responsibility assertions are explicit in both families;
- the retained owner instruction tests direct-instruction entry as an `Expression`, not
  as an automatically accepted assertion;
- the locked charter is used as a reference-entry stimulus with an exact artifact hash;
- E2 owns the conflict, minimal-core, and human-explanation tests; and
- absence of domain-private vocabulary in the core schema is mechanically tested, while
  private content remains allowed inside assertion content and scope.

