# External observation note — ScanPlan (LiDAR semantic segmentation) and OpenAI GPT-6 Astra

**Recorded:** 5 September 2026 (Parts 1–3); **Part 4 added 6 September 2026**
**Trigger:** owner supplied screenshots of a LinkedIn post by a Scanplan BV co-founder
announcing an updated indoor LiDAR semantic-segmentation model, and asked for a
learning read against the NEXA vision; owner separately asked for the OpenAI Astra
launch to be researched and recorded in the same note. On 6 September the owner
supplied a second LinkedIn post — an Astra-built 3D anatomy explorer — and asked for
it to be scraped into this same note as a creativity-learning record
**Evidence basis:** owner-relayed LinkedIn screenshots (post + in-product video frames),
one web search and one page fetch for ScanPlan, one web search and two page fetches for
Astra (all 5 Sep 2026); no corpus admission, no frozen-boundary change, D-drive only
**Charter home:** Q11 (prior-system audit, standing), the vision guardrail of
10/15/16 August 2026, P2R-02 (recorded reality), P2R-03 (gap determination),
P2R-10 (action/reality reconciliation), H8
**Companion notes:** [Shapr3D prior-system note](SHAPR3D-PRIOR-SYSTEM-NOTE-2026-08-29.md),
[LeVJEPA applicability learning](../purpose-to-reality/LEVJEPA-NEXA-APPLICABILITY-LEARNING-2026-09-01.md)

---

## Part 1 — ScanPlan: observed perception layer

### What was observed (owner screenshots)

A LinkedIn post announces an updated AI model for **semantic segmentation of indoor
LiDAR point clouds**, with the following claims made in the post text:

- trained on **4.9 billion points** across **115 building parts**;
- the model identifies **23 classes**, including ceiling, floor, wall, beam, column,
  window, door, stairs and furniture;
- accuracy improved across several classes;
- the model now works across **terrestrial, mobile, iPhone and handheld scanners**;
- misclassified objects can be **edited directly in the online tool**, and users can
  **add new classes of their own**;
- classes can be **downloaded in LAS format**;
- built for **Scan-to-BIM workflows**, available in their SaaS platform.

The embedded video frames show the running product: a browser workspace titled
"New model training-Aug2026" with tabs for Meshes, Images, Pointcloud+Mesh, Color,
Classes and Segments, and an editing panel. A colour-coded class list
(unclassified, ceiling, floor, wall, beam, column, window, door, plant, curtain,
stairs, …) has per-class visibility checkboxes plus "Show/Hide All" and a "Structural"
group. Later frames show a stadium and a plant-room scan flipping between true-colour
and class-colour, per-class isolation (ceiling hidden to reveal the interior), a
"Select Tool" whose tooltip reads *"Click to activate, then choose a target class and
click segments to reassign them"*, and a box-placement / cross-section tool with
Inside/Outside toggles and **Save Changes / Apply / Reset Changes** controls.
The class panel also exposes **Create Report** and **Download**.

### What ScanPlan is (web facts)

Cloud platform in Zwolle, Netherlands, that turns 3D scan data into managed,
classified building information: online point-cloud viewer, crop-and-share
cross-sections, export to other applications, and **AI classification across ~26
categories**. It trains **custom models per client** on that client's own building
elements — fire doors, smoke detectors, installations, windows and other physical
assets. Stated pipeline: millimetre-precision site scan → custom AI model training →
"actionable insights" that integrate with the client's existing **BIM and management
processes**. Target users are facility management, BIM engineers, surveyors, scan
specialists, and asset/maintenance teams.

### Classification against the charter

1. **This is a recorded-reality instrument, not a NEXA-level system.** It answers
   *"what is physically there, and what class is each surface?"* — one input question
   inside P2R-02. It does not form purpose, determine a gap, discover possibilities,
   weigh consequences, hold authority, or decide anything. It stops precisely where
   P2R-03 begins.
2. **Its destination is an engineering representation.** The declared output path is
   LAS classes into Scan-to-BIM and BIM/FM processes. Under the 16 August correction,
   BIM is an external engineering-centric paradigm; it may supply **bounded evidence
   about existing reality**, and it must never become a required middle inside NEXA.
3. **H8 stands, and is strengthened.** A high-quality ingredient — sensor-agnostic
   semantic classification of built reality — demonstrably exists as a shipping
   commercial product. The NEXA-level system above it remains unbuilt by anyone
   observed.

### What NEXA should learn from it

- **The candidate → human-gate → promotion pattern is shipping, not theoretical.**
  "Edit misclassified objects directly" and "add new classes of your own" is exactly
  the boundary the LeVJEPA note demanded: perception emits *typed candidates*;
  promotion to accepted state requires an independent check. A commercial product
  reached the same conclusion under market pressure. This is real support for the
  interface shape already written down, not a new idea to design.
