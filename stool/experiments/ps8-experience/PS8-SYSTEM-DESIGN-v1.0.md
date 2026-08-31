# PS8 system design — NexaStool4D (Unreal Engine 5.8 C++)

**Version:** 1.0 · 31 August 2026 · Written BEFORE implementation per owner
instruction. Inputs: `PS8-INPUT-MANIFEST-v1.0.json` (aggregate
`D394DE8D…D3629F`) — the v1.2 chain artifacts only.

## 1. What the system is

A 4D time-aware **projection** of the frozen PS-001 artifacts: the person
orbits the benchmark stool, scrubs scenario time (load ramps 0→F_h as a
visualization convention, quasi-static, not dynamics), sees force/COM/
stability-boundary overlays drawn from the loaded numbers, switches
baseline ↔ PS001-PROPOSAL-1 with synchronized before/after views, and drills
from any visible number to its formula, operands and artifact hash. The
missing-µ INFORMATION_REQUEST and the column-mass
HOLD(PHYSICAL_MEANS_UNSPECIFIED) are always visible.

**Prime directive:** the visual layer never decides anything. At t=1 the
projected margin must agree with the frozen STABILITY-STATE-v1.2 value within
the contract tolerance (rel 1e-9) or the screen shows **DISAGREEMENT**; a
hash mismatch on any input file shows a red custody banner and **no scene**.

## 2. Layered architecture (dependencies point downward only)

```text
L3  Interaction shell   HUD, drill-down panel, banners, input bindings
L2  Projection          scene factories, overlay pool, timeline director
L1  Domain              typed records, margin projector, agreement checker
L0  Custody             manifest loader, SHA-256 verifier, JSON -> records
        (pure C++, no UObject, no Unreal I/O in L0/L1 -> headless-testable)
```

## 3. File / folder structure

```text
NexaStool4D/
  NexaStool4D.uproject
  Config/…
  Content/Maps/StoolStage.umap              (empty stage; all actors spawned from data)
  Source/
    NexaStool4D.Target.cs
    NexaStool4DEditor.Target.cs
    NexaStool4D/
      NexaStool4D.Build.cs
      NexaStool4DModule.cpp
      Custody/                              # L0 (SRP: bytes -> verified records)
        InputManifest.h/.cpp                #   parse PS8-INPUT-MANIFEST, per-file sha256
        Sha256.h/.cpp                       #   self-contained hashing (no engine dependency)
        ArtifactJson.h/.cpp                 #   strict JSON -> typed structs, fail-closed
        IArtifactSource.h                   #   DIP seam: disk source | test fixture source
      Domain/                               # L1 (pure logic)
        TypedQuantity.h                     #   value+unit+status+custody (mirrors contract)
        StoolRecords.h                      #   definition/state/mass/stability/possibility/proposal records (immutable)
        MarginProjector.h/.cpp              #   margin(t) from records; F-TIP-MARGIN only
        AgreementChecker.h/.cpp             #   projected vs frozen within tolerance -> AGREE | DISAGREEMENT
        RecomputeTypes.h                    #   FRecomputeRequest / FRecomputeResult
      Projection/                           # L2
        NexaCustodySubsystem.h/.cpp         #   SINGLETON (UGameInstanceSubsystem)
        StoolSceneFactory.h/.cpp            #   FACTORY: components -> actors
        OverlayFactory.h/.cpp               #   FACTORY: overlay kind -> pooled actor setup
        OverlayPool.h/.cpp                  #   OBJECT POOL: arrows/markers/rings
        TimelineDirector.h/.cpp             #   scrub state; PRODUCER of recompute requests
        RecomputeWorker.h/.cpp              #   CONSUMER thread (producer-consumer queue)
        StoolComponentActor.h/.cpp          #   one actor per component, stable identity = record id
      Interaction/                          # L3
        StoolHud.h/.cpp                     #   margins, verdicts, deltas, agreement state
        DrillDownWidget.h/.cpp              #   number -> formula id, operands, artifact sha
        CustodyBannerWidget.h/.cpp          #   red refusal banner; µ + HOLD notices
        StoolPlayerController.h/.cpp        #   orbit/zoom/scrub/switch input
      Tests/
        CustodyTests.cpp                    #   manifest/hash refusals (Automation)
        DomainTests.cpp                     #   margin(t) anchors, agreement flip
        ProjectionTests.cpp                 #   factory identity, pool reuse, queue coalescing
```

## 4. Design patterns — where and WHY (not decoration)

