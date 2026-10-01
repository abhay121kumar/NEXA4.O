# run3-20261001-0134

- run log: `logs/runs/20261001-013416/nexa-run.txt`; app log: `third_party/ai_agent_debugging/logs/app/live-verify-20261001-013404.log`
- prompt byte-identical to the frozen v2 prompt: yes
- protocol: v4-split-b3; model: qwen2.5-7b-instruct-q4_k_m.gguf fnv1a64:a3392d785f213867
- knowledge: NexaKnowledge: loaded D:\personal project\NEXA-4\nexa4d\backend\assets\knowledge\dwelling-candidates-20260913 (shipped; bot-0.3.2@1+wikidata-wikidata-probe-20260912@1, 84 claims from 2 source(s))
- candidates offered: 24 from bot-0.3.2@1+wikidata-wikidata-probe-20260912@1
- seconds to outline 66.0927598, total 624.7238959, tokens 1679
- understanding.json sha256 `897b2f3d2289ba94b2abdf6db76cb2f5b6ee08facbbaa7857b8a86df285a62f2`

## Frozen evaluator (unchanged), on the understanding as saved

```
  PASS  subject_names_the_requested_thing                          subject 'Two-Storey Family Home' vs head 'home'
  PASS  essential_parts_present                                    all 8 present
  PASS  distinct_ground_and_first                                  ground floor -> ground_floor, first floor -> first_floor
  PASS  no_system_is_listed_as_a_part                              none
  PASS  relation_first_above_ground                                present
  PASS  relation_door_opens_through_wall                           present
  PASS  relation_window_opens_through_wall                         present
  PASS  load_path_first_reaches_foundation                         supports chain from first_floor visits ['first_floor', 'floors_2', 'structural_frame_2']; footing ['foundation_2']
  FAIL  connects_staircase_ground_first                            staircase between ['ground_floor', 'first_floor']
  PASS  some_part_is_mounted_on_another                            parented: ['floors_2', 'door', 'window']
  PASS  unsupported_construction_stays_unsupported                 model-authored operations: []; untyped requirement ids: []; selection left unsupported: []; declared: []
  PASS  every_pass_landed                                          completed: ['dimensions', 'hierarchy', 'outline', 'relationships', 'systems']; needed: ['hierarchy', 'outline', 'relationships']
  PASS  semantic_dimensions_pass_without_degradation               all 7 PASS; informational: external_knowledge_coverage=NOT_CHECKED, physical_system_completeness=FAIL, capability_coverage=PASS
  FAIL  outline_within_target                                      66 s against 30 s
12/14 criteria pass for 'home'
```

## Provenance of every part

| id | name | provenance | role |
|---|---|---|---|
| foundation_2 | Foundation | model_inferred | structural_element |
| structural_frame_2 | Structural Frame | model_inferred | structural_element |
| roof_2 | Roof | retrieved_reference | structural_element |
| walls_2 | Walls | retrieved_reference | structural_element |
| floors_2 | Floors | retrieved_reference | structural_element |
| ground_floor | Ground Floor | user_stated | level |
| first_floor | First Floor | user_stated | level |
| door | door | retrieved_reference | opening |
| window | window | retrieved_reference | opening |
| staircase | staircase | provider_default | circulation |

Parts that are assumptions of the provider (not understanding): staircase.

## Final admission (what the screen shows)

Refused: Construction is incomplete. staircase joining the storeys (the circulation part is not said to connect two storeys). 1 of 10 parts are connected to nothing: staircase. The current world has been kept.

## Seconds per model call

```
call                                                           http  seconds
systems                                                         200     14.4
outline                                                         200     51.6
hierarchy                                                       200     40.1
repair: Asking again for parents: 11 problems (attempt 1 of 2)  200     45.1
repair: Asking again for parents: 1 problem (attempt 2 of 2)    200     33.4
relationships                                                   200     65.5
sizes (B3a)                                                     200    175.2
repair: The answer was cut off; asking once more with more room  200    101.0
materials (B3b)                                                 200     98.4
model time, all calls                                                  624.7
```
