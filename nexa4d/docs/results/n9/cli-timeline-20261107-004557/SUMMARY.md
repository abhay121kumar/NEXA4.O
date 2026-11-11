# The frozen timeline script through the CLI (20261107-004557)

Script: `qa/tests/prompts/ACCEPTANCE-TIMELINE-HOME-v1.json` [hash verified: 8c5bb35adaa8...].

Each frozen answer is built by ``nexa timeline`` the way the Studio builds it; the stages are read, then what stands at 0, at the start and the middle of every stage, at the end and at 0 again; a third run must print the same record. No model, no Studio.

| answer | what | pass | detail |
|---|---|---|---|
| run1-20261001-0054 | has a story over time | yes | exit 0; 7 stages; 12.5 s; site > Foundation > Ground Floor structure > First Floor structure > Roof > Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed) > openings and finish |
| run1-20261001-0054 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| run1-20261001-0054 | every stage but the site has pieces | yes | site=0, Foundation=34, Ground Floor structure=102, First Floor structure=62, Roof=66, Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed)=73, openings and finish=98 |
| run1-20261001-0054 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| run1-20261001-0054 | everything stands at the end | yes | AT 12.5: 435 of 435 standing, 0 rising |
| run1-20261001-0054 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+34 2.5s=34+0 3.5s=34+102 4.5s=136+0 5.5s=136+62 6.5s=198+0 7.5s=198+66 8.5s=264+0 9.5s=264+73 10.5s=337+0 11.5s=337+98 12.5s=435+0 0s=0+0 |
| run1-20261001-0054 | reading time changes nothing | yes | Hash 13447879412912507095 before and after reading every time: the same |
| run1-20261001-0054 | deterministic | yes | the same RECORD line twice |
| run2-20261001-0113 | has a story over time | yes | exit 0; 7 stages; 12.5 s; site > Foundation > Ground Floor structure > First Floor structure > Roof > Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed) > openings and finish |
| run2-20261001-0113 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| run2-20261001-0113 | every stage but the site has pieces | yes | site=0, Foundation=29, Ground Floor structure=98, First Floor structure=62, Roof=64, Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed)=66, openings and finish=75 |
| run2-20261001-0113 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| run2-20261001-0113 | everything stands at the end | yes | AT 12.5: 394 of 394 standing, 0 rising |
| run2-20261001-0113 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+29 2.5s=29+0 3.5s=29+98 4.5s=127+0 5.5s=127+62 6.5s=189+0 7.5s=189+64 8.5s=253+0 9.5s=253+66 10.5s=319+0 11.5s=319+75 12.5s=394+0 0s=0+0 |
| run2-20261001-0113 | reading time changes nothing | yes | Hash 18150501259701119643 before and after reading every time: the same |
| run2-20261001-0113 | deterministic | yes | the same RECORD line twice |
| run3-20261001-0134 | has a story over time | yes | exit 0; 7 stages; 12.5 s; site > Foundation > Ground Floor structure > First Floor structure > Roof > Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed) > openings and finish |
| run3-20261001-0134 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| run3-20261001-0134 | every stage but the site has pieces | yes | site=0, Foundation=29, Ground Floor structure=102, First Floor structure=62, Roof=64, Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed)=66, openings and finish=75 |
| run3-20261001-0134 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| run3-20261001-0134 | everything stands at the end | yes | AT 12.5: 398 of 398 standing, 0 rising |
| run3-20261001-0134 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+29 2.5s=29+0 3.5s=29+102 4.5s=131+0 5.5s=131+62 6.5s=193+0 7.5s=193+64 8.5s=257+0 9.5s=257+66 10.5s=323+0 11.5s=323+75 12.5s=398+0 0s=0+0 |
| run3-20261001-0134 | reading time changes nothing | yes | Hash 7297449341336679010 before and after reading every time: the same |
| run3-20261001-0134 | deterministic | yes | the same RECORD line twice |
| owner-20260930-2328 | has a story over time | yes | exit 0; 7 stages; 12.5 s; site > Foundation > Ground Floor structure > First Floor structure > Roof > Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed) > openings and finish |
| owner-20260930-2328 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| owner-20260930-2328 | every stage but the site has pieces | yes | site=0, Foundation=29, Ground Floor structure=102, First Floor structure=62, Roof=64, Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed)=66, openings and finish=75 |
| owner-20260930-2328 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| owner-20260930-2328 | everything stands at the end | yes | AT 12.5: 398 of 398 standing, 0 rising |
| owner-20260930-2328 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+29 2.5s=29+0 3.5s=29+102 4.5s=131+0 5.5s=131+62 6.5s=193+0 7.5s=193+64 8.5s=257+0 9.5s=257+66 10.5s=323+0 11.5s=323+75 12.5s=398+0 0s=0+0 |
| owner-20260930-2328 | reading time changes nothing | yes | Hash 15251915104100462564 before and after reading every time: the same |
| owner-20260930-2328 | deterministic | yes | the same RECORD line twice |
| live1-20261002-0407 | has a story over time | yes | exit 0; 7 stages; 12.5 s; site > Foundation > Ground Floor structure > First Floor structure > Roof > Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed) > openings and finish |
| live1-20261002-0407 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| live1-20261002-0407 | every stage but the site has pieces | yes | site=0, Foundation=29, Ground Floor structure=102, First Floor structure=62, Roof=64, Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed)=66, openings and finish=76 |
| live1-20261002-0407 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| live1-20261002-0407 | everything stands at the end | yes | AT 12.5: 399 of 399 standing, 0 rising |
| live1-20261002-0407 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+29 2.5s=29+0 3.5s=29+102 4.5s=131+0 5.5s=131+62 6.5s=193+0 7.5s=193+64 8.5s=257+0 9.5s=257+66 10.5s=323+0 11.5s=323+76 12.5s=399+0 0s=0+0 |
| live1-20261002-0407 | reading time changes nothing | yes | Hash 10953506382637456299 before and after reading every time: the same |
| live1-20261002-0407 | deterministic | yes | the same RECORD line twice |
| live2-20261002-0525 | has a story over time | yes | exit 0; 7 stages; 12.5 s; site > Foundation > Ground Floor structure > First Floor structure > Roof > Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed) > openings and finish |
| live2-20261002-0525 | the required states, in order | yes | site, foundation, ground floor, first floor, roof, openings and finish - each after the one before |
| live2-20261002-0525 | every stage but the site has pieces | yes | site=0, Foundation=29, Ground Floor structure=99, First Floor structure=62, Roof=64, Drainage (assumed), Water supply (assumed), inspection chamber (assumed) and Electricity (assumed)=66, openings and finish=75 |
| live2-20261002-0525 | nothing stands at the start | yes | AT 0: 0 standing, 0 rising, stage 'site' |
| live2-20261002-0525 | everything stands at the end | yes | AT 12.5: 395 of 395 standing, 0 rising |
| live2-20261002-0525 | standing never decreases, and 0 again gives 0 | yes | 0s=0+0 0s=0+0 0.25s=0+0 0.5s=0+0 1.5s=0+29 2.5s=29+0 3.5s=29+99 4.5s=128+0 5.5s=128+62 6.5s=190+0 7.5s=190+64 8.5s=254+0 9.5s=254+66 10.5s=320+0 11.5s=320+75 12.5s=395+0 0s=0+0 |
| live2-20261002-0525 | reading time changes nothing | yes | Hash 5453820278918698325 before and after reading every time: the same |
| live2-20261002-0525 | deterministic | yes | the same RECORD line twice |

Passed: 48 of 48.
