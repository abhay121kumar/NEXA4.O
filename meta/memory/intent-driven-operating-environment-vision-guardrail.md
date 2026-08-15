---
name: intent-driven-operating-environment-vision-guardrail
description: Founder vision guardrail, 10 August 2026 - NEXA is above and intended to break the tool-centred CAD/BIM/PLM ecosystem; intent evolves through accountable discovery against reality
metadata:
  type: founder-direction
---

# NEXA vision guardrail - 10 August 2026

## Binding interpretation for future work

### Owner correction - 15 August 2026: SOLVE is the centre

The binding product direction is **SOLVE**.

NEXA is not primarily a generator, modeler, drawing system, renderer, integration
layer, faster manual tool, security feature, or assistant that leaves the human to
perform the engineering translation. It takes incomplete human purpose and determines
how reality can satisfy it.

```text
human
  -> incomplete purpose / intent
  -> NEXA understands, infers, remembers, reconciles and solves
  -> accountable physical outcome
```

The middle layer is deliberately not CAD. Geometry is neither the required input nor
the presumed output. NEXA must search the existing world and consider means in this
order without assuming that invention is required:

```text
existing solution?
  -> configuration possible?
  -> assembly possible?
  -> modification possible?
  -> procurement possible?
  -> manufacturing or new creation required?
```

Valid solution routes include `BUY`, `CONFIGURE`, `ASSEMBLE`, `MODIFY`,
`MANUFACTURE`, `CREATE`, combinations of them, and no physical change when the need
is already satisfied or the reported problem is not established. `CREATE` is only one
branch.

The human is not required to translate purpose into engineering vocabulary, geometry,
features, parameters, files, commands or tool workflows. NEXA carries that translation
and problem-solving burden. It understands contextual meanings such as secure,
removable with gloves, maintainable, available, compatible and reliable; finds the
relevant interfaces, failure modes, constraints, trade-offs, existing things and
capabilities; proposes and evaluates routes; and drives the work toward the outcome.

The intended interaction is:

```text
incomplete human intent
  -> NEXA infers as much as the available context and evidence allow
  -> NEXA presents a small number of useful solution directions or a bounded HOLD
  -> human recognizes, reacts or refines
  -> NEXA learns, reconciles and continues solving
```

It is not an exhausting question-answer interview. Questions are used only when the
missing information materially changes the solution or its ability to proceed.

NEXA requires a machine-readable model of the world: identifiable physical things,
people, environments, materials, suppliers, machines and capabilities, with their
dimensions, behaviors, interfaces, availability, cost and relationships. CAD is one
possible representation or capability beneath this world model, never the world model
itself.

A universal core is required. It carries identity, purpose, world knowledge,
relationships, constraints, evidence, capabilities, consequences, learning and
solution state without being defined by CAD or any one domain. The physical solver is
a first-class expression of that core for physical outcomes, not an AI-CAD plugin.

The product distinction is an abstraction-level distinction and is treated as a
binding product fact for future NEXA work: existing AI-CAD improves work on an
engineering representation; NEXA makes human purpose the primary computational object
and solves for the physical outcome without making geometry the human's language. No
existing product has completed this NEXA-level system as defined here.

The ultimate NEXA direction includes taking over the technical authorship, reasoning,
coordination, decisions and actions required to solve the problem. Current PoC limits
on execution, decision and release are evidence and maturity gates for the present
stage; they must not be reinterpreted as the permanent product vision.

### Owner competitive direction - 15 August 2026: replace the ecosystem

NEXA is intended to replace and make obsolete the tool-centred ecosystem represented
by CAD, CATIA, Fusion, NX, Creo, PLM and related fragmented engineering products. It
is not being built to coexist indefinitely as their assistant, plugin, integration
layer, conversational front end or feature-for-feature competitor.

The replacement mechanism is a fundamentally better operating abstraction:

```text
old ecosystem
  -> human learns and operates engineering representations and toolchains

NEXA
  -> human expresses purpose
  -> NEXA understands, solves and carries the technical work
  -> reality satisfies the purpose through the best available route
```

Existing tools may be used temporarily as migration bridges, evidence sources or
replaceable execution capabilities. They do not define NEXA's architecture,
interaction model, product boundary or destination.

The competitive objective is lawful market displacement through demonstrated product
superiority: remove the need for ordinary people to learn tool vocabulary, construct
geometry as an intermediate obligation, navigate fragmented files and systems, or
manually translate human purpose into engineering operations. Success means users can
reach accountable physical outcomes without depending on the incumbent ecosystem.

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
                     feasible, explained solution routes
                                  |
                  outcome action or informative human reaction
                                  `-> refinement / solving loop
```

## Non-negotiable boundaries

1. **Generation is not solution.** A generator is only one search capability. NEXA
   must determine whether generation is needed, compare it with existing, purchased,
   configured, assembled, modified and manufactured routes, evaluate consequences and
   continue until it has an accountable solution or a bounded reason it cannot proceed.
2. **Decision and release require sufficient basis.** NEXA is intended eventually to
   make and execute the decisions needed to solve the problem. It may do so only when
   the required evidence, authority and evaluation exist. Missing evidence, authority
   or safety basis produces a visible bounded HOLD; it never produces a silent release.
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
        possible realities, evidence and consequences, then solves for and drives
        the accountable outcome.

CAD/BIM/PLM/simulation/generation -> optional capabilities below that relationship.
```

The shortest binding communication test is:

```text
Not generate. Not model. Not draw. Not render. Not operate tools for the human.
Not leave the human to perform the technical thinking while NEXA merely assists.
SOLVE: determine and carry out how reality should satisfy the human need.
```

## Evidence boundary and status

This is founder direction and an architecture hypothesis, not proof that people find
the future interaction intuitive or that the system can infer hidden intent safely.
The Stage 4 cognitive work did not test representative humans; H7 remains unproven.
Future work must test human-facing claims under an authorized representative protocol
and preserve the difference between preference, proposal, requirement, observation,
authority and release.

This owner correction is binding for future work. Where earlier project wording says
that the human must retain all technical authorship, judgment or decision work, that
wording must not be used to reduce NEXA to an assistant. Stage-specific authority and
safety gates remain binding until the evidence required to change them exists.