### Singleton — `UNexaCustodySubsystem` (UGameInstanceSubsystem)
Exactly one custody authority per running app: it loads the input manifest
once, verifies every artifact hash, owns the immutable record set, and is the
only path to data. UE's subsystem framework is the idiomatic singleton —
engine-managed lifetime, discoverable, and replaceable in tests (a raw
static C++ singleton would fight the engine's lifecycle and block testing).
Everything downstream receives `const` references — no global mutable state.

### Factory — `StoolSceneFactory`, `OverlayFactory`
Actors are never hand-placed; they are manufactured from typed records
(cylinder record → component actor with the record's id as stable identity;
overlay kind → configured pooled actor). Open/closed: a new overlay kind is a
new factory registration, not an edit to a switch in the scene code. Also the
custody seam: only factories consume records, so nothing else can invent
geometry.

### Object pool — `OverlayPool`
Scrubbing recomputes overlays every frame (force arrow length, COM marker,
boundary ring, margin bar). Spawning/destroying UObjects per frame causes GC
pressure and hitches below the 30 fps budget; the pool pre-allocates the
small fixed set, hands them out on demand and returns them on release —
`el.hidden`-style deactivation, never destruction, during a session.

### Producer–consumer — `TimelineDirector` → queue → `RecomputeWorker`
Interaction events (scrub, scenario switch, baseline/proposal toggle) PRODUCE
`FRecomputeRequest` into a thread-safe queue; a worker CONSUMES them off the
game thread, runs `MarginProjector` + `AgreementChecker`, and posts
`FRecomputeResult` back to the game thread for the HUD. The queue coalesces
to latest-request-wins (stale scrub positions are dropped), keeping the
2.0 s recompute budget and the frame rate independent of compute cost.

### Observer — multicast delegates
`OnRecordsVerified`, `OnRecomputeResult`, `OnDisagreement`, `OnCustodyRefusal`
broadcast state; HUD/banners/scene subscribe. No layer polls another; L3 has
no reference into L2 internals.

### Strategy — overlay styling and verdict formatting
Verdict → color/text mapping and overlay draw styles are small strategy
objects, so presentation changes never touch domain or custody code.

## 5. SOLID mapping

| Principle | Where it binds |
|---|---|
| **S**ingle responsibility | Custody verifies bytes; Domain computes; Projection draws; Interaction presents. One reason to change each. `Sha256` does hashing and nothing else. |
| **O**pen/closed | New overlays/verdict styles/artifact kinds extend factories & strategies; core classes stay closed. |
| **L**iskov | `IArtifactSource` (disk | in-memory fixture) fully interchangeable — tests run the real custody path on fixtures. |
| **I**nterface segregation | HUD sees `IMarginSource` + agreement state only; scene sees records only; nobody receives the fat subsystem interface. |
| **D**ependency inversion | L1 depends on no I/O; L2/L3 depend on L0/L1 **interfaces**. File paths exist only inside `Custody/`. |

## 6. Data flow (happy path and refusal path)

```text
start -> Subsystem loads PS8-INPUT-MANIFEST -> per-file sha256
   mismatch? -> CustodyBanner(red, exact file+hash) ; NO scene ; END
   match    -> records frozen in memory -> SceneFactory builds actors
            -> TimelineDirector t=0 -> user scrubs/switches
            -> requests -> queue -> worker -> margin(t) + agreement
            -> HUD: margin, verdict (frozen source named by SHA),
                    deltas baseline<->proposal, µ INFORMATION_REQUEST,
                    column-mass HOLD, assumptions
            -> at t=1: AgreementChecker vs frozen value
                agree     -> verdict shown, source = frozen artifact
                disagree  -> DISAGREEMENT banner; frozen value shown;
                             projected value flagged; never averaged
```

## 7. Test & detection plan (what PS8 closure will require)

- **Automation specs (headless, `-ExecCmds="Automation RunTests Nexa"`):**
  tampered-manifest refusal, tampered-artifact refusal, margin(t=1) equality
  with the frozen S1/S2 values, verdict text integrity, identity stability
  (record id ↔ actor), pool reuse (no spawns during scrub), queue coalescing,
  µ-banner and HOLD-banner presence in the HUD model, DISAGREEMENT on a
  deliberately perturbed projector (test-only strategy).
- **Fault injection** (registry + driver + machine receipt, as in the v1.2
  chain): custody hash check off; agreement tolerance widened; banner
  suppressed; identity map shuffled — each must turn a named test red.
- **Human-observation record** for what cannot be automated honestly (visual
  look, interaction feel, perceived smoothness) — recorded as observation,
  never asserted as machine-verified.
- **Performance receipt:** `stat unit` capture ≥30 fps on the bounded scene;
  recompute round-trip ≤2.0 s.

## 8. Boundaries (restated, binding)

Authored-model oracle only — no real-world ground truth, no safety claim, no
dynamics; prohibited claims per contract §prohibited_claims; Unreal is never
the verifier; acceptance of the proposal is not possible in PS8 (that is a
PS9 recorded human judgment through the PS3 ledger).
