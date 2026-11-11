add_executable(foundation_tests foundation_tests.cpp)
target_link_libraries(foundation_tests PRIVATE nexa_foundation)
add_test(NAME unit_foundation COMMAND foundation_tests ${CMAKE_BINARY_DIR}/results/unit-foundation.json)

add_executable(world_tests world_tests.cpp)
target_link_libraries(world_tests PRIVATE nexa_world nexa_behaviour nexa_constraints)
add_test(NAME unit_world COMMAND world_tests ${CMAKE_BINARY_DIR}/results/unit-world.json)

add_executable(transactions_tests transactions_tests.cpp)
target_link_libraries(transactions_tests PRIVATE nexa_transactions nexa_constraints)
add_test(NAME unit_transactions COMMAND transactions_tests ${CMAKE_BINARY_DIR}/results/unit-transactions.json)

find_package(Threads REQUIRED)
add_executable(runtime_tests runtime_tests.cpp)
target_link_libraries(runtime_tests PRIVATE nexa_runtime nexa_behaviour Threads::Threads)
add_test(NAME unit_runtime COMMAND runtime_tests ${CMAKE_BINARY_DIR}/results/unit-runtime.json ${CMAKE_BINARY_DIR}/scratch/runtime ${CMAKE_SOURCE_DIR}/backend/assets/fixtures/v1)
set_tests_properties(unit_runtime PROPERTIES FIXTURES_REQUIRED v1fixtures TIMEOUT 300)

add_executable(intent_tests intent_tests.cpp)
target_link_libraries(intent_tests PRIVATE nexa_intent)
add_test(NAME unit_intent COMMAND intent_tests ${CMAKE_BINARY_DIR}/results/unit-intent.json)

add_executable(planning_tests planning_tests.cpp)
target_link_libraries(planning_tests PRIVATE nexa_planning)
add_test(NAME unit_planning COMMAND planning_tests ${CMAKE_BINARY_DIR}/results/unit-planning.json)

file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/results)

add_executable(creation_tests creation_tests.cpp)
target_link_libraries(creation_tests PRIVATE nexa_creation)
add_test(NAME unit_creation COMMAND creation_tests ${CMAKE_BINARY_DIR}/results/unit-creation.json)

add_executable(primitive_concept_tests primitive_concept_tests.cpp)
target_link_libraries(primitive_concept_tests PRIVATE nexa_application nexa_creation nexa_knowledge)
add_test(NAME unit_primitive_concept COMMAND primitive_concept_tests ${CMAKE_BINARY_DIR}/results/unit-primitive-concept.json)

# checkpoint N4: grounded knowledge - claim contract, local store, retrieval, applicability, conflicts, evidence; and the
# separation of runtime knowledge from frozen evaluation truth
add_executable(knowledge_pack_tests knowledge_pack_tests.cpp)
target_link_libraries(knowledge_pack_tests PRIVATE nexa_application nexa_creation nexa_knowledge)
add_test(NAME unit_knowledge_pack COMMAND knowledge_pack_tests ${CMAKE_BINARY_DIR}/results/unit-knowledge-pack.json ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/knowledge/wikidata-probe-20260912 ${CMAKE_BINARY_DIR}/scratch/knowledge ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/knowledge/bot-0.3.2 ${CMAKE_SOURCE_DIR}/backend/assets/knowledge/dwelling-candidates-20260913)

# representation repair: a system a model names may be a physical aggregate, and the answer's shape says whether the
# thing itself is present. Fixtures are the three real 7B runs of the frozen home from N7.
add_executable(materialization_tests materialization_tests.cpp)
target_link_libraries(materialization_tests PRIVATE nexa_knowledge)
add_test(NAME unit_materialization COMMAND materialization_tests ${CMAKE_BINARY_DIR}/results/unit-materialization.json ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/understanding)

