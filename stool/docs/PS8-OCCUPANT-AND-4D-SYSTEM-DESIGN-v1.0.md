# PS8 — Occupant, derived load cases, stability field, motion, history
## System design v1.0 (design before code)

Date: 2026-09-01 · Owner decisions this design implements:
1. occupant first, then derived load cases, then stability rose, then motion,
   then the design timeline;
2. anthropometry: **(c) then (a)** — build the solver so it *refuses* without
   a sourced dataset, then load a citable published dataset;
3. **show the pressure, refuse to score the comfort.**

---

## 0. The one rule that shapes everything

> The user is not an engineer. The screen speaks in human terms. The
> engine keeps the accounting.

| On screen | Never on screen |
|---|---|
| "Her feet are 41 mm short of the floor" | load-case IDs, formula IDs |
| "This tips first if she pushes back-left" | SHA-256 values, verdict enums |
| "Raising the seat invalidated 4 earlier answers" | custody vocabulary |

Everything hidden still goes to the run log and the records. Nothing is
deleted from the accounting to make the screen simpler.

---

## 1. Layering (additive — no existing layer is modified)

```
L0 Custody      (unchanged)   verified bytes -> manifest
L1 Domain       (unchanged)   verified records
L2 Projection   (unchanged)   descriptors, overlay model
L3 Interaction  (unchanged)   HUD model, controller
                 ── new, all consuming L1 read-only ──
L4 Occupant     Anthropometry -> Dimensions -> Posture -> Fit -> Pressure
L5 LoadCases    Posture -> derived load case  (FACTORY)
L6 Stability    support polygon -> 360-degree margin field
L7 Motion       travel sweep -> pinch/collision across the range
L8 History      change events -> staleness propagation
```

**Dependency direction is one-way.** L4..L8 read L1 records. They never write
to L0..L3. Existing files change only where a call has to be *added*, never
where logic exists. This is why the 26 passing tests must still pass
unchanged — if any existing test changes meaning, the change was wrong.

---

## 2. L4 Occupant

### 2.1 Anthropometry — the refusal comes first

`Occupant/Anthropometry.{h,cpp}` — plain C++, no UObject, headless-testable.

```
FAnthropometryDataset {
  bool bLoaded; FString DatasetId, Citation, PopulationCaveat;
  FString SourceSha256; FString PercentileMethod;
  TMap<FString, FMeasure> Male, Female;   // FMeasure: unit, purpose, p5/p50/p95, n
}
LoadAnthropometryFromFile(path, out, outError) -> bool      // fail-closed
ResolveDimensions(dataset, sex, percentile, out, outError)  // refuses if !bLoaded
```

**Refusal is a first-class state, not an error path.** With no dataset:
- no occupant is drawn;
- the HUD says *"no occupant: no sourced body-dimension dataset is loaded"*;
- every occupant-derived load case is absent, not zero. Absent and zero are
  different claims and the code keeps them different.

**The dataset (a):** ANSUR II 2012 public release, Natick/TR-15/007. Built by
`build_anthropometry.py`, which:
- reads the **raw subject rows** (4082 male, 1986 female), not a published
  summary table;
- computes percentiles by **nearest rank, no interpolation** — every emitted
  number is an actual measurement of an actual person;
- downloads **two independently hosted copies** and requires every emitted
  value to match exactly, or it writes nothing;
- records both copies' SHA-256, the citation, and the population caveat.

**The caveat travels with the data.** ANSUR II is US Army personnel in 2012,
not a general civilian population. The dataset carries that sentence and the
application displays it. A limitation that is not shown is a lie by omission.

### 2.2 Posture — geometry, solved not authored

`Occupant/OccupantPosture.{h,cpp}`

Seven postures, each a real thing people do on a work stool:

| Posture | What the person is doing |
|---|---|
| `Upright` | sitting back, weight centred |
| `LeanForwardToWork` | leaning in over the bench |
| `PerchFrontEdge` | perched on the front rim |
| `ReachSide` | twisting to reach sideways |
| `StandOnSeat` | standing on the seat to reach up |
| `SitDownImpact` | dropping into the seat |
| `LeanBack` | pushing back against the seat |

