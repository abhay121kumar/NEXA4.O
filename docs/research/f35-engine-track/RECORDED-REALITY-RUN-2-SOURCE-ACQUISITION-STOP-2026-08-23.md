# Recorded-reality Run 2 source-acquisition hard stop

**Status:** STOPPED ON FIRST URL — NO SUBSTITUTION — ZERO SOURCES ACQUIRED  
**Date:** 23 August 2026  
**Stage 10:** NOT STARTED / NOT AUTHORIZED

## Authority and frozen boundary

The owner approved exactly the proposal whose SHA-256 is:

`93CF7B46A6DD306850234CE5891E516CD45548FD11BA785EFA507A90B5C5D64B`

The owner added this condition:

> if any URL fails or returns different content at acquisition, stop and report — no
> substitution without my approval.

Before acquisition, the proposal, approval, acquisition controls, discovery result,
Run-2 question and vision guardrail were frozen in
`RECORDED-REALITY-RUN-2-PRE-ACQUISITION-FREEZE-v0.1.json`.

- freeze aggregate SHA-256:
  `F64A01FF6043BA94623C48CBEAB0E09B564863C373AACDD13A280510560DCD99`;
- freeze-manifest SHA-256:
  `A556F1F72DFEF76629A0BB25C4ECD6FCA43551C689D45D05BF90FD742080128C`;
- freeze verification before acquisition: `PASS`, 6/6 files, 38,744 bytes.

## Attempted acquisition

| Field | Recorded value |
|---|---|
| Source | `R2-S01` |
| Approved URL | `https://www.acc.af.mil/Portals/92/Docs/Fact%20Sheets%20-%202020%20Update/Facts%20Sheets%20-%202023%20Update/F35%20Lightning%20II_MAR%202023.pdf?ver=RYqP_9LUz9hOYamAoubIHg%3D%3D` |
| Intended D-drive target | `evidence/stage-9/recorded-reality-run-2/source-custody/approved-sources/R2-S01-AIR-COMBAT-COMMAND-F35-LIGHTNING-II-MAR-2023.pdf` |
| Method | PowerShell `Invoke-WebRequest`, exact approved URL, direct `-OutFile`, redirects limited to 5, timeout 60 seconds |
| Result | `URL_ACQUISITION_FAILED(ACCESS_DENIED)` |
| Error class | `WebCmdletWebResponseException` |
| HTTP status | `UNDETERMINED_FROM_FAILED_COMMAND_OUTPUT` |
| Response observation | server error body reported `Access Denied` and an `errors.edgesuite.net` reference |
| Source file created | no |
| Admitted bytes | 0 |

The intended target directory exists but is empty. An error page was not retained as
source evidence.

## Required stop behaviour performed

- `R2-S02` was not attempted.
- `R2-S03` was not attempted.
- no alternate user agent was tried;
- no query string was removed;
- no browser cache or web-tool rendering was copied;
- no alternate official page, mirror or substitute source was used;
- no source assertion, custody manifest or corpus freeze was fabricated; and
- no recorded-reality assessment or Stage 10 work began.

## Current result and next authority gate

The acquisition result is:

`BLOCKED_EXACT_SOURCE_ACQUISITION(R2-S01_ACCESS_DENIED)`

This is an infrastructure/access result, not evidence that the source does not exist,
is restricted by law or is unsuitable. The approved three-source corpus does not yet
exist.

Further acquisition requires a new owner instruction choosing an exact next action.
No option is presumed and no substitution is authorized by this record.