# N7R.1: relation semantics - one canonical vocabulary, direction documented once, inverse words normalised, one-way
# contradictions rejected as a pair. Fixtures are raw B2 answers copied unaltered from the evidence folders.
add_executable(relations_tests relations_tests.cpp)
target_link_libraries(relations_tests PRIVATE nexa_knowledge)
add_test(NAME unit_relations COMMAND relations_tests ${CMAKE_BINARY_DIR}/results/unit-relations.json ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/relations)

# N7K: qualify and control retrieval - inheritance noise refused by the source's own taxonomy, duplicates and
# specialisations dropped, a relevance score, a cap per slot, and a reason for every omission. Fixture: the shipped pack.
add_executable(candidate_qualification_tests candidate_qualification_tests.cpp)
target_link_libraries(candidate_qualification_tests PRIVATE nexa_knowledge)
add_test(NAME unit_candidate_qualification COMMAND candidate_qualification_tests ${CMAKE_BINARY_DIR}/results/unit-candidate-qualification.json ${CMAKE_SOURCE_DIR}/backend/assets/knowledge/dwelling-candidates-20260913)

# N7R.3: no frozen home expectation and no equivalent answer phrase in anything the model is told. Mechanical scan.
add_test(NAME unit_prompt_leakage COMMAND python ${CMAKE_SOURCE_DIR}/machine-learning/tools/scan-prompt-leakage.py --report ${CMAKE_BINARY_DIR}/results/unit-prompt-leakage.json)

# N7R.2: bounded relation completion - one bounded question per open relation slot, ids as enums from the accepted graph,
# unknown allowed, one repair at most, provenance on every accepted relation. Fixtures are the diagnostic's real answer.
add_executable(relation_completion_tests relation_completion_tests.cpp)
target_link_libraries(relation_completion_tests PRIVATE nexa_application nexa_knowledge)
add_test(NAME unit_relation_completion COMMAND relation_completion_tests ${CMAKE_BINARY_DIR}/results/unit-relation-completion.json ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/relations)

# N7A.4: grounded semantic completion - a capability's declared needs filled by the strongest evidence, with a
# provider default marked as NEXA's assumption and refused by the gate. Fixtures are the three real 7B home runs.
add_executable(completion_tests completion_tests.cpp)
target_link_libraries(completion_tests PRIVATE nexa_application nexa_creation nexa_knowledge)
add_test(NAME unit_completion COMMAND completion_tests ${CMAKE_BINARY_DIR}/results/unit-completion.json ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/understanding ${CMAKE_SOURCE_DIR}/backend/assets/knowledge/dwelling-candidates-20260913)

# checkpoint N7: the construction gate - "built" only when what was understood is complete for the capability's scope
add_executable(construction_gate_tests construction_gate_tests.cpp)
target_link_libraries(construction_gate_tests PRIVATE nexa_application nexa_creation nexa_knowledge)
add_test(NAME unit_construction_gate COMMAND construction_gate_tests ${CMAKE_BINARY_DIR}/results/unit-construction-gate.json ${CMAKE_BINARY_DIR}/scratch/gate ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/knowledge/home-understanding-7b-20260913.json)

# checkpoint N6: the storey constraint solver - hard constraints satisfied or construction refused; trade-offs recorded
add_executable(storey_solver_tests storey_solver_tests.cpp)
target_link_libraries(storey_solver_tests PRIVATE nexa_application nexa_creation nexa_knowledge)
add_test(NAME unit_storey_solver COMMAND storey_solver_tests ${CMAKE_BINARY_DIR}/results/unit-storey-solver.json)

# checkpoint N5: the universal physical system plan represents the home and the engine; invalid graphs are refused
add_executable(physical_system_plan_tests physical_system_plan_tests.cpp)
target_link_libraries(physical_system_plan_tests PRIVATE nexa_application nexa_creation nexa_knowledge)
add_test(NAME unit_physical_system_plan COMMAND physical_system_plan_tests ${CMAKE_BINARY_DIR}/results/unit-physical-system-plan.json)

