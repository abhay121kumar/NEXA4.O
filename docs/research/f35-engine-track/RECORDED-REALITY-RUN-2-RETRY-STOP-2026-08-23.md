# Recorded-reality Run 2 — authorized retry result: stopped again

**Status:** RETRY FAILED — STOPPED PER BOUNDS — ZERO SOURCES ACQUIRED — OWNER DECISION NEEDED  
**Date:** 23 August 2026  
**Authorization:** `RECORDED-REALITY-RUN-2-RETRY-AUTHORIZATION-2026-08-23.md`

## Measured attempt

| Field | Recorded value |
|---|---|
| Source | `R2-S01`, exact approved URL, unchanged |
| Client change | declared standard browser User-Agent (`Mozilla/5.0 (Windows NT 10.0; Win64; x64) … Chrome/126.0.0.0 Safari/537.36`), via `curl`, direct output to the D-drive custody path, redirects ≤ 5, timeout 90 s |
| HTTP status | **403** (measured this time, not undetermined) |
| Response body | 575-byte Akamai `Access Denied` HTML (edgesuite reference), **deleted, not retained** |
| Final URL | identical to the approved URL — no redirect |
| Source file retained | none; custody directory is empty |
| R2-S02 / R2-S03 | not attempted, per the bound "if it fails, stop again" |

## What the measured 403 establishes

The block is server-side bot protection on the `acc.af.mil` Portals host (Akamai) and
is not cured by a browser User-Agent string alone. It is an access-infrastructure
result. It is not evidence that the document does not exist, is legally restricted, or
is unsuitable — the same PDF was reachable during the frozen discovery inspection.

## Options for the owner (no option is presumed)

**A — Owner manual retrieval of the exact approved source (recommended).** The owner
opens the exact approved URL in his own browser on this machine and saves the PDF
directly into
`evidence/stage-9/recorded-reality-run-2/source-custody/approved-sources/`.
The custody manifest records the method as owner-performed browser retrieval of the
exact approved URL, plus retrieval time, bytes and SHA-256, and the content anchors
are verified before admission. This keeps the exact approved source with no
substitution. R2-S02 and R2-S03 are then attempted under the frozen controls.

**B — Bounded substitution for R2-S01 only.** Replace the blocked PDF with the
official `af.mil` F-35A HTML fact sheet already inspected during frozen discovery
(excluded then only as a duplicate with an older displayed date). Requires explicit
owner approval of the exact substitute URL; its older "current as of" date becomes a
recorded limitation.

**C — Proceed with a two-source corpus (R2-S02, R2-S03 only).** GAO-22-104678 carries
the aircraft-engine-manufacturer association and the three-variant family; the
subject-identity role would rest on GAO instead of a programme fact sheet. Requires
owner approval as a boundary change.

**D — Close Run 2 as blocked.** Stage 10 then runs with
`GAP_UNDETERMINED(MATCHING_RECORDED_REALITY_FOR_PURPOSE_SUBJECT_MISSING)`.
