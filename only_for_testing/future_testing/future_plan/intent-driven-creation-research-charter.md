# Intent-Driven Physical Object Creation — Research Charter

**Status:** Thesis finalized. Investigation phase begins.
**Rule:** Each research claim gets tested and closed one by one, in risk order. No claim is revisited by argument once its experiment has answered it. No new architecture discussion until RC-1 is closed.

---

## 1. The Founding Question

> Why must the engineer be the assembly language?

Not "why must the engineer be the compiler" — the engineer today hand-authors the low-level representation (sketches, features, constraints, dimensions) directly. The feature tree is not the source; it is the assembly output that history forced humans to write by hand. The historically proven fix for this class of problem was not a better assembly editor. It was inventing a source language and a compiler.

**The trap to never re-enter:** CAD/CATIA is not the thing to improve, replace, or even name. It is one historical bridge between human intent and physical matter, built around 1960s machine constraints. Every prior escape attempt (KBE, generative design, text-to-CAD) died by measuring itself against CAD users doing CAD tasks, and collapsed back into a layer on top of geometry.

---

## 2. The Invariant (Acceptance Test)

Every architecture decision, experiment, and demo is measured against this one sentence:

> **Can a person who does not know any design tool create a correct physical object by expressing what they want, evaluating what the machine proposes, and never having to learn the machine's internal representation?**

Operational definitions of each term:

| Term | Operational meaning |
|---|---|
| Person who does not know | Study subjects have never operated a design tool. Any CAD literacy contaminates the result. |
| Correct | Both authorities satisfied: the person's judge approves it **in use, after living with it** (post-adoption retention, not demo lean-in), AND physics/manufacturing certifies it works (machine's jurisdiction). |
| Physical object | Loop closes at matter. A rendering proves nothing; manufacturing is where hidden underdetermination surfaces. |
| Expressing / evaluating | Only the native acts permitted: purpose, references, scenarios, reactions, choices, priorities, gestures, scrubbing time/viewpoint, holding physical drafts. Protocol audit: zero authoring, editing, or inspecting of anything representation-shaped. |
| Never learn the representation | Seeing pictures of the object is permitted (recognition direction). Excluded: acquired literacy — success must not improve across sessions because the *human* adapted to the machine. What improves with use must be the machine's model of the person. |

The moment any benchmark contains a CAD operator, the trap has closed again.

---

## 3. The Mental Model: The Judge

The postulate (Einstein-style construct — unobservable entity that makes all observations necessary):

> There is no picture of the wanted object in the head. What exists is an **evaluation function — the judge**: executable-only (can be run on proposals, never read out, even by its owner), and **partially unwritten** (on unprobed dimensions, values do not pre-exist; the verdict-event writes them).

Observations this makes into theorems rather than anomalies:

