# Stage 7 targeted human-review packet specification

> **Owner vision amendment — 16 August 2026:** the human judgment role below is a
> Stage 7 truth-validation control, not a permanent allocation that leaves technical
> authorship, reasoning or solving with the human. NEXA's binding architecture remains
> `HUMAN -> PURPOSE / INTENT -> NEXA -> REALITY`.

**Status:** REQUIRED DESIGN INPUT — NOT YET AUTHORED OR SEALED  
**Date:** 11 August 2026

## 1. Purpose

Stage 7 must test the NEXA vision while preparing the evaluation, not create a second
document-research job for the human reviewer.

> NEXA does the searching and evidence assembly. The human does the judgment.

Abhay is not required to rediscover facts across the full ESA corpus or read every PDF
line by line. For each assigned truth unit, the evaluation custodian must provide a
targeted, source-hashed evidence panel that lets him answer one question:

> Does this claimed fact, relationship, status or missing-evidence boundary follow
> from the cited primary source?

The panel is an inspection aid, not an authority. The retained primary file remains
the authority and must always be one click away.

## 2. Independence boundary

The evaluated NEXA build must not create, select or revise its own answer key or the
acceptance-review packet. Before any evaluated NEXA run, the evaluation custodian
builds the packet from the frozen source corpus and held-out truth-set draft using a
versioned, deterministic extraction/rendering process. No evaluated NEXA answer may
be used to choose a passage, change context or resolve a review finding.

The evaluated slice must later demonstrate the same user-facing principle—concise
answer, targeted evidence and optional drill-down—but its output is scored only after
the independently prepared package is sealed.

## 3. One evidence panel

Each panel must contain:

- a stable panel ID and all linked truth-row IDs;
- the plain-language assertion and its expected type/status;
- exact primary-source path, byte length and SHA-256;
- printed page and PDF page index, plus section/table/row when available;
- a focused page image or excerpt with the relevant passage visibly marked;
- enough preceding/following context to prevent quote selection from changing meaning;
- extracted text labelled **inspection aid; primary page controls**;
- a short `SUPPORTS` statement;
- a short `DOES NOT ESTABLISH` boundary for closure, authority, safety, disposition,
  time or scope where relevant;
- a direct locator for the full primary file and adjacent pages;
- renderer/extractor identity and version, panel hash and generation time; and
- an explicit warning when OCR, layout, handwriting or scan quality is uncertain.

Several truth rows may link to one panel when they depend on the same passage. The
reviewer verifies that passage once and then judges each linked atomic row. Repeated
navigation to the same page is prohibited as routine review work.

## 4. Reviewer workload and actions

The assigned review population is exactly the BRD-required set:

- 100% of critical truth units; and
- a deterministic 20% sample of non-critical truth units, rounded up, minimum 32.

It is not automatically all 200 or more rows. For the assigned population, Abhay
reviews each unique evidence panel and records a judgment for every linked row.

Allowed judgments are:

- `PASS` — the cited primary evidence supports the row and its limits;
- `FIX` — the row, locator, context or boundary is wrong; or
- `HOLD` — the supplied evidence is missing, unreadable, ambiguous or insufficient.

Opening and reading the full PDF is required only when:

- the panel is ambiguous, incomplete, unreadable or appears selectively cropped;
- identity, revision, time, scope or authority cannot be judged from the panel;
- another source or adjacent passage appears to contradict it;
- a missing-evidence row has an incomplete or disputed registered search-scope panel
  (this does not require a manual reread of the whole corpus); or
- the row is selected for the pre-registered source-fidelity spot check.

`HOLD` cannot be converted to `PASS` by assumption. The truth-set author or custodian
must repair the packet, retain the finding history and return it to Abhay before seal.

## 5. Packet integrity checks

Before Abhay receives the packet, an automated preflight must verify:

1. every panel resolves to the frozen primary-source hash;
2. every locator opens the declared page and surrounding context;
3. every excerpt/image hash matches the generated manifest;
4. every assigned truth row maps to at least one panel or an explicit search-scope
   panel for a missing-evidence assertion;
5. no evaluated NEXA answer or post-evaluation artifact is present; and
6. duplicate passage mappings are grouped rather than presented as repeated searches.

The assigned-row population, criticality, sorted non-critical population, sampler,
candidate-manifest SHA-256 seed and selected IDs are frozen before Abhay sees them.
The packet excludes author rationale, prior adjudication discussion and any evaluated
NEXA output. Panel `SUPPORTS` and `DOES NOT ESTABLISH` statements are propositions for
Abhay to judge, not instructions to pass.

Every OCR-derived panel and a deterministic 20% sample of unique non-OCR panels
(minimum 10) must be compared directly with the original PDF pages and adjacent
context. Any extraction, crop, page-mapping or context mismatch fails the packet
preflight and must be corrected before acceptance review continues.

Shared panels reduce navigation only. Abhay must record one judgment per assigned row.
Every repaired `FIX` or `HOLD` returns to Abhay with history retained. Any unresolved
`FIX` or `HOLD` blocks C4/C9 and cannot be overridden by the author or owner.

## 6. Seal requirement

The final reviewer packet, panel manifest, generator identity, assigned-row list,
sampling seed/method, Abhay's judgments, adjudication history and source-fidelity
spot-check record are mandatory C9 artifacts. Their paths, byte lengths and SHA-256
values are included in the package manifest.

No panel or linked truth row may be changed after evaluated output exists. A necessary
change invalidates that sealed evaluation version and requires a new seal before a
new evaluated run.