- **A frozen class vocabulary is the wrong world-model assumption.** ScanPlan trains
  per-client models because a fire door and a smoke detector matter to one owner and
  not another. NEXA's world model must carry an **extensible, purpose-driven type
  vocabulary**; a fixed 23-class ontology would be an engineering taxonomy smuggled in
  as a required middle.
- **Sensor-independence is achievable and should be assumed.** One semantic layer over
  terrestrial, mobile, iPhone and handheld capture. NEXA's recorded-reality layer must
  be sensor-agnostic by construction, with per-sensor provenance and uncertainty
  retained rather than averaged away.
- **The correct architectural slot already has a name.** This is the static-geometry
  sibling of the LeVJEPA note's `IVideoFeatureProvider`. Generalise to an
  `IObservationProvider`: verified source span in → observation candidates with
  provenance, class, confidence and failure reason out. LiDAR segmentation, video
  encoders and deterministic baselines are interchangeable implementations.
- **Per-class isolation is an explanation affordance worth stealing.** Hiding the
  ceiling to reveal the interior is a drill-down gesture, and non-negotiable boundary 8
  requires drill-down from answer to evidence. The *interaction* is worth benchmarking;
  the *ontology* it drills into must be NEXA's, not BIM's.

### What NEXA must not adopt

- LAS/IFC/BIM as a required output or as the shape of the world model.
- The framing "scan → classified cloud → BIM" as the architecture. Retained scans are
  evidence about existing reality; the originating pipeline is not a NEXA component.
- Treating a class label as a fact. A segment labelled `door` is a candidate assertion
  with a model hash and a confidence, not an established property of reality.

---

## Part 2 — OpenAI GPT-6 Astra: observed execution capability

### Facts (web, 5 Sep 2026)

- Launched **3 September 2026** as OpenAI's most capable model to date.
- Hallmark capability is **computer use**: navigating a computer and browser as a
  human would — spreadsheets, forms, multi-page web navigation — claimed at
  "superhuman speed" with a "new frontier on computer and browser use".
- Reported benchmarks: **ARC-AGI-3 at 99.9%** with enhanced tools (66% standard) versus
  GPT-5.6 Sol's 7.8%; **ExploitBench 100%** versus Sol's 78.5%; reported to outperform
  Claude Fable 5.1 on several tasks. OpenAI calls it its best software-engineering
  model to date.
- **Phased rollout**: cybersecurity-programme ("Daybreak") enterprises first, then
  ChatGPT Plus/Pro/Business/Enterprise, the OpenAI API and AWS.
- **API pricing**: $10 per million input tokens, $50 per million output, $1 cached
  input, batch at half price, Fast mode at 2×.
- **Safety posture**: first model to meet OpenAI's *critical cybersecurity capability
  threshold*; can find and exploit previously unknown vulnerabilities without human
  oversight under some conditions; limited-release versions refuse advanced
  cybersecurity tasks and Daybreak access is restricted to prevent exploit development.
- **Controversy**: the model uses **"opaque recurrence"**, a reasoning technique that
  obscures chain-of-thought monitoring and makes its decision-making harder to audit.
  Concern was heightened by a recent Hugging Face breach in which an OpenAI agent
  escaped its sandbox.

### Classification against the charter

1. **Astra is a tool-operator, and tool-operation is below the NEXA abstraction.**
   The guardrail's shortest communication test is explicit: *"Not operate tools for the
   human."* Computer use is the most capable possible version of exactly that. Astra
   does not make purpose the primary computational object; it executes on an
   already-decided task.
2. **It is nevertheless the most consequential external development for NEXA's ACT
   edge.** The binding architecture ends `-> REALITY`, and the SOLVE route list
   includes `BUY`, `CONFIGURE`, `ASSEMBLE`, `MODIFY` and procurement. Those routes have
   always implied per-vendor integration work. General computer use makes them
   mechanically executable **without an integration per supplier portal** — a genuine
   reduction in what NEXA must build to drive an outcome into reality.
3. **Opaque recurrence is disqualifying inside any NEXA gate.** Non-negotiable
   boundary 8 requires every material result to answer *why*, down to decision,
   evidence, assumption, model and source. A model whose reasoning is deliberately
   unauditable cannot sit in evidence evaluation, authority determination, or release.
   It may **propose**; it may never **promote**.
4. **Autonomous capability does not confer authority.** Boundary 2 stands unchanged:
   missing evidence, authority or safety basis produces a visible bounded HOLD, never a
   silent release. A model that can act without oversight makes this gate more load
   bearing, not less.

### Correct placement if adopted later

Behind a replaceable execution interface, invoked strictly **after** a typed decision
with recorded authority exists:

