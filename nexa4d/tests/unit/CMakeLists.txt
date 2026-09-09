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
