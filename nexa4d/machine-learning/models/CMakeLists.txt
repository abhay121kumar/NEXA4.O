# machine-learning/models: the local model runtime, behind the seam libs/intent already had for one.
#
# Header-only like the libs. Depends on foundation and intent only: it knows nothing about worlds, plans or renderers.
add_library(nexa_models INTERFACE)
target_include_directories(nexa_models INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(nexa_models INTERFACE nexa_foundation nexa_intent)
if(WIN32)
  target_link_libraries(nexa_models INTERFACE winhttp)
endif()

# The smoke test starts the real runtime if this machine has it, and says so plainly if it does not. It is not part of
# the default test set: it takes half a minute to load the weights and a few minutes to answer, and it needs files
# that are machine-local and kept out of git (machine-learning/toolchain). Run it by name: ctest -R models_smoke
add_executable(models_smoke tests/models_smoke.cpp)
target_link_libraries(models_smoke PRIVATE nexa_models nexa_knowledge)
add_test(NAME models_smoke COMMAND models_smoke ${CMAKE_BINARY_DIR}/results/models-smoke.json)
set_tests_properties(models_smoke PROPERTIES LABELS "needs-local-model" TIMEOUT 1800 DISABLED TRUE)