# checkpoint N3: provenance and generated lineage - every entity has an origin record; pieces name their semantic part
add_executable(origin_tests origin_tests.cpp)
target_link_libraries(origin_tests PRIVATE nexa_application nexa_creation nexa_knowledge nexa_interaction)
add_test(NAME unit_origin COMMAND origin_tests ${CMAKE_BINARY_DIR}/results/unit-origin.json ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/knowledge/home-understanding-7b-20260913.json)

# checkpoint N1: composition and dependency repair - the registry chooses, the application constructs no provider
add_executable(planning_service_tests planning_service_tests.cpp)
target_link_libraries(planning_service_tests PRIVATE nexa_application nexa_creation nexa_knowledge)
add_test(NAME unit_planning_service COMMAND planning_service_tests ${CMAKE_BINARY_DIR}/results/unit-planning-service.json ${CMAKE_SOURCE_DIR}/backend/libs/application)

add_executable(construction_tests construction_tests.cpp)
target_link_libraries(construction_tests PRIVATE nexa_application nexa_creation nexa_knowledge)
add_test(NAME unit_construction COMMAND construction_tests ${CMAKE_BINARY_DIR}/results/unit-construction.json ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/knowledge/home-understanding-7b-20260912.json ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/knowledge/home-understanding-7b-20260913.json)

add_executable(interaction_tests interaction_tests.cpp)
target_link_libraries(interaction_tests PRIVATE nexa_interaction Threads::Threads)
add_test(NAME unit_interaction COMMAND interaction_tests ${CMAKE_BINARY_DIR}/results/unit-interaction.json)
set_tests_properties(unit_interaction PROPERTIES TIMEOUT 300)

add_executable(time_tests time_tests.cpp)
target_link_libraries(time_tests PRIVATE nexa_runtime nexa_behaviour nexa_constraints Threads::Threads)
add_test(NAME unit_time COMMAND time_tests ${CMAKE_BINARY_DIR}/results/unit-time.json)

add_executable(experience_tests experience_tests.cpp)
target_link_libraries(experience_tests PRIVATE nexa_interaction Threads::Threads)
add_test(NAME unit_experience COMMAND experience_tests ${CMAKE_BINARY_DIR}/results/unit-experience.json)

add_executable(session_tests session_tests.cpp)
target_link_libraries(session_tests PRIVATE nexa_runtime nexa_creation Threads::Threads)
add_test(NAME unit_session COMMAND session_tests ${CMAKE_BINARY_DIR}/results/unit-session.json ${CMAKE_BINARY_DIR}/scratch/session)
set_tests_properties(unit_session PROPERTIES TIMEOUT 300)

add_executable(interpreter_tests interpreter_tests.cpp)
target_link_libraries(interpreter_tests PRIVATE nexa_intent)
add_test(NAME unit_interpreter COMMAND interpreter_tests ${CMAKE_BINARY_DIR}/results/unit-interpreter.json)

add_executable(templates_tests templates_tests.cpp)
target_link_libraries(templates_tests PRIVATE nexa_creation nexa_behaviour)
add_test(NAME unit_templates COMMAND templates_tests ${CMAKE_BINARY_DIR}/results/unit-templates.json)

add_executable(conversation_tests conversation_tests.cpp)
target_link_libraries(conversation_tests PRIVATE nexa_interaction nexa_creation Threads::Threads)
add_test(NAME unit_conversation COMMAND conversation_tests ${CMAKE_BINARY_DIR}/results/unit-conversation.json)

add_executable(knowledge_tests knowledge_tests.cpp)
target_link_libraries(knowledge_tests PRIVATE nexa_knowledge)
add_test(NAME unit_knowledge COMMAND knowledge_tests ${CMAKE_BINARY_DIR}/results/unit-knowledge.json ${CMAKE_SOURCE_DIR}/backend/schemas/intent ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/knowledge/test-source.json)

