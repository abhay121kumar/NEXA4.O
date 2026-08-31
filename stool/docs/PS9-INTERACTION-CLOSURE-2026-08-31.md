# PS9 closure — accountable interaction ledger

**Status:** CLOSED for machine scope — `DEMONSTRATED`; the acceptance act
itself is explicitly OPEN (owner-only, below).  
**Date:** 31 August 2026 · Freeze `PS9-CONTROLS-FREEZE-v1.0.json`, aggregate
`F73362940492CE81B3C71B5C54725018E6B3AE154195C8E689BB4E2C3CC6AD73`

## What the machine built and proved

Direct interaction is now lifted into the PS3 hash-chained, append-only
history: session start (bound to the PS8 freeze aggregate and the pinned
manifest bytes), subject views (frozen identities only), timeline scrubs
(finite, in [0,1]), view switches, and acceptance REQUESTS. The decision
gate is the frozen PS3 core: nothing becomes ACCEPTED without a recorded
HUMAN_JUDGMENT with verdict ACCEPT targeting the request, made by a
non-machine actor with a verbatim statement; RELEASE is refused
unconditionally in this slice.

Attack coverage (A-PS9-01..05, each a named test AND a detected mutation):
direct edits break the chain and are refused at open and flagged by the
independent verifier; a forged ACCEPTED record with a rebuilt valid chain is
flagged (no judgment trail); machine-actor acceptance refused; wrong-part
identities refused and flagged; stale recorded artifact hashes flagged
against the frozen files; release-like events flagged.

**Evidence:** 12/12 tests; chain fault campaign v1.5 **15/15 detected**
(8 chain guards + 7 PS9/PS3 guards; honesty note — F14's first mutation was
a syntax-error crash, correctly classified as NOT detection by the sound
classifier, redone validly and detected). Independent verifier shares no
result-producing code (its own canonical hashing and chain walk).

## The real run (retained)

`ps9-interaction/run-v1.0/INTERACTION-LEDGER-v1.0.json`, SHA-256
`56D141A4ACAA3C921742DA37723A5A25FA041B6F6C9611B7814C8A6A2DAA16A8`:
10 events — session start (PS8-bound), views of base/seat/S2/proposal,
scrubs 0→0.5→1, switch to PS001-PROPOSAL-1, and
`acceptance-request-0010` in state **PROPOSED**. Independent verification:
0 findings.

## OPEN item — the owner's acceptance act

`acceptance-request-0010` stays PROPOSED until the owner personally records
the judgment. When the owner decides (either way), the act is:
`InteractionLedger.owner_accept("acceptance-request-0010",
"<the owner's own words>", "<the owner's name>")` — or an explicit
rejection request to record instead. The machine process will never call
this autonomously; a machine-like actor is refused by code and flagged by
the verifier. Nothing downstream is mechanically gated on this act.

## Exit

PS9 closed for machine scope. Next: PS10 (explanation, responsibility and
HOLD), then PS11 (owner supplies one previously unseen purpose expression;
independent vertical-slice proof; hard stop).
