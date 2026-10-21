# N10 engineering plan: speed (Cycle 3, started 2026-10-19)

**Status, 2026-10-19: N10 APPROVED by the owner ("i approve N10") after their runs of 12:49 and 15:35; the open items are in the commit message and the record, section 10.** Before that, 09:52: steps 1-6 built and closed with evidence (record `docs/baseline/N10-SPEED-RECORD-2026-10-19.md`): cold run built at 527.5 s against the owner's 596 s, warm run built at 0.7 s with no model started; chain PASSED; step 7, the owner's own run and ruling, is open.** Two changes to section 3 made while building: the cache keys everything but the token allowance and stores the answer's own length (a tuned allowance throws no answer away), and the sizes allowance covers what the schema admits (46 tokens a size, measured on the first live run). (Earlier the same day: plan written.)

Owner, 2026-10-19: "N9 approve; start working on N10: first build the plan, do google search, and after the plan is
completed start executing; stop when the full development is working for N10." The rules of
`N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md` apply, with the programme's own rule for this checkpoint: **measure the
whole pipeline before changing anything**, and its pivot rule: if two attempts miss the same threshold without a newly
measured bottleneck, stop tuning and profile the complete pipeline. The frozen prompt, the contracts the model is
asked with, the evaluator and the model itself are not changed (standing rules).

## 1. Done when (roadmap and checkpoint programme)

Roadmap: "NEXA answers in under 0.2 s and shows a coarse first picture fast; a whole run is not 10 minutes of waiting."
Its three items: remember answers already checked (a cache); show the coarse thing first, refine behind it; measure the
whole pipeline before changing anything.

Programme (N10, Performance architecture), targets: acknowledgement under 200 ms; first honest semantic outline under
5 s where cached knowledge exists; first coarse visible proposal under 10 s; ordinary modification preview under 2 s;
interaction at least 30 FPS; selection response under 100 ms. Architecture: request anchor -> local knowledge/cache ->
minimal semantic proposal -> provider feasibility -> coarse construction -> background model refinement -> incremental
validation/regeneration. Rules: do not wait for six model passes before showing anything useful; do not show
unsupported geometry merely to meet latency; cache only validated graphs with model/knowledge/provider identities;
invalidate caches when any relevant version changes; use recorded fixtures for engineering loops; run the slow model
only at defined integration gates.

## 2. What was measured first (the owner's run of 2026-10-19, 07:29-07:47)

Machine: Intel i7-1355U (10 cores, 12 threads), 15.7 GB, no GPU. Model: qwen2.5-7b-instruct-q4_k_m through
llama-server, 8 threads, 4096 context, 4 slots. Source: `logs/app/run-nexa-app-20261019-072943.log`,
`logs/runs/20261019-073020/` (run log and ten transcripts), `logs/model/nexa-llama-server.log`.

