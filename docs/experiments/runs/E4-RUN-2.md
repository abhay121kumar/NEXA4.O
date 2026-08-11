# E4 run 2 — retrospective custody report

**Date executed:** 6 August 2026  
**Historical verdict:** **FAIL**, correctly rejecting its own annual calculation  
**Retained output:** `E4-RUN-2-output.txt`, SHA-256 `b389891b4d5f5a58749cb230923d22495df67dcca5ee640456c05b8216763443`

Stronger checks caught the excessive generation result. However, the run's 3x-median
outlier rule was itself invalid for intermittent appliances and high-output summer PV
days. It also still selected thermal-emulator channels as electrical consumption and
summed daily-reset counters incorrectly.

As with run 1, the exact implementation was overwritten and was not retained as a
separately pinned artifact. This retrospective report does not claim replayability.

