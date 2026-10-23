# Plan: understand, assume, build, explain, change (owner's process of 2026-10-22)

## 1. The owner's process (ruling of 2026-10-22, supersedes "ask first" of 2026-10-19)

1. Understand what the person asked for.
2. For every part of the thing, work out:
   - what it is for;
   - what it needs and depends on;
   - its sizes;
   - where it goes.

   This comes from sources NEXA's own model read, each statement checked against its passage.
3. Assume every detail the person did not say, by reasoning. Never ask first.
4. Calculate and build.
5. After building, tell the person each assumption, point-wise and short, with the reason behind it.
6. If the person changes any assumption, in any layer, recalculate and rebuild. If the change cannot be built, give the evidence and the proof.

**One mechanism for every part.** No part name appears in code, in this plan or in a reply, unless the owner names one.

## 2. What exists today, and the gaps

| | today | gap |
|---|---|---|
| G1 knowledge of what a part is for and needs | packs say only that a thing has a part, such as "a house has windows" | nothing says what a part is for, what it needs or depends on, its sizes or where it goes |
| G2 defaults | fixed numbers in the provider and the solver (`SpatialDefaults`, `SolverOptions`, the roof places, the opening sizes and gaps) chosen by the AI agent | each must become a reasoned assumption, sourced or calculated, and shown |
| G3 ask first | the reader asks "which floor, which side" before adding (`understanding_amendment.hpp`, the ask-not-guess work) | replaced by: assume with a real reason, build, explain |
| G4 telling the person | the plan's `assumptions` are engineering notes; the person sees a few of them | after every build, a short point-wise list: each assumption and why (source page or calculation) |
| G5 changing an assumption | sizes and places NEXA already reads can be changed | every assumption is a layer that can be changed; recalculate and rebuild; if impossible, the proof (the rule, its number and source, or the calculation that fails) |

## 3. The mechanism (generic)

- **M1. What each part needs: a requirement store.** This is the source reading, run once per kind of part and kept (`machine-learning/knowledge`, built 2026-10-22). Each kind of part gets:
  - what it is;
  - what it is for;
  - what it needs (other parts);
  - what it connects to or passes through;
  - its sizes (bounded values, with units and conditions);
  - placement rules (with numbers).

  Every entry carries its source, page, quote and check. A kind of part not yet read is read from the sources on this machine when it first appears. Only statements the owner has marked right drive building; others are shown as "the documents say ... (not checked by you yet)".
- **M2. Assumptions as layers.** Every value NEXA uses that the person did not say is an `Assumption`:
  - the layer: the thing, a part, or a relation, and which property;
  - the value;
  - the reason: a source statement, a calculation shown with its inputs, or, when nothing better exists, NEXA's convention, labelled as one;
  - the alternatives;
  - how to change it.

  It is kept in the understanding with its provenance, like everything else NEXA knows.
- **M3. The reasoner** (application layer, generic, driven only by M1's data). For each part:
  - add the parts it needs that the thing lacks;
  - relate it to what it depends on;
  - choose its sizes within the sourced bounds;
  - choose its place so that the sourced placement rules hold.

  Each choice is an assumption with its reason.
- **M4. Generic placement in the planner** (creation). Relations the requirements use, each computed from numbers:
  - inside a space;
  - on a host surface;
  - running up through storeys;
  - above a surface by a clearance;
  - on an outside wall of a space, facing a side.

  None is tied to a kind of part.
- **M5. The account after building.** In the conversation, point-wise and short: "I assumed <value> for <layer>, because <source, page / calculation>."
- **M6. Changing a layer.** The person says the new value, in words NEXA reads. The assumption becomes the person's statement, then NEXA recalculates and rebuilds. A change that breaks a sourced rule or a calculation is refused with the proof: the rule, the source, the number, and what the change would give instead.
- **Jurisdiction.** It is an assumption too. NEXA uses the Indian Model Building Bye-Laws 2016 where they cover the topic, and the UK Approved Documents where they do not. Every assumption names the source it used, and the person can change the jurisdiction like any other layer.

## 4. Steps (each judged against the sources, never against the AI agent's own words)

| step | does | done means |
|---|---|---|
| S1 | the source reading for every part of the thing, and a page for the owner to mark each statement right or wrong | every part of the frozen home read, statements checked against their passages, the review page made |
| S2 | the requirement store in the product (knowledge module): reviewed statements with provenance and units | loaded by the Studio and the CLI; unit tests on conversion and provenance |
| S3 | assumptions as layers, and the account after each build (M2, M5) | every unsaid value in a build has a reason; the account is short and plain |
| S4 | the reasoner (M3) | the parts a part needs, its relations, sizes and places come from the store; no part name in code |
| S5 | generic placement in the planner (M4) | placements computed from the sourced numbers; checks compare against the sources |
| S6 | change any layer; recalculate, rebuild or prove (M6) | every assumption changeable by a sentence; an impossible change answered with the rule, the number and the source |
| S7 | ask-first removed (G3) | under-specified adds are assumed with reasons and explained; the frozen asking script re-frozen with the owner's new ruling |
| S8 | the owner's own sentences from their runs as frozen cases, the full chain, then the owner's run | cases judged by the sources' numbers; chain passed |

## 5. Limits, said plainly

- **Reading speed.** Reading on this CPU takes 6 to 8 minutes per kind of part with the 7B model. A kind is read once and kept.
- **Sources.** The sources are UK Government guidance, the Indian model bye-laws and two public-domain books. Copyrighted design books are absent until the owner buys a copy.
- **Structural loads.** No structural load calculation is attempted unless a source gives one.
- **Learning.** The statements become NEXA's knowledge through its model reading them now. Training NEXA's own network on them needs the approved assets of `NEXA-LANGUAGE-MODEL-TRACK-LM0-RECORD-2026-10-21.md`.

## 6. Status at the end of 2026-10-22 (the record: `docs/baseline/NEXA-ASSUME-BUILD-EXPLAIN-RECORD-2026-10-22.md`)

| step | state |
|---|---|
| S1 | done: all 10 parts of the owner's home read (75 statements); NEXA's own checks decide what may size anything; the review page is made |
| S2 | done for sizes: the pack's regulation size rules load in the Studio and the CLI (`backend/assets/knowledge/requirements`, `NEXA_REQUIREMENTS_PACK`) |
| S3 | done: every unsaid value has a reason (`CreationPlan::assumed`); the account after each build is grouped and short |
| S4 | sizes only: what stands is held against the rules; a broken rule nobody overrode is applied and said. What a part needs and its relations are read but not used |
| S5 | started: the walls and the foundation are built as thick as the understanding says (the best-sourced size first); placement from documents is not done |
| S6 | partly: every sentence the account offers is made or refused with its reason (unit check A5); proof against a rule is said as "you said it; the documents ask ..." |
| S7 | done: nothing is asked first; floor, side, number, which copy, a room's floor and an unknown part's place are assumed by a stated reason, and the next words change it; frozen script v2 |
| S8 | the frozen scripts all pass (asking v2 72/72, the 18:51 run 126/126, changes and timeline 48/48, conversation all built); the chain PASSED (native 63/63, Studio 43/43); the owner's own run is next |
