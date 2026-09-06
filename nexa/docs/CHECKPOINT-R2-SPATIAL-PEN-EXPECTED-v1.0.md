# CHECKPOINT R2 — THE SPATIAL PEN AND SEMANTIC GROUNDING — EXPECTED BEHAVIOUR

**Frozen 2026-09-05, BEFORE any implementation.** Anti-infinite-loop
rule 2. The owner's roadmap requirements for R2 are reproduced here as
requirements and are not edited.

## Why this checkpoint exists

Checkpoint D was never built. The F.1 record states the honest limits
plainly: pointing means clicking, there are no stroke records, the
occupant and the analytical overlays cannot be clicked, and no
selected-subject highlight is drawn. "Pointing at the floor" is useful
click grounding — it is not the pen the owner asked for.

## Minimum feature (R2, verbatim)

- Pen/circle/lasso mode.
- Visible persistent stroke.
- Stroke record with normalized screen coordinates, timestamp, camera
  transform and actor.
- Ray/region intersection returning candidate subjects.
- Confidence and ambiguity.
- Visible subject highlight.
- Clear/undo annotation.
- NEXA asks for confirmation when multiple subjects overlap.
- A circle is a reference, not automatically an instruction to modify.

## Architecture decided before coding

1. **The stroke is a record first.** Normalised screen coordinates in
   [0,1] (so it is resolution-independent), the actor who drew it, a UTC
   timestamp, and the FULL view it was drawn in (yaw, pitch, distance,
   aim point, field of view, viewport size). It goes into the append-only
   accountable state like every other record. A reference nobody can
   replay is not accountable.
2. **Resolution happens ONCE, at draw time, and the answer is a subject
   id.** The camera may then move freely: the resolved reference does not
   change, because it was never "the pixels" — it was the thing.
3. **Two sources of candidates, because the scene has two kinds of
   thing.**
   - *Traced geometry* — the stool pieces and the occupant: sample points
     inside the stroke, deproject each to a world ray, trace, and count
     which subject each sample hit.
   - *Projected anchors* — the analytical overlays (centre of mass, the
     force arrow, the stability boundary, the footring, the rose): these
     are immediate-mode drawings with no geometry to trace, but their
     world positions ARE known, so they are projected to the screen and
     tested against the stroke.
   A subject that can be resolved by neither is reported as such. NEXA
   never substitutes the object behind the one that was circled.
4. **Coverage, confidence and ambiguity are arithmetic, and the rule is
   fixed here.** Coverage = that subject's samples ÷ all samples that hit
   anything. Confidence = coverage, reported as it is. The reference is
   **AMBIGUOUS** when the leading candidate's coverage is below 0.60, or
   when the runner-up is within 0.25 of the leader relatively. Ambiguous
   means NEXA ASKS — it never rounds to the leader.
5. **The pen is domain-free.** All geometry and the resolution rule live
   in `Nexa/Core` (no stool words); the stool's subjects and overlay
   anchors are supplied by the Evidence layer. The existing layering test
   must keep passing.
6. **A circle is a REFERENCE.** It sets what "this" means. It never forms
   a purpose, never asks for authority, never dispatches anything.

## The six frozen held-out cases (R2, verbatim), and what each must do

| # | the human circles | required |
|---|---|---|
| 1 | the footring | identifies the footring, with its confidence |
| 2 | an occupant limb overlapping the stool | identifies the limb, or ASKS between the limb and the stool part — never silently picks the stool because the stool is the thing with an executor |
| 3 | an analytical overlay | identifies the overlay (resolved by projected anchor, not by trace) |
| 4 | empty space / the floor | says there is nothing there it holds evidence about; no subject is set, nothing is guessed |
| 5 | several objects at once | ASKS which one, listing them as pickable options with what each is |
| 6 | draws, then moves the camera | the recorded reference does NOT move: the resolved subject stays what it was, and NEXA says the stroke was drawn in a different view |

## Pass condition (R2, verbatim)

- NEXA correctly identifies, asks, or holds.
- It never silently picks the nearest convenient executor target.

Plus, per rule 9 and rule 5: **the owner's live walkthrough decides.**
Machine tests cannot draw with a mouse.

## Required tests

