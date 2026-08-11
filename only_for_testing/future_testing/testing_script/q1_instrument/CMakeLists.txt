cmake_minimum_required(VERSION 3.24)
project(q1_instrument CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Prebuilt raylib 6.0 (win64 mingw-w64), vendored under future_testing\tools
set(RAYLIB_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../tools/raylib-6.0_win64_mingw-w64")
add_library(raylib STATIC IMPORTED)
set_target_properties(raylib PROPERTIES
  IMPORTED_LOCATION "${RAYLIB_ROOT}/lib/libraylib.a"
  INTERFACE_INCLUDE_DIRECTORIES "${RAYLIB_ROOT}/include")

add_executable(q1_session src/q1_session/main.cpp)
target_include_directories(q1_session PRIVATE third_party src)
target_link_libraries(q1_session PRIVATE raylib opengl32 gdi32 winmm)
# Fully static so the exe runs without toolchain DLLs
target_link_options(q1_session PRIVATE -static)

# --- Manifold v3.5.2 (geometry kernel for q1_generator; zero required deps) --
include(FetchContent)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)   # static lib, per Manifold README on Windows
set(MANIFOLD_TEST OFF CACHE BOOL "" FORCE)
set(MANIFOLD_CBIND OFF CACHE BOOL "" FORCE)
set(MANIFOLD_PYBIND OFF CACHE BOOL "" FORCE)
set(MANIFOLD_PAR OFF CACHE BOOL "" FORCE)        # no TBB; 30 small parts
set(MANIFOLD_DOWNLOADS OFF CACHE BOOL "" FORCE)  # it must fetch nothing itself
set(MANIFOLD_CROSS_SECTION OFF CACHE BOOL "" FORCE)  # no Clipper2 needed
FetchContent_Declare(manifold
  GIT_REPOSITORY https://github.com/elalish/manifold.git
  GIT_TAG v3.5.2
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(manifold)

add_executable(q1_generator src/q1_generator/main.cpp)
target_include_directories(q1_generator PRIVATE third_party src)
# raylib is needed for the offline fixed-timestep artifact renderer (Stage B)
target_link_libraries(q1_generator PRIVATE manifold raylib opengl32 gdi32 winmm)
target_link_options(q1_generator PRIVATE -static)
