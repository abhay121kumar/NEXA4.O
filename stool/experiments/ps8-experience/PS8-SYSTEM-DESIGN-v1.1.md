# PS8 system design v1.1 — NexaStool4D (UE 5.8 C++), simplified

**Supersedes** PS8-SYSTEM-DESIGN-v1.0.md (kept as history). The review of
31 Aug 2026 (third pass) accepted the layer boundary but found v1.0
over-engineered and imprecise in five places; this version corrects them.
Inputs bind per PS8-CHECKPOINT-PLAN-v0.2.md.

> **Rev A (fourth review):** binds manifest **v1.2** + pin candidate
> `7E74C47A…AD7280A` — the compiled constant in `Custody/ManifestPin.h` IS
> the trust anchor, and proving it is the first L0 test. Exact-set
> enforcement is a **loader allowlist**: only manifest-listed paths may ever
> be opened; a request for an undeclared path is refused; unrelated files
> under the root are ignored — NO recursive directory scan (the root
> legitimately holds hundreds of non-PS8 files). Display numbers are derived
> at runtime per plan Rev A — clearance computed, PS5 partial read from the
> verified artifact, µ shown MISSING; the audit-note JSON is not loaded.

## Corrections from v1.0

1. **Split agreement anchors.** Baseline t=1 ↔ STABILITY-STATE-v1.3;
   proposal t=1 ↔ PROPOSAL-STATE-v1.3 `before_after`. One anchor per
   projection — comparing a proposal against the baseline artifact would
   manufacture false disagreements.
2. **Custody gateway, not "authority".** `UNexaCustodyGateway`
   (UGameInstanceSubsystem) is a lifecycle-scoped GATEWAY to the frozen
   evidence package — the package is the authority. Scope note: one instance
   per game instance (each PIE instance has its own), not process-global.
   It hashes the manifest bytes against the compiled-in pin BEFORE parsing,
   then loads every artifact by the single-buffer verify-then-parse rule,
   under the declared canonical root, with the exact-set rule (nothing
   missing, nothing extra, no traversal/symlink escape).
3. **Synchronous recompute.** margin(t) is a few multiply-adds. It runs on
   the game thread inside the input event. No worker thread, no queue — the
   producer-consumer machinery from v1.0 is REMOVED until a retained
   performance receipt proves it necessary. If ever added, it must carry:
   immutable input snapshot hash, generation id, bounded capacity, no
   retry, stale-result rejection, game-thread-only presentation commit.
4. **No object pool.** The overlay set is small and fixed (force arrow, COM
   marker, stability-boundary ring, margin display): created ONCE by the
   factory at scene build, then only transforms/values update. The v1.0
   pool is removed as premature (stale-identity and reset-state hazards
   without a demonstrated allocation problem).
5. **Canonical verdict mapping.** Verdict text is a fixed 1:1 mapping from
   the domain enum. Presentation strategies may choose color/size/placement;
   they can never rephrase UNDERDETERMINED, HOLD, DISAGREEMENT or
   INFORMATION_REQUEST into friendlier words.
6. **Full tolerance.** All agreement checks use
   `abs(a−b) <= max(1e-12, 1e-9 * max(abs(a), abs(b)))` — the absolute term
   matters near zero.

## Layers (unchanged boundary, simplified contents)

```text
L3 Interaction   HUD, drill-down, banners, input  (UMG/Slate)
L2 Projection    scene factory, fixed overlays, timeline state
L1 Domain        typed records, margin projector, agreement checker,
                 canonical verdict map                  (pure C++)
L0 Custody       pinned manifest, single-buffer hashing, strict JSON,
                 canonical-root + exact-set enforcement (pure C++)
```

Dependencies point downward only; L0/L1 have no Unreal I/O and run headless
in Automation tests. Factories remain (geometry can only come from verified
records); the subsystem remains the single custody gateway; observers are
one-directional (see loop rule below).

## Event-loop rule (binding)

```text
user/domain input event  ->  synchronous recompute  ->  projection update
```
A projection or observer callback can NEVER create an input event; no
automatic retry; one bounded evaluation per state generation.

## Folder structure (delta from v1.0)

```text
Source/NexaStool4D/
  Custody/     ManifestPin.h (compiled-in sha constant), InputManifest,
               Sha256, ArtifactJson (strict: no NaN/Inf, no dup keys),
               IArtifactSource
  Domain/      TypedQuantity, StoolRecords, MarginProjector,
               AgreementChecker, VerdictText (canonical map)
  Projection/  NexaCustodyGateway (subsystem), StoolSceneFactory,
               FixedOverlaySet, TimelineState
  Interaction/ StoolHud, DrillDownWidget, CustodyBannerWidget,
               StoolPlayerController
  Tests/       CustodyTests, DomainTests, ProjectionTests
```
(Removed from v1.0: RecomputeWorker, OverlayPool, RecomputeTypes queue
machinery.)

## Honest display duties (from PS8-HONEST-DISPLAY-NUMBERS-v1.0.json)

Threshold clearance (+0.000001 N·m) shown with the proposal verdict; the
partial-vs-full sensitivity labels (1085.916935 vs 1472.871690 N·m/m);
required-µ lines (S1 ≥ 0.055253, S2 ≥ 0.138132) marked as requirements, not
floor facts; authored-model boundary text always visible.

## Test & detection plan

As v1.0, plus: **compiled-pin test first** (the constant in ManifestPin.h
must equal the pin-candidate value and a mismatched manifest must refuse),
allowlist violation refusal (**attempt to load an undeclared path →
refusal** — not a directory scan), TOCTOU test (file swapped between hash
and parse must be impossible by construction — the test feeds the same
buffer), split-anchor agreement tests (baseline AND proposal),
derived-clearance test (computed, never read from any file),
canonical-verdict-map completeness, loop-rule test (a projection update must
not trigger recompute). Fault injection with a v1.4-style registry/driver/
receipt (total error_count must be 0; outputs hashed).
