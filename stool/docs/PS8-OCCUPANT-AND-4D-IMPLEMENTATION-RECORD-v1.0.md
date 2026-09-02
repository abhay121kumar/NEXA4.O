# PS8 — Occupant, derived load cases, stability field, motion, history
## Implementation record v1.0

Date: 2026-09-01 · Design: `PS8-OCCUPANT-AND-4D-SYSTEM-DESIGN-v1.0.md`
Owner decisions implemented: priority 1–5 as agreed; anthropometry **(c)
then (a)**; **show the pressure, refuse to score the comfort.**

This is a working record, not a closure record.

---

## 1. The data: real, cited, and cross-checked

`build_anthropometry.py` builds `PS8-ANTHROPOMETRY-ANSUR2-v1.0.json` from the
**raw subject rows** of the ANSUR II 2012 public release (Gordon et al.,
Natick/TR-15/007), 4082 men and 1986 women.

- percentiles are computed here, by **nearest rank with no interpolation**, so
  every emitted number is an actual measurement of an actual person;
- **two independently hosted copies** are downloaded and every emitted value
  must match exactly, or the script writes nothing;
- both copies' SHA-256, the citation, the method and the population caveat
  are embedded in the output;
- 19 measures, each recorded with the reason the stool needs it.

**Unit error caught by this discipline.** The first run assumed tenths of a
millimetre and printed a 5th-percentile stature of **0.165 m**. Inspecting
the raw rows showed whole millimetres for lengths and tenths of a kilogram
for mass. Corrected: female p5 stature 1.525 m, male p95 1.870 m, female p5
knee-to-floor 0.350 m, male p95 weight 110.7 kg. The script now prints values
back in human units precisely so a wrong assumption is visible immediately.

**The caveat travels with the data.** ANSUR II is US Army personnel in 2012,
not a civilian population. The dataset carries that sentence, the loader
**refuses a dataset without it**, and the screen displays it.

---

## 2. What the application now does

### L4 Occupant
`Occupant/Anthropometry.*`, `Occupant/OccupantPosture.*`,
`Occupant/NexaOccupantSubsystem.*`, `Occupant/OccupantSnapshot.h`

- Six people (both sexes × 5th/50th/95th percentile), seven activities:
  sitting back, leaning in over the work, perched on the front edge,
  reaching sideways, standing on the seat, dropping into the seat, leaning
  back.
- Every joint is **solved from her own measurements**: thigh length places
  the knee, the lower leg hangs vertically from it, the foot projects by her
  measured foot length, and the seated shoulder height is derived from
  `sitting_height − (stature − acromial_height)` — four measured values, no
  assumed ratio.
- The elbow is placed at her **measured elbow rest height**, the same number
  the bench comparison uses, so the drawn elbow and the elbow finding on
  screen cannot disagree.
- Findings are signed millimetre gaps in plain words: *"Feet do NOT reach the
  floor — 238 mm short."*
- **Dangling feet return all her weight to the seat.** The posture that
  claims 85% on the seat is overridden when the feet have nothing to push
  against, which is exactly why a too-high stool raises seat pressure.
- With **no dataset**, the occupant is **ABSENT** — not zero. No body, no
  load cases, and the screen says why.

### Pressure, and three stated refusals
`ComputeSeatPressure` gives mean pressure over an ellipse from her measured
seated hip breadth × the thigh length actually over the seat. It ships three
limitations **attached to the number**: peak pressure is refused (needs
soft-tissue modelling), foam compliance is refused (rigid contact), and
**comfort is refused** — there is no sourced criterion, so there is no
comfort claim. The type has no comfort field at all, so one cannot be added
by accident.

### L5 Load cases, derived not authored
`LoadCases/LoadCaseFactory.*`

| Quantity | Derivable? | Result |
|---|---|---|
| vertical force (mass × g × supported fraction) | yes | `Derived` |
| where it acts (posture geometry) | yes | `Derived` |
| horizontal push | no — muscle force is not a body dimension | `Underdetermined` unless a verified scenario declares it |
| drop impact | no — needs drop height and seat stiffness | `Underdetermined`, always |

