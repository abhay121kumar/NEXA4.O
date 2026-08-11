# Experiment Ladder — From Smallest Question to Full Demonstration

**Goal of the ladder:** Demonstrate experimentally that a human with little or no CAD training can converge to a valid engineering design through evaluation and feedback, while the machine handles the underlying representation.

**Method of the ladder:** Twelve questions. Each is a problem statement implementable as a small program. Each has a pre-registered decision rule — the number is written before the experiment runs. Each answer either goes in the bucket (validated requirement) or out (rejected assumption), and the answer of question N is an input to the design of question N+1. Nothing is assumed; everything we discussed is here only as a hypothesis waiting for its number.

**Standing test domain:** Small 3D-printable functional objects (phone stand, wall hook, bottle-cap opener, cable holder). Chosen because: cheap to physically make (closes the loop at matter), rich enough to have real trade-offs (strength/weight/print-time/grip), and completely outside any CAD vocabulary for the subject. The variant generator behind the curtain is a hidden parametric model — disposable scaffolding, never shown, never named.

**Transparency rule:** Every experiment logs raw data (all proposals shown, all verdicts, timestamps, all model states) to plain files. Anyone must be able to re-run the analysis from the logs. No result counts unless it is reproducible from the log alone.

---

## PHASE 0 — Is there anything to measure at all?

### Q1. Is the human verdict a signal or noise?

**Problem statement:** When the same person sees the same proposal twice (separated in time, reordered, re-rendered), do they render the same verdict?

**Why this is the smallest question:** Every later experiment learns from verdicts. If verdicts are random — if the judge has no test-retest stability — then nothing can be inferred from them and the entire architecture is unfounded. This must be measured before a single line of learning code is written.

**Program to write:** A viewer that shows one rendered object at a time from a fixed pool of ~30 pre-generated variants. Session 1: subject rates keep/reject and picks preferred from pairs. Session 2 (next day, shuffled order, slightly different camera angles): same pool. Log everything.

**Measurement:** Test-retest agreement rate on pairwise choices; agreement on keep/reject.

**Decision rule (fix numbers before running):** Pairwise agreement ≥ 80% → verdicts are signal, proceed. 65–80% → signal with noise; all later models must be probabilistic, and every later sample size doubles. < 65% → the judge as measurable entity is dead in this domain; stop and rethink the verdict channel before anything else.

**What the answer feeds forward:** The noise floor of the judge. Every convergence number in Q3–Q12 is meaningful only relative to this floor.

---

### Q2. Which verdict format carries the most information per second of human attention?

**Problem statement:** For the same underlying preference, which probe format extracts it most efficiently: absolute rating (1–5 stars), binary keep/reject, pairwise choice (A vs B), or ranked triple?

**Why now:** The whole conversation predicted comparisons beat absolutes (one clean run of the judge vs asking it to be its own measuring instrument). That is a hypothesis, not a fact. The answer decides the probe format for every subsequent experiment — getting this wrong taxes every later result.

**Program to write:** Extend the Q1 viewer: same variant pool, four question formats, randomized. Ground truth = the subject's own exhaustive pairwise ranking done at the end of the session (slow, but done once).

**Measurement:** Bits of ranking information recovered per question format, per second of subject time. Also: subject-reported effort per format.

**Decision rule:** Adopt whichever format wins on information-per-second. If absolute ratings win (contradicting the thesis), the judge model's "comparisons easy, absolutes hard" claim is weakened — record it, adopt ratings anyway, and flag the mental model for revision.

**What feeds forward:** The standard probe unit used by Q3–Q12, with its measured information yield.

---

## PHASE 1 — Can a machine learn the judge?

### Q3. Can a machine predict the next verdict from past verdicts — and how fast?

**Problem statement:** Given N verdicts from one person in the toy domain, how accurately does a model predict verdict N+1, as a function of N?

**Why now:** This is the judge-inference claim stripped to its core. No probe strategy, no dialogue — just: is the wanting learnable at all, and what is the raw convergence curve?

**Program to write:** Hidden parametric generator (6–10 parameters). Preference-learning model (start simplest: Bradley-Terry / logistic on parameter differences; upgrade to Gaussian-process preference learning only if the simple one plateaus). Random probe selection (deliberately dumb — Q4 measures the value of being smart). Live held-out prediction accuracy after every verdict.

**Measurement:** Prediction accuracy vs number of verdicts, per subject. The curve, not one point.

**Decision rule:** Reaching (noise-floor − 10%) accuracy within 40 verdicts → learnable, proceed. Requires 40–100 → learnable but attention-expensive; Q4 becomes make-or-break. > 100 verdicts (a full hour of a bored human) → loop is practically dead in raw form; the program pivots to probe efficiency research before anything else advances.

