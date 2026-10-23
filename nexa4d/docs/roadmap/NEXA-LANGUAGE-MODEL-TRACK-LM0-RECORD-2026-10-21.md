# NEXA language-model track, step LM0: training readiness, the first task, its data and the base model's baseline

This is the owner's instruction of 2026-10-21. It asks for two model tracks, kept apart. The numerical learner stays as it is (L1). This record covers the second track: a NEXA-specific local language model.

The NEXA vision is unchanged. N11 is unchanged: this track is recorded beside it, and its definition is not changed by this work.

## 1. Training-readiness audit (read-only)

Nothing was downloaded, installed or bought. Every fact below was read on this machine on 2026-10-21. The commands and scripts are in `third_party/ai_agent_debugging/scratch/lm-audit/`.

| question | what is on this machine |
|---|---|
| hardware | 13th Gen Intel Core i7-1355U: 10 cores (2 performance, 8 efficiency), 12 threads, 1.7 GHz base. 15.7 GB RAM, of which about 5 GB was free during the audit. Intel UHD Graphics only: no CUDA GPU. Disk free: C: 5 GB, D: 14 GB, E: 20.6 GB |
| language-model weights | two files only, both quantized for inference: `D:\personal project\NEXA-3\.toolchain\models\qwen2.5-7b-instruct-q4_k_m.gguf` (4466 MB) and `qwen2.5-3b-instruct-q4_k_m.gguf` (2007 MB). GGUF v3, `general.file_type` 15 = Q4_K_M, architecture qwen2. No safetensors, PyTorch or other trainable checkpoint of any language model on D: or E:, and no Hugging Face cache. The other model files found are Whisper speech models (`ggml-*.bin`) and ONNX vision models |
| licences | 7B: the file states `general.license = apache-2.0` (Qwen2.5-7B-Instruct, imatrix-quantized). 3B: **the file states no licence**. The upstream Qwen/Qwen2.5-3B-Instruct is tagged `qwen-research`, the Qwen Research License Agreement of 2024-09-19, which is for research and non-commercial use ([Hugging Face](https://huggingface.co/Qwen/Qwen2.5-3B-Instruct/blob/82f42baa094a9600e39ccd80d34058aeeb3abbc1/vocab.json); third-party summary at [hub.hippius.com](https://hub.hippius.com/models/dubs/qwen2-5-3b-instruct/v1)) |
| inference runtime | llama.cpp release binaries in `D:\personal project\NEXA-3\.toolchain\llama.cpp` (build b9964): `llama-server`, `llama-cli`, `llama-quantize`, `llama-perplexity`, `llama-imatrix`, `llama-gguf-split` and others. **No `llama-finetune` and no `llama-export-lora`** in this release |
| llama.cpp training upstream | its `examples/training` says fine-tuning is technically functional for FP32 models on limited hardware and is very much work in progress; it is full fine-tuning of an FP32 model, not an adapter on a quantized one ([github.com/ggml-org/llama.cpp examples/training](https://github.com/ggml-org/llama.cpp/tree/master/examples/training)). It would also need the source to be downloaded and built |
| Python stacks | C:\Python313: torch 2.11.0, safetensors 0.7.0, numpy 2.2.6, onnxruntime, openvino, scikit-learn; no transformers, no peft. `E:\personal_project_2.o\baby_ai\.venv` (another project): torch 2.13.0+cpu, transformers 5.14.1, tokenizers, safetensors; **no peft, no accelerate, no datasets, no gguf**. NEXA's own venv (`D:\personal project\NEXA\.venv`) and the others hold numpy only |
| an existing local workflow that can train an adapter | **none**. No trainable weights, no adapter library (peft), no llama.cpp fine-tuning tool, and no GPU. A 7B adapter cannot be trained here at all: its bf16 weights alone (about 15 GB) exceed the free memory |

**Verdict.** No suitable local training path exists. As the instruction says for this case, this step finishes the data and evaluation mechanism, runs the unchanged base model, and names exactly what the next approved step needs (section 6). It attempts no training of any kind.

## 2. The first bounded task: `nexa.change-proposal/v1`

`machine-learning/language/README.md` defines it.

**Input.** One sentence about the thing that stands, and its context: floors, parts with ids, what each is in or on, the last change, and what NEXA said last.

**Output.** One proposal, with every value chosen from closed lists built from the context:
- the **intent**;
- the **entity**: part, count, storey and side;
- the **relationship**: host and relation;
- the size or shape asked for;
- the **uncertainty**: `missing`, what must be asked rather than guessed;
- the **provenance**: `said`, the fields the person's own words state.

**Authority.** A proposal never changes anything. NEXA's reader, validator, planner and admission decide, as they already do for the local model's closed reading.

## 3. The data

These are the owner's own sentences, read from the packaged-Studio run logs: 13 sessions from 2026-10-02 to 2026-10-21.

- **Examples.** 109 examples: 67 train, 14 validation, 28 frozen test. Contexts are rebuilt with NEXA's own CLI, 107 of them.
- **Split.** By session (the source) and by subject, never by row. The second subject, the two-floors house, is in the test split only. 7 sentences repeated from an earlier split were removed.
- **Labels.** 109 labels, each with its provenance:
  - `owner_ruled`: the owner's frozen acceptance files and recorded rulings.
  - `owner_confirmed_next`: the owner's own next sentence confirms the meaning.
  - `agent_drafted`: the AI agent's reading.
- **Not reviewed yet.** No label has yet been reviewed by the owner as a structured proposal, and no label comes from NEXA's rules or planner.
- **Files.** `machine-learning/language/data/` holds `examples-v1.jsonl`, `labels-v1.json`, `split-v1.json`, `sessions-v1.json` and `contexts/`.
- **What the data cannot show.** All sessions are about one kind of thing, a home. The test split cannot show whether anything generalises to other things.

## 4. The base model's baseline on the frozen test split

`machine-learning/language/tools/eval_base_model.py` produced both runs. The setup:

- The unchanged models were run through the product's own runtime: llama.cpp build 9964 (22b69b6e9), `-c 4096 -t 12 --jinja --no-warmup`.
- Decoding: temperature 0, seed 1, strict JSON schema with enums drawn from each example's own context.
- The same data for both models: examples sha256 `fc61a2da717be2c5...`, labels sha256 `95e8516dcba183b5...`.
- Kept for every example: the request, the context, the exact messages and schema sent, the raw answer, the parsed proposal, the expected one, and each field compared.

| | Qwen2.5-7B-Instruct Q4_K_M | Qwen2.5-3B-Instruct Q4_K_M |
|---|---|---|
| results | `docs/results/language/lm0-20261021-234932-7b-test` | `docs/results/language/lm0-20261022-000823-3b-test` |
| model file sha256 | `65b8fcd92af6b4fe...` (4 683 074 240 bytes) | `626b4a6678b86442...` (2 104 932 768 bytes) |
| load, total time | 22.5 s; 1124 s for 28 (median 38 s an answer) | 4.4 s; 611 s for 28 (median 21 s) |
| valid JSON, valid against the schema | 28 of 28, 28 of 28 | 28 of 28, 28 of 28 |
| every scored field right | 0 of 28 | 0 of 28 |
| intent / part | 0.71 / 0.71 | 0.64 / 0.64 |
| storey / side | 0.89 / 0.96 | 0.32 / 0.54 |
| count / host / amount | 0.54 / 0.36 / 0.64 | 0.54 / 0.07 / 0.18 |
| measure / direction / shape | 0.82 / 0.82 / 1.00 | 0.46 / 0.54 / 0.57 |
| `missing` (the uncertainty) / `said` (the provenance) | 0.32 / 0.14 | 0.07 / 0.00 |
| **sentences that need a question (4)** | **listed what was missing in 4 of 4; guessed in 0** | **guessed a floor and a side in 4 of 4** |

**What the numbers say.**
- The 7B keeps to the owner's ask-not-guess rule on the four sentences that need it: "add door in back", "add bathroom", "add door", "add two window". It also reads floors and sides well.
- What it misses most is NEXA's own convention: fill only what was said. It puts in the Walls as host, a count of 1 and an amount nobody said. It lists `missing` fields that nothing needs.
- It does not use what NEXA said last. "ground flor" and "ground floor", answering NEXA's floor question, were not read as completing the bathroom.
- It does not recognise a phrase being taught ("take back means ... undo").
- The 3B guesses where it should ask, and once repeated one value six times in an open list.

**What the numbers do not say.**
- The labels are the AI agent's drafts. None has been reviewed by the owner.
- The test split happens to hold no `owner_ruled` label (those sessions fell in train and validation).
- So these numbers measure agreement with a convention the owner has not yet ruled on. They are a baseline of the mechanism, not evidence of quality.
- Some disagreements may be the labels' to change, for example whether "add door" means a count of 1. That is part of the review.

## 5. Modules and the direction of dependency

The table in `machine-learning/language/README.md` lists the modules:
- the numerical learner: `backend/libs/learning` and its application adapters;
- the language model: `machine-learning/language`, the runtime in `machine-learning/models`, and the closed seam in `application/closed_reading.hpp`;
- the planner: `planning` and `creation`;
- the validator: `knowledge` validator, admission, gate.

Each entry gives the module's job, what it depends on, and what it never depends on.

No C++ module includes the language track. The planner depends on neither model. The validator and the admission are the only gate to a change. The dependency checker passed with 0 violations (the chain in `docs/baseline/OWNER-RUN-2026-10-21-2228-RECORD.md`).

## 6. What the next approved step needs (none of it is on this machine)

1. **Trainable weights**, with a licence the owner accepts. Any one of:
   - **Qwen2.5-1.5B-Instruct**, Apache-2.0, about 3.1 GB in bf16 safetensors. Likely to train a LoRA adapter on this CPU within hours.
   - **Qwen2.5-0.5B-Instruct**, Apache-2.0, about 1 GB.
   - **Qwen2.5-3B-Instruct**, about 6.2 GB. It is research and non-commercial only, and training it here would be slow and close to the memory limit.
   - **Qwen2.5-7B-Instruct**, Apache-2.0, about 15 GB. It cannot be trained on this machine. It would need a GPU machine, and that means spending money.
2. **The adapter library**, in a venv on D: (so nothing is installed on C:): `peft` and `accelerate`, beside the transformers and torch versions already present on E:.
3. **To run an adapter in the product's runtime**:
   - the llama.cpp source matching build b9964, for `convert_lora_to_gguf.py`;
   - the `gguf` Python package.

   The adapter is then served with `llama-server --lora`. Alternatively, merge it and quantize with `llama-quantize`, which is present.
4. **The owner's review of the labels.** The 28 test and 14 validation labels come first. Until then, no score can be called evidence.
5. **More reviewed examples, from more than one kind of thing.** 67 training sentences about one home are too few to teach a model anything that holds.
