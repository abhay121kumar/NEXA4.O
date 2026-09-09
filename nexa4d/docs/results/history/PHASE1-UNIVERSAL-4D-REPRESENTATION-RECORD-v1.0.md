# Phase 1 — Universal 4D representation — record v1.0

**Date:** 2026-09-06
**Status:** PHASE 1 COMPLETE (machine-verified, single run). Work stops here per the owner's
instruction *"complete till phase 1 then only stop."*
**Contract:** `nexa4d/contract/NEXA-4D-CREATION-CONTRACT-v0.1-DRAFT-UNAPPROVED.json`
(owner approval pending; this phase was executed under its Phase 1 completion condition).

## What Phase 1 required (contract, verbatim)

> Build internal structures for: entity; component; assembly; relationship; geometry;
> material; behaviour; state; timeline; transformation. Prove that a stool, room, piston
> assembly and skeleton can all inhabit the same representation.

## What was built

`nexa4d/NexaWorld/include/nexa/world.hpp` — header-only, C++20, namespace `nexa::world`,
sha256 `51738D1985647BEBCED59100ADA258F3215D1E343033AC9E257DD1BD5E73A57E`.

| Plan concept | Code | Notes |
|---|---|---|
| entity | `Entity` | id, name, free `category` label the core never interprets, parent, children, geometry, material, transform, state, tags |
| component | `Entity` with a parent | a part inside another thing |
| assembly | `Entity` with children | the root is the whole |
| relationship | `Relation` | `PartOf AttachedTo Inside Adjacent Supports Contains` (spatial), `Drives ArticulatesAt` (functional), `Custom`; free attrs |
| geometry | `Geometry` | Box, Cylinder, Sphere, Capsule, Torus, Plane, MeshRef, Procedural; dimensions in metres; local placement |
| material | `Material` | name, RGB, roughness, metallic, density |
| behaviour | `Behaviour` | Rotate, Oscillate, Hinge, Cycle — analytic functions of time writing one state variable |
| state | `State` | named variables: bool, int64, double, string |
| timeline | `Timeline` | duration plus keyframes (state change at time t); `stateAt(t)` = base + keyframes ≤ t + behaviours |
| transformation | `Transformation`, `World::apply`, `World::removeEntity`, `undo`, `redo` | versioned edits with an explicit affected set; undo/redo restore byte-identical content |
| (validation) | `World::validate()` | dangling ids, hierarchy cycles, non-positive dimensions, missing behaviour params, out-of-range keyframes |
| (serialization) | `toJson` / `fromJson` / `entityJson` | content only; versions are not content |

Persistent identity: ids are allocated once from a counter that is itself serialized; an
id is never reused, and every edit leaves every surviving id in place.

## What was proven, and how

One generic proof function, `proveInhabits`, ran unchanged over four sample worlds built
through the public API only. Category and part names live in the test fixture, never in
the core.

| Sample | Parts (non-root) | Max depth | Spatial rels | Functional rels | Behaviours | Keyframes |
|---|---|---|---|---|---|---|
| A stool | seat, 4 legs, 4 foot caps, footring (10) | 2 | Supports, AttachedTo | ArticulatesAt (swivel) | Rotate | 1 |
| B room | floor, 4 walls, door, window (7) | 2 | Supports, Adjacent, AttachedTo, Inside | ArticulatesAt (hinge) | Hinge | 1 |
| C piston assembly | block, crankshaft, 4 pistons, 4 rods, 4 valves (14) | 2 | Inside | Drives, ArticulatesAt | Rotate, Oscillate ×8 | 1 |
| D skeleton | pelvis, 3 spine segments, skull, 2 femurs, 2 tibias, 2 feet (11) | 5 | Supports | ArticulatesAt (hip, knee, intervertebral, atlanto-occipital) | Hinge ×2 | 1 |

Checks P1–P15, applied identically to each sample:

| Check | Meaning |
|---|---|
| P1 | exactly one root; it has ≥ 3 parts |
| P2 | nesting depth ≥ 2 (an assembly inside the whole) |
| P3 | at least one spatial and one functional relationship |
| P4 | every part has geometry with strictly positive finite dimensions |
| P5 | every part has a named material |
| P6 | at least one enabled behaviour |
| P7 | at least one state variable |
| P8 | timeline with duration and an in-range keyframe |
| P9 | a behaviour-driven variable differs between t = 0 and t = 0.37·duration |
| P10 | every keyframe's value is present at t = duration |
| P11 | `validate()` returns no problems |
| P12 | JSON round trip is byte-identical |
| P13 | a dimension edit on one leaf changes only that leaf; every id survives; all other entities byte-identical |
| P14 | undo restores the exact pre-edit bytes; redo restores the exact post-edit bytes; version count correct |
| P15 | removing an assembly node removes its subtree and every touching relation, leaves the world valid, and undoes exactly |

Plus one cross-sample check: the four worlds together exercise all seven layers of the
4D definition (geometry, semantic parts, relationships, behaviour, state, time,
transformation).

## Detection power (the checks can fail for the intended reasons)