add_executable(application_tests application_tests.cpp)
add_executable(request_bridge_tests request_bridge_tests.cpp)
target_link_libraries(request_bridge_tests PRIVATE nexa_application)
add_test(NAME unit_request_bridge COMMAND request_bridge_tests ${CMAKE_BINARY_DIR}/results/unit-request-bridge.json)

add_executable(cancellation_tests cancellation_tests.cpp)
target_link_libraries(cancellation_tests PRIVATE nexa_application)
add_test(NAME unit_cancellation COMMAND cancellation_tests ${CMAKE_BINARY_DIR}/results/unit-cancellation.json)

add_executable(realisation_tests realisation_tests.cpp)
target_link_libraries(realisation_tests PRIVATE nexa_application nexa_creation nexa_world nexa_transactions)
add_test(NAME unit_realisation COMMAND realisation_tests ${CMAKE_BINARY_DIR}/results/unit-realisation.json ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/relations/7b-two-storey-no-levels-20260920.json)

add_executable(world_geometry_tests world_geometry_tests.cpp)
target_link_libraries(world_geometry_tests PRIVATE nexa_creation nexa_world nexa_transactions)
add_test(NAME unit_world_geometry COMMAND world_geometry_tests ${CMAKE_BINARY_DIR}/results/unit-world-geometry.json)

# the debug log format (2026-09-27): the company's line format, banners, per-run file, threads
add_executable(logger_tests logger_tests.cpp)
target_link_libraries(logger_tests PRIVATE nexa_foundation)
find_package(Threads REQUIRED)
target_link_libraries(logger_tests PRIVATE Threads::Threads)
add_test(NAME unit_logger COMMAND logger_tests ${CMAKE_BINARY_DIR}/results/unit-logger.json ${CMAKE_BINARY_DIR}/scratch/logger)

# a person's sentence states how understood parts relate, on the four frozen Week-0 answers (2026-10-01, cell C1-W2-BE)
add_executable(relation_amendment_tests relation_amendment_tests.cpp)
target_link_libraries(relation_amendment_tests PRIVATE nexa_application nexa_creation nexa_world nexa_transactions)
add_test(NAME unit_relation_amendment COMMAND relation_amendment_tests ${CMAKE_BINARY_DIR}/results/unit-relation-amendment.json ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/baseline-v4-20261001 ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/live-variants-20261001 ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/live-variants-20261002)

# N8 step 1 (2026-10-03, cells C2-S1-BE, C2-S1-QA): a change reaches the world as a plan difference; the kill test
add_executable(learning_tests learning_tests.cpp)
target_link_libraries(learning_tests PRIVATE nexa_learning)
add_test(NAME unit_learning COMMAND learning_tests ${CMAKE_BINARY_DIR}/results/unit-learning.json ${CMAKE_BINARY_DIR}/scratch)

add_executable(asking_tests asking_tests.cpp)
target_link_libraries(asking_tests PRIVATE nexa_application nexa_creation)
add_test(NAME unit_asking COMMAND asking_tests ${CMAKE_BINARY_DIR}/results/unit-asking.json ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/baseline-v4-20261001)

add_executable(layout_learning_tests layout_learning_tests.cpp)
target_link_libraries(layout_learning_tests PRIVATE nexa_application nexa_creation)
add_test(NAME unit_layout_learning COMMAND layout_learning_tests ${CMAKE_BINARY_DIR}/results/unit-layout-learning.json ${CMAKE_BINARY_DIR}/scratch)

add_executable(derivation_tests derivation_tests.cpp)
target_link_libraries(derivation_tests PRIVATE nexa_application nexa_creation)
add_test(NAME unit_derivation COMMAND derivation_tests ${CMAKE_BINARY_DIR}/results/unit-derivation.json ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/owner-20261020-two-floors/understanding.json)

