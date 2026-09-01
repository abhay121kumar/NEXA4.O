# run-v1.0 ledger — superseded as the real-session evidence

**Date:** 31 August 2026

`INTERACTION-LEDGER-v1.0.json` was written before the application recorded its own interactions. Nine of its events were produced by calling the ledger API directly (a mechanism demonstration), and only one event — a single `SESSION_START` — came from the running application. Presenting that as an eleven-event real session was wrong, and the eighth review was right to reject it.

The authoritative real-session evidence is now `run-v1.1/REAL-SESSION-LEDGER-v1.1.json`, which holds ONLY events captured from the running application (session kind `MACHINE_QUALIFICATION`, every material interaction class present) plus the acceptance request that session expressed.

This file is retained unmodified as history: it is valid evidence of the ledger MECHANISM (chain, gate, refusals), not of application interaction.