**What feeds forward:** The baseline convergence curve — the number every later intervention must beat.

---

### Q4. How much attention does intelligent probing save?

**Problem statement:** Does choosing the next proposal to show by expected information gain (active learning) reduce verdicts-to-convergence versus random probing — and by how much?

**Why now:** The "attention budget" was claimed to be the core intelligence of the loop. This measures whether that claim buys anything, and quantifies the tradeoff: computation spent selecting probes vs human attention saved.

**Program to write:** Same rig as Q3 plus an acquisition function (expected information gain / uncertainty sampling over the preference model). Randomized A/B within subjects: half the sessions random probes, half active.

**Measurement:** Verdicts needed to reach the same prediction accuracy, active vs random. Selection compute time (must stay under ~2s or it changes the human experience).

**Decision rule:** ≥ 30% reduction in verdicts → the attention budget is real machinery, in the bucket. 10–30% → useful, not central. < 10% → the loop's "core intelligence" claim is out of the bucket; convergence rides on model quality and verdict format instead. Record either way.

**What feeds forward:** The probe selector (or its rejection) used in every later experiment.

---

### Q5. Is convergence path-dependent — does the order of proposals change what the person ends up wanting?

**Problem statement:** Two different probe orderings for the same person on the same task: do they converge to the same preferred region, or to different, each-genuinely-satisfying attractors?

**Why now:** This is the falsification test of the judge model itself — the strongest prediction it makes that the contract model does not. Path-dependence found → the judge model (verdicts write the judge) survives; probe ethics becomes a real requirement. Order-invariance found → the mental model simplifies enormously: intent pre-exists and is merely revealed, several architectural burdens (probe ethics, ordering strategy) drop away.

**Program to write:** Same rig; two scripted orderings (e.g., start-from-extremes vs start-from-center). Within-subject across two similar-but-distinct tasks, and between-subject on identical tasks. End-state: final preferred variant + satisfaction score + a delayed re-verdict a week later.

**Measurement:** Distance between converged regions across orderings; satisfaction equality; stability of satisfaction after a week.

**Decision rule:** Converged regions differ by more than the judge's own noise floor (from Q1) while satisfaction stays equal → path-dependence confirmed, judge model in the bucket, probe-ethics requirement activates. Regions coincide within noise → judge model revised toward "stable latent preference," and the charter's ethics section is rewritten from data.

**What feeds forward:** Which mental model the product is actually built on. This is the experiment that decides theory, not just parameters.

---

## PHASE 2 — Does intent expression help, and how do conflicts resolve?

### Q6. How much is stateable up front — what does seeding with native acts actually buy?

**Problem statement:** When the person first expresses intent in native acts (purpose in words, pointing at reference objects, a usage scenario), how much does that seed reduce the verdicts needed versus starting cold?

**Why now:** The thesis says intent is partially stateable and partially discovered through verdicts. This measures the split — the single most product-shaping ratio in the whole program. If seeding buys almost nothing, the product is nearly pure evaluation-loop. If it buys most of the convergence, the dialogue front-end deserves the investment.

**Program to write:** A seeding front-end: free-text purpose, selection of 2–3 reference images from a gallery, one scenario sentence. A simple mapper from the seed to a prior over the hidden parameters (rule-based first; an LLM mapper is permitted here because it only sets the prior — the deterministic loop still does the converging). A/B: seeded vs cold-start, same subjects, matched tasks.

**Measurement:** Verdicts-to-convergence with and without seed; where the seed prior was right vs misleading (a wrong prior can be worse than none — measure that explicitly).

**Decision rule:** Seed reduces verdicts ≥ 40% → dialogue front-end in the bucket as a major component. 10–40% → in, as a minor component. ≤ 10% or negative (misleading priors) → out; the product opens with proposals, not questions — a huge simplification, discovered for the price of one experiment.

**What feeds forward:** The stateable/discovered ratio; the front-end's weight in the product.

---

### Q7. When a verdict contradicts a stated constraint, what is the right move?

**Problem statement:** Person stated "must be under X" and then prefers a proposal that violates it. Comparing three machine behaviors — silently enforce the stated constraint, silently follow the verdict, or surface the conflict and ask — which produces better final satisfaction and fewer late regrets?

**Why now:** The two-oracle architecture claims stated constraints are often guesses and surfacing conflict is the most informative event in the loop. That is a design decision with a measurable answer, and it decides the conflict-handling module.

**Program to write:** Inject a soft constraint into the seeding step (subject states a limit). Generator deliberately includes attractive over-the-limit variants. Three-arm randomized behavior. Post-session and one-week-later satisfaction; count of "I wish it were different" statements.