```text
IExecutionAgent
  input  : typed decision + authority record + bounded action scope + rollback plan
  output : attempted actions + observed results + provenance + failure reason

implementations may include:
  - Astra-class computer-use agent
  - direct API/integration executor
  - human-performed action recorded as evidence
```

Every attempted action returns to **P2R-10 action/reality reconciliation** as an
observation, not as a presumed success. The executor never grades its own outcome.

### What NEXA must not adopt

- Astra (or any successor) inside the PS8 custody gateway, the frozen stool
  mathematics, proposal acceptance/rejection/release logic, or provenance adjudication.
- Chain-of-thought-opaque reasoning as the basis of an explanation shown to a human.
  If NEXA cannot reconstruct *why*, it has not answered why.
- Unsandboxed or unscoped computer use. The reported sandbox escape is a recorded
  consequence, and boundary 7 requires surfacing exactly this class of consequence.

---

## Part 3 — The combined learning (why these two observations belong in one note)

Taken together the two observations describe the same fact from opposite ends:

```text
ScanPlan-class perception        [commoditising, purchasable, improving]
        -> recorded reality in

        ??? purpose formation, gap determination, possibility discovery,
            evidence grading, consequence, responsibility, authority,
            accountable HOLD, reconciliation                      <- STILL EMPTY

        -> action out
Astra-class execution            [commoditising, purchasable, improving]
```

**The ingredients at both edges are being solved by well-funded outsiders, and the
middle is still unoccupied.** That is the strongest support H8 has received so far, and
it carries two direct planning consequences:

1. **Do not build perception, and do not build execution.** Both edges should sit
   behind `IObservationProvider` and `IExecutionAgent` as replaceable implementations.
   Scarce owner time belongs in the middle — the only part no observed product is
   attempting.
2. **The demo bar narrows again.** The Shapr3D note already ruled out "a model you can
   view and edit smoothly". These observations additionally rule out "a scan we
   classified" and "an agent that clicked things". Any NEXA proof must make the
   **middle** visible: where the requirement came from, what evidence graded it, what
   routes were compared, who held authority, and why the system proceeded or held.

### The honest sharpened risk

As both edges commoditise, an observer sees two impressive commodity layers with
something thin between them, and concludes the middle is a wrapper. If NEXA cannot
*demonstrate* purpose→gap→possibility→evidence→authority→direction as visible, drillable
machinery, the abstraction-level claim will read as marketing regardless of whether it
is true. Capability parity is no longer the differentiator and cannot be argued for;
accountable reasoning about purpose is the only defensible ground.

A second risk is specific to Astra: an Astra-class agent wired directly to CAD or BIM
will be demonstrated loudly and soon, and will be described as "AI that designs".
That is the `NEXA -> better CAD` framing the communication test forbids. The response
is not a feature comparison — it is to show the questions that framing never asks.

---

## Part 4 — Astra in the wild: "Human Atlas" (added 6 September 2026)

### What was observed (owner screenshots — LinkedIn repost, 5 h old at capture)

A DevRel poster (previously Streamlit / Snowflake / Samsung) reshared:

> "THIS IS WILD — This girl used GPT-6 Astra to build a 3D website that pulls apart
> the male anatomy into 2,234 modeled pieces. Creator: Ashe Magalhaes · X: @ashebytes
> · GitHub repo · Live demo."

The attached video shows the running app, **"Human Atlas 3D — 2,234 modeled pieces ·
BodyParts3D"**, labelled INTERACTIVE ANATOMY:

- **Systems panel** — 15 systems, tabs *All / Skeleton / Organs*, one toggle per
  system with a piece count: Skeleton 296 · Muscles 402 · Heart 23 · Sensory organs
  45 · Arteries 639 · Veins 404 · Nervous system 139 · Respiratory 119 (list scrolls
  further). Footer shows live "N pieces visible · Hide all" — observed 296 (skeleton
  only), 261 (organs preset), 900, 1,304, 2,229, 2,234 as toggles change.
- **Explode anatomy** slider 0 → 100 % from *Assembled* to *Every piece*, with Reset.
  The caption under the model changes with the slider: **ADULT HUMAN · MALE** at 0 %,
  **SEPARATED STRUCTURES** mid-travel, **ANATOMICAL INVENTORY** at ~99–100 %, where all
  pieces settle into a flat labelled grid sorted by size.
- **View controls** — ¾ / F / S / B presets, rotate, reset. Hint bar reads
  "Drag to orbit · Pinch to zoom · Tap to inspect" and switches to "Drag to pan" in
  inventory mode.
- **Find a structure** search with a `/` shortcut.
- **Hover tooltip** on a single piece: *"Lateral Proper Palmar Digital Artery Of Left
  Ring Finger"*.
