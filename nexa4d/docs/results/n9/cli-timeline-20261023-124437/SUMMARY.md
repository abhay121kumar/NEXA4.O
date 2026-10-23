# The frozen timeline script through the CLI (20261023-124437)

Script: `qa/tests/prompts/ACCEPTANCE-TIMELINE-HOME-v1.json` [hash verified: 8c5bb35adaa8...].

Each frozen answer is built by ``nexa timeline`` the way the Studio builds it; the stages are read, then what stands at 0, at the start and the middle of every stage, at the end and at 0 again; a third run must print the same record. No model, no Studio.

| answer | what | pass | detail |
|---|---|---|---|
| run1-20261001-0054 | has a story over time | yes | exit 0; 6 stages; 10.5 s; site > Foundation > Ground Floor structure > First Floor structure > Roof > openings and finish |
| run1-20261001-0054 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| run1-20261001-0054 | every stage but the site has pieces | yes | site=0, Foundation=1, Ground Floor structure=20, First Floor structure=17, Roof=66, openings and finish=10 |
| run1-20261001-0054 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| run1-20261001-0054 | everything stands at the end | yes | AT 10.5: 114 of 114 standing, 0 rising |
| run1-20261001-0054 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+1 2.5s=1+0 3.5s=1+20 4.5s=21+0 5.5s=21+17 6.5s=38+0 7.5s=38+66 8.5s=104+0 9.5s=104+10 10.5s=114+0 0s=0+0 |
| run1-20261001-0054 | reading time changes nothing | yes | Hash 8197885216820620819 before and after reading every time: the same |
| run1-20261001-0054 | deterministic | yes | the same RECORD line twice |
| run2-20261001-0113 | has a story over time | yes | exit 0; 6 stages; 10.5 s; site > Foundation > Ground Floor structure > First Floor structure > Roof > openings and finish |
| run2-20261001-0113 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| run2-20261001-0113 | every stage but the site has pieces | yes | site=0, Foundation=1, Ground Floor structure=20, First Floor structure=17, Roof=64, openings and finish=10 |
| run2-20261001-0113 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| run2-20261001-0113 | everything stands at the end | yes | AT 10.5: 112 of 112 standing, 0 rising |
| run2-20261001-0113 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+1 2.5s=1+0 3.5s=1+20 4.5s=21+0 5.5s=21+17 6.5s=38+0 7.5s=38+64 8.5s=102+0 9.5s=102+10 10.5s=112+0 0s=0+0 |
| run2-20261001-0113 | reading time changes nothing | yes | Hash 14505111890337484805 before and after reading every time: the same |
| run2-20261001-0113 | deterministic | yes | the same RECORD line twice |
| run3-20261001-0134 | has a story over time | yes | exit 0; 6 stages; 10.5 s; site > Foundation > Ground Floor structure > First Floor structure > Roof > openings and finish |
| run3-20261001-0134 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| run3-20261001-0134 | every stage but the site has pieces | yes | site=0, Foundation=1, Ground Floor structure=20, First Floor structure=17, Roof=64, openings and finish=10 |
| run3-20261001-0134 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| run3-20261001-0134 | everything stands at the end | yes | AT 10.5: 112 of 112 standing, 0 rising |
| run3-20261001-0134 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+1 2.5s=1+0 3.5s=1+20 4.5s=21+0 5.5s=21+17 6.5s=38+0 7.5s=38+64 8.5s=102+0 9.5s=102+10 10.5s=112+0 0s=0+0 |
| run3-20261001-0134 | reading time changes nothing | yes | Hash 10409151409948483963 before and after reading every time: the same |
| run3-20261001-0134 | deterministic | yes | the same RECORD line twice |
| owner-20260930-2328 | has a story over time | yes | exit 0; 6 stages; 10.5 s; site > Foundation > Ground Floor structure > First Floor structure > Roof > openings and finish |
| owner-20260930-2328 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| owner-20260930-2328 | every stage but the site has pieces | yes | site=0, Foundation=1, Ground Floor structure=20, First Floor structure=17, Roof=64, openings and finish=10 |
| owner-20260930-2328 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| owner-20260930-2328 | everything stands at the end | yes | AT 10.5: 112 of 112 standing, 0 rising |
| owner-20260930-2328 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+1 2.5s=1+0 3.5s=1+20 4.5s=21+0 5.5s=21+17 6.5s=38+0 7.5s=38+64 8.5s=102+0 9.5s=102+10 10.5s=112+0 0s=0+0 |
| owner-20260930-2328 | reading time changes nothing | yes | Hash 6199616086772632638 before and after reading every time: the same |
| owner-20260930-2328 | deterministic | yes | the same RECORD line twice |
| live1-20261002-0407 | has a story over time | yes | exit 0; 6 stages; 10.5 s; site > Foundation > Ground Floor structure > First Floor structure > Roof > openings and finish |
| live1-20261002-0407 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| live1-20261002-0407 | every stage but the site has pieces | yes | site=0, Foundation=1, Ground Floor structure=20, First Floor structure=17, Roof=64, openings and finish=11 |
| live1-20261002-0407 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| live1-20261002-0407 | everything stands at the end | yes | AT 10.5: 113 of 113 standing, 0 rising |
| live1-20261002-0407 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+1 2.5s=1+0 3.5s=1+20 4.5s=21+0 5.5s=21+17 6.5s=38+0 7.5s=38+64 8.5s=102+0 9.5s=102+11 10.5s=113+0 0s=0+0 |
| live1-20261002-0407 | reading time changes nothing | yes | Hash 1034909584616390570 before and after reading every time: the same |
| live1-20261002-0407 | deterministic | yes | the same RECORD line twice |
| live2-20261002-0525 | has a story over time | yes | exit 0; 6 stages; 10.5 s; site > Foundation > Ground Floor structure > First Floor structure > Roof > openings and finish |
| live2-20261002-0525 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| live2-20261002-0525 | every stage but the site has pieces | yes | site=0, Foundation=1, Ground Floor structure=20, First Floor structure=17, Roof=64, openings and finish=10 |
| live2-20261002-0525 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| live2-20261002-0525 | everything stands at the end | yes | AT 10.5: 112 of 112 standing, 0 rising |
| live2-20261002-0525 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+1 2.5s=1+0 3.5s=1+20 4.5s=21+0 5.5s=21+17 6.5s=38+0 7.5s=38+64 8.5s=102+0 9.5s=102+10 10.5s=112+0 0s=0+0 |
| live2-20261002-0525 | reading time changes nothing | yes | Hash 1540029168197231633 before and after reading every time: the same |
| live2-20261002-0525 | deterministic | yes | the same RECORD line twice |

Passed: 48 of 48.
