# Q1 Deep Research — Part 2: C++ Stack (Toolchain, Mesh Generation, Viewer, Logging, RNG)

> Produced 2026-08-09 by deep open-source research; version/date claims verified against GitHub APIs and project docs that day. Status: RESEARCH INPUT — feeds the Q1 design doc.

---

## 1. Portable C++ toolchain (no admin, no C-drive)

### Verdict: **w64devkit** — most robust single-archive option. **WinLibs UCRT** fallback.

| | w64devkit | WinLibs | llvm-mingw | MSYS2 (portable) |
|---|---|---|---|---|
| Latest | v2.9.0, 2026-07-27 | GCC 16.1.0 UCRT r4, 2026-07-30 | 20260616 (LLVM 22.1.8) | rolling |
| Compiler | GCC 16.1.0 | GCC 16.1.0 | Clang 22.1.8 | GCC 15/16 via pacman |
| Download | **58.5 MB** (.7z.exe sfx) | ~112 MB .7z / ~277 MB .zip | 187.5 MB .zip | ~100 MB base + packages |
| CRT | **MSVCRT** (static runtime) | UCRT or MSVCRT | UCRT | UCRT (ucrt64) |
| Build tools bundled | **make, mingw32-make, CMake 4.4.0, Ninja, GDB 17.2, ccache** | GNU make only | none | pacman |
| Install | extract anywhere, zero registry/admin | extract zip | extract zip | extract + first-run init |

