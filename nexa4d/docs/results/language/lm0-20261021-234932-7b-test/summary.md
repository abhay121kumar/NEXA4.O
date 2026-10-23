# Base model on nexa.change-proposal/v1, split test

Model: `qwen2.5-7b-instruct-q4_k_m.gguf` (sha256 65b8fcd92af6b4fe...), runtime ['built with Clang 20.1.8 for Windows x86_64'], temperature 0, seed 1.

28 examples in 1123.8 s (load 22.5 s). JSON valid 1.0, schema valid 1.0, **exact 0.0**.

| field | agreement |
|---|---|
| intent | 0.714 |
| part | 0.714 |
| new_part_name | 0.929 |
| count | 0.536 |
| storey | 0.893 |
| side | 0.964 |
| host | 0.357 |
| measure | 0.821 |
| direction | 0.821 |
| amount | 0.643 |
| shape | 1.0 |
| missing | 0.321 |
| said | 0.143 |

Needing a question: 4; the model listed what was missing in 1.0 of them; it guessed instead of asking in 0.

| label provenance | examples | exact | intent |
|---|---|---|---|
| agent_drafted | 23 | 0.0 | 0.783 |
| owner_confirmed_next | 5 | 0.0 | 0.4 |

scored against labels the AI agent drafted (with the owner's rulings where they exist); no label has been reviewed by the owner as a structured proposal, so this is a baseline of the mechanism, not evidence of quality.

| id | request | exact | wrong fields | guessed |
|---|---|---|---|---|
| s20261015-070830-t02 | i said 2 Floors, you make only 1 Floors | False | intent, count, missing |  |
| s20261019-185019-t02 | add door in back | False | count, host |  |
| s20261019-185019-t03 | add a door on the first floor at the front | False | host, amount |  |
| s20261019-185019-t04 | good nexa i love you | False | missing |  |
| s20261019-185019-t05 | remove 1 window in front of house ground floor | False | host, amount, missing |  |
| s20261019-185019-t06 | remove rood | False | count, missing |  |
| s20261019-185019-t08 | no i wanted do it, remove the roof i want to see how it look , after t | False | count, host, missing |  |
| s20261019-185019-t09 | make roof flat | False | count, measure, direction |  |
| s20261019-185019-t11 | take back means what ever previous recent pompt i have given you need  | False | intent, part, count, host, measure, direction, amount, missing |  |
| s20261019-214636-t02 | add bathroom | False | intent, part, count, host, missing |  |
| s20261019-214636-t03 | ground flor | False | intent, part, new_part_name, storey, host, missing |  |
| s20261019-214636-t04 | ground floor | False | intent, part, new_part_name, storey, missing |  |
| s20261019-214636-t05 | add a bathroom at ground floor | False | part, host, amount, missing |  |
| s20261019-214636-t06 | make roof flat | False | count, measure, missing |  |
| s20261019-214636-t08 | redo | False | part, count, measure, missing |  |
| s20261019-214636-t09 | increase roof height by 30meter | False | count, host |  |
| s20261020-071521-t02 | i said two floors but you make 1 floor onyl why? | False | intent, missing |  |
| s20261021-222851-t02 | make roof flat | False | count, host, measure, direction |  |
| s20261021-222851-t04 | add a chimini on the Roof | False | part, missing |  |
| s20261021-222851-t05 | add one more chimini on the roof | False | direction, amount, missing |  |
| s20261021-222851-t06 | you are saying wrong i said one more means total 2 chiminis but in the | False | intent, host, amount, missing |  |
| s20261021-222851-t07 | add door | False | count, host |  |
| s20261021-222851-t08 | add door on the first floor at the front | False | count, host |  |
| s20261021-222851-t09 | add two window | False | host, amount |  |
| s20261021-222851-t10 | add 2 windows on the first floor at the front | False | host, amount |  |
| s20261021-222851-t11 | add 4 window on the first floor at the front | False | host, direction, amount, missing |  |
| s20261021-222851-t12 | add 50 windows on the first floor at the front | False | host, amount, missing |  |
| s20261021-222851-t13 | good i am checking that how you respond | False | intent, part, storey, side, host, missing |  |
