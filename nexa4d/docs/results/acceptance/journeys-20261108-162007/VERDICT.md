# NEXA test cases: journeys-20261108-162007

Cases: `D:\personal project\NEXA-4\nexa4d\qa\tests\prompts\ACCEPTANCE-JOURNEYS-v1.json`

| # | case | from | size | model | verdict | detail |
|---|---|---|---|---|---|---|
| 1 | owner-brief-live | The owner's own brief, live, then every control and the change journey on the dr | 1200x572 (drawn 1120x560) | live | **Wrong answer on step 20 "add 2 windows"** | expected: the view is different from step 19's; NEXA: mean difference 0.3 of 255 (2 of 89 checks failed) |
| 2 | owner-brief-live | The owner's own brief, live, then every control and the change journey on the dr | 1920x1080 (drawn 1840x980) | kept | **Wrong answer on step 20 "add 2 windows"** | expected: the view is different from step 19's; NEXA: mean difference 0.2 of 255 (2 of 86 checks failed) |
| 3 | two-storey-kept | A house from answers kept on this machine, then the owner's kinds of words: slip | 1200x572 (drawn 1120x560) | kept | **Accepted** | 52 of 52 checks |
| 4 | two-storey-kept | A house from answers kept on this machine, then the owner's kinds of words: slip | 1920x1080 (drawn 1840x980) | kept | **Accepted** | 52 of 52 checks |
| 5 | other-brief-kept | Another shape of brief (the owner's 25 lakh brief, its live answer of 2026-11-04 | 1200x572 (drawn 1120x560) | kept | **Wrong answer on step 2 "add 2 windows"** | expected: the view is different from step 1's; NEXA: mean difference 0.3 of 255 (2 of 27 checks failed) |
| 6 | other-brief-kept | Another shape of brief (the owner's 25 lakh brief, its live answer of 2026-11-04 | 1920x1080 (drawn 1840x980) | kept | **Wrong answer on step 2 "add 2 windows"** | expected: the view is different from step 1's; NEXA: mean difference 0.2 of 255 (2 of 27 checks failed) |

Result: 2 of 6 accepted - NOT DONE: development is not complete until every case is Accepted
