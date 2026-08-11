# Stage 4 supplemental evidence manifest

**Recorded:** 6 August 2026 · **Hash algorithm:** SHA-256

This manifest covers only evidence added during Stage 4. It does not modify or
replace the closed Stage 2 evidence package.

| Retained file | Bytes | SHA-256 | Source and custody note |
|---|---:|---|---|
| [`pmc6506832-detailed-energy-model-nzertf-snapshot-2026-08-06.html`](pmc6506832-detailed-energy-model-nzertf-snapshot-2026-08-06.html) | 228,311 | `51ad30f31b7510b7435feaed71da1c8dca9d668ec3104ef17d34a4a3dd1dcb7f` | Dated snapshot of the NIST-authored detailed-model article; supplies model/measurement and published component/uncertainty records. |
| [`nzertf/all-subsystems-hour-year1-nist.csv`](nzertf/all-subsystems-hour-year1-nist.csv) | 36,858,939 | `101a6ea26862254a30f2643d177fe2b346990f0f9d2514a7be0be30e19841b68` | Official NIST Year 1 `All-Subsystems-hour.csv`; exact byte size and SHA-256 match the official hash row already retained in `evidence/stage-2/nzertf/official-nist-data-hashes.csv`. Acquired 6 August 2026 after the corrective audit found that the smaller Stage 2 slice could not calculate total household consumption. |
| [`p1-v2/SOURCE-MANIFEST.md`](p1-v2/SOURCE-MANIFEST.md) | 5,978 | `17c68e97dc8eb4869a7b4b0581746e6a28faf5da5dfad23514078d670d044c10` | Custody index for the corrected P1 breadth package: 20 retained issuer/canonical records plus one real owner-instruction stimulus. Individual byte counts and hashes are verified in that submanifest. |

The all-subsystems file was not available to E4 runs 1–3 or E7 run 1. It is a
new, explicitly versioned input for corrective E4 run 4 and E7 run 2.

The P1 v2 package was acquired only after the corrective audit invalidated E1 run 1 and
E2's breadth claim. It is the input for E1 run 3 and E2 run 3, not retroactive evidence
for the earlier runs.