**Measurement:** Final satisfaction, regret at one week, subject trust rating of the system, per arm.

**Decision rule:** Surface-and-ask wins on satisfaction and trust → conflict-surfacing in the bucket as core mechanic. Silent-enforce wins → constraints are firmer than the judge model claims; revise. Silent-follow wins → stated constraints are nearly worthless; the seeding design of Q6 gets downgraded.

**What feeds forward:** The conflict-resolution policy, chosen by data.

---

### Q8. Can hard feasibility run invisibly without hurting convergence or trust?

**Problem statement:** When physics/manufacturing constraints silently restrict what is ever shown (no infeasible proposal ever appears), does the person still converge as fast and end as satisfied as when infeasible-but-attractive options are visible (labeled as concepts)?

**Why now:** The two-oracle layering says the judge never votes on feasibility and never sees infeasible candidates. But the probe-theory says boundary-breaking concepts can be maximally informative probes. These two claims conflict at the edge. Only measurement decides the tradeoff: information gained from concept-probes vs confusion/false-hope cost.

**Program to write:** Add a real feasibility filter to the generator (printability rules: minimum wall, overhang limits, print time cap). Two arms: strict-invisible (filter silent) vs concept-permitted (occasionally show labeled infeasible probes, then return the nearest feasible: "closest thing to what you loved that can exist").

**Measurement:** Convergence speed, final satisfaction, and a specific failure count: how often the concept-arm person anchors on something they cannot have.

**Decision rule:** Concept-probes speed convergence ≥ 20% without raising anchoring-disappointment → in the bucket, with labeling protocol. Otherwise → strict invisibility wins; simpler product.

**What feeds forward:** The feasibility-boundary policy and the compiler's contract with the probe selector.

---

## PHASE 3 — Does it survive contact with matter?

### Q9. Does intent-vocabulary verification predict acceptance of the physical object?

**Problem statement:** The person approves a design through projections only — renders, reported properties in their vocabulary ("holds your phone at this angle, survives a table-height fall, prints in 3 hours"), and scenario playback. When the object is then printed and handed to them, does acceptance hold?

**Why now:** This is the safety-critical claim. Everything before it converged on renders. If screen-approval does not predict in-hand acceptance, the loop manufactures disappointment and a mandatory physical-draft stage must enter the loop earlier. The tradeoff being measured: cost of physical drafts vs cost of wrong acceptances.

**Program to write:** Full pipeline for the first time: converged design → actual 3D print. Verification report generator (template-based, from the parametric truth — no free-form generation, so every stated property is mechanically true). Acceptance measured at hand-over, after one day of use, after one week of use.

**Measurement:** Screen-acceptance vs in-hand acceptance vs one-week retention. Classify every gap: which property leaked (weight-feel, texture, size misjudgment, emergent whole-object reaction)?

**Decision rule:** In-hand acceptance ≥ 85% of screen-acceptance and one-week retention ≥ 75% → projection verification in the bucket. Below → identify the leaking property classes and re-run with a mandatory cheap draft print inserted before final; if the draft closes the gap, the loop gains one physical stage as a permanent requirement.

**What feeds forward:** The verification protocol of the final product, and the list of properties that must be verified physically.

---

### Q10. The closed loop: can an untrained person get a correct object end-to-end through native acts only?

**Problem statement:** One person, zero design-tool experience, one real want from the toy domain. Seed → probe loop → conflict handling → feasibility filter → verification → print → live with it. Audit: at no point did they author, edit, or inspect anything representation-shaped.

**Why now:** This is the invariant sentence made into a single trial — assembled entirely from components whose numbers were already earned in Q1–Q9. Nothing in this experiment is new; that is the point. If it fails, the logs show exactly which validated component broke under composition.

**Program to write:** Integration of everything above into one session flow, plus the audit logger: every screen, every input, every second, classified as native-act or representation-touch. A single representation-touch voids the trial.

