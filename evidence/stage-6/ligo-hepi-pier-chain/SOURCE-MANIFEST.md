# Stage 6 — COMPLETE end-to-end chain on ONE part

**Retrieved:** 10 August 2026 · all files fetched over HTTPS from public URLs · **no login, no account**
**Subject part:** `LIGO-D080521` — **HEPI Pier Interface Schematic and PCB** (the board inside the HEPI Pier Interface Chassis, Advanced LIGO seismic isolation)
**Programme:** Advanced LIGO, Seismic Isolation (SEI/HEPI) subsystem, LIGO Laboratory (Caltech/MIT), NSF-funded
**Status:** CANDIDATE EVIDENCE for Stage 6. Not an approved Stage 6 decision.
**Custody:** files retained unmodified; the SHA-256 is the identity; a mismatch invalidates any conclusion drawn from the file.

---

## Why this closes Option 2

The earlier finding (LIGO Advanced Timing System) had four of five layers but **no public change-approval record**. This part has **all five layers, for the same part number**, and — critically — the layers **cross-verify each other numerically**.

## The five layers

| # | Layer | File | SHA-256 (16) | Bytes |
|---|---|---|---|---|
| 0 | **Requirement / function context** — HEPI system, actuation and sensing requirements | `00-requirement-HEPI-system-paper.pdf` | `3F43B906734DA730` | 7,626,167 |
| 2 | **Native design** — Altium packaged project (source, not PDF) | `02-native-altium-D080521-v4.zip` | `772AFBED0ABFA68B` | 661,209 |
| 2 | **Design, human-readable** — released schematic, revision v4 | `02-design-schematic-D080521-v4.pdf` | `E1BF51970CC7E27C` | 1,069,622 |
| 3 | **Identity / BOM / manufacturing** — ODB++, BOM, gerber, pick-and-place | `03-bom-gerber-odb-D080521-v4.zip` | `F80481D192439907` | 349,087 |
| 4 | **CHANGE APPROVAL AND AUTHORITY** — Document Change Notice | `04-DCN-approval-E1200420-v2.pdf` | `E724A708E525ED1E` | 19,775 |
| 5 | **Verification** — chassis test procedure with pass/fail criteria | `05-test-procedure-T1200365-v3.pdf` | `17C05B330C147B2D` | 117,831 |
| 5 | extracted text of the above (for grep/audit) | `05-test-procedure-T1200365-v3.txt` | `FAFBF451413EC1A1` | 7,453 |

**Revision history of the part (from the DCC record):** `x0` (2009-01-28) → `v1` (2009-03-13) → `v2` (2009-05-07) → `v3` (2009-08-18) → **`v4`** (the revision the DCN below authorized).

## Layer 4 in full — the record that was missing everywhere else

From `04-DCN-approval-E1200420-v2.pdf`, quoted verbatim:

```
LIGO - E1200420-v2                                     sheet 1 of 2
Document Change Notice (DCN)                           New Rev: V4
Document No. Doc-Rev:  D080521-v3
Title: HEPI Pier Pod Design Change Notice

CHANGE DESCRIPTION (FROM/TO):
Initial Release has been changed to v4 by changing R13 from a 2 KOhm
resistor to a 33.2K Ohm resistor. This will change the gain of the L4C
channels from 22 to 333. A thin film resistor should be used for this
replacement. An example of good parts are Digikey P/N:
RNCP1206FTD33K2CT-ND.

REASON FOR CHANGE: To raise the gain of the L4C channels in the Pier Pods.

ACTION: Incorporate Change

DISPOSITION OF HARDWARE (IDENTIFY SERIAL NUMBERS)
  List S/Ns which comply already: None
  List S/Ns to be reworked/scrapped: All
  List S/N's to be built with this change: all future Chassis.

SAFETY, COST, SCHEDULE, REQUIREMENTS IMPACT?   NO / YES
(If YES, enter CR (CCB) or TCP (TRB) #)

APPROVALS:                        DATE
ORIGINATOR:  Ben Abbott           4/24/2012
TASK LEADER: Brian Lantz
GROUP LEADER:
DCC RELEASE:
                                                    Form F0900007-v1
```

