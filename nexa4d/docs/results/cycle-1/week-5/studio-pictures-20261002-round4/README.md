# The owner's 13:04 sentences on the final code of round 4 (2026-10-02)

The real NexaStudio, no model, on the frozen answer `qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json`,
saying the owner's own sentences of the 13:04 run in their order (`third_party/ai_agent_debugging/harness/verify-app-construction.ps1
-Conversation`). `small-step<k>.png` is the owner's real layout (1200x572: a 1280x720 desktop at 150 %), `large-step<k>.png`
1920x1080; step 0 is the home before the first sentence. Chain on this code: `logs/build/friday-chain-20261002-152737.md`
(native 52 of 52, dependencies 141 files 0 violations, Studio 26 of 26).

| step | the owner said | NEXA answered (from the run's log) |
|---|---|---|
| 1 | make the wall biger | (refused) I do not know the word "biger". Did you mean "bigger"? Say: make the wall bigger |
| 2 | make the walls bigger | The Walls are now 12 m long and 9.6 m wide (they were 10 m long and 8 m wide). Their height comes from the floors, so it stays 6 m. To change it, say: make the Ground Floor taller. Built again: 76 pieces you can select and change. |
| 3 | add four windows in the walls | Added 4 windows in the Walls. There are now 12 windows. Built again: 92 pieces you can select and change. |
| 4 | put a chimney on the roof | Added a chimney on the Roof. Built again: 93 pieces you can select and change. |
| 5 | add a kitchen on the ground floor | Added a kitchen on the Ground Floor. Built again: 100 pieces you can select and change. |
| 6 | make the roop flat | (refused) This home has no part called 'roop'. Did you mean the Roof? Say: make the Roof flat |
| 7 | make the Roof flat | The Roof is now flat. Built again: 87 pieces you can select and change. |
| 8 | Increase the height of the ground floor by 0.5 m. | The Ground Floor is now 3.5 m tall (it was 3 m). Built again: 87 pieces you can select and change. |
| 9 | Make the ground-floor walls bigger. | The Walls are now 14.4 m long and 11.52 m wide (they were 12 m long and 9.6 m wide). Their height comes from the floors, so it stays 6.5 m. To change it, say: make the Ground Floor taller. 'ground floor' says where. NEXA cannot yet change the Walls there only, so the whole Walls change. Built again: 87 pieces you can select and change. |
| 10 | add 2 window in first floor in back side of home | Added 2 windows in the Walls. There are now 14 windows. NEXA cannot yet place them exactly 'in back side of home' or choose the floor, so they go where there is space in the Walls. Built again: 95 pieces you can select and change. |
| 11 | there are six windows? | No: there are 14 windows, in the Walls. To have six, say: there are six windows |
| 12 | good nexa | Thank you. Tell me what to change next, or click any part. |
| 13 | chimney | The chimney is a solid part, on the Roof. Built 0.6 m long, 0.6 m wide and 1.5 m tall (NEXA's guess; no size was said). You can say, for example: make the chimney taller. |
| 14 | make the chimney bigger | The chimney is now 0.72 m long, 0.72 m wide and 1.8 m tall (NEXA had built it 0.6 m long, 0.6 m wide and 1.5 m tall). Built again: 95 pieces you can select and change. |

"(refused)" marks a reply drawn in the refusal colour; its "Say: ..." button is in the picture of that step.
