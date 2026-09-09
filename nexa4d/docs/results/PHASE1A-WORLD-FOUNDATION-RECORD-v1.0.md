# Phase 1A — Production-ready world foundation — record v1.0

**Date:** 2026-09-06
**Status:** PHASE 1A IMPLEMENTED; saved test suites pass; automated verification gate result in
`PHASE1A-VERIFICATION-<utc>.json` (same folder). This record is written from the saved
verdicts only.
**Contract:** `docs/specifications/NEXA-4D-CREATION-CONTRACT-v0.2.json` (PF-0 PASS,
`PF0-VERIFICATION-20260906-175532.json`).

## What Phase 1A required (roadmap, verbatim)

> Refactor the current single header into focused modules. Add: Units and dimensional
> types. Coordinate systems and local/world frames. Typed properties. Extensible
> component schemas. Asset references. Constraints. Dependency graph. Events.
> Transactions. Immutable snapshots. Schema versions and migrations. Canonical
> serialization. Compatibility tests.
> Checkpoint: Existing four fixtures migrate without losing information. Large synthetic
> worlds validate and serialize. Unknown future component types can be preserved.
> Undo/redo works across dependency-driven edits. Old saved worlds can be migrated.

## What was built (header-only C++20, one-way dependencies, checked)

| Module | Files | Delivers |
|---|---|---|
| `libs/foundation` | ids, errors, units, math, serialization, properties | monotonic never-reused ids; `Result<T>`; dimension-checked `Quantity` and units (m, mm, kg, s, deg, rad, kg/m3, …); `Vec3`, `Quat`, `Transform` with compose/inverse; canonical JSON and FNV-1a content hash; typed `Property`/`PropertyBag` with an open `json` alternative |
| `libs/world` | component, entity, relation, behaviour_data, constraint_data, dependency_data, events, migration, world | schema registry with built-in `geometry`/`material`/`asset_ref`; unknown component types and unknown fields preserved verbatim; local/world frames; numeric paths (`state.*`, `component:<type>.*`, `frame.*`); validation (incl. hierarchy and dependency cycles); canonical content excluding transaction metadata; immutable `WorldSnapshot`; v1→v2 migration on load |
| `libs/behaviour` | evaluate | `stateAt(t)` (base state → keyframes ≤ t → behaviours), `eventsUpTo(t)`; deterministic |
| `libs/constraints` | evaluate | Specification-style Range / Equal / Fixed evaluation |
| `libs/transactions` | changeset, transaction_log | typed `WorldChangeSet` ops (the only write path); atomic apply on a working copy; dependency-rule propagation with per-transaction once-per-rule worklist and explicit `dependent_changes`; structural validation; constraint rejection; canonical before/after snapshots; undo/redo byte-exact; events |

Dependency contract amended once, openly: `transactions → constraints` (same tier, one-way)
so a change set can be rejected on violation. Checker: 19 files, 0 violations.

## Runs

**Run 1 (2026-09-06, after two compile-fix iterations on the headers):** 7 test programs;
6 passed; `compat_migration` failed on **one** check, `migrate.handwritten_v1_loads`.
Result preserved as `PHASE1A-RUN1-compat-migration-FAILED.json` (sha256
`116472A54ECACE25BF06A4A0BD1766000EBCC0E5788F2AA423AAC1B3E5E1ADA4`).
Cause: the hand-typed v1 document writes `1` where generated documents write `1.0`; the
test's projection compared JSON text, so numerically equal values of different JSON
number type read as a difference. No information was lost.
Change made: numbers normalised to double on both sides of the projection comparison
(`normalizeNumbers`, `sameInformation`). The criterion "information preserved" is
unchanged; the detection control still goes red when a field is dropped.

**Run 2 (`PHASE1A-RUN2-ctest.log`):** 7 of 7 test programs pass.

| Suite | Checks | Pass | Fail | Controls red |
|---|---|---|---|---|
| phase1_representation (Phase 1, unchanged) | 66 | 66 | 0 | 7 / 7 |
| unit_foundation | 20 | 20 | 0 | 3 / 3 |
| unit_world | 24 | 24 | 0 | 3 / 3 |
| unit_transactions | 19 | 19 | 0 | 2 / 2 |
| perf_large_world (50,000 entities) | 7 | 7 | 0 | — |
| compat_migration | 26 | 26 | 0 | 1 / 1 |
| **Phase 1A total** | **96** | **96** | **0** | **9 / 9** |

## Checkpoint evidence

| Checkpoint | Evidence |
|---|---|
| Four fixtures migrate without losing information | `assets/fixtures/v1/{stool,room,piston_assembly,skeleton}.json` are written by the **Phase 1 header itself** (real v1 documents); each loads, validates clean, and its full information projection (ids, names, hierarchy, geometry dims/ref/local, material, transform, state with tags, tags, relations, behaviours, timeline) equals the migrated world's; ids preserved and `next_id` not rewound |
| Large synthetic worlds validate and serialize | 50,101 entities, 62,500 components, ~54,900 relations: validate 34.7 ms; serialize 1,222 ms; deserialize 1,700 ms; round-trip hash identical |
| Unknown future component types preserved | `future.hologram` component with nested json payload and opaque `extra` block round-trips byte-identically; validation reports it as information (`UNKNOWN_COMPONENT_TYPE`), not error; an unknown top-level key inside a component object survives save/load |
| Undo/redo across dependency-driven edits | raising a plate height propagates to four supports through rules (`before 0.66 → after 0.70`, rule id reported); undo restores the exact canonical content, redo restores the exact edited content; transitive chains propagate once per rule; removal of a subtree cascades to relations and rules and undoes exactly |
| Old saved worlds can be migrated | generated v1 files plus a hand-written minimal v1 document migrate; an unknown format is rejected |

Contract requirements exercised: ED-1 (semantic identity outside the affected set,
metadata excluded), ED-2 (ids never reused), ED-3 (undo restores canonical content),
ED-4 (dependent changes explicitly reported with their rule), 4D-1/-3/-4/-6/-7 at data level.

## Measured limitation carried to Phase 2 (not hidden)

On the 50,000-entity world: one local edit **2,586 ms**, undo **957 ms**. Cause: the
transaction log copies the world and canonically serialises it before and after every
transaction (snapshot undo), which is O(world). This is correct and simple for Phase 1A
and unacceptable for the real-time kernel. Phase 2 must introduce incremental dirty
regions and command-inverse undo, and re-measure against RT-3/RT-4.

## Not established by Phase 1A

Prompt understanding, automatic creation, rendering, physics or constraint *solving*
(only evaluation exists), real-time behaviour, concurrent modification, asset streaming,
a runtime. Materials are descriptive. Behaviours are analytic functions of time.
`asset_ref` is a schema only; no asset is loaded.

## Process honesty

- Test suites and the v1 fixture dumper were written before the implementation.
- Two compile-error iterations on the headers preceded run 1 (a `using`-declaration
  ordering fault; a missing include); no test assertion changed.
- Run 1 failed one check; the failed result is preserved; the retry names the check and
  the change, above. No assertion was edited.
- All builds and runs used the repository's D:-resident toolchain with compiler
  temporaries under `nexa4d/builds/tmp`; the harness tool-temporary under `%TEMP%` is
  the owner-accepted exception.
- `nexa4d/` remains uncommitted; the sequence claims above cannot be proven from git
  until the owner commits.
