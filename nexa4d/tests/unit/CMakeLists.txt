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
add_test(NAME unit_runtime COMMAND runtime_tests ${CMAKE_BINARY_DIR}/results/unit-runtime.json ${CMAKE_BINARY_DIR}/scratch/runtime ${CMAKE_SOURCE_DIR}/assets/fixtures/v1)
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

add_executable(physical_graph_to_plan_tests physical_graph_to_plan_tests.cpp)
target_link_libraries(physical_graph_to_plan_tests PRIVATE nexa_application nexa_creation nexa_knowledge)
add_test(NAME unit_physical_graph_to_plan COMMAND physical_graph_to_plan_tests ${CMAKE_BINARY_DIR}/results/unit-physical-graph-to-plan.json)

add_executable(construction_tests construction_tests.cpp)
target_link_libraries(construction_tests PRIVATE nexa_application nexa_creation nexa_knowledge)
add_test(NAME unit_construction COMMAND construction_tests ${CMAKE_BINARY_DIR}/results/unit-construction.json ${CMAKE_SOURCE_DIR}/tests/fixtures/knowledge/home-understanding-7b-20260912.json ${CMAKE_SOURCE_DIR}/tests/fixtures/knowledge/home-understanding-7b-20260913.json)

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
add_test(NAME unit_knowledge COMMAND knowledge_tests ${CMAKE_BINARY_DIR}/results/unit-knowledge.json ${CMAKE_SOURCE_DIR}/schemas/intent ${CMAKE_SOURCE_DIR}/tests/fixtures/knowledge/test-source.json)

add_executable(application_tests application_tests.cpp)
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
  add_test(NAME unit_evaluate_outcome COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/unit/evaluate_outcome_tests.py ${CMAKE_BINARY_DIR}/results/unit-evaluate-outcome.json)
  add_test(NAME unit_evaluate_world COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/unit/evaluate_world_tests.py ${CMAKE_BINARY_DIR}/results/unit-evaluate-world.json)
endif()