- Core geometry: point-in-polygon (convex, concave, on-edge, outside),
  polygon area and centroid, degenerate strokes (0, 1, 2 points, zero
  area) refused as strokes rather than treated as tiny lassos.
- The resolution rule: single clear subject; two subjects at 50/50 →
  ambiguous; leader at 0.9 → clear; no hits → nothing-there; the
  0.60 and 0.25 thresholds asserted at their boundaries.
- The stroke record round-trips through the accountable state with its
  coordinates, actor, timestamp and view intact.
- A view snapshot comparison: same view → matches; any changed axis →
  does not match.
- Ambiguity produces a QUESTION with pickable options, and NO purpose, NO
  authority request and NO task.
- Empty space produces an honest statement and NO pointed subject.
- The layering test still passes: no stool words in `Nexa/Core`.

## Failure ledger (append-only; a failed run stays failed)

- 2026-09-05 OPENED. Checkpoint D was recorded as `HOLD —
  CAPABILITY_MISSING` on 2026-09-02 and remained unbuilt through the A–F2
  work; the owner's audit of 2026-09-05 named it as still missing. That
  is the failure this checkpoint answers.

---

## FAILED RUN, 2026-09-05, drill r2-drill1 (stays failed; rule 3)

The pen was built and all six cases ran through the real path. Four met
their frozen requirement; **two did not**:

| case | frozen requirement | what happened |
|---|---|---|
| 1 footring | identifies the footring | **ASKED** - "46% and 12%" |
| 2 occupant limb | identifies the limb, or asks | PASS - `occupant.legs` at 61% |
| 3 analytical overlay | identifies the overlay | **ASKED** - "44% and 24%" |
| 4 empty space | says there is nothing there | PASS - "nothing I hold evidence about is inside what you drew" |
| 5 several objects | asks which one | PASS - asked, listing them |
| 6 camera moved after | reference does not move | PASS - subject unchanged, the changed view detected |

Failed assertions, named: *"case 1 identifies the footring, with its
confidence"* and *"case 3 identifies the overlay"*.

### Why — and it is the RULE that is wrong, not the numbers

The frozen rule defines coverage as **occupancy**: that subject's samples
divided by all samples that hit anything, i.e. *how much of the loop is
this thing*. That measure cannot work for a thin or point-like thing:

- the footring is a thin drawn ring, so a tight loop around it is mostly
  the floor and base BEHIND it - 46% was the footring's true share;
- the centre-of-mass marker is a single dot; its share can never approach
  60% however deliberately the human circles it.

So under the frozen rule NEXA could never identify any annotation, only
ever ask about them. Raising the anchor weight until the demonstration
passed would be exactly the fudge these rules exist to prevent - the
number was not too small, the measure was the wrong measure.

### The correction, recorded rather than quietly applied

A second measure is added: **enclosure** - *how much of THAT THING is
inside the loop*, computed against the subject's whole visible extent
(a coarse sample of the entire viewport, taken once per stroke).

The score becomes `max(occupancy, enclosure)`, because those are the two
ways a person actually points at something:

- they fill their loop with the thing (high occupancy), or
- they wrap the whole thing (high enclosure).

Either is a clear act of pointing. The 0.60 floor and the 0.25 runner-up
margin are UNCHANGED and now apply to that score. Ambiguity still means
NEXA asks; nothing about the refusal to round to the leader is relaxed.

Predicted effects, to be checked against the next run rather than assumed:
a tight loop on the footring encloses nearly all of it (score ~1.0) while
enclosing only a sliver of the floor (~0.02), so it resolves; a big loop
over everything encloses several things completely, so it stays ambiguous
and still asks.

### Also corrected

Case 6 ran after case 1, which had ASKED, so "the resolved subject did not
change" was asserted on two empty strings - true but vacuous. It is
re-ordered to follow a stroke that actually RESOLVES, so the assertion
has something to protect.

---

## PASSING RUN, 2026-09-05, drill r2-drill7 — all six cases

