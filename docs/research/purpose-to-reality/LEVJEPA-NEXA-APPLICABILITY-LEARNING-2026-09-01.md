# LeVJEPA: NEXA applicability learning

**Date:** 2026-09-01  
**Status:** research learning; not an architecture decision, dependency approval, or implementation authorization  
**Question:** What do the supplied LeVJEPA screenshots actually establish, and where could the method responsibly help NEXA?

## Bottom-line judgment

LeVJEPA is potentially useful to NEXA as an **optional video-perception encoder**. Its block-causal features could help a future observation layer form temporal object candidates, follow appearance through motion, and propose regions or changes worth further examination.

It must not become NEXA's world model, reality authority, physics engine, causal reasoner, or evidence judge. A similar latent token is not proof of object identity; a temporally stable feature is not metric geometry; and neither is a verified physical fact.

The correct boundary is:

```text
timestamped source video
        -> optional LeVJEPA feature adapter
        -> typed observation candidates with provenance and uncertainty
        -> independent identity / geometry / state / event checks
        -> persistent semantic world model
        -> NEXA reasoning, authority and decision boundaries
```

## What was extracted from the screenshots

The supplied screenshots make the following claims:

1. LeVJEPA is presented as a Pareto improvement in video pretraining: similar or better downstream results at lower pretraining compute than the compared V-JEPA 2 configurations.
2. The training method uses one encoder and one objective, without a target encoder, masked prediction, stop-gradient, or a teacher-student schedule.
3. Its objective aligns local and global temporal views. Both views pass through the shared encoder; the displayed objective applies mean-squared error and SIGReg on the class-token representations.
4. The post reports 5.6-20.8 times less total pretraining compute under its matched-data comparison.
5. It reports randomly dropping 95% of video tokens during pretraining, with token dropping acting as a useful augmentation in the reported setting.
6. Attention is block-causal: tokens are bidirectional within one frame, while a frame can attend only to itself and earlier frames across time.
7. The screenshots report 51.2 top-1 ImageNet-1K for block-causal attention versus 50.7 for bidirectional attention in the shown experiment.
8. Patch-token PCA visualizations show spatially coherent semantic-looking regions without patch-level supervision.
9. Cosine-similarity visualizations show a queried token continuing to highlight a moving object such as a racing car.
10. The post claims an appearance/motion trade-off: close to an image-pretrained DINOv2 result on appearance while substantially improving motion understanding at equal compute.
11. A small-model demonstration is reported as trainable on a consumer GPU in roughly 12 hours.

These are demonstrations and benchmark results from the authors. They are not evidence that the method already understands physical cause, object permanence, purpose, or engineering truth.

## What primary sources verified

The paper and project material support the method description: a shared encoder, local/global view invariance, MSE plus SIGReg, block-causal attention, and heavy random token dropping during training. They also report the stated compute/accuracy comparisons and emergent patch-level organization.

Two qualifications are important:

- The public repository says evaluation and inference use the **full token set**. Therefore, "95% token dropping" is a training recipe, not proof that a deployed NEXA video pipeline can discard 95% of inference tokens with the same result.
- "No target encoder" describes the loss architecture. The released evaluation weights are still an exponential-moving-average copy according to the repository. Those statements are compatible, but the shorter social-media wording hides the distinction.

Primary sources:

- [LeVJEPA paper on arXiv](https://arxiv.org/abs/2608.27395)
- [Official LeVJEPA project page](https://levjepa.github.io/)
- [Official implementation and checkpoints](https://github.com/MLO-lab/LeVJEPA)

## What LeVJEPA could contribute to NEXA

### 1. Streaming observation features

Block-causal attention matches a live-observation requirement better than a model that needs future frames. A representation for time `t` can depend on the present and past rather than evidence that has not happened yet.

Possible use: a camera adapter emits feature-backed observation candidates continuously, while preserving the source frame hashes, timestamps, crop, preprocessing version, model hash, and confidence.

### 2. Candidate object continuity

The query-similarity examples suggest a useful proposal mechanism for following visually related patches through motion. NEXA could use this to suggest:

- "this region may be the same visible object as before";
- "this object-like region moved";
- "these frames deserve a stronger identity or geometry check."

The output must remain a candidate. Persistent identity requires additional checks for occlusion, re-entry, similar-looking objects, camera motion, and contradictory evidence.

### 3. Change and event proposals

Temporal features can help nominate segments in which something changed. A downstream event system could then test typed claims such as `object moved`, `contact began`, or `configuration changed` against geometry, tracking, timestamps, and domain rules.

LeVJEPA must not directly promote feature change into a causal event.

### 4. Selective computation

The training results make sparse-token processing worth investigating for future large video corpora. For NEXA, this may help prioritize salient regions or clips for deeper perception. It does not authorize sparse inference until measured in the intended runtime.

### 5. Human-guided inspection

Query tokens may support interactions such as "follow the visible part I selected" or "show other moments containing a visually related region." This is useful as an evidence-navigation aid, not as a conclusion generator.

## Where it does not belong

LeVJEPA should not be placed inside:

- the PS8 custody gateway;
- the frozen stool mathematics or physics oracle;
- proposal acceptance, rejection, release, or authority logic;
- metric CAD/geometry generation;
- the persistent world-model store as its sole representation;
- provenance or truth adjudication.

It also adds no value to the current stool proof unless a new, explicitly bounded requirement asks NEXA to observe the stool from real video. The current PS8 application projects an authored benchmark; inserting a video model would add dependency and ambiguity without closing the open friction or real-world validation gaps.

## Claims that remain unestablished for NEXA

The screenshots do not establish:

- metric depth, scale, pose, topology, or force;
- robust identity through long occlusion or scene cuts;
- causal understanding;
- material or mechanical-property inference;
- uncertainty calibration suitable for consequential decisions;
- performance on NEXA's cameras, scenes, hardware, or latency budget;
- commercial suitability.

The final point is immediately relevant: the public repository is licensed **CC BY-NC 4.0**, so it cannot silently become a commercial product dependency. The repository also loads model code with `trust_remote_code=True`; any experiment would need a pinned, audited, locally vendored implementation rather than executing mutable remote code.

## Required evidence record if a future need appears

Do not integrate first and justify later. Freeze a small evaluation before implementation:

1. **Purpose:** the exact observation question LeVJEPA is supposed to improve.
2. **Inputs:** fixed videos with hashes, timestamps, camera conditions, and allowed preprocessing.
3. **Baselines:** at minimum a simple frame encoder plus tracker, optical flow/change detection, and the currently approved perception path.
4. **Outputs:** typed candidates only, including model/version, source span, uncertainty, and failure reason.
5. **Metrics:** temporal correspondence, false continuation after occlusion, missed changes, latency, memory/VRAM, energy, and calibration—not only classification accuracy.
6. **Attacks:** identical-looking objects, camera cuts, severe occlusion, motion blur, static camera with lighting change, moving camera with static object, and out-of-distribution materials.
7. **Hard refusals:** no source provenance, unsupported license, unpinned remote code, non-finite features/scores, excessive latency, or failure to beat the preregistered baseline.
8. **Promotion boundary:** no candidate becomes world state, event, or identity without the independent checks specified before the run.

## Long-term implementation placement

If the evaluation passes, implement LeVJEPA behind a replaceable perception interface:

```text
IVideoFeatureProvider
  input  : verified frame span + timestamps
  output : feature observations + provenance + uncertainty

implementations may include:
  - LeVJEPA adapter
  - future video encoder
  - deterministic baseline
```

This preserves the architectural rule: **the perception technology supplies evidence; the NEXA world model owns typed meaning; accountable gates own promotion and action.**

## Decision

**Retain as a promising future perception technique. Do not add it to the current stool proof and do not freeze it as a foundational NEXA dependency.** Revisit only when a real video-observation requirement exists and the license, security, runtime, and benchmark gates can be satisfied.