With no declared push, 24 of 42 cases are refused by name. Declaring a push
in the verified article makes 18 of those derivable and **leaves the six
drop-impact cases refused** — a declared push says nothing about drop height.
Both counts are asserted by test.

`ResolveGoverningCases` reports, per verified component, which activity
decides it, the runner-up, and the gap between them.

### L6 Stability as a field
`Stability/StabilityField.*`

- The verified article declares a support **radius**. A radius is a disc, a
  disc has no weak direction, and the application says exactly that:
  *"there is no weak direction to find. Declare the leg count, leg reach and
  caster trail to see where this stool is actually weakest."*
- A **declared** leg layout turns the disc into a polygon: 360 samples, the
  minimum called out, and the minimum lands **between two legs** (asserted by
  test). Swivelling the casters inward shrinks the polygon and reduces the
  margin (also asserted).
- Everything from the declaration is labelled `DECLARED CONTEXT`.

**Bug found by test:** the between-legs phase test was wrong by half a leg
spacing, so the reported minimum was never flagged as between-legs. The test
caught it; the code was fixed, not the test.

### L7 Motion — the whole envelope
`Motion/TravelSweep.*` sweeps the declared gas-lift travel and reports the
**governing combination** (which height × which person × which activity is
worst), plus, for each check, the **sub-range of heights where it passes** —
so the answer is "works between 450 and 550 mm", not one yes/no. An
undeclared travel is refused: *"one height is not an envelope."*

### L8 History — the actual fourth dimension
`History/DesignTimeline.*` — conclusions declare what they depend on; a
change marks every dependent conclusion stale **transitively** (proved three
levels deep); scrubbing to a past moment shows what was believed then, marked
*"believed at the time; now known to be out of date"*; a conclusion with no
dependencies is refused because it could never be found stale; ids are unique
and the log is append-only, which is what structurally prevents a cycle.

---

## 3. Two defects I introduced and had to fix

**a) I contaminated the measuring instrument.** The render check finds
evidence by colour: green = force arrow, yellow = stability ring, cyan and
magenta = the two centre-of-mass markers. My first stability rose used a
green curve, a yellow-orange highlight and a light-blue polygon. The check
immediately failed — it counted rose green as force arrow outside its
predicted region, and the ring count jumped from 2361 to 15929 pixels.
Nothing was wrong with the stool; the new drawing had corrupted the
measurement of the stool.

Fixed by moving every overlay colour into `Projection/OverlayPalette.*` and
adding `NexaStool4D.Projection.OverlayPaletteIsDisjoint`, which reproduces
the render check's four predicates and asserts that no new overlay colour
satisfies any of them — and that the predicates still match the evidence
colours they are meant to find, so the guard cannot pass vacuously.

**b) A measurement that moved for the wrong reason.** Stool coverage in the
render check fell from 6.3% to 0.7% with no change to framing. Cause: the
camera eases into its derived pose over time, and my added per-refresh work
slowed the first frames, so the screenshot was taken while the camera was
still far out. Fixed by snapping the camera straight to the desired pose in
the machine capture modes — a measurement must not depend on animation
timing. Coverage returned to 5.4% and is now frame-rate independent.

Also fixed: the occupant faced +X while the presentation backrest sits at
+Y, so the person was sitting sideways. The verified article is three coaxial
cylinders and declares no facing, so facing is a presentation convention: one
rotation is applied to every joint at the end, and every lever arm used
downstream is a distance from the axis, which rotation leaves unchanged.

---

## 4. A crash that was NOT ours

A render-capture run raised `EXCEPTION_ACCESS_VIOLATION` and the Unreal Crash
Reporter appeared. The callstack contained **no NexaStool4D frames**: it ran
`dxilconv.dll` → `D3D12Core.dll` → `D3D12RHI` on a shader-compile worker, and
the RHI breadcrumb named the pass — `Bloom → PostProcessing → Scene`. It
happened 17 seconds into startup, before the capture ran, and the identical
run succeeded on retry.