| Injected fault | Named check that went red | Result |
|---|---|---|
| F1 relation to a non-existent id | P11 | RED as expected |
| F2 all behaviours disabled | P6 and P9 | RED as expected |
| F3 all keyframes removed | P8 | RED as expected |
| F4 serialized name tampered | round-trip equality | RED as expected |
| F5 negative dimension | P4, and `validate` flags `GEOMETRY_NONPOSITIVE_DIM` | RED as expected |
| F6 parent cycle | `validate` flags `HIERARCHY_CYCLE` | RED as expected |
| Scan negative control: the fixture file, which contains the category words | domain scan | hits > 0 as expected |

## Domain-free core

The header contains none of: stool, seat, footring, piston, crankshaft, engine, skeleton,
bone, femur, room, wall, door, window, house, car, motorcycle, stadium, anatomy,
furniture (substring scan, case-insensitive). The negative control proves the scanner
finds them where they exist.

## The single run

```text
compiler : g++ (GCC) 16.1.0  — repo-resident w64devkit, D:
build    : 2026-09-06 17:23:30 UTC, -std=c++20 -O1 -Wall -Wextra -Wpedantic, no warnings
header   : sha256 51738D1985647BEBCED59100ADA258F3215D1E343033AC9E257DD1BD5E73A57E
tests    : sha256 A95F473C830949B6D60CCD6EA88C1CB94CFB7F5BCDD184C0E5581E09EDAD9FF9
TOTAL checks=66 PASS=66 FAIL=0 | detection controls=7 RED-AS-EXPECTED=7 DETECTION-FAILURE=0
exit     : 0
log      : nexa4d/docs/logs/phase1-run-20260906-172330.log
result   : nexa4d/docs/PHASE1-REPRESENTATION-RESULT.json
```

Compiler temporaries were redirected to `nexa4d/.build/tmp` (git-ignored, D:). No project
byte was written to C:.

## Process honesty

- The proof suite was written before the implementation. No assertion was edited after
  the run.
- Two edits were made to the test file **before the first run**, on review, and are
  disclosed here: (1) the stool fixture originally placed every part at depth 1, which
  could not satisfy P2; four foot caps were added as children of the legs (a real stool
  has them), making the stool structurally comparable to the other three samples; (2)
  `<cctype>` and `<algorithm>` were included explicitly. Neither changed a check.
- The run was executed once. There was no failed run to record.

## What Phase 1 does NOT establish

- No rendering, runtime, selection, streaming or user interface (Phase 2).
- No prompt interpretation or decomposition (Phase 3); the four worlds were authored by
  hand through the API to prove the representation, not generated.
- Geometry is primitives with dimensions; no meshes were produced.
- Behaviours are analytic functions of time; there is no physics, collision or
  constraint solving. The plan's "constraints" layer (system design B) is **not**
  implemented in Phase 1 and is carried to Phase 2/4.
- Materials are descriptive fields, not rendering materials.
- Nothing here is real-time; the performance definitions apply from Phase 2 onward.
- The contract itself is a draft awaiting the owner's approval.

## Files

| Path | Role |
|---|---|
| `nexa4d/NexaWorld/include/nexa/world.hpp` | the representation |
| `nexa4d/tests/phase1_representation_tests.cpp` | proof suite (fixtures, P1–P15, F1–F6, scan) |
| `nexa4d/tools/build-and-test.ps1` | D:-only build and single run |
| `nexa4d/third_party/json.hpp` | nlohmann/json 3.12.0 (MIT), vendored |
| `nexa4d/docs/PHASE1-REPRESENTATION-RESULT.json` | machine verdict |
| `nexa4d/docs/logs/phase1-run-20260906-172330.log` | console log of the run |
| `nexa4d/contract/NEXA-4D-CREATION-CONTRACT-v0.1-DRAFT-UNAPPROVED.json` | governing draft |

## Next (not started, by instruction)

Phase 2 — real-time world kernel. It begins only on the owner's word.

---

## Owner correction, 2026-09-06 (append-only; supersedes the status lines above)

The owner corrected this record's status claims. Corrected wording, verbatim:

> **Phase 0 — product direction established; measurable contract drafted; final technical
> acceptance criteria still need correction and freezing.**

> **Phase 1 prototype implemented and its saved test suite passed. It demonstrates a
> domain-neutral representation candidate across four manually authored examples. It
> does not yet prove a universal representation or generic prompt-to-anything creation.**

Numerical correction adopted: the 66 checks are 60 (P1–P15 × 4 fixtures) + 4
fixture-level aggregates + 1 seven-layer presence check + 1 domain-word scan.

Not established by Phase 1 (owner's list): prompt understanding; automatic creation;
arbitrary physical categories; real-time generation; rendering; physics or engineering
constraints; large worlds; concurrent modification; persistent schema compatibility;
correct dependency propagation; production-quality editing; universal representation.

Evidence limitation acknowledged: because `nexa4d/` is untracked, the claims "tests
written before implementation", "executed once", "no earlier failed run" and "no C:
write by the compiler process" cannot be independently proven from git history;
TEMP/TMP redirection is protection, not proof.

The Phase 0 governance items (R0 D1/D3) are historical administrative matters and do not
gate development. Development continues under the corrected roadmap: PF-0 → Phase 1A →
Phase 2 → … → Phase 11.