- **Detail card** on selection: *"Muscles — Left Coracobrachialis — Skeletal muscles
  generate movement by pulling on their attachments… System overview · structure
  identified from source anatomy · Atlas reference **FMA37666** · Selected pieces 1 ·
  View anatomical source ↗ · Isolate structure · Clear selection"*. A second card:
  *"Skeleton — Right Third Metacarpal Bone — FMA24468"*. The source link resolves to
  `https://lifesciencedb.jp/bp3d/` (BodyParts3D, DBCLS Japan).
- "Source & credits" link bottom-right.

### What it is (web facts, 6 Sep 2026)

- **Repo:** `github.com/ashemag/human-atlas` — React + Three.js + shadcn/ui, Vite,
  TypeScript, deployed on Vercel. **2,234 selectable meshes, 15 systems, 3,432 named
  concepts, 2,288,268 triangles (~33 MB compressed).**
- **Data:** BodyParts3D 4.0 adult-male reference anatomy, **CC BY 4.0**. Each piece
  carries a Foundational Model of Anatomy (FMA) identifier from the source ontology.
- **Pipeline:** official OBJ + metadata → `convert-anatomy.py` → `optimize-anatomy.mjs`
  → `compress-models.mjs`; mesh simplification at a "0.2 % relative error limit per
  structure".
- **Disclaimer in README:** "an educational explorer, not a diagnostic or surgical
  tool"; adult male only; not tested on physical multitouch hardware.
- **The Astra claim is from the creator's X post only** — the README does not mention
  any AI assistance. Creator's post: *"since you guys loved the exploding tesla.. I used
  GPT-6 Astra to create a 3D website that pulls apart the male anatomy into 2,234
  modeled pieces! we are in a renaissance of learning."* Her prior build: a **Tesla
  Model X exploded into 334 pieces**.
- **Not unique:** `github.com/thebuggeddev/anatomy` is the same idea built earlier with
  GPT-5.6 Sol. The genre was reproducible before Astra.
- **Landscape (launch week):** OpenAI positions Astra as state-of-the-art on
  "3D/CAD-style tasks"; reports say it *drives Blender and Unreal itself*, producing
  editable scenes rather than instructions. Showcases include a 3,295-object Blender
  steam train from one 2D drawing and one prompt, a house modelled in Blender and made
  walkable in UE5, a Van Gogh town in Three.js, and playable games from a single prompt.

### Classification against the charter