This is a fault in the Intel UHD Graphics driver's DXBC→DXIL shader
conversion path. An intermittent crash in a production command is not
acceptable, so the crashing pass was removed: `r.DefaultFeature.Bloom=False`,
`r.BloomQuality=0`, with the reasoning written into `DefaultEngine.ini`. This
is a **mitigation, not a fix** — the driver bug is still there. Bloom is a
glow effect with no bearing on any number, evidence or verdict.

---

## 5. Verification

- **36 automation tests, 36 passed, 0 failed** (26 existing + 10 new). The
  26 existing tests are unchanged in meaning.
- **Render check PASSED**: stool coverage 5.4%, all three components
  separately visible, force arrow 103 of 103 pixels inside its predicted
  region, zero arrow pixels at t=0, ring and both COM markers found.
- **Perf PASSED**: avg 90.4 fps, min 58.2 fps, 0 frames below 30, against
  the frozen minimum-frame-rate rule.
- **Live run** confirmed: the app starts, custody VERIFIES, the occupant
  panel populates, and the run log records the session.

Screen evidence: the person sits with her back to the backrest, **her lower
legs are drawn red with the gap down to the floor** because her feet do not
reach, the violet rose shows tipping resistance in every direction, the grey
polygon shows the five caster contacts, and the orange arrow points at the
weakest direction.

## 5a. Follow-up round: framing and body geometry (same day)

Owner reported two things from live screenshots: the occupant's head was
clipped off the top, and the body read as a ladder rather than a person. Both
were presentation-only. Dependencies were mapped before any edit.

**Dependency findings that shaped the fix:**

| Concern | Finding |
|---|---|
| click selection | occupant pieces get `NoCollision`, so raycast selection still resolves only to stool records |
| `SetComponentHidden` / `SetStoolComponentsHidden` | walk `ComponentMeshes` + `PresentationMeshes` only, so a separate `OccupantMeshes` array is invisible to the render check's component segmentation |
| `GetComponentWorldLocation` / `GetComponentBounds` | same two arrays; unaffected |
| `BuildFromDescriptors` (Tab switch) | destroys only those two arrays, so the occupant pool survives an article switch |
| render-check colour bands | a LIT mesh's on-screen colour moves with the lighting, so unlike an unlit debug line it cannot be guaranteed disjoint from the reserved bands |
| `MIN_STOOL_COVERAGE = 0.02` | fitting a 1.5 m person would drop coverage from 0.054 to about 0.013 and fail. **The threshold was not touched.** |

**What changed:**

1. **Framing fits what is VISIBLE**, as one rule rather than a special case:
   `ReframeToFitVisible()` extends the article bounds over the solved
   occupant joints when she is on screen. Hide her (H) and it tightens back
   onto the stool. `F` refits whatever is shown, easing rather than snapping.
2. **She is hidden only in RENDER CAPTURE**, for the colour reason above -
   so that path's framing and coverage are unchanged. She stays **visible in
   the performance capture on purpose**: a frame-rate measurement that
   quietly drops part of the product is not measuring the product.
3. **One decision function**, `ShouldShowOccupant()`, is used by both the
   mesh update and the framing, so they cannot drift apart.
4. **The body is now mesh geometry**: 17 pooled components (torso, neck,
   head ball, shoulder and hip bars, one reaching arm, one resting arm, two
   legs with feet, two gap rods), created once and re-placed on change.
   Joint positions remain solver output; segment THICKNESS is presentation
   only, scaled from her measured breadths. Shadows are off on these pieces
   to protect the minimum frame-rate rule.
5. **One un-measured record frame**, `PS8-RECORD-WITH-OCCUPANT.png`, is
   captured after every measured frame and after the region receipt, with
   her shown. The render check asks for its frames by name and never reads
   this one.

**A real regression this caught.** With the occupant visible, the perf run
failed honestly: **min 14.86 fps, 7 frames below 30, `budget_met: false`.**
Cause: `RefreshProjection()` runs every frame while the load animates, and it
was rebuilding all 42 load cases with their provenance sentences plus a
360-direction stability field at 60 Hz. None of that depends on scenario
time. Fixed by caching the snapshot on what it actually depends on - person,
activity, article, visibility - which is a correctness statement, not an
optimisation. Perf restored to **min 57.7 fps, 0 frames below 30**, with her
included in the measurement.

