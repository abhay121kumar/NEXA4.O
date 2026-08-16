# Stage 6 proof candidate 1 - LifeTrac corrective engineering outcome

> **Vision correction — 16 August 2026:** this unselected historical candidate does
> not define NEXA's architecture. Its engineering artifacts may be treated as evidence
> about a prior reality; its tools are not capabilities beneath NEXA.

**Status:** CANDIDATE FOR NANDHA'S VERIFICATION, 9 August 2026. This is not a chosen
domain, BRD, product design, safety approval, or instruction to build a machine.

## Candidate

Use the public Open Source Ecology LifeTrac material to prove one complete generic
path:

> An outcome author asks for a modular tractor drive/wheel configuration that preserves
> stated torque and operational constraints after a documented coupling failure. The
> environment turns the intent and evidence into an accountable proposal, shows its
> dependencies and unresolved risks, determines the accountable direction without
> depending on design/analysis software, and never presents the proposal as an approved or safe physical
> release without the missing authority and test evidence.

This is deliberately not "make a CAD model of a tractor." The point is to replace the
human's dependence on a chain such as 3D model -> drawing -> CAM -> tool operation.
CAD, drawings, calculations, BOMs, fabrication records and test material may be
historical evidence; the originating ecosystem does not sit beneath NEXA.

## Why this candidate fits better than the initial alternatives

| Candidate | Strength | Reason not proposed first |
|---|---|---|
| LifeTrac corrective outcome | public requirements/CAD/BOM/build material; a documented failure, design response, constraints, fabrication path, and lifecycle history; directly exposes the CAD-to-CAM fragmentation the vision replaces | source completeness and independent physical verification still need an audit |
| CERN White Rabbit switch | exceptionally mature open-hardware record with design, production-test, gateware, and licensing material | electronics/FPGA specificity would obscure the generic intent-to-outcome claim in the first proof |
| software/runtime governance | good control case for non-physical work | too close to existing issue/release tooling for the first demonstration of replacing engineering-tool dependence |
| NZERTF building case | excellent retained evidence and measurements | would pull the project back toward the former home-design gravity that the charter explicitly guards against |

## Public evidence already located

| Needed kind of record | Public material | What it can support |
|---|---|---|
| design and fabrication chain | LifeTrac v17.10 lists CAD, BOM, cut lists, parts orders, build instructions, and modules | imported artefacts and capability inputs, not automatic truth |
| explicit toolchain fragmentation | LifeTrac Digital Fabrication describes 3D files, CAD import, 2D drawings, and torch-table toolpaths as separate steps | the exact old process to be replaced at the human interaction level |
| failure and alternative | Quick Connect Wheels records wheel-coupler failure with tracks, the suspected causes, torque/pressure constraints, and the wheels-versus-tracks response | observation, assumption, proposal, constraints, and discrepancy without rewriting history |
| lifecycle/change history | LifeTrac genealogy and v2025 structure record evolving modules, 3D CAD, calculations, BOM, build, data, change log, repair, and future work | identity, revision, impact, and evidence history |
| test context | Micro Power Cube records a successful limited test and two stated failures | evaluated observations that must remain narrower than a safety or production claim |

## First proof input and output

### Input

- a plain-language outcome and constraints stated above;
- retained public LifeTrac source records, each hash-pinned after candidate approval;
- recorded failure observations and their stated uncertainty;
- candidate alternatives and affected component relationships; and
- a declared capability policy: a capability may propose analysis or an artefact, but
  cannot approve a physical change or grade its own output.

### Required output

- an accountable proposal, not a release;
- a visible chain from every relevant claim to its source, time, party, and status;
- a distinct record for evidence, factual observations, assumptions, disagreement,
  constraints, authority, and proposal;
- an explainable affected set, explicitly bounded by recorded relationships; and
- a clear human-readable explanation of what the environment knows, does not know,
  and will not authorize.

## Candidate proof criteria

The later BRD may set stronger numbers, but this candidate must at minimum show:

1. No primary interaction requires a CAD, CAM, PLM, or tool-command sequence.
2. Every output claim is linked to retained source material or labelled proposal,
   assumption, or unknown.
3. The recorded failure and competing explanations remain visible; no witness is
   overwritten to create a neat answer.
4. Missing authority, missing calculation evidence, or missing physical test evidence
   prevents a release claim.
5. The output is useful in ordinary language: outcome, options, consequences,
   evidence, and remaining decisions - not a menu of tool operations.

The candidate does **not** yet satisfy a global "99% accuracy" claim. Before that
number can be stated, Stage 6 must define the population, truth references, error
classes, and special zero-tolerance rules for unsafe or unauthorized outcomes.

## Boundaries

- Do not build, operate, or certify a tractor.
- Do not claim the available pages are a complete or authoritative safety record.
- Do not make LifeTrac vocabulary part of the generic core.
- Do not use the candidate to revive a home-design product direction.
- Do not select it until Nandha verifies that this is the right first proof direction.

## Public sources

- [LifeTrac v17.10](https://wiki.opensourceecology.org/wiki/LifeTrac_v17.10)
- [LifeTrac Digital Fabrication](https://wiki.opensourceecology.org/wiki/LifeTrac_Digital_Fabrication)
- [Quick Connect Wheels](https://wiki.opensourceecology.org/wiki/Quick_Connect_Wheels)
- [LifeTrac v2025](https://wiki.opensourceecology.org/wiki/LifeTrac_v2025)
- [LifeTrac Genealogy](https://wiki.opensourceecology.org/wiki/LifeTrac_Genealogy)
- [Micro Power Cube](https://wiki.opensourceecology.org/wiki/Micro_Power_Cube)
- [CERN White Rabbit Switch](https://ohwr.org/projects/wr-switch-hw/)
- [CERN open-hardware repository guidance](https://ospo.docs.cern.ch/howtos/publishing-open-source-hardware/ohwr/)