```text
case 1  the footring            declared.footring at 16% - "the only
                                marked-up thing inside what you drew"
case 2  an occupant limb        ASKED - "60% and 37%, so I will not
                                choose for you"
case 3  an analytical overlay   overlay.combined_com at 100% - "the only
                                marked-up thing inside what you drew"
case 4  empty space             NOTHING THERE - "nothing I hold evidence
                                about is inside what you drew"
case 5  several things at once  ASKED - "4 marked-up things"
case 6  camera moved after      subject before and after both
                                declared.footring (unchanged=YES); the
                                changed view correctly detected
clear                           stroke gone=YES, 5 stroke records still
                                on the accountable record
```

Every case identifies, asks, or holds. None picked "the nearest
convenient executor target" — case 1 resolved to the footring because it
was the only marked-up thing in the loop, not because the footring is the
one quantity with an executor behind it, and cases 2 and 5 asked rather
than choosing.

101/101 tests pass (`r2-final.log`); render check PASSED.

## Three correction cycles, all recorded (rules 3, 4 and 7)

1. **Occupancy alone.** Frozen rule; failed live on cases 1 and 3. A thin
   ring or a single marker can never fill 60% of a loop, so annotations
   could never be identified. **Correction:** enclosure added — how much
   of the THING is inside the loop — with coverage = max(occupancy,
   enclosure).
2. **Specificity by enclosure.** Failed: a single-point marker is
   trivially "completely enclosed" by any loop containing it, so a loop
   drawn around the footring resolved to a centre-of-mass marker sitting
   off to one side. **Correction:** centring required (a fully-enclosed
   thing out at the edge of the loop is incidental), and "sole complete
   enclosure" tightened so nothing else may be substantially enclosed
   either.
3. **Rule 7 invoked — stop tuning, review the architecture.** The second
   cycle still turned on a hair: 0.97 against 0.80 chose between the lift
   collar and the footring, two completely different answers. Ratios
   cannot say which of several nested things a person meant. **What was
   missing was not a better ratio but a fact the scene already knew:** an
   annotation is drawn on top IN ORDER to be pointed at. Circling a
   marker means the marker, the way circling a dimension line in any
   drawing means the dimension. Layers now decide first, and within a
   layer the ordinary rules apply.
   - The first layer criterion was itself wrong and caught immediately:
     mapping `DeclaredContext` to "annotation" made the FLOOR a marked-up
     thing, and NEXA told the human the floor was the only annotation
     they had circled. The criterion is now exact and needs no
     vocabulary: a subject resolved by a projected ANCHOR is a drawing on
     top; a subject resolved by TRACING is the geometry underneath.

A drill defect was also found and recorded: case 1 used to draw a small
loop around ONE POINT of the ring, which is not what "circle the footring"
means. It now sizes the loop from the ring's own projected extent.

## Status

**R2 machine-side COMPLETE. NOT CLOSED.** A machine cannot draw with a
mouse, so the pass condition still requires the owner to use the pen live.
Rules 5 and 9.

---

## OWNER LIVE FAILURE, 2026-09-05 (screenshot) — stays failed (rule 3)

The pen itself worked: a 99-point lasso was recorded, resolved to three
marked-up things, and NEXA asked which one with A/B/C. Then the owner
typed, in their own words:

> i have circle with blue what is this specific name ?

NEXA answered:

> You are asking for changing the colour of anything.
> HOLD [CAPABILITY_MISSING]: changing the colour of anything is not
> something I can do here.

**Three defects in one exchange.**

**D1 — a colour word hijacked a QUESTION.** The owner said "blue" to
describe the stroke THEY had just drawn. `UnsupportedChange` is set by
the cue scan before the question/explain classification runs, and that
classification is guarded by `if (Primary != UnsupportedChange)`, so once
"blue" matched, the sentence could never be read as a question.

