# CERN EDMS owner-downloads — acquisition and bounded review

**Acquired:** 10 August 2026  
**Source route:** manually downloaded by the owner from CERN EDMS, then moved into this directory without filename changes.  
**Purpose:** test whether the public CERN CATIA-class corpus can provide one connected 11T change path: rule/design → change → authority decision → test or physical outcome.

## Integrity inventory

| Retained file | SHA-256 |
|---|---|
| `1070863_1.zip` | `0767BF24BD51DE70D5056D82CFD66BB3F6FEA5920D253D0EAEA62B10E93177D9` |
| `1332816_1.zip` | `C2EAECC588AA94948E0BD682722326471CDD706CB6995DBBF76B5C8AE98C8A5D` |
| `1723851_0.7.zip` | `52AF1932CDFAA19B7AF5675CCCCA296F2AA110D0CC297ADFEC2C3F216F48EBA0` |
| `2423503_0.99.zip` | `1B6985260D69D8FDFAF429419D2EE94E999D00C990CC945FE7637E2CF7F3A32F` |
| `2423503_1.1.zip` | `0D7EC819DD607DCC18C2A625460690796027720159DC1BA31803B8F9B0A28DEB` |
| `HL_PDR_prelims-final.IBA.V03.docx` | `791A9AE8150EC4320E452BDF29A66C5FF1C2D5A027524DFAFCB3C5666D69FBA8` |

## What inspection established

### `1332816_1.zip`

Contains the one-page `11T_Dipole_Parameters.pdf`: a technical parameter comparison for single- and twin-aperture 11T dipoles. It supplies design quantities such as aperture, field, stored energy, and forces. It does **not** identify a controlled requirement, an ECR, an approval, a serialised manufactured unit, or a test result.

### `1723851_0.7.zip`

Contains a 2016 HL-LHC Technical Design Report package. Its report has a dedicated chapter, “11 T dipole and new connection cryostat for the dispersion suppressor collimators.” It establishes the design rationale: two shorter 11T dipoles and a TCLD collimator could replace a standard main dipole to create integration space. This is pre-change programme/design evidence, not an individual approved change record.

### `2423503_0.99.zip` and `2423503_1.1.zip`

Contain 2020/2021 HL-LHC Technical Design Report packages. They preserve a later design baseline and describe 11T full assemblies, quality-assurance intent, and planned testing. The 2021 report cites, among other records, a cold-powering-test document (`EDMS 2211895`) and an 11T full-assembly integration study (`EDMS 1904620`). Those references are high-value leads, but a citation inside a TDR is not proof that a particular ECR was approved or that a named article passed/failed a test.

`2423503_0.99.zip` also contains `Drawings_RA4.pdf`. Visual review of all eight pages confirms a real CERN controlled-layout drawing set with `LHCLSXH_0001` through `LHCLSXH_0016` title blocks and “Optics version” layouts. The pages concern integration layouts around points 1, 2, 5, and 8. No direct relation to the 11T ECR/change/test chain was located. It must not be represented as the missing 11T released configuration evidence.

### `HL_PDR_prelims-final.IBA.V03.docx`

The preliminary HL-LHC design material includes the 11T-dipole/dispersion-suppressor-collimator design and an illustrative 3D TCLD/11T assembly. It is useful for the historical rules-and-design layer, but it contains no completed ECR authority cycle or executed test evidence for one changed unit.

### `1070863_1.zip`

Contains `LHC_gas_nozzle_paper` in DOCX and PDF forms. It is not part of the 11T/TCLD configuration chain and should be excluded from that candidate rather than stretched into relevance.

## Honest current conclusion

These downloads materially strengthen the **rules and design** layers of the CERN/11T candidate. They do not close the missing links: a released decision for the exact 11T change, a controlled post-change configuration tied to that decision, and test/outcome evidence tied to the same configuration/item.

The fragmentation is itself valuable evidence for NEXA’s problem statement, but it is not evidence that one public CERN record set supplies the requested complete all-layer case.

## Retrieval decision

**FROZEN AS OF 10 AUGUST 2026.** Stop broad CERN EDMS collection. Further large TDR/layout packages are expected to add context while leaving the same identity links unproved. Resume only for a sharply identified record that can close a specific link, such as:

1. the separate 11T full-assembly ECR referenced by `LHC-TC-EC-0013`;
2. a released drawing/configuration explicitly linked to that ECR;
3. a test/nonconformance document for the same serialised assembly; or
4. a formal cancellation/replacement baseline linked to the affected configuration.

If those links are inaccessible or not public, preserve CERN as a strong ecosystem-fragmentation case and choose a different public case for the one-complete-chain Stage 6 test. Do not fabricate the unavailable links.

**Operational consequence:** CERN remains admissible as evidence of the fragmented CATIA/PLM-era problem NEXA addresses. It is not the active candidate for the Stage 6 one-complete-public-chain test.
