# N7 acceptance, live: 20261002-051013

Script: `qa/tests/prompts/ACCEPTANCE-CONVERSATION-HOME-v1.json` - DRAFT written 2026-10-02 by the AI agent for the owner's approval. Not frozen: once the owner approves it, it is frozen, and its SHA256 is written to ACCEPTANCE-CONVERSATION-HOME-v1.json.sha256 beside it. Until then, every result run on it says 'on the draft script'.

Prompt (frozen): Create a small two-storey family home with a ground floor and a first floor.

Turns: add four windows in the walls | put a chimney on the roof | add a kitchen on the ground floor

## Run 1

- frozen evaluator on the model's own answer (step 0): 11/14 criteria pass for 'home'
- conversation pictures: 4 (`run1/conversation-<k>.png`; read each one)
- step 0: refused: Construction is incomplete. staircase joining the storeys (the circulation part is not said to connect two stor
- step 1: refused: Construction is incomplete. staircase joining the storeys (the circulation part is not said to connect two stor
- step 2: refused: Construction is incomplete. staircase joining the storeys (the circulation part is not said to connect two stor
- step 3: refused: Construction is incomplete. staircase joining the storeys (the circulation part is not said to connect two stor
- said 1: Added 4 windows in the Walls. There are now 5 windows. The thing will be planned again from this. Still a coarse concept, not built; the card lists what is open
- said 2: Added a chimney on the Roof. The thing will be planned again from this. Still a coarse concept, not built; the card lists what is open.
- said 3: Added a kitchen on the Ground Floor. The thing will be planned again from this. Still a coarse concept, not built; the card lists what is open.

## Run 2

- frozen evaluator on the model's own answer (step 0): 13/14 criteria pass for 'home'
- conversation pictures: 4 (`run2/conversation-<k>.png`; read each one)
- step 0: admitted, 41 entities in the world
- step 1: admitted, 61 entities in the world
- step 2: admitted, 62 entities in the world
- step 3: admitted, 69 entities in the world
- said 1: Added 4 windows in the Walls. There are now 5 windows. The thing will be planned again from this. 
- said 2: Added a chimney on the Roof. The thing will be planned again from this. 
- said 3: Added a kitchen on the Ground Floor. The thing will be planned again from this. 

## Run 3

- frozen evaluator on the model's own answer (step 0): 13/14 criteria pass for 'home'
- conversation pictures: 4 (`run3/conversation-<k>.png`; read each one)
- step 0: admitted, 41 entities in the world
- step 1: admitted, 61 entities in the world
- step 2: admitted, 62 entities in the world
- step 3: admitted, 69 entities in the world
- said 1: Added 4 windows in the Walls. There are now 5 windows. The thing will be planned again from this. 
- said 2: Added a chimney on the Roof. The thing will be planned again from this. 
- said 3: Added a kitchen on the Ground Floor. The thing will be planned again from this. 

Judged by a person reading every picture: see the N7 record. This file only lists what the log and the evaluator say.
