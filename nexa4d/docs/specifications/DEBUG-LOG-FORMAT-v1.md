# NEXA debug log format v1 (2026-09-27)

Owner rule: a NEXA log must be readable the way the company's TangoEye logs are. When a person opens any log file
they must be able to see which process wrote it, when it started and ended, and for every line: when, how serious,
where in the code, and what happened in plain words. This document is the contract; `backend/libs/foundation/include/
nexa/foundation/logger.hpp` is the implementation; `qa/tests/unit/logger_tests.cpp` pins it.

## 1. The line

```
27-09-2026 00:38:20 | Info | 214 | nexa_application.hpp | understand | Pass B1 (systems) begin : max 400 tokens
dd-mm-yyyy HH:MM:SS | level | line | file (no path)     | function   | message
```

Identical to the company's `LogTextFormatter`: `dd-MM-yyyy hh:mm:ss | Level | lineNo | file | function | message`.
The function is its last `::` segment; the file is its name without a path. Levels: `Debug`, `Info`, `Warning`,
`Error`, `Critical`. Lines end with CR LF.

## 2. The files

| file | who writes it | what it holds |
|---|---|---|
| `logs/cli/nexa-cli<ddmmyyyy>.txt` | the `nexa` command line | every run of the day, each with a Created/Ended banner |
| `logs/app/nexa-studio<ddmmyyyy>.txt` | NEXA Studio (the projection subsystem, the panel, the game mode) | the same lines that go to Unreal's own log, in this format |
| `logs/runs/<stamp>/nexa-run.txt` | whichever process runs an understanding | only that run's lines, beside its raw transcripts |
| `logs/model/nexa-llama-server.log` | the llama.cpp runtime | its own format; NEXA cannot change it, and does not try |

The company keeps one file per process per day (`tangoeye18092026.txt`) and one per stream
(`tangoeye_<stream>_18092026.txt`); NEXA keeps one per process per day and one per understanding run. Every file begins
with the company's banner (`Created: yyyy.mm.dd HH:MM:SS`) and ends with `Ended:`.

## 3. What a line must say

Written for a person who did not write the code:

- **What started and with what**: `Pass B1 (systems) begin : max 400 tokens, prompt "Create a small two-storey family home..."`.
- **What came back**: `Pass B1 (systems) end : 47.2 s, 612 tokens, 3 systems (structure, envelope, services)`.
- **What was decided and why**: `Construction provider chosen : storey-envelope, because the plan requires construction.storey-stack/v1`.
- **What failed and what happens next**: `The model's answer was cut off at 800 tokens; asking once more with 1600`.
- **Refusals with their reasons**, one line per reason, so a person sees the same words the screen shows.
- Numbers carry units (`s`, `tokens`, `parts`, `m`). No bare identifiers unless the sentence explains them.
- Begin/end pairs (`NEXA_LOG_SCOPE`) around every stage: understanding, each model pass, planning, admission, each
  synthesis stage, a modification, so a reader can find where time went and where a run stopped.

Levels (a stop by the person is `Info`, never an Error - the log must not read as a crash when the window was closed; a cut-off answer that is asked again is a `Warning`): `Info` for the normal path; `Debug` for values a developer wants (argument lists, sizes, ids); `Warning` for
something the run survived (a repair, a default assumed, a pack not found); `Error` for something the run could not
do (the runtime did not answer, admission refused); `Critical` for a state the process cannot continue from.

## 4. Rules

- Logging never changes behaviour: a line that cannot be written is dropped silently; nothing waits on the log.
- The macros capture the call site: `NEXA_LOG_INFO("...")`, `NEXA_LOG_WARNING`, `NEXA_LOG_ERROR`, `NEXA_LOG_DEBUG`,
  `NEXA_LOG_CRITICAL`, `NEXA_LOG_SCOPE(name, "what")`.
- The CLI prints every line it logs; the Studio forwards every line to `UE_LOG` as well. One source, two surfaces.
- `NEXA_LOG_DIR` moves the whole `logs/` root for a run; nothing else about the format changes.

## 5. Checkpoints for bringing the product's logging up to this format

| checkpoint | scope | proof (2026-09-27) |
|---|---|---|
| CP0 | this logger, its test, this document | `unit_logger` 15 checks green, native 48/48 |
| CP1 | the CLI: process file, every command's begin/end, every printed line also logged with its call site | `nexa build` on the stool fixture: `logs/cli/nexa-cli27092026.txt`, Created banner, `Command 'build' begin ... end : 0.0 s, exit code 1`, Ended banner |
| CP2 | the pipeline: understanding passes, model requests and runtime start/stop, planning selection and gate, admission, synthesis stages, amendments | the same fixture through `build` then `amend`: gate NOT PASSED with the missing item as Warning, admission refused as Error with the reason, amendment applied, gate PASSED, admission accepted, ten synthesis stages; then one 7B run for the pass and runtime lines with its run file |
| CP3 | the Studio: process file opened by the plugin module, all 61 Unreal log calls routed through the logger (`NEXA_UE_LOG`) and forwarded once to UE_LOG, a run file per understanding | an off-screen Studio run building the amended stool: `logs/app/nexa-studio27092026.txt`, 32 lines from `StartupModule` to `ShutdownModule` with the backend's planning and admission lines between them |
| CP4 | records: this document, README, memory | this section |

## 6. A page of a real file

```
----------------------------------------------------------------------
 Created: 2026.09.27 12:24:08
----------------------------------------------------------------------
27-09-2026 12:24:08 | Info | 705 | nexa_cli.cpp | main | Executing main function : nexa command line, log file D:\...\logs\cli
exa-cli27092026.txt
27-09-2026 12:24:08 | Debug | 707 | nexa_cli.cpp | main | Command line argument 1 : build
27-09-2026 12:24:08 | Info | 710 | nexa_cli.cpp | main | Command 'build' begin
27-09-2026 12:32:54 | Info | 347 | planning_service.hpp | plan | Construction provider selection : Supported - primitive-concept can construct this: ...
27-09-2026 12:32:54 | Info | 359 | planning_service.hpp | plan | Construction gate (coarse arrangement of sized, connected parts) : NOT PASSED, 4 present, 1 missing
27-09-2026 12:32:54 | Warning | 361 | planning_service.hpp | plan | Construction gate missing : no size is known for 'legs'; say how big it is, for example: make the legs 40 cm long
27-09-2026 12:32:54 | Error | 74 | construction_admission.hpp | admitConstruction | Admission : refused, 1 reason(s); the current world is kept
27-09-2026 12:32:54 | Info | 710 | nexa_cli.cpp | main | Command 'build' end : 0.0 s, exit code 1
----------------------------------------------------------------------
 Ended: 2026.09.27 12:24:08
----------------------------------------------------------------------
```

Not covered yet, on purpose: the llama.cpp runtime's own file keeps its own format; the Studio's Slate panel and the
world-level conversation (`Conversation::say`) log nothing of their own beyond what the subsystem already says; the
per-run file in the Studio is opened only when a transcript folder exists, and a second understanding in the same
session appends to the same run file.

No code logic changes at any checkpoint: only lines added, and existing print or UE_LOG lines rerouted through the
logger so they keep appearing where they did.
