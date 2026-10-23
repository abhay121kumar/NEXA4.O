# Base model on nexa.change-proposal/v1, split test

Model: `qwen2.5-3b-instruct-q4_k_m.gguf` (sha256 626b4a6678b86442...), runtime ['version: 9964 (22b69b6e9)', 'built with Clang 20.1.8 for Windows x86_64'], temperature 0, seed 1.

28 examples in 611.4 s (load 4.4 s). JSON valid 1.0, schema valid 1.0, **exact 0.0**.

| field | agreement |
|---|---|
| intent | 0.643 |
| part | 0.643 |
| new_part_name | 0.929 |
| count | 0.536 |
| storey | 0.321 |
| side | 0.536 |
| host | 0.071 |
| measure | 0.464 |
| direction | 0.536 |
| amount | 0.179 |
| shape | 0.571 |
| missing | 0.071 |
| said | 0.0 |

Needing a question: 4; the model listed what was missing in 0.0 of them; it guessed instead of asking in 4.

| label provenance | examples | exact | intent |
|---|---|---|---|
| agent_drafted | 23 | 0.0 | 0.652 |
| owner_confirmed_next | 5 | 0.0 | 0.6 |

scored against labels the AI agent drafted (with the owner's rulings where they exist); no label has been reviewed by the owner as a structured proposal, so this is a baseline of the mechanism, not evidence of quality.

| id | request | exact | wrong fields | guessed |
|---|---|---|---|---|
| s20261015-070830-t02 | i said 2 Floors, you make only 1 Floors | False | intent, part, storey, host, amount, missing |  |
| s20261019-185019-t02 | add door in back | False | count, storey, host, amount, missing | storey |
| s20261019-185019-t03 | add a door on the first floor at the front | False | host, measure, direction, amount, shape, missing |  |
| s20261019-185019-t04 | good nexa i love you | False | storey, side, host, amount |  |
| s20261019-185019-t05 | remove 1 window in front of house ground floor | False | host, amount, missing |  |
| s20261019-185019-t06 | remove rood | False | count, storey, side, host, measure, amount, missing |  |
| s20261019-185019-t08 | no i wanted do it, remove the roof i want to see how it look , after t | False | intent, storey, side, host, missing |  |
| s20261019-185019-t09 | make roof flat | False | intent, count, storey, side, host, measure, direction, amount, missing |  |
| s20261019-185019-t11 | take back means what ever previous recent pompt i have given you need  | False | intent, part, count, storey, side, host, measure, direction, amount, shape, missing |  |
| s20261019-214636-t02 | add bathroom | False | part, count, storey, side, host, amount, missing | storey |
| s20261019-214636-t03 | ground flor | False | intent, part, new_part_name, count, host, missing |  |
| s20261019-214636-t04 | ground floor | False | intent, part, new_part_name, count, host |  |
| s20261019-214636-t05 | add a bathroom at ground floor | False | part, host, measure, direction, amount, shape, missing |  |
| s20261019-214636-t06 | make roof flat | False | count, storey, host, measure, amount, missing |  |
| s20261019-214636-t08 | redo | False | part, count, storey, host, amount, missing |  |
| s20261019-214636-t09 | increase roof height by 30meter | False | count, storey, host, shape, missing |  |
| s20261020-071521-t02 | i said two floors but you make 1 floor onyl why? | False | intent, part, storey, host, missing |  |
| s20261021-222851-t02 | make roof flat | False | count, storey, side, host, measure, direction, amount, missing |  |
| s20261021-222851-t04 | add a chimini on the Roof | False | intent, part, storey, side, measure, direction, amount, shape, missing |  |
| s20261021-222851-t05 | add one more chimini on the roof | False | storey, side, measure, direction, amount, shape, missing |  |
| s20261021-222851-t06 | you are saying wrong i said one more means total 2 chiminis but in the | False | intent, storey, side, host, measure, direction, amount, shape, missing |  |
| s20261021-222851-t07 | add door | False | count, storey, side, host, amount, missing | side, storey |
| s20261021-222851-t08 | add door on the first floor at the front | False | count, host, amount, missing |  |
| s20261021-222851-t09 | add two window | False | storey, side, host, measure, direction, amount, shape, missing | side, storey |
| s20261021-222851-t10 | add 2 windows on the first floor at the front | False | host, measure, direction, amount, shape, missing |  |
| s20261021-222851-t11 | add 4 window on the first floor at the front | False | host, measure, direction, amount, shape, missing |  |
| s20261021-222851-t12 | add 50 windows on the first floor at the front | False | host, measure, direction, amount, shape, missing |  |
| s20261021-222851-t13 | good i am checking that how you respond | False | intent, part, storey, side, host, measure, direction, amount, shape, missing |  |