| what | measured | target |
|---|---|---|
| prompt typed -> reply line on the card ("starting the local model...") | same second in the log; not measured to the millisecond (no stopwatch exists) | < 200 ms |
| model runtime start -> ready | 17.9 s | - |
| ten model calls, wall time | 593 s of the 596 s from prompt to built | - |
| of which prompt reading (2470 tokens at ~17 tokens/s) | ~150 s (25 %) | - |
| of which answer writing (1471 tokens at ~3.5 tokens/s) | ~425 s (72 %) | - |
| of which the last call (the one bounded relation question) | 17.5 s, then "no response (12030)": the request never reached the server (its log shows no task); the question stayed open | - |
| the two B3 answers (roles and sizes 491 tokens, materials 426 tokens) | 308 s (52 % of all model time); materials alone 134 s | - |
| first outline on the card (parts listed) | ~100 s after the prompt (18 s load + 15 s systems + 52 s parts + repairs) | < 5 s where cached |
| first coarse picture | the same ~100 s (the preview draws at the outline) | < 10 s |
| built and told so | 596 s (9 min 56 s; the card says "Took 9 min 35 s", the understanding's own clock) | "not 10 minutes" |
| "Make the first floor 50 cm taller." applied | within the same second in the log | < 2 s |
| frame rate while the model works | 20 fps (capped on purpose since N8: the cap gave the model more of the CPU, 65.8 s -> 35.5 s for one reading) | >= 30 fps |
| selection response | not measured | < 100 ms |

Reading of the numbers: 97 % of the wait is the model writing and reading tokens at a speed the CPU sets. The model, the
prompt and the contracts are frozen, so the time comes down by not asking the same thing twice (cache), by not
waiting for refinement before building (the materials pass is 134 s of a thing that already stands), by not reading
the same prompt prefix twice (the repair of a pass shares its system prompt), by not losing a call to a dropped
connection, and by threads only if a bench shows it. A cold run on this CPU cannot reach 5 s or 10 s: the runtime
alone takes 18 s to load. The programme says "where cached knowledge exists" for that reason, and this plan says so
plainly: the sub-10-second targets are met on a warm cache; the cold run is made shorter, not short.

What practice says (searched before this plan, not assumed): exact-match response caching keyed by every input that
can change the output (model identity and version, the full normalized messages, temperature, max tokens, schema),
with invalidation done by versioning inside the key, is the low-risk first step; semantic caching comes later, if at
all ([LLM cache strategies](https://mlflow.org/articles/llm-cache-strategies/),
[cache invalidation for LLM apps](https://www.respan.ai/articles/cache-invalidation-llm-apps),
[prompt caching explained](https://llmgateway.io/blog/prompt-caching-explained)). llama-server reuses a slot's KV
cache for the common prefix of a new request when the request asks for it (`cache_prompt`), with the reuse decided per
slot ([KV cache reuse with llama-server](https://github.com/ggml-org/llama.cpp/discussions/13606),
[prefix caching note](https://llama-cpp-ex.hexdocs.pm/007-prefix-caching.html)). On CPU, threads should match
physical cores, generation is memory-bound, and a draft model for speculative decoding may or may not help; measure
with llama-bench before deciding ([performance tuning](https://www.mintlify.com/ggml-org/llama.cpp/advanced/performance-tuning),
[CPU thread scaling](https://inventivehq.com/blog/cpu-thread-scaling-llm-inference),
[speculative decoding](https://www.mintlify.com/ggml-org/llama.cpp/inference/speculative-decoding)). For what a person
feels: 0.1 s is instant, 1 s keeps the flow of thought, 10 s is the limit of attention, and past that the system must
say what it is doing and when it expects to finish ([the three response-time limits](https://www.nngroup.com/videos/3-response-time-limits-interaction-design/),
[progress indicators for long AI work](https://www.uxtigers.com/post/progress-indicators)).

**Measured on 2026-10-19 08:27, after the plan (step 1, the thread bench):** llama-bench on the 7B, prompt 256 and answer
64 tokens, three repetitions, the machine otherwise idle:

| threads | prompt tokens/s | answer tokens/s |
|---|---|---|
| 6 | 14.5 | 3.69 |
| 8 (today's setting) | 17.0 | 3.69 |
| 10 | 18.3 | 3.40 |
| 12 | 19.1 | 4.04 |

Twelve threads answer a tenth faster than eight and read the prompt an eighth faster; ten is worse than eight. The
setting moves to 12 (`llama_cpp_config.hpp`) and the live run of step 6 checks that it holds beside the Studio.

## 3. The mechanism (one design, in the layers that exist)

- **Measure, as a product function.** `qa/tools/measure-run.py` reads a run's log and transcripts and writes the table
  above against frozen targets (`qa/tests/prompts/ACCEPTANCE-SPEED-TARGETS-v1.json`, hash recorded): acknowledgement,
  runtime load, every model call (prompt tokens and ms, answer tokens and ms, cached or not, error), first outline,
  first picture, built, each change, selection, frame rate. The Studio gains the three stopwatch lines it lacks:
  `NexaAck` (sentence in -> reply out, ms), `NexaSelect` (click -> card, ms), `NexaChange` (sentence -> world changed,
  ms). A thread bench (`llama-bench`, 6/8/10/12 threads) is recorded once; the thread count changes only if the
  bench says so.
- **An answer cache, exact match, as a decorator on the model interface** (`application/answer_cache.hpp`,
  `CachedModel : nexa::intent::IStructuredTextModel`): the key is a hash of the model identity (weights file name and
  size), the protocol version, the knowledge source name, the instruction, the user message, the schema, the token
  allowance and the temperature; a hit is verified against the full stored request text, so a hash collision can never
  return the wrong answer. One JSON file per answer under `builds/cache/answers` on D: (`NEXA_ANSWER_CACHE_DIR` moves
  it; `NEXA_ANSWER_CACHE=off` switches it off). Only usable answers are stored (the caller's validation still runs on
  every hit: the cache stores what the model said, never what NEXA concluded). A hit reports 0 s and writes a
  `-cached.json` note into the run's transcript folder, so a run's evidence shows what was asked and what was
  remembered. Invalidation is the key: a new model, protocol, knowledge source or contract text is a different key.
  Because every pass's request is a function of the earlier answers, a warm cache replays a whole understanding in
  seconds, and a changed later pass reuses the unchanged earlier ones.
- **The runtime starts on the first miss, not before.** The decorator takes an `on_miss` hook; the composition roots
  (Studio `NexaComposition.h`, CLI `nexa_cli.cpp`) start llama-server there. A fully cached run never loads the model:
  that is what makes the warm targets reachable and what lets the Studio's automation run the whole product path on a
  recorded fixture with no model (programme rule: recorded fixtures for engineering loops). The fixture is the owner's
  own run of 07:30, converted from its transcripts by `qa/tools/transcripts-to-cache.py` into
  `qa/tests/fixtures/answers/home-7b-20261019/`.
- **Prompt reuse and a dropped connection.** The client asks the server to reuse the slot's prefix (`cache_prompt`),
  which pays on every repair pass (the same system prompt). A call that failed before any byte came back is sent once
  more on a fresh connection (the 12030 of 07:40:28); a call that failed after the server began answering is not.
- **Build at the sizes milestone, refine behind.** The understanding already raises a `SizesReady` milestone when
  roles and sizes have landed, before materials. The Studio today draws a coarse preview there (sketch admission, no
  completion); it will now run the final build path on that snapshot (grounded completion from the knowledge store,
  Build admission) and, when it passes, build for real and say so. When the final understanding arrives (materials,
  the relation question), it is applied to the standing home as a difference through the N8 change path, so surfaces
  change and nothing is rebuilt; the saved understanding is the final one. If the milestone build is refused, today's
  preview path continues unchanged. "Took" becomes the time to the real build.
- **Interaction.** The frame cap while the model works moves from 20 to 30 fps (the programme's floor), and the live
  run's tokens-per-second is compared with the baseline; if the model loses more than a tenth of its speed, the cap
  goes back to 20 and the owner decides. Selection and changes are measured, not assumed.

## 4. The steps (done in order, each closed with evidence)

| step | lane | deliverable | done means (tests) |
|---|---|---|---|
| 1 | QA/DO | `measure-run.py` + frozen targets file; the three Studio stopwatch lines; the baseline table from the owner's 07:30 run; the thread bench record | the baseline table has every target row filled from the owner's run or marked "not measured, now instrumented"; the bench record exists under `third_party/ai_agent_debugging/evidence/n10/` |
| 2 | BE | `answer_cache.hpp` decorator, `on_miss` runtime start in both composition roots, the transcript note, `transcripts-to-cache.py` and the fixture from the owner's run | unit `answer_cache_tests`: a second identical call is not forwarded; a different allowance, identity, schema or text is; a corrupt file is ignored and rewritten; a same-hash different-text file is rejected; off switch; hit reports 0 s and the stored text; `application_tests` still green; CLI: `nexa understand` of the frozen prompt twice, the second with no runtime start and under 5 s to the outline |
| 3 | ML | `cache_prompt` and the one retry | the live run's transcripts show prompt ms lower on every repair pass than the baseline's, and the relation question answered (no 12030) |
| 4 | BE+FE | build at `SizesReady` through the final path; the final applied as a difference; "Took" to the real build | Studio automation P10_22 on the fixture cache, no model: the home is built before the materials answer is read; the final arrives and is applied as a difference (hash changes, pieces unchanged in count); the saved understanding is the final; the Steps tab shows the time to built |
| 5 | FE | cap 30 fps while the model works; `NexaSelect`/`NexaChange` stopwatches; P10_23 measures selection < 100 ms and a change < 2 s on the frozen home | P10_23 green; the live run's tokens/s within a tenth of the baseline, else the cap is restored and recorded |
| 6 | QA/DO | two live runs through the Studio harness (cold, then warm), measured by `measure-run.py` against the frozen targets; the chain; the N10 record | cold: built in less than the baseline with the same understanding accepted by the frozen evaluator; warm: outline < 5 s, picture < 10 s, built < 30 s, no runtime started; ack < 200 ms, change < 2 s, selection < 100 ms, fps >= 30 in both; chain PASSED; record written |
| 7 | owner | the owner's own run and ruling | theirs |

Dependencies: 2 waits on 1 (the measure tells what to compare); 3 and 4 wait on 2 (the fixture cache is how 4 is
tested without the model); 5 is independent after 1; 6 waits on all.

## 4b. Added on the owner's question (2026-10-19 11:40): logs, caching, memory as the big systems do them

| step | lane | deliverable | done means |
|---|---|---|---|
| 1b | FE+ML | the runtime line carries the machine's free memory, the model runtime's memory, the cache's counts per tier and the last pass's tokens/s; a `NexaCacheSummary` line ends every understanding; `measure-run.py` reads the memory figures | a live run's log shows `model_mem` rise at the start and fall when the runtime sleeps; the summary line is in the run log |
| 2b | BE | the answer cache in two tiers (in-process memory in front of the disk), each tier's hits counted; a disk cap with least-recently-used eviction and a touch on hit; `nexa cache-stats` | unit C6 (memory tier, disk tier, a new process), C7 (a cap of one byte keeps nothing and counts evictions; under the cap everything stays) |
| 3b | ML | the model runtime sleeps after idle seconds (`--sleep-idle-seconds`, `idle_sleep_s` 900, `NEXA_MODEL_IDLE_SLEEP_S`) and wakes on the next question | `model-idle-sleep-check.ps1`: with 40 s idle the runtime line shows the model's memory fall to a quarter or less, and the server's own log says it slept |

Sources read for this (record, section 7): tiered caches with per-tier hit counts and LRU on the slower tier; llama-server's
own idle sleep; Docker's model runner unloading after five idle minutes.

## 5. What is not N10

A GPU, a smaller or different model, a changed prompt, contract or evaluator; a semantic (fuzzy) cache; speculative
decoding (no draft model is on the machine, fetching one needs the owner's word, and CPU gains are unproven); the
packaged app's start-up (N11); the time the model needs to write a token.

## 6. Checkpoints the owner sees

Type the frozen prompt once: the reply is on the card at once, the outline within two minutes, the home standing in
well under the ten minutes of today, its materials arriving afterwards without a rebuild. Type it again: no model
starts, the outline is on the card in seconds and the home stands in seconds. Click a part: the card answers at once.
"Make the first floor 50 cm taller.": done before you look up. The Steps tab shows the measured time of every step. The
record `docs/baseline/N10-SPEED-RECORD-2026-10-19.md` lists the evidence.
