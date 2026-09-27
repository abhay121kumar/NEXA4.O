# v1 fixtures are produced by the Phase 1 header (old format) into assets/fixtures/v1 as a ctest fixture,
# then the migration test consumes them. Order enforced with FIXTURES_SETUP / FIXTURES_REQUIRED.
add_executable(dump_v1_fixtures dump_v1_fixtures.cpp)
target_link_libraries(dump_v1_fixtures PRIVATE nexa_phase1_world)
add_test(NAME compat_dump_v1_fixtures COMMAND dump_v1_fixtures ${CMAKE_SOURCE_DIR}/backend/assets/fixtures/v1)
set_tests_properties(compat_dump_v1_fixtures PROPERTIES FIXTURES_SETUP v1fixtures)

add_executable(migration_tests migration_tests.cpp)
target_link_libraries(migration_tests PRIVATE nexa_world)
add_test(NAME compat_migration COMMAND migration_tests ${CMAKE_SOURCE_DIR}/backend/assets/fixtures/v1 ${CMAKE_BINARY_DIR}/results/compat-migration.json)
set_tests_properties(compat_migration PROPERTIES FIXTURES_REQUIRED v1fixtures)
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/results)
