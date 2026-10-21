# L1 evidence through the CLI (20261019-230733)

## 1. Synthetic examples

```
Synthetic examples: 891 bands from 600 scenarios (seed 2026), provenance solver_synthetic - the planner's own answers, for testing the mechanism only, never evidence -> D:\personal project\NEXA-4\nexa4d\docs\results\learning\l1-20261019-230733\synthetic.jsonl
```

## 2. Training with no person's examples and synthetic not asked for (must be refused)

```
Reviewed examples: 0 from D:\personal project\NEXA-4\nexa4d\docs\results\learning\l1-20261019-230733\no-person-examples.jsonl
Synthetic examples: 891 from D:\personal project\NEXA-4\nexa4d\docs\results\learning\l1-20261019-230733\synthetic.jsonl (not used: give --with-synthetic)
Not trained: there is no labelled example in the training groups (synthetic examples were not asked for)
Manifest: D:\personal project\NEXA-4\nexa4d\docs\results\learning\l1-20261019-230733\refused\layout-manifest.json
```
exit 2

## 3. Training with the synthetic examples (mechanism only)

```
Reviewed examples: 0 from D:\personal project\NEXA-4\nexa4d\docs\results\learning\l1-20261019-230733\no-person-examples.jsonl
Synthetic examples: 891 from D:\personal project\NEXA-4\nexa4d\docs\results\learning\l1-20261019-230733\synthetic.jsonl (used to train: they test the mechanism only)
Counts (provenance -> split -> examples used): {"solver_synthetic":{"test":180,"train":584,"validation":127}}
  train: {"examples":584,"mae_model_m":0.03003041376401017,"mae_planner_m":0.0,"mae_planner_same_m":0.0,"offered":584,"planner_refused":0,"refused":62}
  validation: {"examples":127,"mae_model_m":0.03786138085329342,"mae_planner_m":0.0,"mae_planner_same_m":0.0,"offered":127,"planner_refused":0,"refused":11}
  test_independent: {"examples":0,"mae_model_m":null,"mae_planner_m":null,"mae_planner_same_m":null,"offered":0,"planner_refused":0,"refused":0}
  test_synthetic: {"examples":180,"mae_model_m":0.036872858740471394,"mae_planner_m":0.0,"mae_planner_same_m":0.0,"offered":180,"planner_refused":0,"refused":27}
Model 60b49332312ac4c3, data 746c5899ce23d0a6 -> D:\personal project\NEXA-4\nexa4d\docs\results\learning\l1-20261019-230733\model\layout-model.json
Verdict: mechanism implemented; independent learning evidence pending
RECORD {"data":"746c5899ce23d0a6","model":"60b49332312ac4c3","out":"D:\\personal project\\NEXA-4\\nexa4d\\docs\\results\\learning\\l1-20261019-230733\\model","verdict":"mechanism implemented; independent learning evidence pending"}
```
exit 0

## 4. The person's record on this machine

There is none at D:\personal project\NEXA-4\nexa4d\builds\learning\layout-examples.jsonl - no person has reviewed a layout yet, and no measured plan has been entered. Independent evidence cannot exist until one is.

## 5. A fresh home the model never saw

Rooms added by talking (no model):

```
TURN 0 applied | hash 8197885216820620819 | 128 pieces | Built 128 pieces.
TURN 1 applied | hash 18266856847679825399 | 134 pieces | Added a kitchen on the Ground Floor. This added the kitchen on the Ground Floor (6 pieces). Nothing else.
TURN 2 applied | hash 13365591921387814988 | 140 pieces | Added a living room on the Ground Floor. This added the living room on the Ground Floor (6 pieces). Nothing else.
TURN 3 applied | hash 4935959411035747250 | 147 pieces | Added a bathroom on the Ground Floor. This changed the kitchen on the Ground Floor (5 pieces), and added the kitchen on the Ground Floor (1 piece) and the bathroom on the Ground Floor (6 pieces). Nothing else.
TURN 4 applied | hash 4935959411035747250 | 147 pieces | The kitchen is now 4 m long, as you said. Nothing that is built changed.
TURN 5 applied | hash 7110940594301939255 | 147 pieces | The kitchen is now 3 m wide, as you said. This changed the kitchen on the Ground Floor (5 pieces), the living room on the Ground Floor (5 pieces) and the bathroom on the Ground Floor (2 pieces), added the living room on the Ground Floor (1 piece), and removed the kitchen on the Ground Floor (1 piece). Nothing else.
TURN 6 applied | hash 2555226693104152378 | 166 pieces | Added 3 bedrooms on the First Floor. This added the bedrooms 1 on the First Floor (19 pieces). Nothing else.
TURN 7 applied | hash 2475017909274043214 | 173 pieces | Added a bathroom on the First Floor. This changed the bedrooms 1 on the First Floor (5 pieces), and added the bedrooms 1 on the First Floor (1 piece) and the bathroom on the First Floor on the First Floor (6 pieces). Nothing else.
```

