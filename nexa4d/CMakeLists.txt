cmake_minimum_required(VERSION 3.28)
project(nexa4d LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Generated files never enter source directories: refuse in-source builds.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
  message(FATAL_ERROR "In-source build refused. Use a preset: builds/ is the only build location.")
endif()

add_compile_options(-Wall -Wextra -Wpedantic)

# ---- third party (header-only, vendored, licence in third_party/licenses)
add_library(nexa_third_party INTERFACE)
target_include_directories(nexa_third_party INTERFACE ${CMAKE_SOURCE_DIR}/third_party)

# ---- libs (header-only interface targets; one per module; dependency edges mirror the contract)
function(nexa_module NAME)
  add_library(nexa_${NAME} INTERFACE)
  target_include_directories(nexa_${NAME} INTERFACE ${CMAKE_SOURCE_DIR}/backend/libs/${NAME}/include)
  foreach(dep ${ARGN})
    target_link_libraries(nexa_${NAME} INTERFACE nexa_${dep})
  endforeach()
endfunction()

if(EXISTS ${CMAKE_SOURCE_DIR}/backend/libs/foundation/include)
  nexa_module(foundation third_party)
endif()
if(EXISTS ${CMAKE_SOURCE_DIR}/backend/libs/world/include)
  nexa_module(world foundation)
endif()
if(EXISTS ${CMAKE_SOURCE_DIR}/backend/libs/constraints/include)
  nexa_module(constraints foundation world)
endif()
if(EXISTS ${CMAKE_SOURCE_DIR}/backend/libs/transactions/include)
  nexa_module(transactions foundation world constraints)
endif()
if(EXISTS ${CMAKE_SOURCE_DIR}/backend/libs/behaviour/include)
  nexa_module(behaviour foundation world)
endif()
if(EXISTS ${CMAKE_SOURCE_DIR}/backend/libs/runtime/include)
  nexa_module(runtime foundation world transactions constraints behaviour)
endif()
if(EXISTS ${CMAKE_SOURCE_DIR}/backend/libs/evaluation/include)
  nexa_module(evaluation foundation world runtime)
endif()
if(EXISTS ${CMAKE_SOURCE_DIR}/backend/libs/intent/include)
  nexa_module(intent foundation)
endif()
if(EXISTS ${CMAKE_SOURCE_DIR}/backend/libs/planning/include)
  nexa_module(planning foundation world intent)
endif()
if(EXISTS ${CMAKE_SOURCE_DIR}/backend/libs/creation/include)
  nexa_module(creation foundation world transactions constraints behaviour intent planning)
endif()
if(EXISTS ${CMAKE_SOURCE_DIR}/backend/libs/interaction/include)
  nexa_module(interaction foundation world transactions runtime intent planning creation)
endif()
# knowledge: what a local model says about a thing, typed and validated. Depends on foundation only: it must not
# know about worlds, plans or renderers, because it is the boundary they all stand behind.
if(EXISTS ${CMAKE_SOURCE_DIR}/backend/libs/knowledge/include)
  nexa_module(knowledge foundation)
endif()
# application: the composition root. It depends on the model seam (intent) and on knowledge; it does not depend on
# any adapter, because adapters are injected by whichever application is running.
# learning: one mathematical unit that learns a relationship from examples (a small network, its training loop, the
# examples' file). Depends on foundation only; it knows nothing of homes or sentences - the caller feeds it numbers.
if(EXISTS ${CMAKE_SOURCE_DIR}/backend/libs/learning/include)
  nexa_module(learning foundation)
endif()
if(EXISTS ${CMAKE_SOURCE_DIR}/backend/libs/application/include)
  nexa_module(application foundation intent knowledge planning learning)
endif()
# revision: a sentence applied to the standing thing as a plan difference, taken back and put back (N8). It stands
# above application and creation and joins them, so the Studio and the CLI run one and the same change path.
if(EXISTS ${CMAKE_SOURCE_DIR}/backend/libs/revision/include)
  nexa_module(revision foundation world transactions intent knowledge planning creation application)
endif()
# dialogue: the one conversation NEXA holds about a thing - its state and its flow once, for the Studio and the CLI
# alike (the owner's ruling of 2026-11-06, "brain should be one"). It stands above revision and is the only module a
# front end needs for a sentence; the front end shows what comes back and decides nothing about the conversation.
if(EXISTS ${CMAKE_SOURCE_DIR}/backend/libs/dialogue/include)
  nexa_module(dialogue foundation world transactions intent knowledge planning creation learning application revision)
endif()

# ---- Phase 1 prototype (single header, pre-1A): historical evidence kept buildable under tests/history.
add_library(nexa_phase1_world INTERFACE)
target_include_directories(nexa_phase1_world INTERFACE ${CMAKE_SOURCE_DIR}/qa/tests/history/phase1/include)
target_link_libraries(nexa_phase1_world INTERFACE nexa_third_party)

enable_testing()
add_executable(phase1_representation_tests qa/tests/history/phase1/phase1_representation_tests.cpp)
target_link_libraries(phase1_representation_tests PRIVATE nexa_phase1_world)
add_test(NAME phase1_representation
         COMMAND phase1_representation_tests
                 ${CMAKE_SOURCE_DIR}/qa/tests/history/phase1/include/nexa/world.hpp
                 ${CMAKE_SOURCE_DIR}/qa/tests/history/phase1/phase1_representation_tests.cpp
                 ${CMAKE_BINARY_DIR}/phase1-result.json)

# ---- later phases add their targets here (qa/tests/*, backend/cli, machine-learning/models)
foreach(sub qa/tests/unit qa/tests/integration qa/tests/acceptance qa/tests/performance qa/tests/compatibility backend/cli apps/runtime-player machine-learning/models)
  if(EXISTS ${CMAKE_SOURCE_DIR}/${sub}/CMakeLists.txt)
    add_subdirectory(${sub})
  endif()
endforeach()