Named distribution recorded on the form: `excomm (Lab Grp Leads, LSC Spokesperson)`, `Michael Landry (LHO AdL Liaison)`, `Brian O'Reilly (LLO AdL Liaison)`, `Bill Tyler (Lab Safety & QA)`; recommended: `Ken Mason`, `Brian Lantz`, `Richard McCarthy`, `Celine Remet`, `Mike Fyffe`, `Vincent L'Huiller`.

## The cross-verification — decision traced into as-built and into test

This is the part that makes the chain real rather than merely present.

1. **The decision** (DCN, layer 4) authorizes: R13 → **33.2 kΩ**, raising L4C channel gain **22 → 333**.
2. **The as-built manufacturing data** (layer 3, inside `03-bom-gerber-odb-D080521-v4.zip`, file `odb/steps/pcb/layers/comp_+_top/components`) contains, verbatim:
   ```
   CMP 0 3.7194122 7.9444122 90 N R13_L4C3 33.2K
   CMP 0 2.6894122 7.9494122 90 N R13_L4C2 33.2K
   ```
   Three instances exist — `R13_L4C1`, `R13_L4C2`, `R13_L4C3` — one per L4C channel.
3. **The verification** (layer 5, `05-test-procedure-T1200365-v3.pdf` §5.2) states the channels *"have a gain of **334 V/V**"*, and §5.3 defines noise pass/fail limits (*"Nominal is under 4.2 µV/Hz @10 Hz"*).

So: **authorized value → present in released manufacturing instructions → confirmed by an independent test criterion.** The 333 (design intent) vs 334 V/V (test nominal) difference is the expected rounding between the ideal gain ratio and the measured nominal.

## Governing authority process (separate folder, same programme)

`../ligo-change-authority/` holds the process law and worked examples:

| File | What it establishes |
|---|---|
| `ECR-PROCESS-M1200274-v4.pdf` | *"the Systems Group reviews and decides on a disposition for the ECR"*; CCB review required when *"cumulative cost changes within an account exceeds $50K"* (per M1400104); TRB triggers = performance requirement change, baseline design change, interface change, or reduced reliability/quality/safety; field-change authority = site Commissioning Leader / site Detection Coordinator / Systems Engineering |
| `ECR-E1800041-v1.pdf` | real ECR: named requester Daniel Sigg, 2/21/2018, component-level changes, cost ~$2,000–3,000, impacted documentation `D1700017` |
| `ECR-E1700107-v1.pdf` | real ECR: requesters Kiwamu Izumi / Daniel Sigg, 3/27/2017 |
| `ECR-E1400428.pdf` | real ECR: requester Duncan Macleod, 10/24/2014, impacts both interferometers |
| `DCN-E000123-00.pdf` | fully signed DCN: ORIGINATOR Betsy Weaver 3/6/00, TASK LEADER Doug Cook 3/6/00, GROUP LEADER **Rai Weiss** 3/6/00, OTHER Dennis Coyne 3/13/00 |

## Honest limits

- **The ECR that preceded this specific DCN was not located.** LIGO's process distinguishes ECR (request approval) from DCN (record the implemented change). We hold the DCN for D080521 and real ECRs from the same programme, but not the ECR→DCN pair for this exact part.
- **The DCN's GROUP LEADER and DCC RELEASE lines are blank** in the retained PDF; only ORIGINATOR carries a date. The TASK LEADER is named without a date.
- **ECR dispositions are not public.** The `Notes and Changes` field points to LIGO's internal FRS issue tracker (`services.ligo-la.caltech.edu/FRS`), which is not publicly readable.
- **Layer 0 is a peer-reviewed system paper, not a controlled requirements specification.** A formal HEPI requirements document was not located in public DCC.
- **No as-built serial-number history** (which physical chassis were reworked) is public, though the DCN commands *"to be reworked/scrapped: All"*.
- This is **electronics/PCB (Altium)**, not mechanical CATIA. It proves the record model must sit above any tool ecosystem; it does not exercise mechanical CAD.

## Boundary

These files demonstrate that a complete requirement→design→identity→authorized change→verification chain **exists publicly for one real part in one real programme**. They establish nothing about NEXA's architecture, no product decision, no domain selection, and no Stage 6 approval. All retrieval and storage occurred inside `D:\personal project\NEXA-4`.
