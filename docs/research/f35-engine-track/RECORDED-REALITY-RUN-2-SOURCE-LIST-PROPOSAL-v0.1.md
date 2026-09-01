# Recorded-reality Run 2 exact source-list proposal v0.1

**Status:** PROPOSED FOR OWNER REVIEW — SOURCE BYTES NOT ACQUIRED  
**Date:** 22 August 2026  
**Discovery boundary:** `RECORDED-REALITY-RUN-2-SOURCE-DISCOVERY-PLAN-v0.1.md`  
**Project boundary:** `D:\personal project\NEXA-4`

## Decision requested

Approve or reject this exact three-source list. The owner's earlier words, **“i approve
and continue,”** approved the bounded Run-2 question and metadata discovery. They do
not constitute approval of this list, which did not yet exist.

No source bytes may be acquired until this exact list is explicitly approved.

## Proposed admitted sources

### R2-S01 — Air Combat Command F-35A fact sheet

- **Decision:** `INCLUDE`
- **Role:** `SUBJECT_IDENTITY_PRIMARY`
- **Exact acquisition URL:**
  `https://www.acc.af.mil/Portals/92/Docs/Fact%20Sheets%20-%202020%20Update/Facts%20Sheets%20-%202023%20Update/F35%20Lightning%20II_MAR%202023.pdf?ver=RYqP_9LUz9hOYamAoubIHg%3D%3D`
- **Displayed title:** `F-35 Lightning II`
- **Publisher:** Air Combat Command, U.S. Air Force (`acc.af.mil`)
- **Displayed date:** `Current as of March 24, 2023`
- **Type observed during discovery:** PDF, 2 pages, `application/pdf`
- **Why necessary:** an official aircraft-variant record can establish the public,
  time-bounded F-35A-to-engine association without presuming that every F-35 variant
  has the same exact engine configuration.
- **Boundary:** it is an F-35A fact sheet. It does not by itself establish the exact
  propulsion configuration of F-35B or F-35C, design-grade completeness, present-day
  configuration, feasibility, or manufacturability.
- **Public-access observation:** the exact PDF URL was reachable without credentials
  during metadata discovery. This is not a legal classification.
- **Planned acquisition after approval:** save the exact HTTP response body directly
  to D:, then record retrieval time, final URL, byte length and SHA-256.

### R2-S02 — Pratt & Whitney F135 public product page

- **Decision:** `INCLUDE`
- **Role:** `MANUFACTURER_PUBLIC_IDENTITY`
- **Exact acquisition URL:**
  `https://www.rtx.com/en/prattwhitney/products/military-engines/f135`
- **Displayed title:** `F135 Engine`
- **Publisher:** Pratt & Whitney, an RTX business (`rtx.com`)
- **Displayed publication/update date:** `NOT_DISPLAYED`; page footer observed as
  `© 2026 Pratt & Whitney`
- **Type observed during discovery:** web page, `text/html`
- **Why necessary:** the official manufacturer page distinguishes the public F135
  family association across the three F-35 variants. It prevents the F-35A-specific
  source from being silently generalized to the whole aircraft family.
- **Boundary:** manufacturer statements require exact quotation, retrieval time and
  corroboration status. Marketing language cannot establish government acceptance,
  design authority, exact variant configuration, design-grade data, or current
  airworthiness.
- **Public-access observation:** the canonical page was reachable without credentials
  after redirect from the older Pratt & Whitney URL. This is not a legal
  classification.
- **Planned acquisition after approval:** save the canonical page's raw HTTP response
  body directly to D:, recording the requested URL, final URL, retrieval time, byte
  length and SHA-256. Dynamic content not present in the retained bytes cannot support
  an assertion.

### R2-S03 — GAO-22-104678 accessible report

- **Decision:** `INCLUDE`
- **Role:** `INDEPENDENT_OFFICIAL_CORROBORATION`
- **Exact acquisition URL:** `https://www.gao.gov/assets/730/721771.pdf`
- **Displayed title:** `F-35 AIRCRAFT: DOD Should Assess and Update Its Engine
  Sustainment Strategy to Support Desired Outcomes`
- **Publisher:** U.S. Government Accountability Office (`gao.gov`)
- **Displayed date:** July 2022; product page states published and publicly released
  19 July 2022
- **Type observed during discovery:** accessible PDF, 60 pages, `application/pdf`
- **Why necessary:** it supplies independent official, time-bounded corroboration of
  the F-35/F135/manufacturer relationship and exposes that the F-35 is a three-variant
  family. It is not used as a general engine textbook or design source.
- **Boundary:** the report addresses sustainment during its stated assessment period.
  It does not establish current configuration, complete engine reality, geometry,
  manufacturing data, feasibility, release authority or the sufficiency of public
  information for a working model.
- **Public-access observation:** the GAO product page linked this accessible PDF and it
  was reachable without credentials. This is not a legal classification.
- **Planned acquisition after approval:** save the exact PDF response body directly to
  D:, then record retrieval time, final URL, byte length and SHA-256.

## Deliberately excluded candidates

| Candidate | Decision | Reason |
|---|---|---|
| U.S. Air Force `af.mil` F-35A HTML fact sheet, current as of April 2014 | `EXCLUDE_DUPLICATE` | The selected March 2023 Air Combat Command PDF has the same official subject role, a clearer bounded artifact and a later displayed date. |
| GAO-22-104678 HTML product page | `EXCLUDE_DUPLICATE` | It remains the canonical metadata landing page, but the selected accessible PDF contains the frozen report body. The dynamic page's later recommendation updates must not be mixed into the July 2022 report. |
| Older `prattwhitney.com` F135 URL | `EXCLUDE_DUPLICATE` | It redirects to the selected canonical RTX/Pratt & Whitney URL. Only the final canonical response is proposed for custody. |
| Additional programme-office, product-card and military fact-sheet search results | `EXCLUDE_OUT_OF_SCOPE` | The smallest three-role list was reached. Opening or adding more material would duplicate identity support or broaden the run without a declared need. |
| General turbofan, physics, airflow, heat, thrust, geometry, materials, maintenance or manufacturing sources | `EXCLUDE_OUT_OF_SCOPE` | Those questions belong to later separately approved research, not this recorded-reality supplement. |
| Legal or access-control authority source | `EXCLUDE_OUT_OF_SCOPE` | No legal restriction claim is needed for this list. Absence from these three sources will be recorded as `NOT_FOUND_IN_APPROVED_PUBLIC_CORPUS` or `LEGAL_ACCESS_STATUS_UNDETERMINED`, never as `NOT_LAWFULLY_AVAILABLE`. |

## Sufficiency and stopping rule

This list's sufficiency is an assumption to be tested, not an established fact. It is
the smallest proposed combination of:

1. an official aircraft-variant identity record;
2. an official manufacturer family record; and
3. an independent official corroborating record.

If these bytes cannot support a material assertion, the result remains missing,
disputed or underdetermined. The run will not add sources after seeing the answer, and
there is no automatic Run 3.

## What approval would authorize

Approval authorizes only:

1. acquisition of these three exact sources directly into the D-drive project;
2. a custody manifest with URL, final URL, retrieval time, byte length and SHA-256;
3. freeze of the admitted corpus and controls; and
4. the already bounded recorded-reality assessment after that freeze.

Approval does not authorize design, simulation, geometry, physics research,
manufacturing work, restricted-data acquisition, Stage 10, or a claim that a public
description can produce a working engine model.

