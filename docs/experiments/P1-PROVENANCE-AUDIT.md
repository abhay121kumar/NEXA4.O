# P1 provenance audit — corrective Stage 4 review

**Status:** ORIGINAL P1 COMPLETION CLAIM FAILED · RESOLVED BY SEPARATE P1 v2 PACKAGE · 6 August 2026

> This audit remains the reason E1 run 1 was retracted. The later replacement package
> is [`P1-V2-VERIFIED-REGISTRY.md`](P1-V2-VERIFIED-REGISTRY.md); E1 run 3 and E2 run 3
> use that package without rewriting the failed original registry.

The original registry contains 20 summarized entries, but that is not the same as
20 verified real briefs. The prerequisite required a real, dated document in which
the issuing party expressed outcomes and constraints. Review found that several
physical-family citations are entrant pages, news releases, retrospective coverage,
or proposal/entry records rather than the issuing brief itself.

## Decisive failures

| ID | Original citation type | Corrective finding |
|---|---|---|
| B-P01 Helsinki Library | entrant architecture-office project page plus secondary coverage | Confirms an entry and competition existed; does not contain the City-issued brief or support the registry's full numeric requirement set. |
| B-P02 Guggenheim Helsinki | an unavailable competition site plus secondary launch coverage | No retained issuing conditions or exact source-to-assertion mapping. |
| B-P03 Solar Decathlon | official rules link, no retained copy | Potentially admissible, but the asserted rule set was not pinned or mapped before run 1. |
| B-P04 NASA habitat | NASA news release | Primary announcement, but not the complete Phase 3 rules used as the claimed brief. |
| B-P05 Rebuild by Design | Federal Register competition and registration notice | Admissible primary issuing record for bounded assertions. |
| B-P06 Sydney Opera House | retrospective professional/historical pages | No retained 1956 issuing programme; the Brown Book claims were not pinned. |
| B-P07 Flinders Street | industry news and project coverage | Reports the competition and proposals; it is not the issuing competition brief. |
| B-P08 C40 | live programme site and later launch page | Does not freeze the claimed 2017 call and site-specific conditions. |
| B-P09 Tribune Tower | museum entry record and historical coverage | An entry/retrospective record is not the issuing 1922 programme. |

The 11 software/governance entries point to strong canonical proposal, charter, RFC,
PEP, KEP, NEP, or design records, but E1 run 1 still did not retain exact snapshots or
map each encoded assertion to an exact source location. Its code assigns every brief
assertion the same generic source string, `P1-BRIEF-REGISTRY.md`, rather than the
underlying record.

## Representative live-source checks

Checked 6 August 2026:

- [Helsinki entrant project page](https://h-l.fi/projects/helsinki-central-library-competition/)
  describes one competition entry; it is not the City-issued programme.
- [NASA Phase 3 announcement](https://www.nasa.gov/centers-and-facilities/marshall/nasa-opens-2-million-third-phase-of-3d-printed-habitat-competition/)
  is an official announcement, but it is not the complete rules fixture claimed by P1.
- [Rebuild by Design Federal Register notice](https://www.federalregister.gov/documents/2013/07/29/2013-18163/rebuild-by-design-competition-and-registration)
  is a primary issuing record and is admissible for assertions it actually contains.
- [Flinders Street competition coverage](https://architectureau.com/articles/flinders-street-station-designs-revealed/)
  reports shortlisted proposals; it is not the issuer's competition brief.

These checks establish that the registry mixes document roles. They do not claim that
every candidate is unusable; the remedy is to bind each assertion to the proper issuing
record and exact source entry.

## Result

`P1` has a useful **candidate registry**, not a verified 20-brief fixture package.
Therefore:

- E1 run 1 did execute against 20 hand-entered summaries, but cannot claim the
  Charter S1 real-brief obligation passed;
- E2's breadth row is not admissible evidence either; and
- neither experiment may be counted complete until 20 issuing records are retained
  or otherwise pinned, assertion-level provenance is recorded, and the corrected
  representation test is rerun.

This audit does not delete the registry or run 1. It narrows what those artifacts prove.
