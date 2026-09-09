# Programme status after the correction, 2026-09-07

This continues `PROGRAMME-STATUS-CORRECTION-2026-09-07.md`, which withdrew the earlier claim that every phase had
passed. That withdrawal stands. This document says what has been built and proven since, and what has not. It is
written to be read against the vision in `docs/roadmap/OWNER-ROADMAP-2026-09-06.md`, which is never modified.

## Where each phase actually stands

| Phase | Status in the correction | Status now | The evidence, or the reason it is not claimed |
|---|---|---|---|
| PF-0 documentation foundation | PASS | PASS | `docs/specifications/NEXA-4D-CREATION-CONTRACT-v0.3.json`, `docs/product/PRODUCT-STATEMENT.md`, DR-001…003 |
| 1A world representation | useful foundation | useful foundation, unchanged | `tests/history/phase1`, `unit-world.json` |
| 2 real-time kernel | useful foundation | useful foundation, plus the clock now follows the world | `unit-runtime.json` including four new checks after the running application could not play a thing it had just made |
| 3 projection | PARTIAL: plumbing | PARTIAL, honestly: it draws boxes, cylinders, tori and spheres, now with the plugin's own surface material so a surface behaves like what it is made of, with a measured lighting rig and time. That is all it claims | 18 in-engine checks; `docs/results/PHASE3-SURFACE-AND-LIGHT-2026-09-07.md`; `builds/ue/spoken-stool-2/tEnd.png` |
| 4 prompt understanding | NOT EXECUTED | EXECUTED for the shapes of sentence it has been taught: 33 checks, 5 controls red, and three real defects found by unseen input and fixed | `unit-interpreter.json`; `PHASE9-FAILED-RUN-…-acceptance-unseen-sentences-report.json` |
| 5 creation | placeholder copier | one real parametric template (a stool) whose parts, dependency rules and assembly timeline all come from the numbers in the sentence. The placeholder copier is retired to the invalid-breadth history | `unit-templates.json` (28 checks); `libs/creation/include/nexa/creation/templates/stool.hpp` |
| 6 synthesis | staging, not synthesis | staged synthesis over nine stages that a running application steps one stage per frame, so the thing appears coarse and refines while it is watched | `unit-creation.json`; `P10_7` in-engine check |
| 7 conversation | structured, not conversational | conversational: 41 checks, 8 controls red, covering resize, raise, move, remove, rename, view, material, colour, shape, questions, undo, bare comparatives | `docs/results/PHASE7-CONVERSATION-RECORD-2026-09-07.md`; `unit-conversation.json`; `builds/tmp/selftest/self-test-report.json` |
| 8 interaction | partial | partial, unchanged | `unit-interaction.json`, `unit-experience.json` |
| 9 breadth | INVALID (circular) | the circular test is retired to `tests/history/breadth` with a README saying why. In its place: nine unseen sentences scored on outcome with the expectations held back. Six of six supported cases right, three of three unsupported refused by name, nothing wrong | `PHASE9-ACCEPTANCE-UNSEEN-SENTENCES-20260907-report.json` |
| 10 application | debug UI | a product loop: one box where a sentence makes the thing and another sentence changes it, progress while it builds, questions answered, undo, hide and isolate. 20 in-engine checks | `builds/ue/spoken-stool-2/ui.png`, `P10_5`, `P10_7`, `P10_8` |
| 11 packaged application | no packaged app | a packaged unsigned Windows application, an installer, an uninstaller, a release manifest with a hash per file, and recovery proven by killing the running process | `PHASE11-PACKAGE-20260907-082042.json`, `PHASE11-CRASH-RECOVERY-20260907-081936.json` |

## What is still not built, plainly

1. **Breadth.** One object template. Everything else is refused by name. This is the largest gap between what
   exists and the vision, and no amount of polish on the stool closes it.
2. **Adding or removing parts by asking.** "add a backrest", "four legs please" — refused.
3. **Behaviour a person can ask for.** "make it wobble", "make the door open" — refused. Only the assembly
   sequence written by the template exists.
4. **An external language model.** `adapters/models` is empty; understanding is a deterministic grammar, by
   decision DR-002 and because no model credentials or local runtime exist on this machine.
5. **`libs/evaluation`, `apps/runtime-player`, `tools/migration`, `schemas/`** — named in the roadmap's directory
   structure, still empty or absent.
6. **Signing.** The package is unsigned.

## Rules this work followed

- Tests were written and frozen before the code that satisfies them, and every failed run is kept:
  `PHASE9-FAILED-RUN-…`, `PHASE11-FAILED-RUN-…`, `PHASE7-FAILED-RUN-…`. Three of those failures were mine to own:
  a breadth test fed its own answers, a crash test killed only the launcher and not the application, and a recovery
  comparison counted the deliberately generated stress parts.
- No check was changed to make a run pass. Where a premise genuinely stopped being true, the check was rewritten
  with the reason written beside it in the file: `P10_5` used to require that ordinary words be refused because no
  language model was configured; the application now reads ordinary words itself.
- Nothing was blocked on owner input, approval, a git commit, or the C: drive.