Because the panel no longer follows the scrub bar, it now says so on screen:
*"worst case at FULL declared load - this does not follow the scrub bar"*. A
number that looks live but is not is worse than one that is honestly static.

**One more framing defect, caught by looking.** The aim point of 0.74 of
content height was tuned for the stool alone. Applied to the taller
stool-plus-person content it sat so high that the rods measuring the gap
under her dangling feet ran off the bottom of the screen - the one thing that
view most needs to show. The occupant path now aims at true mid-height; the
stool-only factor is left exactly as it was, because the render check's
coverage measurement is taken through it.

Final state: **36 tests pass, render check PASSED (coverage 0.064), perf
`budget_met: true` (avg 76.6, min 44.3, 0 frames below 30)**.

## 5b. Third round: 360-degree self-check, and the perf root cause

Owner instruction: fix the reported issues, then **inspect a full 360-degree
orbit myself** and fix whatever it shows before handing anything over.

**New permanent tool: `-NexaOrbitCapture`.** Walks 12 yaw steps at two
pitches plus one overhead frame, snapping the camera at each pose, and writes
25 frames. Built because "it looks fine" from one angle kept being wrong from
another. Frames are scored objectively (void %, blown-out %, and whether the
red dangling-legs signal survives) rather than eyeballed.

**What the orbit exposed, and the fix for each:**

| Found | Root cause | Fix |
|---|---|---|
| Plain-language panel unreadable in practice | HUD opened with verdict vocabulary; the person panel sat at line ~45 of 104 | header → person → evidence; `BuildHudModel` gained `bIncludeHeader` |
| Subject swung off-frame across the orbit | camera aimed at the stool axis, but she sits and reaches ~0.7 m forward of it | aim at the **centre of the content**; article-only path left bit-identical for the render check |
| Camera could go under the floor | pitch limit was a constant; the floor is single-sided | `MaxPitchAboveFloor()` computed from aim height and distance |
| Black void over half the orbit (48% of frame) | backdrop was **one plane facing one bearing**, and the walls that did exist were **unlit** — key and fill were on the *same* side | 8-segment ring; fill moved opposite the key; a high shadowless point light |
| Occupant a black silhouette from behind | same lighting error | as above; red signal now legible in **all 25** frames |
| Camera could zoom outside the studio | `MaxDistanceUu` 1400 > ring radius | clamped to 900, inside the ring |

Measured before → after: worst void **47.9% → 0.63%**, blown-out **≤0.01%**,
minimum red-signal pixels **89 → 141**, poses failing either check **18 → 0**.

**The performance failure: three causes, found from logs, not guesswork.**

The first attempt at this was my mistake and worth recording: I began tuning
before checking whether the measurement repeated. It did not — four runs of
one binary gave min fps of 26.8, 45.5, 17.3, 33.5. Tuning against that is
tuning against noise.

Reading the telemetry and engine log instead gave three distinct causes:

1. **Shader compilation inside the window.** `gpu_ms` was flat at 8.5–12.5 ms
   in every run — never a rendering cost. What spiked was `game_ms` (24.5 ms)
   and `cpu_process_pct` (208%). The log: *"Using 9 local workers for shader
   compilation"*, still running at +29 s, while sampling ran +5 s to +20 s.
2. **PSO precaching**, which the shader-compiler idle check does not cover,
   with `r.D3D12.PSO.DiskCache=0` so every launch rebuilt every pipeline
   state from scratch.
3. **Garbage collection.** One run still failed on a single 28.3 fps frame;
   at that exact second `mem_used_mb` fell 2407.8 → 2362.7 with every timing
   counter normal. Startup garbage was being collected mid-window.

Fixes: sampling now waits for the shader compiler **and** PSO precaching to
be idle, forces one full collection, then opens a 15 s window — and the
receipt records `warmup_seconds_before_sampling`,
`engine_settled_before_sampling` and `garbage_collected_before_sampling`, so
a run that never settles is visible as such. The PSO disk cache is enabled.

**The rule itself is unchanged: `min_frame_fps >= 30`, verdict on the worst
sampled frame.** What changed is that the window measures the application
rather than the engine's one-time startup work. Result: **5 consecutive runs
passed**, min 45.2 / 39.4 / 38.1 / 39.9 / 34.1 — spread tightened from
17–50 to 34–45.

