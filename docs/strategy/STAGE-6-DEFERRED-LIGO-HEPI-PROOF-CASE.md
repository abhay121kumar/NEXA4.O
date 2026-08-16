# Deferred Stage 6 proof case - LIGO HEPI Pier Interface

> **Vision correction — 16 August 2026:** this is a bounded historical evidence case.
> Altium, CAD and the engineering record chain are not NEXA components or an ecosystem
> NEXA must integrate, orchestrate or replace.

**Status:** RETAINED AS A SECONDARY GENERIC-CORE CASE; NOT A CATIA PRIORITY; 10 August 2026

This record preserves the public research in
`evidence/stage-6/ligo-hepi-pier-chain/`.  It is deliberately deferred while Stage 6
research returns to the CATIA-class mechanical/system ecosystem.  It does not select
a product domain, amend a locked earlier stage, approve a BRD, or authorize Stage 7.

## What the case genuinely establishes

The public Advanced LIGO records connect one real electronics part,
`D080521-v4` (HEPI Pier Interface Schematic and PCB), through:

```text
function context
  -> native/released Altium design
  -> manufacturing-definition output
  -> documented DCN revision instruction
  -> verification criterion
```

The retained manufacturing archive has three component records for
`R13_L4C1`, `R13_L4C2`, and `R13_L4C3`, all at `33.2K`.  The DCN
`E1200420-v2` describes the same `R13` change from 2 kOhm to 33.2 kOhm and
the stated gain change 22 to 333.  The released schematic and test procedure make a
334 V/V differential target independently inspectable.  This is a useful concrete
case for identity, revision, evidence, change impact, time and test-versus-result
semantics.

## Corrections retained with the finding

The case must not be described as a complete physical or authority chain.

1. The ODB++/BOM/Gerber archive is a **manufacturing definition**, not evidence that
   a physical board was built or that a particular serial number was reworked.
2. `T1200365-v3` is a **test procedure**.  Its performer, date and board-serial
   fields are blank; it establishes an acceptance criterion, not a completed test
   result.
3. `E1200420-v2` is a real DCN and is publicly related to `D080521-v4`, but its
   Task Leader, Group Leader and DCC Release fields are blank.  The public material
   proves a documented change notice and design-record relation, not a completed,
   named approval event.
4. The 2009 LIGO drawing-control procedure applicable to the period states that
   Advanced LIGO had no formal ECR process and used DCNs for controlled revisions.
   Therefore absence of a matching ECR is not a reason to keep searching before this
   bounded case may be used.  It is not evidence that a private approval record does
   or does not exist.
5. The HEPI paper is function context, not a public controlled requirement baseline.

## Why it is deferred

NEXA breaks the dependency that makes human purpose pass through a fragmented,
tool-centred engineering ecosystem. This case can evidence identity, status,
relationship, authority and history, but it does not define the NEXA architecture or
the purpose-to-reality solve loop.

It remains a valuable later evidence/control case. It must not be used to place CATIA,
Altium or any engineering workflow inside NEXA.

## Sources

- [D080521-v4, board design and native/manufacturing artefacts](https://dcc.ligo.org/LIGO-D080521/public)
- [E1200420-v2, Pier Pod Gain DCN](https://dcc.ligo.org/LIGO-E1200420/public)
- [T1200365-v3, test procedure](https://dcc.ligo.org/LIGO-T1200365/public)
- [E030350-v2, 2009 drawing-control procedure](https://dcc.ligo.org/public/0000/E030350/002/E030350-v2.pdf)
