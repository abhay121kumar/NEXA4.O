# Protocol v4 — pass B3 split, and the blocker it revealed

Build: HEAD `2fff49c` + uncommitted working tree. Studio editor build exit 0, 0 compile errors.
Native suites **43/43 enabled** (44 registered, `models_smoke` disabled). Dependency checker **125 files, 0 violations**.

## 1. What changed in the contract

`kModelProtocolVersion` = **`v4-split-b3`**. v1/v2/v3 scores are not comparable with it.

B3 was one document asking for dimensions, materials, shapes, roles, material behaviour, precision and uncertainties.
It is now two, cut from the same template so **every field keeps the definition it had**:

| | B3a — `nexa/physical-sizes/v1` | B3b — `nexa/physical-materials/v1` |
|---|---|---|
| asks for | `dimensions`, `roles`, `precision` | `materials`, `shapes`, `material_behaviours`, `uncertainties` |
| why here | decides **what can be built**: a part whose role is `space` is what makes the planner demand `spatial.space-layout/v1` | refines something that already stands |
| if it fails | nothing can be built | the world stands; provider defaults cover the material |

Partial documents are handled by one change in `readDimensions`: it cleared `g.dimensions` unconditionally, so the
second document would have erased the first one's sizes. It now clears only when new sizes have arrived.

No ceiling was lowered. `withIds` already capped materials and shapes to one entry per part, and still does.

## 2. Timing — measured from raw transcripts, not from token counts

`builds/runs/20260920-230430/transcripts/` (8-part answer):

| call | pass | ceiling | measured | http |
|---|---|---|---|---|
| 001 | subject + systems | 120 | 16.3 s | 200 |
| 002 | parts | 420 | 66.9 s | 200 |
| 003 | how parts nest | 120 | 53.0 s | 200 |
| 004 | how parts connect | 768 | 76.4 s | 200 |
| 005 | **B3a sizes + roles** | **536** | **126.0 s** | 200 |
| 006 | **B3b materials + shapes** | **724** | **183.1 s** | 200 |

Before (`builds/runs/20260920-213648/transcripts/005-*`): one call, ceiling **1260**, **305.8 s** and still generating
when it was cut off.

The split moves the buildable state earlier; it does not make the run shorter. Total tokens are identical by design.

**Correction to my own earlier claim.** I said first geometry would appear "around 150 s". That was wrong twice over:
126 s is B3a's *own* duration, and B3a lands at **338.8 s** because four passes precede it. And in this run no
geometry appeared at all — see §4.

## 3. Correctness

`tests/unit/protocol_v4_tests.cpp`, **19/19**:

- the two halves divide the fields between them, nothing dropped, nothing asked twice
- every field keeps byte-identical definition to the single document
- neither half lowered any ceiling the single document had
- both halves enumerate only the parts that exist; roles and behaviours required per part by id
- **the second document does not erase the first's sizes, roles or precision** (the regression above)
- a part the materials pass ignored keeps its role and its size

Seven existing call-count assertions in `application_tests.cpp` rose by exactly one, because B3 is two questions now.
The indexed assertion in A9 is unchanged: the extra question is asked last. The scripted B3 answer was split into
`kSizes` and `kMaterials` matching the real contract.

## 4. Real Studio run — reached B3b, did NOT reach construction

`builds/live-verify/20260920-230344/`. Prompt, typed in the real application:

> Create a two-storey family home with three bedrooms, a kitchen and two bathrooms.

Every pass landed. 8 parts: `Foundation, Structural Frame, Roof, Walls, Floors, Three Bedrooms, Kitchen, Two Bathrooms`.
Assessment at 521.9 s: schema, reference, hierarchy, structural self-consistency all PASS.

**No geometry was built.** The exact blocker, from the log:

```
NexaRefused:   selection=Partial
  reason=no provider can construct all of this; primitive-concept yields a primitive concept:
         one primitive per part placed by hierarchy, no construction
         and leaves unsupported: spatial.space-layout/v1
         (occupied spaces need their own boundaries, placement and access:
          three_bedrooms, kitchen, two_bathrooms)
```

`storey-envelope` appears **nowhere in the log**. The chain, each link evidenced:

1. The answer has **no part with the role `level`** — the prompt said "two-storey" but named no floors.
2. With no level, the plan never requires `construction.storey-stack/v1`.
3. `storey-envelope` declares `needs = {construction.storey-stack/v1}`, so the registry does not consider it at all.
4. Only `primitive-concept` remains, and it cannot supply `spatial.space-layout/v1`.
5. Selection is Partial, admission refuses, nothing is drawn.

NEXA states this itself, in the words the planner generated:
**"the request asks for 2 stacked levels; only 0 were represented."**

So the space-layout capability built in Bridge B is real and correct, and it is unreachable for this request — not
because it is missing, but because the provider that carries it is never considered.

## 5. Failure handling

Verified in the same run, from the screenshots:

- the refusal is shown **twice** — pinned on the concept card and as the reply, now coloured as a refusal
- it names what is missing in generated words, never a capability id
- **the world is unchanged**: "The current world has been kept", viewport empty
- a refused **preview** used to return silently; it now logs `NexaPreviewRefused` once per distinct reason, which is
  what made this diagnosis possible at all

## 6. Where this stands

| level | status |
|---|---|
| Implemented | v4 split, partial-document safety, preview-refusal diagnostic, refusal rendered in the UI |
| Unit-tested | 43/43 native; 19/19 protocol v4; 31/31 space layout; 31/31 cancellation |
| Integrated | real Studio app, real 7B, full run to assessment; refusal and unchanged world confirmed by screenshot |
| **Product-accepted** | **No.** No room-bearing world has been constructed. No geometry has been rendered. |

## 7. The next blocking stage, from evidence

**Nothing creates the storeys the request asked for.** `request_anchor` already parses `level_count = 2`, and the
validator already reports "2 stacked levels; only 0 were represented" — so the gap is known and stated, but no stage
acts on it. Grounded completion (`PlanWorldCompleting`) fills what a *chosen* capability declares missing; here no
capability is ever chosen, so completion never runs.

This is the next thing to fix, and it is not a latency question.