add_executable(removal_tests removal_tests.cpp)
target_link_libraries(removal_tests PRIVATE nexa_application nexa_creation)
add_test(NAME unit_removal COMMAND removal_tests ${CMAKE_BINARY_DIR}/results/unit-removal.json ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/baseline-v4-20261001)

add_executable(change_fit_tests change_fit_tests.cpp)
target_link_libraries(change_fit_tests PRIVATE nexa_application nexa_creation nexa_revision nexa_world nexa_transactions)
add_test(NAME unit_change_fit COMMAND change_fit_tests ${CMAKE_BINARY_DIR}/results/unit-change-fit.json ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/owner-20261021-chimney-windows)

# 2026-10-22: what NEXA assumed, said after it builds (owner's process: assume, build, say why, change any of it)
add_executable(assumptions_account_tests assumptions_account_tests.cpp)
target_link_libraries(assumptions_account_tests PRIVATE nexa_application nexa_creation nexa_revision nexa_world nexa_transactions)
add_test(NAME unit_assumptions_account COMMAND assumptions_account_tests ${CMAKE_BINARY_DIR}/results/unit-assumptions-account.json
         ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/owner-20261021-chimney-windows ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/understanding/stool-four-legs-fixture.json)

# 2026-10-22: the owner's run of 12:46 - what the answer left open and the builder's design settles is NEXA's stated
# assumption, never a question first (the frozen run "make ground floor house")
add_executable(open_design_tests open_design_tests.cpp)
target_link_libraries(open_design_tests PRIVATE nexa_application nexa_creation)
add_test(NAME unit_open_design COMMAND open_design_tests ${CMAKE_BINARY_DIR}/results/unit-open-design.json
         ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/owner-20261022-ground-floor-house)

# 2026-10-23: the owner's run of 00:11 - "make roof flat" left what lies on the roof sloped; whatever is laid on or under
# the roof follows the roof as built (the frozen run "make 2 floor house")
add_executable(roof_shape_tests roof_shape_tests.cpp)
target_link_libraries(roof_shape_tests PRIVATE nexa_application nexa_creation nexa_world nexa_transactions)
add_test(NAME unit_roof_shape COMMAND roof_shape_tests ${CMAKE_BINARY_DIR}/results/unit-roof-shape.json
         ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/owner-20261023-two-floor-house)

# 2026-11-05: a brief's style word ("modern") read through the vocabulary and the definitions, carried to the plan, and
# built as the style catalogue says (a flat roof); a brief with no style builds as usual (the control)
add_executable(bill_of_materials_tests bill_of_materials_tests.cpp)
target_link_libraries(bill_of_materials_tests PRIVATE nexa_application nexa_creation nexa_revision nexa_world nexa_transactions)
add_test(NAME unit_bill_of_materials COMMAND bill_of_materials_tests ${CMAKE_BINARY_DIR}/results/unit-bill-of-materials.json
         ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/owner-20261023-two-floor-house)

add_executable(style_tests style_tests.cpp)
target_link_libraries(style_tests PRIVATE nexa_application nexa_creation nexa_world nexa_transactions)
add_test(NAME unit_style COMMAND style_tests ${CMAKE_BINARY_DIR}/results/unit-style.json
         ${CMAKE_SOURCE_DIR}/backend/assets/knowledge/vocabulary ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/owner-20261023-two-floor-house)

# 2026-10-23: the owner's learning plan, steps A1 to A6 (docs/roadmap/NEXA-LEARNING-AGENT-STEPS-A1-A6-2026-10-23.md) -
# an environment, a planner, learning from experience, a model of the world learned from experience, planning and
# learning combined (Dyna-Q), and values beyond a table (linear, a network, a Deep Q-Network). Header-only in
# nexa_learning; nothing of the product includes it.
foreach(step environment planner q_learning world_model dyna approximation)
  add_executable(agent_${step}_tests agent_${step}_tests.cpp)
  target_link_libraries(agent_${step}_tests PRIVATE nexa_learning)
  add_test(NAME unit_agent_${step} COMMAND agent_${step}_tests ${CMAKE_BINARY_DIR}/results/unit-agent-${step}.json)
