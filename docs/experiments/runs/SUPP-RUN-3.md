# Stage 4 corrective supplemental run 3 (v1.2)

**Executed:** 9 August 2026  
**Current status:** FROZEN-SCOPE PASS; later boundary probes found additional gaps corrected by v1.3  
**Formal package:** [`SUPP-RUN-3-package.json`](SUPP-RUN-3-package.json)

## Why v1.2 existed

An independent second audit of v1.1 reproduced 13/13 counterexamples: 10 implementation defects and 3 verification/evidence defects. v1.1 accepted empty authority, let input order select truth, crashed on a state cycle and unknown unit, ignored an extra formula term, released unresolved criteria, and typed two verification outcomes instead of calculating them.

v1.2 was frozen before implementation to correct only those findings. v1 and v1.1 remain unchanged history.

## Formal result

- computed verification repairs: **3/3 pass**;
- C11-C17 suite: **36/36 pass**;
- representative injected faults: **7/7 detected by red assertion, 0 crashes**;
- two v1.2 executions: return codes 0, stderr empty, original stdout bytes identical;
- v1.1 exact stdout hash reproduced: `95E60377250976BFEFD1CFF75CA2014DAB299E17B71ECAC5BB9DF0DAB060FC0F`;
- authoritative E1-E7 regression: **7/7 pass and every historical output byte-identical**.

Raw v1.2 stdout SHA-256: `B16A1501AF68EC7B052053833A4800A3B70D8CA9C13B7B2F786B71D9386815F7`.

## Failed development attempts retained

The computed verifier initially rejected an incorrectly transcribed exact marker. Three suite attempts then stopped because the test fixture omitted the now-required authority record, referenced a non-existent uncertainty constant, and used incorrect documentary-record field names. None was counted as a pass; the formal package records them.

## Later boundary finding

After the clean frozen run, an exploratory probe showed that v1.2 could still release a blank proposal and an empty checklist, coerce the string `"False"` into a reached threshold, downgrade invalid presence vocabulary, crash on a text-valued quantity, emit NaN/Infinity, and crash on an offset-naive projection request with no relations. These cases were outside v1.2's frozen C11-C17 scope but conflict with approved Stage 3 admission, time, quantity and no-silent-release rules.

Therefore v1.2's frozen-scope pass remains true, but v1.2 is not the final supplemental apparatus. The versioned correction is [`SUPP-RUN-4.md`](SUPP-RUN-4.md).

## Boundary

This run proves apparatus conformance only for predeclared cases. It does not prove design adequacy, physical truth, human usability, scale, concurrency, real workspace behavior, compliance, certification or airworthiness.