A posture produces `FSeatedPosture`: hip, knee, ankle, foot, shoulder, elbow,
hand, head, eye — **positions in metres, derived from the body segment
lengths and the stool's verified seat height.** No pose is hand-placed.

### 2.3 Fit — the five human answers

`FOccupantFit` carries only things a non-engineer understands, each as a
signed millimetre gap so the sign says which way it is wrong:

1. `FeetReachGapMm` — foot to floor. Negative = feet dangling.
2. `FootringGapMm` — foot to footring, when one is declared.
3. `ElbowToBenchMm` — elbow height minus bench height. Non-zero either way
   means the wrists take the load.
4. `SeatDepthGapMm` — seat depth minus thigh length. Positive = the seat
   front edge presses behind the knee.
5. `ReachGapMm` — hand reach minus distance to the work.

### 2.4 Pressure — computed, never scored

`Occupant/SeatPressure.{h,cpp}`

- Contact patch: ellipse from `hip_breadth_sitting` × the supported part of
  `buttock_popliteal_length`, clipped by the actual seat.
- `MeanPressureKPa = NormalForceN / ContactAreaM2 / 1000`.
- **Three refusals stated in the output, not hidden:**
  - peak pressure is **REFUSED** — it needs soft-tissue modelling we do not
    have; only the mean over the patch is reported;
  - foam compliance is **REFUSED** — the patch is a rigid-contact
    approximation and it is labelled as one;
  - **comfort is REFUSED** — per the owner's decision, the number is shown
    and no comfort verdict is produced. There is no sourced comfort
    criterion, so there is no comfort claim.

---

## 3. L5 Load cases — derived, with a hard honesty boundary

`LoadCases/LoadCaseFactory.{h,cpp}` — **Factory pattern**: one function per
posture producing a `FDerivedLoadCase`, selected by a registry map, so adding
a posture cannot alter an existing case.

```
FDerivedLoadCase {
  FString Id, HumanDescription;
  double VerticalForceN, HorizontalForceN;
  FVector ApplicationPointM;
  double DynamicFactor;
  ELoadCaseStanding Standing;   // Derived | Underdetermined
  FString Provenance;           // the sentence explaining where it came from
}
```

**The boundary that must not be crossed:**

| Quantity | Derivable from body + geometry? | Therefore |
|---|---|---|
| vertical force (weight × dynamic factor) | **yes** | `Derived` |
| where it acts (posture geometry) | **yes** | `Derived` |
| horizontal push force | **no** — muscle force is not a body dimension | `Underdetermined` unless a verified scenario declares it |

A case marked `Underdetermined` **produces no margin**. It appears on screen
as a named open question, not as a number. This is the same discipline as the
existing information requests.

`LoadCases/GoverningCase.{h,cpp}` evaluates every standing case against each
component and reports **which case governs it**, plus the runner-up and the
gap — because "governed by edge-sit, and standing is close behind" is a
different engineering situation from "governed by edge-sit by a mile".

---

## 4. L6 Stability — a field, not a number

`Stability/StabilityField.{h,cpp}`

The honest starting point: **the verified article declares a support
*radius*, not caster positions.** A radius is a disc. A disc is isotropic.
So:

- with only the verified radius, the margin is **the same in every
  direction** and the rose is a circle. The application says exactly that:
  *"the verified article declares a support radius, not a leg layout, so
  there is no weak direction to find."*
- a **declared** caster layout (leg count, leg reach, caster offset, swivel
  angle) turns the disc into a polygon and the circle into a real rose with a
  minimum between legs. It is labelled `DECLARED CONTEXT — not part of the
  verified article` everywhere it appears.

This is the opposite of hiding a gap: the application shows the user that the
weak-direction question **cannot be answered** from what has been verified,
and exactly what must be declared to answer it.

Outputs: `FStabilityField { TArray<FSample> (360 x 1 degree); MinMarginNm;
MinDirectionDeg; bMinIsBetweenLegs; SupportPolygonM; bIsotropic; }`