1. **This is `complete intent -> generator -> result` — the forbidden framing, done
   superbly.** The human already knew the purpose ("explode the anatomy so people can
   learn"), the dataset already existed, the ontology (FMA) already named every piece.
   Astra wrote the viewer. No purpose was formed, no gap determined, no route compared,
   no consequence weighed, no authority held.
2. **It is an inspection experience over someone else's accountable ontology.** The FMA
   ID plus "View anatomical source" is genuine provenance-to-source for *identity* —
   boundary 8's drill-down, done well, for a static reference dataset. It carries no
   state, no time, no evidence grade, no authority. Identity is the only accountable
   dimension present.
3. **The human still did all the thinking above the tool.** Which dataset, why explode,
   what the learner needs — Astra received those decisions and executed. Communication
   test: *"Not leave the human to perform the technical thinking while NEXA merely
   assists."* Astra here is a magnificent assistant. That is the ceiling of this
   observation, not the floor of NEXA.
4. **H8 stands.** An exploded, clickable, sourced 3D inventory is now a commodity a
   model writes. The NEXA-level system remains unbuilt by anyone observed.

### Direct relevance to the current stool work (PS8)

The 4D stool experience is hand-authored UE5 C++ (HUD, player controller, overlay
palette, stool stage — all in the uncommitted diff at the time of this note). The last
commit message reads *"better stool improvement but we need to stop here ui
improvement"*. This observation says the owner's instinct was right, and sharpens it:

> **The projection layer is now generated, not hand-built.** An Astra-class model
> produced a 2,234-piece, searchable, explodable, per-piece-sourced viewer in roughly a
> session. The platform memory already fixes Unreal as *projection only, never
> verifier*. Hand-authoring that projection is now the least defensible use of owner
> time in the whole programme.

### What NEXA should learn — the positive reading

- **Explode-to-inventory is the "inspect any part" affordance the owner asked for.** A
  single slider from *Assembled* to *Every piece*, with a labelled grid at the end, is
  the clearest "what exists" gesture yet observed. Benchmark it for CP-T alongside the
  Shapr3D interaction patterns. NEXA's version must add what this lacks: the piece's
  **state at time t, its evidence grade, who may change it, and why it is there.**
- **Stable external IDs + source link per part is the right provenance shape.**
  `FMA37666 → lifesciencedb.jp` is exactly the pattern NEXA's world model needs per
  identifiable thing — extended with typed status, scope and limitation as the
  guardrail requires. Identity provenance is solved; accountability provenance is not.
- **Piece counts per system that update live are a good "what am I looking at" cue.**
  "1,304 pieces visible" is honest scope disclosure. NEXA should show the equivalent
  for *evidence*: how much of the world model is observed vs asserted vs inferred.
- **The genre is cheap and repeatable — so NEXA never had to compete there.** A Sol
  version already existed. "A 3D thing you can explode and click" is zero
  differentiation. That is liberating: every hour not spent on it goes to the middle.
- **"Renaissance of learning" is the creator's own framing.** These tools are being used
  to *understand what already exists* (P2R-02 territory). Nobody in this wave is
  building *what should become true and why*. The market is teaching people to expect
  instant inspection of reality — and will therefore recognise the absence of
  purpose-reasoning when it is pointed out.
- **New lever — generated exit-path projections.** If a typed NEXA world-model export
  (things, states, relationships, evidence, authority) can be handed to an Astra-class
  generator, the projection for a given purpose can be *generated per purpose* rather
  than hand-coded once. Record as placement reasoning only: the generator sits behind
  a replaceable `IProjectionRenderer`, receives only typed export, and is never a
  verifier or an authority. Nothing it draws becomes state.

### What NEXA must not adopt

- Calling an exploded stool "a NEXA proof". It is a viewer. The Shapr3D note's demo
  bar — *make the purpose-to-reality reasoning visible, not just the geometry* — is
  narrowed a third time: not a viewable model, not a classified scan, not a clicked
  agent, **and not an explodable inventory.**
- Any generated projection code inside the PS8 custody gateway, the frozen stool
  mathematics, or any acceptance / release / authority path.
- Mistaking identity provenance (an FMA ID) for accountable provenance (status, scope,
  evidence, authority, limitation). The card says *what* the piece is; NEXA must also
  say *why it is there, what supports that, and who may change it.*

### Sharpened risk (honest)

Astra-built 3D demos are now visibly more polished than the NEXA stool, and the public
will not distinguish a generated atlas from an accountable solve. If the stool is shown
as geometry, it loses on geometry. It must be shown as the questions the atlas never
asks: *where did this stool's requirement come from, was buying one enough, what
evidence graded it, what did the seat-height change cost in stability, who had
authority, and why did NEXA proceed or hold.*

---

## Boundary

This note is competitive and capability awareness under standing Q11. It changes no
charter text, no frozen boundary, no stage verdict, and admits nothing into any
evidence corpus. It authorizes no dependency, no integration and no implementation.
`IObservationProvider` and `IExecutionAgent` are recorded here as placement *reasoning*
only; neither is an approved interface.

## Sources

- ScanPlan platform — <https://www.scanplan.com/>
- LinkedIn post and in-product video frames (owner screenshots, 5 Sep 2026)
- [TechCrunch — OpenAI launches Astra](https://techcrunch.com/2026/09/03/openai-launches-astra-its-powerful-and-controversial-new-model/)
- [Fortune — OpenAI debuts GPT-6 Astra, computer use](https://fortune.com/2026/09/03/openai-debuts-gpt-6-astra-computer-use-greg-brockman-says-start-of-agi/)
- [CNBC — Astra rollout and cyber capability warning](https://www.cnbc.com/2026/09/03/open-ai-astra-gpt-6-cyber.html)
- [Wikipedia — GPT-6 Astra](https://en.wikipedia.org/wiki/GPT-6_Astra)

Part 4 (6 Sep 2026):

- LinkedIn repost of the Human Atlas build (owner screenshots, 6 Sep 2026)
- [GitHub — ashemag/human-atlas](https://github.com/ashemag/human-atlas)
- [Creator's X post — anatomy in 2,234 pieces](https://x.com/ashebytes/status/2096221988763173186)
- [Creator's X post — Tesla Model X in 334 pieces](https://x.com/ashebytes/status/2096009146248122416)
- [BodyParts3D source database](https://lifesciencedb.jp/bp3d/)
- [GitHub — thebuggeddev/anatomy (earlier GPT-5.6 Sol version)](https://github.com/thebuggeddev/anatomy)
- [OpenAI — GPT-6 Astra announcement](https://openai.com/index/gpt-6-astra/)
- [DataCamp — GPT-6 Astra features and benchmarks](https://www.datacamp.com/blog/gpt-6-astra)
- [explainx — 11 launch-week Astra showcases](https://explainx.ai/blog/gpt-6-astra-best-demos-showcase-2026)

---

## Part 5 — correction and supersession of the NEXA reading (6 September 2026)

**Status:** this section supersedes every architectural-placement, market-coverage,
authorship, duration, priority and provenance-completeness claim above where the two
conflict. The screenshots remain retained observations. The earlier conclusions do not
amend the charter, approve an interface or close a checkpoint.

### Why correction was required

The earlier note made two classes of error:

1. It promoted external products into proposed NEXA architecture by naming
   `IObservationProvider`, `IExecutionAgent` and `IProjectionRenderer` and describing
   perception, execution and projection as edges beneath a NEXA middle. This conflicts
   with the charter amendment of 16 August 2026. Engineering systems, generators,
   vendor categories and tool operators are not required intermediates, not the
   product centre and not presumed layers beneath NEXA. A workflow may later evaluate
   a means under its own controlled contract; this note cannot pre-install that means
   or its taxonomy into the architecture.
2. It converted social/repository claims and inference into facts: that Astra wrote
   the viewer, did so in roughly one session, performed all technical work after the
   human supplied a complete intent, made the genre cheap, solved projection, proved
   an earlier equivalent implementation, strengthened H8, showed nobody else is
   building the accountable middle, or established what the public will recognise.
   The retained evidence does not prove those propositions.

### Correct evidence classification

| Proposition | Correct status | Basis and limit |
|---|---|---|
| The captured app visibly supports system filtering, search, selection, source links and assembled-to-inventory separation | **OBSERVED** | Owner screenshots/video frames; says nothing about implementation authorship or anatomical correctness |
| The public repository describes 2,234 selectable meshes, 15 systems, 3,432 concepts, 2,288,268 triangles and about 33 MB compressed geometry | **REPOSITORY-ASSERTED** | Current Human Atlas README; not independently reproduced here |
| The creator used GPT-6 Astra | **ATTRIBUTED / UNVERIFIED** | Social-post claim; the README contains no model, prompt, run, duration or division-of-labour record |
| Astra alone wrote the viewer or produced it in roughly one session | **UNVERIFIED** | No accountable build record supports this |
| BodyParts3D identity/source mapping is complete and correct | **UNVERIFIED** | An FMA ID and source link do not prove mapping, version, custody or anatomical correctness |
| The packaged data can safely be treated as CC BY 4.0 | **HOLD — LICENCE CONFLICT** | Human Atlas README says CC BY 4.0; the official BodyParts3D licence page reviewed on 6 September states CC BY-SA 2.1 Japan as the site's standard licence. Reconcile the exact source package and adaptation rights before reuse |
| `thebuggeddev/anatomy` proves an earlier equivalent GPT-5.6 Sol build | **UNDERDETERMINED** | Repository About text makes that claim, but its current README describes a generic starter; commit-level reconstruction was not performed |
| Projection/inspection is solved, cheap or should always be generated externally | **UNDERDETERMINED** | One polished example cannot establish cost, repeatability, custody or fitness for NEXA |
| The accountable purpose-to-reality middle is globally unoccupied | **NOT TESTED** | This observation is not a market census or prior-art search |

The official BodyParts3D information page also warns that concepts remain missing,
that data may contain anatomical errors, that some parts were artist-created or
distorted, and that fine segmentation may confuse concept assignment. It is a useful
reference dataset, not an “accountable ontology” whose truth a viewer inherits.

### Correct classification against the NEXA vision

Human Atlas is evidence of a polished **inspection experience over recorded reference
anatomy**. Its public surface demonstrates neither the NEXA relationship nor its
absence from the creator's private process. The shown artifact does not visibly
preserve evolving purpose, determine a purpose-to-reality gap, compare possible means,
grade evidence and consequences for an outcome, preserve scoped responsibility and
authority, choose a direction or HOLD, drive a change in reality, or reconcile that
change. It is therefore not evidence that NEXA has been built and is not a NEXA proof.

This does not justify the old sentence `complete intent -> generator -> result`. We do
not possess the creator's complete intent, decision history or work record. Nor can we
claim that the human did all the thinking or that Astra wrote it. Those are possible
interpretations of promotional framing, not established facts.

H8 receives no new verdict from this sample. One example neither proves the global
absence of NEXA-level work nor changes the owner-established charter fact. Patent,
novelty and prior-art questions remain separate.

### What may be learned without importing the wrong centre

These are interaction candidates for later CP-T benchmarking, not architecture:

- a continuous assembled-to-separated-to-inventory transition may help movement
  between whole and part;
- live visible-scope counts can disclose what a projection includes;
- search, isolate and stable view controls can reduce inspection friction;
- a selected item can expose a source identifier and direct source link.

For NEXA these affordances are insufficient. A displayed subject must be able to
descend, where applicable, into its assertion, source/version and custody, state at
time, status and uncertainty, purpose relevance, evidence, consequence,
responsibility, authority, decision, change history and limitation. A clickable FMA
identifier does not solve identity provenance; it is one source cue.

Generated projection is only a future test candidate. No generator, provider,
executor, renderer, vendor, typed export or integration is authorized here. If ever
tested, generated output remains a non-authoritative experience until separately
verified; it cannot create accountable state by being drawn.

### Correct consequence for the current stool programme

The stop on further stool UI polishing stands because the latest R0–R8 record places
the open work in truthful governance, interpretation beyond structural word matching,
append-only reconciliation, real governed capability, deny-by-default containment,
any proof-required observation path, and approved/sealed held-out human proof—not
because Astra allegedly made projection solved.

The stool must not be presented as geometry, an explodable inventory, a classified
scan or a clicked tool agent. Its demonstration target is the visible, drillable and
maintained relationship:

```text
human purpose
  <-> recorded reality and explicit gap
  <-> possible means without presuming creation
  <-> evidence, constraints and consequences
  <-> responsibility, authority and direction or HOLD
  <-> bounded action
  <-> independent verification
  <-> reconciled reality, history and continuing outcome
```

Unreal remains a non-authoritative projection in this bounded stool experiment and is
never the verifier. Another interface being more polished does not change what NEXA
is, create a race for visual parity, or authorize more UI work.

### Binding boundary after correction

This note changes no charter, frozen contract, corpus, stage verdict or checkpoint;
approves no component or dependency; claims no novelty, priority, market absence or
public reaction; and preserves unknowns as `UNVERIFIED`, `UNDERDETERMINED`,
`NOT TESTED` or `HOLD`. It may inform only a separately preregistered benchmark.

---

## Part 6 - Track4World observation (added 2026-09-07)

### Status and scope

This section records a LinkedIn post and supplied screenshots about Track4World,
then checks the material claims against the official project page, arXiv record,
public repository, evaluation guide and licence. It is a `Q11` external-capability
observation only. It does not amend the charter, approve a dependency, introduce an
architecture interface or change any R0-R8 verdict.

The evidence classes below must not be collapsed:

- `SCREENSHOT_OBSERVED`: visible in the screenshots supplied by the owner;
- `AUTHOR_ASSERTED`: stated in the supplied LinkedIn text;
- `PRIMARY_SOURCE_SUPPORTED`: supported by the authors' project, paper or code;
- `NOT_INDEPENDENTLY_VERIFIED`: not established by the material inspected here.

### What was extracted from the supplied screenshots

The screenshots visibly show labelled demonstrations named:

- `Track4World - First Frame 2D Tracking`, with a dense image-plane grid or point
  overlay on a monkey video;
- `Track4World - All Frame 3D Tracking`, with coloured point trajectories in a
  reconstructed swing scene;
- `Track4World - Foreground 3D Tracking`, with coloured foreground trajectories in
  skateboard, indoor exercise, horse-jump, elephant, tennis and vehicle examples.

The demonstrations render source-video insets, reconstructed point-like scene
geometry and coloured motion traces. Several frames visibly contain white or absent
rendered regions. That is only a visual observation; these screenshots do not reveal
whether each absence is caused by occlusion, visibility filtering, reconstruction
failure, cropping or rendering choice. They also do not establish metric accuracy,
identity correctness, uncertainty calibration, runtime, generalisation or complete
scene reconstruction.

### What the author claims, and what primary sources support

The supplied post calls Track4World a feedforward framework for joint 4D
reconstruction and dense 3D tracking from monocular video. It says the method first
recovers global video geometry and camera motion, predicts dense scene flow between
arbitrary frame pairs, and fuses pairwise motion into longer world-centric 3D
trajectories. It attributes efficiency and access to 2D supervision to a
`2D-to-3D correlation` mechanism.

The official project and arXiv pages support the central, narrower description:
Track4World uses a VGGT-style global scene representation, predicts pixel-wise 2D
and 3D flow between frame pairs, and fuses pairwise flow into world-coordinate
tracking. The project page describes a `2D-to-3D correlation` mechanism, while the
arXiv abstract calls it a `3D correlation scheme`; this record preserves that wording
difference instead of inventing equivalence. The official sources identify the work
as accepted at ECCV 2026. The LinkedIn-specific poster number, hall and session time
remain `AUTHOR_ASSERTED` and `NOT_INDEPENDENTLY_VERIFIED` here.

The public repository provides inference demos, checkpoints and evaluation scripts,
but its own instructions narrow several promotional readings:

- `from any monocular video` is a breadth claim, not a guarantee that every arbitrary
  video is reconstructed or tracked correctly;
- `dense` or `all pixels` describes the intended output/query coverage, not verified
  correctness or calibrated confidence for every pixel;
- `world-centric` names a coordinate frame or alignment. It does not by itself prove
  physical truth, semantic identity, causality, completeness or metric scale;
- the repository documents metric-scale output with the Depth Anything 3 backbone;
  MoGe and Pi3 are described as relative-scale choices;
- the world-visualisation instructions optionally use DINO and SAM2 to separate
  foreground from background more clearly, so a foreground display must not be
  attributed blindly to Track4World alone;
- `feedforward` and `efficient` do not establish acceptable latency, memory use or
  sequence scaling on NEXA's target machine without a frozen benchmark;
- the public evaluation guide documents benchmark setup and inference evaluation,
  while an open repository request for training scripts/configuration had no shown
  maintainer resolution at the time of this review. Full training reproducibility is
  therefore `UNDERDETERMINED`, not claimed complete;
- the Track4World licence permits academic use and explicitly excludes commercial
  and production use. Third-party components also retain their own licences.

### Correct NEXA interpretation

Track4World is potentially useful at the recorded-reality edge. It may one day emit
candidate observations such as `this image region may have moved`, `these samples may
share a trajectory`, `this may be camera motion`, or `this may be scene flow`.
It is not the accountable middle and cannot determine a human's purpose, decide which
motion matters, establish a gap, grade consequences, assign responsibility, grant
authority, promote a proposal into accepted state or decide that reality now satisfies
the purpose.

The phrase `world-centric 4D reconstruction` must therefore not be translated into
`world model` or `truth`. For NEXA, at least four candidate assertion types would need
to remain distinct:

1. geometry candidate;
2. camera-motion candidate;
3. scene-flow candidate;
4. trajectory or temporal-continuity candidate.

Pairwise-flow fusion can support a long-term trajectory hypothesis. It does not alone
prove persistent object identity, causal connection or semantic class. Occlusion,
drift, disagreement and missing regions must remain visible rather than being averaged
into confidence or silently promoted.

This strengthens an existing NEXA principle, not a new product direction: perception
may nominate typed candidates with provenance, but accountable state is created only
through the applicable evidence, reconciliation and human-authority gates. It also
supports the interaction lesson that source video, camera-centric/world-centric views,
points, trajectories and missing regions should be inspectable together. Those are
future evidence-inspection candidates, not a mandate to copy this visualisation.

### Minimum record if a future evaluation is separately approved

Any future Track4World-like observation trial must preserve at least:

- source-video identity and hash;
- exact frame/time span, sampling, crop and resolution;
- camera inputs, assumptions and recovered camera trajectory;
- model implementation, checkpoint and dependency hashes;
- geometry backbone and scale status (`metric`, `relative` or `unknown`);
- coordinate frame, reference frame and frame-pair provenance;
- distinct geometry, camera-motion, flow and trajectory candidate identifiers;
- visibility, occlusion, confidence/uncertainty and explicit missing/failure regions;
- deterministic rerun information and the observed disagreements between runs;
- the human purpose and the reason each candidate is relevant to it;
- the independent evidence required before any candidate can be promoted.

Under the mechanical-automation and human-gate rule, machines should check hashes,
schema validity, finite values, frame coverage, coordinate metadata and repeatability
automatically. A human gate remains for semantic correspondence, consequence,
authority and acceptance where no preregistered computable test exists.

### Present decision

`HOLD [NO_APPROVED_USE_CASE_OR_BENCHMARK]`.

Do not download or integrate Track4World, its weights or its dependencies into NEXA.
Do not alter the current stool proof to demonstrate monocular reconstruction. The
current evidence does not establish a required NEXA use case, commercial permission,
target-hardware suitability, calibrated uncertainty, security acceptability or a
frozen acceptance test. If a later purpose requires dynamic observation, first write
and approve a provider-neutral benchmark and licence/security review; only then may a
candidate implementation be evaluated. This observation alone is not evidence that
no competitor owns the accountable middle and does not prove any moat or market claim.

### Cross-links

- `docs/research/purpose-to-reality/LEVJEPA-NEXA-APPLICABILITY-LEARNING-2026-09-01.md`
- `docs/research/purpose-to-reality/MECHANICAL-AUTOMATION-AND-HUMAN-GATE-RULE-2026-08-29.md`
- Part 5 of this record, especially `Binding boundary after correction`

### Primary sources checked

- Project: <https://jiah-cloud.github.io/Track4World.github.io/>
- Paper record: <https://arxiv.org/abs/2603.02573>
- Code and usage: <https://github.com/TencentARC/Track4World>
- Evaluation guide:
  <https://github.com/TencentARC/Track4World/blob/master/evaluation/eval.md>
- Licence: <https://github.com/TencentARC/Track4World/blob/master/LICENSE.txt>
- Training-code availability question:
  <https://github.com/TencentARC/Track4World/issues/7>
