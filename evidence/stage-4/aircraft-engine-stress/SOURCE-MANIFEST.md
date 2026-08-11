# Aircraft-engine stress sample — source manifest

**Acquired/verified:** 8 August 2026 · **Purpose:** supplemental cross-stage stress material, not a replacement Stage 2 anchor and not a product-domain decision.

All retained artifacts are inside NEXA-4. A hash identifies acquired bytes; it does not prove the source's engineering claim true. Issuer authority, applicability, revision, and evidential role are evaluated separately.

| Local artifact | Bytes | SHA-256 | Issuer and use |
|---|---:|---|---|
| `ecfr-title14-part33-2026-08-03.xml` | 221,113 | `0a772d10effb5a5698cd881ea0a54624ebc23e6cbc0a9d1c84d504f4c6696087` | eCFR snapshot of 14 CFR part 33; §§33.70, 33.75 and 33.94 |
| `ecfr-title14-part39-2026-08-03.xml` | 10,266 | `d00c086c05257ee409bf7ce9ecacc17292704f51d14f84fa44bda2c3a247de7a` | eCFR snapshot of 14 CFR part 39; legal effect, applicability and alternate compliance |
| `faa-ac-33-70-1-info-2026-08-08.html` | 108,212 | `f7bc223f6f60ac3baacf504a823e8c23f24e634125b921365d70ebdb7a095e60` | FAA page identifying active guidance for engine life-limited parts |
| `faa-ac-33-75-1a-info-2026-08-08.html` | 108,852 | `8bb755a1c5ac3948823d3a13670f681698ccddf25f91577e5257a3b51176f3ea` | FAA page identifying active guidance for engine safety analysis |
| `ntsb-dca18ma142-2026-08-08.html` | 84,026 | `05b2696b64fe5d37cda941e6bfc851cbbc669b5bc84b3c36b685f95d3dc1d17f` | NTSB investigation page for Southwest flight 1380; causal chain and recommendations |
| `ntsb-recommendation-process-2026-08-08.html` | 59,995 | `52782d4546e54ce55230b5a97c87796d282b8ab6dc8cea2d2306edf186b002d7` | NTSB statement that it recommends and advocates; recipients act |
| `nasa-thrust-equation-2026-08-08.html` | 9,909 | `56e5dd99146a728757747ab1d24713eb506a28cd9160a8e4d819993f0b4d748c` | NASA Glenn general thrust equation and dimensional explanation |
| `nasa-systems-engineering-crosscutting-2026-08-08.html` | 476,389 | `20d9acecc4a18f969ec8c1f6e2eb58939c565dc025448858f7c089186869463e` | NASA requirements, interface, risk and configuration-management guidance |
| `nasa-systems-engineering-verification-2026-08-08.html` | 392,690 | `a3ba696da86e30122cb220f425d7017881926a096232c4faaafc2a2164a6884f` | NASA verification/validation distinctions and evidence pedigree |
| `sae-arp4754b-2026-08-08.html` | 168,692 | `6f3a0f646f0aacff4d024bc4dc5c601abe7ef0d31cbe634a5f5b63338945ba7f` | SAE official scope/date page for ARP4754B |
| `sae-arp4761a-2026-08-08.html` | 158,818 | `72c73b6fbe6e65fbe542afdc4c1ec0d354641397c1b3d45e1c7512615dfcb0fd` | SAE official scope/date page for ARP4761A |

The stress suite also uses these previously retained Federal Register issuer texts under `../engine-probe/`:

| Local artifact | Bytes | SHA-256 | Correct identification |
|---|---:|---|---|
| `ad-2018-09-10_fr-2018-09338_pub2018-05-02.txt` | 22,030 | `969febc652ca08960e8979f0bf3c14c6326d71d510348c2054dddba18ae0062a` | AD 2018-09-10 |
| `ad-2018-10-11_fr-2018-10657_pub2018-05-17.txt` | 23,284 | `89d35a22f471a5780ca33b6a975d67731f377cdb547e1c0c1c959f99e2734757` | AD 2018-10-11 |
| `ad-emergency-2018-09-51_fr-2018-11027_pub2018-05-23.txt` | 20,133 | `ceef81c264928fd0d52bbe9032c89bb3b87f4e2da5c6ce114fce5fb71262e368` | Federal Register adoption of emergency AD 2018-09-51 |
| `ad-2018-18-01_fr-2018-21245_pub2018-10-01.txt` | 24,670 | `16658c7b5fcf17738306d248fa81f8fc9ae26867b6854af69a28192cbf039943` | AD 2018-18-01 |
| `ad-2018-24-xx_fr-2018-27920_pub2018-12-26.txt` | 24,352 | `9436e7c1ec9b6af27e825eea223b5815b09beb091210d21bcadce50964163bb7` | Legacy filename is wrong; the retained text is AD **2018-26-01** |
| `nprm-withdrawal_fr-2018-20715_pub2018-09-26.txt` | 4,159 | `7ffb0ae53b6edb973311df7c0c3f4b5f564780cf4dfe2548056fe4a14938d688` | Withdrawn proposed rule |
| `ntsb-press-release-2019-11-19.html` | 68,320 | `73cd3c70b3853944e36d44a24c5dd70d61e37a1c31716e2bb87759f5feb5bd4e` | NTSB issuer summary and seven recommendations |

## Inspection limits

- The FAA rule texts establish what the regulator required; they do not establish that any particular operator complied.
- The NTSB record establishes its investigation findings and recommendations; it is not a design approval, compliance verdict, or operating authorization.
- The NASA equation is used only for a declared synthetic calculation fixture. No value in that fixture describes a CFM56-7B or supports an airworthiness conclusion.
- The SAE snapshots expose official scope and revision metadata, not the full controlled standards.
