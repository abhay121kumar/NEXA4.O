# The frozen modification script through the CLI (20261003-200032)

Script: `qa/tests/prompts/ACCEPTANCE-MODIFICATION-HOME-v1.json` [hash verified: 11983c4a739a...], starting from `ACCEPTANCE-CONVERSATION-HOME-v1.json` [hash verified: 4327a6629d24...].

Each frozen answer is built, the N7 turns are said, then the modification turns, all in one ``nexa converse`` process (a change reaches the home as a difference; "take that back" undoes it through the world's own log). The two negative controls each run in a fresh process. No model, no Studio.

| answer | what | pass | detail |
|---|---|---|---|
| run1-20261001-0054 | the conversation ran | NO | no record (the process failed or timed out) |
| run2-20261001-0113 | the conversation ran | NO | no record (the process failed or timed out) |
| run3-20261001-0134 | the conversation ran | NO | no record (the process failed or timed out) |
| owner-20260930-2328 | the conversation ran | NO | no record (the process failed or timed out) |
| live1-20261002-0407 | the home and the N7 turns were built | yes | 95 pieces after the N7 turns |
| live1-20261002-0407 | 'Make the first floor 50 cm taller.' | yes | applied=True; The First Floor is now 3.5 m tall (it was 3 m). This changes 19 pieces (First Floor, south wall, First Floor, segment 1 of the south wall, head 1 of the south wall, segment 2 of the south wall and 14 more); 76 pieces stay as they are. / the impact words ('names the first-floor walls and the roof, and ends: Nothing else.') are step 4, not judged yet |
| live1-20261002-0407 | 'take that back' | yes | applied=True; Taken back: "Make the first floor 50 cm taller.". The home is as it was. / hash equals the world before turn 1 / says 'as it was': yes |
| live1-20261002-0407 | 'put that back' | yes | applied=True; Put back: "Make the first floor 50 cm taller.". / hash equals the world after turn 1 |
| live1-20261002-0407 | 'Make the ground floor 50 cm taller.' | yes | applied=True; The Ground Floor is now 3.5 m tall (it was 3 m). This changes 31 pieces (Ground Floor, First Floor, south wall, Ground Floor, segment 1 of the south wall, head 1 of the south wall and 26 more); 64 pieces stay as they are. |
| live1-20261002-0407 | 'make the ground floor bigger' | yes | applied=True; The Ground Floor is now 9.6 m long and 7.2 m wide (it was 8 m long and 6 m wide). The First Floor stays 8 m long and 6 m wide, as NEXA built it. Its height stays 3.5 m. To change it, say: make the Ground Floor taller. This changes 29 pieces (Foundation, Structural Frame (Ground Floor), kitchen, south wall, Ground Floor, segment 1 of the south wall and 24 more); 66 pieces stay as they are. |
| live1-20261002-0407 | control 'make the first floor 50 metres taller' | yes | applied=False; hash unchanged; The First Floor cannot be 53 m tall: that is too tall. NEXA builds it between 2 m and 6 m tall. Nothing was changed. Say: make the First Floor 6 m tall. |
| live1-20261002-0407 | control 'take that back' (nothing has been changed yet) | yes | applied=False; hash unchanged; There is nothing to take back. |
| live2-20261002-0525 | the conversation ran | NO | no record (the process failed or timed out) |

Passed: 8 of 13.
