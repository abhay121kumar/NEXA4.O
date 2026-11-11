# NEXA test cases: journeys-20261107-200128

Cases: `qa\tests\prompts\ACCEPTANCE-JOURNEYS-v1.json`

| # | case | from | size | model | verdict | detail |
|---|---|---|---|---|---|---|
| 1 | owner-brief-live | The owner's own brief, live, then every control and the change journey on the dr | 1200x572 (drawn 1120x560) | live | **Wrong answer on request** | expected: the whole request stands in the conversation as typed; NEXA: why is it taking long? (5 of 82 checks failed) |
| 2 | owner-brief-live | The owner's own brief, live, then every control and the change journey on the dr | 1920x1080 (drawn 1840x980) | kept | **Wrong answer on request** | expected: says "2 storeys"; NEXA: Requested: / - 3 bhk duplex house facing east / - 2 floors ("duplex", as L&T Realty defines it) / - 3 bedrooms / - a site 30 by 40 feet (9.14 m by 12.19 m) / - for 5 people / - money to spend: INR 4,600,000 (currency not (7 of 82 checks failed) |
| - | two-storey-kept | | | | **not run** | |
| - | other-brief-kept | | | | **not run** | |

Result: 0 of 2 accepted, 2 not run - NOT DONE: development is not complete until every case is Accepted
