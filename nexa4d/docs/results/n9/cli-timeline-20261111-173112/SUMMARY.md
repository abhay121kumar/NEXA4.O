# The frozen timeline script through the CLI (20261111-173112)

Script: `qa/tests/prompts/ACCEPTANCE-TIMELINE-HOME-v1.json` [hash verified: 8c5bb35adaa8...].

Each frozen answer is built by ``nexa timeline`` the way the Studio builds it; the stages are read, then what stands at 0, at the start and the middle of every stage, at the end and at 0 again; a third run must print the same record. No model, no Studio.

| answer | what | pass | detail |
|---|---|---|---|
| run1-20261001-0054 | has a story over time | yes | exit 0; 7 stages; 12.5 s; site > Foundation > Ground Floor structure > First Floor structure > Walls and Roof > Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed) > openings and finish |
| run1-20261001-0054 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| run1-20261001-0054 | every stage but the site has pieces | yes | site=0, Foundation=29, Ground Floor structure=138, First Floor structure=113, Walls and Roof=3, Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed)=72, openings and finish=96 |
| run1-20261001-0054 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| run1-20261001-0054 | everything stands at the end | yes | AT 12.5: 451 of 451 standing, 0 rising |
| run1-20261001-0054 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+29 2.5s=29+0 3.5s=29+138 4.5s=167+0 5.5s=167+113 6.5s=280+0 7.5s=280+3 8.5s=283+0 9.5s=283+72 10.5s=355+0 11.5s=355+96 12.5s=451+0 0s=0+0 |
| run1-20261001-0054 | reading time changes nothing | yes | Hash 10507858929723616037 before and after reading every time: the same |
| run1-20261001-0054 | deterministic | yes | the same RECORD line twice |
| run2-20261001-0113 | has a story over time | yes | exit 0; 7 stages; 12.5 s; site > Foundation > Ground Floor structure > First Floor structure > Walls and Roof > Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed) > openings and finish |
| run2-20261001-0113 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| run2-20261001-0113 | every stage but the site has pieces | yes | site=0, Foundation=29, Ground Floor structure=128, First Floor structure=119, Walls and Roof=3, Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed)=66, openings and finish=89 |
| run2-20261001-0113 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| run2-20261001-0113 | everything stands at the end | yes | AT 12.5: 434 of 434 standing, 0 rising |
| run2-20261001-0113 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+29 2.5s=29+0 3.5s=29+128 4.5s=157+0 5.5s=157+119 6.5s=276+0 7.5s=276+3 8.5s=279+0 9.5s=279+66 10.5s=345+0 11.5s=345+89 12.5s=434+0 0s=0+0 |
| run2-20261001-0113 | reading time changes nothing | yes | Hash 3483257499701416037 before and after reading every time: the same |
| run2-20261001-0113 | deterministic | yes | the same RECORD line twice |
| run3-20261001-0134 | has a story over time | yes | exit 0; 7 stages; 12.5 s; site > Foundation > Ground Floor structure > First Floor structure > Walls and Roof > Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed) > openings and finish |
| run3-20261001-0134 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| run3-20261001-0134 | every stage but the site has pieces | yes | site=0, Foundation=29, Ground Floor structure=138, First Floor structure=113, Walls and Roof=3, Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed)=66, openings and finish=89 |
| run3-20261001-0134 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| run3-20261001-0134 | everything stands at the end | yes | AT 12.5: 438 of 438 standing, 0 rising |
| run3-20261001-0134 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+29 2.5s=29+0 3.5s=29+138 4.5s=167+0 5.5s=167+113 6.5s=280+0 7.5s=280+3 8.5s=283+0 9.5s=283+66 10.5s=349+0 11.5s=349+89 12.5s=438+0 0s=0+0 |
| run3-20261001-0134 | reading time changes nothing | yes | Hash 3291177445241565478 before and after reading every time: the same |
| run3-20261001-0134 | deterministic | yes | the same RECORD line twice |
| owner-20260930-2328 | has a story over time | yes | exit 0; 7 stages; 12.5 s; site > Foundation > Ground Floor structure > First Floor structure > Walls and Roof > Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed) > openings and finish |
| owner-20260930-2328 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| owner-20260930-2328 | every stage but the site has pieces | yes | site=0, Foundation=29, Ground Floor structure=138, First Floor structure=113, Walls and Roof=3, Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed)=66, openings and finish=89 |
| owner-20260930-2328 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| owner-20260930-2328 | everything stands at the end | yes | AT 12.5: 438 of 438 standing, 0 rising |
| owner-20260930-2328 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+29 2.5s=29+0 3.5s=29+138 4.5s=167+0 5.5s=167+113 6.5s=280+0 7.5s=280+3 8.5s=283+0 9.5s=283+66 10.5s=349+0 11.5s=349+89 12.5s=438+0 0s=0+0 |
| owner-20260930-2328 | reading time changes nothing | yes | Hash 11985839852429863913 before and after reading every time: the same |
| owner-20260930-2328 | deterministic | yes | the same RECORD line twice |
| live1-20261002-0407 | has a story over time | yes | exit 0; 7 stages; 12.5 s; site > Foundation > Ground Floor structure > First Floor structure > Walls and Roof > Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed) > openings and finish |
| live1-20261002-0407 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| live1-20261002-0407 | every stage but the site has pieces | yes | site=0, Foundation=29, Ground Floor structure=138, First Floor structure=113, Walls and Roof=3, Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed)=66, openings and finish=90 |
| live1-20261002-0407 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| live1-20261002-0407 | everything stands at the end | yes | AT 12.5: 439 of 439 standing, 0 rising |
| live1-20261002-0407 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+29 2.5s=29+0 3.5s=29+138 4.5s=167+0 5.5s=167+113 6.5s=280+0 7.5s=280+3 8.5s=283+0 9.5s=283+66 10.5s=349+0 11.5s=349+90 12.5s=439+0 0s=0+0 |
| live1-20261002-0407 | reading time changes nothing | yes | Hash 16659416307010134202 before and after reading every time: the same |
| live1-20261002-0407 | deterministic | yes | the same RECORD line twice |
| live2-20261002-0525 | has a story over time | yes | exit 0; 7 stages; 12.5 s; site > Foundation > Ground Floor structure > First Floor structure > Walls and Roof > Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed) > openings and finish |
| live2-20261002-0525 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| live2-20261002-0525 | every stage but the site has pieces | yes | site=0, Foundation=29, Ground Floor structure=129, First Floor structure=119, Walls and Roof=3, Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed)=66, openings and finish=89 |
| live2-20261002-0525 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| live2-20261002-0525 | everything stands at the end | yes | AT 12.5: 435 of 435 standing, 0 rising |
| live2-20261002-0525 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+29 2.5s=29+0 3.5s=29+129 4.5s=158+0 5.5s=158+119 6.5s=277+0 7.5s=277+3 8.5s=280+0 9.5s=280+66 10.5s=346+0 11.5s=346+89 12.5s=435+0 0s=0+0 |
| live2-20261002-0525 | reading time changes nothing | yes | Hash 16159549737085053672 before and after reading every time: the same |
| live2-20261002-0525 | deterministic | yes | the same RECORD line twice |

Passed: 48 of 48.
