# Advanced LIGO timing-system source manifest

**Status:** core local acquisition, 10 August 2026. This manifest distinguishes retained files from public sources verified in the DCC browser. A URL is not represented as a locally frozen artefact.

## Retained locally

| File | SHA-256 | Source URL | Retrieved |
|---|---|---|---|
| `requirements-timing-synchronization-T070218-00.pdf` | `F4A36E157F6BF354800F6804313C35D9FCE52838500641CDD492621E5B2D9691` | `https://dcc.ligo.org/public/0027/T070218/000/T070218-00.pdf` | 10 August 2026 |
| `final-design-T070173-06.pdf` | `26883ED7A3C2705B14080C1E1227C99531CB7729D85DE7AEC12FB1E0E398D32E` | `https://dcc.ligo.org/public/0095/T070173/001/T070173-06.pdf` | 10 August 2026 |
| `fabrication-readiness-review-T0900032-v1.pdf` | `237C41AD80BFE18018AB3A924CD90AECE3A91E5F6D36858B9DF457EABB0EB7F2` | `https://dcc.ligo.org/public/0000/T0900032/001/REPORT_fdr_LIGO-T0900032-v1.pdf` | 10 August 2026 |
| `change-request-E1600261-v1.pdf` | `1E85B4217FBEEE1B961DB7EADEE0168FB8B5F6698BC28C50AAE2C194F5A800E0` | `https://dcc.ligo.org/public/0127/E1600261/001/E1600261-v1.pdf` | 10 August 2026 |
| `test-procedure-T080083-02.pdf` | `F03B362F325DE9F3BA13F260857D9CC399921D5E2C7457739441A51403E08FF3` | `https://dcc.ligo.org/public/0000/T080083/002/Timing-MasterFanout-Test_Plan_001_T080083-02.pdf` | 10 August 2026 |
| `test-results-T0900050-001.pdf` | `8E3F9097D88221FB586AA67C0FCE0632441C76A8B21C48DCC84B951F6488E345` | `https://dcc.ligo.org/public/0000/T0900050/001/Test_Result_Document_AdvLIGO_OTD_001_LIGO-T0900050.pdf` | 10 August 2026 |
| `operational-witness-GW170817-T1700438.pdf` | `4D643FCD63EAC323CB1EBF0FE7BDB57A726F6858FD28812544DA2AB207FA5C5C` | `https://dcc.ligo.org/public/0145/T1700438/001/aLIGO_BBH_Candidate_TimingWitness_GW170817.pdf` | 10 August 2026 |
| `timing-calibration-method-P080072-00.pdf` | `F1118F0AE35167F9390870CA5CA71983236D18B080941CAC30769BD60148AAF8` | `https://dcc.ligo.org/public/0006/P080072/000/P080072-00.pdf` | 10 August 2026 |
| `diagnostic-data-structure-E0900036-001.pdf` | `FA19CADFA92450486ED2A01A6D247E9C1468951C514501E5DC4F5DEBE93FC86E` | `https://dcc.ligo.org/public/0000/E0900036/001/Diagnostic_Information_Transfer_Definition_001_LIGO-E0900036.pdf` | 10 August 2026 |
| `native-altium-design-D070011-B.zip` | `3CD8C1DBC3C31C162E3EBC4750A5A6556C8EFC7ABBFD67A6543E5DFA5AD70E0B` | `https://dcc.ligo.org/public/0021/D070011/000/D070011-B.zip` | 10 August 2026 |

`P080072-00` is retained as indirect supporting method evidence only. It describes an
earlier LIGO configuration and must not be substituted for a missing Advanced-LIGO
raw analysis artefact.

The native package is a valid archive (64 named archive entries).  It contains the
Altium project, PCB/schematic artefacts, assembly/BOM outputs, and the `PLL.nb` and
`ImpedanceRouting.nb` Mathematica analysis notebooks.  This establishes locally
retained native design-analysis source.  It does **not** establish that the archived
package is a complete as-built configuration, a released manufacturing traveller, or
the raw arrays/runnable analysis code behind `T0900050`.

## Verified public sources awaiting local retention

- `E090002-00-D`, Master/FanOut Integration Plan: `https://dcc.ligo.org/public/0000/E090002/001/MasterFanout_Chassis_Integration_Plan_002_LIGO-E090002-00-D.pdf`
- `E080543`, Master/FanOut assembly instructions: `https://dcc.ligo.org/LIGO-E080543/public`

## Excluded incomplete transfer

`integration-plan-E090002-00-D.pdf` is present at 4,823,825 bytes after a direct
transfer timed out.  The DCC page reports the source as 36.9 MB.  The local partial
file has a PDF header but is not a complete controlled document, has no claimed
checksum, and is **not evidence**.  The public integration record remains a verified
web source only until a complete retained copy can be acquired.

## Custody correction: superseded incomplete transfer observation

An initial direct transfer of `D070011-B.zip` reached 8,079,826 bytes and failed an
archive listing.  It was not used as evidence and had no claimed checksum.  A later
direct re-acquisition from the same public DCC URL completed at 14,405,020 bytes;
its archive listing succeeds and its SHA-256 is recorded above.  This correction
preserves the failed-transfer history while identifying the retained artefact that is
eligible for evidence use.