Swivel shrinks the polygon: each caster contact point is offset by the caster
trail rotated to the swivel angle, and the worst case (all casters swivelled
inward) is computed as a named configuration, not left to the user to find.

---

## 5. L7 Motion — the whole travel, not one height

`Motion/TravelSweep.{h,cpp}`

Sweeps the declared gas-lift range in fixed steps and, at every step,
re-evaluates fit, pressure, load cases and the stability field. Reports:

- the **governing combination** across the whole envelope (which height ×
  which posture × which body size is worst) — the thing a senior engineer
  hunts for by hand;
- pinch/collision pairs across the travel (footring vs floor, thigh vs bench,
  seat vs bench);
- for each fit measure, the sub-range of heights where it passes, so the
  answer is "works between 520 and 610 mm", not a single yes/no.

---

## 6. L8 History — the actual fourth dimension

`History/DesignTimeline.{h,cpp}`

```
FDesignEvent { int64 EpochSeconds; FString Id, Kind, HumanText;
               TArray<FString> Changed, Invalidated, Revalidated; }
```

- Every conclusion declares what it depends on.
- A change event marks every dependent conclusion **stale**, transitively.
- Scrubbing the timeline shows the article **and its verdicts as they stood
  at that moment**, including "this was believed then and is now known to be
  wrong".
- Staleness is computed by graph reachability, and the graph is checked
  acyclic — a cycle would let a conclusion justify itself.

This is what no CAD gives, and it is the only reason the word 4D is
defensible: state × scenario × time × accountability, all four live at once.

---

## 7. Patterns, and why each is actually needed (not decoration)

| Pattern | Where | Why it earns its place |
|---|---|---|
| **Factory** | `LoadCaseFactory` | one posture → one constructor, chosen by registry; adding a posture cannot silently alter an existing case |
| **Singleton (engine-scoped)** | `UNexaOccupantSubsystem` | the anthropometry dataset is loaded and hashed **once** per process; re-reading it per frame would allow it to change mid-session |
| **Object pool** | posture/sample buffers in `TravelSweep` | a full sweep is 12 heights × 7 postures × 6 sizes × 360 directions; allocating per sample would churn the heap every scrub. Buffers are reused. |
| **Producer/consumer** | sweep worker → results queue → game thread | the sweep is heavy; it runs off the game thread and publishes an immutable snapshot the renderer consumes. The renderer never reads half-written state. |
| **Strategy** | `IPostureSolver` | each posture solves differently; the caller does not branch |

**SOLID, concretely:**
- *Single responsibility* — anthropometry loads, posture solves, pressure
  divides, factory builds, field sweeps. None of them draw.
- *Open/closed* — a new posture is a new registry entry, not an edit to a
  switch.
- *Liskov* — every posture solver returns a complete `FSeatedPosture` or a
  named refusal; none returns a half-filled one.
- *Interface segregation* — the HUD depends on `FOccupantFit` (five numbers),
  not on the whole occupant model.
- *Dependency inversion* — L4..L8 depend on L1 record *types*, never on the
  actor, HUD or subsystem classes.

---

## 8. Threading

| Work | Thread | Protection |
|---|---|---|
| dataset load | game thread, once, at subsystem init | none needed |
| posture / fit / pressure | game thread, on change only | none needed |
| travel sweep | worker task | publishes an immutable snapshot; game thread reads via an atomic pointer swap |
| drawing | game thread | reads the snapshot only |

No new locks are introduced. The sweep is the only off-thread work and it
never mutates shared state — it builds a new snapshot and swaps it in.

---

## 9. What must still be true when this is finished

1. all 26 existing tests pass, **unchanged in meaning**;
2. the render check still passes;
3. the perf budget still passes (`min_frame_fps >= 30`);
4. with the dataset absent, the application runs and honestly reports the
   absent occupant;
5. no authored anthropometric number exists anywhere in the C++;
6. no comfort verdict exists anywhere in the C++;
7. no claim of safe / certified / compliant / manufacturable appears.
