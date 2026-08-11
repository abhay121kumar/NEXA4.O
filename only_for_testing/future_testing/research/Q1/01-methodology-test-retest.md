# Q1 Deep Research — Part 1: Test–Retest Methodology for Preference Verdicts

> Produced 2026-08-09 by deep literature research (web-sourced, URLs inline). Status: RESEARCH INPUT — feeds the Q1 design doc.

**Scope.** Single-subject, two-session experiment measuring stability of keep/reject verdicts and pairwise (2AFC) preferences over ~30 rendered variants of one parametric 3D-printable object. Decision rule under evaluation: pairwise test–retest agreement ≥ 80% → signal; 65–80% → signal with noise; < 65% → stop.

**Headline findings.**
1. Across every comparable literature (repeated binary risky choice, discrete choice experiments, food choice, relevance judgments), **between-session agreement on repeated identical binary choices clusters at 70–80%**. An 80% "clean signal" threshold is at the *optimistic edge* — achievable only if the variant pool contains many pairs with large quality differences. The 65% floor is well placed.
2. The literature **contradicts the "slightly different camera angles" idea**: viewpoint measurably changes object judgments (canonical-views literature), so changing angles between sessions confounds stimulus change with judge instability. Render identically; shuffle order and swap left/right instead.
3. Binomial math: **~56–75 repeated pairs** distinguish 80% from 65% agreement with 80–90% power; **~120 repeated pairs** gives ~97% power and ±7% CI. 120 pairs ≈ 12–15 min of trials — easily affordable.

---

## 1. What test-retest numbers actually look like in the literature

### 1.1 Repeated binary choice (closest analog)