endforeach()

# 2026-10-23: the owner's run of 11:28 - "take bake" refused, a lesson kept as the whole sentence, a part named twice in a
# change's words (docs/baseline/OWNER-RUN-2026-10-23-1128-RECORD.md, D4 to D6)
add_executable(owner_run_1128_tests owner_run_1128_tests.cpp)
target_link_libraries(owner_run_1128_tests PRIVATE nexa_application nexa_creation)
add_test(NAME unit_owner_run_1128 COMMAND owner_run_1128_tests ${CMAKE_BINARY_DIR}/results/unit-owner-run-1128.json
         ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/owner-20261021-chimney-windows)

# 2026-10-23: the owner's run of 14:19 - "nexa create ..." refused, "make ground floor" answered with four questions, "one
# more cimini" added a new part (docs/baseline/OWNER-RUN-2026-10-23-1419-RECORD.md)
add_executable(owner_run_1419_tests owner_run_1419_tests.cpp)
target_link_libraries(owner_run_1419_tests PRIVATE nexa_application nexa_creation)
add_test(NAME unit_owner_run_1419 COMMAND owner_run_1419_tests ${CMAKE_BINARY_DIR}/results/unit-owner-run-1419.json
         ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/owner-20261023-ground-floor ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/owner-20261021-chimney-windows)

# 2026-10-23: the owner's run of 22:55 - a question about three chiminis, "remove the rood" asked, a floor refused, the
# only door taken away unsaid, a complaint answered with a template, the model's unlabelled sizes unsaid
# (docs/baseline/OWNER-RUN-2026-10-23-2255-RECORD.md)
add_executable(owner_run_2255_tests owner_run_2255_tests.cpp)
target_link_libraries(owner_run_2255_tests PRIVATE nexa_application nexa_creation nexa_revision nexa_world nexa_transactions)
add_test(NAME unit_owner_run_2255 COMMAND owner_run_2255_tests ${CMAKE_BINARY_DIR}/results/unit-owner-run-2255.json
         ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/owner-20261023-2255-two-storey ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/owner-20261023-2255-door-taken
         ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/owner-20261023-ground-floor ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/live-variants-20261002/live1-20261002-0407.json)

# 2026-10-24: the owner's run of 17:44 - "create only ...", a part said again after it was taken away, a count of three
# digits, a side or a floor said before the part's name, a room on the roof (docs/baseline/OWNER-RUN-2026-10-24-1744-RECORD.md)
add_executable(owner_run_1744_tests owner_run_1744_tests.cpp)
target_link_libraries(owner_run_1744_tests PRIVATE nexa_application nexa_creation nexa_revision nexa_world nexa_transactions)
add_test(NAME unit_owner_run_1744 COMMAND owner_run_1744_tests ${CMAKE_BINARY_DIR}/results/unit-owner-run-1744.json
         ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/owner-20261024-1744-ground-floor ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/owner-20261023-2255-two-storey)

# 2026-10-22 (plan S4): what stands, held against the regulations NEXA's model read (the frozen requirements pack)
add_executable(sourced_sizes_tests sourced_sizes_tests.cpp)
target_link_libraries(sourced_sizes_tests PRIVATE nexa_application nexa_creation nexa_revision nexa_world nexa_transactions)
add_test(NAME unit_sourced_sizes COMMAND sourced_sizes_tests ${CMAKE_BINARY_DIR}/results/unit-sourced-sizes.json
         ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/owner-20261021-chimney-windows ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/knowledge/requirements-from-documents-v1.json)

