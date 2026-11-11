# The frozen timeline script through the CLI (20261108-144726)

Script: `qa/tests/prompts/ACCEPTANCE-TIMELINE-HOME-v1.json` [hash verified: 8c5bb35adaa8...].

Each frozen answer is built by ``nexa timeline`` the way the Studio builds it; the stages are read, then what stands at 0, at the start and the middle of every stage, at the end and at 0 again; a third run must print the same record. No model, no Studio.

| answer | what | pass | detail |
|---|---|---|---|
| run1-20261001-0054 | has a story over time | yes | exit 0; 7 stages; 12.5 s; site > Foundation > Ground Floor structure > First Floor structure > Walls and Roof > Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed) > openings and finish |
| run1-20261001-0054 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| run1-20261001-0054 | every stage but the site has pieces | yes | site=0, Foundation=29, Ground Floor structure=138, First Floor structure=94, Walls and Roof=3, Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed)=72, openings and finish=96 |
| run1-20261001-0054 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| run1-20261001-0054 | everything stands at the end | yes | AT 12.5: 432 of 432 standing, 0 rising |
| run1-20261001-0054 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+29 2.5s=29+0 3.5s=29+138 4.5s=167+0 5.5s=167+94 6.5s=261+0 7.5s=261+3 8.5s=264+0 9.5s=264+72 10.5s=336+0 11.5s=336+96 12.5s=432+0 0s=0+0 |
| run1-20261001-0054 | reading time changes nothing | yes | Hash 12019124051737710727 before and after reading every time: the same |
| run1-20261001-0054 | deterministic | yes | the same RECORD line twice |
| run2-20261001-0113 | has a story over time | yes | exit 0; 7 stages; 12.5 s; site > Foundation > Ground Floor structure > First Floor structure > Walls and Roof > Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed) > openings and finish |
| run2-20261001-0113 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| run2-20261001-0113 | every stage but the site has pieces | yes | site=0, Foundation=29, Ground Floor structure=128, First Floor structure=100, Walls and Roof=3, Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed)=66, openings and finish=89 |
| run2-20261001-0113 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| run2-20261001-0113 | everything stands at the end | yes | AT 12.5: 415 of 415 standing, 0 rising |
| run2-20261001-0113 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+29 2.5s=29+0 3.5s=29+128 4.5s=157+0 5.5s=157+100 6.5s=257+0 7.5s=257+3 8.5s=260+0 9.5s=260+66 10.5s=326+0 11.5s=326+89 12.5s=415+0 0s=0+0 |
| run2-20261001-0113 | reading time changes nothing | yes | Hash 4395437455167401929 before and after reading every time: the same |
| run2-20261001-0113 | deterministic | yes | the same RECORD line twice |
| run3-20261001-0134 | has a story over time | yes | exit 0; 7 stages; 12.5 s; site > Foundation > Ground Floor structure > First Floor structure > Walls and Roof > Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed) > openings and finish |
| run3-20261001-0134 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| run3-20261001-0134 | every stage but the site has pieces | yes | site=0, Foundation=29, Ground Floor structure=138, First Floor structure=94, Walls and Roof=3, Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed)=66, openings and finish=89 |
| run3-20261001-0134 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| run3-20261001-0134 | everything stands at the end | yes | AT 12.5: 419 of 419 standing, 0 rising |
| run3-20261001-0134 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+29 2.5s=29+0 3.5s=29+138 4.5s=167+0 5.5s=167+94 6.5s=261+0 7.5s=261+3 8.5s=264+0 9.5s=264+66 10.5s=330+0 11.5s=330+89 12.5s=419+0 0s=0+0 |
| run3-20261001-0134 | reading time changes nothing | yes | Hash 8182738377381026908 before and after reading every time: the same |
| run3-20261001-0134 | deterministic | yes | the same RECORD line twice |
| owner-20260930-2328 | has a story over time | yes | exit 0; 7 stages; 12.5 s; site > Foundation > Ground Floor structure > First Floor structure > Walls and Roof > Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed) > openings and finish |
| owner-20260930-2328 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| owner-20260930-2328 | every stage but the site has pieces | yes | site=0, Foundation=29, Ground Floor structure=138, First Floor structure=94, Walls and Roof=3, Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed)=66, openings and finish=89 |
| owner-20260930-2328 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| owner-20260930-2328 | everything stands at the end | yes | AT 12.5: 419 of 419 standing, 0 rising |
| owner-20260930-2328 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+29 2.5s=29+0 3.5s=29+138 4.5s=167+0 5.5s=167+94 6.5s=261+0 7.5s=261+3 8.5s=264+0 9.5s=264+66 10.5s=330+0 11.5s=330+89 12.5s=419+0 0s=0+0 |
| owner-20260930-2328 | reading time changes nothing | yes | Hash 18389815245767873801 before and after reading every time: the same |
| owner-20260930-2328 | deterministic | yes | the same RECORD line twice |
| live1-20261002-0407 | has a story over time | yes | exit 0; 7 stages; 12.5 s; site > Foundation > Ground Floor structure > First Floor structure > Walls and Roof > Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed) > openings and finish |
| live1-20261002-0407 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| live1-20261002-0407 | every stage but the site has pieces | yes | site=0, Foundation=29, Ground Floor structure=138, First Floor structure=94, Walls and Roof=3, Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed)=66, openings and finish=90 |
| live1-20261002-0407 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| live1-20261002-0407 | everything stands at the end | yes | AT 12.5: 420 of 420 standing, 0 rising |
| live1-20261002-0407 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+29 2.5s=29+0 3.5s=29+138 4.5s=167+0 5.5s=167+94 6.5s=261+0 7.5s=261+3 8.5s=264+0 9.5s=264+66 10.5s=330+0 11.5s=330+90 12.5s=420+0 0s=0+0 |
| live1-20261002-0407 | reading time changes nothing | yes | Hash 9244561670059597886 before and after reading every time: the same |
| live1-20261002-0407 | deterministic | yes | the same RECORD line twice |
| live2-20261002-0525 | has a story over time | yes | exit 0; 7 stages; 12.5 s; site > Foundation > Ground Floor structure > First Floor structure > Walls and Roof > Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed) > openings and finish |
| live2-20261002-0525 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| live2-20261002-0525 | every stage but the site has pieces | yes | site=0, Foundation=29, Ground Floor structure=129, First Floor structure=100, Walls and Roof=3, Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed)=66, openings and finish=89 |
| live2-20261002-0525 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| live2-20261002-0525 | everything stands at the end | yes | AT 12.5: 416 of 416 standing, 0 rising |
| live2-20261002-0525 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+29 2.5s=29+0 3.5s=29+129 4.5s=158+0 5.5s=158+100 6.5s=258+0 7.5s=258+3 8.5s=261+0 9.5s=261+66 10.5s=327+0 11.5s=327+89 12.5s=416+0 0s=0+0 |
| live2-20261002-0525 | reading time changes nothing | yes | Hash 11100954703335334745 before and after reading every time: the same |
| live2-20261002-0525 | deterministic | yes | the same RECORD line twice |

Passed: 48 of 48.