**Measurement:** Success = correct object (both authorities: person's one-week retention AND the object physically performing its stated function under test — the hook holds the stated weight, the stand holds the phone at the stated angle). Session time. Verdict count. Audit cleanliness.

**Decision rule:** ≥ 60% of trials succeed (n ≥ 10 subjects) with clean audits → the demonstration exists; the thesis has its first standing proof. 30–60% → real but fragile; failure analysis ranks the weakest component. < 30% → decompose failures against Q1–Q9 numbers to find which validated result didn't survive composition.

**What feeds forward:** The first honest headline result — and the failure taxonomy that becomes the product's hardening backlog.

---

## PHASE 4 — Does it stay true?

### Q11. Does success depend on the person adapting to the machine?

**Problem statement:** Compare first-session subjects to fifth-session subjects. Does success rate or speed improve because the *human* learned the machine's quirks — phrasings that work, patterns in what it shows?

**Why now:** The invariant's hardest clause: "never having to learn the machine's internal representation" extends to never acquiring covert literacy. If veterans outperform novices for human-adaptation reasons, the machine has trained its users — the old conscription in a conversational mask. What is allowed to improve with sessions is the machine's model of the person, nothing else.

**Program to write:** No new software — a study design over the Q10 rig. New-subject cohort vs returning cohort on matched tasks. Language-drift analysis on the seed transcripts (do veterans' phrasings converge toward machine-friendly patterns?).

**Measurement:** Success rate and verdict count, novice vs veteran, corrected for the machine's accumulated judge-model (veterans re-run with their judge-model wiped, to isolate the human-side adaptation).

**Decision rule:** Wiped-model veterans perform like novices → clean; the improvement was the machine's. Wiped-model veterans still outperform → the human adapted; find what they learned, and redesign that surface until novices match them.

**What feeds forward:** Proof (or repair) of the invariant's covert-literacy clause.

---

### Q12. Does the intent structure pay rent — is revision recompilation?

**Problem statement:** A subject who completed Q10 returns: "same thing, but for my new phone / for my kitchen instead of desk / stronger." Does the stored intent structure make the second convergence dramatically cheaper than the first?

**Why now:** The commercial and engineering heart of the thesis: revision is 80% of real work, and the claim is that a persistent intent-model turns revision into recompilation against an already-trusted spec. This is also the experiment that measures the product's compounding value — the thing no market tool has, per the audit.

**Program to write:** Persistence layer for the judge-model + intent structure across sessions. Revision flow: changed reference/constraint re-enters the seed; everything previously verified re-checks automatically; only genuinely open questions reach the person.

**Measurement:** Verdicts and time for revision vs original; count of previously-settled questions incorrectly re-asked (annoyance metric); correctness of the revised object at one week.

**Decision rule:** Revision cost ≤ 30% of original with equal correctness → the persistent intent structure is the product's compounding moat, confirmed by measurement. Revision costs nearly as much as original → the stored structure isn't transferring; find whether the failure is in what was stored (missing categories from the seven) or how it was re-applied.

**What feeds forward:** The final requirement set. At this point, every component of the product exists with a measured number attached: verdict format (Q2), learner and convergence budget (Q3), probe selector (Q4), governing mental model (Q5), front-end weight (Q6), conflict policy (Q7), feasibility policy (Q8), verification protocol (Q9), integration proof (Q10), invariant compliance (Q11), persistence value (Q12). The requirements document writes itself from the ladder's logbook.

---

## The Ladder at a Glance

| # | Question in one line | Constraint it tests | Tradeoff it measures | Blocks |
|---|---|---|---|---|
| Q1 | Are verdicts signal? | Judge measurability | — (noise floor) | everything |
| Q2 | Best verdict format? | Attention efficiency | info-per-second vs effort | Q3+ |
| Q3 | Is the judge learnable, how fast? | Convergence budget | accuracy vs verdict count | Q4+ |
| Q4 | Does smart probing pay? | Attention budget | compute vs human attention | Q5+ |
| Q5 | Path-dependent? | The mental model itself | theory decision | Q6+ |
| Q6 | What does seeding buy? | Stateable/discovered split | front-end cost vs verdicts saved | Q7+ |
| Q7 | Conflict: enforce, follow, or ask? | Constraint firmness | trust vs friction | Q8+ |
| Q8 | Invisible feasibility? | Two-oracle layering | probe info vs false hope | Q9+ |
| Q9 | Screen approval → in-hand acceptance? | Projection honesty | draft cost vs wrong acceptance | Q10 |
| Q10 | Full loop, untrained human, real object | The invariant | — (the demonstration) | Q11+ |
| Q11 | Did the human adapt covertly? | Covert-literacy clause | — (purity check) | Q12 |
| Q12 | Is revision recompilation? | Persistence value | storage design vs revision cost | product |

**Execution rules:** One question at a time, in order. Numbers pre-registered before each run. Every result — pass or kill — is written into the logbook with its data and enters the bucket decision immediately. A killed assumption is a success of the ladder, not a failure of the project: it is a requirement we no longer have to build.

**First concrete step:** Build the Q1 program. It is a weekend of work: a variant generator (one parametric object, ~30 variants), a renderer, a viewer with pairwise and keep/reject input, and a log writer. No learning, no AI, no cleverness — just the instrument that tells us whether the judge can be measured at all.