add_executable(modification_tests modification_tests.cpp)
target_link_libraries(modification_tests PRIVATE nexa_application nexa_creation nexa_revision nexa_behaviour nexa_world nexa_transactions)
add_test(NAME unit_modification COMMAND modification_tests ${CMAKE_BINARY_DIR}/results/unit-modification.json ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/baseline-v4-20261001)

# N9 step 1 (2026-10-18): the construction schedule of the frozen home, derived from what carries what
add_executable(answer_cache_tests answer_cache_tests.cpp)
target_link_libraries(answer_cache_tests PRIVATE nexa_application)
add_test(NAME unit_answer_cache COMMAND answer_cache_tests ${CMAKE_BINARY_DIR}/results/unit-answer-cache.json ${CMAKE_BINARY_DIR}/scratch)

add_executable(construction_schedule_tests construction_schedule_tests.cpp)
target_link_libraries(construction_schedule_tests PRIVATE nexa_application nexa_creation nexa_behaviour nexa_world nexa_transactions)
add_test(NAME unit_construction_schedule COMMAND construction_schedule_tests ${CMAKE_BINARY_DIR}/results/unit-construction-schedule.json ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/baseline-v4-20261001)

# what NEXA asks when it cannot settle something itself, on a frozen Week-0 answer (2026-10-02, cell C1-W3-BE)
add_executable(open_questions_tests open_questions_tests.cpp)
target_link_libraries(open_questions_tests PRIVATE nexa_application nexa_creation nexa_world nexa_transactions)
add_test(NAME unit_open_questions COMMAND open_questions_tests ${CMAKE_BINARY_DIR}/results/unit-open-questions.json ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/baseline-v4-20261001)

# one rule for which knowledge pack the CLI and the Studio use (2026-09-30, board cell W0-BE)
add_executable(pack_location_tests pack_location_tests.cpp)
target_link_libraries(pack_location_tests PRIVATE nexa_knowledge)
add_test(NAME unit_pack_location COMMAND pack_location_tests ${CMAKE_BINARY_DIR}/results/unit-pack-location.json ${CMAKE_BINARY_DIR}/scratch/pack-location ${CMAKE_SOURCE_DIR})

# the second-category vertical slice (2026-09-25): a stool through the same path as the home, with no stool code on it
add_executable(vertical_slice_tests vertical_slice_tests.cpp)
target_link_libraries(vertical_slice_tests PRIVATE nexa_application nexa_creation nexa_world nexa_transactions)
add_test(NAME unit_vertical_slice COMMAND vertical_slice_tests ${CMAKE_BINARY_DIR}/results/unit-vertical-slice.json ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/understanding/stool-four-legs-fixture.json)

add_executable(level_completion_tests level_completion_tests.cpp)
target_link_libraries(level_completion_tests PRIVATE nexa_application nexa_creation)
add_test(NAME unit_level_completion COMMAND level_completion_tests ${CMAKE_BINARY_DIR}/results/unit-level-completion.json ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/owner-briefs-20261030 ${CMAKE_SOURCE_DIR}/backend/assets/knowledge/vocabulary)

add_executable(protocol_v4_tests protocol_v4_tests.cpp)
target_link_libraries(protocol_v4_tests PRIVATE nexa_knowledge)
add_test(NAME unit_protocol_v4 COMMAND protocol_v4_tests ${CMAKE_BINARY_DIR}/results/unit-protocol-v4.json)

add_executable(space_layout_tests space_layout_tests.cpp)
target_link_libraries(space_layout_tests PRIVATE nexa_creation)
add_test(NAME unit_space_layout COMMAND space_layout_tests ${CMAKE_BINARY_DIR}/results/unit-space-layout.json)

# inside the home (2026-10-27): rooms assumed when none are named, fittings by what a room is for, water, drains and
# wiring routed from a source to every fitting, raised as pieces with their layer and their stage
add_executable(service_planner_tests service_planner_tests.cpp)
target_link_libraries(service_planner_tests PRIVATE nexa_application nexa_creation nexa_knowledge)
add_test(NAME unit_service_planner COMMAND service_planner_tests ${CMAKE_BINARY_DIR}/results/unit-service-planner.json)

