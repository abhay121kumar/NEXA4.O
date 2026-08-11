---
name: intent-driven-operating-environment-vision-guardrail
description: Founder vision guardrail, 10 August 2026 - NEXA is above and intended to break the tool-centred CAD/BIM/PLM ecosystem; intent evolves through accountable discovery against reality
metadata:
  type: founder-direction
---

# NEXA vision guardrail - 10 August 2026

## Binding interpretation for future work

NEXA does **not** revolve around CATIA, AutoCAD, Revit, PLM, generative design or
any present tool ecosystem. It is intended to break the human dependence on that
tool-centred architecture through radical simplicity and safety.

CAD, BIM, PLM, simulation, manufacturing, search and generative systems are not the
product's centre and must never be described as the human's required operating model.
At most, while they exist, they are replaceable downstream capabilities or sources of
evidence. A future capability need not resemble any current tool.

The intended human-level interaction is not "learn commands, create a model, then
manage the files." It is to express purpose, examples, situations, partial
preferences, constraints and reactions in forms natural to the person. The system
handles complexity below the person's attention boundary and exposes it only when it
matters or when the person asks why.

## The deeper architecture

The person frequently does not begin with a complete, formal specification. They may
recognize a better outcome when shown alternatives without knowing the dimensions,
parameters or rules that create it. Therefore NEXA must not assume that intent is
complete at intake.

NEXA maintains a **current, revisable model of what the person is trying to achieve**.
It progressively refines that model through purpose, examples, scenarios, comparisons,
candidate outcomes and human reactions.

It simultaneously maintains a distinct model of what is possible, including evidence,
physics, constraints, manufacturing, regulation, authority, history and observed
consequences. The system reconciles the two models rather than translating a request
directly into geometry or any other tool command.

```text
purpose + examples + situations + reactions
                 -> evolving human-intent model
                                  +
evidence + constraints + physics + authority + history
                 -> reality model
                                  |
                         reconciliation
                                  |
                     feasible, explained candidates
                                  |
                  informative human reaction / decision
                                  `-> refinement loop
```

## Non-negotiable boundaries

1. **Generation is not decision.** A generator is a search mechanism. It may produce
   candidates; it cannot declare one candidate true, safe, authorized or real.
2. **Decision is not release.** A governed release needs the required authority,
   evidence and evaluation. Missing evidence, authority or safety basis must produce
   a visible refusal or an explicitly bounded proposal, never a silent release.
3. **Wanted and possible stay distinct.** A preference, desired outcome or comparison
   must not be conflated with physics, factual observation, regulation, feasibility or
   an accepted requirement.
4. **Evolving intent is not licence to invent precision.** The 8 August cognitive
   learning remains binding: a recognition reaction is typed preference or proposal,
   never silently promoted to a precise requirement. Formal tolerances, binding
   constraints and release decisions need explicit representation and proper authority.
5. **The system must choose useful probes, not dump possibilities.** When many
   candidates exist, it should present the few whose comparison, consequence or
   uncertainty will most usefully clarify the evolving intent or expose an important
   trade-off. This selection itself must be explainable and must not hide relevant
   safety, authority or evidence warnings.
6. **Standing goals persist.** A new request such as "make it lighter" must be
   reconciled against earlier standing goals such as safety, cost, accessibility or
   an authority limitation. It must not erase them through latest-request-wins.
7. **Responsible surprise detection is required.** The system must surface a material,
   recorded consequence that a person did not know to ask about (for example reduced
   fatigue life after a cost reduction), with its evidence and uncertainty. It must
   not claim omniscience beyond the recorded/evaluated scope.
8. **Every material result must answer why.** A person can drill down from a short
   answer to decision, evidence, assumptions, calculation/model, source and
   consequence. Complexity is hidden by default, not destroyed.

## Required communication test

Do not frame NEXA as:

```text
NEXA -> better CAD
NEXA -> CATIA/Revit/PLM wrapper
person's complete intent -> generator -> result
```

Frame it as:

```text
NEXA -> maintains the accountable relationship between evolving human purpose,
        possible realities, evidence, consequences, decision and release.

CAD/BIM/PLM/simulation/generation -> optional capabilities below that relationship.
```

## Evidence boundary and status

This is founder direction and an architecture hypothesis, not proof that people find
the future interaction intuitive or that the system can infer hidden intent safely.
The Stage 4 cognitive work did not test representative humans; H7 remains unproven.
Future work must test human-facing claims under an authorized representative protocol
and preserve the difference between preference, proposal, requirement, observation,
authority and release.

This note interprets the locked charter and roadmap. It does **not** amend either.