**w64devkit** ([github.com/skeeto/w64devkit](https://github.com/skeeto/w64devkit)): runs from an extracted directory, no installer/admin, works offline. Download: **https://github.com/skeeto/w64devkit/releases/download/v2.9.0/w64devkit-x64-2.9.0.7z.exe** (58.5 MB self-extracting 7z — it only unpacks). Contents: GCC 16.1.0, Binutils 2.47, GNU Make 4.4.1, **CMake 4.4.0 + Ninja** (preconfigured to default to the kit's toolchain), GDB 17.2, ccache, busybox shell.

Gotchas:
- **MSVCRT toolchain** with statically linked runtime → the .exe has **no libstdc++-6.dll/libwinpthread-1.dll shipping problem**. MSVCRT vs UCRT is a non-issue for this instrument. If UCRT ever becomes required, WinLibs is a drop-in swap.
- No ASan/TSan (UBSan only) — acceptable; GDB 17.2 included.
- **PATH order critical:** the ancient MinGW.org GCC 6.3 at `C:\MinGW\bin` is on PATH — w64devkit's bin must come FIRST, or pass absolute `CMAKE_C_COMPILER`/`CMAKE_CXX_COMPILER`.
- Prefer **`-G Ninja`** with w64devkit's bundled ninja/CMake over "MinGW Makefiles".

**WinLibs** ([winlibs.com](https://winlibs.com/)): standalone GCC+MinGW-w64, extract-and-go. Latest UCRT: tag [`16.1.0posix-14.0.0-ucrt-r4`](https://github.com/brechtsanders/winlibs_mingw/releases/tag/16.1.0posix-14.0.0-ucrt-r4). Gotchas: no CMake/Ninja bundled; site warns extract path **must contain no spaces**.

**llvm-mingw** ([github.com/mstorsjo/llvm-mingw](https://github.com/mstorsjo/llvm-mingw)): excellent, but no make/ninja/cmake, and Clang+libc++ is the least-tested combo for the libraries below. Only if cross-arch/LLVM tooling needed.

**MSYS2 portable**: legitimate no-admin extract, but adds pacman/keyring/update churn for no benefit here. Only if heavyweight prebuilt packages (OpenCASCADE, Qt) are needed later.

⚠ **Space-in-path warning:** the project lives at `D:\personal project\NEXA-4` (contains a space). MinGW toolchains + Makefile generators are notoriously fragile with spaces. Mitigations: toolchain at a space-free location if possible; use Ninja (tolerates spaces better than make); test early; junction/space-free build dir as escape hatch.

---

## 2. Mesh generation

### Primary: **Manifold v3.5.2**. Fallback: **hand-rolled extrusion meshing (earcut.hpp)** — not CGAL/OCCT.

**Manifold** ([github.com/elalish/manifold](https://github.com/elalish/manifold)), Apache-2.0, v3.5.2 (2026-06-27), actively maintained (boolean engine inside OpenSCAD and Blender's exact boolean path). Verified:
- **Guarantees:** "guaranteed-manifold mesh Boolean algorithm… manifold output without caveats or edge cases" — exactly the watertight promise Q9 needs.
- **Build:** CMake ≥ 3.18, **C++17**. Since v3.0.0, **zero required dependencies**. TBB optional (`MANIFOLD_PAR` defaults OFF; leave OFF for 30 small parts). `MANIFOLD_DOWNLOADS=OFF` guarantees it fetches nothing.
- **MinGW status:** CI includes a MinGW-w64 GCC job (OpenSCAD MXE container, `x86_64-w64-mingw32.static.posix`). Past MinGW issues fixed: [#318](https://github.com/elalish/manifold/issues/318) (windows.h `NO_ERROR` macro collision, closed 2023), [#1253](https://github.com/elalish/manifold/issues/1253) (missing `<cstdint>`, merged 2025). README: use `-DBUILD_SHARED_LIBS=OFF` on Windows.
- **API fit** ([class docs](https://manifoldcad.org/docs/html/classmanifold_1_1_manifold.html)): `Cube`, `Cylinder(h,rLow,rHigh,segments,center)`, `Sphere`, **`Extrude(const Polygons&, height, nDivisions, twist, scaleTop)` — plain polygon vectors, no Clipper2 needed**, `Revolve`, booleans via `+ - ^` and `BatchBoolean`, `Hull()`, `Refine*`, `Smooth*`. Rounded slots = extrude rounded-rect polygon (sample arcs yourself, ~15 lines) and subtract; holes = subtract `Cylinder`.
- **Mesh→STL:** `GetMeshGL()` returns flat `vertProperties` + `triVerts`. Binary STL writer is ~30 lines (80-byte header, tri count, 12 floats + attr per tri, normals from cross products). Manifold output guaranteed manifold → hand-written STL is safe. (Docs prefer 3MF for topology; slicers eat STL from manifold meshes fine. Skip the assimp meshIO extra.)
- **FetchContent friendly:** options gate all extras (`MANIFOLD_TEST=OFF`, `MANIFOLD_CBIND=OFF`, `MANIFOLD_PYBIND=OFF`, `MANIFOLD_PAR=OFF`).

**Rejected:**
- **CGAL** — mandatory Boost; exact kernels want GMP/MPFR whose Windows binaries target MSVC ([third-party docs](https://doc.cgal.org/latest/Manual/thirdparty.html)); GPL/LGPL mix; massive compile times. Overkill for prism booleans.
- **OpenCASCADE** — real B-rep with fillets, but huge build, MinGW breaks periodically ([msys2 #7343](https://github.com/msys2/MINGW-packages/issues/7343), [#20083](https://github.com/msys2/MINGW-packages/issues/20083)); meshers don't promise watertight STL without care. Disproportionate.
- **libigl booleans** — `igl::copyleft::cgal::mesh_boolean` requires CGAL + GPL headers ([license page](https://libigl.github.io/license/)); Eigen template bloat on MinGW needs `-Wa,-mbig-obj`.
- **Fallback if Manifold fails on MinGW:** variants as **extruded 2D polygons with holes** — triangulate caps with [mapbox/earcut.hpp](https://github.com/mapbox/earcut.hpp) (single header, ISC, zero deps), emit side walls per edge. Watertight by construction, no boolean engine. Covers phone stands/hooks fully (2.5D shapes), ~200 lines.

---

## 3. Viewer / UI

### Primary: **raylib 6.0** (+ **raygui 5.0** header). Fallback: **GLFW 3.5.1 + glad + Dear ImGui 1.92.9b**.

**raylib** ([github.com/raysan5/raylib](https://github.com/raysan5/raylib)) — v6.0 (2026-04-23), zlib license, zero external dependencies (bundles GLFW). MinGW is raylib's home turf — official prebuilt **`raylib-6.0_win64_mingw-w64.zip` static lib (1.77 MB)** on the release page. Feature-by-feature (verified in raylib.h / examples):
- **Side-by-side dual viewport:** official example [`core_3d_camera_split_screen.c`](https://github.com/raysan5/raylib/blob/master/examples/core/core_3d_camera_split_screen.c) — two `RenderTexture2D` + two `Camera3D`. Exactly the pairwise A/B layout.
- **Orbit/turntable:** `UpdateCamera(&cam, CAMERA_ORBITAL)` or trivial manual orbit.
- **Mesh in:** build `Mesh` from Manifold's MeshGL arrays, `UploadMesh()` + `LoadModelFromMesh()`; stock basic-lighting shader from examples (`rlights.h`, zlib).
- **Screenshot:** `TakeScreenshot()` (PNG). **Windowed fullscreen:** `ToggleBorderlessWindowed()`. Buttons: keyboard built-in; on-screen via raygui ([github.com/raysan5/raygui](https://github.com/raysan5/raygui), v5.0, single header, zlib).
- **CMake:** raylib's own template uses `FetchContent_Declare(raylib URL .../tags/6.0.tar.gz)` — officially sanctioned. Or link the prebuilt MinGW `libraylib.a` directly.

**Fallback — GLFW+glad+ImGui:** [GLFW 3.5.1](https://github.com/glfw/glfw/releases) (zlib) + [Dear ImGui 1.92.9b](https://github.com/ocornut/imgui/releases) (MIT) + glad. MinGW-clean; dual viewports = two `glViewport`/scissor calls. Cost: hand-written shaders/camera/mesh upload/screenshot ≈ +400 lines vs raylib.

**Rejected:**
- **polyscope** (MIT, v2.6.1) — gorgeous default shading but a **single-scene inspector**: no real multi-viewport; docs only promise VS2019+ on Windows; MinGW unofficial. Wrong shape for A/B trials.
- **libigl viewer** — Eigen + own GLFW/ImGui stack, `-Wa,-mbig-obj` template bloat, slow iteration.
- **Magnum** — full middleware framework (corrade + magnum + plugins) for what raylib does in one lib.

---

## 4. JSONL logging

**nlohmann/json confirmed.** [v3.12.0](https://github.com/nlohmann/json/releases) (2025-04-11), MIT, single `json.hpp` (953 KB). Vendor the header; use `ordered_json`, `dump()` + `'\n'`, append-mode `std::ofstream`, **flush after every event**. Confine the include to one logging TU (compile-time cost). Alternatives rejected: hand-rolled fprintf (escaping bugs), glaze/simdjson (parse-oriented).

**Timestamps on MinGW:** libstdc++ has C++20 `<chrono>` formatting since GCC 13 → `std::format("{:%FT%T}Z", floor<milliseconds>(system_clock::now()))` gives `2026-08-09T12:34:56.789Z`. **Gotcha: log UTC only** — libstdc++'s tzdb (`current_zone()`, `zoned_time`) needs tzdata files portable MinGW toolchains don't ship ([gcc-patches July 2025](https://gcc.gnu.org/pipermail/gcc-patches/2025-July/688888.html)). Fallback: `gmtime_s` + `strftime` + `.%03lld`. Also log monotonic `steady_clock` ms per event.

---

## 5. Deterministic RNG

- **`std::mt19937` is fully standardized — verified**: [\[rand.predef\]](https://timsong-cpp.github.io/cppwp/n4618/rand.predef) mandates the 10000th invocation of default-constructed `mt19937` = 4123659995. Same seed → same raw 32-bit stream everywhere.
- **Trap: distributions are NOT portable** — `std::uniform_int_distribution`, `std::shuffle` are implementation-defined (libstdc++ ≠ MSVC ≠ libc++).
- **Best practice:**
  1. One **master seed** per session (CLI arg or `std::random_device` once), written into the session-header record.
  2. Per-trial sub-seeds via `splitmix64(master_seed ^ trial_index)`, logged on each trial record.
  3. Hand-roll Fisher–Yates with rejection-sampled bounded ints (~10 lines) on raw `mt19937` draws — never `std::shuffle`/distributions for anything needing replay.
  4. **Make replay unnecessary anyway:** log the *materialized* outcome (variant params, pair IDs, side assignment) on every proposal event. The seed is provenance, not an analysis dependency.

---

## 6. Prior art (C++-adjacent)

No existing open-source tool does "parametric 3D variants + shaded viewer + pairwise trials + JSONL" in C++ — building it is right. Adjacent, worth copying design from:
- **Versus** (CSIRO Data61) — web 2AFC image-comparison tool ([paper](https://www.sciencedirect.com/science/article/pii/S2468502X18300433)): side-by-side forced choice, systematic pair scheduling, per-response logging. Copy its experiment/session/trial data model.
- **gfxdisp/asap** — active sampling for pairwise comparisons (Q4+ upgrade path); **mantiuk/pwcmp** — Thurstone Case V scaling, handles incomplete designs. Design JSONL to convert trivially to pwcmp's comparison matrix.
- **jsPsych / PsychoPy / OpenSesame** — steal the event vocabulary: `{trial_index, trial_type, stimulus(-pair), response, rt_ms, timestamp}` + session preamble with seed/config/versions.

---

## Recommended stack

**Toolchain:** w64devkit v2.9.0 x64 (GCC 16.1.0, MSVCRT, static runtime).
Download: https://github.com/skeeto/w64devkit/releases/download/v2.9.0/w64devkit-x64-2.9.0.7z.exe (58.5 MB → ~0.3–0.5 GB extracted). Fallback: WinLibs GCC 16.1.0 UCRT r4.

**Libraries (all vendored, no system installs):**

| Library | Pin | License | How | Size |
|---|---|---|---|---|
| Manifold | v3.5.2 tag | Apache-2.0 | FetchContent (git tag) | ~20 MB fetch |
| raylib | 6.0 tag | zlib | FetchContent (release tarball or prebuilt MinGW zip) | 1.8 MB prebuilt / ~60–90 MB source |
| raygui | 5.0 | zlib | vendor single `raygui.h` | <1 MB |
| nlohmann/json | v3.12.0 | MIT | vendor single `json.hpp` | 0.95 MB |
| earcut.hpp | master pin | ISC | vendor single header (fallback path only) | 50 KB |

**Estimated total download: ~85–110 MB** (toolchain 58.5 + Manifold ~20 + prebuilt raylib 1.8 + headers ~2).

**CMake sketch:**

```cmake
cmake_minimum_required(VERSION 3.24)
project(q1_instrument CXX)
set(CMAKE_CXX_STANDARD 20)          # std::format timestamps; Manifold needs only 17

include(FetchContent)
set(BUILD_SHARED_LIBS OFF)
set(MANIFOLD_TEST OFF)
set(MANIFOLD_CBIND OFF)
set(MANIFOLD_PYBIND OFF)
set(MANIFOLD_PAR OFF)
set(MANIFOLD_DOWNLOADS OFF)
FetchContent_Declare(manifold
  GIT_REPOSITORY https://github.com/elalish/manifold.git GIT_TAG v3.5.2)
FetchContent_Declare(raylib
  URL https://github.com/raysan5/raylib/archive/refs/tags/6.0.tar.gz)
FetchContent_MakeAvailable(manifold raylib)

add_executable(q1 src/main.cpp src/gen.cpp src/viewer.cpp src/log.cpp src/stl.cpp)
target_link_libraries(q1 PRIVATE manifold raylib)
target_include_directories(q1 PRIVATE third_party)   # json.hpp, raygui.h
```

Build: `cmake -G Ninja -B build -DCMAKE_BUILD_TYPE=Release` then `cmake --build build` (w64devkit bin first in PATH).

**Build-order plan:**
1. Extract w64devkit; smoke-test `gcc --version` (16.1.0 x86_64, NOT the old 32-bit 6.3), cmake/ninja resolution.
2. Skeleton app: raylib window + two RenderTextures + orbital cameras + `GenMeshCube` placeholder + keyboard verdicts + JSONL logger with session-header record. Proves toolchain, viewer, logging with zero geometry risk.
3. Add Manifold; replace placeholder with real variant generator; pipe `GetMeshGL()` → raylib `Mesh`.
4. `TakeScreenshot` per trial; raygui buttons; borderless-window toggle.
5. Binary STL writer from MeshGL (Q9-ready); validate one export in a slicer.

**Risks & mitigations:**
- **Space in `D:\personal project\...`** — highest-probability annoyance. Prefer Ninja; test early; junction/space-free path as escape hatch.
- **Manifold-on-MinGW regressions** — MinGW in Manifold CI; pin v3.5.2; static build. Escape hatch: earcut.hpp extrusion fallback (variants are 2.5D anyway).
- **windows.h macro collisions** (raylib `CloseWindow`/`Rectangle`; Manifold's old NO_ERROR story) — never include `windows.h` in app TUs.
- **tzdb** — log UTC only; never call `current_zone()`.
- **RNG replay across stdlibs** — log materialized outcomes + per-trial sub-seeds; no `std::shuffle`/distributions.
- **CMake 4.x strictness** — pinned deps are current; `set(CMAKE_POLICY_VERSION_MINIMUM 3.5)` is the documented override if a stray dep trips.
- **TBB** — deliberately excluded (`MANIFOLD_PAR=OFF`); 30 parts boolean in milliseconds single-threaded.
