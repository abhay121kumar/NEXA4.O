# The frozen modification script through the CLI (20261003-204922)

Script: `qa/tests/prompts/ACCEPTANCE-MODIFICATION-HOME-v1.json` [hash verified: 11983c4a739a...], starting from `ACCEPTANCE-CONVERSATION-HOME-v1.json` [hash verified: 4327a6629d24...].

Each frozen answer is built, the N7 turns are said, then the modification turns, all in one ``nexa converse`` process (a change reaches the home as a difference; "take that back" undoes it through the world's own log). The two negative controls each run in a fresh process. No model, no Studio.

| answer | what | pass | detail |
|---|---|---|---|
| run1-20261001-0054 | the home and the N7 turns were built | yes | 151 pieces after the N7 turns |
| run1-20261001-0054 | 'Make the first floor 50 cm taller.' | yes | applied=True; The First Floor is now 3.5 m tall (it was 3 m). This changed the First Floor (1 piece), the Walls on the First Floor (16 pieces) and the Roof (1 piece). Nothing else. / names the first floor's walls and the roof: yes; ends 'Nothing else.': yes |
| run1-20261001-0054 | 'take that back' | yes | applied=True; Taken back: "Make the first floor 50 cm taller.". The home is as it was. / hash equals the world before turn 1 / says 'as it was': yes |
| run1-20261001-0054 | 'put that back' | yes | applied=True; Put back: "Make the first floor 50 cm taller.". / hash equals the world after turn 1 |
| run1-20261001-0054 | 'Make the ground floor 50 cm taller.' | yes | applied=True; The Ground Floor is now 3.5 m tall (it was 3 m). This changed the Ground Floor (1 piece), the First Floor (1 piece), the Walls on the Ground Floor and the First Floor (30 pieces), the interior wall, Ground Floor on the Ground Floor (4 pieces), the staircase (1 piece) and the Roof (1 piece). Nothing else. |
| run1-20261001-0054 | 'make the ground floor bigger' | yes | applied=True; The Ground Floor is now 12 m long and 9.6 m wide (it was 10 m long and 8 m wide). The First Floor stays 10 m long and 8 m wide, as NEXA built it. Its height stays 3.5 m. To change it, say: make the Ground Floor taller. This changed the Foundation (1 piece), the Floors on the Ground Floor (1 piece), the kitchen on the Ground Floor (3 pieces), the Walls on the Ground Floor (32 pieces), the door on the Ground Floor (1 piece), the window on the Ground Floor (7 pieces) and the Structural Frame on the Ground Floor (1 piece). Nothing else. |
| run1-20261001-0054 | control 'make the first floor 50 metres taller' | yes | applied=False; hash unchanged; The First Floor cannot be 53 m tall: that is too tall. NEXA builds it between 2 m and 6 m tall. Nothing was changed. Say: make the First Floor 6 m tall. |
| run1-20261001-0054 | control 'take that back' (nothing has been changed yet) | yes | applied=False; hash unchanged; There is nothing to take back. |
| run2-20261001-0113 | the home and the N7 turns were built | yes | 149 pieces after the N7 turns |
| run2-20261001-0113 | 'Make the first floor 50 cm taller.' | yes | applied=True; The First Floor is now 3 m tall (it was 2.5 m). This changed the First Floor (1 piece), the Walls on the First Floor (16 pieces) and the Roof (1 piece). Nothing else. / names the first floor's walls and the roof: yes; ends 'Nothing else.': yes |
| run2-20261001-0113 | 'take that back' | yes | applied=True; Taken back: "Make the first floor 50 cm taller.". The home is as it was. / hash equals the world before turn 1 / says 'as it was': yes |
| run2-20261001-0113 | 'put that back' | yes | applied=True; Put back: "Make the first floor 50 cm taller.". / hash equals the world after turn 1 |
| run2-20261001-0113 | 'Make the ground floor 50 cm taller.' | yes | applied=True; The Ground Floor is now 3 m tall (it was 2.5 m). This changed the Ground Floor (1 piece), the First Floor (1 piece), the Walls on the Ground Floor and the First Floor (30 pieces), the interior wall, Ground Floor on the Ground Floor (4 pieces), the staircase (1 piece), the Roof (1 piece) and the chimney (1 piece). Nothing else. |
| run2-20261001-0113 | 'make the ground floor bigger' | yes | applied=True; The Ground Floor is now 9.6 m long and 7.2 m wide (it was 8 m long and 6 m wide). The First Floor stays 8 m long and 6 m wide, as NEXA built it. Its height stays 3 m. To change it, say: make the Ground Floor taller. This changed the Foundation (1 piece), the Floors on the Ground Floor (1 piece), the kitchen on the Ground Floor (3 pieces), the Walls on the Ground Floor (34 pieces), the door on the Ground Floor (1 piece), the window on the Ground Floor (8 pieces) and the Structural Frame on the Ground Floor (1 piece). Nothing else. |
| run2-20261001-0113 | control 'make the first floor 50 metres taller' | NO | no record |
| run2-20261001-0113 | control 'take that back' (nothing has been changed yet) | yes | applied=False; hash unchanged; There is nothing to take back. |
| run3-20261001-0134 | the conversation ran | NO | no record (the process failed or timed out) |
| owner-20260930-2328 | the home and the N7 turns were built | yes | 149 pieces after the N7 turns |
| owner-20260930-2328 | 'Make the first floor 50 cm taller.' | yes | applied=True; The First Floor is now 3.5 m tall (it was 3 m). This changed the First Floor (1 piece), the Walls on the First Floor (16 pieces), the Roof (1 piece) and the chimney (1 piece). Nothing else. / names the first floor's walls and the roof: yes; ends 'Nothing else.': yes |
| owner-20260930-2328 | 'take that back' | yes | applied=True; Taken back: "Make the first floor 50 cm taller.". The home is as it was. / hash equals the world before turn 1 / says 'as it was': yes |
| owner-20260930-2328 | 'put that back' | yes | applied=True; Put back: "Make the first floor 50 cm taller.". / hash equals the world after turn 1 |
| owner-20260930-2328 | 'Make the ground floor 50 cm taller.' | yes | applied=True; The Ground Floor is now 3.5 m tall (it was 3 m). This changed the Ground Floor (1 piece), the First Floor (1 piece), the Walls on the Ground Floor and the First Floor (30 pieces), the interior wall, Ground Floor on the Ground Floor (4 pieces), the staircase (1 piece), the Roof (1 piece) and the chimney (1 piece). Nothing else. |
| owner-20260930-2328 | 'make the ground floor bigger' | yes | applied=True; The Ground Floor is now 9.6 m long and 7.2 m wide (it was 8 m long and 6 m wide). The First Floor stays 8 m long and 6 m wide, as NEXA built it. Its height stays 3.5 m. To change it, say: make the Ground Floor taller. This changed the Foundation (1 piece), the Floors on the Ground Floor (1 piece), the kitchen on the Ground Floor (3 pieces), the Walls on the Ground Floor (34 pieces), the door on the Ground Floor (1 piece), the window on the Ground Floor (8 pieces) and the Structural Frame on the Ground Floor (1 piece). Nothing else. |
| owner-20260930-2328 | control 'make the first floor 50 metres taller' | NO | no record |
| owner-20260930-2328 | control 'take that back' (nothing has been changed yet) | yes | applied=False; hash unchanged; There is nothing to take back. |
| live1-20261002-0407 | the conversation ran | NO | no record (the process failed or timed out) |
| live2-20261002-0525 | the conversation ran | NO | no record (the process failed or timed out) |

Passed: 22 of 27.