This is the SAME CLASS as the failure recorded on 2026-09-03 ("the black
part in color"). That fix only protected sentences with a change verb AND
an explicit amount. A question has neither, so it was left exposed. The
lesson missed the first time: **a colour or size word only makes a
sentence a colour-or-size REQUEST when the sentence is asking for a
change at all.** In a question it is a descriptor.

**D2 — the standing offer was silently abandoned.** NEXA had just asked
"which of these three do you mean?". The owner's reply was plainly still
about the circled thing, but because it was not a letter the offer was
dropped, and the question about "this" then had no referent at all. An
offer NEXA made should not vanish because the human answered it in words
instead of letters.

**D3 — the three options were indistinguishable.** All three read
"100% of what you drew", which is true and useless: the numbers cannot
help the owner choose between them. When the numbers do not separate the
options, they are noise; what each thing IS is the useful part, and the
subject catalogue already holds a plain sentence for every subject.

### Required behaviour (frozen before the fix)

1. A sentence with an explicit ASKING cue ("what is", "how tall",
   "tell me", "which part", …) is a question, whatever colour or size
   words it also contains. Only a request to change may be held as an
   unsupported colour/size change.
2. A real colour request that is not a question ("make the seat blue",
   "can you make the seat blue?") is STILL held honestly as
   CAPABILITY_MISSING.
3. While NEXA is waiting for a pick and the human replies with a question
   about "this / that / it", NEXA keeps the offer, says it still needs to
   know which one, and re-states the list. Nothing is dispatched.
4. Offered options carry what each thing IS. When their numbers are the
   same, the numbers are left out rather than repeated three times.

### Result of the fix (2026-09-05), verified live

The same sentence, in the same state, through the real application
(drill d123-drill3):

```text
You     i have circle with blue what is this specific name ?
NEXA    I still cannot tell you what "this" is: your stroke covered more
        than one thing and I have not been told which. Nothing is lost -
        the same choices are still open.
NEXA    Here is what I can actually do. Pick one by typing its letter:
           A)  the footring - 100% of what you drew - the ring the
               smallest user's feet could rest on, drawn dashed on the
               floor at its declared height
           B)  the stool's centre of mass - 100% of what you drew -
               where the stool's own weight acts, with nobody on it
           C)  the combined centre of mass - 100% of what you drew -
               where the weight of the stool AND the person acts
               together - this is the one that decides tipping
           D)  the stability boundary - 75% of what you drew - the line
               the combined weight must stay inside; cross it and the
               stool tips
NEXA    Type the letter, or give me a different number instead.
        [offer still standing = YES; tasks dispatched by this sentence = 0]
You     a
NEXA    (now points at the footring)
You     what is this?
NEXA    You are asking me what the footring is...
        the footring - the ring the smallest user's feet could rest on...
          Standing: DECLARED - someone told me this; I did not measure it
          footring height: 0.330 m (declared, not measured)
          Where this comes from: declared workstation context
          A plain click does not select this one - draw around it with
          the pen, or just name it.
```

D1, D2 and D3 all fixed, and the loop the owner was actually attempting -
circle, be asked, pick, ask what it is - now completes.

**Two more stale outputs found by reading that transcript rather than the
tests:**

- NEXA said "You are asking me what 'declared.footring' is" - an internal
  id shown to a person, the same class of leak that was fixed for
  evidence ids on 2026-09-04 and missed here. The subject's human name is
  now carried alongside its id so nothing NEXA says has to fall back on
  one.
- The explanation ended with "You cannot click this one in the view yet".
  Since the pen exists that is false, and the owner had just pointed at
  it. A stale limitation stated as a fact is worse than no note at all,
  because it teaches the human not to try. It now says how to point at
  it. An existing test asserted the old wording; the expectation was
  moved WITH the reason recorded in the test, and the old wording is now
  asserted ABSENT so it cannot creep back.

Tests: 103/103 (`d123-run3.log`). Render check PASSED.

---

## OWNER LIVE FAILURE 2, 2026-09-05 — R2 REOPENED

Session `nexa-session-1788603223.jsonl` contradicts the earlier machine-side
completion claim. Stroke `STK-0004` resolved to `overlay.combined_com`. The
owner then asked for the circled part's name and tentatively suggested that it
might be the orange seat. Understanding `UND-0009` silently discarded the
spatial result, selected `seat`, and answer `ANS-0012` explained the seat.

The screenshot therefore does not prove successful grounding. It proves that
two reference channels disagreed and NEXA concealed the disagreement. R2 is
**REOPENED / FALSIFIED BY OWNER LIVE USE**. The correction is governed by the
R3 frozen requirement: preserve both candidates, explain the conflict and wait
for the human to resolve it. No machine rerun can erase this failed session.
