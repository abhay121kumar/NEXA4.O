> **CORRECTED 2026-09-07: transactional staging only, not 4D synthesis. The first-preview time measured applying prepared transactions, not creation. See PROGRAMME-STATUS-CORRECTION-2026-09-07.md.**

# Phase 6 record: progressive 4D synthesis — VERDICT PASS

Gate: `docs/results/PHASE6-VERIFICATION-20260907-021633.json`, nine of nine checkpoints.
Suite: 12 of 12 test binaries. Synthesis itself: 18 checks pass, 2 detection controls both went red as required.

## What it does

A creation plan becomes world content in nine stages, coarse first: a bounding box you can see immediately, then
major systems, then the named parts and the links between them, then real shapes, materials, limits, motion, the
starting state, and finally remaining detail. Each stage is submitted as a transaction through a sink, so the same
synthesiser drives a plain transaction log in a test and the live kernel in the application. The creation library
names no kernel, no scheduler and no thread.

## Three rules the stages are built around

1. **Identity is created once.** A part gets its id in the stage that creates it and keeps it. Later stages add to
   it or change its properties. Refinement replaces the coarse box inside the same component rather than deleting
   the part and making a new one.
2. **The person outranks the machine.** Anything they changed while generation was still running is protected, and a
   later stage skips it and counts the skip.
3. **A failed stage costs only that stage.** A failure leaves the world content hash unchanged, records its cause,
   and does not mark the stage done, so the run resumes from exactly there.

## Checkpoints

| Checkpoint | Verdict | How it was decided |
|---|---|---|
| First preview within the workload limit | PASS | first coarse result in 0.11 ms against the tightest contract limit of 2 s |
| Refinement preserves entity identity | PASS | every plan key kept its id, the part count did not change, the coarse shape was replaced in place |
| User edits during generation are not overwritten | PASS | the edited value survived, neighbours were still refined, the skip was counted |
| A failed provider does not destroy completed work | PASS | injected failure left the content hash unchanged and the stage retriable |
| Synthesis can be resumed | PASS | state written out and read back finished the run and created nothing twice |
| All nine stages exist and run in order | PASS | nine outcomes recorded; materials, limits, motion, starting state and links all present |
| The new transaction operation is covered | PASS | refine by type keeps the component, undoes exactly, rejected when the type is absent |
| Dependency direction still one way | PASS | checker exit 0 |
| Synthesis does not depend on the runtime | PASS | no kernel, scheduler or thread named in the library |

The detection controls matter more than the checks. With the protection removed, the same user edit was overwritten
by synthesis, which proves the protection is what saved it and not luck. With a provider failure injected, the stage
reported its cause rather than failing silently.

## What the first preview means

The measured 0.11 ms is the cost of building and applying the bounding stage for a five-part plan through a
transaction log. It is not a claim about a five-thousand-part world or about the renderer. The contract limit it is
compared against is the tightest tier, 2 s for up to 50 parts. Larger tiers allow 5 s and 10 s.

## Defects found by the frozen tests

Three, all in code written for this phase, each caught before the phase could be claimed.

1. **The process died instead of reporting.** Plan components are plain JSON, the way a provider or a model emits
   them, while the stored property form is tagged. Decoding one as the other threw, and the exception escaped and
   terminated the test binary with an illegal instruction, losing all buffered output. Synthesis now accepts plain
   JSON, the tagged form, and a measurement written as a value with a unit. A malformed plan is now a rejected
   stage with the code `INVALID_PLAN_CONTENT`, never a crash.
2. **Links between parts were silently dropped.** A link can only be written once both of its ends have identity,
   and the ends were being created in the same transaction. A stage may now consist of two transactions where the
   second depends on identity the first creates. Re-running a stage that stopped part way repeats nothing, because
   both steps skip what already exists.
3. **A limit on a value that did not exist yet rejected its whole stage.** The plan puts limits before the state
   model, and a constraint whose path cannot be read counts as a violation. The limits stage now brings the value it
   names into existence first, at its planned starting value, unless the person has already set it.

## Gate defect found and fixed

The first run of the gate reported six false failures. PowerShell variable names are case-insensitive, so a loop
variable `$c` was overwriting the results object `$C`, making every summary field null. The gate now uses distinct
names and records the suite numbers it read, so a misread cannot look like a test failure again.

## What is not claimed

- Synthesis has not yet been driven from the Unreal adapter. It is proven against a transaction log, which is the
  same interface, but no screenshot of a synthesised world exists.
- The time and state stage sets the starting values that motion drives. Authoring a timeline with keyframes and
  events is Phase 8, and the transaction layer has no operation for it yet.
- Stage assignment is structural: top-level things, then their direct children, then everything deeper. That is
  deliberately not a judgement about which parts are important, which a capability provider could make better.
- The plan used in the tests is written by the test. No capability provider produces real plans yet.
