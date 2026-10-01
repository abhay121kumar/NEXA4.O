# run2-20261001-0113

- run log: `logs/runs/20261001-011357/nexa-run.txt`; app log: `third_party/ai_agent_debugging/logs/app/live-verify-20261001-011337.log`
- prompt byte-identical to the frozen v2 prompt: yes
- protocol: v4-split-b3; model: qwen2.5-7b-instruct-q4_k_m.gguf fnv1a64:a3392d785f213867
- knowledge: NexaKnowledge: loaded D:\personal project\NEXA-4\nexa4d\backend\assets\knowledge\dwelling-candidates-20260913 (shipped; bot-0.3.2@1+wikidata-wikidata-probe-20260912@1, 84 claims from 2 source(s))
- candidates offered: 24 from bot-0.3.2@1+wikidata-wikidata-probe-20260912@1
- seconds to outline 68.8590472, total 563.1596631, tokens 1391
- understanding.json sha256 `e3b27c5c5756cf26c69104d8a6813a3f57a8ee288b93763008b824a8cb2b4bb0`

## Frozen evaluator (unchanged), on the understanding as saved

```
  PASS  subject_names_the_requested_thing                          subject 'Two-Storey Family Home' vs head 'home'
  PASS  essential_parts_present                                    all 8 present
  PASS  distinct_ground_and_first                                  ground floor -> ground_floor, first floor -> first_floor
  PASS  no_system_is_listed_as_a_part                              none
  FAIL  relation_first_above_ground                                present but inverted
  PASS  relation_door_opens_through_wall                           present
  PASS  relation_window_opens_through_wall                         present
  PASS  load_path_first_reaches_foundation                         supports chain from first_floor visits ['first_floor', 'floors_2', 'structural_frame_2']; footing ['foundation_2']
  FAIL  connects_staircase_ground_first                            staircase between ['ground_floor', 'first_floor']
  PASS  some_part_is_mounted_on_another                            parented: ['floors_2', 'door', 'window']
  PASS  unsupported_construction_stays_unsupported                 model-authored operations: []; untyped requirement ids: []; selection left unsupported: []; declared: []
  PASS  every_pass_landed                                          completed: ['dimensions', 'hierarchy', 'outline', 'relationships', 'systems']; needed: ['hierarchy', 'outline', 'relationships']
  PASS  semantic_dimensions_pass_without_degradation               all 7 PASS; informational: external_knowledge_coverage=NOT_CHECKED, physical_system_completeness=FAIL, capability_coverage=PASS
  FAIL  outline_within_target                                      69 s against 30 s
11/14 criteria pass for 'home'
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
systems                                                         200     16.1
outline                                                         200     52.7
hierarchy                                                       200     41.3
repair: Asking again for parents: 11 problems (attempt 1 of 2)  200     46.1
repair: Asking again for parents: 1 problem (attempt 2 of 2)    200     31.9
relationships                                                   200     66.6
repair: Asking again for relationships: 1 problem (attempt 1 of 2)  200     25.5
sizes (B3a)                                                     200    143.8
materials (B3b)                                                 200    139.1
model time, all calls                                                  563.1
```
