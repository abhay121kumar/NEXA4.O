# Acceptance: unseen sentences through the whole pipeline, scored on outcome. The earlier breadth test, which fed the
# pipeline its own answers, is kept under tests/history as a record of what not to do and is no longer built.
find_package(Threads REQUIRED)
add_executable(acceptance_tests acceptance_tests.cpp)
target_link_libraries(acceptance_tests PRIVATE nexa_interaction nexa_creation nexa_behaviour Threads::Threads)
add_test(NAME acceptance_unseen_sentences
         COMMAND acceptance_tests
                 ${CMAKE_BINARY_DIR}/results/acceptance.json
                 ${CMAKE_SOURCE_DIR}/qa/tests/prompts/ACCEPTANCE-PROMPTS-v1.json
                 ${CMAKE_BINARY_DIR}/results/acceptance-report.json)
set_tests_properties(acceptance_unseen_sentences PROPERTIES TIMEOUT 300)