- Humans recognize flawlessly, specify terribly (recognition = running the judge; specification = asking a function to print its own source).
- Requirements surface late, on contact with proposals (they didn't exist before the probe).
- The perfectly-stated upfront spec still yields the wrong object (statements are secondhand guesses about one's own judge; preferences are constructed at elicitation).
- Comparisons easy, absolutes hard (comparative verdict = one clean run of the judge).
- Intent sharpens through the process (the judge is written by its own verdicts).

Falsifiable predictions of the model:

- **Path-dependence:** different proposal orderings converge the same person on different, each-genuinely-satisfying objects. Contract model predicts order-invariance. Measurable.
- Eliciting stated preferences *before* showing anything produces worse outcomes on unfamiliar dimensions (premature statement anchors the judge).
- No unique right object — a family of stable attractors.

Ethical consequence: probes write the judge, so there is no neutral probe sequence. Probe strategy must amplify the judge's own gradients, never steer toward what is cheap to make.

---

## 4. Architecture (Finalized)

### 4.1 The loop (replaces the linear pipeline)

```
Human seeds intent (purpose, references, scenarios — incomplete, by design)
        │
        ▼
┌──────────────────────────────────────────────┐
│  system infers a model of the human's judge  │
│        │                                     │
│        ▼                                     │
│  explores possibility space; selects the     │
│  few probes worth human attention            │
│        │                                     │
│        ▼                                     │
│  human perceives meaningful representation   │
│  (of options AND of their own wanting)       │
│        │                                     │
│        ▼                                     │
│  human reacts / chooses ── verdict ──────────┘
│  (each verdict refines the judge-model
│   and writes the judge itself)
│
▼ exit condition (not a step): system predicts verdicts ≈ perfectly
  AND one option sits stable under the judge
        │
        ▼
   physical object
```

Two machines inside, never conflated: **judge inference** (preference learning — what is wanted) steering **constrained search** (compiler/optimizer — what is possible).

### 4.2 The two oracles — jurisdiction rule

| Authority | Owns | Negotiable? |
|---|---|---|
| The judge (human) | *Wanted* — purpose, priorities, feel | Yes — it is the objective function |
| Physics / regulation | *Works* — stress, fatigue, moldability, safety code | No — it is the constraint set; infeasible candidates are never emitted or shown as buildable |

"I love it" is never a manufacturing decision; it is gradient data about the judge. When a verdict contradicts the person's own earlier stated constraint (e.g., loves the 95g design after stating "under 80g"), that is a conflict **inside the judge** — surface it ("was 80g real or a guess?"), don't silently enforce the stale statement. Human's own margins on their own private object are theirs to trade, with consequences shown and provenance recorded. Physics and safety are not.

### 4.3 The boundary contract

A representation can hold **anything** (4D Gaussian splats prove content was never the constraint) provided two mappings exist:

- **Inward:** every native human act is a defined update to the representation.
- **Outward:** every internal state is projectable into consequences a human can natively perceive and judge.

What must therefore be encoded internally (the only four requirements):

1. **Comparability** — proposals live in a space with directions ("more like the second one" must be executable).
2. **Addressability** — internal elements nameable by pointing/gesture, not by ID.
3. **Intent-linkage (provenance)** — every element carries which want it serves, which decision produced it, which verdict justified it. Precondition of the contract, not a feature: without it, "why is it heavier?" cannot be answered in intent vocabulary.
4. **Uncertainty as first-class** — every value tagged settled/guess; every judge-model region tagged written/unwritten. The probe strategy and attention budget are computed from this.

Plus one discipline: **lawfulness** — same state always manifests the same way; manipulations have consistent, immediate, resistant consequences. This is what allows perceptual intuition to form (sensorimotor contingency; Bach-y-Rita). Genuine conflicts must transmit as felt resistance; friction here is content, not bad UX.

Geometry appears nowhere in the required list. It is transient compiler output — materialized for an old machine or a check, then discarded. **Never stored as source of truth**, because whatever is persisted becomes what people work on, and that gravity is how every attempt collapses back into CAD.

### 4.4 What the source holds — the seven destroyed categories

The current interface accepts only geometry, so seven kinds of head-resident information are hand-compiled, exiled, or discarded. Reversed, this inventory is the source-language specification:

1. **Function** — what each region is for (currently destroyed on entry)
2. **Relationships/interfaces** — external things as first-class referents; "grips iPhone 15" stored as relationship, 76.2mm derived (currently compiled down, derivation lost)
3. **Loads & environment** — scenario-vocabulary load cases as source, compiled to boundary conditions (currently exiled to separate sim tools)
4. **Manufacturing intent** — process as generative constraint; every tolerance linked to the requirement demanding it (currently smeared implicitly across geometry)
5. **Priorities & trade-offs** — the resolved negotiation, not just the settlement (currently unrepresented; why revision is dangerous)
6. **Margins & uncertainty** — confidence attached to every number (currently flattened into false precision)
7. **Provenance** — the decision history, captured as byproduct of machine-mediated dialogue, git-style, never as documentation homework (currently lost at handoff)

All seven have partial precedents somewhere (FBS ontologies, constraint solvers, MBD/PMI, tolerance analysis). None is novel alone. The invention is the **inversion and unification**: all seven as one source of truth from which geometry is derived — iPhone-style, where every component existed and the invention was refusing the assumption that kept them separate.

### 4.5 Verification

- Continuous, not terminal: every design decision checked against the intent structure at the moment it's made; conflicts surfaced when cheap. Final verification = reading the structure and finding every line green + one holistic reaction (recognition, not inspection) — which cannot be decomposed away but requires no geometry literacy.
- Reported in intent vocabulary: "survives the 1.5m drop, grips in rain, 80g, prints in 4h."
- 4D scenario playback as display technology: scrub time through the object's *life* (assembly, grip, drop at t=1.3s, decade of vibration) the way one scrubs a 4D reconstruction.
- Physical drafts are part of the dialogue, not the finale — heft/feel have no faithful on-screen encoding.
- Attention budget is the governing law: silently decide where confidence is high and reversal is cheap; escalate where confidence is low and the decision is expensive. Failure mode is not wrong answers — it is **correct silence about the thing that mattered** (aviation mode-confusion). Rubber-stamp fatigue is the symmetric failure.

### 4.6 The manipulable representation of wanting

The genuinely new object: the system's live judge-model rendered back in the person's own vocabulary — every commitment visible, grabbable, with six pre-installed verbs (add, remove, tighten, loosen, reprioritize, point at examples). Tacit preferences become explicit lines in the structure when reactions reveal them. Validity test is **prediction, never resemblance**: does it predict verdicts not yet rendered? Prediction accuracy is the loop's internal score and the safety property that makes intuition safe to grow (a lying representation trains confident, systematically wrong instincts). Multiple coexisting projections of one model, picked per question — like matrix vs. wave mechanics.

The intent structure **outlives the session**: "same thing but for the new phone" = re-compilation against an already-trusted spec. Revision (80% of real engineering) becomes recompilation.

---

## 5. Differentiation (Audited Against Market, Aug 2026)

Everything in the market holds constant: geometry as source of truth, CAD as workspace, trained engineer as user, intent existing only at the moment of input and discarded after.

| Existing tech | What it actually is | Why it is not this |
|---|---|---|
| Generative design / topology opt (Fusion, nTop, Altair, NX) | Automates shape search under a **frozen, formalized spec** (preserve/obstacle geometry modeled in CAD, loads in newtons on selected faces) | Contract model automated. Engineer still compiles intent→formal constraints at entry and inspects geometry at exit. Explores shape space with intent fixed; we explore intent space itself. Choice is terminal and discarded — system learns nothing about the wanter. Cannot even accept "hold my phone on my bike in rain" as input. |
| Text-to-CAD (Zoo/Zookeeper, Backflip, AdamCAD) | Dictated geometry ("600mm diameter, 50mm thick, 200mm hole") producing a feature tree, working **alongside CAD** for CAD users | The voice keyboard. Changed the input device, kept geometry as the language and the tree as the product. Fails on actual intent ("vague prompts"). |
| Bayesian optimization | Sample-efficient search against an expensive oracle — today, physics simulations | Math we borrow with the oracle inverted: the human judge is the black box; the acquisition function is the attention budget. Nobody has done this inversion. |
| Constraint/parametric CAD, KBE, MBD/PMI, preference learning, interactive ML, design-by-example, HCI | Each holds one component | No component is novel. No system makes the three architectural commitments below. |

Three commitments no existing tool can adopt as features (they contradict its storage architecture):

1. Intent is the stored, versioned source of truth; geometry is transient compiler output.
2. The system maintains a persistent, predictive model of the **person** (the judge), not just the part. Nothing on the market models the wanter.
3. The loop assumes intent is incomplete and partially created by the process — elicitation, probing, provenance are the core machinery, not the input form.

Standing test for any future product someone shows: *Where does intent live after the session? What does the system know about the user on project two? What happens when the initial spec was wrong?* Today everything answers: nowhere, nothing, optimized wrong answers.

**4D Gaussian splatting** = existence proof of the read half (arbitrarily alien representation under a toddler-simple experience; look/move/scrub). It proves nothing about the write half — no write path, no intent linkage, no model of the viewer. The write half — human → model → world through native acts — **is the project.** Making = seeing + memory-with-obligations + active experimentalist projection + the two-oracle compiler.

---

## 6. Research Claims — Test, Kill Condition, Close, Move On

Sequenced by risk (NEXA discipline: validate the risky loop with a toy backend before building the real compiler — never let the safe claim queue in front of the risky one). Kill conditions are set **before** each experiment runs, Wright-style, so results cannot be negotiated with afterward.

### RC-1 — Sufficiency of native acts *(riskiest — run first)*

**Claim:** Purpose, examples, scenarios, comparisons, and judgments carry enough information to determine a correct engineering artifact. No irreducible geometry-authoring residue.

**Test:** Instrumented human-to-human study. Person with a real want × skilled fabricator. No channel prohibited — every channel **recorded** (words, references, gestures, reactions to proposals, sketches if spontaneously reached for). Object gets physically made; correctness judged by both authorities. Output = map of what information had to cross, in what order, and which channel carried what.

**Kill condition (set number before running):** If in ≥ N% of trials the person had to *author* shape (not react to it) for the object to come out right — i.e., a channel that is specification, not verdict — the thesis dies or gets bounded to domains where it survived.
**Cost:** Weeks. A notebook and a fabricator. No software.
**Status:** OPEN — this is the first thing to run.

### RC-2 — Judge inference within human patience

**Claim:** A machine can infer a usable judge-model from verdicts in few enough probes to fit inside human attention.

**Test:** Constrained object domain, hidden variant generator (parametric is fine — it's disposable scaffolding), probe strategy vs. random baseline. Metric: prediction accuracy on held-out verdicts vs. number of questions asked. Also test the path-dependence prediction (two orderings, same person class → different stable attractors) — this doubles as the falsification test of the judge model itself.

**Kill condition:** Convergence to X% verdict-prediction accuracy requires > Y probes (numbers fixed before running; Y calibrated to what a motivated person tolerates in one session). If killed: loop is theoretically sound, practically dead; research pivots to probe efficiency.
**Depends on:** RC-1 pass (needs to know which acts to accept as verdicts).
**Status:** OPEN.

### RC-3 — Verification in intent vocabulary is trustworthy

**Claim:** A person confirming through projections + scenario playback + physical draft reliably accepts objects they'd also accept after living with them, and rejects ones they'd reject. (Safety-critical: failure = confident acceptance of wrong objects at scale.)

**Test:** Same designs, two groups — intent-vocabulary verification vs. traditional inspection. Compare post-delivery satisfaction, defect discovery, and time-to-regret. Measure post-adoption retention, not demo reaction.

**Kill condition:** Intent-vocabulary group shows ≥ Z% more post-delivery rejections/regrets than inspection group. If killed: the projection layer is lying somewhere; find which property class leaks (candidates: heft, emergent whole-object qualities) and route those to physical drafts mandatorily.
**Status:** OPEN.

### RC-4 — The compiler direction works beyond toy parts

**Claim:** Intent structure (seven categories) → feasible geometry with full provenance chain, deterministically.

**Deliberately last among technical claims** despite being where the hands itch to start: best-evidenced (generative design, constraint solvers, topology optimization prove the pieces), pure engineering risk, not conceptual risk. Building it first is how this becomes text-to-CAD by accident — the tool exists, the interface collapses onto it.

**Test:** Only after RC-1–RC-3 pass: replace the hidden toy generator of RC-2 with a real intent-to-geometry compiler in one narrow domain; measure whether emitted objects pass the same physical correctness bar.
**Kill condition:** Cannot maintain determinism + provenance at realistic complexity (this would bound the architecture, not kill the thesis).
**Status:** OPEN — explicitly deferred.

### RC-5 — Intuition forms on the judge-representation *(slow track, gates nothing)*

**Claim:** Lawful, manipulable, resistant interaction with the wanting-representation grows genuine perceptual intuition over sessions (sonographer-style).

**Test:** Longitudinal only. Track whether users' unprompted, pre-verdict predictions of conflicts/outcomes improve with exposure — while confirming (per the invariant) that *task success* does NOT depend on this adaptation.
**Status:** OPEN — measure alongside everything; never a gate.

---

## 7. Standing Discipline (The Anti-Loop Rules)

1. **One claim at a time, in order.** RC-1 before anything else. No architecture debate reopens a closed claim; only a new experiment can.
2. **Kill conditions before data.** Numbers written down first. No post-hoc negotiation with results.
3. **No CAD benchmark, ever.** The metric is never "faster than CATIA at producing a model." It is the invariant sentence in §2. A benchmark containing a CAD operator = trap closed.
4. **The word "CAD" is banned from the design work** (permitted only in competitive audits like §5). Vocabulary drags the paradigm back — observed repeatedly in this very discussion.
5. **Never use the word "spatial."**
6. **Toy backends are honorable.** The risky claims (RC-1, RC-2, RC-3) are all testable with hidden parametric generators, human fabricators, and notebooks. The compiler waits.
7. **Reasoning and experiment alternate** — the cycle, not either alone. When argument starts recycling (it did, several times above), the next move is a measurement, and the measurement's design comes from the reasoning.
8. **Probe ethics:** amplify the judge's gradients; never converge the judge toward what is cheap to make. No neutral probe sequence exists — so the non-neutrality must be principled and auditable.

---

## 8. Immediate Next Action

Design the RC-1 protocol in full: subject recruitment criteria (zero design-tool exposure), object classes (at least one functional, one aesthetic-leaning, one interfacing-with-existing-part), fabricator instructions, recording instrumentation, the pre-registered kill number, and the channel-coding scheme for analyzing what crossed. That protocol document is the next artifact. Nothing else advances until RC-1 has a date.
