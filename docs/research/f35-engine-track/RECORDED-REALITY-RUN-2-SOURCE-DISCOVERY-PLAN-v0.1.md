# Recorded-reality Run 2 source-discovery plan v0.1

**Status:** PRE-DISCOVERY PLAN — MUST BE HASH-FROZEN BEFORE SEARCH  
**Date:** 22 August 2026  
**Acquisition:** forbidden during discovery  
**Project boundary:** `D:\personal project\NEXA-4`

## Objective

Propose the smallest exact list of lawfully public primary sources needed to establish
only:

1. which engine identity, family or variant—if any—is officially and time-boundedly
   associated with the Stage-8 purpose subject;
2. the minimum officially published characteristics necessary to distinguish that
   subject from another variant, only when identity cannot otherwise be resolved;
3. whether an independent official public record corroborates or disputes that
   identity/status; and
4. an access/legal classification only when an authoritative public source directly
   supports the exact classification.

This is source discovery, not fact extraction or assessment.

## Maximum search and source budget

- maximum search queries: 4;
- maximum result pages opened for metadata inspection: 8;
- maximum sources proposed for acquisition: 4;
- default target: 2–3 sources;
- no search for geometry, materials, tolerances, manufacturing instructions,
  performance maps, control logic, maintenance data or restricted technical detail;
- no general turbofan textbook, physics, airflow, heat or thrust research; and
- no Run 3 if this budget cannot establish a sufficient source list.

## Permitted source roles

| Role | Needed only for | Preferred authority |
|---|---|---|
| `SUBJECT_IDENTITY_PRIMARY` | aircraft/engine association, family or variant, applicable time | official U.S. government or programme office |
| `MANUFACTURER_PUBLIC_IDENTITY` | manufacturer identity and minimal public distinguishing characteristics | official manufacturer public page or public data sheet |
| `INDEPENDENT_OFFICIAL_CORROBORATION` | variant/status/time corroboration or dispute | official U.S. government oversight, acquisition or public-agency report |
| `ACCESS_STATUS_AUTHORITY` | exact public-access restriction or legal status | official statute, regulation, government control-list or authoritative agency guidance |

No role is mandatory merely because it exists. `ACCESS_STATUS_AUTHORITY` is omitted if
no access/legal claim is necessary. General background cannot substitute for a
subject-specific source.

## Permitted discovery domains

Only primary/official publishers may be opened during discovery:

- official U.S. government and military domains (`.gov` or `.mil`);
- the official public website of the manufacturer identified by an official source;
- official U.S. legislative, regulatory or government-accountability repositories.

News, Wikipedia, blogs, forums, social media, mirrors, document aggregators, leaked
repositories, paywall bypasses and third-party technical databases are excluded.

## Metadata recorded for each candidate

- candidate ID;
- exact URL;
- displayed title;
- publisher and official-domain basis;
- displayed publication/update date, or `NOT_DISPLAYED`;
- document/page type and apparent MIME;
- proposed source role;
- why it may be necessary;
- overlap with another candidate;
- public-access observation without legal inference;
- proposed decision: `INCLUDE`, `EXCLUDE_DUPLICATE`, `EXCLUDE_LOW_AUTHORITY`,
  `EXCLUDE_OUT_OF_SCOPE` or `UNDETERMINED`.

No substantive engine assertion, quote, specification value or legal conclusion is
recorded during discovery.

## Selection rule

Choose the smallest set that can support subject identity with at least one primary
official record and, when materially necessary, one independent official
corroboration. Manufacturer material cannot be the sole support for a government
programme association when an official programme source is available.

Published characteristics are included only when required to distinguish identity or
variant for the later gap question. Interesting technical material is excluded.

## Stop and failure conditions

Stop immediately when:

- the search/open budget is exhausted;
- only non-primary or restricted-looking material remains;
- a page requests credentials, controlled access or special authorization;
- the source identity or public-access basis is unclear;
- enough candidates exist for the smallest sufficient list; or
- the result is honestly `SOURCE_LIST_UNDERDETERMINED`.

Discovery success does not authorize acquisition. The exact proposed list returns to
the owner. Only explicit approval of that list authorizes downloading its source bytes
directly into the D-drive project and building a custody manifest.

## Vision boundary

The engine is one test subject, not NEXA's architecture. Discovery serves the
purpose-to-reality relationship by identifying accountable evidence about what may
already exist. It does not begin design, engineering translation, model generation,
physics analysis, feasibility or a solution route.
