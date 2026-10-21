# N10 record: speed (built 2026-10-19, for the owner's ruling)

Status: APPROVED by the owner on 2026-10-19 ("i approve N10"), after their runs of 12:49 and 15:35 (sections 9 and 10). Built out 2026-10-19. Plan: `docs/roadmap/N10-ENGINEERING-PLAN-2026-10-19.md`.
Programme checkpoint: N10, "Performance architecture" (`OWNER-CHECKPOINT-PROGRAMME-2026-09-13.md`). Frozen targets:
`qa/tests/prompts/ACCEPTANCE-SPEED-TARGETS-v1.json` (SHA256 recorded beside it).

## 1. What was measured before anything changed (the owner's run of 07:29-07:47)

`third_party/ai_agent_debugging/evidence/n10/baseline-owner-20261019-0730/MEASURE.md`, read from the run's own log and
transcripts by `qa/tools/measure-run.py`:

| what | measured |
|---|---|
| ten model calls | 592.5 s of the 595.5 s from the prompt to the built home |
| prompt reading | 2470 tokens, 150 s (25 %), ~17 tokens/s |
| answer writing | 1471 tokens, 424 s (72 %), 3.3-3.7 tokens/s |
| the materials answer | 134 s for 426 tokens, and it named no material at all: the 7B wrote "uncertainties" as the material of every part and "unknown" as every shape ("0 of 7 parts given a material", the owner's run log) |
| first outline, first picture | 87.9 s after the prompt |
| frame rate while the model worked | 20 fps (the N8 cap) |
| the acknowledgement, a selection, a change | not measured then: no stopwatch existed; the three are instrumented now |
| the one call the owner's run lost | the closed reading of "i wanted intentionaly remove this ..." at 07:47:36: 17.5 s, then "no response (12030)", the request never reached the server |

Thread bench (`thread-bench-20261019-082707.md`, llama-bench, machine otherwise idle): 6 and 8 threads 3.69 tokens/s,
10 threads 3.40, 12 threads 4.04 for the answer; 14.5 / 17.0 / 18.3 / 19.1 tokens/s for the prompt.

## 2. What a person can now do, in plain words

- Type the frozen prompt once: the reply is on the card at once (measured in milliseconds, in the log as `NexaAck`);
  the home is built the moment the sizes and roles have landed, before the materials are asked for, and the card says
  "built" then; the materials and the open relation question arrive afterwards and are applied to the standing home
  without a rebuild ("The rest of the answer arrived: ...").
- Type it again (or any sentence whose answers NEXA already has): no model starts, every pass is answered from the
  answer cache, and the home stands in seconds. The CLI does the same (`nexa understand` twice).
- Click a part, change a floor: measured against the programme's clocks (100 ms, 2 s) in the log and the tests.
- The model runtime now uses 12 threads (measured best on this machine) and reuses a slot's prompt prefix; a call lost
  to a dropped connection is sent once more.

## 3. How (one design)

- **Measure:** `qa/tools/measure-run.py` (log + transcripts -> table against the frozen targets); `NexaAck`,
  `NexaSelect`, `NexaChange ... ms` stopwatch lines in the Studio.
- **Answer cache:** `backend/libs/application/include/nexa/application/answer_cache.hpp`, a decorator on the model
  interface keyed by model identity, protocol, knowledge source, instruction, user message, schema, token allowance
  and temperature, verified against the full stored request on every hit; one file per answer under
  `builds/cache/answers` (D:); `NEXA_ANSWER_CACHE_DIR`, `NEXA_ANSWER_CACHE=off`. The runtime starts on the first miss
  (`on_miss`), in both composition roots (`NexaComposition.h`, `nexa_cli.cpp`). A hit leaves `cached-NNN.json` in the
  run's transcripts. `nexa cache-from-transcripts` turns a run's transcripts into a cache: the owner's own run is the
  recorded fixture `qa/tests/fixtures/answers/home-7b-20261019` (9 answers; its `fixture.json` carries the identity and
  the source).
- **Prompt reuse and the retry:** `llama_cpp_client.hpp` sends `cache_prompt: true` and resends once a call that
  failed before any byte came back.
- **Build at the sizes milestone, refine behind:** `nexa_application.hpp` derives the role relations the moment the
  roles land (before the sizes milestone, where they were derived after the materials before; the result is the same);
  `NexaProjectionSubsystem.cpp` builds the first sizes milestone through the final path (completion from the knowledge
  store, Build admission) and, when the final answer lands, applies it as a difference (`RefineByDiff`, the N8 change
  path), folding the refinement into the first revision so "take that back" has nothing to take back; a refused
  milestone leaves today's preview path untouched.
- **Interaction:** the frame cap while the model works is 30 fps (was 20); `llama_cpp_config.hpp` threads 12.

## 4. Tests

| what | where | result |
|---|---|---|
| answer cache: second identical call remembered; allowance, text, schema, model, source, protocol each in the key; damaged file replaced; same-hash other-text rejected; off switch; failed answer not stored; runtime hook once and its failure the call's failure; default folder | `qa/tests/unit/answer_cache_tests.cpp` C1-C5 | unit_answer_cache Passed (native 55 of 55 at 08:45) |
| CLI warm replay of the frozen prompt from the fixture | `nexa understand` with `NEXA_ANSWER_CACHE_DIR` at the fixture | 9 answers from the cache, 0 from the model, runtime not started, whole understanding in 1 s (`logs/runs/20261019-084623`) |
| Studio: the recorded run replays with no model (paced at 0.4 s an answer so it keeps its shape), builds at the sizes milestone, takes the rest as a difference, saves the final; ack < 200 ms, selection < 100 ms, change < 2 s | `NexaExperienceTests.cpp` P10_22 | Success 09:04: ack 5.5 ms; 9 answers from the cache, 0 from the model, no runtime; built at the milestone 3.2 s into the understanding, planned and admitted in 16 ms; the rest applied as a difference in 8 ms with 0 changes (the 7B named no material); 128 pieces before and after; select 0.0 ms; change 4 ms |
| Studio: 40 selections each < 100 ms, ack < 200 ms, change < 2 s, clock rests at the end | P10_23 | Success 09:32: worst selection 0.0 ms over 40 clicks, ack 12.1 ms, change 6 ms |
| the full chain | `devops/build/friday-chain.ps1` | PASSED 09:36 (section 6) |
| live cold run and live warm run through the Studio, measured | `live-speed-run.ps1` + `measure-run.py` | two of each; section 6 |

## 5. What is not done (for the owner to decide)

- The cold run is model-bound: the runtime loads in 18 s and the 7B writes 3.3-4 tokens a second; no cold figure can
  reach 5 s or 10 s. The warm figures do. The plan says so and the programme's wording ("where cached knowledge exists")
  allows it.
- The materials pass returns nothing usable for the home on this 7B (every material "uncertainties"). It now runs
  behind the standing home, so it costs no waiting, but the prompt and the model are frozen and were not changed.
- A semantic (fuzzy) cache, speculative decoding, a different model: not N10.

## 6. Live runs through the Studio, measured (`live-speed-run.ps1`, `measure-run.py`)

**Cold run 1, 09:05 (`evidence/n10/live-cold-20261019-090545`):** ack 9.3 ms; runtime ready in 14.9 s; outline and first
picture at 96 s; the home built at the sizes milestone 725 s into the understanding (planned and admitted in 47 ms)
while the materials pass ran another 90 s behind it (the final answer at 815 s, applied as a difference in 15 ms,
0 changes, 128 pieces kept); the change 14 ms; frame rate while working 28-29 (cap 30). Slower than the owner's 596 s,
and the log says why: the sizes answer used the schema's full twelve sizes, ran to 680 tokens over the 520 allowed,
was cut off (176 s lost), asked again with double the room (209 s) and repaired twice (41 s). Two fixes followed:
the sizes allowance now covers what the schema admits (46 tokens a size, measured), and the cache keys everything but
the allowance, storing the answer's own length so a tuned allowance throws no answer away. The model wrote 3.26
tokens/s on average against 3.54 in the owner's run (12 threads and the 30 fps cap together; within the plan's tenth,
no gain shown beside the Studio; the bench's gain stands for an idle machine).

**Warm run 1, 09:22 (`live-warm-20261019-092217`):** ack 3.8 ms; outline 0.0 s; first picture 0.5 s; 8 of 9 answers
from the cache; one miss - the sizes pass, because the cold run's cut-off answer had been stored under the doubled
allowance and the first key format included the allowance - so the runtime started and the home stood at 199 s; the
change 12 ms. The fix above is exactly for this miss; cold run 2 and warm run 2 below are its evidence.

**Cold run 2, 09:37 (`live-cold-20261019-093735`), the final code:** ack 5.7 ms; runtime ready in 17.1 s; outline and
first picture at 89 s; the sizes answer again used all twelve sizes (630 tokens) and this time fitted its room: no
cut-off, no re-ask; **the home built at the sizes milestone 527.5 s into the understanding** (planned and admitted in
32 ms) - 68 s less than the owner's 596 s with the same frozen prompt, the same model and a longer answer - while the
materials pass ran behind it (applied as a difference in 24 ms, 0 changes, 128 pieces kept); the change 13 ms; frame
rate while working 29 (cap 32); the model wrote 3.2 tokens/s on average (owner's run 3.54: 9 % less, within the plan's
tenth, with 12 threads and the higher frame cap both in; the bench's gain of 12 threads did not show beside the Studio).

**Warm run 2, 09:50 (`live-warm-20261019-095033`), on cold run 2's cache:** ack 4.5 ms; outline 0.0 s; **the home stood
at 0.7 s**, all 9 answers from the cache, **no model runtime started**; the change 17 ms; frame rate with the home
standing 32.

**The targets, as measured (`measure-run.py`):**

| target | limit | cold run 2 | warm run 2 |
|---|---|---|---|
| acknowledgement | <= 200 ms | 5.7 ms | 4.5 ms |
| first honest outline (warm) | <= 5 s | 89 s (cold, model-bound) | 0.0 s |
| first coarse picture (warm) | <= 10 s | 89 s (cold) | 0.7 s (the home itself) |
| built (warm) | <= 30 s | - | 0.7 s |
| built (cold), less than the owner's 596 s | <= 596 s | 527.5 s | - |
| a change applied and drawn | <= 2 s | 13 ms | 17 ms |
| frame rate while the model works | >= 30 | 29 (cap 32; 28-29 at cap 30) | - |
| frame rate with the home standing | >= 30 | - | 32 |
| selection | <= 100 ms | 0.0 ms worst of 40 (P10_23); the live harness clicks nothing | same |
| runtime started on a warm run | 0 | - | 0 |

One target is not reached as written: the frame rate while the model works reads 29 against a floor of 30, with the
cap at 32 (the engine's cap yields a frame or two under it). Raising the cap further takes CPU from the model, which
already wrote 9 % slower than in the owner's run; the owner decides which they want (one number,
`NexaProjectionSubsystem.cpp`, two sites).

**Chain** `logs/build/friday-chain-20261019-093608.md`: PASSED - native 55 of 55 suites, dependency contract 151 files
and 0 violations, Studio build exit 0 and automation 36 of 36.

## 7. System design pass (the owner's question of 2026-10-19: logs, caching, memory)

What the big systems do, checked before designing (not assumed): a cache in tiers - an in-process tier for raw speed
in front of a shared or disk tier, each tier's hits and misses counted apart, the slower tier sized and shedding its
least recently used entries ([L1 cache design](https://oneuptime.com/blog/post/2026-01-30-l1-cache-design/view),
[layered L1/L2 pattern](https://stackharbor.com/en/knowledge-base/cache-layered-l1-l2-pattern/),
[Netflix EVCache](https://github.com/netflix/evcache/wiki), [how Netflix keeps you streaming with caching](https://okoone.com/spark/product-design-research/how-netflix-keeps-you-streaming-with-smart-caching));
a model that leaves memory when idle and reloads on the next request, as llama-server itself offers
(`--sleep-idle-seconds`, [llama-server](https://huggingface.co/datasets/ping98k/llama-cpp-server-doc-qa/viewer/default/train?p=8))
and as Docker's model runner does after five idle minutes
([Docker forum](https://forums.docker.com/t/persist-ai-model-runner-llama-server-exe-for-more-than-5-minutes/149380));
and observability that reports the whole machine, not one process.

What NEXA had already: the company log format with a per-process day file and a per-run file (N7), and a runtime
line every 5 s while the model works and every 60 s idle with this process's CPU, memory, threads and frame rate
(`NexaRuntime:`). What it lacked, and now has:

- **Observability.** The runtime line also carries the machine's free memory, the model runtime's own memory
  (`model_mem`), the cache's counts (memory hits / disk hits / asked of the model) and the last pass's tokens per
  second. At the end of every understanding a `NexaCacheSummary` line says what the cache did and holds.
  `measure-run.py` reads the model's peak memory and the machine's lowest free memory into its table.
- **Caching in tiers.** The answer cache is now an in-process memory tier in front of the disk tier: a repeat within a
  process reads no file; a new process reads the disk once and then memory. Each tier's hits are counted apart. The
  disk tier has a cap (`NEXA_ANSWER_CACHE_MAX_MB`, 256 MB) and sheds its least recently used answers first, a hit
  touching the answer it used. `nexa cache-stats` shows what the folder holds. Keys carry every identity that can
  change an answer (invalidation by versioning, as before), and the token allowance is a ceiling, not a key.
- **Memory management.** The model runtime is started with `--sleep-idle-seconds` (`idle_sleep_s`, 15 minutes by
  default; `NEXA_MODEL_IDLE_SLEEP_S`; 0 keeps it resident): after that idle time its weights leave memory (about
  4.4 GB here) and the next question wakes it, paying the load time once more. The runtime line shows the memory fall
  and rise; `model-idle-sleep-check.ps1` is the check (section 8).

**Evidence (12:19-12:27):** chain `logs/build/friday-chain-20261019-121920.md` PASSED (native 55 of 55 with the two tier
tests C6 and C7, dependency 151 files and 0 violations, Studio 36 of 36, P10_22 among them). `model-idle-sleep-check.ps1`
with 40 s of idle (`logs/app/idle-sleep-20261019-122249.log`): the runtime started "asleep after 40 s idle", answered a
reading in 36.2 s, then the runtime line read `model_mem=5639 MB free=1505 MB`, and after the idle time
`model_mem=13 MB free=7691 MB`; the server's own log: "entering sleeping state". The cold run's cache folder:
`nexa cache-stats` reads 9 answers, 33 KB of a 256 MB cap.

Not changed, and why: the Studio's actors are spawned per piece (128 for the home) and pooled by nothing - at this
scale the cost is nil, and a pool would be design for a problem not measured; the per-run transcripts and logs are
kept, not pruned, because they are the evidence the owner reads.

## 8. For the owner

Type the frozen prompt once and watch the Steps tab: the home stands when the sizes land (around 9 minutes on this
machine), the materials arrive afterwards without a rebuild. Type it again in a new window: the home stands within a
second and no model starts (the log says "Answer from cache" nine times and no "Starting the model runtime"). Click
parts; say "Make the first floor 50 cm taller." The commit message is in
`third_party/ai_agent_debugging/scratch/n10/commit-message.txt`; nothing was committed. Your own answer cache fills
under `builds/cache/answers` from your first run on; `NEXA_ANSWER_CACHE=off` switches it off for a comparison run.

## 9. The owner's run of 19 October, 12:49-13:04, compared with its log

`logs/app/run-nexa-app-20261019-124945.log`, measured into `evidence/n10/owner-20261019-1249/MEASURE.md`. The first run
of the new code on the owner's machine, so a cold run: the answer cache was empty and is now filled (9 answers in
`builds/cache/answers`).

| what | the log says |
|---|---|
| the reply after the prompt | 12.4 ms |
| the model runtime | started on the first miss, 12 threads, "asleep after 900 s idle", ready in 19.4 s |
| the sizes answer | 640 tokens in 232 s, within its room: no cut-off, no re-ask |
| the home stood | at the sizes milestone, 549.7 s after the prompt (the owner's morning run: 596 s), planned and admitted in 41 ms, while the materials pass ran 106 s more behind it |
| the rest of the answer | applied as a difference in 18 ms, 0 changes; `NexaCacheSummary: 0 from memory, 0 from disk, 9 asked of the model; 9 answers on disk, 32 KB` |
| the machine | free memory fell to 265-290 MB while the model worked (the runtime held 5.5-5.7 GB, the Studio 1-2 GB); the model wrote 2.9-3.2 tokens/s. That is memory pressure, not NEXA's code: fewer other programs open, or the idle sleep that now frees those 5.6 GB, is the remedy |
| frame rate | 29-31 while working, 45-57 with the home standing |
| the chimney | "add chimini" asked where; "add a chimni on the roof" got the spelling; "add a chimney on the roof" added it in 21 ms; a click on it answered in 0.7 ms |
| "remove the roof", "why" | refused with the reason, as N8 does |
| the window closed | at 13:04:33, mid-nothing: "stop requested - the window was closed", clean |

Three gaps the run shows, all in NEXA's answers, fixed the same day:

- **"yes" to NEXA's own example** ("Where should it go? For example: add a chimini on the Roof." - "yes") was answered
  "I do not know the word yes". Now "yes", "ok", "sure", "do it", "go ahead" take the sentence NEXA offered, as the
  button does, and say so ("Taking that as ..."); the where-question offers its example as that sentence; with nothing
  offered, "yes" is told there is nothing to say yes to. Studio test P10_24 walks the owner's own chain: "add chimni",
  "yes" (the typo is caught), "ok" (the chimney stands) - Success 13:33. A word three letters from any part NEXA knows
  ("chimini") is not a misspelling to NEXA: it is added as a part of that name, as N8 allows; the spelling help reaches two
  letters, which caught the owner's "chimni".
- **"add window 2"** was read as a part called "window 2" and made one of it. A number after the thing is now its count,
  the same as "add 2 window" (the owner's N8 sentence); "window a" and "window one" stay what they say. Unit P1b, green
  13:32; in the Studio: "Added 2 windows in the Walls. There are now 10 windows."
- **"0 of 10 parts given a material"** in the card now reads "the model named no material for any part, so the surfaces
  stay as NEXA chose them".

Chain on the final code, 13:34 (`logs/build/friday-chain-20261019-133424.md`): PASSED - native 55 of 55, dependency contract
151 files and 0 violations, Studio automation 37 of 37.

## 10. The owner's run of 15:35 and what it found in me

"add windows 2" was applied in the Walls on a two-floor, four-sided home without asking which floor or side; "add 2
window at 1st floors" and "add 2 window at 2nd floor" were read as the part named Floors and put on the Ground Floor,
twice. Not N10, and not fixed here: the owner's rule stands written in `N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md`
(2026-10-19 section) - where a sentence does not say where or how many, NEXA asks; it never fills the gap to be fast.
My P1b test asserts the guess and is the first thing to change when that work starts. Listed as open in the commit
message.