Mode **shadow**:

```
Model 60b49332312ac4c3 (data 746c5899ce23d0a6), mode shadow; the home is admitted
level 0 band 0 (a case the model never saw): inputs [9.5,3.15,1.0,12.0,0.0,0.0,0.0,0.0,0.0,1.0,0.0,0.0,0.0,0.0,0.0,1.0,0.0,0.0,0.0,0.0,0.0]; widths [9.5] m, spread [0.0] m; planner [9.5] m; passes every hard check; not built
level 0 band 1 (a case the model never saw): inputs [9.5,3.15,2.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,1.0,1.0,0.0,0.0,0.0,0.0]; widths [4.739001369609384,4.760998630390616] m, spread [0.061404754430743225,0.061404754430743815] m; planner [4.75,4.75] m; passes every hard check; not built
level 1 band 0 (a case the model never saw): inputs [9.5,3.15,2.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,1.0,1.0,0.0,0.0,0.0,0.0]; widths [4.739001369609384,4.760998630390616] m, spread [0.061404754430743225,0.061404754430743815] m; planner [4.75,4.75] m; passes every hard check; not built
level 1 band 1 (a case the model never saw): inputs [9.5,3.15,2.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,1.0,1.0,0.0,0.0,0.0,0.0]; widths [4.739001369609384,4.760998630390616] m, spread [0.061404754430743225,0.061404754430743815] m; planner [4.75,4.75] m; passes every hard check; not built
Saved and read back, the same plan and the same proposals: yes
4 of 4 band(s) are cases the model never saw
```
exit 0

Mode **use**:

```
Model 60b49332312ac4c3 (data 746c5899ce23d0a6), mode use; the home is admitted
level 0 band 0 (a case the model never saw): inputs [9.5,3.15,1.0,12.0,0.0,0.0,0.0,0.0,0.0,1.0,0.0,0.0,0.0,0.0,0.0,1.0,0.0,0.0,0.0,0.0,0.0]; widths [9.5] m, spread [0.0] m; planner [9.5] m; passes every hard check; built
level 0 band 1 (a case the model never saw): inputs [9.5,3.15,2.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,1.0,1.0,0.0,0.0,0.0,0.0]; widths [4.739001369609384,4.760998630390616] m, spread [0.061404754430743225,0.061404754430743815] m; planner [4.75,4.75] m; passes every hard check; built
level 1 band 0 (a case the model never saw): inputs [9.5,3.15,2.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,1.0,1.0,0.0,0.0,0.0,0.0]; widths [4.739001369609384,4.760998630390616] m, spread [0.061404754430743225,0.061404754430743815] m; planner [4.75,4.75] m; passes every hard check; built
level 1 band 1 (a case the model never saw): inputs [9.5,3.15,2.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,1.0,1.0,0.0,0.0,0.0,0.0]; widths [4.739001369609384,4.760998630390616] m, spread [0.061404754430743225,0.061404754430743815] m; planner [4.75,4.75] m; passes every hard check; built
Saved and read back, the same plan and the same proposals: yes
4 of 4 band(s) are cases the model never saw
```
exit 0

## 6. Capture (scratch record, deleted after the check)

```
Level 0 band 0: accepted (1 spaces)
Level 0 band 1: accepted (2 spaces)
Level 1 band 0: accepted (2 spaces)
Level 1 band 1: accepted (2 spaces)
4 example(s) recorded as owner_confirmed in D:\personal project\NEXA-4\nexa4d\third_party\ai_agent_debugging\scratch\l1\capture-check-20261019-230733.jsonl (group home-6dc7fbcd71ca02c1)
```
lines written: 4; deleted: True

## Checks

- capture_writes_one_line_per_band : yes
- fresh_shadow : yes
- fresh_use : yes
- predict_shadow : yes
- predict_use : yes
- refused_without_evidence : yes
- trained_on_synthetic : yes
- verdict_says_pending : yes

All checks: yes.