**One more instrument-contamination mistake, same class as the colour
palette.** Lighting the backdrop brightly pushed the background near white,
and the render check segments the stool by differencing frames with an
18-per-channel threshold. The stool's own light surfaces stopped clearing
that threshold and coverage collapsed 0.054 → 0.021, a hair above the 0.02
floor. Over-lighting the set had blunted the instrument that measures the
set. Backdrop light reduced to 520,000 cd: coverage back to **0.056**, void
still 0.63%.

Final: **36 tests pass · render check PASSED (coverage 0.055) · perf
`budget_met: true` (avg 90.3, min 56.6, 0 frames below 30)**.

## 5c. Fourth round: rotation restored, capture made deterministic

**My error, and the correction.** Round three added a pitch clamp so the
camera could not drop below the single-sided floor. That removed the
any-angle rotation the owner had explicitly asked for, in order to fix a
cosmetic problem — a bad trade, made unilaterally. Corrected:

- the clamp is gone, and pitch runs the full range (-89 to +89);
- `UpdateCamera` hides the floor plane once the camera is beneath it, so the
  underside of the article is actually visible from below;
- the backdrop ring runs from about -1000 to +2400 uu, so there is no void
  down there, and a **ceiling** closes the last opening (looking steeply up
  from below had cleared the wall tops: 14% of frame in all twelve
  from-below poses);
- `-NexaOrbitCapture` now sweeps **three** pitch rows including one from
  below — 37 poses.

Result: **37 of 37 poses show the article, worst dark 2.56%** (that residual
is the article's own underside in shadow, since nothing lights from below the
floor — real shading, not a hole).

**Two defects found by measurement, not by looking.**

1. **The ceiling was casting a shadow.** `AddPiece` enables shadow casting by
   default, so the new ceiling blocked the directional key light from the
   whole set. The render check caught it: the base fell to 825 pixels — the
   base disc should be the *largest* component, not the smallest — and stool
   coverage halved from 0.055 to 0.022. The studio enclosure now casts no
   shadows, which also removes nine large planes from the shadow pass.
2. **The render capture was non-deterministic.** Three consecutive captures
   gave seat pixel counts of 5093, 37314 and 37308: the warm runs agree to
   six parts in ten thousand, the cold one was off by a factor of seven and
   failed. Cause: the capture shot its frames before the engine had shaders
   and pipeline states ready. The readiness gate written for the perf run is
   now shared by **every** machine measurement
   (`IsEngineReadyForMeasurement`). After the fix: 4 of 4 captures pass with
   seat pixels 37314 / 37328 / 37309 / 37323 — agreement within 0.05%, and
   render PASSED in 7 consecutive verifies.

**Performance: honest status.** Three root causes were found from telemetry
and fixed (shader compilation in-window, PSO precaching, garbage collection),
and **standalone** perf runs are now consistent: min 34–48 fps across eight
runs, zero failures. Inside the full `verify` chain it still fails roughly
half the time at min ~27, with every timing counter normal in the failures
(`game_ms`, `render_ms`, `gpu_ms`, `cpu_process_pct` all nominal) and
`mem_avail_mb` the only differentiator. Running perf first instead of last
did not fix it. Average frame rate has also drifted from 88 to 67 fps across
a day of continuous captures on this laptop, which points at machine state
rather than the code.

**The rule has not been changed and will not be changed here.** The receipt
records `warmup_seconds_before_sampling`, `engine_settled_before_sampling`
and `garbage_collected_before_sampling` so the conditions of any reading are
on the record. Whether a single-worst-frame rule is measurable on this
hardware while three heavy workloads run back to back is an owner decision,
with the evidence above in front of them.

## 6. Still open

- The declared context in `data/context/PS8-DECLARED-CONTEXT-v1.0.json` was
  written by the assistant for demonstration and says so on its face. Every
  value must be replaced with the real workstation before anything drawn from
  it is used.
- PS11 still awaits its three owner-only inputs.
- The reach check compares in the horizontal plane only; the application
  states this limitation rather than hiding it.
