# The owner's 13:04 sentences on the final code, second pass of round 4 (2026-10-02)

The real NexaStudio, no model, on the frozen answer `qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json`,
saying the owner's own sentences of the 13:04 run in their order (`third_party/ai_agent_debugging/harness/verify-app-construction.ps1
-Conversation`, run by `third_party/ai_agent_debugging/harness/pictures-owner1304.ps1`). `small-step<k>.png` is the
owner's real layout, 1200x572; `large-step<k>.png` was asked for at 1920x1080 and the window came out 1840x980, as it did
in round 4 (whose README calls those pictures 1920x1080). Step 0 is the home before the first sentence. Chain on this code:
`logs/build/friday-chain-20261002-163909.md` (native 52 of 52, dependencies 141 files 0 violations, Studio 27 of 27).

What these pictures show that the round-4 pictures did not (record section 4c, items 12 to 16): no white dots on the
pitched roof and no teeth along its edge (steps 0 to 5); after "make the chimney bigger" the chimney is still selected
and its card shows 0.72 m by 0.72 m by 1.8 m (step 14); no Timeline button for a home that does not move; the window's
card whole at 1200x572, "Make it bigger" included (step 11); with a card open, the home between the conversation and the
card, not behind them (steps 11, 13, 14).

| step | the owner said | NEXA answered (from the run's log) |
|---|---|---|
| 0 | (the frozen answer, built) | Your Two-Storey Family Home is built as a rough first version ... 10 parts, 92 pieces you can select and change. NEXA chose 8 windows, one on each side of each floor. |
| 1 | make the wall biger | (refused) I do not know the word "biger". Did you mean "bigger"? Say: make the wall bigger |
| 2 | make the walls bigger | The Walls are now 12 m long and 9.6 m wide (they were 10 m long and 8 m wide). Their height comes from the floors, so it stays 6 m. To change it, say: make the Ground Floor taller. Built again: 96 pieces you can select and change. |
| 3 | add four windows in the walls | Added 4 windows in the Walls. There are now 12 windows. Built again: 112 pieces you can select and change. |
| 4 | put a chimney on the roof | Added a chimney on the Roof. Built again: 113 pieces you can select and change. |
| 5 | add a kitchen on the ground floor | Added a kitchen on the Ground Floor. Built again: 120 pieces you can select and change. |
| 6 | make the roop flat | (refused) This home has no part called 'roop'. Did you mean the Roof? Say: make the Roof flat |
| 7 | make the Roof flat | The Roof is now flat. Built again: 87 pieces you can select and change. |
| 8 | Increase the height of the ground floor by 0.5 m. | The Ground Floor is now 3.5 m tall (it was 3 m). Built again: 87 pieces you can select and change. |
| 9 | Make the ground-floor walls bigger. | The Walls are now 14.4 m long and 11.52 m wide (they were 12 m long and 9.6 m wide). Their height comes from the floors, so it stays 6.5 m. To change it, say: make the Ground Floor taller. 'ground floor' says where. NEXA cannot yet change the Walls there only, so the whole Walls change. Built again: 87 pieces you can select and change. |
| 10 | add 2 window in first floor in back side of home | Added 2 windows in the Walls. There are now 14 windows. NEXA cannot yet place them exactly 'in back side of home' or choose the floor, so they go where there is space in the Walls. Built again: 95 pieces you can select and change. |
| 11 | there are six windows? | No: there are 14 windows, in the Walls. To have six, say: there are six windows |
| 12 | good nexa | Thank you. Tell me what to change next, or click any part. |
| 13 | chimney | The chimney is a solid part, on the Roof. Built 0.6 m long, 0.6 m wide and 1.5 m tall (NEXA's guess; no size was said). You can say, for example: make the chimney taller. |
| 14 | make the chimney bigger | The chimney is now 0.72 m long, 0.72 m wide and 1.8 m tall (NEXA had built it 0.6 m long, 0.6 m wide and 1.5 m tall). Built again: 95 pieces you can select and change. (log: "NexaSelect: kept through the rebuild: chimney -> chimney") |

"(refused)" marks a reply drawn in the refusal colour; its "Say: ..." button is in the picture of that step. The piece
counts are higher than in round 4 while the roof is pitched (92 where it was 76): the gable's slats are lower, so there
are more of them, and four boards close them under the slopes. With the flat roof (steps 7 to 14) the counts are as in
round 4.

The first 1200x572 run of this pass came out 1120x560, as every 1200x572 run did that followed a 1920x1080 one; the
runner now takes a short warm-up run at 1200x572 first and does not use its pictures.