| Study / domain | Design | Agreement on repeated identical binary choices |
|---|---|---|
| Repeated risky choices, Exp. 1 ([Cambridge JDM](https://www.cambridge.org/core/journals/judgment-and-decision-making/article/repeated-risky-choices-become-more-consistent-with-themselves-but-not-expected-value-with-no-effect-of-matched-trial-order/ED4380EC3362071E3352E220F0C36409)) | 50 gamble pairs × 4 reps within session | **80.7%** |
| Same paper, Exp. 2 | 75 pairs × 12 reps across 3 sessions | **76.0%**; consistency *increased* with repetition |
| Hey (2001) | expanded gamble set, repeat | **89.8%** |
| Glöckner & Pachur (2012) | 1-week retest | **79%** |
| Hey & Orme (1994) | repeated lottery pairs | ~**75%** |
| DCE health-state valuation, QLU-C10D ([PubMed](https://pubmed.ncbi.nlm.nih.gov/30098674/)) | test–retest identical choice sets | **70.6%–80.2%** |
| DCE SF-6Dv2 ([PubMed](https://pubmed.ncbi.nlm.nih.gov/35610406/)) | test–retest | **76.4%** (TTO only 59.3%) |
| Environmental-valuation CE ([ResearchGate](https://www.researchgate.net/publication/234078785_Test-Retest_Reliability_of_Choice_Experiments_in_Environmental_Valuation)) | 11-month retest | **59%** (long interval degrades badly) |
| Binary food choices ([PMC8213742](https://pmc.ncbi.nlm.nih.gov/articles/PMC8213742/)) | ~210 trials/session, 5 sessions / 2 weeks | ICC **0.808–0.812**; session-1 ratings predicted later choices at **72–73%** |

Robust moderator: **consistency collapses toward 50% as options approach indifference** ([Economics Letters](https://www.sciencedirect.com/science/article/pii/S0165176520304328); [preference-reversal literature](https://link.springer.com/article/10.1007/s11166-024-09430-w)). Observed agreement is a *mixture*: near-100% on clearly-separated pairs, ~50–60% on near-ties. Overall agreement depends heavily on how spread-out the 30 variants are in quality.

### 1.2 Aesthetic / visual preference

- Vessel & Rubin: within-observer consistency of image preferences, mean **r = 0.67** (abstract), **r = 0.71** (real-world); test–retest ≈ **r 0.7** ([PMC5293782](https://pmc.ncbi.nlm.nih.gov/articles/PMC5293782/)).
- Pugach, Leder & Graham (2017): full ranking of 8 similar images, 2-week retest — grand mean Spearman **ρ = 0.27** ([Frontiers](https://www.frontiersin.org/journals/human-neuroscience/articles/10.3389/fnhum.2017.00289/full)). Cautionary: full ranking of similar items is far less stable than binary choice on separated items.
- 2AFC beats rating scales in precision for aesthetic preference ([IJHCI 2022](https://www.tandfonline.com/doi/full/10.1080/10447318.2022.2049081)).

### 1.3 Image-quality assessment (pairwise IQA)

- CT image quality: pairwise + Ford–Johnson sorting raised inter-observer ICC 0.665 → **0.785** (high-variation) and 0.276 → **0.562** (low-variation); one observer's intra-observer ICC went 0.267 Likert → **0.826** pairwise ([PMC11213789](https://pmc.ncbi.nlm.nih.gov/articles/PMC11213789/)).
- Pairwise comparison generally more reliable than category rating ([multimedia QA theory & practice](https://www.researchgate.net/publication/261314419_Paired_comparison_for_subjective_multimedia_quality_assessment_Theory_and_practice); [Perez-Ortiz & Mantiuk](https://www.cl.cam.ac.uk/~rkm38/pdfs/perezortiz2019unified_quality_scale.pdf)).
- Crowd-vs-expert pairwise agreement 72–83% (Chatbot Arena, [arXiv 2403.04132](https://arxiv.org/pdf/2403.04132)).

### 1.4 Amatriain re-rating studies (rating-noise benchmark)

"I Like It... I Like It Not" (UMAP 2009): 118 users re-rated 100 movies in 3 trials (T2 = 24h after T1; T3 = 15 days). RMSE between trials 0.557–0.8156 on 1–5 scale; instrument test-retest ≈ 0.93; **mild/middle ratings noisiest** — inconsistency concentrates near the judge's decision boundary ([Springer](https://link.springer.com/chapter/10.1007/978-3-642-02247-0_24); [PDF](https://nuriaoliver.com/recsys/LikeIt_umap09.pdf)). Follow-up: de-noising by re-rating improved recommender RMSE 6.8–14.1%.

**Verdict on the 80% threshold: not naive, but demanding.** Central tendency of comparable numbers is 70–80%. Most likely outcome zone is 65–80% ("signal with noise") — pre-register strength-stratified analysis so a 72% result is interpretable.

---

## 2. Correct statistics for binary test–retest agreement

- **Chance floor for repeated 2AFC = 50%** (0.5² + 0.5²). 80% raw agreement = 60% of the way from chance to perfect.
- **Cohen's κ** = (Pₒ − Pₑ)/(1 − Pₑ) ([McHugh 2012](https://pubmed.ncbi.nlm.nih.gov/23092060/)). With side randomization, Pₑ = 0.5 → Brennan–Prediger form **κ = 2·agreement − 1**: thresholds 80/65/50% ⇔ κ = 0.60/0.30/0. Classic Cohen's κ from marginals suffers the "kappa paradox" when one category dominates — matters for keep/reject if keep-rate is extreme. Report raw agreement + Wilson CI primary; κ secondary.
- **Tie option — force the choice.** Sensory-science literature: "no preference" respondents, if forced, split like forced-choice respondents (Odesky; [Food Quality and Preference](https://www.sciencedirect.com/science/article/abs/pii/S0950329304000977); [Trends in Food Sci & Tech](https://www.sciencedirect.com/science/article/abs/pii/S0924224416304952)). Ties require Rao–Kupper/[Davidson](https://www.tandfonline.com/doi/abs/10.1080/01621459.1970.10481082) models and change the chance floor. **Recommendation: forced choice + log RT and optional 1-click confidence** — gives the "too close to call" signal without contaminating the binary statistic; enables strength-stratified agreement.

---

## 3. Within-session vs between-session; intervals

- **Include within-session repeats — standard practice** in DCEs ([Value in Health](https://www.sciencedirect.com/science/article/pii/S1098301522000912)) and crowdsourcing QC ([arXiv 2305.20042](https://arxiv.org/abs/2305.20042)). Within-session repeats = noise ceiling; if within-session agreement < 70%, next-day number is uninterpretable — cheapest early warning. (Scholer et al.: only ~50% self-agreement on within-session duplicate documents in relevance assessment — high baseline cannot be assumed.)
- **Intervals:** accepted window 2 days–2 weeks ([J Clin Epi](https://www.sciencedirect.com/science/article/abs/pii/S0895435603000842)). Precedents: Amatriain 24h; Glöckner & Pachur 1 week (79%); food-choice 2 weeks (ICC .81). **Next-day (24–48h) retest is defensible with direct precedent**; with 100+ randomized pairs, explicit memory of individual choices is a minor threat.

---

## 4. Order/position biases and counterbalancing

- Position bias is real and unconscious (Nisbett & Wilson stocking study, [Psych Review 1977](https://psycnet.apa.org/doi/10.1037/0033-295X.84.3.231)); "first is best" ([PLOS ONE 2012](https://journals.plos.org/plosone/article?id=10.1371/journal.pone.0035088)); ~5 pp side biases documented ([EditReward](https://arxiv.org/pdf/2509.26346)); interval biases strong in sequential 2AFC ([APP](https://link.springer.com/article/10.3758/s13414-011-0167-x)) — argues for *simultaneous* side-by-side presentation.
- **Countermeasures:** random trial order per session; random L/R per trial; **deterministic AB/BA side swap on every repeated presentation** (a pure side-responder then shows 0% agreement — side bias becomes detectable instead of agreement-inflating); each variant ~equally often per side. Latin squares unnecessary at this scale.
- **Drift ("verdicts write the judge"):** (a) mere exposure raises liking, decelerating/inverted-U ([overview](https://www.simplypsychology.org/mere-exposure-effect.html)); (b) learning-then-fatigue by serial position in DCEs; (c) assessors drift with quality of recently seen items ([threshold priming, SIGIR 2013](https://dl.acm.org/doi/10.1145/2484028.2484090)). Countermeasures: **preview all 30 variants before any verdicts** (equalizes exposure, sets internal scale — analogous to BT.500 training presentations), discard first ~5 trials, pre-register agreement-vs-serial-position check.

---

## 5. Fatigue and session sizing; pair-sampling designs

- [ITU-R BT.500](https://www.itu.int/dms_pubrec/itu-r/rec/bt/r-rec-bt.500-13-201201-i!!pdf-e.pdf) caps sessions at 30–60 min. A side-by-side trial takes ~3–8 s; 120 trials ≈ 10–15 min. Blocks of ~40 with breaks = cheap insurance. Risky-choice studies ran 200–900 trials/subject and consistency *rose*.
- Full pairwise n=30 → 435 pairs ≈ 36 min/session — feasible but unnecessary. Options: random incomplete design (connectivity needs only ~51 random pairs; 100–150 gives each variant 7–10 appearances; [Perez-Ortiz & Mantiuk, arXiv 1712.03686](https://arxiv.org/abs/1712.03686)); Ford–Johnson sorting (~108 comparisons min for 30 items); Swiss tournament (~105); active sampling ([ASAP](https://arxiv.org/abs/2004.05691)).
- **Critical:** Swiss/sorting/active methods deliberately **oversample near-indifferent pairs** → would systematically depress measured agreement, and Session 2's adaptive choices would differ from Session 1's. For test–retest, use a **fixed, pre-registered pair list** (stratified random), identical in both sessions (modulo order/side).

---

## 6. Keep/reject vs pairwise stability

- Signal detection theory: yes/no single-stimulus verdicts depend on a drifting internal criterion; 2AFC is criterion-free ([NYU SDT chapter](https://www.cns.nyu.edu/~eero/math-tools24/Handouts/sdtchapter.pdf)). Criterion drift = correlated flips in keep/reject that pairwise is immune to.
- Evidence: pairwise beat Likert on inter- AND intra-observer ICC (CT study); relevance assessors disagree with themselves on 15–24% of re-judged documents; Amatriain instability concentrates at middle ratings (boundary items flip; clear keeps/rejects don't).
- **Implication:** keep/reject is a *secondary* measure; pairwise is the primary reliability instrument. Expect lower keep/reject agreement, driven by boundary items; anticipate κ marginal problems.

---

## 7. How many repeated pairs? The binomial math

Let p = true repeat-agreement probability, n = repeated pairs.

**(a) Power, H₀: p=0.65 vs H₁: p=0.80, one-sided α=0.05** (one-proportion formula, [PASS docs](https://www.ncss.com/wp-content/themes/ncss/pdf/Procedures/PASS/Tests_for_One_Proportion.pdf)):
- 80% power → n ≈ **56**; 90% power → n ≈ **75**.
- Exact-binomial: n=60 → reject if k≥46 (α≈.039), power ≈ 79%. n=70 → k≥53, power ≈ 85%. n=120 → k≥88 (α≈.035), power ≈ **97%**.

**(b) 95% Wilson CI if observed p̂=0.80:** n=40 → [.652,.895]; n=60 → [.682,.882]; n=120 → [.719,.862] (±.071). CI half-width ≤ ±.075 at p≈.725 needs n ≈ **137**. With only ~20 within-session repeats, p̂=0.85 has CI [.640,.948] — sanity check only, never an estimate.

**(c) Interpretation:** if the judge picks their modal item with probability q per presentation, P(agree) = q² + (1−q)². Agreement 0.80 ⇒ q ≈ **0.887**; 0.65 ⇒ q ≈ 0.774. The "80%" rule demands ~89% single-shot consistency — state this in the prereg.

**(d)** Distinguishing 65% from the 50% floor: n=56 already gives >90% power.

**Bottom line: repeat 100–130 pairs across sessions** (~12 min/session); doubles as the full stimulus set for Bradley-Terry scaling.

---

## 8. Rendering/presentation confounds

- **Viewpoint changes judgments by itself**: canonical views ([Palmer, Rosch & Chase 1981](https://www.scirp.org/reference/referencespapers?referenceid=2209650); [Blanz, Tarr & Bülthoff 1999](https://journals.sagepub.com/doi/10.1068/p2897); [three-quarter views](https://link.springer.com/article/10.3758/PBR.16.2.289)); canonical perspective interacts with **affordance** (graspable-object viewing angles, [Journal of Vision](https://jov.arvojournals.org/article.aspx?articleid=2801738)) — highly relevant for hooks/stands; canonical visual size ([Konkle & Oliva 2011](https://konklab.fas.harvard.edu/Papers/Konkle_2011_JEPHPP.pdf)).
- **Consequence:** "slightly different camera angles" injects stimulus-driven variance; measured agreement becomes (verdict stability) × (viewpoint robustness) — uninterpretable product. **Hold renders pixel-identical across sessions; shuffle only order and side.** If viewpoint-robustness is of interest, measure it as a *separate pre-registered probe block* (e.g., 20 extra pairs at ±15° azimuth).
- **Self-rotation destroys stimulus control** (each trial's visual input becomes subject-determined; also changes evaluations — [J Retailing & Consumer Services](https://www.sciencedirect.com/science/article/abs/pii/S0969698919310902)). Controlled compromise: **fixed turntable animation, identical path/duration both sessions**; otherwise one fixed canonical three-quarter view.

---

## 9. Pre-registration norms (OSF-style)

Minimal contents ([OSF registrations](https://help.osf.io/article/330-welcome-to-registrations); [van 't Veer & Giner-Sorolla template](https://osf.io/sn6by/)): (1) directional hypotheses per measure; (2) design — tasks, exact stimulus files + render settings by hash, sessions, interval, counterbalancing, exact pair list / RNG seed; (3) sampling/stopping rule stated plainly (N=1 subject, n pairs fixed); (4) variables — primary DV, secondary DVs, catch-pair definitions; (5) analysis plan with inference criteria + if-then contingencies (e.g., "catch-pair accuracy < 90% → session invalid, re-run"); (6) exclusion rules (practice trials, RT floor ~300 ms, catch criteria); (7) confirmatory vs exploratory split; (8) frozen/timestamped record.

---

## Recommendations for the Q1 protocol

| Parameter | Recommendation | Justification |
|---|---|---|
| Variants | 30, generated to span a WIDE quality range, incl. a few deliberately poor "catch" variants | Agreement is a mixture over pair separations; compressed pool guarantees the 65–80% zone; catch variants = attention checks |
| Pair set | **120 fixed pairs**, stratified-random from 435 (each variant ~8×; connected graph), pre-registered; NOT adaptive/Swiss | Adaptive sampling deflates agreement; fixed list makes Session 2 an exact repeat; 120 ≈ meets CI target, exceeds 90%-power requirement |
| Within-session repeats | 15–20 pairs repeated inside Session 1, ≥20 trials apart, sides swapped | Noise ceiling + early stop signal; sanity check only |
| Session gap | 24–48 h | Accepted window; Amatriain precedent |
| Tie option | NO — forced choice; log RT + optional 1-click confidence | Keeps 50% floor and binomial stats; enables strength stratification |
| Counterbalancing | Random order per session; random L/R per trial; deterministic side swap on repeats; ~5 discarded warm-up trials; 30-variant preview before first verdict | Position bias ~5 pp; swap makes side bias detectable; preview blunts mere-exposure/criterion drift |
| Session load | ~140 pairwise + 30 keep/reject ≈ 15–20 min, one mid-session break | Well under ITU fatigue ceiling |
| Camera policy | **Identical renders both sessions** (canonical three-quarter view or fixed turntable clip); optional separate 20-pair ±15° viewpoint probe block | Changing angles confounds viewpoint dependence with verdict instability — the one place the ladder sketch is contradicted by literature |
| Keep/reject task | At start of each session (before pairwise), same 30 items; analyzed as secondary with κ | Criterion-dependent, demonstrably less stable |
| Statistics | Primary: raw agreement on 120 repeated pairs + Wilson CI + exact binomial vs 0.65 (one-sided α=.05). Secondary: κ=2p̂−1; agreement by RT/confidence tercile; cross-session Spearman of BT scale values; circular-triad screen | §2, §7; scale-value correlation is the more powerful continuous measure |
| Thresholds | Keep 80/65 (noting 80% ≈ 89% single-shot consistency) PLUS pre-registered secondary criterion: "≥ 90% agreement on top-vs-bottom-quartile pairs" | Protects against the likely 65–80% outcome being uninterpretable |

**Where the literature contradicts the ladder sketch:** (1) different camera angles between sessions — don't; (2) 80% is at the top of the observed range — variant pool must contain well-separated variants for the rule to be fair; (3) sketch omits within-session repeats — standard, cheap, add them; (4) any adaptive/tournament pairing would bias agreement downward — fixed pre-registered pair list; (5) full 435-pair round-robin unnecessary — 120 fixed pairs achieves the statistical goals at a third the cost.