# the outcome contract (2026-10-28): every reply says Requested / Assumed / Verified / Now, verified on the built world;
# the ledger and the six measures of the first minute
add_executable(outcome_contract_tests outcome_contract_tests.cpp)
target_link_libraries(outcome_contract_tests PRIVATE nexa_application nexa_creation nexa_revision nexa_world nexa_transactions)
add_test(NAME unit_outcome_contract COMMAND outcome_contract_tests ${CMAKE_BINARY_DIR}/results/unit-outcome-contract.json ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/baseline-v4-20261001 ${CMAKE_BINARY_DIR}/scratch/outcomes)

# one active house, every design a proposal first (2026-10-30, the owner's ruling of 20:30, checkpoints B, C and H): the
# approved design apart from any draft; a draft's base version and world, operations, assumptions and checks; stale drafts
add_executable(active_design_tests active_design_tests.cpp)
target_link_libraries(active_design_tests PRIVATE nexa_application nexa_creation nexa_revision nexa_world nexa_transactions)
add_test(NAME unit_active_design COMMAND active_design_tests ${CMAKE_BINARY_DIR}/results/unit-active-design.json ${CMAKE_SOURCE_DIR}/qa/tests/fixtures/baseline-v4-20261001)

# reading any brief (2026-10-29, checkpoint G1 of the plan for a design from any brief): every number with its unit and
# what it is about, from the shipped vocabulary and the words NEXA learned; a word not learned is said, never guessed
add_executable(brief_tests brief_tests.cpp)
target_link_libraries(brief_tests PRIVATE nexa_application)
add_test(NAME unit_brief COMMAND brief_tests ${CMAKE_BINARY_DIR}/results/unit-brief.json ${CMAKE_SOURCE_DIR}/backend/assets/knowledge/vocabulary/brief-vocabulary-v1.json ${CMAKE_BINARY_DIR}/scratch/brief)
target_link_libraries(application_tests PRIVATE nexa_application)
# GCC reports a false array-bounds finding inside nlohmann::json::dump() when it is inlined into a destructor here;
# the code is correct and the same header is warning-free everywhere else. Silenced for this one target only.
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  target_compile_options(application_tests PRIVATE -Wno-array-bounds)
endif()
add_test(NAME unit_application COMMAND application_tests ${CMAKE_BINARY_DIR}/results/unit-application.json ${CMAKE_BINARY_DIR}/scratch)

# the frozen outcome evaluator is Python; its regression suite runs under ctest like everything else
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
  add_test(NAME unit_evaluate_outcome COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/qa/tests/unit/evaluate_outcome_tests.py ${CMAKE_BINARY_DIR}/results/unit-evaluate-outcome.json)
  add_test(NAME unit_evaluate_world COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/qa/tests/unit/evaluate_world_tests.py ${CMAKE_BINARY_DIR}/results/unit-evaluate-world.json)
  # N4: runtime knowledge and frozen evaluation truth stay physically separate
  add_test(NAME unit_separation COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/qa/tools/check-separation.py --root ${CMAKE_SOURCE_DIR} --out ${CMAKE_BINARY_DIR}/results/unit-separation.json)
  # C1-W3-BE: no building word is written in the code that talks to the person (its own self-test proves it can see one)
  add_test(NAME unit_plain_words COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/qa/tools/check-plain-words.py --self-test --out ${CMAKE_BINARY_DIR}/results/unit-plain-words.json)
  # 2026-10-29, rule 3 of the plan for a design from any brief: no domain word or number in the design code (its own
  # control plants a room word and a plot size and must find both)
  add_test(NAME unit_no_domain_literals COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/qa/tools/check-no-domain-literals.py --report ${CMAKE_BINARY_DIR}/results/unit-no-domain-literals.json)
endif()
